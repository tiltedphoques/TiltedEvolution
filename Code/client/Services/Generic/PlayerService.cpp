#include <Services/PlayerService.h>

#include <World.h>

#include <Events/UpdateEvent.h>
#include <Events/ConnectedEvent.h>
#include <Events/DisconnectedEvent.h>
#include <Events/GridCellChangeEvent.h>
#include <Events/CellChangeEvent.h>
#include <Events/PlayerDialogueEvent.h>
#include <Events/PlayerLevelEvent.h>
#include <Events/PartyJoinedEvent.h>
#include <Events/PartyLeftEvent.h>
#include <Events/BeastFormChangeEvent.h>

#include <Messages/PlayerRespawnRequest.h>
#include <Messages/NotifyPlayerRespawn.h>
#include <Messages/PlayerDownedRequest.h>
#include <Messages/NotifyPlayerDowned.h>
#include <Messages/RevivePlayerRequest.h>
#include <Messages/NotifyRevivePlayer.h>
#include <Messages/RequestRespawn.h>
#include <Messages/ShiftGridCellRequest.h>
#include <Messages/EnterExteriorCellRequest.h>
#include <Messages/EnterInteriorCellRequest.h>
#include <Messages/PlayerDialogueRequest.h>
#include <Messages/PlayerLevelRequest.h>

#include <Structs/ServerSettings.h>

#include <Components.h>
#include <PlayerCharacter.h>
#include <Forms/TESObjectCELL.h>
#include <Forms/TESGlobal.h>
#include <Games/Overrides.h>
#include <Games/References.h>
#include <AI/AIProcess.h>
#include <EquipManager.h>
#include <Forms/TESRace.h>
#include <Interface/UI.h>
#include <OverlayApp.hpp>
#include <Services/OverlayService.h>

#ifdef _WIN32
#include <Windows.h>
#endif

namespace
{
bool IsGameWindowFocused() noexcept
{
#ifdef _WIN32
    HWND foreground = GetForegroundWindow();
    if (!foreground)
        return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(foreground, &pid);
    return pid == GetCurrentProcessId();
#else
    return true;
#endif
}

Actor* FindRemotePlayerActor(World& aWorld, uint32_t aPlayerId) noexcept
{
    auto view = aWorld.view<PlayerComponent, FormIdComponent>();
    for (const auto entity : view)
    {
        if (view.get<PlayerComponent>(entity).Id == aPlayerId)
        {
            const uint32_t cFormId = view.get<FormIdComponent>(entity).Id;
            return Cast<Actor>(TESForm::GetById(cFormId));
        }
    }
    return nullptr;
}

std::optional<uint32_t> FindRemotePlayerServerId(World& aWorld, uint32_t aPlayerId) noexcept
{
    auto view = aWorld.view<PlayerComponent, RemoteComponent>();
    for (const auto entity : view)
    {
        if (view.get<PlayerComponent>(entity).Id == aPlayerId)
            return view.get<RemoteComponent>(entity).Id;
    }
    return std::nullopt;
}
} // namespace

PlayerService::PlayerService(World& aWorld, entt::dispatcher& aDispatcher, TransportService& aTransport) noexcept
    : m_world(aWorld)
    , m_dispatcher(aDispatcher)
    , m_transport(aTransport)
{
    m_updateConnection = m_dispatcher.sink<UpdateEvent>().connect<&PlayerService::OnUpdate>(this);
    m_connectedConnection = m_dispatcher.sink<ConnectedEvent>().connect<&PlayerService::OnConnected>(this);
    m_disconnectedConnection = m_dispatcher.sink<DisconnectedEvent>().connect<&PlayerService::OnDisconnected>(this);
    m_settingsConnection = m_dispatcher.sink<ServerSettings>().connect<&PlayerService::OnServerSettingsReceived>(this);
    m_notifyRespawnConnection = m_dispatcher.sink<NotifyPlayerRespawn>().connect<&PlayerService::OnNotifyPlayerRespawn>(this);
    m_notifyPlayerDownedConnection = m_dispatcher.sink<NotifyPlayerDowned>().connect<&PlayerService::OnNotifyPlayerDowned>(this);
    m_notifyRevivePlayerConnection = m_dispatcher.sink<NotifyRevivePlayer>().connect<&PlayerService::OnNotifyRevivePlayer>(this);
    m_gridCellChangeConnection = m_dispatcher.sink<GridCellChangeEvent>().connect<&PlayerService::OnGridCellChangeEvent>(this);
    m_cellChangeConnection = m_dispatcher.sink<CellChangeEvent>().connect<&PlayerService::OnCellChangeEvent>(this);
    m_playerDialogueConnection = m_dispatcher.sink<PlayerDialogueEvent>().connect<&PlayerService::OnPlayerDialogueEvent>(this);
    m_playerLevelConnection = m_dispatcher.sink<PlayerLevelEvent>().connect<&PlayerService::OnPlayerLevelEvent>(this);
    m_partyJoinedConnection = aDispatcher.sink<PartyJoinedEvent>().connect<&PlayerService::OnPartyJoinedEvent>(this);
    m_partyLeftConnection = aDispatcher.sink<PartyLeftEvent>().connect<&PlayerService::OnPartyLeftEvent>(this);
}

