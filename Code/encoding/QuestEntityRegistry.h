#pragma once

#include <cstdint>
#include <Structs/GameId.h>

/**
 * Quest Entity Registry (QER), pilot: verified quest alias table.
 *
 * A quest alias that CREATES its reference ("Create Reference to Object", ALCO) makes every client that runs the
 * alias fill create its own dynamic actor. The pilot gives those actors one canonical server entity, keyed by
 * (quest, alias, quest instance). Persistent aliases (unique actors, forced references) already have a stable
 * identity (their FormId) and are NOT listed here. Non-actor aliases (items) are excluded: this table is actors only.
 *
 * Source of the data: Skyrim.esm QUST 0002610C (MQ104 "Dragon Rising"), dumped with testlab/scripts/esm_quest_dump.py.
 * Never key on the actor base, name, local FormID, player or numeric quest stage alone.
 */
namespace QuestEntityRegistry
{
inline constexpr uint32_t kMq104QuestFormId = 0x0002610C;

struct PilotAlias
{
    uint32_t QuestFormId;
    uint32_t AliasId;
    uint32_t BaseNpcId; // object the alias creates (ALCO), for validation and diagnostics
    const char* Name;
};

inline constexpr PilotAlias kPilotAliases[] = {
    {kMq104QuestFormId, 25, 0x000A27CC, "Soldier1"},
    {kMq104QuestFormId, 30, 0x000A4A3B, "Soldier2"},
    {kMq104QuestFormId, 31, 0x00101996, "Soldier3"},
    {kMq104QuestFormId, 42, 0x00101997, "Soldier4"},
    {kMq104QuestFormId, 43, 0x000A4A3B, "Soldier5"},
    {kMq104QuestFormId, 44, 0x000A27CC, "Soldier6"},
    {kMq104QuestFormId, 36, 0x000BD05C, "Messenger"},
    {kMq104QuestFormId, 39, 0x000B799D, "Survivor"},
};

inline const PilotAlias* FindPilotAlias(const uint32_t aQuestFormId, const uint32_t aAliasId) noexcept
{
    for (const auto& alias : kPilotAliases)
    {
        if (alias.QuestFormId == aQuestFormId && alias.AliasId == aAliasId)
            return &alias;
    }
    return nullptr;
}

// Server ids of the base game use mod id 0 (Skyrim.esm); a client reports the quest as GameId{0, formId}.
inline const PilotAlias* FindPilotAlias(const GameId& aQuestId, const uint32_t aAliasId) noexcept
{
    if (aQuestId.ModId != 0)
        return nullptr;
    return FindPilotAlias(aQuestId.BaseId, aAliasId);
}
} // namespace QuestEntityRegistry
