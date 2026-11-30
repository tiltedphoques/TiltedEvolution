#include <Messages/NotifySettingsChange.h>
#include <ReadCount.h>
#include <TiltedCore/Serialization.hpp>

void NotifySettingsChange::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    Settings.Serialize(aWriter);
    Serialization::WriteVarInt(aWriter, Settings.ProtagonistMode ? 1u : 0u);
}

void NotifySettingsChange::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ServerMessage::DeserializeRaw(aReader);

    Settings.Deserialize(aReader);
    Settings.ProtagonistMode = HasRemainingBits(aReader, 8) && Serialization::ReadVarInt(aReader) == 1;
}
