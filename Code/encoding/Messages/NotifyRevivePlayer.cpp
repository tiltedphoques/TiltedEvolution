#include <Messages/NotifyRevivePlayer.h>

void NotifyRevivePlayer::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, ReviverPlayerId);
    Serialization::WriteString(aWriter, ReviverName);
    aWriter.WriteBits(ProgressPercent, 8);
    aWriter.WriteBits(Completed ? 1 : 0, 1);
}

void NotifyRevivePlayer::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ServerMessage::DeserializeRaw(aReader);

    ReviverPlayerId = static_cast<uint32_t>(Serialization::ReadVarInt(aReader) & 0xFFFFFFFF);
    ReviverName = Serialization::ReadString(aReader);
    uint64_t tmp = 0;
    aReader.ReadBits(tmp, 8);
    ProgressPercent = static_cast<uint8_t>(tmp);
    aReader.ReadBits(tmp, 1);
    Completed = tmp != 0;
}
