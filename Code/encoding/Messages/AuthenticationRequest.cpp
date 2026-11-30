#include <Messages/AuthenticationRequest.h>
#include <ReadCount.h>
#include <Protocol.h>

void AuthenticationRequest::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, DiscordId);
    Serialization::WriteBool(aWriter, SKSEActive);
    Serialization::WriteBool(aWriter, MO2Active);
    Serialization::WriteString(aWriter, Token);
    Serialization::WriteString(aWriter, Version);
    UserMods.Serialize(aWriter);
    Serialization::WriteString(aWriter, Username);
    WorldSpaceId.Serialize(aWriter);
    CellId.Serialize(aWriter);
    Serialization::WriteVarInt(aWriter, Level);
    PlayerTime.Serialize(aWriter);
    // ADR-0012 (a): appended after the legacy fields.
    Serialization::WriteVarInt(aWriter, ProtocolVersion);
    Serialization::WriteVarInt(aWriter, Capabilities);
}

void AuthenticationRequest::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ClientMessage::DeserializeRaw(aReader);

    DiscordId = Serialization::ReadVarInt(aReader);
    SKSEActive = Serialization::ReadBool(aReader);
    MO2Active = Serialization::ReadBool(aReader);
    Token = ReadBoundedString(aReader);
    Version = ReadBoundedString(aReader);
    UserMods.Deserialize(aReader);
    Username = ReadBoundedString(aReader);
    WorldSpaceId.Deserialize(aReader);
    CellId.Deserialize(aReader);
    Level = Serialization::ReadVarInt(aReader) & 0xFFFF;
    PlayerTime.Deserialize(aReader);

    // A legacy client does not send these: leave them at 0 (unknown / legacy).
    ProtocolVersion = 0;
    Capabilities = 0;
    if (HasRemainingBits(aReader, 8))
    {
        ProtocolVersion = static_cast<uint32_t>(Serialization::ReadVarInt(aReader) & 0xFFFFFFFF);
        if (HasRemainingBits(aReader, 8))
            Capabilities = Serialization::ReadVarInt(aReader);
    }
}
