#include "SteamTunnel.h"

#include <cstring>

#include <WS2tcpip.h>
#include <mstcpip.h>
#include <Windows.h>

#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif

SteamTunnel* SteamTunnel::s_pInstance = nullptr;

SteamTunnel::SteamTunnel(SteamApi& aSteam, uint64_t aHostSteamId, uint16_t aServerPort) noexcept
    : m_steam(aSteam)
    , m_pMessages(aSteam.SteamNetworkingMessages())
    , m_pSockets(aSteam.SteamNetworkingSockets())
    , m_hostSteamId(aHostSteamId)
    , m_serverPort(aServerPort)
{
    s_pInstance = this;

    void* pUtils = m_steam.SteamNetworkingUtils();
    m_steam.SetGlobalConfigValuePtr(pUtils, SteamApi::cConfigMessagesSessionRequest, reinterpret_cast<void*>(&SteamTunnel::OnSessionRequest));

    // Relay only: direct connections (ICE) go through steamwebrtc64.dll, which crashed in testing
    m_steam.SetGlobalConfigValueInt32(pUtils, SteamApi::cConfigIceEnable, 0);
    m_steam.SetGlobalConfigValueInt32(pUtils, SteamApi::cConfigSendRateMin, 512 * 1024);
    m_steam.SetGlobalConfigValueInt32(pUtils, SteamApi::cConfigSendRateMax, 8 * 1024 * 1024);
    m_steam.SetGlobalConfigValueInt32(pUtils, SteamApi::cConfigSendBufferSize, 4 * 1024 * 1024);
}

SteamTunnel::~SteamTunnel() noexcept
{
    if (m_gameSocket != INVALID_SOCKET)
        closesocket(m_gameSocket);
    for (auto& [key, hostSocket] : m_hostSockets)
        closesocket(hostSocket.socket);

    void* pUtils = m_steam.SteamNetworkingUtils();
    m_steam.SetGlobalConfigValuePtr(pUtils, SteamApi::cConfigMessagesSessionRequest, nullptr);
    s_pInstance = nullptr;
}

