#include <TiltedOnlinePCH.h>

#include <Systems/PartyDamageSystem.h>

#include <World.h>
#include <Services/PartyService.h>

#include <Games/References.h>

namespace
{
// Players, and their summons: other players' summons are commanded by the local player on this client.
bool IsPlayerOrSummon(Actor* apActor) noexcept
{
    const auto* pExtension = apActor->GetExtension();
    if (pExtension && pExtension->IsPlayer())
        return true;

    Actor* pCommander = apActor->GetCommandingActor();
    return pCommander && pCommander->GetExtension() && pCommander->GetExtension()->IsPlayer();
}
} // namespace

float PartyDamageSystem::GetMultiplier(Actor* apHitter, Actor* apHittee) noexcept
{
    if (!World::Get().GetServerSettings().PartyDamageScaling || !apHitter || !apHittee || apHitter == apHittee)
        return 1.f;

    // Only damage to NPCs is scaled.
    const auto* pExHittee = apHittee->GetExtension();
    if (!pExHittee || pExHittee->IsPlayer() || !IsPlayerOrSummon(apHitter))
        return 1.f;

    // Hooks can run on engine worker threads: the party service keeps this count up to date on the main thread.
    return 1.f / static_cast<float>(World::Get().GetPartyService().GetConnectedMemberCount());
}
