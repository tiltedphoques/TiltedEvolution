#pragma once

#include "Message.h"

struct NotifyPlayerDowned final : ServerMessage
{
    static constexpr ServerOpcode Opcode = kNotifyPlayerDowned;

    NotifyPlayerDowned()
        : ServerMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const NotifyPlayerDowned& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && PlayerId == acRhs.PlayerId && IsDowned == acRhs.IsDowned && IsPartyWipe == acRhs.IsPartyWipe;
    }

    uint32_t PlayerId{};
    bool IsDowned{false};
    bool IsPartyWipe{false};
};
