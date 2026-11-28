#pragma once

/**
 * @brief In-game activation (i.e. interacting with an object).
 */
struct ActivateEvent
{
    ActivateEvent(uint32_t aObjectFormId, uint32_t aActivatorFormId, uint32_t aObjectToGetFormId, int32_t aCount, bool aDefaultProcessing, uint8_t aUnk1, TESObjectREFR::OpenState aPreActivationOpenState, bool aActivateFlag = false)
        : ObjectFormId(aObjectFormId)
        , ActivatorFormId(aActivatorFormId)
        , ObjectToGetFormId(aObjectToGetFormId)
        , Count(aCount)
        , DefaultProcessing(aDefaultProcessing)
        , Unk1(aUnk1)
        , PreActivationOpenState(aPreActivationOpenState)
        , ActivateFlag(aActivateFlag)
    {
    }

    uint32_t ObjectFormId;
    uint32_t ActivatorFormId;
    uint32_t ObjectToGetFormId;
    int32_t Count;
    bool DefaultProcessing;
    uint8_t Unk1;
    TESObjectREFR::OpenState PreActivationOpenState;
    bool ActivateFlag;
};