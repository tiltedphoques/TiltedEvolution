#include <catch2/catch.hpp>
#include <common/DownedLogic.h>

TEST_CASE("BleedoutTimer normal and give-up acceleration", "[downed.timer]")
{
    DownedLogic::BleedoutTimer timer;
    timer.Reset(45.0f);

    REQUIRE(timer.RemainingSeconds == Approx(45.0f));
    REQUIRE_FALSE(timer.Update(5.0f, false));
    REQUIRE(timer.RemainingSeconds == Approx(40.0f));

    // Holding Space accelerates bleedout 4x
    REQUIRE_FALSE(timer.Update(2.0f, true));
    REQUIRE(timer.RemainingSeconds == Approx(32.0f));

    // Near zero (<= 4s), holding Space finishes immediately
    timer.RemainingSeconds = 3.5f;
    REQUIRE(timer.Update(0.1f, true));
    REQUIRE(timer.RemainingSeconds == Approx(0.0f));
    REQUIRE(timer.IsExpired());
}

TEST_CASE("HoldReviveChannel progress and cancellation", "[downed.hold]")
{
    DownedLogic::HoldReviveChannel ch;

    REQUIRE_FALSE(ch.Update(2, 1.75f, true, true));
    REQUIRE(ch.GetProgressPercent() == 50);
    REQUIRE(ch.IsActive());

    // Releasing E cancels
    REQUIRE_FALSE(ch.Update(2, 0.1f, false, true));
    REQUIRE(ch.GetProgressPercent() == 0);
    REQUIRE_FALSE(ch.IsActive());

    // Losing range / menu open cancels
    REQUIRE_FALSE(ch.Update(2, 1.0f, true, true));
    REQUIRE_FALSE(ch.Update(2, 0.1f, true, false));
    REQUIRE(ch.GetProgressPercent() == 0);

    // Holding full duration completes
    REQUIRE_FALSE(ch.Update(2, 3.0f, true, true));
    REQUIRE(ch.Update(2, 0.5f, true, true));
    REQUIRE(ch.GetProgressPercent() == 100);
}

TEST_CASE("HealReviveAccumulator concentration vs instant", "[downed.heal]")
{
    DownedLogic::HealReviveAccumulator acc;

    // Concentration (Healing Hands) accumulates until threshold
    REQUIRE_FALSE(acc.AddHeal(10.0f, true));
    REQUIRE_FALSE(acc.AddHeal(10.0f, true));
    REQUIRE(acc.AddHeal(5.0f, true));

    // Fire-and-Forget (Heal Other / Grand Healing) revives immediately
    acc.Reset();
    REQUIRE(acc.AddHeal(1.0f, false));

    // Non-positive magnitude ignored
    acc.Reset();
    REQUIRE_FALSE(acc.AddHeal(0.0f, false));
    REQUIRE_FALSE(acc.AddHeal(-10.0f, true));
}

TEST_CASE("ShouldTriggerPartyWipe matrix scenarios", "[downed.wipe]")
{
    // Solo / 1-member party never triggers party wipe (uses direct 5s respawn)
    REQUIRE_FALSE(DownedLogic::ShouldTriggerPartyWipe({}));
    REQUIRE_FALSE(DownedLogic::ShouldTriggerPartyWipe({true}));
    REQUIRE_FALSE(DownedLogic::ShouldTriggerPartyWipe({false}));

    // 2+ party with at least one alive -> no wipe
    REQUIRE_FALSE(DownedLogic::ShouldTriggerPartyWipe({true, false}));
    REQUIRE_FALSE(DownedLogic::ShouldTriggerPartyWipe({true, true, false}));

    // 2+ party with all downed -> wipe
    REQUIRE(DownedLogic::ShouldTriggerPartyWipe({true, true}));
    REQUIRE(DownedLogic::ShouldTriggerPartyWipe({true, true, true}));
}

TEST_CASE("ComputeReviveHealth floors at 25 HP and uses 40%", "[downed.health]")
{
    REQUIRE(DownedLogic::ComputeReviveHealth(50.0f) == Approx(25.0f));
    REQUIRE(DownedLogic::ComputeReviveHealth(100.0f) == Approx(40.0f));
    REQUIRE(DownedLogic::ComputeReviveHealth(250.0f) == Approx(100.0f));
}
