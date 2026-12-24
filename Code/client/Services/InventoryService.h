#pragma once

#include <Structs/CorpseLoot.h>

struct World;
struct TransportService;

struct UpdateEvent;
struct NotifyObjectInventoryChanges;
struct NotifyInventoryChanges;
struct InventoryChangeEvent;
struct EquipmentChangeEvent;
struct NotifyEquipmentChanges;
struct NotifyInventorySnapshot;
struct Actor;

/**
 * @brief Manages inventories of actors and containers.
 *
 * The initial contents of actor inventories are synced through spawn messages through CharacterService
 * @see CharacterService
 * The initial contents of container inventories are synced through the ObjectService
 * @see ObjectService
 * The InventoryService manages any changes to both the current equipment of actors,
 * and the contents of both actor and object inventories.
 */
struct InventoryService
{
    InventoryService(World& aWorld, entt::dispatcher& aDispatcher, TransportService& aTransport) noexcept;
    ~InventoryService() noexcept = default;

    TP_NOCOPYMOVE(InventoryService);

    /**
     * @brief Returns whether this is a dead NPC whose loot is separate for each player.
     */
    bool IsPersonalCorpse(Actor* apActor) const noexcept;
    /**
     * @brief Returns what an actor should carry here: the local player's copy of its loot if there is one, or the shared inventory.
     */
    const Inventory& SelectLoot(Actor* apActor, uint32_t aServerId, bool aDead, const Inventory& acShared) noexcept;
    /**
     * @brief Returns the inventory the other players know for a corpse that was looted here, or nullptr.
     */
    const Inventory* SharedLoot(Actor* apActor) const noexcept;
    /**
     * @brief Returns whether the local player has their own copy of the loot on a corpse.
     */
    bool HasPrivateLoot(Actor* apActor, uint32_t aServerId) const noexcept;
    /**
     * @brief Drops the copy of an actor that is alive again.
     */
    void ForgetLoot(Actor* apActor, uint32_t aServerId) noexcept;
    /**
     * @brief Drops every copy, on disconnect and when a save is loaded.
     */
    void ResetLoot() noexcept { m_loot.clear(); }
    /**
     * @brief Keeps the contents a corpse has in the local save. Call it before applying the server's death state or inventory.
     */
    void RestoreCorpse(Actor* apActor, uint32_t aServerId, bool aServerDead, const Inventory& acShared) noexcept;
    /**
     * @brief Does the same for the placed corpses that are already synced when a save is loaded.
     */
    void RestoreLoadedCorpses() noexcept;
    /**
     * @brief Remembers what the other players know for a corpse, before the local player takes something from it.
     */
    void OpenCorpse(Actor* apActor) noexcept;

    /**
     * @brief Check weapon state.
     * @see RunWeaponStateUpdates
     */
    void OnUpdate(const UpdateEvent& acUpdateEvent) noexcept;
    /**
     * @brief Sends out inventory changes made by the local client.
     */
    void OnInventoryChangeEvent(const InventoryChangeEvent& acEvent) noexcept;
    /**
     * @brief Sends out equipment changes made by the local client.
     */
    void OnEquipmentChangeEvent(const EquipmentChangeEvent& acEvent) noexcept;

    /**
     * @brief Applies inventory changes sent by the server.
     */
    void OnNotifyInventoryChanges(const NotifyInventoryChanges& acMessage) noexcept;
    /**
     * @brief Applies equipment changes sent by the server.
     */
    void OnNotifyEquipmentChanges(const NotifyEquipmentChanges& acMessage) noexcept;
    /**
     * @brief Applies an owner's full inventory to a remote actor.
     */
    void OnNotifyInventorySnapshot(const NotifyInventorySnapshot& acMessage) noexcept;

    /**
     * @brief Applies a full inventory from the server to a remote actor, or to its pending spawn if its 3D isn't loaded yet.
     */
    static void ApplyRemoteInventory(World& aWorld, entt::entity aEntity, const Inventory& acInventory) noexcept;
    /**
     * @brief Applies an equipment change relayed from an actor's owner.
     */
    static void ApplyEquipmentChange(Actor* apActor, const NotifyEquipmentChanges& acMessage) noexcept;

private:
    /**
     * @brief Returns whether an actor is an NPC whose loot is separate for each player once it's dead.
     */
    bool CanHavePersonalLoot(Actor* apActor) const noexcept;
    /**
     * @brief Adds a change that everyone gets to the local player's copy of a corpse, if there is one.
     */
    void ApplySharedLootChange(uint64_t aLootKey, const Inventory::Entry& acItem) noexcept;

    /**
     * Checks whether local actors their weapon draw states have changed,
     * and if so, send the new states to the server.
     */
    void RunWeaponStateUpdates() noexcept;

    // Not a component, as placed corpses keep their loot after their entity is gone.
    // Temporary actors have another form ID for each player, so they use the server ID.
    Map<uint64_t, CorpseLoot> m_loot{};

    World& m_world;
    entt::dispatcher& m_dispatcher;
    TransportService& m_transport;

    entt::scoped_connection m_updateConnection;
    entt::scoped_connection m_inventoryConnection;
    entt::scoped_connection m_equipmentConnection;
    entt::scoped_connection m_inventoryChangeConnection;
    entt::scoped_connection m_equipmentChangeConnection;
    entt::scoped_connection m_inventorySnapshotConnection;
};
