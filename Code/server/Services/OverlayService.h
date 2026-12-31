#pragma once

#include <Messages/SendChatMessageRequest.h>
#include <Messages/TradeActionRequest.h>
#include <Messages/SpellTeachActionRequest.h>

#include <Events/PacketEvent.h>
#include <Events/PlayerEnterWorldEvent.h>
#include <Events/PlayerLeaveEvent.h>

struct World;

struct PlayerDialogueRequest;
struct TeleportRequest;
struct RequestPlayerHealthUpdate;

/**
 * @brief Dispatches UI events that modify the UI view of other cients.
 */
class OverlayService
{
public:
    OverlayService(World& aWorld, entt::dispatcher& aDispatcher);

protected:
    /**
     * @brief Applies regex on chat message and relays it to other clients.
     */
    void HandleChatMessage(const PacketEvent<SendChatMessageRequest>& acMessage) const noexcept;
    void HandlePlayerJoin(const PlayerEnterWorldEvent& acEvent) const noexcept;
    void OnPlayerLeave(const PlayerLeaveEvent& acEvent) noexcept;
    void OnPlayerDialogue(const PacketEvent<PlayerDialogueRequest>& acMessage) const noexcept;
    void OnTeleport(const PacketEvent<TeleportRequest>& acMessage) const noexcept;
    void OnPlayerHealthUpdate(const PacketEvent<RequestPlayerHealthUpdate>& acMessage) const noexcept;
    void OnTradeAction(const PacketEvent<TradeActionRequest>& acMessage) noexcept;
    void OnSpellTeachAction(const PacketEvent<SpellTeachActionRequest>& acMessage) noexcept;

private:
    struct TradeSide
    {
        uint32_t PlayerId{};
        uint32_t Gold{};
        bool Ready{false};
        bool Confirmed{false};
        Vector<TradeOfferItem> Items{};
    };

    struct TradeSession
    {
        uint32_t InitiatorId{};
        uint32_t TargetId{};
        bool Accepted{false};
        TradeSide Initiator{};
        TradeSide Target{};
    };

    struct PendingSpellTeach
    {
        uint32_t TeacherId{};
        String TeacherName{};
        GameId SpellId{};
        String SpellName{};
        uint8_t Difficulty{1};
    };

    bool ArePlayersNear(const Player* apA, const Player* apB, float aMaxDist = 500.f) const noexcept;
    void SendTradeState(const TradeSession& acSession, uint8_t aStateInitiator, uint8_t aStateTarget, const String& acMsg = "") const noexcept;
    void CancelTradeForPlayer(uint32_t aPlayerId, const String& acReason) noexcept;

    World& m_world;

    TiltedPhoques::Map<uint32_t, uint32_t> m_playerToSession{};
    TiltedPhoques::Map<uint32_t, TradeSession> m_tradeSessions{};
    uint32_t m_nextTradeSessionId{1};
    TiltedPhoques::Map<uint32_t, PendingSpellTeach> m_pendingSpellTeaches{};

    entt::scoped_connection m_chatMessageConnection;
    entt::scoped_connection m_playerDialogueConnection;
    entt::scoped_connection m_teleportConnection;
    entt::scoped_connection m_playerHealthConnection;
    entt::scoped_connection m_playerLeaveConnection;
    entt::scoped_connection m_tradeActionConnection;
    entt::scoped_connection m_spellTeachActionConnection;
};
