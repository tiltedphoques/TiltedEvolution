#pragma once

#include "Message.h"
#include <Structs/GameId.h>

struct NotifyTeachSpell final : ServerMessage
{
    static constexpr ServerOpcode Opcode = kNotifyTeachSpell;

    NotifyTeachSpell()
        : ServerMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const NotifyTeachSpell& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && SpellId == acRhs.SpellId && TeacherPlayerId == acRhs.TeacherPlayerId && TeacherName == acRhs.TeacherName;
    }

    GameId SpellId{};
    uint32_t TeacherPlayerId{};
    String TeacherName{};
};
