#include <Messages/RevivePlayerRequest.h>

void RevivePlayerRequest::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, TargetPlayerId);
    aWriter.WriteBits(ProgressPercent, 8);
    aWriter.WriteBits(Completed ? 1 : 0, 1);
}

void RevivePlayerRequest::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ClientMessage::DeserializeRaw(aReader);

    TargetPlayerId = static_cast<uint32_t>(Serialization::ReadVarInt(aReader) & 0xFFFFFFFF);
    uint64_t tmp = 0;
    aReader.ReadBits(tmp, 8);
    ProgressPercent = static_cast<uint8_t>(tmp);
    aReader.ReadBits(tmp, 1);
    Completed = tmp != 0;
}
