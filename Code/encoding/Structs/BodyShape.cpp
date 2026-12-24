#include <Structs/BodyShape.h>

void BodyShape::Serialize(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    aWriter.WriteBits(Schema, 32);
    for (const int16_t value : Values)
        aWriter.WriteBits(static_cast<uint16_t>(value), 16);
}

void BodyShape::Deserialize(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    uint64_t data = 0;
    aReader.ReadBits(data, 32);
    Schema = data & 0xFFFFFFFF;

    for (int16_t& value : Values)
    {
        data = 0;
        aReader.ReadBits(data, 16);
        value = static_cast<int16_t>(data & 0xFFFF);
    }
}
