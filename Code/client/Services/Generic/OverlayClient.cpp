#include <TiltedOnlinePCH.h>

#include <OverlayRenderHandler.hpp>
#include <DInputHook.hpp>

#include <Services/OverlayClient.h>
#include <Services/TransportService.h>

#include <Messages/SendChatMessageRequest.h>
#include <Messages/TeleportRequest.h>
#include <Messages/TradeActionRequest.h>
#include <Messages/SpellTeachActionRequest.h>
#include <Messages/PlayerRespawnRequest.h>

#include <Events/SetTimeCommandEvent.h>

#include <PlayerCharacter.h>
#include <Forms/TESForm.h>
#include <sstream>
#include <fstream>
#include <filesystem>
#include <cstdlib>

#ifdef _WIN32
#include <Windows.h>
#endif

#include <World.h>
#include <OverlayApp.hpp>
#include <Services/OverlayService.h>

OverlayClient::OverlayClient(TransportService& aTransport, TiltedPhoques::OverlayRenderHandler* apHandler)
    : TiltedPhoques::OverlayClient(apHandler)
    , m_transport(aTransport)
{
}

OverlayClient::~OverlayClient() noexcept
{
}

bool OverlayClient::OnProcessMessageReceived(CefRefPtr<CefBrowser> browser, CefRefPtr<CefFrame> frame, CefProcessId source_process, CefRefPtr<CefProcessMessage> message)
{
    if (message->GetName() == "ui-event")
    {
        auto pArguments = message->GetArgumentList();

        auto eventName = pArguments->GetString(0).ToString();
        auto eventArgs = pArguments->GetList(1);

        spdlog::info(eventName);
        spdlog::info(eventArgs->GetString(0).ToString());
        spdlog::info(std::to_string(eventArgs->GetInt(1)));
        spdlog::info(eventArgs->GetString(2).ToString());

#ifndef PUBLIC_BUILD
        LOG(INFO) << "event=ui_event name=" << eventName;
#endif

        if (eventName == "connect")
            ProcessConnectMessage(eventArgs);
        else if (eventName == "disconnect")
            ProcessDisconnectMessage();
        else if (eventName == "revealPlayers")
            ProcessRevealPlayersMessage();
        else if (eventName == "sendMessage")
            ProcessChatMessage(eventArgs);
        else if (eventName == "setTime")
            ProcessSetTimeCommand(eventArgs);
        else if (eventName == "launchParty")
            World::Get().GetPartyService().CreateParty();
        else if (eventName == "leaveParty")
            World::Get().GetPartyService().LeaveParty();
        else if (eventName == "createPartyInvite")
        {
            uint32_t aPlayerId = eventArgs->GetInt(0);
            World::Get().GetPartyService().CreateInvite(aPlayerId);
        }
        else if (eventName == "acceptPartyInvite")
        {
            uint32_t aInviterId = eventArgs->GetInt(0);
            // push to main thread because the party service has to check validity of invite thread safely
            World::Get().GetRunner().Queue([aInviterId]() { World::Get().GetPartyService().AcceptInvite(aInviterId); });
        }
        else if (eventName == "kickPartyMember")
        {
            uint32_t aPlayerId = eventArgs->GetInt(0);
            World::Get().GetPartyService().KickPartyMember(aPlayerId);
        }
        else if (eventName == "changePartyLeader")
        {
            uint32_t aPlayerId = eventArgs->GetInt(0);
            World::Get().GetPartyService().ChangePartyLeader(aPlayerId);
        }
        else if (eventName == "teleportToPlayer")
            ProcessTeleportMessage(eventArgs);
        else if (eventName == "toggleDebugUI")
            ProcessToggleDebugUI();
        else if (eventName == "openPlayGuide")
            ProcessOpenPlayGuide();
        else if (eventName == "showHudMessage")
            ProcessShowHudMessage(eventArgs);
        else if (eventName == "closeInteractionWheel")
            SetUIVisible(false);
        else if (eventName == "requestLocalInventory")
        {
            World::Get().GetRunner().Queue([]() { World::Get().GetOverlayService().PushLocalInventoryToUI(); });
        }
        else if (eventName == "requestLocalSpells")
        {
            World::Get().GetRunner().Queue([]() { World::Get().GetOverlayService().PushLocalSpellsToUI(); });
        }
        else if (eventName == "tradeAction")
        {
            TradeActionRequest req{};
            req.Action = static_cast<uint8_t>(eventArgs->GetInt(0));
            req.TargetPlayerId = static_cast<uint32_t>(eventArgs->GetInt(1));
            req.GoldOffer = static_cast<uint32_t>(eventArgs->GetInt(2));
            req.Ready = eventArgs->GetInt(3) != 0;
            const std::string encoded = eventArgs->GetString(4).ToString();
            if (!encoded.empty())
            {
                std::istringstream ss(encoded);
                std::string token;
                while (std::getline(ss, token, ';'))
                {
                    if (token.empty())
                        continue;
                    std::istringstream ts(token);
                    std::string idStr, countStr, nameStr, catStr;
                    if (!std::getline(ts, idStr, '|') || !std::getline(ts, countStr, '|'))
                        continue;
                    std::getline(ts, nameStr, '|');
                    std::getline(ts, catStr, '|');

                    char* pEnd = nullptr;
                    const uint32_t baseId = static_cast<uint32_t>(std::strtoul(idStr.c_str(), &pEnd, 16));
                    const int32_t count = static_cast<int32_t>(std::strtol(countStr.c_str(), nullptr, 10));
                    if (baseId == 0 || count <= 0)
                        continue;

                    TradeOfferItem item{};
                    item.BaseId = GameId{0, baseId};
                    item.Count = count;
                    item.Name = nameStr.c_str();
                    item.Category = catStr.c_str();
                    req.Items.push_back(std::move(item));
                }
            }
            m_transport.Send(req);
        }
        else if (eventName == "spellTeachAction")
        {
            SpellTeachActionRequest req{};
            req.Action = static_cast<uint8_t>(eventArgs->GetInt(0));
            req.TargetPlayerId = static_cast<uint32_t>(eventArgs->GetInt(1));
            const std::string hexStr = eventArgs->GetString(2).ToString();
            char* pEnd = nullptr;
            const uint32_t spellId = static_cast<uint32_t>(std::strtoul(hexStr.c_str(), &pEnd, 16));
            if (!World::Get().GetModSystem().GetServerModId(spellId, req.SpellId))
                req.SpellId = GameId{0, spellId};
            req.SpellName = eventArgs->GetString(3).ToString().c_str();
            req.Difficulty = static_cast<uint8_t>(eventArgs->GetInt(4));
            spdlog::info(
                "[SpellTeach] UI action={} target={:X} hex='{}' -> {:X}:{:X} ('{}', diff={})",
                req.Action, req.TargetPlayerId, hexStr, req.SpellId.ModId, req.SpellId.BaseId, req.SpellName.c_str(), req.Difficulty);
            m_transport.Send(req);
        }

        return true;
    }

    return false;
}

