#pragma once

#include <Windows.h>

#include <array>
#include <cstring>
#include <cstdint>
#include <string_view>

namespace EngineBridge
{
namespace EquipmentPreflight
{
struct Signature
{
    uint32_t Id;
    std::string_view Bytes;
};

// Skyrim SE 1.7.104.0. Verified against the Address Library V5 and the game executable.
// Each prefix identifies one entry in the runtime's .text section.
using namespace std::string_view_literals;
inline constexpr std::array kSignatures{
    Signature{38928, "\x40\x53\x56\x57\x41\x55\x48\x83\xec\x38\x48\x3b\x15\x2f\x0d\xb0"sv},
    Signature{38929, "\x40\x53\x56\x57\x41\x55\x48\x83\xec\x38\x48\x3b\x15\xcf\x09\xb0"sv},
    Signature{38930, "\x40\x56\x57\x41\x55\x41\x57\x48\x83\xec\x38\x48\x3b\x15\x6e\x06"sv},
    Signature{38933, "\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7c"
                     "\x24\x20\x41\x54\x41\x55\x41\x56\x48\x83\xec\x20\x48\x3b\x15\xcb\x02\xb0"sv},
    Signature{38934, "\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7c"
                     "\x24\x20\x41\x54\x41\x56\x41\x57\x48\x83\xec\x20\x48\x3b"sv},
    Signature{38935, "\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x48\x89\x7c"
                     "\x24\x20\x41\x54\x41\x55\x41\x56\x48\x83\xec\x20\x48\x3b\x15\x8b\xfd\xaf"sv},
    Signature{53926, "\x48\x8b\xc4\x55\x53\x56\x57\x41\x54\x41\x55\x41\x56\x41\x57\x48\x8d\xa8\x88\xfb"sv},
};

template <class Resolver>
uint32_t FirstMismatch(Resolver aResolve) noexcept
{
    const HANDLE cProcess = GetCurrentProcess();
    for (const auto& signature : kSignatures)
    {
        std::array<char, 36> bytes{};
        SIZE_T sizeRead = 0;
        if (signature.Bytes.size() > bytes.size() ||
            !ReadProcessMemory(cProcess, aResolve(signature.Id), bytes.data(), signature.Bytes.size(), &sizeRead) ||
            sizeRead != signature.Bytes.size())
            return signature.Id;
#ifdef TP_EVB_PREFLIGHT_TEST_CORRUPT_ID
        // QA-only build: simulate a diverging runtime for one ID without touching the game executable.
        if (signature.Id == TP_EVB_PREFLIGHT_TEST_CORRUPT_ID)
            bytes[0] = static_cast<char>(bytes[0] ^ 0xFF);
#endif
        if (std::memcmp(bytes.data(), signature.Bytes.data(), sizeRead) != 0)
            return signature.Id;
    }
    return 0;
}

// Post-commit check. FunctionHookManager::InstallDelayedHooks() ignores MH_CreateHook/MH_EnableHook failures and still
// records the hook as installed, so a partial attach is otherwise invisible. MinHook replaces the prologue with a
// relative JMP (E9); the audited prefix must be gone. Read-only; does not prove the detour target is correct.
template <class Resolver>
uint32_t FirstUnattached(Resolver aResolve) noexcept
{
    const HANDLE cProcess = GetCurrentProcess();
    for (const auto& signature : kSignatures)
    {
        std::array<char, 36> bytes{};
        SIZE_T sizeRead = 0;
        if (signature.Bytes.size() > bytes.size() ||
            !ReadProcessMemory(cProcess, aResolve(signature.Id), bytes.data(), signature.Bytes.size(), &sizeRead) ||
            sizeRead != signature.Bytes.size())
            return signature.Id;
        const bool cPatched = static_cast<unsigned char>(bytes[0]) == 0xE9 &&
                              std::memcmp(bytes.data(), signature.Bytes.data(), sizeRead) != 0;
#ifdef TP_EVB_ATTACH_TEST_FAIL_ID
        // QA-only build: simulate one hook that failed to attach.
        if (signature.Id == TP_EVB_ATTACH_TEST_FAIL_ID)
            return signature.Id;
#endif
        if (!cPatched)
            return signature.Id;
    }
    return 0;
}
}
}
