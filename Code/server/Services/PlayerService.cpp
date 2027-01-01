#include "Events/CharacterInteriorCellChangeEvent.h"
#include "Events/CharacterExteriorCellChangeEvent.h"
#include "Events/PlayerLeaveCellEvent.h"

#include <Services/PlayerService.h>
#include <Services/CharacterService.h>
#include <GameServer.h>

#include <Messages/ShiftGridCellRequest.h>
#include <Messages/EnterExteriorCellRequest.h>
#include <Messages/EnterInteriorCellRequest.h>
#include <Messages/CharacterSpawnRequest.h>
#include <Messages/PlayerRespawnRequest.h>
#include <Messages/PlayerDownedRequest.h>
#include <Messages/RevivePlayerRequest.h>
#include <Messages/NotifyPlayerDowned.h>
#include <Messages/NotifyRevivePlayer.h>
#include <common/DownedLogic.h>
#include <Messages/NotifyInventoryChanges.h>
#include <Messages/NotifyPlayerRespawn.h>
#include <Messages/NotifyRespawn.h>
#include <Messages/PlayerLevelRequest.h>
#include <Messages/NotifyPlayerLevel.h>
#include <Messages/NotifyPlayerCellChanged.h>

#include <Setting.h>
namespace
{
Console::Setting fGoldLossFactor{"Gameplay:fGoldLossFactor", "How much of their gold players lose on death, from 0 to 1 (e.g. 0.05 loses 5%, 0 loses nothing)", 0.0f};
}

PlayerService::PlayerService(World& aWorld, entt::dispatcher& aDispatcher) noexcept
    : m_world(aWorld)
    , m_interiorCellEnterConnection(aDispatcher.sink<PacketEvent<EnterInteriorCellRequest>>().connect<&PlayerService::HandleInteriorCellEnter>(this))
    , m_gridCellShiftConnection(aDispatcher.sink<PacketEvent<ShiftGridCellRequest>>().connect<&PlayerService::HandleGridCellShift>(this))
    , m_exteriorCellEnterConnection(aDispatcher.sink<PacketEvent<EnterExteriorCellRequest>>().connect<&PlayerService::HandleExteriorCellEnter>(this))
    , m_playerRespawnConnection(aDispatcher.sink<PacketEvent<PlayerRespawnRequest>>().connect<&PlayerService::OnPlayerRespawnRequest>(this))
    , m_playerLevelConnection(aDispatcher.sink<PacketEvent<PlayerLevelRequest>>().connect<&PlayerService::OnPlayerLevelRequest>(this))
    , m_playerDownedConnection(aDispatcher.sink<PacketEvent<PlayerDownedRequest>>().connect<&PlayerService::OnPlayerDownedRequest>(this))
    , m_revivePlayerConnection(aDispatcher.sink<PacketEvent<RevivePlayerRequest>>().connect<&PlayerService::OnRevivePlayerRequest>(this))
{
}

void SendPlayerCellChanged(const Player* apPlayer) noexcept
{
    auto& cellComponent = apPlayer->GetCellComponent();

    NotifyPlayerCellChanged notify{};
    notify.PlayerId = apPlayer->GetId();
    notify.WorldSpaceId = cellComponent.WorldSpaceId;
    notify.CellId = cellComponent.Cell;

    GameServer::Get()->SendToPlayers(notify, apPlayer);
}

void PlayerService::HandleGridCellShift(const PacketEvent<ShiftGridCellRequest>& acMessage) const noexcept
{
    auto* pPlayer = acMessage.pPlayer;

    auto& message = acMessage.Packet;

    const GameId oldCell = pPlayer->GetCellComponent().Cell;

    CellIdComponent cell = CellIdComponent{message.PlayerCell, message.WorldSpaceId, message.CenterCoords};
    pPlayer->SetCellComponent(cell);

    m_world.GetDispatcher().trigger(PlayerLeaveCellEvent(oldCell));

    auto characterView = m_world.view<CellIdComponent, CharacterComponent, OwnerComponent>();
    for (auto character : characterView)
    {
        const auto& ownedComponent = characterView.get<OwnerComponent>(character);
        const auto& characterCellComponent = characterView.get<CellIdComponent>(character);

        if (ownedComponent.GetOwner() == pPlayer)
            continue;

        const auto& characterComponent = characterView.get<CharacterComponent>(character);
        // An actor's parent cell can be temporary and absent from the client's cell list.
        // Use the same worldspace/position range as movement broadcasts, including dragon range.
        const bool isInRange = cell.IsInRange(characterCellComponent, characterComponent.IsDragon());

        if (!isInRange)
        {
            continue;
        }

        CharacterSpawnRequest spawnMessage;
        CharacterService::Serialize(m_world, character, &spawnMessage);

        pPlayer->Send(spawnMessage);
    }
}

