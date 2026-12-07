#pragma once

// The ExtraInteraction that links a rider and its mount.
// Checked on 1.6.1170: constructor 41518 fills the handles, GetMount (38702) reads hMount, every allocation is 0x38 bytes.
struct MountInteraction
{
    void* vtable;
    uint32_t refCount;
    uint32_t pad0C;
    uint32_t hMount;
    uint32_t hRider;
    uint8_t pad18[0x38 - 0x18];
};

static_assert(offsetof(MountInteraction, hMount) == 0x10);
static_assert(offsetof(MountInteraction, hRider) == 0x14);
static_assert(sizeof(MountInteraction) == 0x38);