SOCKET SteamTunnel::CreateUdpSocket(uint16_t aPort) noexcept
{
    const SOCKET cSocket = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (cSocket == INVALID_SOCKET)
        return INVALID_SOCKET;

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(aPort);
    if (bind(cSocket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == SOCKET_ERROR)
    {
        closesocket(cSocket);
        return INVALID_SOCKET;
    }

    u_long nonBlocking = 1;
    ioctlsocket(cSocket, FIONBIO, &nonBlocking);

    // Otherwise Windows reports a closed destination port as an error on the next read
    BOOL reportReset = FALSE;
    DWORD returned = 0;
    WSAIoctl(cSocket, SIO_UDP_CONNRESET, &reportReset, sizeof(reportReset), nullptr, 0, &returned, nullptr, nullptr);

    return cSocket;
}

void __cdecl SteamTunnel::OnSessionRequest(void* apRequest) noexcept
{
    // SteamNetworkingMessagesSessionRequest_t starts with the remote identity
    SteamTunnel* pTunnel = s_pInstance;
    if (!pTunnel)
        return;

    // The host accepts everyone, the server password protects it. A joining PC only talks to its host.
    if (pTunnel->m_hostSteamId != 0 && pTunnel->m_steam.GetSteamID64(apRequest) != pTunnel->m_hostSteamId)
        return;

    pTunnel->m_steam.AcceptSessionWithUser(pTunnel->m_pMessages, apRequest);
}

bool SteamTunnel::Listen(uint16_t aLocalPort) noexcept
{
    m_gameSocket = CreateUdpSocket(aLocalPort);
    return m_gameSocket != INVALID_SOCKET;
}

void SteamTunnel::Step() noexcept
{
    m_steam.RunCallbacks();
    m_steam.SocketsRunCallbacks(m_pSockets);

    ReceiveFromSteam();
    if (m_gameSocket != INVALID_SOCKET)
        ReadGameSocket();
    ReadHostSockets();
    RemoveIdleHostSockets();
}

void SteamTunnel::Send(uint64_t aPeer, const uint8_t* acpData, uint32_t aSize) noexcept
{
    auto itor = m_identities.find(aPeer);
    if (itor == m_identities.end())
    {
        SteamApi::Identity identity{};
        m_steam.SetSteamID64(&identity, aPeer);
        itor = m_identities.emplace(aPeer, identity).first;
    }

    // Unreliable like the UDP it replaces, the game's own protocol handles loss
    const int cFlags = SteamApi::cSendNoNagle | SteamApi::cSendAutoRestartBrokenSession;
    m_steam.SendMessageToUser(m_pMessages, &itor->second, acpData, aSize, cFlags, cChannel);
    ++m_packetsSent;
}

void SteamTunnel::ReceiveFromSteam() noexcept
{
    void* messages[cMaxMessages];
    int count = 0;
    do
    {
        count = m_steam.ReceiveMessagesOnChannel(m_pMessages, cChannel, messages, cMaxMessages);
        for (int i = 0; i < count; ++i)
        {
            auto* pMessage = static_cast<uint8_t*>(messages[i]);
            const auto* cpData = *reinterpret_cast<const uint8_t**>(pMessage + SteamApi::cMessageDataOffset);
            const auto cSize = *reinterpret_cast<const int32_t*>(pMessage + SteamApi::cMessageSizeOffset);
            const uint64_t cPeer = m_steam.GetSteamID64(pMessage + SteamApi::cMessagePeerOffset);

            if (cSize >= cTagSize)
                OnSteamDatagram(cPeer, cpData, static_cast<uint32_t>(cSize));

            m_steam.ReleaseMessage(pMessage);
        }
    } while (count == cMaxMessages);
}

void SteamTunnel::OnSteamDatagram(uint64_t aPeer, const uint8_t* acpData, uint32_t aSize) noexcept
{
    uint16_t tag = 0;
    std::memcpy(&tag, acpData, cTagSize);

    sockaddr_in destination{};
    destination.sin_family = AF_INET;
    destination.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    SOCKET target = INVALID_SOCKET;
    if (m_hostSteamId != 0)
    {
        if (aPeer != m_hostSteamId)
            return;

        // On the joining PC the tag is the game client's port
        destination.sin_port = htons(tag);
        target = m_gameSocket;
    }
    else
    {
        auto& hostSocket = m_hostSockets[HostKey(aPeer, tag)];
        if (hostSocket.socket == INVALID_SOCKET)
            hostSocket.socket = CreateUdpSocket(0);
        if (hostSocket.socket == INVALID_SOCKET)
            return;

        hostSocket.lastUse = GetTickCount64();
        destination.sin_port = htons(m_serverPort);
        target = hostSocket.socket;
    }

    ++m_packetsReceived;
    sendto(target, reinterpret_cast<const char*>(acpData + cTagSize), static_cast<int>(aSize - cTagSize), 0,
           reinterpret_cast<sockaddr*>(&destination), sizeof(destination));
}

void SteamTunnel::ReadGameSocket() noexcept
{
    for (;;)
    {
        sockaddr_in from{};
        int fromSize = sizeof(from);
        const int cSize = recvfrom(m_gameSocket, reinterpret_cast<char*>(m_buffer + cTagSize), sizeof(m_buffer) - cTagSize, 0,
                                   reinterpret_cast<sockaddr*>(&from), &fromSize);
        if (cSize < 0)
            return;

        const uint16_t cTag = ntohs(from.sin_port);
        std::memcpy(m_buffer, &cTag, cTagSize);
        Send(m_hostSteamId, m_buffer, static_cast<uint32_t>(cSize + cTagSize));
    }
}

void SteamTunnel::ReadHostSockets() noexcept
{
    for (auto& [key, hostSocket] : m_hostSockets)
    {
        for (;;)
        {
            const int cSize = recv(hostSocket.socket, reinterpret_cast<char*>(m_buffer + cTagSize), sizeof(m_buffer) - cTagSize, 0);
            if (cSize < 0)
                break;

            std::memcpy(m_buffer, &key.second, cTagSize);
            hostSocket.lastUse = GetTickCount64();
            Send(key.first, m_buffer, static_cast<uint32_t>(cSize + cTagSize));
        }
    }
}

void SteamTunnel::RemoveIdleHostSockets() noexcept
{
    const uint64_t cNow = GetTickCount64();
    if (cNow < m_nextCleanup)
        return;
    m_nextCleanup = cNow + 10000;

    for (auto itor = m_hostSockets.begin(); itor != m_hostSockets.end();)
    {
        if (cNow - itor->second.lastUse > cHostSocketIdleMs)
        {
            closesocket(itor->second.socket);
            itor = m_hostSockets.erase(itor);
        }
        else
            ++itor;
    }
}
