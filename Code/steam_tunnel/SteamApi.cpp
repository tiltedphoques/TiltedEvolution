#include "SteamApi.h"

#include <string>

#include <WinSock2.h>
#include <Windows.h>

namespace
{
template <class T> bool Resolve(HMODULE aModule, const char* acpName, T& aFunction) noexcept
{
    aFunction = reinterpret_cast<T>(GetProcAddress(aModule, acpName));
    return aFunction != nullptr;
}
} // namespace

bool SteamApi::Load(const wchar_t* acpDirectory) noexcept
{
    std::wstring path = acpDirectory;
    if (!path.empty() && path.back() != L'\\' && path.back() != L'/')
        path += L'\\';
    path += L"steam_api64.dll";

    const HMODULE cModule = LoadLibraryExW(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!cModule)
        return false;
    m_pModule = cModule;

    const bool cResolved = Resolve(cModule, "SteamAPI_Init", Init) && Resolve(cModule, "SteamAPI_Shutdown", Shutdown) &&
                           Resolve(cModule, "SteamAPI_RunCallbacks", RunCallbacks) &&
                           Resolve(cModule, "SteamAPI_SteamUser_v021", SteamUser) &&
                           Resolve(cModule, "SteamAPI_ISteamUser_GetSteamID", GetSteamID) &&
                           Resolve(cModule, "SteamAPI_SteamNetworkingUtils_SteamAPI_v004", SteamNetworkingUtils) &&
                           Resolve(cModule, "SteamAPI_ISteamNetworkingUtils_InitRelayNetworkAccess", InitRelayNetworkAccess) &&
                           Resolve(cModule, "SteamAPI_ISteamNetworkingUtils_GetRelayNetworkStatus", GetRelayNetworkStatus) &&
                           Resolve(cModule, "SteamAPI_ISteamNetworkingUtils_SetGlobalConfigValueInt32", SetGlobalConfigValueInt32) &&
                           Resolve(cModule, "SteamAPI_ISteamNetworkingUtils_SetGlobalConfigValuePtr", SetGlobalConfigValuePtr) &&
                           Resolve(cModule, "SteamAPI_SteamNetworkingSockets_SteamAPI_v012", SteamNetworkingSockets) &&
                           Resolve(cModule, "SteamAPI_ISteamNetworkingSockets_RunCallbacks", SocketsRunCallbacks) &&
                           Resolve(cModule, "SteamAPI_SteamNetworkingMessages_SteamAPI_v002", SteamNetworkingMessages) &&
                           Resolve(cModule, "SteamAPI_ISteamNetworkingMessages_SendMessageToUser", SendMessageToUser) &&
                           Resolve(cModule, "SteamAPI_ISteamNetworkingMessages_ReceiveMessagesOnChannel", ReceiveMessagesOnChannel) &&
                           Resolve(cModule, "SteamAPI_ISteamNetworkingMessages_AcceptSessionWithUser", AcceptSessionWithUser) &&
                           Resolve(cModule, "SteamAPI_SteamNetworkingIdentity_SetSteamID64", SetSteamID64) &&
                           Resolve(cModule, "SteamAPI_SteamNetworkingIdentity_GetSteamID64", GetSteamID64) &&
                           Resolve(cModule, "SteamAPI_SteamNetworkingMessage_t_Release", ReleaseMessage);
    if (!cResolved)
    {
        Unload();
        return false;
    }

    return true;
}

void SteamApi::Unload() noexcept
{
    if (m_pModule)
        FreeLibrary(static_cast<HMODULE>(m_pModule));
    m_pModule = nullptr;
}
