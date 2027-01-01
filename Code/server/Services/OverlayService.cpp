#include <GameServer.h>

#include <Services/OverlayService.h>
#include <Services/UniqueItemFilter.h>

#include <ChatMessageTypes.h>

#include <Messages/NotifyChatMessageBroadcast.h>
#include <Messages/SendChatMessageRequest.h>
#include <Messages/PlayerDialogueRequest.h>
#include <Messages/NotifyPlayerDialogue.h>
#include <Messages/TeleportRequest.h>
#include <Messages/NotifyTeleport.h>
#include <Messages/RequestPlayerHealthUpdate.h>
#include <Messages/NotifyPlayerHealthUpdate.h>
#include <Messages/NotifyInventoryChanges.h>
#include <Messages/NotifyTeachSpell.h>
#include <Messages/NotifyTradeState.h>
#include <Messages/NotifySpellTeach.h>
#include <Components.h>
#include <cctype>
#include <cstdlib>
#include <sstream>

#include "Game/Player.h"

#include <regex>


OverlayService::OverlayService(World& aWorld, entt::dispatcher& aDispatcher)
    : m_world(aWorld)
{
    m_chatMessageConnection = aDispatcher.sink<PacketEvent<SendChatMessageRequest>>().connect<&OverlayService::HandleChatMessage>(this);
    m_playerDialogueConnection = aDispatcher.sink<PacketEvent<PlayerDialogueRequest>>().connect<&OverlayService::OnPlayerDialogue>(this);
    m_teleportConnection = aDispatcher.sink<PacketEvent<TeleportRequest>>().connect<&OverlayService::OnTeleport>(this);
    m_playerHealthConnection = aDispatcher.sink<PacketEvent<RequestPlayerHealthUpdate>>().connect<&OverlayService::OnPlayerHealthUpdate>(this);
    m_playerLeaveConnection = aDispatcher.sink<PlayerLeaveEvent>().connect<&OverlayService::OnPlayerLeave>(this);
    m_tradeActionConnection = aDispatcher.sink<PacketEvent<TradeActionRequest>>().connect<&OverlayService::OnTradeAction>(this);
    m_spellTeachActionConnection = aDispatcher.sink<PacketEvent<SpellTeachActionRequest>>().connect<&OverlayService::OnSpellTeachAction>(this);
}

void sendPlayerMessage(const ChatMessageType acType, const String acContent, Player* aSendingPlayer) noexcept
{
    NotifyChatMessageBroadcast notifyMessage{};

    std::regex escapeHtml{"<[^>]+>\\s+(?=<)|<[^>]+>"};
    notifyMessage.MessageType = acType;
    notifyMessage.PlayerName = std::regex_replace(aSendingPlayer->GetUsername(), escapeHtml, "");
    notifyMessage.ChatMessage = std::regex_replace(acContent, escapeHtml, "");

    auto character = aSendingPlayer->GetCharacter();

    switch (notifyMessage.MessageType)
    {
    case kGlobalChat: GameServer::Get()->SendToPlayers(notifyMessage); break;

    case kSystemMessage: spdlog::error("PlayerId {} attempted to send a System Message.", aSendingPlayer->GetId()); break;

    case kPlayerDialogue: GameServer::Get()->SendToParty(notifyMessage, aSendingPlayer->GetParty()); break;

    case kPartyChat: GameServer::Get()->SendToParty(notifyMessage, aSendingPlayer->GetParty()); break;

    case kLocalChat:
        if (character)
        {
            if (!GameServer::Get()->SendToPlayersInRange(notifyMessage, *character))
                spdlog::error("{}: SendToPlayersInRange failed", __FUNCTION__);
        }
        break;
    default: spdlog::error("{} is not a known MessageType", static_cast<uint64_t>(notifyMessage.MessageType)); break;
    }
}

