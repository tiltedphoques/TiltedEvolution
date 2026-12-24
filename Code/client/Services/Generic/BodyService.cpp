#include <Services/BodyService.h>

#include <World.h>

#include <Events/ConnectedEvent.h>
#include <Events/DisconnectedEvent.h>
#include <Events/UpdateEvent.h>

#include <Messages/NotifyBodyShape.h>
#include <Messages/NotifyEquipmentChanges.h>
#include <Messages/NotifyInventoryChanges.h>
#include <Messages/NotifyInventorySnapshot.h>
#include <Messages/NotifyNpcBodyShape.h>
#include <Messages/RequestBodyShape.h>
#include <Messages/RequestNpcBodyShape.h>

#include <Forms/TESNPC.h>
#include <Forms/TESRace.h>
#include <Games/ActorExtension.h>
#include <Interface/UI.h>
#include <Misc/BSFixedString.h>
#include <ModCompat/BodyMorphs.h>
#include <NetImmerse/NiAVObject.h>
#include <NetImmerse/NiNode.h>
#include <PlayerCharacter.h>

namespace
{
// Null if the actor has no 3D
float* GetHeight(const Actor* apActor) noexcept
{
    using TGetObjectByName = NiAVObject*(NiAVObject*, const char**, char);
    POINTER_SKYRIMSE(TGetObjectByName, s_getObjectByName, 76207);

    auto* pRoot = reinterpret_cast<NiAVObject*>(const_cast<Actor*>(apActor)->GetNiNode());
    if (!pRoot)
        return nullptr;

    // RaceMenu's height slider scales this node
    static const BSFixedString s_name("NPC");
    const char* pName = s_name.data;
    auto* pNode = s_getObjectByName(pRoot, &pName, 1);

    return pNode ? &pNode->localScale : nullptr;
}

bool IsValidHeight(const float aHeight) noexcept
{
    return std::isfinite(aHeight) && aHeight >= 0.2f && aHeight <= 5.f;
}

int Read(Actor* apActor, BodyShape& aShape) noexcept
{
    return BodyMorphs::Run(apActor, BodyMorphs::kRead, &aShape.Schema, aShape.Values.data(), static_cast<uint32_t>(aShape.Values.size()));
}

int Apply(Actor* apActor, BodyShape aShape) noexcept
{
    return BodyMorphs::Run(apActor, BodyMorphs::kApply, &aShape.Schema, aShape.Values.data(), static_cast<uint32_t>(aShape.Values.size()));
}

void Refresh(Actor* apActor, uint32_t aSchema) noexcept
{
    BodyMorphs::Run(apActor, BodyMorphs::kRefresh, &aSchema, nullptr, 0);
}

void Clear(Actor* apActor) noexcept
{
    BodyMorphs::Run(apActor, BodyMorphs::kClear, nullptr, nullptr, 0);
}

bool IsMannequin(const Actor* apActor) noexcept
{
    constexpr uint32_t kMannequinRace = 0x10760A;

    const TESRace* pRace = apActor->race;
    if (!pRace)
    {
        const auto* pNpc = Cast<TESNPC>(apActor->baseForm);
        pRace = pNpc ? pNpc->originalRace : nullptr;
    }

    return pRace && pRace->formID == kMannequinRace;
}

bool CanSyncNpc(Actor* apActor) noexcept
{
    return apActor && !apActor->IsDeleted() && apActor->GetNiNode() && !apActor->GetExtension()->IsPlayer() && !IsMannequin(apActor);
}
} // namespace

BodyService::BodyService(World& aWorld, entt::dispatcher& aDispatcher, TransportService& aTransport) noexcept
    : m_world(aWorld)
    , m_transport(aTransport)
{
    m_updateConnection = aDispatcher.sink<UpdateEvent>().connect<&BodyService::OnUpdate>(this);
    m_connectedConnection = aDispatcher.sink<ConnectedEvent>().connect<&BodyService::OnConnected>(this);
    m_disconnectedConnection = aDispatcher.sink<DisconnectedEvent>().connect<&BodyService::OnDisconnected>(this);
    m_bodyShapeConnection = aDispatcher.sink<NotifyBodyShape>().connect<&BodyService::OnNotifyBodyShape>(this);
    m_npcBodyShapeConnection = aDispatcher.sink<NotifyNpcBodyShape>().connect<&BodyService::OnNotifyNpcBodyShape>(this);
    m_inventoryChangesConnection = aDispatcher.sink<NotifyInventoryChanges>().connect<&BodyService::OnNotifyInventoryChanges>(this);
    m_inventorySnapshotConnection = aDispatcher.sink<NotifyInventorySnapshot>().connect<&BodyService::OnNotifyInventorySnapshot>(this);
    m_equipmentChangesConnection = aDispatcher.sink<NotifyEquipmentChanges>().connect<&BodyService::OnNotifyEquipmentChanges>(this);
}

