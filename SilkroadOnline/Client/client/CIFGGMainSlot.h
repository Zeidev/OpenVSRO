#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGameGuideRecord;
struct SGWndRuntimeClass;

// CIFGGMainSlot (RTTI .?AVCIFGGMainSlot@@): a heading row of the game guide menu (CIFGGMenu): the
// title of a gameguidedata.txt row (label, control 2) and an open / close drop-down button (control 1)
// that shows whether its sub rows are listed. A click on the row reports message 0x806C to the menu.
// sizeof 0x380 (the factory CreateObject 0x765E10 allocates 896 bytes). Runtime-class record
// 0xEEBEC0 (registered at 0xD70CF0, deleter 0x765D30), base CIFWnd.
//
// Primary vtable 0xDB7C64 (CIFWnd's 49 slots); overrides:
//   0 0x765D90 GetClassMetadataAddress   1 0x765E00 GetClassMetadataValue   2 0x765E80 ~CIFGGMainSlot
//   3 0x765D50 GetSharedDispatchMetadata 10 0x766020 OnCreate              17 0x765EE0 DispatchInputTree
// Message map 0xDB7C0C (base CIFWnd's 0xD9E6CC, entries 0xEBDD30, handler stored by the dynamic
// initializer 0xD70D00): message 1 (click) of control 1 MSGSIG 0xC -> NotifyIndexClicked (0x765EA0).
class CIFGGMainSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_EXPAND_BUTTON = 1,
        CONTROL_TITLE         = 2,
        MSG_INDEX_CLICKED     = 0x2806C,   // (2 << 16 | 0x806C): to the menu (OnMainSlotClicked)
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x765D90): the CIFGGMainSlot runtime-class record (0xEEBEC0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x765E00): the record's +0x0C dword (0xEEBECC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x765DA0 (scalar deleting 0x765E80 frees through MemCacheFree).
    virtual ~CIFGGMainSlot();
    // slot 3 (0x765D50): the CIFGGMainSlot message map (0xDB7C0C).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x766020): the "Create" controls of "resinfo\ifggmainslot.txt"; the button's open
    // picture; collapsed. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x765EE0): left button down takes the capture (1); released while captured reports the
    // click (NotifyIndexClicked) (1); anything else 0.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x765D60
    CIFGGMainSlot();

    // 0x765E10: factory create entry of the runtime-class record: MemCacheAlloc(0x380) + ctor; NULL
    // when the allocation fails.
    static CIFGGMainSlot* CreateObject();
    // 0x765D30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGGMainSlot* pObject);

    // --- message-map handler ---
    // 0x765EA0: the row was clicked: MSG_INDEX_CLICKED with the row's control id (the message
    // sender cleared first).
    void NotifyIndexClicked();

    // 0x765F30: the row of game guide dwGuideId: its record and its title.
    void SetGuideId(DWORD dwGuideId);
    // 0x765FC0: open (the sub rows are listed) or closed: the button's picture.
    void SetExpanded(BYTE bExpanded);
    // 0x765DD0
    BYTE IsExpanded() const { return m_bExpanded; }
    // 0x765DE0: the drop-down button's own expanded state (CIFDropDownButton::SetExpanded).
    void SetButtonExpanded(BYTE bExpanded);
    DWORD GetGuideId() const { return m_dwGuideId; }

public:
    DWORD               m_dwGuideId;       // +0x36C the row's gameguidedata.txt id (= its control id)
    BYTE                m_bExpanded;       // +0x370
    BYTE                m_pad371[3];       // +0x371
    CIFWnd*             m_pTitle;          // +0x374 control 2
    CIFWnd*             m_pExpandButton;   // +0x378 control 1 (a CIFDropDownButton)
    SGameGuideRecord*   m_pRecord;         // +0x37C the row's record (SetGuideId)

private:
    CIFGGMainSlot(const CIFGGMainSlot&);            // not defined
    CIFGGMainSlot& operator=(const CIFGGMainSlot&); // not defined
};

C_ASSERT(offsetof(CIFGGMainSlot, m_dwGuideId)     == 0x36C);
C_ASSERT(offsetof(CIFGGMainSlot, m_bExpanded)     == 0x370);
C_ASSERT(offsetof(CIFGGMainSlot, m_pTitle)        == 0x374);
C_ASSERT(offsetof(CIFGGMainSlot, m_pExpandButton) == 0x378);
C_ASSERT(offsetof(CIFGGMainSlot, m_pRecord)       == 0x37C);
C_ASSERT(sizeof(CIFGGMainSlot) == 0x380);

// 0x00EEBEC0: the CIFGGMainSlot runtime-class record (defined in CIFGGMainSlot.cpp).
extern SGWndRuntimeClass g_CIFGGMainSlotRuntimeClass;
