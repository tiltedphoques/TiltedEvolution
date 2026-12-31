#pragma once

#include "Message.h"

struct RevivePlayerRequest final : ClientMessage
{
    static constexpr ClientOpcode Opcode = kRevivePlayerRequest;

    RevivePlayerRequest()
        : ClientMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const RevivePlayerRequest& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && TargetPlayerId == acRhs.TargetPlayerId && ProgressPercent == acRhs.ProgressPercent && Completed == acRhs.Completed;
    }

    uint32_t TargetPlayerId{};
    uint8_t ProgressPercent{};
    bool Completed{false};
};
