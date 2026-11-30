#include <Messages/NotifyServerShutdown.h>
#include <TiltedCore/Serialization.hpp>

void NotifyServerShutdown::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    TiltedPhoques::Serialization::WriteVarInt(aWriter, GraceMs);
}

void NotifyServerShutdown::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ServerMessage::DeserializeRaw(aReader);

    GraceMs = static_cast<uint32_t>(TiltedPhoques::Serialization::ReadVarInt(aReader));
}
