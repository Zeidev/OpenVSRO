#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CIFStretchWnd.h"

// CIFPopup (RTTI .?AVCIFPopup@@): a CIFStretchWnd that keeps the mouse capture while it is open (it
// takes it when created and again whenever neither it nor a child holds it) and routes the input to
// its whole window tree. Own members +0x7C4..+0x7CB, sizeof 0x7CC (factory CreateObject 0x64C4F0
// allocates 1996 bytes). Runtime-class record 0xEE9658 (registered under CIFStretchWnd's 0xEECB94);
// base of CIFPopupListCtrl (record 0xEE96A0, sizeof 0x804).
//
// Primary vtable 0xD9DB2C (49 slots, CIFStretchWnd's layout); overrides:
//   0 0x64C430 GetClassMetadataAddress   1 0x64C4E0 GetClassMetadataValue   2 0x64C560 ~CIFPopup
//   3 0x64C3F0 GetSharedDispatchMetadata 10 0x64C450 OnCreate               12 0x64C490 UpdateChildrenAndOrder
//  17 0x64C460 DispatchInputTree
// Secondary (CTextBoard, 0xD9DAE4): only slot 0 0x64C4D0 (dtor thunk).
// Message map 0xD9DAD4: empty (OnListScrollMessage 0x64C6E0 is an entry of CIFPopupListCtrl's map).
class CIFPopup : public CIFStretchWnd
{
public:
    // --- CIFStretchWnd slot overrides ---
    // slot 0 (0x64C430): the CIFPopup runtime-class record (0xEE9658).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x64C4E0): the record's +0x0C dword (0xEE9664, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor (inlined; scalar deleting 0x64C560 frees through MemCacheFree).
    virtual ~CIFPopup();
    // slot 3 (0x64C3F0): the message map 0xD9DAD4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x64C450): take the mouse capture; AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x64C490): take the capture back when neither the popup nor a child holds it.
    virtual void UpdateChildrenAndOrder();
    // slot 17 (0x64C460): route the message through the whole window tree (CGWndBase's walker), not
    // re-entrantly; always handled.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x64C400: CIFStretchWnd(), not dispatching.
    CIFPopup();

    // 0x64C4F0: factory create entry of the runtime-class record: MemCacheAlloc(0x7CC) + ctor; NULL
    // when the allocation fails.
    static CIFPopup* CreateObject();
    // 0x64C3D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPopup* pObject);

    // 0x64C4C0: the window id (CGWnd::GetWindowId) of the window the popup reports to; looked up again
    // with CGWnd::GetWindowById when the popup reports (CIFPopupListCtrl::CommitSelection).
    void SetOwnerId(DWORD dwOwnerId) { m_dwOwnerId = dwOwnerId; }

    // 0x64C6E0 (message-map handler): scroll the list child (control 4) to the message's position
    // (lParam).
    int OnListScrollMessage(const MSG* pMsg, int nParam);

    enum { CONTROL_LIST = 4 };

public:
    DWORD         m_dwOwnerId;             // +0x7C4 window id of the opener (not initialised by the constructor)
    BOOL          m_bDispatching;          // +0x7C8 inside DispatchInputTree

private:
    CIFPopup(const CIFPopup&);            // not defined
    CIFPopup& operator=(const CIFPopup&); // not defined
};

C_ASSERT(sizeof(CIFPopup) == 0x7CC);
C_ASSERT(offsetof(CIFPopup, m_dwOwnerId)           == 0x7C4);
C_ASSERT(offsetof(CIFPopup, m_bDispatching)        == 0x7C8);

// 0x00EE9658: the CIFPopup runtime-class record (defined in CIFPopup.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFPopupRuntimeClass;

// 0x00D9DAD4: the CIFPopup message map (CIFPopup.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CIFPopupMessageMap;
