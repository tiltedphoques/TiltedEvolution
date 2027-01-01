#pragma once

#include <Structs/Inventory.h>

/**
 * @brief Returns true for quest items and host-anchored unique items that must not be
 *        transferred or pickpocketed between players.
 */
inline bool IsProtectedUniqueItem(const GameId& acBaseId, bool aIsQuestItem) noexcept
{
    if (aIsQuestItem)
        return true;

    if (acBaseId.ModId == 0)
    {
        switch (acBaseId.BaseId)
        {
        case 0x000DF202: // Elder Scroll (Dragon)
        case 0x00039647: // Golden Claw (quest)
        case 0x000999E7: // Golden Claw (non-quest / display)
        case 0x0004E4EE: // Dragonstone
        case 0x0003A070: // Horn of Jurgen Windcaller
        case 0x00048C8B: // Jagged Crown
            return true;
        default:
            break;
        }
    }

    return false;
}

inline bool IsProtectedUniqueItem(const Inventory::Entry& acEntry) noexcept
{
    return IsProtectedUniqueItem(acEntry.BaseId, acEntry.IsQuestItem);
}