void OverlayService::HandleChatMessage(const PacketEvent<SendChatMessageRequest>& acMessage) const noexcept
{
    const String& cText = acMessage.Packet.ChatMessage;

    if (cText == "/inv" || cText.rfind("/give ", 0) == 0 || cText.rfind("/teach ", 0) == 0)
    {
        auto sendSys = [pPlayer = acMessage.pPlayer](const char* apTag, const String& acMsg) {
            NotifyChatMessageBroadcast reply{};
            reply.MessageType = ChatMessageType::kSystemMessage;
            reply.PlayerName = apTag;
            reply.ChatMessage = acMsg;
            pPlayer->Send(reply);
        };
        auto findTargetPlayer = [this](const String& acName) -> Player* {
            for (Player* pPlayer : m_world.GetPlayerManager())
            {
                const String& cUsername = pPlayer->GetUsername();
                if (cUsername.size() != acName.size())
                    continue;
                bool match = true;
                for (size_t i = 0; i < cUsername.size(); ++i)
                {
                    if (std::tolower(static_cast<unsigned char>(cUsername[i])) != std::tolower(static_cast<unsigned char>(acName[i])))
                    {
                        match = false;
                        break;
                    }
                }
                if (match)
                    return pPlayer;
            }
            return nullptr;
        };

        auto senderChar = acMessage.pPlayer->GetCharacter();
        if (!senderChar)
        {
            sendSys("[Transfer]", "Your character is not loaded yet.");
            return;
        }

        if (cText == "/inv")
        {
            const auto* pInv = m_world.try_get<InventoryComponent>(*senderChar);
            if (!pInv || pInv->Content.Entries.empty())
            {
                sendSys("[Inv]", "No synced items found in your inventory.");
                return;
            }

            std::ostringstream oss;
            oss << "Items (baseId x count): ";
            size_t shown = 0;
            for (const auto& entry : pInv->Content.Entries)
            {
                if (entry.Count <= 0)
                    continue;
                if (shown > 0)
                    oss << ", ";
                oss << std::hex << std::uppercase << entry.BaseId.BaseId << std::dec << "x" << entry.Count;
                if (++shown >= 15)
                    break;
            }
            sendSys("[Inv]", oss.str().c_str());
            return;
        }

        if (cText.rfind("/give ", 0) == 0)
        {
            std::istringstream iss(cText.c_str() + 6);
            std::string targetName;
            std::string hexIdStr;
            int32_t count = 1;
            if (!(iss >> targetName >> hexIdStr) || (iss >> count && (count <= 0 || count > 10000)))
            {
                sendSys("[Transfer]", "Usage: /give <player> <baseIdHex> [count]");
                return;
            }

            char* pEnd = nullptr;
            const unsigned long parsedId = std::strtoul(hexIdStr.c_str(), &pEnd, 16);
            if (!pEnd || *pEnd != '\0' || parsedId == 0)
            {
                sendSys("[Transfer]", "Invalid hex item BaseId.");
                return;
            }
            const uint32_t baseId = static_cast<uint32_t>(parsedId);

            Player* pTarget = findTargetPlayer(targetName.c_str());
            if (!pTarget || pTarget == acMessage.pPlayer)
            {
                sendSys("[Transfer]", "Target player not found (or cannot target yourself).");
                return;
            }

            auto targetChar = pTarget->GetCharacter();
            if (!targetChar)
            {
                sendSys("[Transfer]", "Target player character is not loaded.");
                return;
            }

            auto* pSenderInv = m_world.try_get<InventoryComponent>(*senderChar);
            auto* pTargetInv = m_world.try_get<InventoryComponent>(*targetChar);
            const auto* pSenderOwner = m_world.try_get<OwnerComponent>(*senderChar);
            const auto* pTargetOwner = m_world.try_get<OwnerComponent>(*targetChar);
            if (!pSenderInv || !pTargetInv || !pSenderOwner || !pTargetOwner)
            {
                sendSys("[Transfer]", "Inventory state is unavailable for one of the players.");
                return;
            }

            Inventory::Entry* pFound = nullptr;
            for (auto& entry : pSenderInv->Content.Entries)
            {
                if (entry.BaseId.BaseId == baseId && entry.Count >= count)
                {
                    pFound = &entry;
                    break;
                }
            }

            if (!pFound)
            {
                sendSys("[Transfer]", "You do not have enough of that item in your synced inventory.");
                return;
            }

            if (IsProtectedUniqueItem(*pFound))
            {
                sendSys("[Transfer]", "Quest and unique items cannot be transferred between players.");
                return;
            }

            Inventory::Entry removeEntry = *pFound;
            removeEntry.Count = -count;
            Inventory::Entry addEntry = *pFound;
            addEntry.Count = count;

            pSenderInv->Content.AddOrRemoveEntry(removeEntry);
            pTargetInv->Content.AddOrRemoveEntry(addEntry);

            NotifyInventoryChanges notifySender{};
            notifySender.ServerId = static_cast<uint32_t>(*senderChar);
            notifySender.OwnershipEpoch = pSenderOwner->OwnershipEpoch;
            notifySender.Item = removeEntry;
            notifySender.Drop = false;
            acMessage.pPlayer->Send(notifySender);

            NotifyInventoryChanges notifyTarget{};
            notifyTarget.ServerId = static_cast<uint32_t>(*targetChar);
            notifyTarget.OwnershipEpoch = pTargetOwner->OwnershipEpoch;
            notifyTarget.Item = addEntry;
            notifyTarget.Drop = false;
            pTarget->Send(notifyTarget);

            std::ostringstream oss;
            oss << "Transferred " << count << "x " << std::hex << std::uppercase << baseId << std::dec << " to " << pTarget->GetUsername().c_str();
            sendSys("[Transfer]", oss.str().c_str());

            NotifyChatMessageBroadcast targetNotice{};
            targetNotice.MessageType = ChatMessageType::kSystemMessage;
            targetNotice.PlayerName = "[Transfer]";
            std::ostringstream toss;
            toss << "Received " << count << "x " << std::hex << std::uppercase << baseId << std::dec << " from " << acMessage.pPlayer->GetUsername().c_str();
            targetNotice.ChatMessage = toss.str().c_str();
            pTarget->Send(targetNotice);
            return;
        }

        if (cText.rfind("/teach ", 0) == 0)
        {
            std::istringstream iss(cText.c_str() + 7);
            std::string targetName;
            std::string hexSpellStr;
            if (!(iss >> targetName >> hexSpellStr))
            {
                sendSys("[Spell]", "Usage: /teach <player> <spellFormIdHex>");
                return;
            }

            char* pEnd = nullptr;
            const unsigned long parsedSpellId = std::strtoul(hexSpellStr.c_str(), &pEnd, 16);
            if (!pEnd || *pEnd != '\0' || parsedSpellId == 0)
            {
                sendSys("[Spell]", "Invalid hex spell FormId.");
                return;
            }
            const uint32_t spellId = static_cast<uint32_t>(parsedSpellId);

            Player* pTarget = findTargetPlayer(targetName.c_str());
            if (!pTarget || pTarget == acMessage.pPlayer)
            {
                sendSys("[Spell]", "Target player not found (or cannot target yourself).");
                return;
            }

            NotifyTeachSpell notify{};
            notify.SpellId = GameId{0, spellId};
            notify.TeacherPlayerId = acMessage.pPlayer->GetId();
            notify.TeacherName = acMessage.pPlayer->GetUsername();
            pTarget->Send(notify);

            std::ostringstream oss;
            oss << "Taught spell " << std::hex << std::uppercase << spellId << std::dec << " to " << pTarget->GetUsername().c_str();
            sendSys("[Spell]", oss.str().c_str());

            NotifyChatMessageBroadcast targetNotice{};
            targetNotice.MessageType = ChatMessageType::kSystemMessage;
            targetNotice.PlayerName = "[Spell]";
            std::ostringstream toss;
            toss << acMessage.pPlayer->GetUsername().c_str() << " taught you spell " << std::hex << std::uppercase << spellId;
            targetNotice.ChatMessage = toss.str().c_str();
            pTarget->Send(targetNotice);
            return;
        }
    }

    auto [canceled, reason] = m_world.GetScriptService().HandleChatMessage(*acMessage.pPlayer->GetCharacter(), acMessage.Packet.ChatMessage);
    if (canceled)
        return;

    sendPlayerMessage(acMessage.Packet.MessageType, acMessage.Packet.ChatMessage, acMessage.pPlayer);
}

