#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFBarWnd.h"

class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFGuildUserSlot (RTTI .?AVCNIFGuildUserSlot@@, sriflib layout): one row of the guild window's member
// list (CNIFGuildWnd, the row's grandparent). A CNIFBarWnd with six child statics bound by the
// message-map handler OnBindControls (controls 64, 231, 68, 69, 70, 71); the guild window fills them and
// sets the member. A left press selects the member in the guild window. sizeof 0x504 (the factory
// CreateObject 0x5B44B0 allocates 1284 bytes). Runtime-class record 0xEE8770 (registered at 0xD67F60),
// base CNIFBarWnd.
//
// Primary vtable 0xD923FC (CNIFBarWnd's layout); overrides:
//   0 0x5B3DA0 GetClassMetadataAddress   1 0x5B44A0 GetClassMetadataValue   2 0x5B4660 ~CNIFGuildUserSlot
//   3 0x5B3D60 GetSharedDispatchMetadata 17 0x5B8790 DispatchInputTree
// Secondary (CNIFTextBoard, 0xD923B4): 0 0x5B4480 dtor thunk.
// Message map 0xD92358 (base CNIFWnd's 0xE15F38; entries 0xEB2968): one handler, OnBindControls,
// stored by the dynamic initializer 0xD67F70.
class CNIFGuildUserSlot : public CNIFBarWnd
{
public:
    // --- CNIFBarWnd slot overrides ---
    // slot 0 (0x5B3DA0): the CNIFGuildUserSlot runtime-class record (0xEE8770).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5B44A0): the record's +0x0C dword (0xEE877C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor (inlined: CNIFBarWnd's; scalar deleting 0x5B4660 frees through
    // MemCacheFree; 0x5B3DB0 is the vtable-restoring body).
    virtual ~CNIFGuildUserSlot();
    // slot 3 (0x5B3D60): the CNIFGuildUserSlot message map (0xD92358).
    virtual void* GetSharedDispatchMetadata();
    // slot 17 (0x5B8790): a left press on a filled row selects its member in the guild window
    // (CNIFGuildWnd::SelectGuildUser). Always taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x5B3D70
    CNIFGuildUserSlot();

    // 0x5B44B0: factory create entry of the runtime-class record: MemCacheAlloc(0x504) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildUserSlot* CreateObject();
    // 0x5B3AC0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildUserSlot* pObject);

    // 0x5B9870 (message-map handler): bind the six child statics, hide all but control 231, then
    // register the row with the guild window (CNIFGuildWnd::RegisterUserSlot). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

    // 0x5B4A00: the name column (68) shows the member's name, nickname or fortress title
    // (CNIFGuildWnd::NAME_COLUMN_*); nothing for an empty row or another mode.
    void ShowNameColumn(BYTE byNameColumn);
    // 0x5B6B40: show member dwMemberId (0: an empty row, the columns hidden): the colours by position
    // (the master's gold), the online / offline icon and text state, the kindred icon, the name column
    // byNameColumn, the level, the position title and the points (SGuildMember::dw28).
    void SetMember(DWORD dwMemberId, BYTE byNameColumn);
    // 0x5B7090: the row is selected when it shows dwSelectedId (non-zero): the highlighted bar, else
    // the plain one.
    void SetSelected(DWORD dwSelectedId);

    enum { COLUMN_COUNT = 6 };
    // m_apColumn indices.
    enum
    {
        COLUMN_STATUS_ICON  = 0,  // control 64
        COLUMN_KINDRED_ICON = 1,  // control 231
        COLUMN_NAME         = 2,  // control 68
        COLUMN_LEVEL        = 3,  // control 69
        COLUMN_POSITION     = 4,  // control 70
        COLUMN_POINTS       = 5,  // control 71
    };

public:
    DWORD       m_dwMemberId;                 // +0x4E4 0: an empty row (the guild window sets it)
    BOOL        m_bSelected;                  // +0x4E8 0 (ctor); SetSelected
    CNIFStatic* m_apColumn[COLUMN_COUNT];     // +0x4EC controls 64, 231, 68, 69, 70, 71 (in this order)

private:
    CNIFGuildUserSlot(const CNIFGuildUserSlot&);            // not defined
    CNIFGuildUserSlot& operator=(const CNIFGuildUserSlot&); // not defined
};

C_ASSERT(sizeof(CNIFGuildUserSlot) == 0x504);
C_ASSERT(offsetof(CNIFGuildUserSlot, m_dwMemberId) == 0x4E4);
C_ASSERT(offsetof(CNIFGuildUserSlot, m_bSelected)  == 0x4E8);
C_ASSERT(offsetof(CNIFGuildUserSlot, m_apColumn)   == 0x4EC);

// 0x00EE8770: the CNIFGuildUserSlot runtime-class record (defined in CNIFGuildUserSlot.cpp).
extern SGWndRuntimeClass g_CNIFGuildUserSlotRuntimeClass;
