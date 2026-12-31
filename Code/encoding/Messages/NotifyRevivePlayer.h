#pragma once

#include "Message.h"

struct NotifyRevivePlayer final : ServerMessage
{
    static constexpr ServerOpcode Opcode = kNotifyRevivePlayer;

    NotifyRevivePlayer()
        : ServerMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const NotifyRevivePlayer& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && ReviverPlayerId == acRhs.ReviverPlayerId && ReviverName == acRhs.ReviverName && ProgressPercent == acRhs.ProgressPercent && Completed == acRhs.Completed;
    }

    uint32_t ReviverPlayerId{};
    String ReviverName{};
    uint8_t ProgressPercent{};
    bool Completed{false};
};
