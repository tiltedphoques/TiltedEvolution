#include <TiltedOnlinePCH.h>

#include <Services/OverlayService.h>

#include <OverlayApp.hpp>

#include <D3D11Hook.hpp>
#include <OverlayRenderHandlerD3D11.hpp>

#include <Systems/RenderSystemD3D11.h>

#include <World.h>

#include <Services/OverlayClient.h>
#include <Services/TransportService.h>

#include <Messages/NotifyChatMessageBroadcast.h>
#include <Messages/NotifyPlayerList.h>
#include <Messages/NotifyPlayerLeft.h>
#include <Messages/NotifyPlayerJoined.h>
#include <Messages/NotifyPlayerDialogue.h>
#include <Messages/NotifyPlayerLevel.h>
#include <Messages/NotifyPlayerCellChanged.h>
#include <Messages/NotifyTeleport.h>
#include <Messages/RequestPlayerHealthUpdate.h>
#include <Messages/NotifyPlayerHealthUpdate.h>
#include <Messages/NotifyTradeState.h>
#include <Messages/NotifySpellTeach.h>
#include <sstream>

#include <Structs/GridCellCoords.h>

#include <Events/ConnectedEvent.h>
#include <Events/DisconnectedEvent.h>
#include <Events/ConnectionErrorEvent.h>
#include <Events/UpdateEvent.h>
#include <Events/PartyJoinedEvent.h>
#include <Events/PartyLeftEvent.h>

#include <PlayerCharacter.h>
#include <Forms/SpellItem.h>
#include <Forms/TESNPC.h>
#include <Forms/TESWorldSpace.h>
#include <Forms/TESObjectCELL.h>
#include <Games/ActorExtension.h>
#include <unordered_set>

using TiltedPhoques::OverlayRenderHandler;
using TiltedPhoques::OverlayRenderHandlerD3D11;

struct D3D11RenderProvider final : OverlayApp::RenderProvider, OverlayRenderHandlerD3D11::Renderer
{
    explicit D3D11RenderProvider(RenderSystemD3D11* apRenderSystem)
        : m_pRenderSystem(apRenderSystem)
    {
    }

    OverlayRenderHandler* Create() override
    {
        auto* pHandler = new OverlayRenderHandlerD3D11(this);
        pHandler->SetVisible(true);

        return pHandler;
    }

    [[nodiscard]] HWND GetWindow() override { return m_pRenderSystem->GetWindow(); }

    [[nodiscard]] IDXGISwapChain* GetSwapChain() const noexcept override { return m_pRenderSystem->GetSwapChain(); }
    [[nodiscard]] ID3D11Device* GetDevice() const noexcept override { return m_pRenderSystem->GetDevice(); }
    [[nodiscard]] ID3D11DeviceContext* GetDeviceContext() const noexcept override { return m_pRenderSystem->GetDeviceContext(); }

private:
    RenderSystemD3D11* m_pRenderSystem;
};

/**
 * @brief Makes CEF draw the UI on the CPU instead of the GPU.
 *
 * On the GPU, CEF copies every frame back to memory for OnPaint, and that waits behind the game's frames when
 * the game keeps the GPU busy: CEF drops UI frames and the UI shows up half drawn.
 */
struct CpuRenderedOverlayApp final : OverlayApp
{
    using OverlayApp::OverlayApp;

    void OnBeforeCommandLineProcessing(const CefString& acProcessType, CefRefPtr<CefCommandLine> apCommandLine) override
    {
        OverlayApp::OnBeforeCommandLineProcessing(acProcessType, apCommandLine);

        apCommandLine->AppendSwitch("disable-gpu");
        apCommandLine->AppendSwitch("disable-gpu-compositing");

        spdlog::info("Overlay: CEF draws the UI on the CPU (disable-gpu, disable-gpu-compositing)");
    }
};

String GetCellName(const GameId& aWorldSpaceId, const GameId& aCellId) noexcept
{
    auto& modSystem = World::Get().GetModSystem();

    String cellName = "UNKNOWN";

    if (aWorldSpaceId)
    {
        const uint32_t worldSpaceId = modSystem.GetGameId(aWorldSpaceId);
        TESWorldSpace* pWorldSpace = Cast<TESWorldSpace>(TESForm::GetById(worldSpaceId));
        if (pWorldSpace)
            cellName = pWorldSpace->GetName();
    }
    else
    {
        const uint32_t cellId = modSystem.GetGameId(aCellId);
        TESObjectCELL* pCell = Cast<TESObjectCELL>(TESForm::GetById(cellId));
        if (pCell)
            cellName = pCell->GetName();
    }

    return cellName;
}

float CalculateHealthPercentage(Actor* apActor) noexcept
{
    const float maxHealth = apActor->GetActorPermanentValue(ActorValueInfo::kHealth);
    const float tempModHealth = apActor->healthModifiers.temporaryModifier;

    if (maxHealth == 0.f)
        return 0.f;
    const float health = apActor->GetActorValue(ActorValueInfo::kHealth);

    float percentage = health / (maxHealth + tempModHealth) * 100.f;
    if (percentage < 0.f)
        percentage = 0.f;

    return percentage;
}

