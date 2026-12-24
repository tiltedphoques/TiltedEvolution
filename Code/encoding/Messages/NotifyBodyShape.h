#pragma once

#include "Message.h"

#include <Structs/BodyShape.h>

struct NotifyBodyShape final : ServerMessage
{
    static constexpr ServerOpcode Opcode = kNotifyBodyShape;

    NotifyBodyShape()
        : ServerMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const NotifyBodyShape& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && PlayerId == acRhs.PlayerId && Shape == acRhs.Shape && Height == acRhs.Height;
    }

    uint32_t PlayerId{};
    BodyShape Shape{};
    float Height{};
};