bool PlayerService::IsRemotePlayerDowned(uint32_t aPlayerId) const noexcept
{
    const auto it = m_remoteDownedPlayers.find(aPlayerId);
    return it != m_remoteDownedPlayers.end() && it->second;
}

void PlayerService::OnHealingSpellReceived(uint32_t aCasterPlayerId, const String& acCasterName, float aMagnitude, bool aIsConcentration) noexcept
{
    if (m_deathState != LocalDeathState::Downed)
        return;

    const auto& partyService = m_world.GetPartyService();
    if (!partyService.IsInParty())
        return;

    const auto& members = partyService.GetPartyMembers();
    if (std::find(members.begin(), members.end(), aCasterPlayerId) == members.end())
        return;

    if (IsRemotePlayerDowned(aCasterPlayerId))
        return;

    if (m_healRevive.AddHeal(aMagnitude, aIsConcentration))
    {
        spdlog::info("[DeathSystem] Healing spell revive triggered by '{}' ({:X}, concentration={}, mag={:.1f})",
                     acCasterName.c_str(), aCasterPlayerId, aIsConcentration, aMagnitude);
        BeginInPlaceRecovery(PlayerCharacter::Get(), acCasterName, false);
    }
    else
    {
        const float cRatio = std::clamp(m_healRevive.Accumulated / m_healRevive.Threshold, 0.0f, 1.0f);
        m_activeReviverName = acCasterName;
        m_activeReviveProgress = static_cast<uint8_t>(cRatio * 100.0f + 0.5f);
        PushDownedHud(true, false);
    }
}

void PlayerService::OnUpdate(const UpdateEvent&) noexcept
{
    const auto cNow = std::chrono::steady_clock::now();
    float deltaSeconds = 0.016f;
    if (m_lastUpdateTick != std::chrono::steady_clock::time_point{})
        deltaSeconds = std::clamp(std::chrono::duration<float>(cNow - m_lastUpdateTick).count(), 0.0f, 0.25f);
    m_lastUpdateTick = cNow;

    RunRespawnUpdates(deltaSeconds);
    RunReviveChannelUpdates(deltaSeconds);
    RunRemoteDownedVisualChecks();
    RunPostDeathUpdates();
    RunDifficultyUpdates();
    RunLevelUpdates();
    RunBeastFormDetection();
}

void PlayerService::OnConnected(const ConnectedEvent& acEvent) noexcept
{
    // TODO: SkyrimTogether.esm
    TESGlobal* pKillMove = Cast<TESGlobal>(TESForm::GetById(0x100F19));
    pKillMove->f = 0.f;

    TESGlobal* pWorldEncountersEnabled = Cast<TESGlobal>(TESForm::GetById(0xB8EC1));
    pWorldEncountersEnabled->f = 0.f;
}

void PlayerService::OnDisconnected(const DisconnectedEvent& acEvent) noexcept
{
    PlayerCharacter::Get()->SetDifficulty(m_previousDifficulty);
    m_serverDifficulty = m_previousDifficulty = 6;

    m_deathState = LocalDeathState::Alive;
    m_bleedoutTimer.Reset();
    m_holdRevive.Cancel();
    m_healRevive.Reset();
    m_remoteDownedPlayers.clear();
    m_remoteRecoveryChecks.clear();
    m_activeReviverName.clear();
    m_activeReviveProgress = 0;
    PushDownedHud(false);
    PushRevivePrompt(false, "", 0, false);

    ToggleDeathSystem(false);

    TESGlobal* pKillMove = Cast<TESGlobal>(TESForm::GetById(0x100F19));
    pKillMove->f = 1.f;

    // Restore to the default value (150 in skyrim, 175 in fallout 4)
    float* greetDistance = Settings::GetGreetDistance();
    *greetDistance = 150.f;

    TESGlobal* pWorldEncountersEnabled = Cast<TESGlobal>(TESForm::GetById(0xB8EC1));
    pWorldEncountersEnabled->f = 1.f;
}

void PlayerService::OnServerSettingsReceived(const ServerSettings& acSettings) noexcept
{
    m_previousDifficulty = *Settings::GetDifficulty();
    PlayerCharacter::Get()->SetDifficulty(acSettings.Difficulty);
    m_serverDifficulty = acSettings.Difficulty;

    if (!acSettings.GreetingsEnabled)
    {
        float* greetDistance = Settings::GetGreetDistance();
        *greetDistance = 0.f;
    }

    ToggleDeathSystem(acSettings.DeathSystemEnabled);
}

