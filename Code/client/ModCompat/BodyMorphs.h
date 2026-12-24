#pragma once

#include <cstdint>

struct TESObjectREFR;

/**
 * @brief Reads and corrects body sliders through RaceMenu, so everyone sees the same body.
 *
 * RaceMenu only hands its interface to SKSE plugins. This finds the interface table that the loaded SKSE gives to its plugins
 * and asks RaceMenu through SKSE's own messages, so no separate plugin has to be installed. Without RaceMenu nothing happens.
 * Must only be used on the main thread, once a game is loaded.
 */
namespace BodyMorphs
{
enum Operation : uint32_t
{
    kRead = 0,
    kApply = 1,
    kClear = 2,
    kRefresh = 3,
};

/**
 * @return False if RaceMenu isn't there or its body sliders can't be used.
 */
bool IsAvailable() noexcept;

/**
 * @return For kRead and kRefresh 1, for kApply and kClear the number of changed sliders, or a negative number if it failed.
 */
int Run(TESObjectREFR* apReference, uint32_t aOperation, uint32_t* apSchema, int16_t* apValues, uint32_t aCount) noexcept;
} // namespace BodyMorphs