void OverlayService::OnPlayerDialogue(const PacketEvent<PlayerDialogueRequest>& acMessage) const noexcept
{
    sendPlayerMessage(kPlayerDialogue, acMessage.Packet.Text, acMessage.pPlayer);
}

void OverlayService::OnTeleport(const PacketEvent<TeleportRequest>& acMessage) const noexcept
{
    Player* pTargetPlayer = m_world.GetPlayerManager().GetById(acMessage.Packet.PlayerId);
    if (!pTargetPlayer)
        return;

    NotifyTeleport response{};

    auto character = pTargetPlayer->GetCharacter();
    if (character)
    {
        const auto* pMovementComponent = m_world.try_get<MovementComponent>(*character);
        if (pMovementComponent)
        {
            const auto& cellComponent = pTargetPlayer->GetCellComponent();
            response.CellId = cellComponent.Cell;
            response.Position = pMovementComponent->Position;
            response.WorldSpaceId = cellComponent.WorldSpaceId;
        }
    }

    acMessage.pPlayer->Send(response);
}

void OverlayService::OnPlayerHealthUpdate(const PacketEvent<RequestPlayerHealthUpdate>& acMessage) const noexcept
{
    NotifyPlayerHealthUpdate notify{};
    notify.PlayerId = acMessage.pPlayer->GetId();
    notify.Percentage = acMessage.Packet.Percentage;

    GameServer::Get()->SendToParty(notify, acMessage.pPlayer->GetParty(), acMessage.GetSender());
}