void OverlayClient::ProcessConnectMessage(CefRefPtr<CefListValue> aEventArgs)
{
    std::string baseIp = aEventArgs->GetString(0);
    if (baseIp == "localhost")
    {
        baseIp = "127.0.0.1";
    }

    uint16_t port = aEventArgs->GetInt(1) ? aEventArgs->GetInt(1) : 10578;
    World::Get().GetTransport().SetServerPassword(aEventArgs->GetString(2));

    std::string endpoint = baseIp + ":" + std::to_string(port);

    World::Get().GetRunner().Queue([endpoint] { World::Get().GetTransport().Connect(endpoint); });
}

void OverlayClient::ProcessDisconnectMessage()
{
    World::Get().GetRunner().Queue([]() { World::Get().GetTransport().Close(); });
}

void OverlayClient::ProcessRevealPlayersMessage()
{
    SetUIVisible(false);
    World::Get().GetMagicService().StartRevealingOtherPlayers();
}

void OverlayClient::ProcessChatMessage(CefRefPtr<CefListValue> aEventArgs)
{
    std::string contents = aEventArgs->GetString(1).ToString();
    if (!contents.empty())
    {
        SendChatMessageRequest messageRequest;
        messageRequest.MessageType = static_cast<ChatMessageType>(aEventArgs->GetInt(0));
        messageRequest.ChatMessage = contents;

        spdlog::info(L"Send chat message of type {}: '{}' ", messageRequest.MessageType, aEventArgs->GetString(1).ToWString());

        m_transport.Send(messageRequest);
    }
}

void OverlayClient::ProcessSetTimeCommand(CefRefPtr<CefListValue> aEventArgs)
{
    const uint8_t hours = static_cast<uint8_t>(aEventArgs->GetInt(0));
    const uint8_t minutes = static_cast<uint8_t>(aEventArgs->GetInt(1));
    const uint32_t senderId = m_transport.GetLocalPlayerId();
    World::Get().GetDispatcher().trigger(SetTimeCommandEvent(hours, minutes, senderId));
}

void OverlayClient::ProcessTeleportMessage(CefRefPtr<CefListValue> aEventArgs)
{
    TeleportRequest request{};
    request.PlayerId = aEventArgs->GetInt(0);

    m_transport.Send(request);
}

void OverlayClient::ProcessToggleDebugUI()
{
    World::Get().GetDebugService().m_showDebugStuff = !World::Get().GetDebugService().m_showDebugStuff;
}

void OverlayClient::ProcessOpenPlayGuide()
{
    ShellExecuteW(nullptr, L"open", LR"(https://wiki.tiltedphoques.com/tilted-online/general-information/playguide)", nullptr, nullptr, SW_SHOWNORMAL);
}

void OverlayClient::ProcessShowHudMessage(CefRefPtr<CefListValue> aEventArgs)
{
    // Lets the UI show text it translated in the game's own notification area.
    String message(aEventArgs->GetString(0).ToString());
    World::Get().GetRunner().Queue([message]() { Utils::ShowHudMessage(message); });
}

void OverlayClient::SetUIVisible(bool aVisible) noexcept
{
    auto pRenderer = GetOverlayRenderHandler();
    if (!pRenderer)
        return;

    TiltedPhoques::DInputHook::Get().SetEnabled(aVisible);
    World::Get().GetOverlayService().SetActive(aVisible);
    pRenderer->SetCursorVisible(aVisible);
}
