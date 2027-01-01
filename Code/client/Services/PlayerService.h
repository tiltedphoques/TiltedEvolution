#pragma once

#include <common/DownedLogic.h>

struct World;
struct TransportService;
struct PlayerCharacter;

struct UpdateEvent;
struct ConnectedEvent;
struct DisconnectedEvent;
struct ServerSettings;
struct GridCellChangeEvent;
struct CellChangeEvent;
struct PlayerDialogueEvent;
struct PlayerLevelEvent;
struct PartyJoinedEvent;
struct PartyLeftEvent;

struct NotifyPlayerRespawn;
struct NotifyPlayerDowned;
struct NotifyRevivePlayer;

/**
 * @brief Handles logic related to the local player.
 */
struct PlayerService
{
    enum class LocalDeathState : uint8_t
    {
        Alive = 0,
        Downed,
        RecoveringInPlace,
        Respawning
    };

    PlayerService(World& aWorld, entt::dispatcher& aDispatcher, TransportService& aTransport) noexcept;
    ~PlayerService() noexcept = default;

    TP_NOCOPYMOVE(PlayerService);

    [[nodiscard]] bool IsLocalPlayerDowned() const noexcept { return m_deathState == LocalDeathState::Downed; }
    [[nodiscard]] bool IsRemotePlayerDowned(uint32_t aPlayerId) const noexcept;
    void OnHealingSpellReceived(uint32_t aCasterPlayerId, const String& acCasterName, float aMagnitude, bool aIsConcentration) noexcept;

protected:
    void OnUpdate(const UpdateEvent& acEvent) noexcept;
    void OnConnected(const ConnectedEvent& acEvent) noexcept;
    void OnDisconnected(const DisconnectedEvent& acEvent) noexcept;
    void OnServerSettingsReceived(const ServerSettings& acSettings) noexcept;
    void OnNotifyPlayerRespawn(const NotifyPlayerRespawn& acMessage) const noexcept;
    void OnNotifyPlayerDowned(const NotifyPlayerDowned& acMessage) noexcept;
    void OnNotifyRevivePlayer(const NotifyRevivePlayer& acMessage) noexcept;
    void OnGridCellChangeEvent(const GridCellChangeEvent& acEvent) const noexcept;
    void OnCellChangeEvent(const CellChangeEvent& acEvent) const noexcept;
    void OnPlayerDialogueEvent(const PlayerDialogueEvent& acEvent) const noexcept;
    void OnPlayerLevelEvent(const PlayerLevelEvent& acEvent) const noexcept;
    void OnPartyJoinedEvent(const PartyJoinedEvent& acEvent) noexcept;
    void OnPartyLeftEvent(const PartyLeftEvent& acEvent) noexcept;

private:
    void RunRespawnUpdates(float aDeltaSeconds) noexcept;
    void RunReviveChannelUpdates(float aDeltaSeconds) noexcept;
    void RunRemoteDownedVisualChecks() noexcept;
    void RunPostDeathUpdates() noexcept;
    void RunDifficultyUpdates() const noexcept;
    void RunLevelUpdates() const noexcept;
    void RunBeastFormDetection() const noexcept;

    void StartRespawning(PlayerCharacter* apPlayer, std::chrono::steady_clock::time_point aNow) noexcept;
    void BeginInPlaceRecovery(PlayerCharacter* apPlayer, const String& acReviverName, bool aNotifiedByServer) noexcept;
    void ReequipCachedMagic(PlayerCharacter* apPlayer) const noexcept;
    void PushDownedHud(bool aActive, bool aGivingUp = false) noexcept;
    void PushRevivePrompt(bool aVisible, const String& acTargetName, uint8_t aProgressPercent, bool aHolding) noexcept;
    void SendRemoteDownedFlag(bool aDowned) const noexcept;
    [[nodiscard]] bool CanUseReviveKeys() const noexcept;
    [[nodiscard]] String ResolvePlayerName(uint32_t aPlayerId, const char* apActorName) const noexcept;

    void ToggleDeathSystem(bool aSet) noexcept;

    World& m_world;
    entt::dispatcher& m_dispatcher;
    TransportService& m_transport;

    LocalDeathState m_deathState = LocalDeathState::Alive;
    DownedLogic::BleedoutTimer m_bleedoutTimer{};
    DownedLogic::HoldReviveChannel m_holdRevive{};
    DownedLogic::HealReviveAccumulator m_healRevive{};

    std::chrono::steady_clock::time_point m_lastUpdateTick{};
    std::chrono::steady_clock::time_point m_lastHudPush{};
    std::chrono::steady_clock::time_point m_lastReviveSend{};
    std::chrono::steady_clock::time_point m_recoveryStartTime{};
    bool m_recoveryKnockFallbackSent = false;
    bool m_recoveryNotifiedByServer = false;

    String m_activeReviverName{};
    uint8_t m_activeReviveProgress = 0;

    uint32_t m_lastPromptTargetId = 0;
    uint8_t m_lastPromptProgress = 0;
    bool m_lastPromptHolding = false;
    bool m_lastPromptVisible = false;

    Map<uint32_t, bool> m_remoteDownedPlayers{};
    Map<uint32_t, std::chrono::steady_clock::time_point> m_remoteRecoveryChecks{};

    std::chrono::steady_clock::time_point m_respawnDeadline;
    int32_t m_serverDifficulty = 6;
    int32_t m_previousDifficulty = 6;

    bool m_isDeathSystemEnabled = true;

    bool m_knockdownStart = false;
    std::chrono::steady_clock::time_point m_knockdownDeadline;

    bool m_godmodeStart = false;
    std::chrono::steady_clock::time_point m_godmodeDeadline;

    uint32_t m_cachedMainSpellId = 0;
    uint32_t m_cachedSecondarySpellId = 0;
    uint32_t m_cachedPowerId = 0;

    entt::scoped_connection m_updateConnection;
    entt::scoped_connection m_connectedConnection;
    entt::scoped_connection m_disconnectedConnection;
    entt::scoped_connection m_settingsConnection;
    entt::scoped_connection m_notifyRespawnConnection;
    entt::scoped_connection m_notifyPlayerDownedConnection;
    entt::scoped_connection m_notifyRevivePlayerConnection;
    entt::scoped_connection m_gridCellChangeConnection;
    entt::scoped_connection m_cellChangeConnection;
    entt::scoped_connection m_playerDialogueConnection;
    entt::scoped_connection m_playerLevelConnection;
    entt::scoped_connection m_partyJoinedConnection;
    entt::scoped_connection m_partyLeftConnection;
};
