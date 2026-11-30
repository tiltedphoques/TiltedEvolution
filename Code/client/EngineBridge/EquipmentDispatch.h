#pragma once

#include <atomic>
#include <Events/EquipmentChangeEvent.h>

#include "EquipmentOwnership.h"

struct World;

namespace EngineBridge
{
class EquipmentDispatch
{
public:
    explicit EquipmentDispatch(World& aWorld) noexcept;

    static void Configure() noexcept;
    static bool IsEnabled() noexcept;

    void Enqueue(EquipmentChangeEvent aEvent) noexcept;

    class UpdateScope
    {
    public:
        explicit UpdateScope(EquipmentDispatch* apDispatch) noexcept;
        ~UpdateScope() noexcept;
        TP_NOCOPYMOVE(UpdateScope);

        explicit operator bool() const noexcept { return m_entered; }

    private:
        EquipmentDispatch* m_pDispatch;
        bool m_entered;
    };

private:
    void OnBindingChanged(entt::registry& aRegistry, entt::entity aEntity) noexcept;
    void OnBindingRemoved(entt::registry& aRegistry, entt::entity aEntity) noexcept;
    void Dispatch(EquipmentChangeEvent aEvent, const EquipmentOwnership::Stamp& acStamp) noexcept;

    World& m_world;
    EquipmentOwnership m_ownership;
    std::atomic<uint32_t> m_queued{0};
    std::atomic_flag m_full = ATOMIC_FLAG_INIT;
    std::atomic_flag m_stale = ATOMIC_FLAG_INIT;
    std::atomic_flag m_accepted = ATOMIC_FLAG_INIT;
    std::atomic_flag m_updating = ATOMIC_FLAG_INIT;
    std::atomic_flag m_overlap = ATOMIC_FLAG_INIT;

    entt::scoped_connection m_localAdded;
    entt::scoped_connection m_localUpdated;
    entt::scoped_connection m_localRemoved;
    entt::scoped_connection m_formAdded;
    entt::scoped_connection m_formUpdated;
    entt::scoped_connection m_formRemoved;
};
}
