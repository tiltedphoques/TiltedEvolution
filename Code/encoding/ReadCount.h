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
