#include <TiltedOnlinePCH.h>

#include <Systems/PartyDamageSystem.h>

#include <World.h>
#include <Services/PartyService.h>
#include <Services/TransportService.h>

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

// The local player plus each other party member still connected, each counted once.
size_t CountPartyMembers() noexcept
{
    auto& world = World::Get();
    const auto& cMembers = world.GetPartyService().GetPartyMembers();
    const auto& cPlayers = world.GetPartyService().GetPlayers();
    const uint32_t cLocalId = world.GetTransport().GetLocalPlayerId();

    size_t count = 1;
    for (auto it = cMembers.begin(); it != cMembers.end(); ++it)
    {
        if (*it != cLocalId && cPlayers.find(*it) != cPlayers.end() && std::find(cMembers.begin(), it, *it) == it)
            ++count;
    }
    return count;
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

    return 1.f / static_cast<float>(CountPartyMembers());
}
