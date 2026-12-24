#include <TiltedOnlinePCH.h>

#include <ModCompat/BodyMorphNames.h>
#include <ModCompat/BodyMorphs.h>
#include <ModCompat/SkseInterface.h>

#include <array>
#include <cmath>
#include <string>

// Public interfaces only, see github.com/ianpatt/skse64/blob/master/skse64/PluginAPI.h
// and github.com/expired6978/SKSE64Plugins/blob/master/skee64/IPluginInterface.h
namespace
{
struct Plugin
{
    virtual ~Plugin() = default;
    virtual uint32_t GetVersion() = 0;
    virtual void Revert() = 0;
};

struct InterfaceMap
{
    virtual Plugin* QueryInterface(const char* apName) = 0;
};

struct MorphApi : Plugin
{
    struct Visitor;
    struct KeyVisitor;
    struct ValueVisitor;
    struct Node;
    virtual void SetMorph(TESObjectREFR*, const char*, const char*, float) = 0;
    virtual float GetMorph(TESObjectREFR*, const char*, const char*) = 0;
    virtual void ClearMorph(TESObjectREFR*, const char*, const char*) = 0;
    virtual float GetBodyMorphs(TESObjectREFR*, const char*) = 0;
    virtual void ClearBodyMorphNames(TESObjectREFR*, const char*) = 0;
    virtual void VisitMorphs(TESObjectREFR*, Visitor&) = 0;
    virtual void VisitKeys(TESObjectREFR*, const char*, KeyVisitor&) = 0;
    virtual void VisitMorphValues(TESObjectREFR*, ValueVisitor&) = 0;
    virtual void ClearMorphs(TESObjectREFR*) = 0;
    virtual void ApplyVertexDiff(TESObjectREFR*, Node*, bool) = 0;
    virtual void ApplyBodyMorphs(TESObjectREFR*, bool) = 0;
    virtual void UpdateModelWeight(TESObjectREFR*, bool) = 0;
};

#ifdef TP_SKYRIM_1_6_1170
constexpr const wchar_t* kSkseModule = L"skse64_1_6_1170.dll";
constexpr uint32_t kRuntime = 1u << 24 | 6u << 16 | 1170u << 4;
#else
constexpr const wchar_t* kSkseModule = L"skse64_1_7_104.dll";
constexpr uint32_t kRuntime = 1u << 24 | 7u << 16 | 104u << 4;
#endif
constexpr uint32_t kInterfaceExchange = 0x9E3779B9;
constexpr const char* kKey = "SkyrimTogether.BodySync";
constexpr float kScale = 4096.0f;

// Only RaceMenu's additive mode can be corrected with a key of our own
bool IsModeSupported(HMODULE aModule) noexcept
{
    wchar_t path[MAX_PATH]{};
    const DWORD cLength = GetModuleFileNameW(aModule, path, MAX_PATH);
    if (cLength < 5 || cLength >= MAX_PATH)
        return false;
    path[cLength - 4] = L'\0';

    // Like RaceMenu, a value in the custom file replaces the normal one
    int mode = 0;
    int enabled = 1;
    for (const wchar_t* pSuffix : {L".ini", L"_custom.ini"})
    {
        const std::wstring cIni = std::wstring(path) + pSuffix;
        mode = GetPrivateProfileIntW(L"General", L"iBodyMorphMode", mode, cIni.c_str());
        enabled = GetPrivateProfileIntW(L"Features", L"bEnableBodyMorph", enabled, cIni.c_str());
    }
    return mode == 0 && enabled != 0;
}

MorphApi* FindApi() noexcept
{
    const HMODULE cRaceMenu = GetModuleHandleW(L"skee64.dll");
    const HMODULE cSkse = GetModuleHandleW(kSkseModule);
    if (!cRaceMenu || !cSkse)
    {
        spdlog::info("Body sync off, RaceMenu={} SKSE={}", cRaceMenu != nullptr, cSkse != nullptr);
        return nullptr;
    }
    if (!IsModeSupported(cRaceMenu))
    {
        spdlog::info("Body sync off, RaceMenu's body slider settings aren't supported");
        return nullptr;
    }

    const SkseInterface::Image cImage(cSkse);
    const auto* pMessaging = SkseInterface::FindMessaging(cImage, kRuntime);
    if (!pMessaging)
    {
        spdlog::warn("Body sync off, this SKSE version isn't supported");
        return nullptr;
    }

    // RaceMenu answers every other plugin. One of the first two numbers can be RaceMenu's own.
    InterfaceMap* pInterfaces = nullptr;
    for (uint32_t sender = 1; sender <= 3 && !pInterfaces; ++sender)
        pMessaging->Dispatch(sender, kInterfaceExchange, &pInterfaces, sizeof(pInterfaces), "skee");

    const SkseInterface::Image cOwner(cRaceMenu);
    if (!pInterfaces || !cOwner.Contains(*reinterpret_cast<void**>(pInterfaces)))
    {
        spdlog::warn("Body sync off, RaceMenu didn't answer");
        return nullptr;
    }
    auto* pApi = pInterfaces->QueryInterface("BodyMorph");
    if (!pApi || !cOwner.Contains(*reinterpret_cast<void**>(pApi)) || (pApi->GetVersion() != 4 && pApi->GetVersion() != 5))
    {
        spdlog::warn("Body sync off, this RaceMenu version isn't supported");
        return nullptr;
    }
    spdlog::info("Body sync uses RaceMenu directly, interface version {}", pApi->GetVersion());
    return static_cast<MorphApi*>(pApi);
}

MorphApi* GetApi() noexcept
{
    static MorphApi* const s_pApi = FindApi();
    return s_pApi;
}
} // namespace

