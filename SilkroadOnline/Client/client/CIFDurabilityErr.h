#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LList
#include "SDurabilityErrEntry.h"

class CIFDecoratedStatic;

// CIFDurabilityErr (RTTI .?AVCIFDurabilityErr@@): the equipment durability warning (interface window
// 34, layout resinfo\ifdurabilityerr.txt): eight decorated icons (controls 0..7), one per equipment
// slot, blinking through the warning frames while their slot is flagged. sizeof 0x3BC (the factory
// CreateObject 0x811FC0 allocates 956 bytes). Runtime-class record 0xEECAB4 (registered at 0xD74080,
// deleter 0x811B30), base CIFWnd; no message map of its own.
//
// Primary vtable 0xDD1924 (CIFWnd's 49 slots); overrides:
//   0 0x811EB0 GetClassMetadataAddress   1 0x811ED0 GetClassMetadataValue   2 0x811F00 ~CIFDurabilityErr
//   5 0x811B70 OnTimer (empty)   10 0x812030 OnCreate   12 0x811B50 UpdateChildrenAndOrder (empty)
//   13 0x811B60 DispatchEnabledPhases (a jump to CIFWnd's)
// Secondary (CTextBoard) 0xDD18DC: only the dtor thunk 0x811EC0.
class CIFDurabilityErr : public CIFWnd
{
public:
    enum
    {
        ICON_COUNT = 8,       // controls 0..7
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x811EB0): the CIFDurabilityErr runtime-class record (0xEECAB4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x811ED0): the record's +0x0C dword (0xEECAC0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x811E70 (scalar deleting 0x811F00 frees through MemCacheFree).
    virtual ~CIFDurabilityErr();
    // slot 5 (0x811B70): no timer handling.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x812030): the controls of the layout's "Create" section; each icon is a single
    // picture (no cell grid) with tooltip style 0x80. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x811B50): no per-frame update.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x811B60): CIFWnd's draw.
    virtual int DispatchEnabledPhases();

public:
    // 0x811F40
    CIFDurabilityErr();

    // 0x811FC0: factory create entry of the runtime-class record: MemCacheAlloc(0x3BC) + ctor; NULL
    // when the allocation fails.
    static CIFDurabilityErr* CreateObject();
    // 0x811B30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFDurabilityErr* pObject);

    // 0x811B80: every visible icon shows warning frame nFrame when its slot is flagged, frame 0
    // otherwise (CGInterface's timer steps nFrame).
    void SetWarningState(int nFrame);

public:
    CIFDecoratedStatic*               m_apIcons[ICON_COUNT];     // +0x36C controls 0..7 (OnCreate)
    LList<SDurabilityErrEntry>::Type  m_errors;                  // +0x38C (never filled by live code)
    DWORD                             m_dwCurrentIndex;          // +0x398 OnCreate 0
    DWORD                             m_adwSlotError[ICON_COUNT];// +0x39C a non-zero flag blinks icon i

private:
    CIFDurabilityErr(const CIFDurabilityErr&);            // not defined
    CIFDurabilityErr& operator=(const CIFDurabilityErr&); // not defined
};

C_ASSERT(sizeof(CIFDurabilityErr) == 0x3BC);
C_ASSERT(offsetof(CIFDurabilityErr, m_apIcons) == 0x36C);
C_ASSERT(offsetof(CIFDurabilityErr, m_errors) == 0x38C);
C_ASSERT(offsetof(CIFDurabilityErr, m_dwCurrentIndex) == 0x398);
C_ASSERT(offsetof(CIFDurabilityErr, m_adwSlotError) == 0x39C);

// 0x00EECAB4: the CIFDurabilityErr runtime-class record (defined in CIFDurabilityErr.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFDurabilityErrRuntimeClass;
