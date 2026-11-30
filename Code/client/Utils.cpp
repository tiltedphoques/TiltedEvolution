#include <atomic>
#include <World.h>
#include <Components.h>
#include <Actor.h>

namespace Utils
{

static std::atomic<uint32_t> s_updateThreadId{0};

void NoteUpdateThread() noexcept
{
    s_updateThreadId.store(GetCurrentThreadId(), std::memory_order_relaxed);
}

void ReportUpdateThreadCheck(UpdateThreadCheckSite aSite) noexcept
{
    struct Samples
    {
        std::atomic_flag OnUpdate = ATOMIC_FLAG_INIT;
        std::atomic_flag OffUpdate = ATOMIC_FLAG_INIT;
        std::atomic_flag BeforeUpdate = ATOMIC_FLAG_INIT;
    };

    static Samples s_equipment;
    static Samples s_actorInventory;
    const bool cEquipment = aSite == UpdateThreadCheckSite::Equipment;
    auto& samples = cEquipment ? s_equipment : s_actorInventory;
    const char* cpSite = cEquipment ? "EquipManager" : "TESObjectREFR.actor_inventory";

    const uint32_t cUpdateThread = s_updateThreadId.load(std::memory_order_relaxed);
    const uint32_t cThread = GetCurrentThreadId();
    if (cUpdateThread != 0 && cUpdateThread != cThread)
    {
        if (!samples.OffUpdate.test_and_set(std::memory_order_relaxed))
            spdlog::warn("thread_check site={} thread={} update_thread={} result=off_update", cpSite, cThread, cUpdateThread);
        return;
    }

    if (!spdlog::default_logger()->should_log(spdlog::level::debug))
        return;

    auto& sample = cUpdateThread == 0 ? samples.BeforeUpdate : samples.OnUpdate;
    if (!sample.test_and_set(std::memory_order_relaxed))
        spdlog::debug("thread_check site={} thread={} update_thread={} result={}", cpSite, cThread, cUpdateThread,
                      cUpdateThread == 0 ? "before_update" : "on_update");
}


std::optional<uint32_t> GetServerId(entt::entity aEntity) noexcept
{
    const auto* pLocalComponent = World::Get().try_get<LocalComponent>(aEntity);
    const auto* pRemoteComponent = World::Get().try_get<RemoteComponent>(aEntity);
    const auto* pObjectComponent = World::Get().try_get<ObjectComponent>(aEntity);

    uint32_t serverId = -1;
    if (pLocalComponent)
        serverId = pLocalComponent->Id;
    else if (pRemoteComponent)
        serverId = pRemoteComponent->Id;
    else if (pObjectComponent)
        serverId = pObjectComponent->Id;
    else
    {
        const auto* pFormIdComponent = World::Get().try_get<FormIdComponent>(aEntity);
        spdlog::debug("{}: This entity has neither a local or remote component: {:X}, form id: {:X}", __FUNCTION__, to_integral(aEntity), pFormIdComponent ? pFormIdComponent->Id : 0);
        return std::nullopt;
    }

    return {serverId};
}

std::optional<entt::entity> FindEntityByServerId(const uint32_t aServerId) noexcept
{
    const auto localView = World::Get().view<LocalComponent>();
    const auto localIt = std::find_if(
        localView.begin(), localView.end(),
        [localView, aServerId](const entt::entity aEntity) { return localView.get<LocalComponent>(aEntity).Id == aServerId; });
    if (localIt != localView.end())
        return *localIt;

    const auto remoteView = World::Get().view<RemoteComponent>();
    const auto remoteIt = std::find_if(
        remoteView.begin(), remoteView.end(),
        [remoteView, aServerId](const entt::entity aEntity) { return remoteView.get<RemoteComponent>(aEntity).Id == aServerId; });
    if (remoteIt != remoteView.end())
        return *remoteIt;

    const auto objectView = World::Get().view<ObjectComponent>();
    const auto objectIt = std::find_if(
        objectView.begin(), objectView.end(),
        [objectView, aServerId](const entt::entity aEntity) { return objectView.get<ObjectComponent>(aEntity).Id == aServerId; });
    if (objectIt != objectView.end())
        return *objectIt;

    return std::nullopt;
}

std::optional<ActorOwnershipToken> GetLocalOwnershipToken(const uint32_t aFormId) noexcept
{
    auto view = World::Get().view<FormIdComponent, LocalComponent>();
    const auto it = std::find_if(view.begin(), view.end(), [view, aFormId](const entt::entity aEntity) { return view.get<FormIdComponent>(aEntity).Id == aFormId; });
    if (it == view.end())
        return std::nullopt;

    const auto& localComponent = view.get<LocalComponent>(*it);
    if (localComponent.OwnershipEpoch == 0)
        return std::nullopt;

    return ActorOwnershipToken{localComponent.Id, localComponent.OwnershipEpoch};
}

std::optional<ActorOwnershipToken> GetRemoteOwnershipToken(const uint32_t aFormId) noexcept
{
    auto view = World::Get().view<FormIdComponent, RemoteComponent>();
    const auto it = std::find_if(view.begin(), view.end(), [view, aFormId](const entt::entity aEntity) { return view.get<FormIdComponent>(aEntity).Id == aFormId; });
    if (it == view.end())
        return std::nullopt;

    const auto& remoteComponent = view.get<RemoteComponent>(*it);
    if (remoteComponent.OwnershipEpoch == 0)
        return std::nullopt;

    return ActorOwnershipToken{remoteComponent.Id, remoteComponent.OwnershipEpoch};
}

void ShowHudMessage(const TiltedPhoques::String& acMessage)
{
    using TShowHudMessage = void(const char*, const char*, bool);

    POINTER_SKYRIMSE(TShowHudMessage, s_showHudMessage, 52933);

    s_showHudMessage(acMessage.c_str(), nullptr, false);
}

} // namespace Utils
