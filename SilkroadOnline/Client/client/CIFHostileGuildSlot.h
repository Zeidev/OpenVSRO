#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CIFBarWnd.h"

struct SGWndRuntimeClass;

// CIFHostileGuildSlot (RTTI .?AVCIFHostileGuildSlot@@): one row of the guild window's hostile-guild
// list: a CIFBarWnd row with three children of the layout resinfo\ifallianceguildslot.txt (the
// alliance row's layout, as the original loads it; section "Create",
// controls 10..12; control 10 starts hidden). The owning list fills the children and the guild id
// directly; a left release over a row that has a guild reports command 0. sizeof 0x518 (the factory
// CreateObject 0x70CDB0 allocates 1304 bytes). Runtime-class record 0xEEB3E8 (registered at 0xD6EF20,
// deleter 0x70CCD0), base CIFBarWnd.
//
// Primary vtable 0xDB0C94 (CIFBarWnd's 49 slots); overrides:
//   0 0x70CD20 GetClassMetadataAddress   1 0x70CDA0 GetClassMetadataValue   2 0x70CE20 ~CIFHostileGuildSlot
//  10 0x70CF20 OnCreate                 17 0x70CD50 DispatchInputTree
// Secondary (CTextBoard, 0xDB0C4C): only slot 0 0x70CD90 (dtor thunk).
class CIFHostileGuildSlot : public CIFBarWnd
{
public:
    // --- CIFBarWnd slot overrides ---
    // slot 0 (0x70CD20): the CIFHostileGuildSlot runtime-class record (0xEEB3E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x70CDA0): the record's +0x0C dword (0xEEB3F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x70CD30 (scalar deleting 0x70CE20 frees through MemCacheFree).
    virtual ~CIFHostileGuildSlot();
    // slot 10 (0x70CF20): CIFBarWnd's, then the layout's children; control 10 hidden. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x70CD50): a left release over a row with a guild reports command 0 with the row's
    // control id. Always handled.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x70CCF0
    CIFHostileGuildSlot();

    // 0x70CDB0: factory create entry of the runtime-class record: MemCacheAlloc(0x518) + ctor; NULL
    // when the allocation fails.
    static CIFHostileGuildSlot* CreateObject();
    // 0x70CCD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFHostileGuildSlot* pObject);

    enum { CONTROL_MARK = 10, CONTROL_NAME = 11, CONTROL_INFO = 12 };

public:
    DWORD   m_dwGuildId;    // +0x508 the row's guild (0: empty row), written by the owning list
    CIFWnd* m_pMark;        // +0x50C control 10 (hidden at creation)
    CIFWnd* m_pName;        // +0x510 control 11
    CIFWnd* m_pInfo;        // +0x514 control 12

private:
    CIFHostileGuildSlot(const CIFHostileGuildSlot&);            // not defined
    CIFHostileGuildSlot& operator=(const CIFHostileGuildSlot&); // not defined
};

C_ASSERT(sizeof(CIFHostileGuildSlot) == 0x518);
C_ASSERT(offsetof(CIFHostileGuildSlot, m_dwGuildId) == 0x508);
C_ASSERT(offsetof(CIFHostileGuildSlot, m_pMark)     == 0x50C);
C_ASSERT(offsetof(CIFHostileGuildSlot, m_pName)     == 0x510);
C_ASSERT(offsetof(CIFHostileGuildSlot, m_pInfo)     == 0x514);

// 0x00EEB3E8: the CIFHostileGuildSlot runtime-class record (defined in CIFHostileGuildSlot.cpp).
extern SGWndRuntimeClass g_CIFHostileGuildSlotRuntimeClass;
