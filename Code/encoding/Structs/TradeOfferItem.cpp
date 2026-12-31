#include "TradeOfferItem.h"

#include <TiltedCore/Serialization.hpp>

using TiltedPhoques::Serialization;

void TradeOfferItem::Serialize(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    BaseId.Serialize(aWriter);
    Serialization::WriteVarInt(aWriter, Count);
    Serialization::WriteString(aWriter, Name);
    Serialization::WriteString(aWriter, Category);
}

void TradeOfferItem::Deserialize(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    BaseId.Deserialize(aReader);
    Count = static_cast<int32_t>(Serialization::ReadVarInt(aReader));
    Name = Serialization::ReadString(aReader);
    Category = Serialization::ReadString(aReader);
}