OverlayService::OverlayService(World& aWorld, TransportService& transport, entt::dispatcher& aDispatcher)
    : m_world(aWorld)
    , m_transport(transport)
{
    m_updateConnection = aDispatcher.sink<UpdateEvent>().connect<&OverlayService::OnUpdate>(this);
    m_connectedConnection = aDispatcher.sink<ConnectedEvent>().connect<&OverlayService::OnConnectedEvent>(this);
    m_disconnectedConnection = aDispatcher.sink<DisconnectedEvent>().connect<&OverlayService::OnDisconnectedEvent>(this);
    m_connectionErrorConnection = aDispatcher.sink<ConnectionErrorEvent>().connect<&OverlayService::OnConnectionError>(this);
    m_chatMessageConnection = aDispatcher.sink<NotifyChatMessageBroadcast>().connect<&OverlayService::OnChatMessageReceived>(this);
    m_playerJoinedConnection = aDispatcher.sink<NotifyPlayerJoined>().connect<&OverlayService::OnPlayerJoined>(this);
    m_playerLeftConnection = aDispatcher.sink<NotifyPlayerLeft>().connect<&OverlayService::OnPlayerLeft>(this);
    m_playerDialogueConnection = aDispatcher.sink<NotifyPlayerDialogue>().connect<&OverlayService::OnPlayerDialogue>(this);
    m_playerAddedConnection = m_world.on_destroy<WaitingFor3D>().connect<&OverlayService::OnWaitingFor3DRemoved>(this);
    m_playerRemovedConnection = m_world.on_destroy<PlayerComponent>().connect<&OverlayService::OnPlayerComponentRemoved>(this);
    m_playerLevelConnection = aDispatcher.sink<NotifyPlayerLevel>().connect<&OverlayService::OnPlayerLevel>(this);
    m_cellChangedConnection = aDispatcher.sink<NotifyPlayerCellChanged>().connect<&OverlayService::OnPlayerCellChanged>(this);
    m_teleportConnection = aDispatcher.sink<NotifyTeleport>().connect<&OverlayService::OnNotifyTeleport>(this);
    m_playerHealthConnection = aDispatcher.sink<NotifyPlayerHealthUpdate>().connect<&OverlayService::OnNotifyPlayerHealthUpdate>(this);
    m_partyJoinedConnection = aDispatcher.sink<PartyJoinedEvent>().connect<&OverlayService::OnPartyJoinedEvent>(this);
    m_partyLeftConnection = aDispatcher.sink<PartyLeftEvent>().connect<&OverlayService::OnPartyLeftEvent>(this);
    m_tradeStateConnection = aDispatcher.sink<NotifyTradeState>().connect<&OverlayService::OnNotifyTradeState>(this);
    m_spellTeachConnection = aDispatcher.sink<NotifySpellTeach>().connect<&OverlayService::OnNotifySpellTeach>(this);
}

OverlayService::~OverlayService() noexcept
{
}

void OverlayService::Create(RenderSystemD3D11* apRenderSystem) noexcept
{
    m_pProvider = TiltedPhoques::MakeUnique<D3D11RenderProvider>(apRenderSystem);
    m_pOverlay = new CpuRenderedOverlayApp(m_pProvider.get(), new ::OverlayClient(m_transport, m_pProvider->Create()));

    if (!m_pOverlay->Initialize())
    {
        spdlog::error("Overlay could not be initialized");
        if (int32_t exitCode = CefGetExitCode())
        {
            spdlog::critical("CEF failed to initialize, exit code {}. See 'cef_types.h' for description", exitCode);
        }
    }

    m_pOverlay->GetClient()->Create();
}

void OverlayService::Render() noexcept
{
    auto pPlayer = PlayerCharacter::Get();
    bool inGame = pPlayer && pPlayer->GetNiNode();
    if (inGame && !m_inGame)
        SetInGame(true);
    else if (!inGame && m_inGame)
        SetInGame(false);

    m_pOverlay->GetClient()->Render();
}

void OverlayService::Reset() const noexcept
{
    m_pOverlay->GetClient()->Reset();
}

void OverlayService::Reload() noexcept
{
    SetInGame(false);
    SetActive(false);
    GetOverlayApp()->GetClient()->GetBrowser()->Reload();
    Initialize();
    SetInGame(true);
    m_pOverlay->ExecuteAsync("enterGame");
    SetActive(true);
}

void OverlayService::Initialize() noexcept
{
    m_pOverlay->ExecuteAsync("init");
}

void OverlayService::SetActive(bool aActive) noexcept
{
    if (!m_inGame)
        return;
    if (m_active == aActive)
        return;

    m_active = aActive;

    m_pOverlay->ExecuteAsync(m_active ? "activate" : "deactivate");
}

bool OverlayService::GetActive() const noexcept
{
    return m_active;
}

void OverlayService::SetInGame(bool aInGame) noexcept
{
    if (m_inGame == aInGame)
        return;
    m_inGame = aInGame;

    if (m_inGame)
    {
        SetVersion(BUILD_COMMIT);
        m_pOverlay->ExecuteAsync("enterGame");
    }
    else
    {
        m_pOverlay->ExecuteAsync("exitGame");
        // TODO: this does nothing, since m_inGame is false
        SetActive(false);
    }
}

bool OverlayService::GetInGame() const noexcept
{
    return m_inGame;
}

void OverlayService::SetVersion(const std::string& acVersion)
{
    if (!m_pOverlay)
        return;

    auto pArguments = CefListValue::Create();

    pArguments->SetString(0, acVersion);
    m_pOverlay->ExecuteAsync("setVersion", pArguments);
}

