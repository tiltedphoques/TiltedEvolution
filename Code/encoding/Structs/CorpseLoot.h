#pragma once

#include "Inventory.h"

/**
 * @brief The local player's copy of the loot on one dead NPC.
 */
struct CorpseLoot
{
    // What the other players know about
    std::optional<Inventory> Shared{};
    // What is left for the local player. Empty once everything was taken, not set if nothing was taken yet.
    std::optional<Inventory> Remaining{};

    const Inventory& Select(const Inventory& acShared) const noexcept { return Remaining ? *Remaining : acShared; }

    /**
     * @brief Applies a change that everyone gets, e.g. a death item that was added late.
     */
    void ApplySharedChange(const Inventory::Entry& acEntry) noexcept
    {
        if (Shared)
            ApplyChange(*Shared, acEntry);
        if (Remaining)
            ApplyChange(*Remaining, acEntry);
    }

private:
    static void ApplyChange(Inventory& aInventory, const Inventory::Entry& acEntry) noexcept
    {
        // Removing an item that was already taken would add it with a negative count
        const bool cHasItem = std::any_of(aInventory.Entries.begin(), aInventory.Entries.end(), [&acEntry](const auto& acOther) { return acOther.CanBeMerged(acEntry); });
        if (acEntry.Count > 0 || cHasItem)
            aInventory.AddOrRemoveEntry(acEntry);
    }
};
