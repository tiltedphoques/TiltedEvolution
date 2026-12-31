#include "NotifyTeachSpell.h"

#include <TiltedCore/Serialization.hpp>

using TiltedPhoques::Serialization;

void NotifyTeachSpell::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    SpellId.Serialize(aWriter);
    Serialization::WriteVarInt(aWriter, TeacherPlayerId);
    Serialization::WriteString(aWriter, TeacherName);
}

void NotifyTeachSpell::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    SpellId.Deserialize(aReader);
    TeacherPlayerId = Serialization::ReadVarInt(aReader) & 0xFFFFFFFF;
    TeacherName = Serialization::ReadString(aReader);
}
