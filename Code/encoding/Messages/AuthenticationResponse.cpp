#include <Messages/AuthenticationResponse.h>
#include <ReadCount.h>
#include <Protocol.h>

void AuthenticationResponse::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, static_cast<uint32_t>(Type));
    Serialization::WriteBool(aWriter, SKSEActive);
    Serialization::WriteBool(aWriter, MO2Active);
    Serialization::WriteString(aWriter, Version);
    UserMods.Serialize(aWriter);
    Settings.Serialize(aWriter);
    Serialization::WriteVarInt(aWriter, PlayerId);
    // ADR-0012 (a): appended after the legacy fields.
    Serialization::WriteVarInt(aWriter, ProtocolVersion);
    Serialization::WriteVarInt(aWriter, Capabilities);
    Serialization::WriteVarInt(aWriter, Settings.ProtagonistMode ? 1u : 0u);
}

void AuthenticationResponse::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    Type = static_cast<ResponseType>(Serialization::ReadVarInt(aReader) & 0xFFFFFFFF);
    SKSEActive = Serialization::ReadBool(aReader);
    MO2Active = Serialization::ReadBool(aReader);
    Version = ReadBoundedString(aReader);
    UserMods.Deserialize(aReader);
    Settings.Deserialize(aReader);
    PlayerId = Serialization::ReadVarInt(aReader) & 0xFFFFFFFF;

    Settings.ProtagonistMode = false;
    ProtocolVersion = 0;
    Capabilities = 0;
    if (HasRemainingBits(aReader, 8))
    {
        ProtocolVersion = static_cast<uint32_t>(Serialization::ReadVarInt(aReader) & 0xFFFFFFFF);
        if (HasRemainingBits(aReader, 8))
            Capabilities = Serialization::ReadVarInt(aReader);
        if (HasRemainingBits(aReader, 8))
            Settings.ProtagonistMode = Serialization::ReadVarInt(aReader) == 1;
    }
}