void PlayerService::OnNotifyPlayerRespawn(const NotifyPlayerRespawn& acMessage) const noexcept
{
    PlayerCharacter::Get()->PayGold(acMessage.GoldLost);

    std::string message = fmt::format("You died and lost {} gold.", acMessage.GoldLost);
    Utils::ShowHudMessage(String(message));
}

void PlayerService::OnNotifyPlayerDowned(const NotifyPlayerDowned& acMessage) noexcept
{
    m_remoteDownedPlayers[acMessage.PlayerId] = acMessage.IsDowned;

    // If this notification is a party wipe signal while we are downed, immediately start 5s respawn.
    if (acMessage.IsPartyWipe && m_deathState == LocalDeathState::Downed)
    {
        spdlog::info("[DeathSystem] Party wipe received; starting 5s respawn.");
        Utils::ShowHudMessage("Party wiped! Respawning...");
        StartRespawning(PlayerCharacter::Get(), std::chrono::steady_clock::now());
        return;
    }

    Actor* pRemote = FindRemotePlayerActor(m_world, acMessage.PlayerId);
    if (!pRemote)
        return;

    if (acMessage.IsDowned)
    {
        m_remoteRecoveryChecks.erase(acMessage.PlayerId);
        // Ensure remote proxy visibly enters native bleedout kneel animation.
        pRemote->SetNoBleedoutRecovery(true);
        if (!pRemote->actorState.IsBleedingOut())
            pRemote->ForceActorValue(ActorValueOwner::ForceMode::DAMAGE, ActorValueInfo::kHealth, 0.f);
        BSFixedString bleedoutStart("BleedoutStart");
        pRemote->SendAnimationEvent(&bleedoutStart);
        spdlog::info("[DeathSystem] Remote player {:X} entered downed state (BleedoutStart sent, proxy bleedingOut={})",
                     acMessage.PlayerId, pRemote->actorState.IsBleedingOut());
    }
    else if (!acMessage.IsPartyWipe)
    {
        // Remote player was revived in place: unlock bleedout recovery and explicitly send BleedoutStop
        // so the proxy stands up even if actorState flags were out of sync.
        pRemote->SetNoBleedoutRecovery(false);
        const float cMaxHp = std::max(100.f, pRemote->GetActorPermanentValue(ActorValueInfo::kHealth));
        const float cTargetHp = DownedLogic::ComputeReviveHealth(cMaxHp);
        pRemote->ForceActorValue(ActorValueOwner::ForceMode::DAMAGE, ActorValueInfo::kHealth, cTargetHp);

        BSFixedString bleedoutStop("BleedoutStop");
        pRemote->SendAnimationEvent(&bleedoutStop);

        m_remoteRecoveryChecks[acMessage.PlayerId] = std::chrono::steady_clock::now() + 2s;
        spdlog::info("[DeathSystem] Remote player {:X} revived in place; unlocked proxy recovery + BleedoutStop (hp={:.1f})",
                     acMessage.PlayerId, cTargetHp);
    }
}

void PlayerService::OnNotifyRevivePlayer(const NotifyRevivePlayer& acMessage) noexcept
{
    if (m_deathState != LocalDeathState::Downed)
        return;

    if (!acMessage.Completed)
    {
        m_activeReviverName = (acMessage.ProgressPercent > 0) ? acMessage.ReviverName : String{};
        m_activeReviveProgress = acMessage.ProgressPercent;
        PushDownedHud(true, false);
        return;
    }

    spdlog::info("[DeathSystem] Revived by '{}' ({:X})", acMessage.ReviverName.c_str(), acMessage.ReviverPlayerId);
    BeginInPlaceRecovery(PlayerCharacter::Get(), acMessage.ReviverName, true);
}

void PlayerService::OnGridCellChangeEvent(const GridCellChangeEvent& acEvent) const noexcept
{
    uint32_t baseId = 0;
    uint32_t modId = 0;

    if (m_world.GetModSystem().GetServerModId(acEvent.WorldSpaceId, modId, baseId))
    {
        ShiftGridCellRequest request;
        request.WorldSpaceId = GameId(modId, baseId);
        request.PlayerCell = acEvent.PlayerCell;
        request.CenterCoords = acEvent.CenterCoords;
        request.Cells = acEvent.Cells;

        m_transport.Send(request);
    }
}

