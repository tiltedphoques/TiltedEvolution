#pragma once

#ifndef TP_INTERNAL_COMPONENTS_GUARD
#error Include Components.h instead
#endif

/**
 * Provenance of a script-created (temporary) actor: the client that registered it and the local
 * reference id it used there. A client re-registering the same local reference with the same NPC
 * base adopts the existing entity instead of creating a second one.
 */
struct DynamicOriginComponent
{
    DynamicOriginComponent(uint32_t aCreatorPlayerId, uint32_t aLocalRefId)
        : CreatorPlayerId(aCreatorPlayerId)
        , LocalRefId(aLocalRefId)
    {
    }

    uint32_t CreatorPlayerId;
    uint32_t LocalRefId;
};
