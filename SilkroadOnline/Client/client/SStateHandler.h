#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CICharactor.h"

// SStateHandler (0x28, no RTTI; name ours): one entry of the character-state table g_aStateHandlers
// (0x00EC5FB8, 16 entries, one per bit of CICharactor::m_wActiveStates; the table ends at 0xEC6238).
// The handlers are CICharactor member functions; the table stores them as pointers to members
// ({function, this adjustment}, 8 bytes each under multiple inheritance), which is how the original
// calls them: TryEnterState (0x9C9920) checks the masks and runs pfnEnter, Update runs pfnUpdate of
// every active state, OnAnimationEvent hands animation events to pfnAnimEvent, LeaveState runs
// pfnLeave. Before any handler runs, the character points m_pCurrentStateSlot at the slot of that
// state.
struct SStateHandler
{
    typedef void (CICharactor::*PFN_ENTER)(int nPrevStates);
    typedef void (CICharactor::*PFN_UPDATE)();
    typedef void (CICharactor::*PFN_ANIM_EVENT)(int nZero, int nKind, INT_PTR nParam, INT_PTR nExtra);
    typedef void (CICharactor::*PFN_LEAVE)();

    PFN_ENTER      pfnEnter;        // +0x00 TryEnterState, with the active states before the entry (may be NULL)
    PFN_UPDATE     pfnUpdate;       // +0x08 per frame while the state is active (may be NULL)
    PFN_ANIM_EVENT pfnAnimEvent;    // +0x10 animation events 1, 2 and 100 (may be NULL)
    PFN_LEAVE      pfnLeave;        // +0x18 when the state bit is cleared (may be NULL)
    WORD           wRequiredMask;   // +0x20 one of these states must be active to enter
    WORD           wBlockMask;      // +0x22 none of these states may be active to enter
    WORD           wClearMask;      // +0x24 these states are left on entry
    WORD           wPad26;          // +0x26
};

// The state table (16 entries; defined with the handlers).
extern SStateHandler g_aStateHandlers[16];   // 0x00EC5FB8

C_ASSERT(sizeof(SStateHandler::PFN_UPDATE) == 8);
C_ASSERT(sizeof(SStateHandler) == 0x28);
C_ASSERT(offsetof(SStateHandler, pfnUpdate)     == 0x08);
C_ASSERT(offsetof(SStateHandler, pfnAnimEvent)  == 0x10);
C_ASSERT(offsetof(SStateHandler, pfnLeave)      == 0x18);
C_ASSERT(offsetof(SStateHandler, wRequiredMask) == 0x20);
C_ASSERT(offsetof(SStateHandler, wBlockMask)    == 0x22);
C_ASSERT(offsetof(SStateHandler, wClearMask)    == 0x24);
