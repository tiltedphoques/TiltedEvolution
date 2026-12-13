#pragma once

struct Actor;

/**
 * @brief Party damage scaling (server setting Gameplay:bPartyDamageScaling).
 *
 * When on, damage that players and their summons deal to NPCs is divided by the number of party members,
 * so fights in a party last about as long as alone. NPCs, followers and PvP keep full damage.
 */
struct PartyDamageSystem
{
    // What a hit's damage is multiplied by, 1 when scaling doesn't apply.
    static float GetMultiplier(Actor* apHitter, Actor* apHittee) noexcept;
};
