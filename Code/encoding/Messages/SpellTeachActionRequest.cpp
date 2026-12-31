#include "SpellTeachActionRequest.h"

#include <TiltedCore/Serialization.hpp>

using TiltedPhoques::Serialization;

void SpellTeachActionRequest::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    aWriter.WriteBits(Action, 8);
    Serialization::WriteVarInt(aWriter, TargetPlayerId);
    SpellId.Serialize(aWriter);
    Serialization::WriteString(aWriter, SpellName);
    aWriter.WriteBits(Difficulty, 8);
}

void SpellTeachActionRequest::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    uint64_t tmp = 0;
    aReader.ReadBits(tmp, 8);
    Action = static_cast<uint8_t>(tmp);
    TargetPlayerId = static_cast<uint32_t>(Serialization::ReadVarInt(aReader));
    SpellId.Deserialize(aReader);
    SpellName = Serialization::ReadString(aReader);
    aReader.ReadBits(tmp, 8);
    Difficulty = static_cast<uint8_t>(tmp);
}