void PlayerService::OnCellChangeEvent(const CellChangeEvent& acEvent) const noexcept
{
    if (acEvent.WorldSpaceId)
    {
        EnterExteriorCellRequest message;
        message.CellId = acEvent.CellId;
        message.WorldSpaceId = acEvent.WorldSpaceId;
        message.CurrentCoords = acEvent.CurrentCoords;

        m_transport.Send(message);
    }
    else
    {
        EnterInteriorCellRequest message;
        message.CellId = acEvent.CellId;

        m_transport.Send(message);
    }
}

void PlayerService::OnPlayerDialogueEvent(const PlayerDialogueEvent& acEvent) const noexcept
{
    if (!m_transport.IsConnected())
        return;

    const auto& partyService = m_world.GetPartyService();
    if (!partyService.IsInParty())
        return;

    PlayerDialogueRequest request{};
    request.Text = acEvent.Text;

    m_transport.Send(request);
}

void PlayerService::OnPlayerLevelEvent(const PlayerLevelEvent& acEvent) const noexcept
{
    if (!m_transport.IsConnected())
        return;

    PlayerLevelRequest request{};
    request.NewLevel = PlayerCharacter::Get()->GetLevel();

    m_transport.Send(request);
}

void PlayerService::OnPartyJoinedEvent(const PartyJoinedEvent& acEvent) noexcept
{
    if (acEvent.IsLeader)
    {
        TESGlobal* pWorldEncountersEnabled = Cast<TESGlobal>(TESForm::GetById(0xB8EC1));
        pWorldEncountersEnabled->f = 1.f;
    }
}

void PlayerService::OnPartyLeftEvent(const PartyLeftEvent& acEvent) noexcept
{
    if (World::Get().GetTransport().IsConnected())
    {
        TESGlobal* pWorldEncountersEnabled = Cast<TESGlobal>(TESForm::GetById(0xB8EC1));
        pWorldEncountersEnabled->f = 0.f;
    }

    m_remoteDownedPlayers.clear();
    m_remoteRecoveryChecks.clear();
    m_holdRevive.Cancel();
    PushRevivePrompt(false, "", 0, false);

    // If the player leaves their party while downed, immediately fall back to 5s respawn.
    if (m_deathState == LocalDeathState::Downed)
    {
        spdlog::info("[DeathSystem] Left party while downed; starting 5s respawn.");
        StartRespawning(PlayerCharacter::Get(), std::chrono::steady_clock::now());
    }
}

void PlayerService::StartRespawning(PlayerCharacter* apPlayer, std::chrono::steady_clock::time_point aNow) noexcept
{
    m_deathState = LocalDeathState::Respawning;
    m_respawnDeadline = aNow + 5s;
    m_activeReviverName.clear();
    m_activeReviveProgress = 0;
    m_healRevive.Reset();
    PushDownedHud(false);
    FadeOutGame(true, true, 3.0f, true, 2.0f);

    if (apPlayer && apPlayer->GetActorValue(ActorValueInfo::kHealth) > 0.f)
        apPlayer->ForceActorValue(ActorValueOwner::ForceMode::DAMAGE, ActorValueInfo::kHealth, 0);
}

void PlayerService::BeginInPlaceRecovery(PlayerCharacter* apPlayer, const String& acReviverName, bool aNotifiedByServer) noexcept
{
    if (!apPlayer)
        return;

    m_deathState = LocalDeathState::RecoveringInPlace;
    m_recoveryStartTime = std::chrono::steady_clock::now();
    m_recoveryKnockFallbackSent = false;
    m_recoveryNotifiedByServer = aNotifiedByServer;
    m_activeReviverName.clear();
    m_activeReviveProgress = 0;
    m_healRevive.Reset();
    PushDownedHud(false);

    // Critical fix: unlock bleedout recovery BEFORE restoring HP so engine exits bleedout cleanly.
    apPlayer->SetNoBleedoutRecovery(false);

    const float cMaxHp = std::max(100.f, apPlayer->GetActorPermanentValue(ActorValueInfo::kHealth));
    const float cTargetHp = DownedLogic::ComputeReviveHealth(cMaxHp);
    apPlayer->ForceActorValue(ActorValueOwner::ForceMode::DAMAGE, ActorValueInfo::kHealth, cTargetHp);

    // Grant 3s invulnerability so the player is not downed again on the same frame.
    PlayerCharacter::SetGodMode(true);
    m_godmodeStart = true;
    m_godmodeDeadline = std::chrono::steady_clock::now() + 3s;

    if (!acReviverName.empty())
        Utils::ShowHudMessage(String(fmt::format("Revived by {}!", acReviverName.c_str())));

    spdlog::info("[DeathSystem] In-place recovery started (targetHp={:.1f}, maxHp={:.1f})", cTargetHp, cMaxHp);
}

