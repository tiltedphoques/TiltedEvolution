#include <Structs/Factions.h>
#include <ReadCount.h>
#include <TiltedCore/Serialization.hpp>
#include <stdexcept>

using TiltedPhoques::Serialization;

bool Factions::operator==(const Factions& acRhs) const noexcept
{
    return NpcFactions == acRhs.NpcFactions && ExtraFactions == acRhs.ExtraFactions;
}

bool Factions::operator!=(const Factions& acRhs) const noexcept
{
    return !this->operator==(acRhs);
}

void Factions::Serialize(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    // Limit the number of factions to send
    Serialization::WriteVarInt(aWriter, NpcFactions.size() & 0x1FF);

    for (auto& entry : NpcFactions)
    {
        entry.Serialize(aWriter);
    }

    Serialization::WriteVarInt(aWriter, ExtraFactions.size() & 0x1FF);

    for (auto& entry : ExtraFactions)
    {
        entry.Serialize(aWriter);
    }
}

void Factions::Deserialize(TiltedPhoques::Buffer::Reader& aReader)
{
    auto npcCount = ReadBoundedCount(aReader);
    // These decoders run inside noexcept DeserializeRaw: a throw terminates the process, so a forged count from the
    // network must not throw. An out-of-range count drops the whole faction list instead (EVB-NET-01 N5).
    if (npcCount > 0x1FF)
    {
        NpcFactions.clear();
        ExtraFactions.clear();
        return;
    }

    NpcFactions.resize(npcCount);
    for (auto& entry : NpcFactions)
    {
        entry.Deserialize(aReader);
    }

    // No mask here: masking made the range check below unreachable and let a forged count desynchronise the parser.
    const uint64_t extraCount = Serialization::ReadVarInt(aReader);
    if (extraCount > 0x1FF)
    {
        NpcFactions.clear();
        ExtraFactions.clear();
        return;
    }

    ExtraFactions.resize(extraCount);
    for (auto& entry : ExtraFactions)
    {
        entry.Deserialize(aReader);
    }
}
