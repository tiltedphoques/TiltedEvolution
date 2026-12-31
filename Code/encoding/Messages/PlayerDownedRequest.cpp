#include <Messages/PlayerDownedRequest.h>

void PlayerDownedRequest::SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept
{
    aWriter.WriteBits(IsDowned ? 1 : 0, 1);
}

void PlayerDownedRequest::DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    ClientMessage::DeserializeRaw(aReader);

    uint64_t tmp = 0;
    aReader.ReadBits(tmp, 1);
    IsDowned = tmp != 0;
}
