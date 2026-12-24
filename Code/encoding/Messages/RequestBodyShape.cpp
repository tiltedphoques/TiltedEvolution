#include <Messages/RequestBodyShape.h>

void RequestBodyShape::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Shape.Serialize(aWriter);
    Serialization::WriteFloat(aWriter, Height);
}

void RequestBodyShape::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ClientMessage::DeserializeRaw(aReader);

    Shape.Deserialize(aReader);
    Height = Serialization::ReadFloat(aReader);
}
