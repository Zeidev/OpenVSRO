#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFGuildWarSlot (RTTI .?AVCNIFGuildWarSlot@@, sriflib layout): one row of the guild war window's
// guild list (CNIFGuildWar, the row's parent). A CNIFBarWnd with one child static bound (and hidden)
// by the message-map handler OnBindControls (control 518); the war window fills the row and sets its
// guild. The selected row has the highlighted bar; a left press selects the guild. sizeof 0x4F0 (the
// factory CreateObject 0x5AE130 allocates 1264 bytes). Runtime-class record 0xEE8710 (registered at
// 0xD67BF0), base CNIFBarWnd.
//
// Primary vtable 0xD91EBC (CNIFBarWnd's layout); overrides:
//   0 0x5AD890 GetClassMetadataAddress   1 0x5AE120 GetClassMetadataValue   2 0x5AE230 ~CNIFGuildWarSlot
//   3 0x5AD850 GetSharedDispatchMetadata 17 0x5B1880 DispatchInputTree
// Secondary (CNIFTextBoard, 0xD91E74): 0 0x5AE110 dtor thunk.
// Message map 0xD91E14 (base CNIFWnd's 0xE15F38; entries 0xEB24B8): one handler, OnBindControls,
// stored by the dynamic initializer 0xD67C00.
class CNIFGuildWarSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5AD890): the CNIFGuildWarSlot runtime-class record (0xEE8710).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5AE120): the record's +0x0C dword (0xEE871C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5AD8A0 (scalar deleting 0x5AE230 frees through MemCacheFree).
    virtual ~CNIFGuildWarSlot();
    // slot 3 (0x5AD850): the CNIFGuildWarSlot message map (0xD91E14).
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x5B1880): a left press on a filled row selects its guild in the war window. Always
    // taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x5AD860
    CNIFGuildWarSlot();

    // 0x5AE130: factory create entry of the runtime-class record: MemCacheAlloc(0x4F0) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildWarSlot* CreateObject();
    // 0x5AD730: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildWarSlot* pObject);

    // 0x5B2FA0 (message-map handler): bind and hide control 518, then register the row with the war
    // window (CNIFGuildWar::RegisterGuildSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5B0A20: the highlighted bar when this row shows dwSelectedGuildId, else the plain one (an empty
    // row matches a selection of 0).
    void UpdateSelection(DWORD dwSelectedGuildId);
    // 0x5B0970: show war dwWarId (its hostile guild's name on the mark), 0 for an empty row.
    void SetGuild(DWORD dwWarId);

public:
    DWORD       m_dwGuildId;       // +0x4E4 0: an empty row (the war window sets it)
    DWORD       m_bSelected;       // +0x4E8 1 while the highlighted bar is shown
    CNIFStatic* m_pMark;           // +0x4EC control 518 (hidden by OnBindControls)

private:
    CNIFGuildWarSlot(const CNIFGuildWarSlot&);            // not defined
    CNIFGuildWarSlot& operator=(const CNIFGuildWarSlot&); // not defined
};

C_ASSERT(sizeof(CNIFGuildWarSlot) == 0x4F0);
C_ASSERT(offsetof(CNIFGuildWarSlot, m_dwGuildId) == 0x4E4);
C_ASSERT(offsetof(CNIFGuildWarSlot, m_bSelected) == 0x4E8);
C_ASSERT(offsetof(CNIFGuildWarSlot, m_pMark)     == 0x4EC);

// 0x00EE8710: the CNIFGuildWarSlot runtime-class record (defined in CNIFGuildWarSlot.cpp).
extern SGWndRuntimeClass g_CNIFGuildWarSlotRuntimeClass;
