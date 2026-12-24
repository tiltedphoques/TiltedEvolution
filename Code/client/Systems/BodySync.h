#pragma once

#include <Structs/BodyShape.h>

#include <algorithm>
#include <chrono>
#include <optional>

// Paces the snapshots of the local player. Waits while the character is being edited and follows up quickly afterwards.
// The regular ones are for players who join or come near later.
struct BodySnapshotClock
{
    using Clock = std::chrono::steady_clock;
    Clock::time_point Next{};
    bool IsEditing{};
    uint32_t FollowUps{};

    bool Ready(Clock::time_point aNow, bool aIsEditing) noexcept
    {
        if (aIsEditing)
        {
            IsEditing = true;
            return false;
        }
        return IsEditing || aNow >= Next;
    }

    void Sent(Clock::time_point aNow) noexcept
    {
        if (IsEditing)
        {
            IsEditing = false;
            FollowUps = 2;
            Next = aNow + std::chrono::milliseconds(350);
        }
        else if (FollowUps)
        {
            --FollowUps;
            Next = aNow + std::chrono::seconds(1);
        }
        else
            Next = aNow + std::chrono::seconds(3);
    }
};

/**
 * @brief What one game knows about an NPC's body, to decide what its owner shares.
 *
 * A game shows what the NPC's owner sent by adding a correction on top of its own values. When it becomes the owner,
 * it keeps sharing that body, unless the NPC's own values changed here since, e.g. a new OBody preset. Then that wins.
 */
struct NpcBodyState
{
    struct Share
    {
        BodyShape Shape{};
        // The local correction no longer applies and must be removed
        bool ShouldClearCorrection{};
    };

    std::optional<BodyShape> Received{};
    // The NPC's own values here when the last snapshot was received
    std::optional<BodyShape> Baseline{};
    std::optional<BodyShape> LastSent{};
    double SinceSent{};
    bool IsRefreshPending{};

    static bool IsEmpty(const BodyShape& acShape) noexcept
    {
        return std::all_of(acShape.Values.begin(), acShape.Values.end(), [](int16_t aValue) { return aValue == 0; });
    }

    void OnReceived(const BodyShape& acShape, const BodyShape& acNative) noexcept
    {
        Received = acShape;
        Baseline = acNative;
        LastSent.reset();
    }

    /**
     * @brief For the owner, given the NPC's own values here.
     * @return The body to send now, if any.
     */
    std::optional<Share> Next(const BodyShape& acNative, double aDelta, double aRefresh) noexcept
    {
        SinceSent += aDelta;
        bool isCleared = false;
        if (Received && (!Baseline || acNative != *Baseline))
        {
            Received.reset();
            Baseline.reset();
            isCleared = true;
        }

        const BodyShape& shape = Received ? *Received : acNative;
        // Most NPCs have no body sliders at all. Only send that once something else was sent.
        if (IsEmpty(shape) && (!LastSent || IsEmpty(*LastSent)) && !isCleared)
            return std::nullopt;
        if (!isCleared && LastSent && *LastSent == shape && SinceSent < aRefresh)
            return std::nullopt;

        LastSent = shape;
        SinceSent = 0.0;
        return Share{shape, isCleared};
    }
};

// Spreads the NPCs over several frames. A sweep always finishes before the next one begins.
struct NpcBodySweep
{
    double Timer{};
    double Elapsed{};
    size_t Cursor{};

    bool Begin(double aDelta, size_t aCount) noexcept
    {
        Timer += aDelta;
        if (Cursor < aCount || Timer < 2.0)
            return false;
        Elapsed = Timer;
        Timer = 0;
        Cursor = 0;
        return true;
    }

    size_t End(size_t aCount) const noexcept { return (std::min)(Cursor + 4, aCount); }
};
