#pragma once

#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

struct SGWndRuntimeClass;
class CNIFFreeBattlePvpSlot;

// CNIFFreeBattlePvp (RTTI .?AVCNIFFreeBattlePvp@@, sriflib): the free-PVP window (NIF interface 187,
// res_ui\frpvp.2dt, CGInterface::GetFrPvpWnd): the cape choice row (CNIFFreeBattlePvpSlot, control
// 2; CICPlayer sets its five cape buttons) shown or hidden by the toggle button (control 8), over a
// drag area (control 5). sizeof 0x358 (factory CreateObject 0x5A4E80 allocates 856 bytes).
// Runtime-class record 0xEE8610 (registered at 0xD67520), base CNIFWnd.
//
// Primary vtable 0xD9133C (CNIFWnd's layout); overrides:
//   0 0x5A4D70 GetClassMetadataAddress   1 0x5A4E70 GetClassMetadataValue
//   2 0x5A4EF0 ~CNIFFreeBattlePvp        3 0x5A4D30 GetSharedDispatchMetadata
//  10 0x5A4DA0 OnCreate                 23 0x5A4DB0 SetVisible (thunk to CNIFWnd's)
//  43 0x5A4DC0 CloseWindow
// Secondary (CNIFTextBoard): 0 0x5A4E60 dtor thunk.
// Message map 0xD912E4 (stored by its dynamic initializer 0xD67530..): OnBindControls (0x5A4DE0),
// OnToggleClicked (0x5A4F10).
class CNIFFreeBattlePvp : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5A4D70): the CNIFFreeBattlePvp runtime-class record (0xEE8610).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5A4E70): the record's +0x0C dword (0xEE861C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5A4D80 (scalar deleting 0x5A4EF0 frees through MemCacheFree).
    virtual ~CNIFFreeBattlePvp();
    // slot 3 (0x5A4D30): the message map 0xD912E4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5A4DA0): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);
    // slot 43 (0x5A4DC0): hide; the interface forgets the window (ToggleFrPvpWnd(0)). 1.
    virtual char CloseWindow();

public:
    // 0x5A4D40
    CNIFFreeBattlePvp();

    // 0x5A4E80: factory create entry of the runtime-class record: MemCacheAlloc(0x358) + ctor; NULL
    // when the allocation fails.
    static CNIFFreeBattlePvp* CreateObject();
    // 0x5A4D10: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFFreeBattlePvp* pObject);

    // --- message-map handlers ---
    // 0x5A4DE0: bind the cape row and the toggle button, create the drag area over the window. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5A4F10: show / hide the cape row; the toggle button shows the other picture.
    void OnToggleClicked();

    // 0x5A4E50 (inlined): the cape row.
    CNIFFreeBattlePvpSlot* GetCapeButtons() const { return m_pCapeButtons; }

private:
    enum
    {
        CONTROL_CAPE_ROW  = 2,
        CONTROL_DRAG_AREA = 5,
        CONTROL_TOGGLE    = 8,
    };

public:
    CNIFFreeBattlePvpSlot* m_pCapeButtons;   // +0x348 control 2 (ctor NULL)
    CNIFWnd*    m_pDragArea;                 // +0x34C the CNIFDragableArea over the window (control 5)
    CNIFWnd*    m_pToggleButton;             // +0x350 control 8
    BYTE        m_bCapeRowHidden;            // +0x354 the next toggle shows the row (ctor 0)
    BYTE        m_abyPad355[3];

private:
    CNIFFreeBattlePvp(const CNIFFreeBattlePvp&);            // not defined
    CNIFFreeBattlePvp& operator=(const CNIFFreeBattlePvp&); // not defined
};

C_ASSERT(sizeof(CNIFFreeBattlePvp) == 0x358);
C_ASSERT(offsetof(CNIFFreeBattlePvp, m_pCapeButtons)   == 0x348);
C_ASSERT(offsetof(CNIFFreeBattlePvp, m_pToggleButton)  == 0x350);
C_ASSERT(offsetof(CNIFFreeBattlePvp, m_bCapeRowHidden) == 0x354);

// 0x00EE8610: the CNIFFreeBattlePvp runtime-class record (defined in CNIFFreeBattlePvp.cpp).
extern SGWndRuntimeClass g_CNIFFreeBattlePvpRuntimeClass;