void OverlayService::OnPlayerLeave(const PlayerLeaveEvent& acEvent) noexcept
{
    if (!acEvent.pPlayer)
        return;

    const uint32_t cPlayerId = acEvent.pPlayer->GetId();
    CancelTradeForPlayer(cPlayerId, "Partner disconnected.");
    m_pendingSpellTeaches.erase(cPlayerId);
}

bool OverlayService::ArePlayersNear(const Player* apA, const Player* apB, float aMaxDist) const noexcept
{
    if (!apA || !apB || apA == apB)
        return false;

    const auto charA = apA->GetCharacter();
    const auto charB = apB->GetCharacter();
    if (!charA || !charB)
        return false;

    const auto& cellA = apA->GetCellComponent();
    const auto& cellB = apB->GetCellComponent();
    if (cellA.Cell != cellB.Cell || cellA.WorldSpaceId != cellB.WorldSpaceId)
        return false;

    const auto* pMoveA = m_world.try_get<MovementComponent>(*charA);
    const auto* pMoveB = m_world.try_get<MovementComponent>(*charB);
    if (!pMoveA || !pMoveB)
        return false;

    const float dx = pMoveA->Position.x - pMoveB->Position.x;
    const float dy = pMoveA->Position.y - pMoveB->Position.y;
    const float dz = pMoveA->Position.z - pMoveB->Position.z;
    return (dx * dx + dy * dy + dz * dz) <= (aMaxDist * aMaxDist);
}

void OverlayService::SendTradeState(const TradeSession& acSession, uint8_t aStateInitiator, uint8_t aStateTarget, const String& acMsg) const noexcept
{
    Player* pInitiator = m_world.GetPlayerManager().GetById(acSession.InitiatorId);
    Player* pTarget = m_world.GetPlayerManager().GetById(acSession.TargetId);

    if (pInitiator)
    {
        NotifyTradeState msg{};
        msg.State = aStateInitiator;
        msg.PartnerPlayerId = acSession.TargetId;
        msg.PartnerName = pTarget ? pTarget->GetUsername() : "";
        msg.StatusMessage = acMsg;
        msg.MyGold = acSession.Initiator.Gold;
        msg.PartnerGold = acSession.Target.Gold;
        msg.MyReady = acSession.Initiator.Ready;
        msg.PartnerReady = acSession.Target.Ready;
        msg.MyConfirmed = acSession.Initiator.Confirmed;
        msg.PartnerConfirmed = acSession.Target.Confirmed;
        msg.MyItems = acSession.Initiator.Items;
        msg.PartnerItems = acSession.Target.Items;
        pInitiator->Send(msg);
    }

    if (pTarget)
    {
        NotifyTradeState msg{};
        msg.State = aStateTarget;
        msg.PartnerPlayerId = acSession.InitiatorId;
        msg.PartnerName = pInitiator ? pInitiator->GetUsername() : "";
        msg.StatusMessage = acMsg;
        msg.MyGold = acSession.Target.Gold;
        msg.PartnerGold = acSession.Initiator.Gold;
        msg.MyReady = acSession.Target.Ready;
        msg.PartnerReady = acSession.Initiator.Ready;
        msg.MyConfirmed = acSession.Target.Confirmed;
        msg.PartnerConfirmed = acSession.Initiator.Confirmed;
        msg.MyItems = acSession.Target.Items;
        msg.PartnerItems = acSession.Initiator.Items;
        pTarget->Send(msg);
    }
}

