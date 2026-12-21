#include <TiltedOnlinePCH.h>

#include <Systems/InterpolationSystem.h>
#include <Components.h>

#include <AI/AIProcess.h>
#include <Misc/MiddleProcess.h>

#include <Games/References.h>
#include <Misc/BSFixedString.h>
#include <Structs/Skyrim/AnimationGraphDescriptor_HorseRootBehavior.h>
#include <World.h>

namespace
{
// Past the newest snapshot the actor keeps moving for at most this long, then holds still until data arrives
constexpr double cMaxExtrapolation = 150.0;
// Consecutive snapshots further apart than this are a teleport, not movement to interpolate across
constexpr float cTeleportDistance = 1024.f;
// Larger corrections snap instead of sliding the actor into place
constexpr float cMaxPositionCorrection = 256.f;
// Time constant of the correction fading out, ~95% of it is gone after three times this
constexpr double cPositionCorrectionTime = 50.0;
constexpr size_t cMaxTimePoints = 64;
// Speed of a horse above which it counts as moving, and below which it counts as stopped (hysteresis against flicker)
constexpr float cMountStartSpeed = 10.f;
constexpr float cMountStopSpeed = 1.f;
// The owner can report Speed 0 for a single snapshot while the horse is still running, a stop needs it to last this long (ms)
constexpr uint64_t cMountStopDelay = 300;
} // namespace

void InterpolationSystem::Update(Actor* apActor, InterpolationComponent& aInterpolationComponent, const double aNow) noexcept
{
    auto& clock = aInterpolationComponent.Clock;
    const double cDeltaTime = clock.Advance(aNow);

    auto& movements = aInterpolationComponent.TimePoints;

    if (movements.size() < 2)
        return;

    const double cRenderTick = clock.GetRenderTick();

    while (movements.size() > 2)
    {
        const auto& second = *(++movements.begin());
        if (cRenderTick >= static_cast<double>(second.Tick))
            movements.pop_front();
        else
            break;
    }

    const auto& first = *(movements.begin());
    const auto& second = *(++movements.begin());

    const auto tickDelta = static_cast<double>(second.Tick - first.Tick);
    const bool cIsTeleport = glm::distance(first.Position, second.Position) > cTeleportDistance;

    glm::vec3 position{};
    auto delta = 1.f;
    bool isExtrapolating = false;

    if (cRenderTick <= static_cast<double>(second.Tick))
    {
        if (tickDelta > 0.0)
            delta = static_cast<float>(std::clamp((cRenderTick - static_cast<double>(first.Tick)) / tickDelta, 0.0, 1.0));

        // Stay at the old position until the teleport happens
        if (cIsTeleport && delta < 1.f)
            delta = 0.f;

        position = TiltedPhoques::Lerp(first.Position, second.Position, delta);
    }
    else
    {
        // The next snapshot is late, keep going the way the actor was moving rather than freezing it
        position = second.Position;

        if (!cIsTeleport && tickDelta > 0.0)
        {
            const double cExtrapolationTime = std::min(cRenderTick - static_cast<double>(second.Tick), cMaxExtrapolation);
            position = TiltedPhoques::Lerp(first.Position, second.Position, static_cast<float>(1.0 + cExtrapolationTime / tickDelta));
            isExtrapolating = true;
        }
    }

    auto& positionError = aInterpolationComponent.PositionError;

    // The late snapshot arrived, so the actor is no longer where extrapolation put it
    if (aInterpolationComponent.HasNewTimePoint && aInterpolationComponent.IsExtrapolating)
        positionError = aInterpolationComponent.Position - position;

    if (cIsTeleport || glm::length(positionError) > cMaxPositionCorrection)
        positionError = {};
    else
        positionError *= static_cast<float>(std::exp(-cDeltaTime / cPositionCorrectionTime));

    aInterpolationComponent.HasNewTimePoint = false;
    aInterpolationComponent.IsExtrapolating = isExtrapolating;
    aInterpolationComponent.Position = position + positionError;

    // Don't try to move a null actor
    if (!apActor)
        return;

    apActor->ForcePosition(aInterpolationComponent.Position);
    apActor->LoadAnimationVariables(second.Variables);

    // The horse behavior enters and leaves locomotion on moveStart/moveStop (ActionMoveStart/ActionMoveStop). Remote horses don't
    // get them through the action sync (why is not verified), so derive them from the synced Speed (first float of the descriptor).
    // The engine sends PairEnd straight to the graph (BGSSynchronizedAnimationInstance, 32797), so the action sync never forwards
    // it and a remote horse stays in its mount state: send it before moveStart.
    if (apActor->GetExtension()->GraphDescriptorHash == AnimationGraphDescriptor_HorseRootBehavior::m_key && !second.Variables.Floats.empty())
    {
        const float cSpeed = second.Variables.Floats[0];
        const bool cWasMoving = aInterpolationComponent.IsMountMoving;
        if (!cWasMoving && cSpeed > cMountStartSpeed)
            aInterpolationComponent.IsMountMoving = true;
        else if (cWasMoving)
        {
            if (cSpeed >= cMountStopSpeed)
                aInterpolationComponent.MountLowSpeedSince = 0;
            else
            {
                if (aInterpolationComponent.MountLowSpeedSince == 0)
                    aInterpolationComponent.MountLowSpeedSince = second.Tick;
                if (second.Tick - aInterpolationComponent.MountLowSpeedSince >= cMountStopDelay)
                {
                    aInterpolationComponent.IsMountMoving = false;
                    aInterpolationComponent.MountLowSpeedSince = 0;
                }
            }
        }

        if (cWasMoving != aInterpolationComponent.IsMountMoving)
        {
            if (aInterpolationComponent.IsMountMoving)
            {
                // In horsebehavior.hkx, MountSynced/DismountSynced only leave on PairEnd and moveStart only exists outside
                // them. Assumed: PairEnd takes effect on the next graph update and moveStart returns false until then, so a
                // refused moveStart is retried on every snapshot until it is accepted.
                BSFixedString pairEnd("PairEnd");
                apActor->SendAnimationEvent(&pairEnd);
                BSFixedString moveStart("moveStart");
                if (!apActor->SendAnimationEvent(&moveStart))
                    aInterpolationComponent.IsMountMoving = false;
            }
            else
            {
                BSFixedString moveStop("moveStop");
                apActor->SendAnimationEvent(&moveStop);
            }
        }
    }

    if (apActor->currentProcess && apActor->currentProcess->middleProcess)
    {
        apActor->currentProcess->middleProcess->direction = second.Direction;
    }

    auto rotA = first.Rotation;
    auto rotB = second.Rotation;

    const auto deltaX = TiltedPhoques::DeltaAngle(rotA.x, rotB.x, true) * delta;
    const auto deltaY = TiltedPhoques::DeltaAngle(rotA.y, rotB.y, true) * delta;
    const auto deltaZ = TiltedPhoques::DeltaAngle(rotA.z, rotB.z, true) * delta;

    auto finalX = TiltedPhoques::Mod(rotA.x + deltaX, float(TiltedPhoques::Pi * 2));
    if (finalX > 0.f && finalX > float(TiltedPhoques::Pi / 2))
        finalX -= TiltedPhoques::Pi * 2;

    const auto finalY = TiltedPhoques::Mod(rotA.y + deltaY, float(TiltedPhoques::Pi * 2));
    const auto finalZ = TiltedPhoques::Mod(rotA.z + deltaZ, float(TiltedPhoques::Pi * 2));

    aInterpolationComponent.Yaw = finalZ;
    apActor->SetRotation(finalX, finalY, finalZ);

    auto* pProcess = apActor->currentProcess;
    if (!pProcess || !pProcess->middleProcess)
        return;

    pProcess->middleProcess->pitch = -finalX;

    if (apActor->GetExtension()->IsRemotePlayer())
    {
        if (second.HasLookAt)
        {
            const NiPoint3 cTarget = apActor->GetLookingAtLocation() + second.LookOffset;
            pProcess->SetHeadTrackTarget(apActor, cTarget);
        }
        else
        {
            pProcess->middleProcess->lookAt = false;
        }
    }
}

