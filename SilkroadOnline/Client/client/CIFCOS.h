#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"
#include "CIFCOSInfo.h"       // GetInfoWnd converts to CIFWnd* in the packet handlers

class CIFSelectableArea;
class CIFCOSInventory;

// CIFCOS (RTTI .?AVCIFCOS@@): the COS (pet) window (layout resinfo\ifcos.txt, interface window 120):
// three tabs (100 basic info, 101 inventory, 102 technology / setup) above the page of the selected
// tab, each page a child window created from its own layout section (COSInfoWnd 121, COSInventoryWnd
// 122, COSSetupWnd 123). The title is the COS's name. sizeof 0x7DC (the factory CreateObject 0x79F910
// allocates 2012 bytes). Runtime-class record 0xEEC048 (registered at 0xD711D0, deleter 0x79F780),
// base CIFMainFrame.
//
// Primary vtable 0xDBA0CC (CIFMainFrame's 50 slots); overrides:
//   0 0x79F800 GetClassMetadataAddress   1 0x79F900 GetClassMetadataValue   2 0x79F980 ~CIFCOS
//   3 0x79F7B0 GetSharedDispatchMetadata 10 0x79F9A0 OnCreate             43 0x79F830 CloseWindow
// Secondary (CTextBoard): only slot 0 0x79F8F0 (dtor thunk).
// Message map 0xDBA074 (entries 0xEBE390, filled by the dynamic initializer 0xD711E0): OnTabClicked
// (0x79FF10) for the tabs 100, 101 and 102.
class CIFCOS : public CIFMainFrame
{
public:
    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x79F800): the CIFCOS runtime-class record (0xEEC048).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x79F900): the record's +0x0C dword (0xEEC054, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x79F810 (scalar deleting 0x79F980 frees through MemCacheFree).
    virtual ~CIFCOS();
    // slot 3 (0x79F7B0): the message map 0xDBA074.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x79F9A0): CIFMainFrame's, the layout and the three tabs (none selected, no pages); AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x79F830): the interface closes the COS window; 0.
    virtual char CloseWindow();

public:
    // 0x79F7C0
    CIFCOS();

    // 0x79F910: factory create entry of the runtime-class record: MemCacheAlloc(0x7DC) + ctor; NULL
    // when the allocation fails.
    static CIFCOS* CreateObject();
    // 0x79F780: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCOS* pObject);

    // 0x79F870 / 0x79F890: the inventory / setup page exists and is shown.
    BYTE IsInventoryWindowVisible() const;
    BYTE IsSetupWindowVisible() const;
    // 0x79F8B0 / 0x79F8C0 / 0x79F8D0 (inlined): the pages (NULL while not created).
    CIFCOSInfo*      GetInfoWnd() const      { return m_pInfoWnd; }
    CIFCOSInventory* GetInventoryWnd() const { return m_pInventoryWnd; }
    CIFWnd*          GetSetupWnd() const     { return m_pSetupWnd; }
    // 0x79F8E0 (inlined): the COS shown, into *pdwOut.
    DWORD* GetCosId(DWORD* pdwOut) const     { *pdwOut = m_dwCosId; return pdwOut; }

    // 0x79FC20: show the info page (created on first use; set to the COS unless it already shows it)
    // or hide it.
    void ShowInfoWindow(BYTE bShow);
    // 0x79FCD0: create the inventory page for the COS, or destroy it.
    void ShowInventoryWindow(BYTE bShow);
    // 0x79FD80: show the setup page (created on first use) set to the COS, or hide it.
    void ShowSetupWindow(BYTE bShow);
    // 0x79FE10: leave the current tab's page and show tab nTab's (a disabled tab falls back to tab 0).
    void SelectTab(BYTE nTab);
    // 0x79FF50 (CGInterface::ToggleCOSWnd): show the COS dwCosId: the title, the tabs its type allows,
    // and tab nTab (TAB_NONE: the current one).
    void SetCosId(DWORD dwCosId, BYTE nTab);

    // --- message-map handler ---
    // 0x79FF10 (tabs 100..102): select the clicked tab.
    void OnTabClicked();

    enum
    {
        TAB_INFO      = 0,
        TAB_INVENTORY = 1,
        TAB_SETUP     = 2,
        TAB_COUNT     = 3,
        TAB_NONE      = 3
    };
    enum
    {
        CONTROL_TAB       = 100,   // 100 .. 102
        CONTROL_INFO      = 121,
        CONTROL_INVENTORY = 122,
        CONTROL_SETUP     = 123
    };

public:
    DWORD               m_dwCosId;               // +0x7BC SetCosId
    BYTE                m_byCurrentTab;          // +0x7C0 (TAB_NONE)
    BYTE                abyReserved7C1[3];
    CIFSelectableArea*  m_apTabs[TAB_COUNT];     // +0x7C4 controls 100..102
    CIFCOSInfo*         m_pInfoWnd;              // +0x7D0 control 121
    CIFCOSInventory*    m_pInventoryWnd;         // +0x7D4 control 122
    CIFWnd*             m_pSetupWnd;             // +0x7D8 control 123 (CIFCOSSetup)

private:
    CIFCOS(const CIFCOS&);            // not defined
    CIFCOS& operator=(const CIFCOS&); // not defined
};

C_ASSERT(sizeof(CIFCOS) == 0x7DC);
C_ASSERT(offsetof(CIFCOS, m_dwCosId)       == 0x7BC);
C_ASSERT(offsetof(CIFCOS, m_byCurrentTab)  == 0x7C0);
C_ASSERT(offsetof(CIFCOS, m_apTabs)        == 0x7C4);
C_ASSERT(offsetof(CIFCOS, m_pInfoWnd)      == 0x7D0);
C_ASSERT(offsetof(CIFCOS, m_pInventoryWnd) == 0x7D4);
C_ASSERT(offsetof(CIFCOS, m_pSetupWnd)     == 0x7D8);

// 0x00EEC048: the CIFCOS runtime-class record (defined in CIFCOS.cpp).
extern SGWndRuntimeClass g_CIFCOSRuntimeClass;
