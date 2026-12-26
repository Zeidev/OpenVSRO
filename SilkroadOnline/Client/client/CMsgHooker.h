#pragma once

#include <windows.h>
#include "SMsgHooker.h"

// CMsgHooker (RTTI .?AVCMsgHooker@@, vtable 0xD8AF1C, 8 slots). An input-liveness / anti-keystroke-
// injection hook singleton. Seven slots are retail-stripped constant stubs that are still virtual-
// called from ~10 sites; only slot 3 (InstallHooks) carries logic. sizeof 8 = the base vptr + one
// always-zero reserved dword. The single instance g_MsgHooker (0xEB0220) is reached through the
// pointer g_pMsgHooker (0xEECD4C).
struct CMsgHooker : public SMsgHooker
{
    // 0x56E230: install the vftable, set g_pMsgHooker=this, zero m_dwReserved. In the retail binary the
    // ctor is never called - the static instance is pre-built in .data and static init only assigns
    // the pointer.
    CMsgHooker();

    virtual BOOL Slot0();                 // 0x56E060: return 1
    virtual BOOL Slot1();                 // 0x56E070: return 1
    virtual BOOL Slot2(DWORD_PTR dwArg);      // 0x56E080: return 0
    virtual BOOL InstallHooks(HWND hWnd); // 0x56E160: install keyboard hook + wndproc subclass
    virtual BOOL Slot4();                 // 0x56E1B0: return 1
    virtual BOOL Slot5(DWORD_PTR dwArg);      // 0x56E1C0: return 1
    virtual BOOL Slot6();                 // 0x56E1D0: return 1
    virtual BOOL Slot7();                 // 0x56E1E0: return 1

    DWORD m_dwReserved;   // +0x04  always 0, never read here
};

C_ASSERT(sizeof(CMsgHooker) == 8);

// The singleton (0xEB0220) and the pointer the rest of the client virtual-calls through (0xEECD4C).
extern CMsgHooker  g_MsgHooker;
extern CMsgHooker* g_pMsgHooker;

// The two free functions of the same unit, retail-stripped to constant stubs like the slots above.
// 0x56E040: start-up hook WinMain calls once the game object is set up. Returns TRUE.
BOOL MsgHooker_Startup();
// 0x56E050: shutdown hook WinMain calls at exit and the crash filter before it writes a dump. Returns TRUE.
BOOL MsgHooker_Shutdown();
