#pragma once

#include "Message.h"
#include <Structs/TradeOfferItem.h>

struct TradeActionRequest final : ClientMessage
{
    static constexpr ClientOpcode Opcode = kTradeActionRequest;

    enum ActionType : uint8_t
    {
        kOpen = 0,
        kAcceptInvite = 1,
        kDeclineInvite = 2,
        kUpdateOffer = 3,
        kSetReady = 4,
        kConfirm = 5,
        kCancel = 6
    };

    TradeActionRequest()
        : ClientMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const TradeActionRequest& acRhs) const noexcept
    {
        return GetOpcode() == acRhs.GetOpcode() && Action == acRhs.Action && TargetPlayerId == acRhs.TargetPlayerId && GoldOffer == acRhs.GoldOffer && Ready == acRhs.Ready && Items == acRhs.Items;
    }

    uint8_t Action{kOpen};
    uint32_t TargetPlayerId{};
    uint32_t GoldOffer{};
    bool Ready{false};
    TiltedPhoques::Vector<TradeOfferItem> Items{};
};
