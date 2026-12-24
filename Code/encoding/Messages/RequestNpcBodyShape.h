#pragma once

#include "Message.h"

#include <Structs/BodyShape.h>

struct RequestNpcBodyShape final : ClientMessage
{
    static constexpr ClientOpcode Opcode = kRequestNpcBodyShape;

    RequestNpcBodyShape()
        : ClientMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const RequestNpcBodyShape& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && ServerId == acRhs.ServerId && OwnershipEpoch == acRhs.OwnershipEpoch && Shape == acRhs.Shape;
    }

    uint32_t ServerId{};
    uint32_t OwnershipEpoch{};
    BodyShape Shape{};
};
