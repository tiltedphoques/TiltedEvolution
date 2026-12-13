#pragma once

#include <cstddef>
#include <cstdint>

// Minimal runtime binding to the Steamworks flat API exported by the game's steam_api64.dll.
// Only the calls the tunnel needs, so the build does not depend on the Steamworks SDK.
struct SteamApi
{
    static constexpr size_t cIdentitySize = 136;
    static constexpr int cResultOk = 1;
    static constexpr int cRelayAvailable = 100;

    // Offsets into SteamNetworkingMessage_t
    static constexpr size_t cMessageDataOffset = 0;
    static constexpr size_t cMessageSizeOffset = 8;
    static constexpr size_t cMessagePeerOffset = 16;

    // ESteamNetworkingConfigValue
    static constexpr int cConfigSendBufferSize = 9;
    static constexpr int cConfigSendRateMin = 10;
    static constexpr int cConfigSendRateMax = 11;
    static constexpr int cConfigIceEnable = 104;
    static constexpr int cConfigMessagesSessionRequest = 204;

    // k_nSteamNetworkingSend_*
    static constexpr int cSendNoNagle = 1;
    static constexpr int cSendAutoRestartBrokenSession = 32;

    struct Identity
    {
        uint8_t data[cIdentitySize];
    };

    bool Load(const wchar_t* acpDirectory) noexcept;
    void Unload() noexcept;

    bool (*Init)();
    void (*Shutdown)();
    void (*RunCallbacks)();
    void* (*SteamUser)();
    uint64_t (*GetSteamID)(void* apUser);

    void* (*SteamNetworkingUtils)();
    void (*InitRelayNetworkAccess)(void* apUtils);
    int (*GetRelayNetworkStatus)(void* apUtils, void* apDetails);
    bool (*SetGlobalConfigValueInt32)(void* apUtils, int aValue, int32_t aData);
    bool (*SetGlobalConfigValuePtr)(void* apUtils, int aValue, void* apData);

    void* (*SteamNetworkingSockets)();
    void (*SocketsRunCallbacks)(void* apSockets);

    void* (*SteamNetworkingMessages)();
    int (*SendMessageToUser)(void* apMessages, const Identity* acpIdentity, const void* acpData, uint32_t aSize, int aFlags, int aChannel);
    int (*ReceiveMessagesOnChannel)(void* apMessages, int aChannel, void** appOut, int aMax);
    bool (*AcceptSessionWithUser)(void* apMessages, const void* acpIdentity);

    void (*SetSteamID64)(Identity* apIdentity, uint64_t aSteamId);
    uint64_t (*GetSteamID64)(const void* acpIdentity);
    void (*ReleaseMessage)(void* apMessage);

private:
    void* m_pModule = nullptr;
};