void PlayerService::ReequipCachedMagic(PlayerCharacter* apPlayer) const noexcept
{
    if (!apPlayer)
        return;

    auto* pEquipManager = EquipManager::Get();
    TESForm* pSpell = TESForm::GetById(m_cachedMainSpellId);
    if (pSpell)
        pEquipManager->EquipSpell(apPlayer, pSpell, 0);
    pSpell = TESForm::GetById(m_cachedSecondarySpellId);
    if (pSpell)
        pEquipManager->EquipSpell(apPlayer, pSpell, 1);
    pSpell = TESForm::GetById(m_cachedPowerId);
    if (pSpell)
        pEquipManager->EquipShout(apPlayer, pSpell);
}

void PlayerService::SendRemoteDownedFlag(bool aDowned) const noexcept
{
    if (!m_transport.IsConnected())
        return;

    PlayerDownedRequest request{};
    request.IsDowned = aDowned;
    m_transport.Send(request);
}

bool PlayerService::CanUseReviveKeys() const noexcept
{
    if (!m_transport.IsConnected())
        return false;

    const auto& overlay = m_world.GetOverlayService();
    if (!overlay.GetInGame() || overlay.GetActive())
        return false;

    if (!IsGameWindowFocused())
        return false;

    if (UI* pUI = UI::Get())
    {
        static const BSFixedString s_blockedMenus[] = {
            BSFixedString("Journal Menu"),
            BSFixedString("InventoryMenu"),
            BSFixedString("MagicMenu"),
            BSFixedString("MapMenu"),
            BSFixedString("StatsMenu"),
            BSFixedString("Console"),
            BSFixedString("Dialogue Menu"),
            BSFixedString("ContainerMenu"),
            BSFixedString("BarterMenu"),
            BSFixedString("RaceSex Menu"),
            BSFixedString("Sleep/Wait Menu"),
        };
        for (const auto& menu : s_blockedMenus)
        {
            if (pUI->GetMenuOpen(menu))
                return false;
        }
    }

    return true;
}

String PlayerService::ResolvePlayerName(uint32_t aPlayerId, const char* apActorName) const noexcept
{
    if (apActorName && apActorName[0] != '\0')
        return apActorName;

    const auto& cPlayers = m_world.GetPartyService().GetPlayers();
    if (auto it = cPlayers.find(aPlayerId); it != cPlayers.end() && !it->second.empty())
        return it->second;

    return ("Prisoner (" + std::to_string(aPlayerId) + ")").c_str();
}

void PlayerService::PushDownedHud(bool aActive, bool aGivingUp) noexcept
{
    auto pApp = m_world.GetOverlayService().GetOverlayApp();
    if (!pApp)
        return;

    auto pArgs = CefListValue::Create();
    pArgs->SetBool(0, aActive);
    pArgs->SetDouble(1, m_bleedoutTimer.RemainingSeconds);
    pArgs->SetDouble(2, m_bleedoutTimer.MaxSeconds);
    pArgs->SetBool(3, aGivingUp);
    pArgs->SetString(4, m_activeReviverName.c_str());
    pArgs->SetInt(5, static_cast<int>(m_activeReviveProgress));
    pApp->ExecuteAsync("setDownedHud", pArgs);
}

void PlayerService::PushRevivePrompt(bool aVisible, const String& acTargetName, uint8_t aProgressPercent, bool aHolding) noexcept
{
    if (aVisible == m_lastPromptVisible && aProgressPercent == m_lastPromptProgress && aHolding == m_lastPromptHolding)
        return;

    m_lastPromptVisible = aVisible;
    m_lastPromptProgress = aProgressPercent;
    m_lastPromptHolding = aHolding;

    auto pApp = m_world.GetOverlayService().GetOverlayApp();
    if (!pApp)
        return;

    auto pArgs = CefListValue::Create();
    pArgs->SetBool(0, aVisible);
    pArgs->SetString(1, acTargetName.c_str());
    pArgs->SetInt(2, static_cast<int>(aProgressPercent));
    pArgs->SetBool(3, aHolding);
    pApp->ExecuteAsync("setRevivePrompt", pArgs);
}