void PlayerService::HandleExteriorCellEnter(const PacketEvent<EnterExteriorCellRequest>& acMessage) const noexcept
{
    auto& message = acMessage.Packet;
    auto* pPlayer = acMessage.pPlayer;

    if (pPlayer->GetCharacter())
    {
        auto entity = *pPlayer->GetCharacter();

        auto cell = CellIdComponent{message.CellId, message.WorldSpaceId, message.CurrentCoords};

        if (auto* pCellIdComponent = m_world.try_get<CellIdComponent>(entity))
        {
            *pCellIdComponent = cell;
        }

        if (pPlayer->GetCellComponent())
        {
            m_world.GetDispatcher().trigger(CharacterExteriorCellChangeEvent{pPlayer, entity, message.WorldSpaceId, message.CurrentCoords});
        }

        pPlayer->SetCellComponent(cell);

        SendPlayerCellChanged(pPlayer);
    }
}

void PlayerService::HandleInteriorCellEnter(const PacketEvent<EnterInteriorCellRequest>& acMessage) const noexcept
{
    auto* pPlayer = acMessage.pPlayer;

    auto& message = acMessage.Packet;

    const auto oldCell = pPlayer->GetCellComponent().Cell;

    auto cell = CellIdComponent{message.CellId, {}, {}};
    pPlayer->SetCellComponent(cell);

    m_world.GetDispatcher().trigger(PlayerLeaveCellEvent(oldCell));

    if (pPlayer->GetCharacter())
    {
        auto entity = *pPlayer->GetCharacter();

        if (auto* pCellIdComponent = m_world.try_get<CellIdComponent>(entity))
        {
            *pCellIdComponent = cell;
            m_world.GetDispatcher().trigger(CharacterInteriorCellChangeEvent{pPlayer, entity, message.CellId});
        }
    }

    auto characterView = m_world.view<CellIdComponent, CharacterComponent, OwnerComponent>();
    for (auto character : characterView)
    {
        const auto& ownedComponent = characterView.get<OwnerComponent>(character);

        if (ownedComponent.GetOwner() == pPlayer)
            continue;

        if (message.CellId != characterView.get<CellIdComponent>(character).Cell)
            continue;

        CharacterSpawnRequest spawnMessage;
        CharacterService::Serialize(m_world, character, &spawnMessage);

        pPlayer->Send(spawnMessage);
    }

    SendPlayerCellChanged(pPlayer);
}

