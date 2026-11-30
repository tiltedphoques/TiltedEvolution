#include <Messages/DrawWeaponRequest.h>
#include <ReadCount.h>

void DrawWeaponRequest::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Serialization::WriteVarInt(aWriter, Id);
    Serialization::WriteBool(aWriter, IsWeaponDrawn);
    if (HasOwnershipEpoch)
        Serialization::WriteVarInt(aWriter, OwnershipEpoch);
}

void DrawWeaponRequest::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ClientMessage::DeserializeRaw(aReader);

    Id = Serialization::ReadVarInt(aReader) & 0xFFFFFFFF;
    IsWeaponDrawn = Serialization::ReadBool(aReader);

    HasOwnershipEpoch = HasRemainingBits(aReader, 8);
    OwnershipEpoch = HasOwnershipEpoch ? static_cast<uint32_t>(Serialization::ReadVarInt(aReader) & 0xFFFFFFFF) : 0;
}
