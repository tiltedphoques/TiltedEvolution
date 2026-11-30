#pragma once

struct TESObjectREFR;
struct TESForm;

struct MenuTopicManager
{
    static MenuTopicManager* Get() noexcept;
    static bool IsPlayerDialogueSpeaker(const TESObjectREFR* apSpeaker) noexcept;

    bool IsCurrentSpeaker(const BSPointerHandle<TESObjectREFR>& acHandle) const noexcept
    {
        return menuOpen && acHandle && speaker.handle.iBits == acHandle.handle.iBits;
    }

    struct DialogueOption
    {
        const char* text;
#ifndef TP_SKYRIM_1_6_1170
        uint8_t pad08[0x30 - sizeof(text)];
        TESForm* pTopicInfo;
        TESForm* pTopic;
#endif
    };

    uint8_t pad0[0x20];
    GameList<DialogueOption>* pOptions;

    uint8_t pad28[0x68 - 0x28];
    BSPointerHandle<TESObjectREFR> speaker;
    uint8_t pad6C[0xB1 - 0x6C];
    bool menuOpen;
#ifndef TP_SKYRIM_1_6_1170
    uint8_t padB2[5];
    uint8_t skipFirstOption;
#endif
};

static_assert(offsetof(MenuTopicManager, pOptions) == 0x20);
static_assert(offsetof(MenuTopicManager, speaker) == 0x68);
static_assert(offsetof(MenuTopicManager, menuOpen) == 0xB1);

#ifndef TP_SKYRIM_1_6_1170
static_assert(offsetof(MenuTopicManager::DialogueOption, pTopicInfo) == 0x30);
static_assert(offsetof(MenuTopicManager::DialogueOption, pTopic) == 0x38);
static_assert(offsetof(MenuTopicManager, skipFirstOption) == 0xB7);
#endif
