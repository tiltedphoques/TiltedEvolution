#include <Messages/NotifyBodyShape.h>

void NotifyBodyShape::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, PlayerId);
    Shape.Serialize(aWriter);
    Serialization::WriteFloat(aWriter, Height);
}

void NotifyBodyShape::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ServerMessage::DeserializeRaw(aReader);

    PlayerId = Serialization::ReadVarInt(aReader) & 0xFFFFFFFF;
    Shape.Deserialize(aReader);
    Height = Serialization::ReadFloat(aReader);
}
