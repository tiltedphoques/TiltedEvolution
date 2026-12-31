#include "NotifySpellTeach.h"

#include <TiltedCore/Serialization.hpp>

using TiltedPhoques::Serialization;

void NotifySpellTeach::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    aWriter.WriteBits(Action, 8);
    Serialization::WriteVarInt(aWriter, TeacherPlayerId);
    Serialization::WriteString(aWriter, TeacherName);
    SpellId.Serialize(aWriter);
    Serialization::WriteString(aWriter, SpellName);
    aWriter.WriteBits(Difficulty, 8);
}

void NotifySpellTeach::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    uint64_t tmp = 0;
    aReader.ReadBits(tmp, 8);
    Action = static_cast<uint8_t>(tmp);
    TeacherPlayerId = static_cast<uint32_t>(Serialization::ReadVarInt(aReader));
    TeacherName = Serialization::ReadString(aReader);
    SpellId.Deserialize(aReader);
    SpellName = Serialization::ReadString(aReader);
    aReader.ReadBits(tmp, 8);
    Difficulty = static_cast<uint8_t>(tmp);
}
