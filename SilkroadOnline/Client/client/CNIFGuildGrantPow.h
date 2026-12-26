#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFWnd.h"

class CNIFScrollBar;
class CNIFGuildGrantPowSlot;

// CNIFGuildGrantPow (RTTI .?AVCNIFGuildGrantPow@@, sriflib): the guild master's grant-rights panel of
// the guild window: a page of CNIFGuildGrantPowSlot rows over the guild members (the master left out,
// sorted by name) with a scroll bar (97). The rows edit a copy of each member's rights word; the apply
// button (151) sends the changed ones (request 0x7104), then the panel hides and the guild window shows
// its buttons again. Own members +0x348..+0x387, sizeof 0x388 (factory CreateObject 0x5ACDF0 allocates
// 904 bytes). Runtime-class record 0xEE8690 (registered at 0xD67870), base CNIFWnd.
//
// Primary vtable 0xD91CBC (CNIFWnd's 50-slot layout); overrides:
//   0 0x5AAFE0 GetClassMetadataAddress   1 0x5AB000 GetClassMetadataValue   2 0x5AB070 ~CNIFGuildGrantPow
//   3 0x5A9AD0 GetSharedDispatchMetadata 36 0x5AC9D0 OnMouseWheel
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD91A14 (base CNIFWnd's 0xE15F38, entries 0xEB2088), stored by the dynamic initializer
// 0xD678A0: OnBindControls (0x5A9AE0), OnButtonClicked (0x5AD250, two entries), OnScrollChanged
// (0x5AC9B0).
class CNIFGuildGrantPow : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5AAFE0): the CNIFGuildGrantPow runtime-class record (0xEE8690).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5AB000): the record's +0x0C dword (0xEE869C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5AAF00 (scalar deleting 0x5AB070 frees through MemCacheFree).
    virtual ~CNIFGuildGrantPow();
    // slot 3 (0x5A9AD0): the message map 0xD91A14.
    virtual void* GetSharedDispatchMetadata();
    // slot 36 (0x5AC9D0): the wheel scrolls the list by one step, the rows are refreshed; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x5ACBE0
    CNIFGuildGrantPow();

    // 0x5ACDF0: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CNIFGuildGrantPow* CreateObject();
    // 0x5A9A60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFGuildGrantPow* pObject);

    // 0x5AD320 (CNIFGuildWnd 0x5B63E0 / 0x5BAF30): list the members vecMemberIds except the guild
    // master, sorted by name, each with a copy of its rights word; set the scroll range, the rows and
    // the counter tooltip.
    void RebuildEntryList(const LVector<DWORD>::Type& vecMemberIds);
    // 0x5AC000 (CNIFGuildWnd 0x5B63E0): every row editable (1) or read-only (0).
    void SetRowsEditable(BYTE bEditable);
    // 0x5AD140: take pSlot as one of the panel's rows (the row vector is rebuilt from the row list).
    void RegisterSlot(CNIFGuildGrantPowSlot* pSlot);
    // 0x5ABF90: the number of listed members whose stored rights hold the limited right 0x04.
    BYTE CountCheckedEntries();
    // 0x5AB0F0: the tooltip of control 93: "UIIT_MSG_GUILD_UNION_CHAT_TOOLTIP" with byCount + 1 and 12.
    void ShowPageCounterText(BYTE byCount);
    // 0x5AC060: the edited rights word of dwMemberId (0 when not listed).
    DWORD GetStoredFlagsForId(DWORD dwMemberId);
    // 0x5AC0E0: store the edited rights word dwRights of dwMemberId.
    void SetStoredFlagsForId(DWORD dwMemberId, DWORD dwRights);

    // --- message-map handlers ---
    // 0x5A9AE0: bind the scroll bar, move onto the parent's control 85, start hidden; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5AD250: the apply button (151) sends the changed rights; any of the two buttons hides the
    // panel and shows the guild window's buttons.
    void OnButtonClicked();
    // 0x5AC9B0: the scroll position changed: refresh the rows.
    void OnScrollChanged(const int* pInfo, const void* pArgument);

private:
    enum
    {
        CONTROL_COUNTER        = 93,
        CONTROL_SCROLL_BAR     = 97,
        CONTROL_APPLY          = 151,
        PARENT_CONTROL_ANCHOR  = 85
    };
    enum { RIGHT_LIMITED = 0x04, MAX_LIMITED_HOLDERS = 12 };
    enum { OPCODE_GRANT_RIGHTS = 0x7104 };

public:   // CNIFGuildWnd
    // 0x5AC8D0: fill the rows from the member ids at the scroll position.
    void RefreshRows();
private:
    // 0x5ACE60: request 0x7104 with BYTE count, then (DWORD member id, DWORD rights) for every member
    // whose edited rights differ from its stored ones; nothing when none changed.
    void SendChangedRights();

public:
    CNIFScrollBar*                          m_pScrollBar;     // +0x348 control 97
    LList<CNIFGuildGrantPowSlot*>::Type     m_listSlots;      // +0x34C the registered rows
    LVector<CNIFGuildGrantPowSlot*>::Type   m_vecSlots;       // +0x358 the rows, last registered first
    LVector<DWORD>::Type                    m_vecMemberIds;   // +0x368 the listed members
    LVector<DWORD>::Type                    m_vecRights;      // +0x378 their edited rights, by row

private:
    CNIFGuildGrantPow(const CNIFGuildGrantPow&);            // not defined
    CNIFGuildGrantPow& operator=(const CNIFGuildGrantPow&); // not defined
};

C_ASSERT(sizeof(CNIFGuildGrantPow) == 0x388);
C_ASSERT(offsetof(CNIFGuildGrantPow, m_pScrollBar)   == 0x348);
C_ASSERT(offsetof(CNIFGuildGrantPow, m_listSlots)    == 0x34C);
C_ASSERT(offsetof(CNIFGuildGrantPow, m_vecSlots)     == 0x358);
C_ASSERT(offsetof(CNIFGuildGrantPow, m_vecMemberIds) == 0x368);
C_ASSERT(offsetof(CNIFGuildGrantPow, m_vecRights)    == 0x378);

// 0x00EE8690: the CNIFGuildGrantPow runtime-class record (defined in CNIFGuildGrantPow.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFGuildGrantPowRuntimeClass;
