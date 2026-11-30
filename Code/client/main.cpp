
#include <TiltedOnlineApp.h>
#include <TiltedOnlinePCH.h>
#include <ScriptExtender.h>
#include <EngineBridge/EquipmentDispatch.h>
#include <EngineBridge/EquipmentPreflight.h>

#include <Commctrl.h>
#include <Windows.h>

#include <base/dialogues/win/TaskDialog.h>

// 1 - Steam, 2 - GOG
#ifdef TP_SKYRIM_1_6_1170
inline constexpr std::string_view kSupportedGameVersions[2] = {"1.6.1170.0", "1.6.1179.0"};
#else
inline constexpr std::string_view kSupportedGameVersions[2] = {"1.7.104.0", "1.7.104.0"};
#endif

std::unique_ptr<TiltedOnlineApp> g_appInstance{nullptr};

extern HICON g_SharedWindowIcon;

static void ShowAddressLibraryError(const wchar_t* apGamePath)
{
    auto errorDetail = fmt::format(L"Looking for it here: {}\\Data\\SKSE\\Plugins", apGamePath);

    Base::TaskDialog dia(g_SharedWindowIcon, L"Error", L"Failed to load Skyrim Address Library", L"Make sure to use \"All in one\"", errorDetail.c_str());

    dia.AppendButton(0xBEED, L"Visit troubleshooting page on wiki.tiltedphoques.com");
    dia.AppendButton(0xBEEF, L"Visit Address Library modpage on nexusmods.com");
    const int result = dia.Show();
    if (result == 0xBEEF)
    {
        ShellExecuteW(nullptr, L"open", LR"(https://www.nexusmods.com/skyrimspecialedition/mods/32444?tab=files)", nullptr, nullptr, SW_SHOWNORMAL);
    }
    else if (result == 0xBEED)
    {
        ShellExecuteW(nullptr, L"open", LR"(https://wiki.tiltedphoques.com/tilted-online/guides/troubleshooting/address-library-error)", nullptr, nullptr, SW_SHOWNORMAL);
    }

    exit(4);
}

static void ShowIncompatibleVersionError(const char* apDetectedGameVersion, const wchar_t* apGamePath)
{
    constexpr wchar_t kModPageUrl[] = LR"(https://www.nexusmods.com/skyrimspecialedition/mods/69993?tab=files)";
    const auto [steamVer, gogVer] = kSupportedGameVersions;

    std::string supportedVersions = steamVer != gogVer ? fmt::format("{} (or {} if GOG)", steamVer, gogVer) : std::string{steamVer};
    std::string message = fmt::format("Skyrim Together {} requires Skyrim SE {}, but your installed version is {}\n\nUpdate or downgrade to match, then relaunch", BUILD_COMMIT + 1, supportedVersions, apDetectedGameVersion);
    std::wstring wideMessage(message.begin(), message.end());

    const auto optionalDetails = fmt::format(L"Installed here: {}", apGamePath);

    Base::TaskDialog dia(g_SharedWindowIcon, L"Error", L"Incompatible game version", wideMessage.c_str(), optionalDetails.c_str());
    dia.AppendButton(0xBEEF, L"Visit Skyrim Together mod page on nexusmods.com");

    if (dia.Show() == 0xBEEF)
    {
        ShellExecuteW(nullptr, L"open", kModPageUrl, nullptr, nullptr, SW_SHOWNORMAL);
    }
    exit(4);
}

void RunTiltedInit(const std::filesystem::path& acGamePath, const String& aExeVersion)
{
    auto [steamVer, gogVer] = kSupportedGameVersions;
    if (aExeVersion != steamVer && aExeVersion != gogVer)
    {
        ShowIncompatibleVersionError(aExeVersion.c_str(), acGamePath.c_str());
    }

    if (!VersionDb::Get().Load(acGamePath, aExeVersion))
    {
        ShowAddressLibraryError(acGamePath.c_str());
    }

    EngineBridge::EquipmentDispatch::Configure();
    if (EngineBridge::EquipmentDispatch::IsEnabled() && aExeVersion == "1.7.104.0")
    {
        const auto& versionDb = VersionDb::Get();
        const uint32_t invalidId = EngineBridge::EquipmentPreflight::FirstMismatch(
            [&versionDb](uint32_t aId) { return versionDb.FindAddressById(aId); });
        if (invalidId != 0)
        {
            // The file logger does not exist yet, so leave a standalone record next to the launcher's logs.
            std::error_code ec;
            const auto logDir = TiltedPhoques::GetPath() / "logs";
            std::filesystem::create_directories(logDir, ec);
            if (FILE* file = _wfopen((logDir / L"enginebridge_preflight.log").c_str(), L"a"))
            {
                fprintf(file, "EngineBridge equipment preflight FAILED: Address Library ID %u did not match the audited signature; client hooks not installed\n", invalidId);
                fclose(file);
            }
            const auto detail = fmt::format(L"Address Library ID {} could not be verified against Skyrim SE 1.7.104.0.", invalidId);
            Base::TaskDialog dia(g_SharedWindowIcon, L"Error", L"EngineBridge equipment preflight failed", detail.c_str(), L"");
            dia.Show();
            exit(4);
        }
    }

    g_appInstance = std::make_unique<TiltedOnlineApp>();

    if (EngineBridge::EquipmentDispatch::IsEnabled() && aExeVersion == "1.7.104.0")
    {
        spdlog::info("EngineBridge equipment preflight passed: {} signatures verified, installing client hooks",
                     EngineBridge::EquipmentPreflight::kSignatures.size());
    }

    TiltedOnlineApp::InstallHooks2();
    TP_HOOK_COMMIT;

    if (EngineBridge::EquipmentDispatch::IsEnabled() && aExeVersion == "1.7.104.0")
    {
        // The hook manager does not report per-hook failures; refuse to run the pilot on a partially attached set.
        const auto& versionDb = VersionDb::Get();
        const uint32_t unattachedId = EngineBridge::EquipmentPreflight::FirstUnattached(
            [&versionDb](uint32_t aId) { return versionDb.FindAddressById(aId); });
        if (unattachedId != 0)
        {
            spdlog::critical("EngineBridge equipment attach verification failed: Address Library ID {} is not patched; aborting instead of running a partial hook set", unattachedId);
            spdlog::default_logger()->flush();
            const auto detail = fmt::format(L"Address Library ID {} was not attached.", unattachedId);
            Base::TaskDialog dia(g_SharedWindowIcon, L"Error", L"EngineBridge equipment hook attach failed", detail.c_str(), L"");
            dia.Show();
            exit(4);
        }
        spdlog::info("EngineBridge equipment attach verified: {} hooks patched", EngineBridge::EquipmentPreflight::kSignatures.size());
    }

    LoadScriptExtender();
}

void RunTiltedApp()
{
    g_appInstance->BeginMain();
}