void InterpolationSystem::AddPoint(InterpolationComponent& aInterpolationComponent, InterpolationComponent::TimePoint aPoint, const double aArrivalTime) noexcept
{
    if (!aInterpolationComponent.Clock.AddSample(aArrivalTime, aPoint.Tick))
        return;

    auto& timePoints = aInterpolationComponent.TimePoints;

    // Snapshots are unreliable and can arrive out of order
    auto itor = std::begin(timePoints);
    while (itor != std::end(timePoints) && itor->Tick < aPoint.Tick)
        ++itor;

    timePoints.insert(itor, std::move(aPoint));
    aInterpolationComponent.HasNewTimePoint = true;

    while (timePoints.size() > cMaxTimePoints)
        timePoints.pop_front();
}

uint64_t InterpolationSystem::GetPlaybackTick(const InterpolationComponent& acInterpolationComponent) noexcept
{
    // The render tick stays at 0 until the first snapshot arrives
    return static_cast<uint64_t>(std::max(acInterpolationComponent.Clock.GetRenderTick(), 0.0));
}

InterpolationComponent& InterpolationSystem::Setup(World& aWorld, const entt::entity aEntity) noexcept
{
    return aWorld.emplace_or_replace<InterpolationComponent>(aEntity);
}

void InterpolationSystem::Clean(World& aWorld, const entt::entity aEntity) noexcept
{
    if (aWorld.all_of<InterpolationComponent>(aEntity))
        aWorld.remove<InterpolationComponent>(aEntity);
}
