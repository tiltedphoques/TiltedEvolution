#include <Messages/NotifyPlayerDowned.h>

void NotifyPlayerDowned::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, PlayerId);
    aWriter.WriteBits(IsDowned ? 1 : 0, 1);
    aWriter.WriteBits(IsPartyWipe ? 1 : 0, 1);
}

void NotifyPlayerDowned::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ServerMessage::DeserializeRaw(aReader);

    PlayerId = static_cast<uint32_t>(Serialization::ReadVarInt(aReader) & 0xFFFFFFFF);
    uint64_t tmp = 0;
    aReader.ReadBits(tmp, 1);
    IsDowned = tmp != 0;
    aReader.ReadBits(tmp, 1);
    IsPartyWipe = tmp != 0;
}
