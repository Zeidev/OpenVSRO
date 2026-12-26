#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CNIFMainFrame.h"

class CNIFScrollBar;

// CNIFQuestReward_ConfirmWnd (RTTI .?AVCNIFQuestReward_ConfirmWnd@@, sriflib): the confirmation of the
// chosen quest reward items (NIF 189, res_ui\corfim.2dt, loaded by CNIFQuestReward, its parent): five
// item slots (hosts 26..30) paged by the scroll bar (204), accept and cancel. sizeof 0x7D4 (the factory
// CreateObject 0x602250 allocates 2004 bytes). Runtime-class record 0xEE91F8 (registered at 0xD69870),
// base CNIFMainFrame.
//
// Primary vtable 0xD97894 (CNIFMainFrame's 51-slot layout); overrides:
//   0 0x601600 GetClassMetadataAddress   1 0x601620 GetClassMetadataValue   2 0x601660 ~CNIFQuestReward_ConfirmWnd
//   3 0x600A50 GetSharedDispatchMetadata 36 0x601F00 OnMouseWheel          43 0x601F50 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk (0x601610).
// Message map 0xD97714, stored by the dynamic initializer 0xD69880: OnCreate (0x602330), OnAccept
// (0x602170), OnCancel (0x600A60), OnScrollChanged (0x601EE0).
class CNIFQuestReward_ConfirmWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x601600): the CNIFQuestReward_ConfirmWnd runtime-class record (0xEE91F8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x601620): the record's +0x0C dword (0xEE9204, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x601570 (scalar deleting 0x601660 frees through MemCacheFree).
    virtual ~CNIFQuestReward_ConfirmWnd();
    // slot 3 (0x600A50): the message map 0xD97714.
    virtual void* GetSharedDispatchMetadata();
    // slot 36 (0x601F00): the wheel scrolls one step and the page is shown again. Handled (1).
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x601F50): the parent closes the confirmation. 1.
    virtual char CloseWindow();

public:
    // 0x6020F0
    CNIFQuestReward_ConfirmWnd();

    // 0x602250: factory create entry of the runtime-class record: MemCacheAlloc(0x7D4) + ctor; NULL
    // when the allocation fails.
    static CNIFQuestReward_ConfirmWnd* CreateObject();
    // 0x600900: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFQuestReward_ConfirmWnd* pObject);

    // 0x601D60 (CNIFQuestReward::ShowConfirmation): the chosen item ids (NULL: none), the scroll range
    // and the page.
    void SetRewards(LVector<DWORD>::Type* pItemIds);
    // 0x600D90: the scroll range: the items past one page.
    void UpdateScrollRange();
    // 0x601AD0: the five slots emptied, then filled with the items of the scroll position's page.
    void RefreshRewardPage();

    // --- message-map handlers ---
    // 0x602330: the five slot hosts (26..30, their slots enabled) and the scroll bar (204). 0.
    int  OnCreate(const int* pInfo, const void* pArgument);
    // 0x602170: the parent sends the choice (CNIFQuestReward::AcceptRewards).
    void OnAccept();
    // 0x600A60: CloseWindow (slot 43).
    char OnCancel();
    // 0x601EE0: the page follows the scroll bar.
    void OnScrollChanged(int nUnused1, int nUnused2);

private:
    enum
    {
        SLOT_COUNT          = 5,
        CONTROL_SLOT_FIRST  = 26,
        CONTROL_SCROLL_BAR  = 204,
        SLOT_KIND_REWARD    = 188,   // CIFSlotWithHelp::SetSlotKind
    };

    CNIFQuestReward_ConfirmWnd(const CNIFQuestReward_ConfirmWnd&);            // not defined
    CNIFQuestReward_ConfirmWnd& operator=(const CNIFQuestReward_ConfirmWnd&); // not defined

public:
    CNIFWnd*                m_apSlotHosts[SLOT_COUNT];   // +0x798 the CIFSlotWithHelpEx hosts 26..30
    CNIFScrollBar*          m_pScrollBar;                // +0x7AC control 204 (ctor NULL)
    LVector<DWORD>::Type*   m_pItemIds;                  // +0x7B0 the chosen item ids (CNIFQuestReward_ItemWnd)
    LVector<CNIFWnd*>::Type m_vecSlotHosts;              // +0x7B4 the same hosts, in order
    LVector<DWORD>::Type    m_vec7C4;                    // +0x7C4 (only built and torn down here)
};

C_ASSERT(sizeof(CNIFQuestReward_ConfirmWnd) == 0x7D4);
C_ASSERT(offsetof(CNIFQuestReward_ConfirmWnd, m_apSlotHosts)  == 0x798);
C_ASSERT(offsetof(CNIFQuestReward_ConfirmWnd, m_pScrollBar)   == 0x7AC);
C_ASSERT(offsetof(CNIFQuestReward_ConfirmWnd, m_pItemIds)     == 0x7B0);
C_ASSERT(offsetof(CNIFQuestReward_ConfirmWnd, m_vecSlotHosts) == 0x7B4);
C_ASSERT(offsetof(CNIFQuestReward_ConfirmWnd, m_vec7C4)       == 0x7C4);

// 0x00EE91F8: the CNIFQuestReward_ConfirmWnd runtime-class record (defined in
// CNIFQuestReward_ConfirmWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFQuestReward_ConfirmWndRuntimeClass;
