#pragma once

#include "Message.h"
#include <Structs/GameId.h>

struct SpellTeachActionRequest final : ClientMessage
{
    static constexpr ClientOpcode Opcode = kSpellTeachActionRequest;

    enum ActionType : uint8_t
    {
        kOfferSpell = 0,
        kCompleteMinigame = 1,
        kCancel = 2,
        kAcceptOffer = 3
    };

    SpellTeachActionRequest()
        : ClientMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const SpellTeachActionRequest& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && Action == acRhs.Action && TargetPlayerId == acRhs.TargetPlayerId && SpellId == acRhs.SpellId && SpellName == acRhs.SpellName && Difficulty == acRhs.Difficulty;
    }

    uint8_t Action{kOfferSpell};
    uint32_t TargetPlayerId{};
    GameId SpellId{};
    String SpellName{};
    uint8_t Difficulty{1};
};
