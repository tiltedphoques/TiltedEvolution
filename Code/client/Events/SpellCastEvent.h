#pragma once

/**
 * @brief Dispatched when a spell has been cast locally.
 */
struct SpellCastEvent
{
    SpellCastEvent(uint32_t aCasterActorFormId, uint32_t aCastingSource, bool aIsDualCasting, uint32_t aSpellId, uint32_t aDesiredTargetID)
        : CasterActorFormId(aCasterActorFormId)
        , CastingSource(aCastingSource)
        , IsDualCasting(aIsDualCasting)
        , SpellId(aSpellId)
        , DesiredTargetID(aDesiredTargetID)
    {
    }

    uint32_t CasterActorFormId;
    uint32_t CastingSource;
    bool IsDualCasting;
    uint32_t SpellId;
    uint32_t DesiredTargetID;
};
