#include <EngineBridge/EquipmentPreflight.h>

#include <cstdio>
#include <cstdlib>
#include <string>
#include <unordered_map>

int main()
{
    namespace preflight = EngineBridge::EquipmentPreflight;
    std::unordered_map<uint32_t, std::string> prefixes;
    for (const auto& entry : preflight::kSignatures)
        prefixes.emplace(entry.Id, entry.Bytes);

    const auto verify = [&prefixes](uint32_t aExpected) {
        const uint32_t result = preflight::FirstMismatch([&prefixes](uint32_t aId) -> const void* {
            const auto it = prefixes.find(aId);
            return it == prefixes.end() ? nullptr : it->second.data();
        });
        if (result != aExpected)
        {
            std::fprintf(stderr, "Expected failure ID %u, got %u\n", aExpected, result);
            std::exit(EXIT_FAILURE);
        }
    };

    verify(0);
    for (const auto& entry : preflight::kSignatures)
    {
        auto& bytes = prefixes.at(entry.Id);
        bytes.back() ^= 1;
        verify(entry.Id);
        bytes.back() ^= 1;
    }

    std::swap(prefixes.at(38933), prefixes.at(38935));
    verify(38933);
    std::swap(prefixes.at(38933), prefixes.at(38935));
    prefixes.erase(38929);
    verify(38929);

    // Post-attach verification: every audited prefix must be replaced by a relative JMP.
    std::unordered_map<uint32_t, std::string> live;
    for (const auto& entry : preflight::kSignatures)
    {
        live[entry.Id] = entry.Bytes;
        live[entry.Id][0] = static_cast<char>(0xE9);
        live[entry.Id][1] ^= 0x5A;
    }
    const auto attached = [&live](uint32_t aExpected) {
        const uint32_t result = preflight::FirstUnattached([&live](uint32_t aId) -> const void* {
            const auto it = live.find(aId);
            return it == live.end() ? nullptr : it->second.data();
        });
        if (result != aExpected)
        {
            std::fprintf(stderr, "Expected unattached ID %u, got %u\n", aExpected, result);
            std::exit(EXIT_FAILURE);
        }
    };
    attached(0);
    for (const auto& entry : preflight::kSignatures)
    {
        // Hook that never landed: the original prologue is still in place.
        std::string patched = live.at(entry.Id);
        live.at(entry.Id) = entry.Bytes;
        attached(entry.Id);
        // A different instruction at the entry is not a MinHook patch either.
        live.at(entry.Id) = patched;
        live.at(entry.Id)[0] = static_cast<char>(0x90);
        attached(entry.Id);
        live.at(entry.Id) = patched;
    }
    live.erase(38929);
    attached(38929);
    return EXIT_SUCCESS;
}
