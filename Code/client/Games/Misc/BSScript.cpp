#include <Misc/BSScript.h>
#include <Misc/NativeFunction.h>

#include <World.h>
#include <Events/PapyrusFunctionRegisterEvent.h>
#include <Forms/TESForm.h>
#include <Misc/GameVM.h>
#include <Actor.h>
#include <PlayerCharacter.h>
#include <Games/ActorExtension.h>
#include <Games/PapyrusFunctions.h>

TP_THIS_FUNCTION(TRegisterPapyrusFunction, void, BSScript::IVirtualMachine, NativeFunction*);
TP_THIS_FUNCTION(TBindEverythingToScript, void, BSScript::IVirtualMachine*);
TP_THIS_FUNCTION(TSignaturesMatch, bool, BSScript::NativeFunction, BSScript::NativeFunction*);
TP_THIS_FUNCTION(TCompareVariables, int64_t, void, BSScript::Variable*, BSScript::Variable*);

TRegisterPapyrusFunction* RealRegisterPapyrusFunction = nullptr;
// The game's VirtualMachine::BindNativeMethod (104788) before our detour, to tell the game's VM from a replacement.
static void* s_pGameBindNativeMethod = nullptr;
TBindEverythingToScript* RealBindEverythingToScript = nullptr;
TSignaturesMatch* RealSignaturesMatch = nullptr;
TCompareVariables* RealCompareVariables = nullptr;

// Records a native as the VM binds it: PapyrusService looks natives up by name.
static void RecordPapyrusFunction(NativeFunction* apFunction) noexcept
{
    auto& runner = World::Get().GetRunner();

    PapyrusFunctionRegisterEvent event(apFunction->functionName.AsAscii(), apFunction->typeName.AsAscii(), apFunction->functionAddress);

    runner.Trigger(std::move(event));
}

void TP_MAKE_THISCALL(HookRegisterPapyrusFunction, BSScript::IVirtualMachine, NativeFunction* apFunction)
{
    RecordPapyrusFunction(apFunction);

    TiltedPhoques::ThisCall(RealRegisterPapyrusFunction, apThis, apFunction);
}

// Open Papyrus replaces the game's VirtualMachine with its own, so the detour on the game's BindNativeMethod never
// runs and no native gets recorded. Its VM keeps the IVirtualMachine interface and is in place before the game binds
// its natives, so we hook BindNativeMethod in the replacement's vtable instead.
TP_THIS_FUNCTION(TReplacedBindNativeMethod, bool, BSScript::IVirtualMachine, NativeFunction*);
static TReplacedBindNativeMethod* RealReplacedBindNativeMethod = nullptr;

static bool TP_MAKE_THISCALL(HookReplacedBindNativeMethod, BSScript::IVirtualMachine, NativeFunction* apFunction)
{
    RecordPapyrusFunction(apFunction);

    return TiltedPhoques::ThisCall(RealReplacedBindNativeMethod, apThis, apFunction);
}

static void RecordNativesOfReplacedVM(BSScript::IVirtualMachine* apVm) noexcept
{
    // BindNativeMethod's index in IVirtualMachine's vtable (Misc/BSScript.h).
    constexpr size_t kBindNativeMethodSlot = 0x18;

    void** pSlot = &(*reinterpret_cast<void***>(apVm))[kBindNativeMethodSlot];
    if (RealReplacedBindNativeMethod || *pSlot == s_pGameBindNativeMethod)
        return;

    DWORD oldProtect = 0;
    if (!VirtualProtect(pSlot, sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProtect))
    {
        spdlog::error("Papyrus: the script VM was replaced and its BindNativeMethod can't be hooked, natives won't be recorded");
        return;
    }

    spdlog::info("Papyrus: the script VM was replaced, recording natives through its BindNativeMethod at {}", *pSlot);

    RealReplacedBindNativeMethod = reinterpret_cast<TReplacedBindNativeMethod*>(*pSlot);
    *pSlot = reinterpret_cast<void*>(&HookReplacedBindNativeMethod);
    VirtualProtect(pSlot, sizeof(void*), oldProtect, &oldProtect);
}