void OverlayService::SendSystemMessage(const std::string& acMessage)
{
    if (!m_pOverlay)
        return;

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, kSystemMessage);
    pArguments->SetString(1, acMessage);

    m_pOverlay->ExecuteAsync("message", pArguments);
}

void OverlayService::SetPlayerHealthPercentage(uint32_t aFormId) const noexcept
{
    Actor* pActor = Cast<Actor>(TESForm::GetById(aFormId));
    if (!pActor)
    {
        spdlog::error("{}: cannot find actor for form id {:X}", __FUNCTION__, aFormId);
        return;
    }

    float percentage = CalculateHealthPercentage(pActor);

    auto view = m_world.view<FormIdComponent, PlayerComponent>();
    auto entityIt = std::find_if(view.begin(), view.end(), [view, aFormId](auto aEntity) { return view.get<FormIdComponent>(aEntity).Id == aFormId; });

    if (entityIt == view.end())
    {
        spdlog::error("{}: cannot find player entity for form id {:X}", __FUNCTION__, aFormId);
        return;
    }

    const auto& playerComponent = view.get<PlayerComponent>(*entityIt);

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, playerComponent.Id);
    pArguments->SetDouble(1, static_cast<double>(percentage));
    m_pOverlay->ExecuteAsync("setHealth", pArguments);
}

void OverlayService::OnUpdate(const UpdateEvent&) noexcept
{
    RunDebugDataUpdates();
    RunPlayerHealthUpdates();
    RunProximityPromptUpdates();
}

void OverlayService::OnConnectedEvent(const ConnectedEvent& acEvent) noexcept
{
    m_pOverlay->ExecuteAsync("connect");

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, acEvent.PlayerId);
    m_pOverlay->ExecuteAsync("setLocalPlayerId", pArguments);

    // Warn players who joined without finalizing their character (e.g. direct `coc riverwood`).
    if (PlayerCharacter* pLocal = PlayerCharacter::Get())
    {
        const char* pName = pLocal->GetName();
        if (!pName || pName[0] == '\0')
        {
            const std::string cWarning = "Character not finalized (empty name). Others can only interact with you via [F2] until you save in showracemenu.";
            SendSystemMessage(cWarning);
            Utils::ShowHudMessage(cWarning.c_str());
            spdlog::info("[Proximity] Local player connected with empty name; warned to use showracemenu or F2.");
        }
    }
}

void OverlayService::OnDisconnectedEvent(const DisconnectedEvent&) noexcept
{
    m_pOverlay->ExecuteAsync("disconnect");
}

void OverlayService::OnWaitingFor3DRemoved(entt::registry& aRegistry, entt::entity aEntity) const noexcept
{
    const auto* pPlayerComponent = m_world.try_get<PlayerComponent>(aEntity);
    if (!pPlayerComponent)
        return;

    const auto& formIdComponent = m_world.get<FormIdComponent>(aEntity);

    Actor* pActor = Cast<Actor>(TESForm::GetById(formIdComponent.Id));
    if (!pActor)
    {
        spdlog::error("{}: cannot find actor for form id {:X}", __FUNCTION__, formIdComponent.Id);
        return;
    }

    float percentage = CalculateHealthPercentage(pActor);

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, pPlayerComponent->Id);
    pArguments->SetInt(1, static_cast<int>(percentage));

    m_pOverlay->ExecuteAsync("setPlayer3dLoaded", pArguments);
}

void OverlayService::OnPlayerComponentRemoved(entt::registry& aRegistry, entt::entity aEntity) const noexcept
{
    const auto& playerComponent = m_world.get<PlayerComponent>(aEntity);

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, playerComponent.Id);

    m_pOverlay->ExecuteAsync("setPlayer3dUnloaded", pArguments);
}

void OverlayService::OnChatMessageReceived(const NotifyChatMessageBroadcast& acMessage) noexcept
{
    if (!m_pOverlay)
        return;

    const std::string cMsg = acMessage.ChatMessage.c_str();
    if (cMsg.rfind("[PartySync] ", 0) == 0)
    {
        const std::string cPayload = cMsg.substr(12);
        const auto pos = cPayload.find("pvp=");
        if (pos != std::string::npos && pos + 4 < cPayload.size())
            m_partyPvpEnabled = (cPayload[pos + 4] == '1');

        auto pSyncArgs = CefListValue::Create();
        pSyncArgs->SetString(0, cPayload);
        m_pOverlay->ExecuteAsync("setPartyToggles", pSyncArgs);
        return;
    }

    if (cMsg.rfind("[DuelSync] ", 0) == 0)
    {
        const std::string cPayload = cMsg.substr(11);
        m_duelActive = (cPayload.find("state=2") != std::string::npos);

        auto pDuelArgs = CefListValue::Create();
        pDuelArgs->SetString(0, cPayload);
        m_pOverlay->ExecuteAsync("setDuelState", pDuelArgs);
        return;
    }

    if (cMsg.rfind("[InvasionSync] ", 0) == 0)
    {
        const std::string cPayload = cMsg.substr(15);
        m_invasionActive = (cPayload.find("active=1") != std::string::npos);

        auto pInvArgs = CefListValue::Create();
        pInvArgs->SetString(0, cPayload);
        m_pOverlay->ExecuteAsync("setInvasionState", pInvArgs);
        return;
    }

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, (int)acMessage.MessageType);
    pArguments->SetString(1, acMessage.ChatMessage.c_str());
    pArguments->SetString(2, acMessage.PlayerName.c_str());

    m_pOverlay->ExecuteAsync("message", pArguments);
}

