#pragma once

#include "Message.h"
#include <Structs/GameId.h>

struct NotifySpellTeach final : ServerMessage
{
    static constexpr ServerOpcode Opcode = kNotifySpellTeach;

    enum ActionType : uint8_t
    {
        kStartMinigame = 0,
        kCancelled = 1,
        kCompleted = 2,
        kError = 3,
        kPendingOffer = 4
    };

    NotifySpellTeach()
        : ServerMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const NotifySpellTeach& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && Action == acRhs.Action && TeacherPlayerId == acRhs.TeacherPlayerId && TeacherName == acRhs.TeacherName && SpellId == acRhs.SpellId && SpellName == acRhs.SpellName && Difficulty == acRhs.Difficulty;
    }

    uint8_t Action{kStartMinigame};
    uint32_t TeacherPlayerId{};
    String TeacherName{};
    GameId SpellId{};
    String SpellName{};
    uint8_t Difficulty{1};
};
