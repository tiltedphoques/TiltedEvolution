#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace DownedLogic
{
inline constexpr float kDefaultBleedoutSeconds = 45.0f;
inline constexpr float kGiveUpSpeedMultiplier = 4.0f;
inline constexpr float kGiveUpInstantThresholdSeconds = 4.0f;
inline constexpr float kHoldReviveSeconds = 3.5f;
inline constexpr float kHealReviveThreshold = 25.0f;
inline constexpr float kReviveStartRangeUnits = 200.0f;
inline constexpr float kReviveHoldRangeUnits = 220.0f;
inline constexpr float kServerReviveMaxRangeUnits = 300.0f;
inline constexpr float kReviveHealthFraction = 0.40f;
inline constexpr float kReviveMinHealth = 25.0f;

/**
 * @brief Tracks remaining bleedout time (45s default, accelerated by holding Space).
 */
struct BleedoutTimer
{
    float MaxSeconds{kDefaultBleedoutSeconds};
    float RemainingSeconds{kDefaultBleedoutSeconds};

    void Reset(float aMaxSeconds = kDefaultBleedoutSeconds) noexcept
    {
        MaxSeconds = (aMaxSeconds > 0.0f) ? aMaxSeconds : kDefaultBleedoutSeconds;
        RemainingSeconds = MaxSeconds;
    }

    /**
     * @brief Advance timer by delta seconds. Returns true if bleedout expired.
     */
    bool Update(float aDeltaSeconds, bool aHoldingGiveUp) noexcept
    {
        if (aDeltaSeconds <= 0.0f)
            return RemainingSeconds <= 0.0f;

        if (aHoldingGiveUp && RemainingSeconds <= kGiveUpInstantThresholdSeconds)
        {
            RemainingSeconds = 0.0f;
            return true;
        }

        const float cRate = aHoldingGiveUp ? kGiveUpSpeedMultiplier : 1.0f;
        RemainingSeconds = std::max(0.0f, RemainingSeconds - (aDeltaSeconds * cRate));
        return RemainingSeconds <= 0.0f;
    }

    [[nodiscard]] bool IsExpired() const noexcept { return RemainingSeconds <= 0.0f; }
};

/**
 * @brief Tracks CoD-style hold-E revive progress (0..3.5s -> 0..100%).
 */
struct HoldReviveChannel
{
    uint32_t TargetPlayerId{0};
    float DurationSeconds{kHoldReviveSeconds};
    float ElapsedSeconds{0.0f};

    void Cancel() noexcept
    {
        TargetPlayerId = 0;
        ElapsedSeconds = 0.0f;
    }

    /**
     * @brief Update hold channel. Returns true on the tick it completes (reaches 100%).
     */
    bool Update(uint32_t aTargetPlayerId, float aDeltaSeconds, bool aHoldingKey, bool aCanRevive) noexcept
    {
        if (aTargetPlayerId == 0 || !aHoldingKey || !aCanRevive)
        {
            Cancel();
            return false;
        }

        if (TargetPlayerId != aTargetPlayerId)
        {
            TargetPlayerId = aTargetPlayerId;
            ElapsedSeconds = 0.0f;
        }

        if (aDeltaSeconds > 0.0f)
            ElapsedSeconds = std::min(DurationSeconds, ElapsedSeconds + aDeltaSeconds);

        return ElapsedSeconds >= DurationSeconds;
    }

    [[nodiscard]] uint8_t GetProgressPercent() const noexcept
    {
        if (DurationSeconds <= 0.0f)
            return 100;
        const float cRatio = std::clamp(ElapsedSeconds / DurationSeconds, 0.0f, 1.0f);
        return static_cast<uint8_t>(cRatio * 100.0f + 0.5f);
    }

    [[nodiscard]] bool IsActive() const noexcept { return TargetPlayerId != 0 && ElapsedSeconds > 0.0f; }
};

/**
 * @brief Accumulates healing spell restoration toward reviving a downed ally.
 *        Concentration spells (e.g. Healing Hands) require reaching threshold;
 *        Fire-and-Forget spells (e.g. Heal Other / Grand Healing) revive immediately.
 */
struct HealReviveAccumulator
{
    float Threshold{kHealReviveThreshold};
    float Accumulated{0.0f};

    void Reset() noexcept { Accumulated = 0.0f; }

    /**
     * @brief Record a beneficial health restoration effect. Returns true when revive should trigger.
     */
    bool AddHeal(float aMagnitude, bool aIsConcentration) noexcept
    {
        if (aMagnitude <= 0.0f)
            return false;

        if (!aIsConcentration)
        {
            Accumulated = Threshold;
            return true;
        }

        Accumulated += aMagnitude;
        return Accumulated >= Threshold;
    }
};

/**
 * @brief Returns true if a party has 2+ members and every member is currently downed.
 *        Solo players or 1-member parties always return false (they use direct 5s respawn).
 */
inline bool ShouldTriggerPartyWipe(const std::vector<bool>& acMemberDownedFlags) noexcept
{
    if (acMemberDownedFlags.size() < 2)
        return false;

    for (bool isDowned : acMemberDownedFlags)
    {
        if (!isDowned)
            return false;
    }
    return true;
}

/**
 * @brief Computes revived health: 40% of max HP, floored at kReviveMinHealth.
 */
inline float ComputeReviveHealth(float aMaxHealth) noexcept
{
    return std::max(kReviveMinHealth, aMaxHealth * kReviveHealthFraction);
}
} // namespace DownedLogic
