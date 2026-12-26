#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CNIFWnd.h"

class CIFSlotWithHelp;
struct SGWndRuntimeClass;

// CIFSlotWithHelpEx (RTTI .?AVCIFSlotWithHelpEx@@): the NIF host of one item slot. It is a CNIFWnd
// that creates a CIFSlotWithHelp child filling its own client area (OnCreate) and forwards the drag /
// drop notifications the slot raises to its own parent, so NIF windows (CNIFSimpleMsgBox,
// CNIFMiniConfirm, the open-market / stall slots, the alchemy sub windows, ...) can embed the CIF slot
// widget. sizeof 0x34C (the factory CreateObject 0x687DE0 allocates 844 bytes). Runtime-class record
// 0xEEA4D0 (registered at 0xD6BDB0), base CNIFWnd.
//
// Primary vtable 0xDA4A1C (CNIFWnd's layout); overrides:
//   0 0x687D10 GetClassMetadataAddress   1 0x687DD0 GetClassMetadataValue   2 0x687E50 ~CIFSlotWithHelpEx
//   3 0x687CD0 GetSharedDispatchMetadata 10 0x687D40 OnCreate
//  26 0x687DB0 OnDragEnd                28 0x687D80 DefaultReject
// Message map 0xDA49C4 (no handlers of its own).
class CIFSlotWithHelpEx : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x687D10): the CIFSlotWithHelpEx runtime-class record (0xEEA4D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x687DD0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x687D20 (scalar deleting 0x687E50 frees through MemCacheFree).
    virtual ~CIFSlotWithHelpEx();
    // slot 3 (0x687CD0): the message map 0xDA49C4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x687D40): create the hosted CIFSlotWithHelp (control id 10) over the window's own
    // extent at (0,0); accept.
    virtual char OnCreate(int nParam);
    // slot 26 (0x687DB0): forwarded to the parent window (tail call, same argument).
    virtual void OnDragEnd(INT_PTR nParam);
    // slot 28 (0x687D80): asked on behalf of the hosted slot: the parent decides, with the slot as
    // the second argument and one more ancestor level.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x687CE0
    CIFSlotWithHelpEx();

    // 0x687DE0: factory create entry of the runtime-class record: MemCacheAlloc(0x34C) + ctor; NULL
    // when the allocation fails.
    static CIFSlotWithHelpEx* CreateObject();
    // 0x687CB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSlotWithHelpEx* pObject);

    enum { CONTROL_SLOT = 10 };   // control id of the hosted slot

public:
    CIFSlotWithHelp* m_pSlot;   // +0x348 the hosted item slot (OnCreate; ctor / dtor NULL)

private:
    CIFSlotWithHelpEx(const CIFSlotWithHelpEx&);            // not defined
    CIFSlotWithHelpEx& operator=(const CIFSlotWithHelpEx&); // not defined
};

C_ASSERT(offsetof(CIFSlotWithHelpEx, m_pSlot) == 0x348);
C_ASSERT(sizeof(CIFSlotWithHelpEx) == 0x34C);

// 0xEEA4D0: the CIFSlotWithHelpEx runtime-class record (defined in CIFSlotWithHelpEx.cpp).
extern SGWndRuntimeClass g_CIFSlotWithHelpExRuntimeClass;