void OverlayService::CancelTradeForPlayer(uint32_t aPlayerId, const String& acReason) noexcept
{
    const auto mapIt = m_playerToSession.find(aPlayerId);
    if (mapIt == m_playerToSession.end())
        return;

    const uint32_t cSessionId = mapIt->second;
    const auto sessionIt = m_tradeSessions.find(cSessionId);
    if (sessionIt != m_tradeSessions.end())
    {
        const TradeSession copy = sessionIt->second;
        m_playerToSession.erase(copy.InitiatorId);
        m_playerToSession.erase(copy.TargetId);
        m_tradeSessions.erase(sessionIt);
        SendTradeState(copy, NotifyTradeState::kClosed, NotifyTradeState::kClosed, acReason);
    }
    else
    {
        m_playerToSession.erase(mapIt);
    }
}

void OverlayService::OnTradeAction(const PacketEvent<TradeActionRequest>& acMessage) noexcept
{
    const auto& req = acMessage.Packet;
    Player* pSender = acMessage.pPlayer;
    if (!pSender)
        return;

    const uint32_t cSenderId = pSender->GetId();
    auto sendError = [pSender](const String& acMsg) {
        NotifyTradeState msg{};
        msg.State = NotifyTradeState::kError;
        msg.StatusMessage = acMsg;
        pSender->Send(msg);
    };

    if (req.Action == TradeActionRequest::kOpen)
    {
        Player* pTarget = m_world.GetPlayerManager().GetById(req.TargetPlayerId);
        if (!pTarget || pTarget == pSender)
        {
            sendError("Player not found.");
            return;
        }
        if (!ArePlayersNear(pSender, pTarget, 500.f))
        {
            sendError("You must be closer to that player to trade.");
            return;
        }
        if (m_playerToSession.contains(cSenderId) || m_playerToSession.contains(req.TargetPlayerId))
        {
            sendError("One of the players is already in a trade.");
            return;
        }

        const uint32_t cSessionId = m_nextTradeSessionId++;
        TradeSession session{};
        session.InitiatorId = cSenderId;
        session.TargetId = req.TargetPlayerId;
        session.Initiator.PlayerId = cSenderId;
        session.Target.PlayerId = req.TargetPlayerId;

        m_playerToSession[cSenderId] = cSessionId;
        m_playerToSession[req.TargetPlayerId] = cSessionId;
        m_tradeSessions[cSessionId] = session;

        SendTradeState(session, NotifyTradeState::kPendingOutgoing, NotifyTradeState::kPendingIncoming, "");
        return;
    }

    if (req.Action == TradeActionRequest::kCancel || req.Action == TradeActionRequest::kDeclineInvite)
    {
        CancelTradeForPlayer(cSenderId, req.Action == TradeActionRequest::kDeclineInvite ? "Trade declined." : "Trade cancelled.");
        return;
    }

    const auto mapIt = m_playerToSession.find(cSenderId);
    if (mapIt == m_playerToSession.end())
    {
        sendError("No active trade session.");
        return;
    }

    const uint32_t cSessionId = mapIt->second;
    const auto sessionIt = m_tradeSessions.find(cSessionId);
    if (sessionIt == m_tradeSessions.end())
    {
        m_playerToSession.erase(mapIt);
        return;
    }

    TradeSession& session = sessionIt.value();
    const bool cIsInitiator = (cSenderId == session.InitiatorId);
    TradeSide& mySide = cIsInitiator ? session.Initiator : session.Target;
    TradeSide& otherSide = cIsInitiator ? session.Target : session.Initiator;

    if (req.Action == TradeActionRequest::kAcceptInvite)
    {
        if (cIsInitiator || session.Accepted)
            return;

        Player* pInitiator = m_world.GetPlayerManager().GetById(session.InitiatorId);
        if (!ArePlayersNear(pSender, pInitiator, 500.f))
        {
            CancelTradeForPlayer(cSenderId, "Too far away to trade.");
            return;
        }

        session.Accepted = true;
        SendTradeState(session, NotifyTradeState::kActive, NotifyTradeState::kActive, "");
        return;
    }

    if (!session.Accepted)
        return;

    if (req.Action == TradeActionRequest::kUpdateOffer)
    {
        mySide.Gold = req.GoldOffer;
        mySide.Items = req.Items;
        if (mySide.Items.size() > 12)
            mySide.Items.resize(12);

        // Anti-scam: any offer change resets Ready and Confirm for both players.
        mySide.Ready = false;
        otherSide.Ready = false;
        mySide.Confirmed = false;
        otherSide.Confirmed = false;

        SendTradeState(session, NotifyTradeState::kActive, NotifyTradeState::kActive, "");
        return;
    }

    if (req.Action == TradeActionRequest::kSetReady)
    {
        mySide.Ready = req.Ready;
        if (!mySide.Ready)
        {
            mySide.Confirmed = false;
            otherSide.Confirmed = false;
        }
        SendTradeState(session, NotifyTradeState::kActive, NotifyTradeState::kActive, "");
        return;
    }

    if (req.Action == TradeActionRequest::kConfirm)
    {
        if (!mySide.Ready || !otherSide.Ready)
            return;

        mySide.Confirmed = true;
        if (!otherSide.Confirmed)
        {
            SendTradeState(session, NotifyTradeState::kActive, NotifyTradeState::kActive, "Waiting for partner confirmation...");
            return;
        }

        Player* pInit = m_world.GetPlayerManager().GetById(session.InitiatorId);
        Player* pTarg = m_world.GetPlayerManager().GetById(session.TargetId);
        if (!pInit || !pTarg || !ArePlayersNear(pInit, pTarg, 500.f))
        {
            CancelTradeForPlayer(cSenderId, "Trade failed: players are no longer nearby.");
            return;
        }

        auto charInit = pInit->GetCharacter();
        auto charTarg = pTarg->GetCharacter();
        if (!charInit || !charTarg)
        {
            CancelTradeForPlayer(cSenderId, "Trade failed: character unavailable.");
            return;
        }

        auto* pInvInit = m_world.try_get<InventoryComponent>(*charInit);
        auto* pInvTarg = m_world.try_get<InventoryComponent>(*charTarg);
        const auto* pOwnInit = m_world.try_get<OwnerComponent>(*charInit);
        const auto* pOwnTarg = m_world.try_get<OwnerComponent>(*charTarg);
        if (!pInvInit || !pInvTarg || !pOwnInit || !pOwnTarg)
        {
            CancelTradeForPlayer(cSenderId, "Trade failed: inventory unavailable.");
            return;
        }

        auto buildTransfers = [](const TradeSide& acSide, const InventoryComponent& acInv, Vector<Inventory::Entry>& aOut) -> bool {
            aOut.clear();
            auto findAndCheck = [&acInv](uint32_t aBaseId, int32_t aNeeded, Inventory::Entry& aTemplate) -> bool {
                int32_t available = 0;
                bool found = false;
                for (const auto& entry : acInv.Content.Entries)
                {
                    if (entry.BaseId.BaseId == aBaseId && entry.Count > 0)
                    {
                        if (!found)
                        {
                            aTemplate = entry;
                            found = true;
                        }
                        available += entry.Count;
                    }
                }
                return found && available >= aNeeded;
            };

            for (const auto& item : acSide.Items)
            {
                if (item.Count <= 0)
                    continue;
                Inventory::Entry tmpl{};
                if (!findAndCheck(item.BaseId.BaseId, item.Count, tmpl))
                    return false;
                tmpl.Count = item.Count;
                aOut.push_back(tmpl);
            }

            if (acSide.Gold > 0)
            {
                Inventory::Entry goldTmpl{};
                if (!findAndCheck(0x0000000F, static_cast<int32_t>(acSide.Gold), goldTmpl))
                    return false;
                goldTmpl.Count = static_cast<int32_t>(acSide.Gold);
                aOut.push_back(goldTmpl);
            }

            return true;
        };

        Vector<Inventory::Entry> initGives{};
        Vector<Inventory::Entry> targGives{};
        if (!buildTransfers(session.Initiator, *pInvInit, initGives) || !buildTransfers(session.Target, *pInvTarg, targGives))
        {
            session.Initiator.Ready = false;
            session.Target.Ready = false;
            session.Initiator.Confirmed = false;
            session.Target.Confirmed = false;
            SendTradeState(session, NotifyTradeState::kActive, NotifyTradeState::kActive, "Trade rejected: insufficient items or gold.");
            return;
        }

        auto containsProtected = [](const Vector<Inventory::Entry>& acEntries) -> bool {
            for (const auto& entry : acEntries)
            {
                if (IsProtectedUniqueItem(entry))
                    return true;
            }
            return false;
        };

        if (containsProtected(initGives) || containsProtected(targGives))
        {
            session.Initiator.Ready = false;
            session.Target.Ready = false;
            session.Initiator.Confirmed = false;
            session.Target.Confirmed = false;
            SendTradeState(session, NotifyTradeState::kActive, NotifyTradeState::kActive, "Trade rejected: quest and unique items cannot be traded.");
            return;
        }

        auto applySide = [](Player* apFrom, entt::entity aFromChar, InventoryComponent& aFromInv, const OwnerComponent& acFromOwn,
                            Player* apTo, entt::entity aToChar, InventoryComponent& aToInv, const OwnerComponent& acToOwn,
                            const Vector<Inventory::Entry>& acEntries) {
            for (const auto& entry : acEntries)
            {
                Inventory::Entry rem = entry;
                rem.Count = -entry.Count;
                Inventory::Entry add = entry;
                add.Count = entry.Count;

                aFromInv.Content.AddOrRemoveEntry(rem);
                aToInv.Content.AddOrRemoveEntry(add);

                NotifyInventoryChanges nFrom{};
                nFrom.ServerId = static_cast<uint32_t>(aFromChar);
                nFrom.OwnershipEpoch = acFromOwn.OwnershipEpoch;
                nFrom.Item = rem;
                nFrom.Drop = false;
                apFrom->Send(nFrom);

                NotifyInventoryChanges nTo{};
                nTo.ServerId = static_cast<uint32_t>(aToChar);
                nTo.OwnershipEpoch = acToOwn.OwnershipEpoch;
                nTo.Item = add;
                nTo.Drop = false;
                apTo->Send(nTo);
            }
        };

        applySide(pInit, *charInit, *pInvInit, *pOwnInit, pTarg, *charTarg, *pInvTarg, *pOwnTarg, initGives);
        applySide(pTarg, *charTarg, *pInvTarg, *pOwnTarg, pInit, *charInit, *pInvInit, *pOwnInit, targGives);

        const TradeSession done = session;
        m_playerToSession.erase(done.InitiatorId);
        m_playerToSession.erase(done.TargetId);
        m_tradeSessions.erase(sessionIt);
        SendTradeState(done, NotifyTradeState::kCompleted, NotifyTradeState::kCompleted, "Trade completed!");
    }
}

void OverlayService::OnSpellTeachAction(const PacketEvent<SpellTeachActionRequest>& acMessage) noexcept
{
    const auto& req = acMessage.Packet;
    Player* pSender = acMessage.pPlayer;
    if (!pSender)
        return;

    if (req.Action == SpellTeachActionRequest::kOfferSpell)
    {
        Player* pTarget = m_world.GetPlayerManager().GetById(req.TargetPlayerId);
        if (!pTarget || pTarget == pSender)
            return;

        if (!ArePlayersNear(pSender, pTarget, 500.f))
        {
            NotifySpellTeach err{};
            err.Action = NotifySpellTeach::kError;
            err.SpellName = "You must be closer to teach a spell.";
            pSender->Send(err);
            return;
        }

        PendingSpellTeach pending{};
        pending.TeacherId = pSender->GetId();
        pending.TeacherName = pSender->GetUsername();
        pending.SpellId = req.SpellId;
        pending.SpellName = req.SpellName;
        pending.Difficulty = std::clamp<uint8_t>(req.Difficulty, 1, 3);
        m_pendingSpellTeaches[pTarget->GetId()] = pending;

        spdlog::info(
            "[SpellTeach] Offer from '{}' ({:X}) to '{}' ({:X}): SpellId {:X}:{:X} ('{}', diff={})",
            pSender->GetUsername().c_str(), pSender->GetId(), pTarget->GetUsername().c_str(), pTarget->GetId(),
            pending.SpellId.ModId, pending.SpellId.BaseId, pending.SpellName.c_str(), pending.Difficulty);

        NotifySpellTeach notify{};
        notify.Action = NotifySpellTeach::kPendingOffer;
        notify.TeacherPlayerId = pending.TeacherId;
        notify.TeacherName = pending.TeacherName;
        notify.SpellId = pending.SpellId;
        notify.SpellName = pending.SpellName;
        notify.Difficulty = pending.Difficulty;
        pTarget->Send(notify);

        NotifyChatMessageBroadcast info{};
        info.MessageType = ChatMessageType::kSystemMessage;
        info.PlayerName = "[Spell]";
        info.ChatMessage = "Offered " + pending.SpellName + " to " + pTarget->GetUsername() + ". Waiting for confirmation...";
        pSender->Send(info);
        return;
    }

    if (req.Action == SpellTeachActionRequest::kAcceptOffer)
    {
        const auto it = m_pendingSpellTeaches.find(pSender->GetId());
        if (it == m_pendingSpellTeaches.end())
            return;

        const PendingSpellTeach& pending = it->second;
        NotifySpellTeach notify{};
        notify.Action = NotifySpellTeach::kStartMinigame;
        notify.TeacherPlayerId = pending.TeacherId;
        notify.TeacherName = pending.TeacherName;
        notify.SpellId = pending.SpellId;
        notify.SpellName = pending.SpellName;
        notify.Difficulty = pending.Difficulty;
        pSender->Send(notify);
        return;
    }

    if (req.Action == SpellTeachActionRequest::kCompleteMinigame)
    {
        const auto it = m_pendingSpellTeaches.find(pSender->GetId());
        if (it == m_pendingSpellTeaches.end())
            return;

        const PendingSpellTeach pending = it->second;
        m_pendingSpellTeaches.erase(it);

        NotifyTeachSpell teach{};
        teach.SpellId = pending.SpellId;
        teach.TeacherPlayerId = pending.TeacherId;
        teach.TeacherName = pending.TeacherName;
        pSender->Send(teach);

        NotifySpellTeach done{};
        done.Action = NotifySpellTeach::kCompleted;
        done.TeacherPlayerId = pending.TeacherId;
        done.TeacherName = pending.TeacherName;
        done.SpellId = pending.SpellId;
        done.SpellName = pending.SpellName;
        pSender->Send(done);

        if (Player* pTeacher = m_world.GetPlayerManager().GetById(pending.TeacherId))
        {
            NotifyChatMessageBroadcast msg{};
            msg.MessageType = ChatMessageType::kSystemMessage;
            msg.PlayerName = "[Spell]";
            msg.ChatMessage = pSender->GetUsername() + " attuned to " + pending.SpellName + "!";
            pTeacher->Send(msg);
        }
        return;
    }

    if (req.Action == SpellTeachActionRequest::kCancel)
    {
        m_pendingSpellTeaches.erase(pSender->GetId());
    }
}
