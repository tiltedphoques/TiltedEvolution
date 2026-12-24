#include <catch2/catch.hpp>

#include "../client/Systems/BodySync.h"

TEST_CASE("Appearance snapshots pause while editing and resume immediately on close", "[client.body_sync]")
{
    using namespace std::chrono_literals;
    BodySnapshotClock clock{};
    const BodySnapshotClock::Clock::time_point now{};
    CHECK(clock.Ready(now, false));
    clock.Sent(now);
    CHECK_FALSE(clock.Ready(now + 50ms, true));
    CHECK(clock.Ready(now + 100ms, false));
    clock.Sent(now + 100ms);
    CHECK_FALSE(clock.Ready(now + 449ms, false));
    CHECK(clock.Ready(now + 450ms, false));
    clock.Sent(now + 450ms);
    CHECK(clock.Ready(now + 1450ms, false));
    clock.Sent(now + 1450ms);
    CHECK(clock.Ready(now + 2450ms, false));
    clock.Sent(now + 2450ms);
    CHECK_FALSE(clock.Ready(now + 5s, false));
    CHECK_FALSE(clock.Ready(now + 8s, true));
    CHECK(clock.Ready(now + 9s, false));
}

TEST_CASE("NPC bodies follow their owner and survive a handoff", "[client.body_sync]")
{
    BodyShape owner{};
    owner.Schema = 0x36D7CB47;
    owner.Values[3] = 900;
    BodyShape mine = owner;
    mine.Values[3] = -200;
    BodyShape empty{};
    empty.Schema = owner.Schema;

    NpcBodyState state{};
    SECTION("Nothing to share for an NPC without sliders")
    {
        CHECK_FALSE(state.Next(empty, 2.0, 10.0));
        CHECK_FALSE(state.Next(empty, 20.0, 10.0));
    }
    SECTION("The owner shares its own body, then only a change or a refresh")
    {
        auto share = state.Next(mine, 2.0, 10.0);
        REQUIRE(share);
        CHECK(share->Shape == mine);
        CHECK_FALSE(share->ShouldClearCorrection);
        CHECK_FALSE(state.Next(mine, 2.0, 10.0));
        CHECK(state.Next(mine, 10.0, 10.0));
        CHECK(state.Next(empty, 0.0, 10.0));
        CHECK_FALSE(state.Next(empty, 2.0, 10.0));
    }
    SECTION("A new owner keeps the body it was shown")
    {
        state.OnReceived(owner, mine);
        auto share = state.Next(mine, 2.0, 10.0);
        REQUIRE(share);
        CHECK(share->Shape == owner);
        CHECK_FALSE(share->ShouldClearCorrection);
    }
    SECTION("A change made in the new owner's game wins")
    {
        state.OnReceived(owner, mine);
        BodyShape changed = mine;
        changed.Values[10] = 50;
        auto share = state.Next(changed, 2.0, 10.0);
        REQUIRE(share);
        CHECK(share->Shape == changed);
        CHECK(share->ShouldClearCorrection);
        CHECK_FALSE(state.Received);
    }
}

TEST_CASE("NPC body sweep bounds work and finishes overloaded cycles", "[client.body_sync]")
{
    NpcBodySweep sweep{};
    CHECK_FALSE(sweep.Begin(1.99, 0));
    REQUIRE(sweep.Begin(0.02, 0));
    const double elapsed = sweep.Elapsed;
    for (size_t i = 0; i < 100; i += 4)
    {
        CHECK_FALSE(sweep.Begin(0.1, 100));
        CHECK(sweep.Elapsed == elapsed);
        REQUIRE(sweep.End(100) == i + 4);
        sweep.Cursor = sweep.End(100);
    }
    REQUIRE(sweep.Begin(0, 100));
    CHECK(sweep.Elapsed >= 2.49);
    CHECK(sweep.Cursor == 0);
    CHECK(sweep.End(3) == 3);
    sweep = {};
    CHECK_FALSE(sweep.Begin(0.1, 0));
}
