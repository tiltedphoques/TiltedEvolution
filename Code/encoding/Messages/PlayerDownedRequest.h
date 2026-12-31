#pragma once

#include "Message.h"

struct PlayerDownedRequest final : ClientMessage
{
    static constexpr ClientOpcode Opcode = kPlayerDownedRequest;

    PlayerDownedRequest()
        : ClientMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const PlayerDownedRequest& acRhs) const noexcept { return GetOpcode() == acRhs.GetOpcode() && IsDowned == acRhs.IsDowned; }

    bool IsDowned{false};
};