void OverlayService::OnPlayerDialogue(const NotifyPlayerDialogue& acMessage) noexcept
{
    if (!m_pOverlay)
        return;

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, kPlayerDialogue);
    pArguments->SetString(1, acMessage.Text.c_str());
    pArguments->SetString(2, acMessage.Name.c_str());

    m_pOverlay->ExecuteAsync("message", pArguments);
}

void OverlayService::OnConnectionError(const ConnectionErrorEvent& acConnectedEvent) const noexcept
{
    auto pArgs = CefListValue::Create();
    pArgs->SetString(0, acConnectedEvent.ErrorDetail.c_str());
    m_pOverlay->ExecuteAsync("triggerError", pArgs);
}

void OverlayService::OnPlayerJoined(const NotifyPlayerJoined& acMessage) noexcept
{
    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, acMessage.PlayerId);
    pArguments->SetString(1, acMessage.Username.c_str());
    pArguments->SetInt(2, acMessage.Level);

    String cellName = GetCellName(acMessage.WorldSpaceId, acMessage.CellId);
    pArguments->SetString(3, cellName.c_str());

    m_pOverlay->ExecuteAsync("playerConnected", pArguments);
}

void OverlayService::OnPlayerLeft(const NotifyPlayerLeft& acMessage) noexcept
{
    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, acMessage.PlayerId);
    pArguments->SetString(1, acMessage.Username.c_str());
    m_pOverlay->ExecuteAsync("playerDisconnected", pArguments);
}

void OverlayService::OnPlayerLevel(const NotifyPlayerLevel& acMessage) noexcept
{
    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, acMessage.PlayerId);
    pArguments->SetInt(1, acMessage.NewLevel);
    m_pOverlay->ExecuteAsync("setLevel", pArguments);
}

void OverlayService::OnPlayerCellChanged(const NotifyPlayerCellChanged& acMessage) const noexcept
{
    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, acMessage.PlayerId);
    String cellName = GetCellName(acMessage.WorldSpaceId, acMessage.CellId);
    pArguments->SetString(1, cellName.c_str());
    m_pOverlay->ExecuteAsync("setCell", pArguments);
}

void OverlayService::OnNotifyTeleport(const NotifyTeleport& acMessage) noexcept
{
    auto& modSystem = m_world.GetModSystem();

    const uint32_t cellId = modSystem.GetGameId(acMessage.CellId);
    TESObjectCELL* pCell = Cast<TESObjectCELL>(TESForm::GetById(cellId));
    if (!pCell)
    {
        const uint32_t worldSpaceId = modSystem.GetGameId(acMessage.WorldSpaceId);
        TESWorldSpace* pWorldSpace = Cast<TESWorldSpace>(TESForm::GetById(worldSpaceId));
        if (pWorldSpace)
        {
            GridCellCoords coordinates = GridCellCoords::CalculateGridCellCoords(acMessage.Position);
            pCell = pWorldSpace->LoadCell(coordinates.X, coordinates.Y);
        }

        if (!pCell)
        {
            spdlog::error("Failed to fetch cell to teleport to.");
            m_world.GetOverlayService().SendSystemMessage("Teleporting to player failed.");
            return;
        }
    }

    PlayerCharacter::Get()->MoveTo(pCell, acMessage.Position);
}

void OverlayService::OnNotifyPlayerHealthUpdate(const NotifyPlayerHealthUpdate& acMessage) noexcept
{
    const float percentage = acMessage.Percentage >= 0.f ? acMessage.Percentage : 0.f;

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, acMessage.PlayerId);
    pArguments->SetDouble(1, static_cast<double>(percentage));
    m_pOverlay->ExecuteAsync("setHealth", pArguments);
}

void OverlayService::OnPartyJoinedEvent(const PartyJoinedEvent& acEvent) noexcept
{
    if (acEvent.IsLeader)
        m_world.GetOverlayService().GetOverlayApp()->ExecuteAsync("partyCreated");
}

void OverlayService::OnPartyLeftEvent(const PartyLeftEvent& acEvent) noexcept
{
    m_world.GetOverlayService().GetOverlayApp()->ExecuteAsync("partyLeft");
}

void OverlayService::RunDebugDataUpdates() noexcept
{
    static std::chrono::steady_clock::time_point lastSendTimePoint;
    constexpr auto cDelayBetweenUpdates = 1000ms;

    const auto now = std::chrono::steady_clock::now();
    if (now - lastSendTimePoint < cDelayBetweenUpdates)
        return;

    lastSendTimePoint = now;

    auto internalStats = m_transport.GetStatistics();
    auto steamStats = m_transport.GetConnectionStatus();

    auto pArguments = CefListValue::Create();
    pArguments->SetInt(0, steamStats.m_flOutPacketsPerSec);
    pArguments->SetInt(1, steamStats.m_flInPacketsPerSec);
    pArguments->SetInt(2, steamStats.m_nPing);
    pArguments->SetInt(3, 0);
    pArguments->SetInt(4, internalStats.SentBytes);
    pArguments->SetInt(5, internalStats.RecvBytes);

    m_pOverlay->ExecuteAsync("debugData", pArguments);
}

