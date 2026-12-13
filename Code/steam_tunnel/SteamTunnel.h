#pragma once

#include <map>
#include <unordered_map>
#include <utility>

#include <WinSock2.h>

#include "SteamApi.h"

// Carries the game's UDP traffic over the Steam relay network, so neither side needs an open port.
// Client and server keep talking plain UDP to 127.0.0.1 and never notice the tunnel.
//
// Every datagram on the Steam link starts with a 2 byte tag: the UDP port of the game client on the
// joining PC. The host keeps one local socket per (Steam ID, tag), so the server sees every game
// session as its own address, even when an old session on the same PC never said goodbye.
class SteamTunnel
{
public:
    // aHostSteamId 0 means this PC hosts the server
    SteamTunnel(SteamApi& aSteam, uint64_t aHostSteamId, uint16_t aServerPort) noexcept;
    ~SteamTunnel() noexcept;

    SteamTunnel(const SteamTunnel&) = delete;
    SteamTunnel& operator=(const SteamTunnel&) = delete;

    // Joining side only: the local port the game connects to
    bool Listen(uint16_t aLocalPort) noexcept;
    void Step() noexcept;

    uint64_t GetPacketsSent() const noexcept { return m_packetsSent; }
    uint64_t GetPacketsReceived() const noexcept { return m_packetsReceived; }

private:
    static constexpr int cChannel = 0;
    static constexpr int cTagSize = 2;
    static constexpr int cMaxMessages = 64;
    static constexpr uint64_t cHostSocketIdleMs = 120000;

    struct HostSocket
    {
        SOCKET socket = INVALID_SOCKET;
        uint64_t lastUse = 0;
    };

    using HostKey = std::pair<uint64_t, uint16_t>;

    static SOCKET CreateUdpSocket(uint16_t aPort) noexcept;
    static void __cdecl OnSessionRequest(void* apRequest) noexcept;

    void Send(uint64_t aPeer, const uint8_t* acpData, uint32_t aSize) noexcept;
    void ReceiveFromSteam() noexcept;
    void OnSteamDatagram(uint64_t aPeer, const uint8_t* acpData, uint32_t aSize) noexcept;
    void ReadGameSocket() noexcept;
    void ReadHostSockets() noexcept;
    void RemoveIdleHostSockets() noexcept;

    static SteamTunnel* s_pInstance;

    SteamApi& m_steam;
    void* m_pMessages;
    void* m_pSockets;
    uint64_t m_hostSteamId;
    uint16_t m_serverPort;
    SOCKET m_gameSocket = INVALID_SOCKET;
    std::map<HostKey, HostSocket> m_hostSockets;
    std::unordered_map<uint64_t, SteamApi::Identity> m_identities;
    uint64_t m_nextCleanup = 0;
    uint64_t m_packetsSent = 0;
    uint64_t m_packetsReceived = 0;
    uint8_t m_buffer[64 * 1024];
};
