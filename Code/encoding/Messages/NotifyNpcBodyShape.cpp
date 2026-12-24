#include <Messages/NotifyNpcBodyShape.h>

void NotifyNpcBodyShape::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, ServerId);
    Shape.Serialize(aWriter);
}

void NotifyNpcBodyShape::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ServerMessage::DeserializeRaw(aReader);

    ServerId = Serialization::ReadVarInt(aReader) & 0xFFFFFFFF;
    Shape.Deserialize(aReader);
}
