#include <Messages/TradeInventorySyncRequest.h>

#include <Decoding.h>

bool TradeInventorySyncRequest::FitsDecodeLimits() const noexcept
{
    if (Entries.size() > Inventory::kMaxEntries)
        return false;

    for (const auto& entry : Entries)
    {
        if (entry.EnchantData.Effects.size() > Inventory::kMaxEffects || entry.Potion.Effects.size() > Inventory::kMaxEffects ||
            entry.PoisonData.Effects.size() > Inventory::kMaxEffects)
            return false;
    }
    return true;
}

void TradeInventorySyncRequest::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, Entries.size());
    for (const auto& entry : Entries)
        entry.Serialize(aWriter);
}

void TradeInventorySyncRequest::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ClientMessage::DeserializeRaw(aReader);

    Decoding::ReadList(aReader, Entries, Inventory::kMaxEntries);
}
