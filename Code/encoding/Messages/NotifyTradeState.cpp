#include "NotifyTradeState.h"

#include <TiltedCore/Serialization.hpp>

using TiltedPhoques::Serialization;

void NotifyTradeState::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    aWriter.WriteBits(State, 8);
    Serialization::WriteVarInt(aWriter, PartnerPlayerId);
    Serialization::WriteString(aWriter, PartnerName);
    Serialization::WriteString(aWriter, StatusMessage);
    Serialization::WriteVarInt(aWriter, MyGold);
    Serialization::WriteVarInt(aWriter, PartnerGold);
    Serialization::WriteBool(aWriter, MyReady);
    Serialization::WriteBool(aWriter, PartnerReady);
    Serialization::WriteBool(aWriter, MyConfirmed);
    Serialization::WriteBool(aWriter, PartnerConfirmed);

    Serialization::WriteVarInt(aWriter, MyItems.size());
    for (const auto& item : MyItems)
        item.Serialize(aWriter);

    Serialization::WriteVarInt(aWriter, PartnerItems.size());
    for (const auto& item : PartnerItems)
        item.Serialize(aWriter);
}

void NotifyTradeState::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    uint64_t tmp = 0;
    aReader.ReadBits(tmp, 8);
    State = static_cast<uint8_t>(tmp);
    PartnerPlayerId = static_cast<uint32_t>(Serialization::ReadVarInt(aReader));
    PartnerName = Serialization::ReadString(aReader);
    StatusMessage = Serialization::ReadString(aReader);
    MyGold = static_cast<uint32_t>(Serialization::ReadVarInt(aReader));
    PartnerGold = static_cast<uint32_t>(Serialization::ReadVarInt(aReader));
    MyReady = Serialization::ReadBool(aReader);
    PartnerReady = Serialization::ReadBool(aReader);
    MyConfirmed = Serialization::ReadBool(aReader);
    PartnerConfirmed = Serialization::ReadBool(aReader);

    const uint64_t cMyCount = Serialization::ReadVarInt(aReader);
    MyItems.clear();
    MyItems.reserve(static_cast<size_t>(std::min<uint64_t>(cMyCount, 32)));
    for (uint64_t i = 0; i < cMyCount && i < 32; ++i)
    {
        TradeOfferItem item{};
        item.Deserialize(aReader);
        MyItems.push_back(std::move(item));
    }

    const uint64_t cPartnerCount = Serialization::ReadVarInt(aReader);
    PartnerItems.clear();
    PartnerItems.reserve(static_cast<size_t>(std::min<uint64_t>(cPartnerCount, 32)));
    for (uint64_t i = 0; i < cPartnerCount && i < 32; ++i)
    {
        TradeOfferItem item{};
        item.Deserialize(aReader);
        PartnerItems.push_back(std::move(item));
    }
}
