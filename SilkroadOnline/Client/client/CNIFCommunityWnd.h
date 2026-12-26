#pragma once

#include "CNIFWnd.h"

struct SGWndRuntimeClass;

// CNIFCommunityWnd (RTTI .?AVCNIFCommunityWnd@@, sriflib): the community view of the guild window
// (CNIFGuildWnd, its parent; control 177): the tab buttons friends (72), block list (73) and letters (74)
// over the friend page, the block list (res_ui\cumunity_cut.2dt) and the mail box (res_ui\cumunity_note
// .2dt, CNIFLetter, control 700). Showing it hides the guild pages and back. No own members: sizeof
// 0x348 (factory CreateObject 0x58EF60 allocates 840 bytes). Runtime-class record 0xEE8270 (registered
// at 0xD66CF0), base CNIFWnd.
//
// Primary vtable 0xD8E59C (CNIFWnd's layout); overrides:
//   0 0x58EC10 GetClassMetadataAddress   1 0x58EF50 GetClassMetadataValue
//   2 0x58EFD0 ~CNIFCommunityWnd         3 0x58EBE0 GetSharedDispatchMetadata
//  23 0x58EC40 SetVisible
// Secondary (CNIFTextBoard): 0 0x58EF40 dtor thunk.
// Message map 0xD8E548 (stored by its dynamic initializer, 0xD66D01..): OnBindControls (0x58EC70),
// OnTabSelected (0x58EF20).
class CNIFCommunityWnd : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x58EC10): the CNIFCommunityWnd runtime-class record (0xEE8270).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x58EF50): the record's +0x0C dword (0xEE827C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x58EC20 (scalar deleting 0x58EFD0 frees through MemCacheFree).
    virtual ~CNIFCommunityWnd();
    // slot 3 (0x58EBE0): the message map 0xD8E548.
    virtual void* GetSharedDispatchMetadata();
    // slot 23 (0x58EC40): the guild window's guild pages take the opposite state; then
    // CNIFWnd::SetVisible.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x58EBF0
    CNIFCommunityWnd();

    // 0x58EF60: factory create entry of the runtime-class record: MemCacheAlloc(0x348) + ctor; NULL
    // when the allocation fails.
    static CNIFCommunityWnd* CreateObject();
    // 0x58EBC0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCommunityWnd* pObject);

    // --- message-map handlers ---
    // 0x58EC70: load the block list and the mail box pages at the page anchor (646), the tab tooltips
    // and the block list's save buttons (395 / 396); placed on the parent's position. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x58EF20: the letters tab (74) resets the mail box's compose mode.
    void OnTabSelected();

    // 0x58EEC0 (CIFLetterAlarmGuide): show the guild window (interface 176); TAB_LETTER also selects
    // the letters tab.
    void OpenCommunityTab(BYTE byTab);

    enum { TAB_LETTER = 5 };

private:
    enum
    {
        CONTROL_TAB_FRIEND = 72,
        CONTROL_TAB_BLOCK  = 73,
        CONTROL_TAB_LETTER = 74,
        CONTROL_SAVE_SERVER = 395,
        CONTROL_SAVE_PC     = 396,
        CONTROL_PAGE_ANCHOR = 646,
        CONTROL_LETTER      = 700,
    };
    enum { NIF_GUILD = 176 };

private:
    CNIFCommunityWnd(const CNIFCommunityWnd&);            // not defined
    CNIFCommunityWnd& operator=(const CNIFCommunityWnd&); // not defined
};

C_ASSERT(sizeof(CNIFCommunityWnd) == 0x348);

// 0x00EE8270: the CNIFCommunityWnd runtime-class record (defined in CNIFCommunityWnd.cpp).
extern SGWndRuntimeClass g_CNIFCommunityWndRuntimeClass;