void PlayerService::RunRespawnUpdates(float aDeltaSeconds) noexcept
{
    if (!m_isDeathSystemEnabled)
        return;

    PlayerCharacter* pPlayer = PlayerCharacter::Get();
    const auto cNow = std::chrono::steady_clock::now();

    if (m_deathState == LocalDeathState::RecoveringInPlace)
    {
        if (!pPlayer->actorState.IsBleedingOut())
        {
            pPlayer->SetNoBleedoutRecovery(true);
            ReequipCachedMagic(pPlayer);
            if (!m_recoveryNotifiedByServer)
                SendRemoteDownedFlag(false);
            m_recoveryNotifiedByServer = false;
            m_deathState = LocalDeathState::Alive;
            spdlog::info("[DeathSystem] In-place recovery complete; player standing.");
            return;
        }

        const auto cElapsed = cNow - m_recoveryStartTime;
        if (!m_recoveryKnockFallbackSent && cElapsed >= 1500ms)
        {
            m_recoveryKnockFallbackSent = true;
            BSFixedString bleedoutStop("BleedoutStop");
            pPlayer->SendAnimationEvent(&bleedoutStop);
            if (pPlayer->currentProcess)
                pPlayer->currentProcess->KnockExplosion(pPlayer, &pPlayer->position, 0.f);
            spdlog::warn("[DeathSystem] Recovery fallback triggered (BleedoutStop + KnockExplosion)");
        }
        else if (cElapsed >= 4s)
        {
            spdlog::warn("[DeathSystem] Recovery timed out after 4s; falling back to RespawnPlayer()");
            pPlayer->RespawnPlayer();
            m_transport.Send(PlayerRespawnRequest());
            ReequipCachedMagic(pPlayer);
            m_deathState = LocalDeathState::Alive;
        }
        return;
    }

    if (m_deathState == LocalDeathState::Alive)
    {
        if (!pPlayer->actorState.IsBleedingOut())
        {
            m_cachedMainSpellId = pPlayer->magicItems[0] ? pPlayer->magicItems[0]->formID : 0;
            m_cachedSecondarySpellId = pPlayer->magicItems[1] ? pPlayer->magicItems[1]->formID : 0;
            m_cachedPowerId = pPlayer->equippedShout ? pPlayer->equippedShout->formID : 0;
            return;
        }

        if (pPlayer->GetActorValue(ActorValueInfo::kHealth) > 0.f)
            pPlayer->ForceActorValue(ActorValueOwner::ForceMode::DAMAGE, ActorValueInfo::kHealth, 0);

        pPlayer->PayCrimeGoldToAllFactions();

        const auto& partyService = m_world.GetPartyService();
        const bool cHasPartyAllies = partyService.IsInParty() && partyService.GetPartyMembers().size() >= 2;

        if (!cHasPartyAllies)
        {
            spdlog::info("[DeathSystem] Local player downed (solo or 1-member party); starting 5s respawn.");
            StartRespawning(pPlayer, cNow);
            return;
        }

        m_deathState = LocalDeathState::Downed;
        m_bleedoutTimer.Reset(DownedLogic::kDefaultBleedoutSeconds);
        m_healRevive.Reset();
        m_activeReviverName.clear();
        m_activeReviveProgress = 0;
        m_lastHudPush = {};

        SendRemoteDownedFlag(true);
        PushDownedHud(true, false);
        spdlog::info("[DeathSystem] Local player entered party bleedout ({:.0f}s timer).", m_bleedoutTimer.MaxSeconds);
        return;
    }

    if (m_deathState == LocalDeathState::Downed)
    {
        // Safety fallback if player somehow left bleedout locally without going through recovery.
        if (!pPlayer->actorState.IsBleedingOut())
        {
            SendRemoteDownedFlag(false);
            PushDownedHud(false);
            m_deathState = LocalDeathState::Alive;
            return;
        }

        bool holdingGiveUp = false;
#ifdef _WIN32
        if (CanUseReviveKeys())
            holdingGiveUp = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
#endif

        if (m_bleedoutTimer.Update(aDeltaSeconds, holdingGiveUp))
        {
            spdlog::info("[DeathSystem] Bleedout timer expired (giveUp={}); starting 5s respawn.", holdingGiveUp);
            SendRemoteDownedFlag(false);
            StartRespawning(pPlayer, cNow);
            return;
        }

        if (cNow - m_lastHudPush >= 100ms)
        {
            m_lastHudPush = cNow;
            PushDownedHud(true, holdingGiveUp);
        }
        return;
    }

    if (m_deathState == LocalDeathState::Respawning && cNow >= m_respawnDeadline)
    {
        pPlayer->RespawnPlayer();

        m_transport.Send(PlayerRespawnRequest());

        m_deathState = LocalDeathState::Alive;
        ReequipCachedMagic(pPlayer);

        m_knockdownDeadline = std::chrono::steady_clock::now() + 1500ms;
        m_knockdownStart = true;
        spdlog::info("[DeathSystem] RespawnPlayer() completed; scheduling knockdown/godmode.");
    }
}

