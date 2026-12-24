#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

/**
 * @brief Finds the interface that SKSE gives to its plugins inside the loaded SKSE module.
 *
 * Only reads memory. The table is constant and starts with SKSE's version, the game version, two zeros and four functions, which
 * occurs once. Anything else, such as another SKSE version that changed it, gives nothing.
 */
namespace SkseInterface
{
struct Table
{
    uint32_t Version, Runtime, EditorVersion, IsEditor;
    void* (*Query)(uint32_t);
    uint32_t (*GetHandle)();
    uint32_t (*GetReleaseIndex)();
    const void* (*GetPluginInfo)(const char*);
};
static_assert(sizeof(Table) == 48);

struct Messaging
{
    static constexpr uint32_t kId = 5;

    uint32_t Version;
    bool (*Listen)(uint32_t, const char*, void*);
    bool (*Dispatch)(uint32_t, uint32_t, void*, uint32_t, const char*);
};

struct Image
{
    explicit Image(const void* apModule) noexcept
        : Base(static_cast<const uint8_t*>(apModule))
    {
        if (!Base || Read<uint16_t>(0) != 0x5A4D)
            return;
        const uint32_t cHeader = Read<uint32_t>(0x3C);
        if (Read<uint32_t>(cHeader) != 0x4550)
            return;
        Size = Read<uint32_t>(cHeader + 24 + 56);
        Count = Read<uint16_t>(cHeader + 6);
        Sections = cHeader + 24 + Read<uint16_t>(cHeader + 20);
    }

    template <class T> [[nodiscard]] T Read(size_t aOffset) const noexcept
    {
        T value{};
        std::memcpy(&value, Base + aOffset, sizeof(T));
        return value;
    }

    [[nodiscard]] bool Contains(const void* apAddress) const noexcept
    {
        const auto* p = static_cast<const uint8_t*>(apAddress);
        return Base && p >= Base && p < Base + Size;
    }

    [[nodiscard]] bool IsCode(uint64_t aAddress) const noexcept
    {
        const uint64_t cOffset = aAddress - reinterpret_cast<uint64_t>(Base);
        for (uint32_t i = 0; i < Count; ++i)
        {
            const size_t cSection = Sections + i * 40;
            const uint32_t cStart = Read<uint32_t>(cSection + 12);
            if ((Read<uint32_t>(cSection + 36) & 0x20000000) && cOffset >= cStart && cOffset < uint64_t{cStart} + Read<uint32_t>(cSection + 8))
                return true;
        }
        return false;
    }

    const uint8_t* Base{};
    uint32_t Size{};
    uint32_t Count{};
    size_t Sections{};
};

inline const Table* Find(const Image& acImage, uint32_t aRuntime) noexcept
{
    const Table* pFound = nullptr;
    for (uint32_t i = 0; i < acImage.Count; ++i)
    {
        const size_t cSection = acImage.Sections + i * 40;
        const uint32_t cFlags = acImage.Read<uint32_t>(cSection + 36);
        // Readable data that isn't code and stays loaded
        if ((cFlags & 0x20000000) || (cFlags & 0x02000000) || !(cFlags & 0x40000000))
            continue;
        const size_t cStart = acImage.Read<uint32_t>(cSection + 12);
        const size_t cEnd = cStart + acImage.Read<uint32_t>(cSection + 8);
        for (size_t offset = cStart; offset + sizeof(Table) <= cEnd && offset + sizeof(Table) <= acImage.Size; offset += 8)
        {
            if (acImage.Read<uint32_t>(offset + 4) != aRuntime || !acImage.Read<uint32_t>(offset) || acImage.Read<uint64_t>(offset + 8) != 0)
                continue;
            bool isTable = true;
            for (size_t n = 0; n < 4 && isTable; ++n)
                isTable = acImage.IsCode(acImage.Read<uint64_t>(offset + 16 + n * 8));
            if (!isTable)
                continue;
            if (pFound)
                return nullptr;
            pFound = reinterpret_cast<const Table*>(acImage.Base + offset);
        }
    }
    return pFound;
}

inline const Messaging* FindMessaging(const Image& acImage, uint32_t aRuntime) noexcept
{
    const auto* pTable = Find(acImage, aRuntime);
    const auto* pMessaging = pTable ? static_cast<const Messaging*>(pTable->Query(Messaging::kId)) : nullptr;
    if (!pMessaging || !acImage.Contains(pMessaging) || pMessaging->Version < 2 || !acImage.IsCode(reinterpret_cast<uint64_t>(pMessaging->Dispatch)))
        return nullptr;
    return pMessaging;
}
} // namespace SkseInterface
