#pragma once

#include "Message.h"

#include <Structs/BodyShape.h>

struct NotifyNpcBodyShape final : ServerMessage
{
    static constexpr ServerOpcode Opcode = kNotifyNpcBodyShape;

    NotifyNpcBodyShape()
        : ServerMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const NotifyNpcBodyShape& acRhs) const noexcept { return GetOpcode() == acRhs.GetOpcode() && ServerId == acRhs.ServerId && Shape == acRhs.Shape; }

    uint32_t ServerId{};
    BodyShape Shape{};
};
