#include <TiltedOnlinePCH.h>

#include "World.h"

#include <atomic>

#include <EngineBridge/EquipmentDispatch.h>

#include <Services/DiscoveryService.h>
#include <Services/InputService.h>
#include <Services/TransportService.h>
#include <Services/RunnerService.h>
#include <Services/ImguiService.h>
#include <Services/PapyrusService.h>
#include <Services/DiscordService.h>
#include <Services/ObjectService.h>
#include <Services/QuestService.h>
#include <Services/ActorValueService.h>
#include <Services/InventoryService.h>
#include <Services/MagicService.h>
#include <Services/CommandService.h>
#include <Services/CalendarService.h>
#include <Services/StringCacheService.h>
#include <Services/PlayerService.h>
#include <Services/CombatService.h>
#include <Services/WeatherService.h>
#include <Services/MapService.h>

#include <Events/PreUpdateEvent.h>
#include <Events/UpdateEvent.h>

#include <ModCompat/BehaviorVar.h>  

namespace
{
class ScopedWorldUpdateProbe
{
public:
    ScopedWorldUpdateProbe() noexcept
        : m_enabled(spdlog::default_logger()->should_log(spdlog::level::debug))
    {
        if (!m_enabled)
            return;

        const uint32_t cThread = GetCurrentThreadId();
        const uint32_t cPrevious = s_lastThread.exchange(cThread, std::memory_order_relaxed);
        const uint32_t cActive = s_active.fetch_add(1, std::memory_order_relaxed) + 1;
        ++s_depth;

        if (cPrevious == 0)
            spdlog::debug("world_update_context result=first_update thread={}", cThread);
        else if (cPrevious != cThread && !s_threadChanged.test_and_set(std::memory_order_relaxed))
            spdlog::debug("world_update_context result=thread_changed thread={} previous_thread={}", cThread, cPrevious);

        if (s_depth > 1 && !s_reentered.test_and_set(std::memory_order_relaxed))
            spdlog::warn("world_update_context result=reentered thread={} depth={}", cThread, s_depth);
        if (cActive > s_depth && !s_overlapped.test_and_set(std::memory_order_relaxed))
            spdlog::warn("world_update_context result=overlap thread={} active={} depth={}", cThread, cActive, s_depth);
    }

    ~ScopedWorldUpdateProbe() noexcept
    {
        if (m_enabled)
        {
            --s_depth;
            s_active.fetch_sub(1, std::memory_order_relaxed);
        }
    }

    TP_NOCOPYMOVE(ScopedWorldUpdateProbe);

private:
    static inline std::atomic<uint32_t> s_lastThread{0};
    static inline std::atomic<uint32_t> s_active{0};
    static inline thread_local uint32_t s_depth{0};
    static inline std::atomic_flag s_threadChanged = ATOMIC_FLAG_INIT;
    static inline std::atomic_flag s_reentered = ATOMIC_FLAG_INIT;
    static inline std::atomic_flag s_overlapped = ATOMIC_FLAG_INIT;

    const bool m_enabled;
};
}

World::World()
    : m_runner(m_dispatcher)
    , m_transport(*this, m_dispatcher)
    , m_modSystem(m_dispatcher)
    , m_lastFrameTime{std::chrono::high_resolution_clock::now()}
{
    if (EngineBridge::EquipmentDispatch::IsEnabled())
        m_equipmentDispatch = std::make_unique<EngineBridge::EquipmentDispatch>(*this);

    ctx().emplace<ImguiService>();
    ctx().emplace<DiscoveryService>(*this, m_dispatcher);
    ctx().emplace<OverlayService>(*this, m_transport, m_dispatcher);
    ctx().emplace<InputService>(ctx().at<OverlayService>());
    ctx().emplace<CharacterService>(*this, m_dispatcher, m_transport);
    ctx().emplace<DebugService>(m_dispatcher, *this, m_transport, ctx().at<ImguiService>());
    ctx().emplace<PapyrusService>(m_dispatcher);
    ctx().emplace<DiscordService>(m_dispatcher);
    ctx().emplace<ObjectService>(*this, m_dispatcher, m_transport);
    ctx().emplace<CalendarService>(*this, m_dispatcher, m_transport);
    ctx().emplace<QuestService>(*this, m_dispatcher);
    ctx().emplace<PartyService>(*this, m_dispatcher, m_transport);
    ctx().emplace<ActorValueService>(*this, m_dispatcher, m_transport);
    ctx().emplace<InventoryService>(*this, m_dispatcher, m_transport);
    ctx().emplace<MagicService>(*this, m_dispatcher, m_transport);
    ctx().emplace<CommandService>(*this, m_transport, m_dispatcher);
    ctx().emplace<PlayerService>(*this, m_dispatcher, m_transport);
    ctx().emplace<StringCacheService>(m_dispatcher);
    ctx().emplace<CombatService>(*this, m_transport, m_dispatcher);
    ctx().emplace<WeatherService>(*this, m_transport, m_dispatcher);
    ctx().emplace<MapService>(*this, m_dispatcher, m_transport);

    BehaviorVar::Get()->Init();
}

World::~World() = default;

void World::Update() noexcept
{
    const ScopedWorldUpdateProbe cUpdateProbe;
    const EngineBridge::EquipmentDispatch::UpdateScope cEquipmentUpdate(m_equipmentDispatch.get());
    if (!cEquipmentUpdate)
        return;
    const auto cNow = std::chrono::high_resolution_clock::now();
    const auto cDelta = cNow - m_lastFrameTime;
    m_lastFrameTime = cNow;

    const auto cDeltaSeconds = std::chrono::duration_cast<std::chrono::duration<double>>(cDelta).count();

    m_dispatcher.trigger(PreUpdateEvent(cDeltaSeconds));

    // Force run this before so we get the tasks scheduled to run
    m_runner.OnUpdate(UpdateEvent(cDeltaSeconds));
    m_dispatcher.trigger(UpdateEvent(cDeltaSeconds));
}

RunnerService& World::GetRunner() noexcept
{
    return m_runner;
}

TransportService& World::GetTransport() noexcept
{
    return m_transport;
}

ModSystem& World::GetModSystem() noexcept
{
    return m_modSystem;
}

uint64_t World::GetTick() const noexcept
{
    return m_transport.GetClock().GetCurrentTick();
}

void World::Create() noexcept
{
    if (!entt::locator<World>::has_value())
    {
        entt::locator<World>::emplace();
    }
}

World& World::Get() noexcept
{
    return entt::locator<World>::value();
}
