#pragma once

#include "Message.h"

#include <Structs/BodyShape.h>

struct RequestBodyShape final : ClientMessage
{
    static constexpr ClientOpcode Opcode = kRequestBodyShape;

    RequestBodyShape()
        : ClientMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const RequestBodyShape& acRhs) const noexcept { return GetOpcode() == acRhs.GetOpcode() && Shape == acRhs.Shape && Height == acRhs.Height; }

    BodyShape Shape{};
    float Height{};
};
