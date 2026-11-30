#pragma once

#include <cstdint>

// ADR-0012 phase (a): informational protocol version and capability bits exchanged in the handshake.
// The acceptance rule is UNCHANGED (the server still requires Version == BUILD_COMMIT); these fields only let a peer
// know what the other side speaks. A legacy peer that does not send them decodes as ProtocolVersion 0, Capabilities 0.
// v3 (STAB-032): ownership epochs on DrawWeaponRequest and RequestActionEvents (optional trailing fields).
inline constexpr uint32_t kProtocolVersion = 3;

// Capability bits. A sender may use a feature only if the peer advertised the bit (ADR-0012 phase (c) rule).
inline constexpr uint64_t kCapServerShutdownNotice = 1ull << 0; // peer understands NotifyServerShutdown
inline constexpr uint64_t kCapOwnershipEpochEvents = 1ull << 1;  // peer sends/validates ownership epochs on DrawWeaponRequest and RequestActionEvents

// What this build supports. The effective set for a session is the intersection of both peers.
inline constexpr uint64_t kProtocolCapabilities = kCapServerShutdownNotice | kCapOwnershipEpochEvents;
