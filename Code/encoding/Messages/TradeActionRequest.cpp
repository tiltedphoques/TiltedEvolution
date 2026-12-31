#include "TradeActionRequest.h"

#include <TiltedCore/Serialization.hpp>

using TiltedPhoques::Serialization;

void TradeActionRequest::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    aWriter.WriteBits(Action, 8);
    Serialization::WriteVarInt(aWriter, TargetPlayerId);
    Serialization::WriteVarInt(aWriter, GoldOffer);
    Serialization::WriteBool(aWriter, Ready);

    Serialization::WriteVarInt(aWriter, Items.size());
    for (const auto& item : Items)
        item.Serialize(aWriter);
}

void TradeActionRequest::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    uint64_t tmp = 0;
    aReader.ReadBits(tmp, 8);
    Action = static_cast<uint8_t>(tmp);
    TargetPlayerId = static_cast<uint32_t>(Serialization::ReadVarInt(aReader));
    GoldOffer = static_cast<uint32_t>(Serialization::ReadVarInt(aReader));
    Ready = Serialization::ReadBool(aReader);

    const uint64_t cCount = Serialization::ReadVarInt(aReader);
    Items.clear();
    Items.reserve(static_cast<size_t>(std::min<uint64_t>(cCount, 32)));
    for (uint64_t i = 0; i < cCount && i < 32; ++i)
    {
        TradeOfferItem item{};
        item.Deserialize(aReader);
        Items.push_back(std::move(item));
    }
}
