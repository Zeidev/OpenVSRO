#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof

// SStateHandlerSlot (0x14, no RTTI; name ours): the per-state scratch record of a character state.
// CICharactor keeps 16 of them (+0x51C, one per bit of m_wActiveStates). Before a state handler of
// the global table runs (CICharactor::TryEnterState, Update, OnAnimationEvent, LeaveState), the
// character points m_pCurrentStateSlot (+0x518) at the slot of that state, so the handler finds its
// own data there. TryEnterState writes the state number and the entry parameter; the constructor
// sets nTimer of every slot to -1; the other fields belong to the handlers.
struct SStateHandlerSlot
{
    BYTE  byState;      // +0x00 the state number (TryEnterState)
    BYTE  abyPad01[3];  // +0x01
    DWORD dwData04;     // +0x04 handler data
    INT_PTR   nParam;       // +0x08 the entry parameter (TryEnterState)
    DWORD dwData0C;     // +0x0C handler data
    int   nTimer;       // +0x10 -1 after construction
};

C_ASSERT(sizeof(SStateHandlerSlot) == 0x14);
C_ASSERT(offsetof(SStateHandlerSlot, nParam) == 0x08);
C_ASSERT(offsetof(SStateHandlerSlot, nTimer) == 0x10);
