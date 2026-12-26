#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;

// CIFPopupWnd (RTTI .?AVCIFPopupWnd@@): a popup that stacks its entry windows (control ids from 4096)
// under each other next to an anchor slot (the help overlay of the equipment's slots, CIFEquipment
// 0x6ABA50). sizeof 0x388 (the factory CreateObject 0x55DF70 allocates 904 bytes). Runtime-class
// record 0xEE79C8 (registered at 0xD65BB0, deleter 0x55DBB0), base CIFWnd.
//
// Primary vtable 0xD898F4 (CIFWnd's 49 slots); overrides:
//   0 0x55DCB0 GetClassMetadataAddress   1 0x55DCD0 GetClassMetadataValue   2 0x55DCE0 ~CIFPopupWnd
// No message map of its own.
class CIFPopupWnd : public CIFWnd
{
public:
    enum { FIRST_ENTRY_ID = 4096 };
    typedef LVector<CGWnd*>::Type EntryVector;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x55DCB0): the CIFPopupWnd runtime-class record (0xEE79C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55DCD0): the record's +0x0C dword (0xEE79D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55DC50 (scalar deleting 0x55DCE0 frees through MemCacheFree).
    virtual ~CIFPopupWnd();

public:
    // 0x55DE30
    CIFPopupWnd();

    // 0x55DF70: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFPopupWnd* CreateObject();
    // 0x55DBB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPopupWnd* pObject);

    // 0x55DFE0: a new entry window of the entry class at *pRect (the next control id); NULL when the
    // creation fails.
    CGWnd* CreatePopupEntry(const RECT* pRect);
    // 0x6764E0: delete every entry; the control ids start again at 4096.
    void ClearPopupEntries();
    // 0x55DEA0: the entries one under the other from the popup's position; the popup takes the widest
    // entry's width and their summed height.
    void StackPopupChildren();
    // 0x55DBD0: right of the anchor (left of it when the screen ends), level with its top (moved up
    // when the screen ends).
    void PlacePopupWithinFrame();
    // 0x55DF50: anchor the popup at pAnchor, stack the entries and place it.
    void SetPopupAnchor(CIFSlotWithHelp* pAnchor);

public:
    SGWndRuntimeClass* const* m_ppEntryClass;   // +0x36C the class of the entries (set by the owner)
    int                 m_nNextControlId;       // +0x370 (4096)
    EntryVector         m_vecEntries;           // +0x374
    CIFSlotWithHelp*    m_pAnchor;              // +0x384 the slot the popup belongs to

private:
    CIFPopupWnd(const CIFPopupWnd&);            // not defined
    CIFPopupWnd& operator=(const CIFPopupWnd&); // not defined
};

C_ASSERT(sizeof(CIFPopupWnd) == 0x388);
C_ASSERT(offsetof(CIFPopupWnd, m_ppEntryClass)   == 0x36C);
C_ASSERT(offsetof(CIFPopupWnd, m_nNextControlId) == 0x370);
C_ASSERT(offsetof(CIFPopupWnd, m_vecEntries)     == 0x374);
C_ASSERT(offsetof(CIFPopupWnd, m_pAnchor)        == 0x384);

// 0x00EE79C8: the CIFPopupWnd runtime-class record (defined in CIFPopupWnd.cpp).
extern SGWndRuntimeClass g_CIFPopupWndRuntimeClass;
