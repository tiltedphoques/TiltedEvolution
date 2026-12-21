#pragma once

/**
 * @brief Dispatched when the engine ends the interaction between a local rider and its mount, however the rider got off.
 */
struct DismountEvent
{
    DismountEvent(uint32_t aRiderID, uint32_t aMountID)
        : RiderID(aRiderID)
        , MountID(aMountID)
    {
    }

    uint32_t RiderID;
    uint32_t MountID;
};
