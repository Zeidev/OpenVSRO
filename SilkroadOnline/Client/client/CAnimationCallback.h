#pragma once

#include <windows.h>

// CAnimationCallback (RTTI .?AVCAnimationCallback@@, vftable 0x00DD76D4, 2 slots). Root class, no base.
// A pure callback interface: both virtual slots are constant-return stubs that ignore their arguments
// and return 0. It carries no data of its own (vptr only); concrete animation targets derive from it
// (it sits as a base subobject inside CIObject at +0x54). The exact standalone sizeof is the 4-byte
// vptr; nothing else is stored.
class CAnimationCallback
{
public:
    CAnimationCallback();

    // 0xBBD9E0 (vslot 0): ignore the three arguments and return 0. `xor eax,eax; retn 0Ch`.
    virtual int OnAnimationEvent(int, INT_PTR, int);
    // 0xBBD9F0 (vslot 1): return 0 with no arguments. `xor eax,eax; retn`.
    virtual int OnAnimationState();
};

C_ASSERT(sizeof(CAnimationCallback) == 4);   // vptr only; no data member is accessed by any body
