// STAB-032: the client folds inventory deltas that arrive before an actor's 3D is ready into the pending spawn
// snapshot (WaitingFor3D). These checks pin the fold semantics (Inventory::AddOrRemoveEntry) and the copy of the
// queued equipment messages, offline, without the game.
#include <TiltedCore/Stl.hpp>
#include <TiltedCore/Allocator.hpp>
#include <TiltedCore/Buffer.hpp>
#include <TiltedCore/Serialization.hpp>

#include <catch2/catch.hpp>

#include <Structs/Inventory.h>
#include <Messages/NotifyEquipmentChanges.h>

using namespace TiltedPhoques;

namespace
{
Inventory::Entry MakeEntry(uint32_t aBaseId, int32_t aCount, bool aWorn = false)
{
    Inventory::Entry entry{};
    entry.BaseId = GameId{0, aBaseId};
    entry.Count = aCount;
    entry.ExtraWorn = aWorn;
    return entry;
}

int32_t CountOf(const Inventory& aInventory, uint32_t aBaseId)
{
    int32_t total = 0;
    for (const auto& entry : aInventory.Entries)
    {
        if (entry.BaseId == GameId{0, aBaseId})
            total += entry.Count;
    }
    return total;
}
} // namespace

TEST_CASE("inventory.delta.fold: removal of the only weapon empties the stack", "[inventory.delta]")
{
    Inventory snapshot;
    snapshot.AddOrRemoveEntry(MakeEntry(0x1000, 1));
    snapshot.AddOrRemoveEntry(MakeEntry(0x1000, -1));
    REQUIRE(CountOf(snapshot, 0x1000) == 0);
    REQUIRE(snapshot.Entries.empty());
}

TEST_CASE("inventory.delta.fold: later additions stack and are not lost to the snapshot", "[inventory.delta]")
{
    Inventory snapshot;
    snapshot.AddOrRemoveEntry(MakeEntry(0x2000, 2));
    snapshot.AddOrRemoveEntry(MakeEntry(0x2000, 3));
    snapshot.AddOrRemoveEntry(MakeEntry(0x3000, 1));
    REQUIRE(CountOf(snapshot, 0x2000) == 5);
    REQUIRE(CountOf(snapshot, 0x3000) == 1);
}

TEST_CASE("inventory.delta.fold: conservation across an add and a remove of the same stack", "[inventory.delta]")
{
    Inventory snapshot;
    snapshot.AddOrRemoveEntry(MakeEntry(0x4000, 10));
    snapshot.AddOrRemoveEntry(MakeEntry(0x4000, -4));
    snapshot.AddOrRemoveEntry(MakeEntry(0x4000, 4));
    REQUIRE(CountOf(snapshot, 0x4000) == 10);
}

TEST_CASE("inventory.delta.fold: a removal that reaches zero never leaves a negative stack", "[inventory.delta]")
{
    Inventory snapshot;
    snapshot.AddOrRemoveEntry(MakeEntry(0x5000, 1));
    snapshot.AddOrRemoveEntry(MakeEntry(0x5000, -1));
    for (const auto& entry : snapshot.Entries)
        REQUIRE(entry.Count > 0);
}

TEST_CASE("equipment.deferred: a queued NotifyEquipmentChanges keeps every field when copied", "[inventory.delta]")
{
    NotifyEquipmentChanges original;
    original.ServerId = 0x300046;
    original.OwnershipEpoch = 2;
    original.ItemId = GameId{0, 0x214E0};
    original.EquipSlotId = GameId{0, 0x13F42};
    original.Count = 1;
    original.Unequip = false;

    Vector<NotifyEquipmentChanges> queue;
    queue.push_back(original);
    NotifyEquipmentChanges replayed = queue.front();

    REQUIRE(replayed == original);
    REQUIRE(replayed.OwnershipEpoch == 2);
    REQUIRE(replayed.ServerId == 0x300046);
}