void TP_MAKE_THISCALL(HookBindEverythingToScript, BSScript::IVirtualMachine*)
{
    RecordNativesOfReplacedVM(*apThis);

    (*apThis)->BindNativeMethod(new BSScript::IsRemotePlayerFunc("IsRemotePlayer", "SkyrimTogetherUtils", PapyrusFunctions::IsRemotePlayer, BSScript::Variable::kBoolean));
    (*apThis)->BindNativeMethod(new BSScript::IsPlayerFunc("IsPlayer", "SkyrimTogetherUtils", PapyrusFunctions::IsPlayer, BSScript::Variable::kBoolean));
    (*apThis)->BindNativeMethod(new BSScript::DidLaunchSkyrimTogetherFunc("DidLaunchSkyrimTogether", "SkyrimTogetherVerifyLaunchScript", PapyrusFunctions::DidLaunchSkyrimTogether, BSScript::Variable::kBoolean));

    TiltedPhoques::ThisCall(RealBindEverythingToScript, apThis);
}

bool TP_MAKE_THISCALL(HookSignaturesMatch, BSScript::NativeFunction, BSScript::NativeFunction* apOther)
{
    /*
    if (!strcmp(apThis->GetName().AsAscii(), "IsRemotePlayer"))
        DebugBreak();
    */

    return TiltedPhoques::ThisCall(RealSignaturesMatch, apThis, apOther);
}

// This is a neat hack, but it has been disabled since it messes up other things like beastform.
// These kinds of issues should be solved with custom scripts now that we have SkyrimTogether.esp anyway.
int64_t TP_MAKE_THISCALL(HookCompareVariables, void, BSScript::Variable* apVar1, BSScript::Variable* apVar2)
{
    BSScript::Object* pObject1 = apVar1->GetObject();
    BSScript::Object* pObject2 = apVar2->GetObject();

    if (!pObject1 || !pObject2)
        return TiltedPhoques::ThisCall(RealCompareVariables, apThis, apVar1, apVar2);

    uint64_t handle1 = pObject1->GetHandle();
    uint64_t handle2 = pObject2->GetHandle();

    auto* pPolicy = GameVM::Get()->virtualMachine->GetObjectHandlePolicy();

    if (!pPolicy || !handle1 || !handle2 || !pPolicy->HandleIsType((uint32_t)Actor::Type, handle1) || !pPolicy->HandleIsType((uint32_t)Actor::Type, handle2) || !pPolicy->IsHandleObjectAvailable(handle1) || !pPolicy->IsHandleObjectAvailable(handle2))
    {
        return TiltedPhoques::ThisCall(RealCompareVariables, apThis, apVar1, apVar2);
    }

    Actor* pActor1 = pPolicy->GetObjectForHandle<Actor>(handle1);
    Actor* pActor2 = pPolicy->GetObjectForHandle<Actor>(handle2);

    if (!pActor1 || !pActor2)
        return TiltedPhoques::ThisCall(RealCompareVariables, apThis, apVar1, apVar2);

    if (pActor1 == PlayerCharacter::Get())
    {
        auto* pExtension = pActor2->GetExtension();
        if (pExtension && pExtension->IsPlayer())
            return 0;
    }
    else if (pActor2 == PlayerCharacter::Get())
    {
        auto* pExtension = pActor1->GetExtension();
        if (pExtension && pExtension->IsPlayer())
            return 0;
    }

    return TiltedPhoques::ThisCall(RealCompareVariables, apThis, apVar1, apVar2);
}

static TiltedPhoques::Initializer s_vmHooks(
    []()
    {
        POINTER_SKYRIMSE(TRegisterPapyrusFunction, s_registerPapyrusFunction, 104788);
        POINTER_SKYRIMSE(TBindEverythingToScript, s_bindEverythingToScript, 55739);
        POINTER_SKYRIMSE(TSignaturesMatch, s_signaturesMatch, 104359);

        // POINTER_SKYRIMSE(TCompareVariables, s_compareVariables, 105220);

        RealRegisterPapyrusFunction = s_registerPapyrusFunction.Get();
        // Before TP_HOOK below turns RealRegisterPapyrusFunction into the trampoline.
        s_pGameBindNativeMethod = reinterpret_cast<void*>(RealRegisterPapyrusFunction);
        RealBindEverythingToScript = s_bindEverythingToScript.Get();
        RealSignaturesMatch = s_signaturesMatch.Get();
        // RealCompareVariables = s_compareVariables.Get();

        TP_HOOK(&RealRegisterPapyrusFunction, HookRegisterPapyrusFunction);
        TP_HOOK(&RealBindEverythingToScript, HookBindEverythingToScript);
        TP_HOOK(&RealSignaturesMatch, HookSignaturesMatch);
        // TP_HOOK(&RealCompareVariables, HookCompareVariables);
    });
