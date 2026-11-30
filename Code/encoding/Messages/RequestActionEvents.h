#pragma once

#include "Message.h"
#include <Structs/ActionEvent.h>

/**
 * @brief Animation actions performed by actors owned by the sender, sent reliably along with each movement snapshot.
 */
struct RequestActionEvents final : ClientMessage
{
    static constexpr ClientOpcode Opcode = kRequestActionEvents;

    RequestActionEvents()
        : ClientMessage(Opcode)
    {
    }

    virtual ~RequestActionEvents() = default;

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const RequestActionEvents& acRhs) const noexcept { return Actions == acRhs.Actions && OwnershipEpochs == acRhs.OwnershipEpochs && HasOwnershipEpochs == acRhs.HasOwnershipEpochs && GetOpcode() == acRhs.GetOpcode(); }

    // Server id -> actions in the order they were performed
    TiltedPhoques::Map<uint32_t, Vector<ActionEvent>> Actions{};

    // Optional trailing section (protocol v3): ownership epoch the sender held for each actor in Actions.
    // Absent (empty) from a peer that does not send it; the server then only checks the owner.
    TiltedPhoques::Map<uint32_t, uint32_t> OwnershipEpochs{};
    // False when the sender omitted the whole section (legacy peer, or a v3 peer trying to bypass the epoch check).
    bool HasOwnershipEpochs{true};
};