void PlayerService::OnPlayerRespawnRequest(const PacketEvent<PlayerRespawnRequest>& acMessage) const noexcept
{
    acMessage.pPlayer->SetDowned(false);

    if (auto* pParty = m_world.GetPartyService().GetPlayerParty(acMessage.pPlayer))
    {
        NotifyPlayerDowned notify{};
        notify.PlayerId = acMessage.pPlayer->GetId();
        notify.IsDowned = false;
        notify.IsPartyWipe = false;
        for (Player* pMember : pParty->Members)
        {
            if (pMember != acMessage.pPlayer)
                pMember->Send(notify);
        }
    }

    float goldLossFactor = fGoldLossFactor.as_float();

    auto character = acMessage.pPlayer->GetCharacter();
    if (!character)
        return;

    auto view = m_world.view<InventoryComponent>();

    const auto it = view.find(static_cast<entt::entity>(*character));

    if (it != view.end())
    {
        if (goldLossFactor != 0.0)
        {
            auto& inventoryComponent = view.get<InventoryComponent>(*it);

            GameId goldId(0, 0xF);
            int32_t goldCount = inventoryComponent.Content.GetEntryCountById(goldId);
            int32_t goldToRemove = static_cast<int32_t>(goldCount * goldLossFactor);

            Inventory::Entry entry{};
            entry.BaseId = goldId;
            entry.Count = -goldToRemove;

            inventoryComponent.Content.AddOrRemoveEntry(entry);

            NotifyInventoryChanges notifyInventoryChanges{};
            notifyInventoryChanges.ServerId = World::ToInteger(*character);
            if (const auto* pOwnerComponent = m_world.try_get<OwnerComponent>(*character))
                notifyInventoryChanges.OwnershipEpoch = pOwnerComponent->OwnershipEpoch;
            notifyInventoryChanges.Item = entry;
            notifyInventoryChanges.Drop = false;

            // Exclude respawned player from inventory changes notification...
            if (!GameServer::Get()->SendToPlayersInRange(notifyInventoryChanges, *character, acMessage.GetSender()))
                spdlog::error("{}: SendToPlayersInRange failed", __FUNCTION__);

            // ...and instead, send NotifyPlayerRespawn so that the client can print a message.
            NotifyPlayerRespawn notifyPlayerRespawn{};
            notifyPlayerRespawn.GoldLost = goldToRemove;

            acMessage.pPlayer->Send(notifyPlayerRespawn);
        }

        // Let all other players in cell respawn this player, since the body state seems to be bugged otherwise
        NotifyRespawn notifyRespawn{};
        notifyRespawn.ActorId = World::ToInteger(*character);

        if (!GameServer::Get()->SendToPlayersInRange(notifyRespawn, *character, acMessage.GetSender()))
            spdlog::error("{}: SendToPlayersInRange failed", __FUNCTION__);
    }
}

void PlayerService::OnPlayerLevelRequest(const PacketEvent<PlayerLevelRequest>& acMessage) const noexcept
{
    acMessage.pPlayer->SetLevel(acMessage.Packet.NewLevel);

    NotifyPlayerLevel notify{};
    notify.PlayerId = acMessage.pPlayer->GetId();
    notify.NewLevel = acMessage.Packet.NewLevel;

    GameServer::Get()->SendToPlayers(notify, acMessage.pPlayer);
}

void PlayerService::CheckAndTriggerPartyWipe(uint32_t aPartyId) const noexcept
{
    const auto* pParty = m_world.GetPartyService().GetById(aPartyId);
    if (!pParty || pParty->Members.empty())
        return;

    // If only 1 member remains in the party and they are downed, they cannot be revived -> force wipe respawn.
    if (pParty->Members.size() == 1)
    {
        Player* pSole = pParty->Members.front();
        if (pSole && pSole->IsDowned())
        {
            pSole->SetDowned(false);
            NotifyPlayerDowned notify{};
            notify.PlayerId = pSole->GetId();
            notify.IsDowned = false;
            notify.IsPartyWipe = true;
            pSole->Send(notify);
            spdlog::info("[DeathSystem] Sole remaining party member {} is downed; triggering respawn.", pSole->GetId());
        }
        return;
    }

    std::vector<bool> flags;
    flags.reserve(pParty->Members.size());
    for (const Player* pMember : pParty->Members)
        flags.push_back(pMember && pMember->IsDowned());

    if (!DownedLogic::ShouldTriggerPartyWipe(flags))
        return;

    spdlog::info("[DeathSystem] Party {} wiped ({} members); triggering respawn for all members.", aPartyId, pParty->Members.size());

    for (Player* pMember : pParty->Members)
    {
        if (!pMember)
            continue;
        pMember->SetDowned(false);
    }

    for (Player* pTarget : pParty->Members)
    {
        if (!pTarget)
            continue;
        NotifyPlayerDowned notify{};
        notify.PlayerId = pTarget->GetId();
        notify.IsDowned = false;
        notify.IsPartyWipe = true;
        for (Player* pRecipient : pParty->Members)
        {
            if (pRecipient)
                pRecipient->Send(notify);
        }
    }
}

