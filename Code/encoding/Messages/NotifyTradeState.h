#pragma once

#include "Message.h"
#include <Structs/TradeOfferItem.h>

struct NotifyTradeState final : ServerMessage
{
    static constexpr ServerOpcode Opcode = kNotifyTradeState;

    enum StateType : uint8_t
    {
        kClosed = 0,
        kPendingIncoming = 1,
        kPendingOutgoing = 2,
        kActive = 3,
        kCompleted = 4,
        kError = 5
    };

    NotifyTradeState()
        : ServerMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const NotifyTradeState& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && State == acRhs.State && PartnerPlayerId == acRhs.PartnerPlayerId && PartnerName == acRhs.PartnerName && StatusMessage == acRhs.StatusMessage && MyGold == acRhs.MyGold && PartnerGold == acRhs.PartnerGold && MyReady == acRhs.MyReady && PartnerReady == acRhs.PartnerReady && MyConfirmed == acRhs.MyConfirmed && PartnerConfirmed == acRhs.PartnerConfirmed && MyItems == acRhs.MyItems && PartnerItems == acRhs.PartnerItems;
    }

    uint8_t State{kClosed};
    uint32_t PartnerPlayerId{};
    String PartnerName{};
    String StatusMessage{};
    uint32_t MyGold{};
    uint32_t PartnerGold{};
    bool MyReady{false};
    bool PartnerReady{false};
    bool MyConfirmed{false};
    bool PartnerConfirmed{false};
    TiltedPhoques::Vector<TradeOfferItem> MyItems{};
    TiltedPhoques::Vector<TradeOfferItem> PartnerItems{};
};
