// Steam tunnel: play together without opening a port.
//
//   host:  SteamTunnel host [--port <server port>] [--game <game folder>]
//   join:  SteamTunnel join <host Steam ID> [--port <local port>] [--game <game folder>]
//
// The host runs it next to the server, the joining player connects the game to 127.0.0.1 on the local port.

#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <string>

#include <WinSock2.h>
#include <Windows.h>
#include <timeapi.h>

#include "SteamApi.h"
#include "SteamTunnel.h"

namespace
{
#if TP_FALLOUT4
constexpr const char* cAppId = "377160";
constexpr const wchar_t* cGameRegistryKey = L"SOFTWARE\\WOW6432Node\\Bethesda Softworks\\Fallout4";
#else
constexpr const char* cAppId = "489830";
constexpr const wchar_t* cGameRegistryKey = L"SOFTWARE\\WOW6432Node\\Bethesda Softworks\\Skyrim Special Edition";
#endif

constexpr uint16_t cDefaultPort = 10578;
constexpr uint64_t cRelayTimeoutMs = 30000;
constexpr uint64_t cReportIntervalMs = 30000;

volatile bool s_running = true;

BOOL WINAPI OnConsoleEvent(DWORD) noexcept
{
    s_running = false;
    return TRUE;
}

int PrintUsage() noexcept
{
    std::printf("Usage:\n"
                "  SteamTunnel host [--port <server port>] [--game <game folder>]\n"
                "  SteamTunnel join <host Steam ID> [--port <local port>] [--game <game folder>]\n"
                "The default port is %u.\n",
                cDefaultPort);
    return 1;
}

std::wstring FindGameDirectory() noexcept
{
    wchar_t path[MAX_PATH]{};
    DWORD size = sizeof(path);
    if (RegGetValueW(HKEY_LOCAL_MACHINE, cGameRegistryKey, L"Installed Path", RRF_RT_REG_SZ, nullptr, path, &size) == ERROR_SUCCESS)
        return path;

    // Fall back to the folder the tunnel was started from
    return L".";
}
} // namespace

int wmain(int aArgc, wchar_t** apArgv)
{
    if (aArgc < 2)
        return PrintUsage();

    const bool cHost = std::wcscmp(apArgv[1], L"host") == 0;
    if (!cHost && std::wcscmp(apArgv[1], L"join") != 0)
        return PrintUsage();

    int next = 2;
    uint64_t hostSteamId = 0;
    if (!cHost)
    {
        if (aArgc < 3)
            return PrintUsage();
        hostSteamId = std::wcstoull(apArgv[2], nullptr, 10);
        if (hostSteamId == 0)
            return PrintUsage();
        next = 3;
    }

    uint16_t port = cDefaultPort;
    std::wstring gameDirectory;
    for (; next + 1 < aArgc; next += 2)
    {
        if (std::wcscmp(apArgv[next], L"--port") == 0)
            port = static_cast<uint16_t>(std::wcstoul(apArgv[next + 1], nullptr, 10));
        else if (std::wcscmp(apArgv[next], L"--game") == 0)
            gameDirectory = apArgv[next + 1];
        else
            return PrintUsage();
    }
    if (next != aArgc || port == 0)
        return PrintUsage();
    if (gameDirectory.empty())
        gameDirectory = FindGameDirectory();

    SteamApi steam{};
    if (!steam.Load(gameDirectory.c_str()))
    {
        std::wprintf(L"Could not load steam_api64.dll from \"%ls\". Pass the game folder with --game.\n", gameDirectory.c_str());
        return 1;
    }

    // Steam reads the app ID from the environment when there is no steam_appid.txt
    SetEnvironmentVariableA("SteamAppId", cAppId);
    SetEnvironmentVariableA("SteamGameId", cAppId);
    if (!steam.Init())
    {
        std::printf("Steam is not ready. Is Steam running, and does this account own the game?\n");
        steam.Unload();
        return 1;
    }

    WSADATA wsaData{};
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    timeBeginPeriod(1);
    SetConsoleCtrlHandler(&OnConsoleEvent, TRUE);

    int result = 0;
    {
        const uint64_t cOwnSteamId = steam.GetSteamID(steam.SteamUser());
        SteamTunnel tunnel(steam, hostSteamId, port);

        void* pUtils = steam.SteamNetworkingUtils();
        steam.InitRelayNetworkAccess(pUtils);
        std::printf("Connecting to the Steam relay network...\n");

        const uint64_t cStart = GetTickCount64();
        int relayStatus = 0;
        do
        {
            tunnel.Step();
            relayStatus = steam.GetRelayNetworkStatus(pUtils, nullptr);
            Sleep(50);
        } while (s_running && relayStatus != SteamApi::cRelayAvailable && relayStatus > -100 && GetTickCount64() - cStart < cRelayTimeoutMs);

        if (relayStatus != SteamApi::cRelayAvailable)
        {
            std::printf("The Steam relay network is not reachable (status %d).\n", relayStatus);
            result = 1;
        }
        else if (!cHost && !tunnel.Listen(port))
        {
            std::printf("Port %u is in use. Pick another one with --port.\n", port);
            result = 1;
        }
        else
        {
            if (cHost)
                std::printf("Hosting. Give your Steam ID to the other players: %llu\n"
                            "Forwarding to the server on 127.0.0.1:%u. Press Ctrl+C to stop.\n",
                            cOwnSteamId, port);
            else
                std::printf("Connected to %llu. In the game, connect to 127.0.0.1:%u. Press Ctrl+C to stop.\n", hostSteamId, port);

            uint64_t nextReport = GetTickCount64() + cReportIntervalMs;
            while (s_running)
            {
                tunnel.Step();
                if (GetTickCount64() >= nextReport)
                {
                    nextReport += cReportIntervalMs;
                    std::printf("Packets sent %llu, received %llu\n", tunnel.GetPacketsSent(), tunnel.GetPacketsReceived());
                }
                Sleep(1);
            }
        }
    }

    steam.Shutdown();
    steam.Unload();
    timeEndPeriod(1);
    WSACleanup();
    return result;
}