bool BodyMorphs::IsAvailable() noexcept
{
    return GetApi() != nullptr;
}

int BodyMorphs::Run(TESObjectREFR* apReference, const uint32_t aOperation, uint32_t* apSchema, int16_t* apValues, const uint32_t aCount) noexcept
{
    constexpr size_t kCount = std::size(kNames);

    auto* pApi = GetApi();
    if (!pApi || !apReference || aOperation > kRefresh)
        return -1;
    // Newly equipped geometry needs a weight update even when all values match
    if (aOperation == kRefresh)
    {
        if (!apSchema || *apSchema != kSchema || apValues || aCount)
            return -3;
        pApi->UpdateModelWeight(apReference, false);
        return 1;
    }
    if (aOperation != kClear && (!apSchema || !apValues || aCount != kCount))
        return -2;
    if (aOperation == kApply && *apSchema != kSchema)
        return -3;
    if (aOperation == kRead)
        *apSchema = kSchema;

    // Work out every correction before changing anything. RaceMenu adds all keys together.
    std::array<float, kCount> delta{};
    std::array<bool, kCount> change{};
    for (size_t i = 0; i < kCount; ++i)
    {
        const char* pName = kNames[i];
        const float cOld = pApi->GetMorph(apReference, pName, kKey);
        if (aOperation == kClear)
        {
            change[i] = cOld != 0.0f;
            continue;
        }
        const float cNative = pApi->GetBodyMorphs(apReference, pName) - cOld;
        if (!std::isfinite(cNative) || cNative < -8.f || cNative > 32767.f / kScale)
            return -4;
        if (aOperation == kRead)
        {
            apValues[i] = static_cast<int16_t>(std::round(cNative * kScale));
            continue;
        }
        delta[i] = apValues[i] / kScale - cNative;
        if (std::abs(delta[i]) < 0.5f / kScale)
            delta[i] = 0;
        change[i] = std::abs(delta[i] - cOld) > 0.00001f;
    }
    if (aOperation == kRead)
        return 1;

    int changes = 0;
    for (size_t i = 0; i < kCount; ++i)
    {
        if (!change[i])
            continue;
        if (delta[i] == 0)
            pApi->ClearMorph(apReference, kNames[i], kKey);
        else
            pApi->SetMorph(apReference, kNames[i], kKey, delta[i]);
        ++changes;
    }
    if (changes && aOperation == kApply)
        pApi->UpdateModelWeight(apReference, false);
    return changes;
}