void BodyService::ClearRemotePlayer(Actor* apActor) noexcept
{
    if (apActor->IsTemporary() && !apActor->IsDeleted() && apActor->GetExtension()->IsRemotePlayer() && BodyMorphs::IsAvailable())
        Clear(apActor);
}

void BodyService::OnUpdate(const UpdateEvent& acEvent) noexcept
{
    if (!m_transport.IsConnected())
        return;

    RunLocalPlayer();
    RunLocalNpcs(acEvent.Delta);
}

void BodyService::OnConnected(const ConnectedEvent&) noexcept
{
    m_snapshotClock = {};
}

void BodyService::OnDisconnected(const DisconnectedEvent&) noexcept
{
    // Otherwise the NPCs would keep the bodies from the other players' games
    for (const auto& [cFormId, cState] : m_npcStates)
    {
        auto* pActor = Cast<Actor>(TESForm::GetById(cFormId));
        if (cState.Received && pActor && !pActor->IsDeleted())
            Clear(pActor);
    }

    m_npcStates.clear();
    m_npcSweep = {};
    m_npcQueue.clear();
}

void BodyService::RunLocalPlayer() noexcept
{
    static const BSFixedString s_raceMenu("RaceSex Menu");

    const auto now = std::chrono::steady_clock::now();
    const auto* pUI = UI::Get();
    if (!pUI || !m_snapshotClock.Ready(now, pUI->GetMenuOpen(s_raceMenu)))
        return;

    auto* pPlayer = PlayerCharacter::Get();
    if (!pPlayer || !pPlayer->GetNiNode())
        return;

    m_snapshotClock.Sent(now);

    RequestBodyShape request{};
    if (!BodyMorphs::IsAvailable() || Read(pPlayer, request.Shape) <= 0)
        return;

    if (const float* pHeight = GetHeight(pPlayer); pHeight && IsValidHeight(*pHeight))
        request.Height = *pHeight;

    m_transport.Send(request);
}

void BodyService::RunLocalNpcs(const double aDelta) noexcept
{
    // Catches a preset that was applied on top of the correction later, e.g. when the NPC loaded again
    constexpr double cResendInterval = 10.0;

    const bool cIsNewSweep = m_npcSweep.Begin(aDelta, m_npcQueue.size());
    if ((!cIsNewSweep && m_npcSweep.Cursor == m_npcQueue.size()) || !BodyMorphs::IsAvailable())
        return;

    const auto view = m_world.view<FormIdComponent, LocalComponent>();
    if (cIsNewSweep)
    {
        for (auto it = m_npcStates.begin(); it != m_npcStates.end();)
        {
            const auto* pActor = Cast<Actor>(TESForm::GetById(it->first));
            it = !pActor || pActor->IsDeleted() ? m_npcStates.erase(it) : std::next(it);
        }

        m_npcQueue.clear();
        for (const auto entity : view)
            m_npcQueue.push_back(entity);
    }

    const size_t cEnd = m_npcSweep.End(m_npcQueue.size());
    while (m_npcSweep.Cursor < cEnd)
    {
        // Ownership can change between frames
        const auto entity = m_npcQueue[m_npcSweep.Cursor++];
        if (!m_world.valid(entity) || !view.contains(entity) || m_world.all_of<PlayerComponent>(entity))
            continue;

        const uint32_t cFormId = view.get<FormIdComponent>(entity).Id;
        auto* pActor = Cast<Actor>(TESForm::GetById(cFormId));
        BodyShape shape{};
        if (!CanSyncNpc(pActor) || Read(pActor, shape) <= 0)
            continue;

        const auto share = m_npcStates[cFormId].Next(shape, m_npcSweep.Elapsed, cResendInterval);
        if (!share)
            continue;

        if (share->ShouldClearCorrection)
            Clear(pActor);

        const auto& localComponent = view.get<LocalComponent>(entity);

        RequestNpcBodyShape request{};
        request.ServerId = localComponent.Id;
        request.OwnershipEpoch = localComponent.OwnershipEpoch;
        request.Shape = share->Shape;
        m_transport.Send(request);
    }
}

