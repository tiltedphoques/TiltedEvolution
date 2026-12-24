#pragma once

#include <Systems/BodySync.h>

struct World;
struct TransportService;
struct Actor;

struct UpdateEvent;
struct ConnectedEvent;
struct DisconnectedEvent;

struct NotifyBodyShape;
struct NotifyNpcBodyShape;
struct NotifyInventoryChanges;
struct NotifyInventorySnapshot;
struct NotifyEquipmentChanges;

/**
 * @brief Syncs RaceMenu's body sliders and height, so everyone sees the same bodies. Does nothing without RaceMenu.
 */
struct BodyService
{
    BodyService(World& aWorld, entt::dispatcher& aDispatcher, TransportService& aTransport) noexcept;
    ~BodyService() noexcept = default;

    TP_NOCOPYMOVE(BodyService);

    /**
     * @brief Must be called before a remote player's actor is deleted, RaceMenu would keep the values for its form ID.
     */
    static void ClearRemotePlayer(Actor* apActor) noexcept;

private:
    void OnUpdate(const UpdateEvent& acEvent) noexcept;
    void OnConnected(const ConnectedEvent&) noexcept;
    void OnDisconnected(const DisconnectedEvent&) noexcept;
    void OnNotifyBodyShape(const NotifyBodyShape& acMessage) const noexcept;
    void OnNotifyNpcBodyShape(const NotifyNpcBodyShape& acMessage) noexcept;
    void OnNotifyInventoryChanges(const NotifyInventoryChanges& acMessage) const noexcept;
    void OnNotifyInventorySnapshot(const NotifyInventorySnapshot& acMessage) const noexcept;
    void OnNotifyEquipmentChanges(const NotifyEquipmentChanges& acMessage) const noexcept;

    void RunLocalPlayer() noexcept;
    void RunLocalNpcs(double aDelta) noexcept;
    void QueueRefresh(uint32_t aServerId) const noexcept;

    World& m_world;
    TransportService& m_transport;

    BodySnapshotClock m_snapshotClock{};

    // By form ID instead of on the entity. The correction in RaceMenu outlives the entity when an NPC unloads.
    Map<uint32_t, NpcBodyState> m_npcStates{};
    NpcBodySweep m_npcSweep{};
    Vector<entt::entity> m_npcQueue{};

    entt::scoped_connection m_updateConnection;
    entt::scoped_connection m_connectedConnection;
    entt::scoped_connection m_disconnectedConnection;
    entt::scoped_connection m_bodyShapeConnection;
    entt::scoped_connection m_npcBodyShapeConnection;
    entt::scoped_connection m_inventoryChangesConnection;
    entt::scoped_connection m_inventorySnapshotConnection;
    entt::scoped_connection m_equipmentChangesConnection;
};
