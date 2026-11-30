#include <cstdlib>
#include <iostream>
#include <thread>

#include "EngineBridge/EquipmentOwnership.h"

using EngineBridge::EquipmentOwnership;

namespace
{
void Require(bool aCondition, const char* apDescription)
{
    if (!aCondition)
    {
        std::cerr << apDescription << '\n';
        std::exit(1);
    }
}

void TestCaptureAndHandoff()
{
    EquipmentOwnership bindings;
    Require(!bindings.Capture(44), "Absent actor captured");
    bindings.Publish(1, 44, 100, 0);
    Require(!bindings.Capture(44), "Unassigned epoch captured");

    bindings.Publish(1, 44, 100, 8);
    std::optional<EquipmentOwnership::Stamp> captured;
    std::thread producer([&] { captured = bindings.Capture(44); });
    producer.join();
    Require(captured && captured->ServerId == 100 && captured->Epoch == 8 &&
            bindings.IsCurrent(*captured), "Valid worker capture lost its original epoch");

    bindings.Publish(1, 44, 100, 8);
    Require(bindings.IsCurrent(*captured), "An unchanged binding invalidated an event");

    auto wrongEpoch = *captured;
    wrongEpoch.Epoch = 9;
    Require(!bindings.IsCurrent(wrongEpoch), "A modified epoch matched the original capture");

    bindings.Publish(1, 44, 100, 9);
    Require(!bindings.IsCurrent(*captured), "Stale event acquired a newer epoch");
    const auto updated = bindings.Capture(44);
    Require(updated && updated->Epoch == 9, "New epoch was not published");
    bindings.Revoke(1);
    Require(!bindings.IsCurrent(*updated), "Revoked actor accepted a queued event");

    bindings.Publish(1, 44, 100, 9);
    Require(!bindings.IsCurrent(*updated), "A republished identity revived a queued event");
}

void TestBindingReplacementAndAmbiguity()
{
    EquipmentOwnership bindings;
    bindings.Publish(1, 44, 100, 8);
    const auto original = bindings.Capture(44);
    Require(original.has_value(), "Initial binding missing");
    bindings.Publish(2, 44, 200, 4);
    Require(!bindings.Capture(44) && !bindings.IsCurrent(*original), "Duplicate form was routed");

    bindings.Revoke(1);
    const auto remaining = bindings.Capture(44);
    Require(remaining && remaining->EntityId == 2 && remaining->ServerId == 200, "Unique replacement not found");
    bindings.Publish(2, 45, 200, 4);
    Require(!bindings.Capture(44) && !bindings.IsCurrent(*remaining), "Moved form retained an old binding");
    Require(bindings.Capture(45).has_value(), "Moved form lost current binding");
}
}

int main()
{
    TestCaptureAndHandoff();
    TestBindingReplacementAndAmbiguity();
    return 0;
}
