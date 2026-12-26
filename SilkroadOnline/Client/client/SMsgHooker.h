#pragma once

#include <windows.h>

// SMsgHooker - the abstract base of CMsgHooker (RTTI .?AVSMsgHooker@@, vtable 0xD8AEF8, 8 slots, all
// __purecall). It has no data members (sizeof 4, vptr only). The slot names are generic because the
// retail build stripped the interface down to one real method (slot 3, InstallHooks); the rest survive
// only as constant-return stubs in the derived class. Arg counts are recovered from the stub bodies
// and call sites (slots 2 and 5 take one argument).
struct SMsgHooker
{
    virtual BOOL Slot0() = 0;             // slot 0
    virtual BOOL Slot1() = 0;             // slot 1
    virtual BOOL Slot2(DWORD_PTR dwArg) = 0;  // slot 2
    virtual BOOL InstallHooks(HWND hWnd) = 0;  // slot 3 - the only real method
    virtual BOOL Slot4() = 0;             // slot 4
    virtual BOOL Slot5(DWORD_PTR dwArg) = 0;  // slot 5
    virtual BOOL Slot6() = 0;             // slot 6
    virtual BOOL Slot7() = 0;             // slot 7
};

C_ASSERT(sizeof(SMsgHooker) == 4);