void BodyService::OnNotifyBodyShape(const NotifyBodyShape& acMessage) const noexcept
{
    if (!BodyMorphs::IsAvailable())
        return;

    const auto view = m_world.view<PlayerComponent, RemoteComponent, FormIdComponent>(entt::exclude<LocalComponent, WaitingFor3D>);
    for (const auto entity : view)
    {
        if (view.get<PlayerComponent>(entity).Id != acMessage.PlayerId)
            continue;

        const uint32_t cFormId = view.get<FormIdComponent>(entity).Id;
        auto& remoteComponent = view.get<RemoteComponent>(entity);
        auto* pActor = Cast<Actor>(TESForm::GetById(cFormId));
        if (remoteComponent.CachedRefId != cFormId || !pActor || !pActor->IsTemporary() || pActor->IsDeleted() || !pActor->GetExtension()->IsRemotePlayer() || !pActor->GetNiNode())
            continue;

        // A new model starts at the normal height again
        if (float* pHeight = GetHeight(pActor); pHeight && IsValidHeight(acMessage.Height) && std::abs(*pHeight - acMessage.Height) > 0.001f)
        {
            *pHeight = acMessage.Height;
            remoteComponent.IsBodyRefreshPending = true;
        }

        const int cResult = Apply(pActor, acMessage.Shape);
        if (cResult > 0)
        {
            remoteComponent.IsBodyRefreshPending = true;
            spdlog::info("Updated {} body sliders of player {:X}", cResult, acMessage.PlayerId);
        }
        else if (cResult == 0 && remoteComponent.IsBodyRefreshPending)
        {
            // Once more after the values settled, the model may have been replaced in between
            Refresh(pActor, acMessage.Shape.Schema);
            remoteComponent.IsBodyRefreshPending = false;
        }
        return;
    }
}

void BodyService::OnNotifyNpcBodyShape(const NotifyNpcBodyShape& acMessage) noexcept
{
    if (!BodyMorphs::IsAvailable())
        return;

    const auto view = m_world.view<FormIdComponent, RemoteComponent>(entt::exclude<LocalComponent, WaitingFor3D, PlayerComponent>);
    for (const auto entity : view)
    {
        if (view.get<RemoteComponent>(entity).Id != acMessage.ServerId)
            continue;

        const uint32_t cFormId = view.get<FormIdComponent>(entity).Id;
        auto* pActor = Cast<Actor>(TESForm::GetById(cFormId));
        BodyShape shape{};
        if (!CanSyncNpc(pActor) || Read(pActor, shape) <= 0)
            return;

        auto& state = m_npcStates[cFormId];
        state.OnReceived(acMessage.Shape, shape);

        const int cResult = Apply(pActor, acMessage.Shape);
        if (cResult > 0)
            state.IsRefreshPending = true;
        else if (cResult == 0 && state.IsRefreshPending)
        {
            Refresh(pActor, acMessage.Shape.Schema);
            state.IsRefreshPending = false;
        }
        return;
    }
}

void BodyService::OnNotifyInventoryChanges(const NotifyInventoryChanges& acMessage) const noexcept
{
    QueueRefresh(acMessage.ServerId);
}

void BodyService::OnNotifyInventorySnapshot(const NotifyInventorySnapshot& acMessage) const noexcept
{
    QueueRefresh(acMessage.ServerId);
}

void BodyService::OnNotifyEquipmentChanges(const NotifyEquipmentChanges& acMessage) const noexcept
{
    QueueRefresh(acMessage.ServerId);
}

// New armor comes with a new model, which needs the sliders too
void BodyService::QueueRefresh(const uint32_t aServerId) const noexcept
{
    const auto view = m_world.view<PlayerComponent, RemoteComponent>();
    for (const auto entity : view)
    {
        auto& remoteComponent = view.get<RemoteComponent>(entity);
        if (remoteComponent.Id == aServerId)
        {
            remoteComponent.IsBodyRefreshPending = true;
            return;
        }
    }
}