void PlayerService::RunReviveChannelUpdates(float aDeltaSeconds) noexcept
{
    if (!m_isDeathSystemEnabled || m_deathState != LocalDeathState::Alive || !m_world.GetPartyService().IsInParty())
    {
        if (m_holdRevive.TargetPlayerId != 0)
        {
            RevivePlayerRequest cancel{};
            cancel.TargetPlayerId = m_holdRevive.TargetPlayerId;
            cancel.ProgressPercent = 0;
            cancel.Completed = false;
            m_transport.Send(cancel);
            m_holdRevive.Cancel();
        }
        PushRevivePrompt(false, "", 0, false);
        return;
    }

    PlayerCharacter* pLocal = PlayerCharacter::Get();
    if (!pLocal || pLocal->actorState.IsBleedingOut())
    {
        m_holdRevive.Cancel();
        PushRevivePrompt(false, "", 0, false);
        return;
    }

    const auto& members = m_world.GetPartyService().GetPartyMembers();
    uint32_t bestTargetId = 0;
    String bestName{};
    const float cMaxDist = (m_holdRevive.TargetPlayerId != 0) ? DownedLogic::kReviveHoldRangeUnits : DownedLogic::kReviveStartRangeUnits;
    float bestDistSq = cMaxDist * cMaxDist;

    auto view = m_world.view<PlayerComponent, FormIdComponent>();
    for (const auto entity : view)
    {
        const uint32_t cPlayerId = view.get<PlayerComponent>(entity).Id;
        if (!IsRemotePlayerDowned(cPlayerId))
            continue;
        if (std::find(members.begin(), members.end(), cPlayerId) == members.end())
            continue;

        Actor* pRemote = Cast<Actor>(TESForm::GetById(view.get<FormIdComponent>(entity).Id));
        if (!pRemote || pRemote == pLocal || pRemote->parentCell != pLocal->parentCell)
            continue;

        const float dx = pRemote->position.x - pLocal->position.x;
        const float dy = pRemote->position.y - pLocal->position.y;
        const float dz = pRemote->position.z - pLocal->position.z;
        const float cDistSq = dx * dx + dy * dy + dz * dz;
        if (cDistSq <= bestDistSq)
        {
            bestDistSq = cDistSq;
            bestTargetId = cPlayerId;
            bestName = ResolvePlayerName(cPlayerId, pRemote->GetName());
        }
    }

    if (bestTargetId == 0)
    {
        if (m_holdRevive.TargetPlayerId != 0)
        {
            RevivePlayerRequest cancel{};
            cancel.TargetPlayerId = m_holdRevive.TargetPlayerId;
            cancel.ProgressPercent = 0;
            cancel.Completed = false;
            m_transport.Send(cancel);
            m_holdRevive.Cancel();
        }
        PushRevivePrompt(false, "", 0, false);
        return;
    }

    const bool cCanUseKeys = CanUseReviveKeys();
    bool holdingE = false;
#ifdef _WIN32
    if (cCanUseKeys)
        holdingE = (GetAsyncKeyState('E') & 0x8000) != 0;
#endif

    const uint32_t cPrevTarget = m_holdRevive.TargetPlayerId;
    const bool cCompleted = m_holdRevive.Update(bestTargetId, aDeltaSeconds, holdingE, cCanUseKeys);
    const uint8_t cProgress = m_holdRevive.GetProgressPercent();
    const auto cNow = std::chrono::steady_clock::now();

    if (cCompleted)
    {
        RevivePlayerRequest req{};
        req.TargetPlayerId = bestTargetId;
        req.ProgressPercent = 100;
        req.Completed = true;
        m_transport.Send(req);

        m_remoteDownedPlayers[bestTargetId] = false;
        m_holdRevive.Cancel();
        PushRevivePrompt(false, "", 0, false);
        Utils::ShowHudMessage(String(fmt::format("Revived {}!", bestName.c_str())));
        spdlog::info("[DeathSystem] Hold-E revive completed for {:X} ('{}')", bestTargetId, bestName.c_str());
        return;
    }

    if (holdingE)
    {
        if (cNow - m_lastReviveSend >= 150ms)
        {
            m_lastReviveSend = cNow;
            RevivePlayerRequest req{};
            req.TargetPlayerId = bestTargetId;
            req.ProgressPercent = cProgress;
            req.Completed = false;
            m_transport.Send(req);
        }
    }
    else if (cPrevTarget != 0)
    {
        RevivePlayerRequest cancel{};
        cancel.TargetPlayerId = cPrevTarget;
        cancel.ProgressPercent = 0;
        cancel.Completed = false;
        m_transport.Send(cancel);
    }

    if (bestTargetId != m_lastPromptTargetId)
        m_lastPromptVisible = false;
    m_lastPromptTargetId = bestTargetId;
    PushRevivePrompt(true, bestName, cProgress, holdingE);
}

