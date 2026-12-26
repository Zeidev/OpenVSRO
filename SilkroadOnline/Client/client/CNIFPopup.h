#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CNIFStretchWnd.h"

// CNIFPopup (RTTI .?AVCNIFPopup@@): the sriflib twin of CIFPopup: a CNIFStretchWnd that keeps the mouse
// capture while it is open and routes the input to its whole window tree. Own members +0x7A0..+0x7A7,
// sizeof 0x7A8 (factory CreateObject 0x49BCC0 allocates 1960 bytes). Runtime-class record 0x115E2E0
// (registered under CNIFStretchWnd's 0x115E2A0); base of the class of record 0x115E2C0 (sizeof 0x7E0).
//
// Primary vtable 0xE197EC (50 slots, CNIFStretchWnd's layout); overrides:
//   0 0x49BCA0 GetClassMetadataAddress   1 0x49BCB0 GetClassMetadataValue   2 0x49BDB0 ~CNIFPopup
//   3 0x49BD70 GetSharedDispatchMetadata 10 0x49BDD0 OnCreate               12 0x49BE10 UpdateChildrenAndOrder
//  17 0x49BDE0 DispatchInputTree
// Secondary (CNIFTextBoard, 0xE198BC): only slot 0 0x49BE50 (dtor thunk).
class CNIFPopup : public CNIFStretchWnd
{
public:
    // --- CNIFStretchWnd slot overrides ---
    // slot 0 (0x49BCA0): the CNIFPopup runtime-class record (0x115E2E0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x49BCB0): the record's +0x0C dword (0x115E2EC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor (inlined; scalar deleting 0x49BDB0 frees through MemCacheFree).
    virtual ~CNIFPopup();
    // slot 3 (0x49BD70): the message map 0xE15EC0.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x49BDD0): take the mouse capture; AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x49BE10): take the capture back when neither the popup nor a child holds it.
    virtual void UpdateChildrenAndOrder();
    // slot 17 (0x49BDE0): route the message through the whole window tree (CGWndBase's walker), not
    // re-entrantly; always handled.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // Inlined into CreateObject: CNIFStretchWnd() (0x498E20), not dispatching.
    CNIFPopup();

    // 0x49BCC0: factory create entry of the runtime-class record: MemCacheAlloc(0x7A8) + ctor; NULL
    // when the allocation fails.
    static CNIFPopup* CreateObject();
    // 0x49BD50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFPopup* pObject);

    // 0x49BE40 (no callers): the window id of the opener (CNIFComboBox::OpenDropDown stores
    // GetWindowId(); CNIFPopupListCtrl reads it back through CGWnd::GetWindowById).
    void SetPopupOwner(DWORD dwOwnerId) { m_dwOwnerId = dwOwnerId; }

public:
    DWORD  m_dwOwnerId;       // +0x7A0 the opener's window id (not initialised by the constructor)
    BOOL   m_bDispatching;    // +0x7A4 inside DispatchInputTree

private:
    CNIFPopup(const CNIFPopup&);            // not defined
    CNIFPopup& operator=(const CNIFPopup&); // not defined
};

C_ASSERT(sizeof(CNIFPopup) == 0x7A8);
C_ASSERT(offsetof(CNIFPopup, m_dwOwnerId)    == 0x7A0);
C_ASSERT(offsetof(CNIFPopup, m_bDispatching) == 0x7A4);

// 0x0115E2E0: the CNIFPopup runtime-class record (defined in CNIFPopup.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFPopupRuntimeClass;

// 0x00E15EC0: the CNIFPopup message map (CNIFPopup.cpp), the base map of its derived classes' maps.
extern SMsgMap g_CNIFPopupMessageMap;
