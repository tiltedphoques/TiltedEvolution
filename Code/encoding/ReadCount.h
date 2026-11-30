#pragma once

#include <TiltedCore/Buffer.hpp>
#include <TiltedCore/Serialization.hpp>

#include <algorithm>
#include <cstdint>

// Reads an element count from an UNTRUSTED packet and bounds it by the bits still unread.
//
// Every serialized element takes at least one bit, so a valid packet never has a count larger than the bits left
// in it and is unaffected. A forged count (for example 2^40) would otherwise drive a decode loop for billions of
// iterations (100% CPU, audit A-14) or a huge resize() (out-of-memory). With the bound the loop can never run
// longer than the packet is big. Reads of the remaining count elements past the end simply stop early.
[[nodiscard]] inline uint32_t ReadBoundedCount(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    const uint64_t cCount = TiltedPhoques::Serialization::ReadVarInt(aReader);

    const uint64_t cTotalBits = static_cast<uint64_t>(aReader.GetBuffer()->GetSize()) * 8u;
    const uint64_t cPosition = static_cast<uint64_t>(aReader.GetBitPosition());
    const uint64_t cRemainingBits = cTotalBits > cPosition ? cTotalBits - cPosition : 0u;

    return static_cast<uint32_t>(std::min(cCount, cRemainingBits));
}

// Reads a length-prefixed string (same wire format as TiltedPhoques::Serialization::ReadString: VarInt byte count,
// then the bytes) from an UNTRUSTED packet. The library reader resizes to the forged length before reading, so a
// length such as 2^40 throws bad_alloc inside a noexcept decoder and terminates the process, including before
// authentication. Here the length is bounded by the bytes still unread; a longer claim yields an empty string.
// Verified against the library reader for every bit offset in TPTests ("Bounded string reader matches ...").
[[nodiscard]] inline TiltedPhoques::String ReadBoundedString(TiltedPhoques::Buffer::Reader& aReader) noexcept
{
    const uint64_t cLength = TiltedPhoques::Serialization::ReadVarInt(aReader);

    const uint64_t cTotalBits = static_cast<uint64_t>(aReader.GetBuffer()->GetSize()) * 8u;
    const uint64_t cPosition = static_cast<uint64_t>(aReader.GetBitPosition());
    const uint64_t cRemainingBytes = (cTotalBits > cPosition ? cTotalBits - cPosition : 0u) / 8u;

    TiltedPhoques::String result;
    if (cLength > cRemainingBytes)
        return result;

    // The library format aligns to the next byte boundary after the length, even for an empty string, and ReadBytes
    // is what performs that alignment. Always call it (with 0 bytes when empty) so the reader position stays identical.
    result.resize(static_cast<size_t>(cLength));
    uint8_t scratch = 0;
    uint8_t* const pDestination = result.empty() ? &scratch : reinterpret_cast<uint8_t*>(result.data());
    if (!aReader.ReadBytes(pDestination, static_cast<size_t>(cLength)))
        result.clear();
    return result;
}

// True when at least aBits bits remain unread. Used for optional trailing fields appended after the original wire
// format: a legacy sender simply does not include them.
[[nodiscard]] inline bool HasRemainingBits(TiltedPhoques::Buffer::Reader& aReader, uint64_t aBits) noexcept
{
    const uint64_t cTotalBits = static_cast<uint64_t>(aReader.GetBuffer()->GetSize()) * 8u;
    const uint64_t cPosition = static_cast<uint64_t>(aReader.GetBitPosition());
    return cTotalBits > cPosition && cTotalBits - cPosition >= aBits;
}
