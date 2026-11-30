#pragma once

#include "Message.h"

// Sent by the server just before it closes, so clients can tell a deliberate shutdown from a lost connection.
// Only sent to peers that negotiated kCapServerShutdownNotice (see Protocol.h, ADR-0012).
struct NotifyServerShutdown final : ServerMessage
{
    static constexpr ServerOpcode Opcode = kNotifyServerShutdown;

    NotifyServerShutdown()
        : ServerMessage(Opcode)
    {
    }

    virtual ~NotifyServerShutdown() = default;

    void SerializeRaw(TiltedPhoques::Buffer::Writer& aWriter) const noexcept override;
    void DeserializeRaw(TiltedPhoques::Buffer::Reader& aReader) noexcept override;

    bool operator==(const NotifyServerShutdown& acRhs) const noexcept { return GetOpcode() == acRhs.GetOpcode() && GraceMs == acRhs.GraceMs; }

    // How long the server keeps the connection open after sending this message. Informational.
    uint32_t GraceMs{0};
};