void PlayerService::RunRemoteDownedVisualChecks() noexcept
{
    if (m_remoteRecoveryChecks.empty())
        return;

    const auto cNow = std::chrono::steady_clock::now();
    for (auto it = m_remoteRecoveryChecks.begin(); it != m_remoteRecoveryChecks.end();)
    {
        const uint32_t cPlayerId = it->first;
        Actor* pRemote = FindRemotePlayerActor(m_world, cPlayerId);
        if (!pRemote)
        {
            it = m_remoteRecoveryChecks.erase(it);
            continue;
        }

        if (!pRemote->actorState.IsBleedingOut())
        {
            pRemote->SetNoBleedoutRecovery(true);
            it = m_remoteRecoveryChecks.erase(it);
            continue;
        }

        if (cNow >= it->second)
        {
            // Safety net: remote proxy remained stuck kneeling after revive; ask server to respawn proxy.
            if (auto serverId = FindRemotePlayerServerId(m_world, cPlayerId))
            {
                RequestRespawn req{};
                req.ActorId = *serverId;
                m_transport.Send(req);
                spdlog::warn("[DeathSystem] Remote proxy {:X} stayed kneeling >2s after revive; requesting proxy respawn (serverId={:X})",
                             cPlayerId, *serverId);
            }
            pRemote->SetNoBleedoutRecovery(true);
            it = m_remoteRecoveryChecks.erase(it);
            continue;
        }

        ++it;
    }
}

void PlayerService::RunPostDeathUpdates() noexcept
{
    if (!m_isDeathSystemEnabled)
        return;

    // If a player dies in ragdoll, it gets stuck.
    // This code ragdolls the player again upon respawning.
    // It also makes the player invincible for 10 seconds.
    const auto cNow = std::chrono::steady_clock::now();
    if (m_knockdownStart && cNow >= m_knockdownDeadline)
    {
        PlayerCharacter* pPlayer = PlayerCharacter::Get();

        PlayerCharacter::SetGodMode(true);
        m_godmodeStart = true;

        pPlayer->currentProcess->KnockExplosion(pPlayer, &pPlayer->position, 0.f);

        FadeOutGame(false, true, 0.5f, true, 2.f);

        m_godmodeDeadline = std::chrono::steady_clock::now() + 10s;
        m_knockdownStart = false;
    }

    if (m_godmodeStart && cNow >= m_godmodeDeadline)
    {
        PlayerCharacter::SetGodMode(false);

        m_godmodeStart = false;
    }
}

void PlayerService::RunDifficultyUpdates() const noexcept
{
    if (!m_transport.IsConnected())
        return;

    PlayerCharacter::Get()->SetDifficulty(m_serverDifficulty);
}

void PlayerService::RunLevelUpdates() const noexcept
{
    static std::chrono::steady_clock::time_point lastSendTimePoint;
    constexpr auto cDelayBetweenUpdates = 1000ms;

    const auto now = std::chrono::steady_clock::now();
    if (now - lastSendTimePoint < cDelayBetweenUpdates)
        return;

    lastSendTimePoint = now;

    static uint16_t oldLevel = PlayerCharacter::Get()->GetLevel();

    uint16_t newLevel = PlayerCharacter::Get()->GetLevel();
    if (newLevel != oldLevel)
    {
        PlayerLevelRequest request{};
        request.NewLevel = newLevel;

        m_transport.Send(request);

        oldLevel = newLevel;
    }
}

void PlayerService::RunBeastFormDetection() const noexcept
{
    static uint32_t lastRaceFormID = 0;
    static bool s_wasRaceSexMenuOpen = false;
    static std::chrono::steady_clock::time_point lastSendTimePoint;
    constexpr auto cDelayBetweenUpdates = 250ms;

    const auto now = std::chrono::steady_clock::now();
    if (now - lastSendTimePoint < cDelayBetweenUpdates)
        return;

    lastSendTimePoint = now;

    // Re-sync player appearance + FaceTints to other players when closing showracemenu while connected.
    if (UI* pUI = UI::Get())
    {
        const bool cIsOpen = pUI->GetMenuOpen(BSFixedString("RaceSex Menu"));
        if (s_wasRaceSexMenuOpen && !cIsOpen && m_transport.IsConnected())
        {
            spdlog::info("[FaceGen] RaceSex Menu closed while connected; triggering live appearance re-sync");
            m_world.GetDispatcher().trigger(BeastFormChangeEvent());
        }
        s_wasRaceSexMenuOpen = cIsOpen;
    }

    PlayerCharacter* pPlayer = PlayerCharacter::Get();
    if (!pPlayer->race)
        return;

    if (pPlayer->race->formID == lastRaceFormID)
        return;

    if (pPlayer->race->formID == 0x200283A || pPlayer->race->formID == 0xCDD84)
        m_world.GetDispatcher().trigger(BeastFormChangeEvent());

    lastRaceFormID = pPlayer->race->formID;
}

void PlayerService::ToggleDeathSystem(bool aSet) noexcept
{
    m_isDeathSystemEnabled = aSet;

    PlayerCharacter::Get()->SetPlayerRespawnMode(aSet);
}