void PlayerService::OnPlayerDownedRequest(const PacketEvent<PlayerDownedRequest>& acMessage) const noexcept
{
    Player* pPlayer = acMessage.pPlayer;
    if (!pPlayer)
        return;

    const bool cIsDowned = acMessage.Packet.IsDowned;
    auto& partyService = m_world.GetPartyService();
    auto* pParty = partyService.GetPlayerParty(pPlayer);

    // Solo or 1-member party: never leave player stuck in downed state.
    if (!pParty || pParty->Members.size() <= 1)
    {
        pPlayer->SetDowned(false);
        if (cIsDowned)
        {
            NotifyPlayerDowned notify{};
            notify.PlayerId = pPlayer->GetId();
            notify.IsDowned = false;
            notify.IsPartyWipe = true;
            pPlayer->Send(notify);
        }
        return;
    }

    pPlayer->SetDowned(cIsDowned);
    spdlog::info("[DeathSystem] Player {} ({}) downed={}", pPlayer->GetId(), pPlayer->GetUsername().c_str(), cIsDowned);

    if (cIsDowned && pPlayer->GetParty().JoinedPartyId)
    {
        const uint32_t cPartyId = *pPlayer->GetParty().JoinedPartyId;
        std::vector<bool> flags;
        flags.reserve(pParty->Members.size());
        for (const Player* pMember : pParty->Members)
            flags.push_back(pMember && pMember->IsDowned());

        if (DownedLogic::ShouldTriggerPartyWipe(flags))
        {
            CheckAndTriggerPartyWipe(cPartyId);
            return;
        }
    }

    NotifyPlayerDowned notify{};
    notify.PlayerId = pPlayer->GetId();
    notify.IsDowned = cIsDowned;
    notify.IsPartyWipe = false;

    for (Player* pMember : pParty->Members)
    {
        if (pMember && pMember != pPlayer)
            pMember->Send(notify);
    }
}

void PlayerService::OnRevivePlayerRequest(const PacketEvent<RevivePlayerRequest>& acMessage) const noexcept
{
    Player* pReviver = acMessage.pPlayer;
    if (!pReviver)
        return;

    const auto& req = acMessage.Packet;
    Player* pTarget = m_world.GetPlayerManager().GetById(req.TargetPlayerId);
    if (!pTarget || pTarget == pReviver)
        return;

    auto& partyService = m_world.GetPartyService();
    auto* pParty = partyService.GetPlayerParty(pReviver);
    if (!pParty || std::find(pParty->Members.begin(), pParty->Members.end(), pTarget) == pParty->Members.end())
        return;

    if (pReviver->IsDowned() || !pTarget->IsDowned())
        return;

    // Validate same cell and reasonable distance if both characters have movement components.
    if (pReviver->GetCellComponent().Cell != pTarget->GetCellComponent().Cell)
        return;

    if (pReviver->GetCharacter() && pTarget->GetCharacter())
    {
        const auto* pReviverMov = m_world.try_get<MovementComponent>(*pReviver->GetCharacter());
        const auto* pTargetMov = m_world.try_get<MovementComponent>(*pTarget->GetCharacter());
        if (pReviverMov && pTargetMov)
        {
            const float dx = pReviverMov->Position.x - pTargetMov->Position.x;
            const float dy = pReviverMov->Position.y - pTargetMov->Position.y;
            const float dz = pReviverMov->Position.z - pTargetMov->Position.z;
            constexpr float cMaxSq = DownedLogic::kServerReviveMaxRangeUnits * DownedLogic::kServerReviveMaxRangeUnits;
            if (dx * dx + dy * dy + dz * dz > cMaxSq)
                return;
        }
    }

    NotifyRevivePlayer notify{};
    notify.ReviverPlayerId = pReviver->GetId();
    notify.ReviverName = pReviver->GetUsername();
    notify.ProgressPercent = req.ProgressPercent;
    notify.Completed = req.Completed;
    pTarget->Send(notify);

    if (req.Completed)
    {
        pTarget->SetDowned(false);
        spdlog::info("[DeathSystem] Player {} ({}) revived by {} ({})", pTarget->GetId(), pTarget->GetUsername().c_str(), pReviver->GetId(), pReviver->GetUsername().c_str());

        NotifyPlayerDowned cleared{};
        cleared.PlayerId = pTarget->GetId();
        cleared.IsDowned = false;
        cleared.IsPartyWipe = false;
        for (Player* pMember : pParty->Members)
        {
            if (pMember && pMember != pTarget)
                pMember->Send(cleared);
        }
    }
}
