#pragma once

#include "Message.h"

struct DrawWeaponRequest final : ClientMessage
{
    static constexpr ClientOpcode Opcode = kDrawWeaponRequest;

    DrawWeaponRequest()
        : ClientMessage(Opcode)
    {
    }

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const DrawWeaponRequest& acRhs) const noexcept { return Id == acRhs.Id && IsWeaponDrawn == acRhs.IsWeaponDrawn && OwnershipEpoch == acRhs.OwnershipEpoch && HasOwnershipEpoch == acRhs.HasOwnershipEpoch && GetOpcode() == acRhs.GetOpcode(); }

    uint32_t Id{};
    bool IsWeaponDrawn{};
    // Trailing field (protocol v3). HasOwnershipEpoch distinguishes "the sender omitted it" (a legacy peer, or a bypass
    // attempt by a v3 peer) from a numeric 0, which is never a valid epoch. The server enforces it for v3 peers only.
    uint32_t OwnershipEpoch{};
    bool HasOwnershipEpoch{true};
};