// TODO(cosideci): this whole thing is a really hacky solution to
// health sync code being somewhat broken for players.
void OverlayService::RunPlayerHealthUpdates() noexcept
{
    if (!m_transport.IsConnected() || !m_world.GetPartyService().IsInParty())
        return;

    static std::chrono::steady_clock::time_point lastSendTimePoint;
    constexpr auto cDelayBetweenUpdates = 500ms;

    const auto now = std::chrono::steady_clock::now();
    if (now - lastSendTimePoint < cDelayBetweenUpdates)
        return;

    lastSendTimePoint = now;

    static float s_previousPercentage = -1.f;

    const float newPercentage = CalculateHealthPercentage(PlayerCharacter::Get());
    if (newPercentage == s_previousPercentage)
        return;

    s_previousPercentage = newPercentage;

    RequestPlayerHealthUpdate request{};
    request.Percentage = newPercentage;

    m_transport.Send(request);
}

namespace
{
std::string EncodeTradeItems(const Vector<TradeOfferItem>& acItems) noexcept
{
    std::ostringstream oss;
    for (size_t i = 0; i < acItems.size(); ++i)
    {
        if (i > 0)
            oss << ";";
        std::string safeName = acItems[i].Name.c_str();
        std::string safeCat = acItems[i].Category.c_str();
        std::replace(safeName.begin(), safeName.end(), '|', ' ');
        std::replace(safeName.begin(), safeName.end(), ';', ' ');
        std::replace(safeCat.begin(), safeCat.end(), '|', ' ');
        std::replace(safeCat.begin(), safeCat.end(), ';', ' ');
        oss << std::hex << std::uppercase << acItems[i].BaseId.BaseId << std::dec << "|" << acItems[i].Count << "|" << safeName << "|" << safeCat;
    }
    return oss.str();
}
}

void OverlayService::RunProximityPromptUpdates() noexcept
{
    static std::chrono::steady_clock::time_point s_lastCheck{};
    const auto cNow = std::chrono::steady_clock::now();
    if (cNow - s_lastCheck < 100ms)
        return;
    s_lastCheck = cNow;

    if (!m_pOverlay)
        return;

    uint32_t bestPlayerId = 0;
    String bestName{};
    bool bestIsDowned = false;

    if (m_transport.IsConnected() && m_inGame && !m_active)
    {
        if (PlayerCharacter* pLocal = PlayerCharacter::Get())
        {
            // Never intercept [E] while sneaking so native Skyrim pickpocketing works cleanly.
            if (!pLocal->actorState.IsSneaking())
            {
                // Match Skyrim's natural NPC talk/activate distance (fActivatePickLength = 180, slight cushion to 200).
                constexpr float cMaxDistSq = 200.f * 200.f;
                float bestDistSq = cMaxDistSq;

                const auto view = m_world.view<PlayerComponent, FormIdComponent>();
                for (const auto entity : view)
                {
                    const uint32_t cFormId = view.get<FormIdComponent>(entity).Id;
                    Actor* pRemote = Cast<Actor>(TESForm::GetById(cFormId));
                    if (!pRemote || pRemote == pLocal || pRemote->parentCell != pLocal->parentCell)
                        continue;

                    const float dx = pRemote->position.x - pLocal->position.x;
                    const float dy = pRemote->position.y - pLocal->position.y;
                    const float dz = pRemote->position.z - pLocal->position.z;
                    const float cDistSq = dx * dx + dy * dy + dz * dz;
                    if (cDistSq <= bestDistSq)
                    {
                        bestDistSq = cDistSq;
                        bestPlayerId = view.get<PlayerComponent>(entity).Id;
                        bestName = (pRemote->GetName() && pRemote->GetName()[0] != '\0') ? pRemote->GetName() : "";
                        if (bestName.empty())
                        {
                            const auto& cPlayers = m_world.GetPartyService().GetPlayers();
                            if (auto it = cPlayers.find(bestPlayerId); it != cPlayers.end() && !it->second.empty())
                                bestName = it->second;
                            else
                                bestName = ("Prisoner (" + std::to_string(bestPlayerId) + ")").c_str();
                        }
                        bestIsDowned = pRemote->actorState.IsBleedingOut();
                    }
                }
            }
        }
    }

    if (bestPlayerId != m_proximityTargetPlayerId || bestName != m_proximityTargetName || bestIsDowned != m_proximityTargetIsDowned)
    {
        if (PlayerCharacter* pLocal = PlayerCharacter::Get())
        {
            spdlog::info(
                "[Proximity] target={:X} ('{}') downed={} localFlags1={:08X} localFlags2={:08X} isSneaking={}",
                bestPlayerId,
                bestName.c_str(),
                bestIsDowned,
                pLocal->actorState.flags1,
                pLocal->actorState.flags2,
                pLocal->actorState.IsSneaking());
        }
        m_proximityTargetPlayerId = bestPlayerId;
        m_proximityTargetName = bestName;
        m_proximityTargetIsDowned = bestIsDowned;

        auto pArgs = CefListValue::Create();
        pArgs->SetInt(0, static_cast<int>(bestPlayerId));
        pArgs->SetString(1, bestName.c_str());
        pArgs->SetInt(2, bestIsDowned ? 1 : 0);
        m_pOverlay->ExecuteAsync("setProximityPrompt", pArgs);
    }
}

bool OverlayService::IsPvpAllowedForPlayers() const noexcept
{
    if (m_duelActive || m_invasionActive)
        return true;

    if (m_world.GetPartyService().IsInParty())
        return m_world.GetServerSettings().PvpEnabled || m_partyPvpEnabled;

    return m_world.GetServerSettings().PvpEnabled;
}

