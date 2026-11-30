#include <TiltedOnlinePCH.h>

#include "EquipmentDispatch.h"

#include <Components/FormIdComponent.h>
#include <Components/LocalComponent.h>
#include <World.h>

namespace EngineBridge
{
namespace
{
bool s_enabled = false;
constexpr uint32_t kMaxQueuedEquipment = 1024;
}

void EquipmentDispatch::Configure() noexcept
{
    char value[2]{};
    s_enabled = GetEnvironmentVariableA("TP_ENGINEBRIDGE_EQUIPMENT", value, sizeof(value)) == 1 && value[0] == '1';
}

bool EquipmentDispatch::IsEnabled() noexcept
{
    return s_enabled;
}

EquipmentDispatch::EquipmentDispatch(World& aWorld) noexcept
    : m_world(aWorld)
    , m_localAdded(aWorld.on_construct<LocalComponent>().connect<&EquipmentDispatch::OnBindingChanged>(this))
    , m_localUpdated(aWorld.on_update<LocalComponent>().connect<&EquipmentDispatch::OnBindingChanged>(this))
    , m_localRemoved(aWorld.on_destroy<LocalComponent>().connect<&EquipmentDispatch::OnBindingRemoved>(this))
    , m_formAdded(aWorld.on_construct<FormIdComponent>().connect<&EquipmentDispatch::OnBindingChanged>(this))
    , m_formUpdated(aWorld.on_update<FormIdComponent>().connect<&EquipmentDispatch::OnBindingChanged>(this))
    , m_formRemoved(aWorld.on_destroy<FormIdComponent>().connect<&EquipmentDispatch::OnBindingRemoved>(this))
{
    spdlog::info("EngineBridge equipment pilot enabled");
}

void EquipmentDispatch::OnBindingChanged(entt::registry& aRegistry, entt::entity aEntity) noexcept
{
    const auto* pForm = aRegistry.try_get<FormIdComponent>(aEntity);
    const auto* pLocal = aRegistry.try_get<LocalComponent>(aEntity);
    if (pForm && pLocal)
        m_ownership.Publish(entt::to_integral(aEntity), pForm->Id, pLocal->Id, pLocal->OwnershipEpoch);
    else
        m_ownership.Revoke(entt::to_integral(aEntity));
}

void EquipmentDispatch::OnBindingRemoved(entt::registry&, entt::entity aEntity) noexcept
{
    m_ownership.Revoke(entt::to_integral(aEntity));
}

void EquipmentDispatch::Enqueue(EquipmentChangeEvent aEvent) noexcept
{
    const auto stamp = m_ownership.Capture(aEvent.ActorId);
    if (!stamp)
        return;

    if (m_queued.fetch_add(1, std::memory_order_relaxed) >= kMaxQueuedEquipment)
    {
        m_queued.fetch_sub(1, std::memory_order_relaxed);
        if (!m_full.test_and_set(std::memory_order_relaxed))
            spdlog::warn("enginebridge_equipment result=queue_full limit={}", kMaxQueuedEquipment);
        return;
    }

    m_world.GetRunner().Queue([this, event = std::move(aEvent), captured = *stamp]() {
        Dispatch(std::move(event), captured);
    });
}

void EquipmentDispatch::Dispatch(EquipmentChangeEvent aEvent, const EquipmentOwnership::Stamp& acStamp) noexcept
{
    m_queued.fetch_sub(1, std::memory_order_relaxed);
    if (!m_ownership.IsCurrent(acStamp))
    {
        if (!m_stale.test_and_set(std::memory_order_relaxed))
            spdlog::debug("enginebridge_equipment result=stale");
        return;
    }

    aEvent.ServerId = acStamp.ServerId;
    aEvent.OwnershipEpoch = acStamp.Epoch;
    if (!m_accepted.test_and_set(std::memory_order_relaxed))
        spdlog::debug("enginebridge_equipment result=dispatched");
    m_world.GetDispatcher().trigger(std::move(aEvent));
}

EquipmentDispatch::UpdateScope::UpdateScope(EquipmentDispatch* apDispatch) noexcept
    : m_pDispatch(apDispatch)
    , m_entered(!apDispatch || !apDispatch->m_updating.test_and_set(std::memory_order_acquire))
{
    if (!m_entered && !m_pDispatch->m_overlap.test_and_set(std::memory_order_relaxed))
        spdlog::warn("enginebridge_equipment result=world_update_busy thread={}", GetCurrentThreadId());
}

EquipmentDispatch::UpdateScope::~UpdateScope() noexcept
{
    if (m_pDispatch && m_entered)
        m_pDispatch->m_updating.clear(std::memory_order_release);
}
}
