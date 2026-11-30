#pragma once

#ifndef TP_INTERNAL_COMPONENTS_GUARD
#error Include Components.h instead
#endif

#include <Messages/CharacterSpawnRequest.h>
#include <Messages/NotifyEquipmentChanges.h>

struct WaitingFor3D
{
    WaitingFor3D(const CharacterSpawnRequest& aSpawnRequest)
        : SpawnRequest(aSpawnRequest)
    {
    }

    CharacterSpawnRequest SpawnRequest{};

    // Equipment changes of the current ownership epoch that arrived before the 3D was ready. SpawnRequest.InventoryContent
    // is applied wholesale (RemoveAllItems + re-add) when the 3D appears, so anything applied earlier would be wiped.
    // Inventory deltas are folded into the snapshot; equipment is replayed after it, in arrival order.
    Vector<NotifyEquipmentChanges> DeferredEquipment{};
};