bool OverlayService::TryOpenProximityInteractionWheel() noexcept
{
    PlayerCharacter* pLocal = PlayerCharacter::Get();
    const bool cIsSneaking = pLocal && pLocal->actorState.IsSneaking();
    spdlog::info(
        "[Proximity] TryOpen [E]: connected={} inGame={} active={} target={:X} ('{}') downed={} isSneaking={} flags1={:08X}",
        m_transport.IsConnected(),
        m_inGame,
        m_active,
        m_proximityTargetPlayerId,
        m_proximityTargetName.c_str(),
        m_proximityTargetIsDowned,
        cIsSneaking,
        pLocal ? pLocal->actorState.flags1 : 0);

    if (!m_transport.IsConnected() || !m_inGame || m_active || m_proximityTargetPlayerId == 0 || m_proximityTargetIsDowned)
        return false;

    if (cIsSneaking)
        return false;

    OpenInteractionWheel(m_proximityTargetPlayerId, m_proximityTargetName);
    return true;
}

void OverlayService::OpenInteractionWheel(uint32_t aTargetPlayerId, const String& acTargetName) noexcept
{
    if (!m_pOverlay)
        return;

    auto pArgs = CefListValue::Create();
    pArgs->SetInt(0, static_cast<int>(aTargetPlayerId));
    pArgs->SetString(1, acTargetName.c_str());

    if (auto* pClient = m_pOverlay->GetClient())
        static_cast<::OverlayClient*>(pClient)->SetUIVisible(true);

    m_pOverlay->ExecuteAsync("openInteractionWheel", pArgs);
}

void OverlayService::PushLocalInventoryToUI() noexcept
{
    if (!m_pOverlay)
        return;

    auto* pPlayer = PlayerCharacter::Get();
    if (!pPlayer)
        return;

    const Inventory inv = pPlayer->GetActorInventory();
    auto& modSystem = m_world.GetModSystem();

    std::ostringstream oss;
    bool first = true;
    for (const auto& entry : inv.Entries)
    {
        if (entry.Count <= 0)
            continue;

        const uint32_t cFormId = modSystem.GetGameId(entry.BaseId);
        TESForm* pForm = cFormId ? TESForm::GetById(cFormId) : nullptr;
        std::string name = (pForm && pForm->GetName()) ? pForm->GetName() : "";
        if (name.empty())
        {
            std::ostringstream fb;
            fb << "Item " << std::hex << std::uppercase << entry.BaseId.BaseId;
            name = fb.str();
        }
        std::replace(name.begin(), name.end(), '|', ' ');
        std::replace(name.begin(), name.end(), ';', ' ');

        std::string category = "Misc";
        if (entry.BaseId.BaseId == 0x0000000F)
            category = "Gold";
        else if (pForm)
        {
            switch (pForm->formType)
            {
            case FormType::Weapon: category = "Weapon"; break;
            case FormType::Armor: category = "Armor"; break;
            case FormType::Alchemy: category = "Potion"; break;
            case FormType::Ingredient: category = "Ingredient"; break;
            case FormType::Book: category = "Book"; break;
            case FormType::Ammo: category = "Ammo"; break;
            default: category = "Misc"; break;
            }
        }

        if (!first)
            oss << ";";
        first = false;
        oss << std::hex << std::uppercase << entry.BaseId.BaseId << std::dec << "|" << entry.Count << "|" << name << "|" << category;
    }

    auto pArgs = CefListValue::Create();
    pArgs->SetString(0, oss.str());
    m_pOverlay->ExecuteAsync("setTradeInventory", pArgs);
}

