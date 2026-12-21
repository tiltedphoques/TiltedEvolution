#pragma once

#include <ExtraData.h>

struct TESForm;

// Checked on 1.6.1170: type 0x21 (Address Library ID 12442), owner at 0x10 (constructor, ID 12440)
struct ExtraOwnership : BSExtraData
{
    inline static constexpr auto eExtraData = ExtraDataType::Ownership;

    virtual ~ExtraOwnership();

    TESForm* owner;
};

static_assert(sizeof(ExtraOwnership) == 0x18);
static_assert(offsetof(ExtraOwnership, owner) == 0x10);
