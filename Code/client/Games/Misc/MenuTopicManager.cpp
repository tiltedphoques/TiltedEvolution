#include "MenuTopicManager.h"

#include <Events/PlayerDialogueEvent.h>
#include <TESObjectREFR.h>

TP_THIS_FUNCTION(TPlayDialogueOption, bool, MenuTopicManager, int32_t aIndex);
static TPlayDialogueOption* RealPlayDialogueOption = nullptr;

MenuTopicManager* MenuTopicManager::Get() noexcept
{
    POINTER_SKYRIMSE(MenuTopicManager*, s_singleton, 401099);
    return *s_singleton.Get();
}

bool MenuTopicManager::IsPlayerDialogueSpeaker(const TESObjectREFR* apSpeaker) noexcept
{
    if (!apSpeaker)
        return false;

    const auto* pManager = Get();
    // lastSpeaker survives menu closure; using it here would also capture
    // subsequent ambient speech from a remotely owned NPC.
    return pManager && pManager->IsCurrentSpeaker(apSpeaker->GetHandle());
}

bool TP_MAKE_THISCALL(HookPlayDialogueOption, MenuTopicManager, int32_t aIndex)
{
    if (apThis->pOptions && aIndex >= 0)
    {
        const auto* pEntry = &apThis->pOptions->entry;
#ifndef TP_SKYRIM_1_6_1170
        // 1.7.104 PlayDialogueOption skips the head before indexing in this mode.
        if (apThis->skipFirstOption)
            pEntry = pEntry->next;
#endif
        for (int32_t i = 0; pEntry && i < aIndex; ++i)
            pEntry = pEntry->next;

        if (pEntry && pEntry->data && pEntry->data->text)
        {
            const auto* pOption = pEntry->data;
            PlayerDialogueEvent event(pOption->text, aIndex, apThis->speaker.handle.iBits);
#ifndef TP_SKYRIM_1_6_1170
            if (pOption->pTopic && Cast<TESTopic>(pOption->pTopic))
                event.TopicId = pOption->pTopic->formID;
            if (pOption->pTopicInfo && Cast<TESTopicInfo>(pOption->pTopicInfo))
                event.TopicInfoId = pOption->pTopicInfo->formID;
#endif
            World::Get().GetRunner().Trigger(std::move(event));
        }
    }

    return TiltedPhoques::ThisCall(RealPlayDialogueOption, apThis, aIndex);
}

static TiltedPhoques::Initializer s_menuTopicHooks(
    []()
    {
        POINTER_SKYRIMSE(TPlayDialogueOption, s_playDialogueOption, 35269);

        RealPlayDialogueOption = s_playDialogueOption.Get();

        TP_HOOK(&RealPlayDialogueOption, HookPlayDialogueOption);
    });