void OverlayService::PushLocalSpellsToUI() noexcept
{
    if (!m_pOverlay)
        return;

    auto* pPlayer = PlayerCharacter::Get();
    if (!pPlayer)
        return;

    std::unordered_set<uint32_t> seen{};
    std::ostringstream oss;
    bool first = true;
    uint32_t emittedCount = 0;

    auto resolveSchool = [](SpellItem* apSpell) -> const char* {
        if (!apSpell)
            return "Other";

        auto containsIgnoreCase = [](const char* apHaystack, const char* apNeedle) -> bool {
            if (!apHaystack || !apNeedle)
                return false;
            std::string h(apHaystack);
            std::string n(apNeedle);
            std::transform(h.begin(), h.end(), h.begin(), ::tolower);
            std::transform(n.begin(), n.end(), n.begin(), ::tolower);
            return h.find(n) != std::string::npos;
        };

        for (const EffectItem* pEffect : apSpell->listOfEffects)
        {
            if (!pEffect || !pEffect->pEffectSetting)
                continue;
            const EffectSetting* pMgef = pEffect->pEffectSetting;

            // Verified archetypes from EffectSetting.h (offset 0xC0).
            if (pMgef->eArchetype == EffectArchetypes::ArchetypeID::kSummonCreature
                || pMgef->eArchetype == EffectArchetypes::ArchetypeID::kBoundWeapon
                || pMgef->eArchetype == EffectArchetypes::ArchetypeID::kReanimate)
                return "Conjuration";
            if (pMgef->eArchetype == EffectArchetypes::ArchetypeID::kInvisibility)
                return "Illusion";
            if (pMgef->eArchetype == EffectArchetypes::ArchetypeID::kDetectLife)
                return "Alteration";

            // Verified keyword list checks (keywordForm.count sanity cap).
            if (pMgef->keywordForm.count > 0 && pMgef->keywordForm.count <= 64 && pMgef->keywordForm.keywords)
            {
                for (uint32_t k = 0; k < pMgef->keywordForm.count; ++k)
                {
                    const BGSKeyword* pKw = pMgef->keywordForm.keywords[k];
                    if (!pKw)
                        continue;

                    // Known vanilla keyword FormIDs (verified in MagicItem.cpp & Skyrim.esm).
                    switch (pKw->formID)
                    {
                    case 0x0001CEAD: // MagicDamageFire
                    case 0x0001CEAE: // MagicDamageFrost
                    case 0x0001CEAF: // MagicDamageShock
                        return "Destruction";
                    case 0x0001CEB0: // MagicRestoreHealth
                    case 0x0001EA69: // MagicWard
                        return "Restoration";
                    case 0x0001EA6F: // MagicInvisibility
                        return "Illusion";
                    default:
                        break;
                    }

                    const char* pKwStr = const_cast<BGSKeyword*>(pKw)->keyword.AsAscii();
                    if (containsIgnoreCase(pKwStr, "DamageFire") || containsIgnoreCase(pKwStr, "DamageFrost") || containsIgnoreCase(pKwStr, "DamageShock")
                        || containsIgnoreCase(pKwStr, "Cloak") || containsIgnoreCase(pKwStr, "Rune") || containsIgnoreCase(pKwStr, "Wall"))
                        return "Destruction";
                    if (containsIgnoreCase(pKwStr, "RestoreHealth") || containsIgnoreCase(pKwStr, "Ward") || containsIgnoreCase(pKwStr, "TurnUndead")
                        || containsIgnoreCase(pKwStr, "Heal"))
                        return "Restoration";
                    if (containsIgnoreCase(pKwStr, "Armor") || containsIgnoreCase(pKwStr, "Detect") || containsIgnoreCase(pKwStr, "Light")
                        || containsIgnoreCase(pKwStr, "Paralyze") || containsIgnoreCase(pKwStr, "Telekinesis") || containsIgnoreCase(pKwStr, "Waterbreathing")
                        || containsIgnoreCase(pKwStr, "Transmute") || containsIgnoreCase(pKwStr, "Flesh"))
                        return "Alteration";
                    if (containsIgnoreCase(pKwStr, "Invisib") || containsIgnoreCase(pKwStr, "Influence") || containsIgnoreCase(pKwStr, "Calm")
                        || containsIgnoreCase(pKwStr, "Fear") || containsIgnoreCase(pKwStr, "Frenzy") || containsIgnoreCase(pKwStr, "Muffle")
                        || containsIgnoreCase(pKwStr, "Clairvoyance") || containsIgnoreCase(pKwStr, "Courage") || containsIgnoreCase(pKwStr, "Rally"))
                        return "Illusion";
                    if (containsIgnoreCase(pKwStr, "Summon") || containsIgnoreCase(pKwStr, "Reanimate") || containsIgnoreCase(pKwStr, "Bound")
                        || containsIgnoreCase(pKwStr, "SoulTrap") || containsIgnoreCase(pKwStr, "Banish"))
                        return "Conjuration";
                }
            }
        }

        // Fallback by spell name for common vanilla spells lacking those keywords.
        const char* pName = apSpell->GetName();
        if (containsIgnoreCase(pName, "Flames") || containsIgnoreCase(pName, "Frostbite") || containsIgnoreCase(pName, "Sparks")
            || containsIgnoreCase(pName, "Fire") || containsIgnoreCase(pName, "Ice") || containsIgnoreCase(pName, "Lightning"))
            return "Destruction";
        if (containsIgnoreCase(pName, "Heal") || containsIgnoreCase(pName, "Ward") || containsIgnoreCase(pName, "Turn"))
            return "Restoration";
        if (containsIgnoreCase(pName, "Flesh") || containsIgnoreCase(pName, "Candlelight") || containsIgnoreCase(pName, "Magelight")
            || containsIgnoreCase(pName, "Detect") || containsIgnoreCase(pName, "Paralyz") || containsIgnoreCase(pName, "Transmute"))
            return "Alteration";
        if (containsIgnoreCase(pName, "Muffle") || containsIgnoreCase(pName, "Courage") || containsIgnoreCase(pName, "Fury")
            || containsIgnoreCase(pName, "Calm") || containsIgnoreCase(pName, "Fear") || containsIgnoreCase(pName, "Clairvoyance")
            || containsIgnoreCase(pName, "Invisib"))
            return "Illusion";
        if (containsIgnoreCase(pName, "Conjure") || containsIgnoreCase(pName, "Raise") || containsIgnoreCase(pName, "Bound")
            || containsIgnoreCase(pName, "Soul Trap"))
            return "Conjuration";

        return "Other";
    };

    auto emitSpell = [&](SpellItem* apSpell) {
        if (!apSpell || apSpell->formID == 0 || static_cast<uint8_t>(apSpell->formType) != 22u)
            return;
        // Filter out passive abilities (armor set bonuses, perks, racial passives), powers, diseases, and poisons.
        // In SpellItem::Data, unk6C[2] is MagicSystem::SpellType (0 = kSpell).
        // Also require a non-constant casting type (1 = Fire and Forget, 2 = Concentration).
        const uint32_t cSpellType = apSpell->unk6C[2];
        const uint32_t cCastingType = static_cast<uint32_t>(apSpell->eCastingType);
        if (cSpellType != 0u || cCastingType == 0u)
            return;
        if (!seen.insert(apSpell->formID).second)
            return;

        const char* pRawName = apSpell->GetName();
        std::string name = (pRawName && pRawName[0] != '\0') ? pRawName : "";
        if (name.empty())
            return;

        std::replace(name.begin(), name.end(), '|', ' ');
        std::replace(name.begin(), name.end(), ';', ' ');

        const char* pSchool = resolveSchool(apSpell);
        constexpr uint32_t cDifficulty = 1;
        if (!first)
            oss << ";";
        first = false;
        oss << std::hex << std::uppercase << apSpell->formID << std::dec << "|" << name << "|" << cDifficulty << "|" << pSchool;
        ++emittedCount;
    };

    // Safely inspect player's base NPC spell list (with sanity cap).
    if (pPlayer->baseForm && pPlayer->baseForm->formType == FormType::Npc)
    {
        if (auto* pNpc = Cast<TESNPC>(pPlayer->baseForm))
        {
            if (pNpc->spellList.lists && pNpc->spellList.lists->spells && pNpc->spellList.lists->spellCount <= 512)
            {
                for (uint32_t i = 0; i < pNpc->spellList.lists->spellCount; ++i)
                {
                    if (SpellItem* pSpell = pNpc->spellList.lists->spells[i])
                        emitSpell(pSpell);
                }
            }
        }
    }

    // Safely inspect player's dynamically learned spells.
    // Note: BSTSmallArray<TESForm*> stores TESForm* inline when capacity < 0 (local buffer holds 1 pointer on x64),
    // or a heap pointer to TESForm*[] when capacity >= 0. Avoid calling the buggy BSTSmallArray<T>::Get(i) helper.
    const auto& added = pPlayer->addedSpells;
    if (added.size > 0 && added.size <= 512)
    {
        const bool cIsInline = (added.capacity < 0);
        const uint32_t cMaxInline = 1u;
        if (cIsInline ? (added.size <= cMaxInline) : (added.data != nullptr))
        {
            TESForm* const* pEntries = cIsInline
                ? reinterpret_cast<TESForm* const*>(&added.data)
                : reinterpret_cast<TESForm* const*>(added.data);
            for (uint32_t i = 0; i < added.size; ++i)
            {
                TESForm* pForm = pEntries[i];
                if (pForm && static_cast<uint8_t>(pForm->formType) == 22u)
                    emitSpell(Cast<SpellItem>(pForm));
            }
        }
    }

    spdlog::info("[SpellTeach] Emitted {} known local spells to UI", emittedCount);

    auto pArgs = CefListValue::Create();
    pArgs->SetString(0, oss.str());
    m_pOverlay->ExecuteAsync("setLocalSpells", pArgs);
}

void OverlayService::OnNotifyTradeState(const NotifyTradeState& acMessage) noexcept
{
    if (!m_pOverlay)
        return;

    auto pArgs = CefListValue::Create();
    pArgs->SetInt(0, acMessage.State);
    pArgs->SetInt(1, static_cast<int>(acMessage.PartnerPlayerId));
    pArgs->SetString(2, acMessage.PartnerName.c_str());
    pArgs->SetString(3, acMessage.StatusMessage.c_str());
    pArgs->SetInt(4, static_cast<int>(acMessage.MyGold));
    pArgs->SetInt(5, static_cast<int>(acMessage.PartnerGold));
    pArgs->SetInt(6, acMessage.MyReady ? 1 : 0);
    pArgs->SetInt(7, acMessage.PartnerReady ? 1 : 0);
    pArgs->SetInt(8, acMessage.MyConfirmed ? 1 : 0);
    pArgs->SetInt(9, acMessage.PartnerConfirmed ? 1 : 0);
    pArgs->SetString(10, EncodeTradeItems(acMessage.MyItems));
    pArgs->SetString(11, EncodeTradeItems(acMessage.PartnerItems));

    if (acMessage.State == NotifyTradeState::kPendingIncoming || acMessage.State == NotifyTradeState::kPendingOutgoing || acMessage.State == NotifyTradeState::kActive)
    {
        if (auto* pClient = m_pOverlay->GetClient())
            static_cast<::OverlayClient*>(pClient)->SetUIVisible(true);
    }

    m_pOverlay->ExecuteAsync("tradeState", pArgs);
}

void OverlayService::OnNotifySpellTeach(const NotifySpellTeach& acMessage) noexcept
{
    if (!m_pOverlay)
        return;

    std::ostringstream spellHex;
    spellHex << std::hex << std::uppercase << acMessage.SpellId.BaseId;

    auto pArgs = CefListValue::Create();
    pArgs->SetInt(0, acMessage.Action);
    pArgs->SetInt(1, static_cast<int>(acMessage.TeacherPlayerId));
    pArgs->SetString(2, acMessage.TeacherName.c_str());
    pArgs->SetString(3, spellHex.str());
    pArgs->SetString(4, acMessage.SpellName.c_str());
    pArgs->SetInt(5, acMessage.Difficulty);

    if (acMessage.Action == NotifySpellTeach::kStartMinigame || acMessage.Action == NotifySpellTeach::kPendingOffer)
    {
        if (auto* pClient = m_pOverlay->GetClient())
            static_cast<::OverlayClient*>(pClient)->SetUIVisible(true);
    }

    m_pOverlay->ExecuteAsync("spellTeachState", pArgs);
}
