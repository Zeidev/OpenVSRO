#pragma once

#include <stddef.h>           // offsetof
#include "CNIFMainFrame.h"

class CNIFAlchemyWnd;
class CSOItem;

struct SGWndRuntimeClass;

// CNIFEnchantWnd (RTTI .?AVCNIFEnchantWnd@@, sriflib; source NIFEnchantWnd.cpp): the alchemy window
// (NIF interface res_ui\nifenchantwnd.2dt, CGInterface::ToggleEnchantWnd): the alchemy tab page
// (control 5) and the socket page (CNIFSocketWnd, control 72) under the tabs 3 / 4; it also reports
// the reinforcement results in the system message window. sizeof 0x7A4 (factory CreateObject
// 0x5920D0 allocates 1956 bytes). Runtime-class record 0xEE82D4 (registered at 0xD66E90), base
// CNIFMainFrame.
//
// Primary vtable 0xD8ED7C (CNIFMainFrame's layout); overrides:
//   0 0x5914B0 GetClassMetadataAddress   1 0x5920C0 GetClassMetadataValue
//   2 0x592140 ~CNIFEnchantWnd           3 0x591480 GetSharedDispatchMetadata
//  43 0x5942A0 CloseWindow
// Secondary (CNIFTextBoard, 0xD8ED34): 0 dtor thunk.
// Message map 0xD8ECDC (stored by its dynamic initializer 0xD66EA0..): OnBindControls (0x592540),
// OnAlchemyTab (0x5942F0), OnSocketTab (0x59E2D0).
class CNIFEnchantWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5914B0): the CNIFEnchantWnd runtime-class record (0xEE82D4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5920C0): the record's +0x0C dword (0xEE82E0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5914C0 (scalar deleting 0x592140 frees through MemCacheFree).
    virtual ~CNIFEnchantWnd();
    // slot 3 (0x591480): the message map 0xD8ECDC.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x5942A0): the socket page stops its operation (a pending operation 3 is reset
    // first) and resets; the interface closes the window (ToggleEnchantWnd(0)). 1.
    virtual char CloseWindow();

public:
    // 0x591490
    CNIFEnchantWnd();

    // 0x5920D0: factory create entry of the runtime-class record: MemCacheAlloc(0x7A4) + ctor; NULL
    // when the allocation fails.
    static CNIFEnchantWnd* CreateObject();
    // 0x5913D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFEnchantWnd* pObject);

    // --- message-map handler ---
    // 0x592540: at (50, screen height - 609); the alchemy page shown, the socket page hidden, the
    // caption and the tab tooltips; the inventory opens. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5942F0: the alchemy tab: the socket page stops (a running insert is cancelled), resets and
    // hides; the alchemy page shows; the caption "UIIT_CTL_WK_ALCHEMY".
    void OnAlchemyTab();
    // 0x59E2D0: the socket tab (unless it already shows): the alchemy page stops its operation, hides
    // and closes its message box; the socket page shows, empty; the caption "UIIT_CTL_SOCKET_TAP_TITLE".
    void OnSocketTab();

    // 0x592650 (the reinforcement result packets 0x8729E0 / 0x872CD0): report the result of the item
    // in inventory slot bySlot: byFlags 0x10 success (unless s_bQuietSuccess), 0x20 failure (bit 0:
    // the plus level went down from nPrevOptLevel, bit 1: the durability went down from
    // nPrevDurability; neither: plain failure), 0x40 the item broke.
    static void ShowReinforceResult(BYTE bySlot, BYTE byFlags, int nPrevDurability, int nPrevOptLevel);
    // 0x594F40 (the alchemy result 0x872CD0, after ShowReinforceResult): the stat and magic-option
    // changes of pNewItem against CNIFAlchemyWnd::s_reinforceItem as system messages: the attribute
    // the ingredient named (s_strReinforceParam) as changed / appended, the others as assimilated.
    // Only while s_bQuietSuccess is set.
    static void ShowItemStatChangeMessages(CSOItem* pNewItem);

    // 0x00EE82D0: no success message (no writer in the dumps).
    static BYTE s_bQuietSuccess;

    enum
    {
        RESULT_OPTLEVEL_DOWN  = 0x01,
        RESULT_DURABILITY_DOWN = 0x02,
        RESULT_LOSS_MASK      = 0x0F,
        RESULT_SUCCESS        = 0x10,
        RESULT_FAIL           = 0x20,
        RESULT_BREAKDOWN      = 0x40,
    };

private:
    enum
    {
        CONTROL_TAB_PAGE    = 5,
        CONTROL_SOCKET_PAGE = 72,
        CONTROL_SOCKET_TAB  = 3,
        CONTROL_ALCHEMY_TAB = 4,
    };

public:
    CNIFAlchemyWnd* m_pTabWnd;      // +0x798 control 5, the alchemy tab page (0x5914E0 inline getter)
    CNIFWnd*    m_pSocketWnd;       // +0x79C control 72, CNIFSocketWnd
    BYTE        m_by7A0;            // +0x7A0 1: the socket page shows (OnSocketTab; OnBindControls 0)
    BYTE        m_abyPad7A1[3];

private:
    CNIFEnchantWnd(const CNIFEnchantWnd&);            // not defined
    CNIFEnchantWnd& operator=(const CNIFEnchantWnd&); // not defined
};

C_ASSERT(sizeof(CNIFEnchantWnd) == 0x7A4);
C_ASSERT(offsetof(CNIFEnchantWnd, m_pTabWnd)    == 0x798);
C_ASSERT(offsetof(CNIFEnchantWnd, m_pSocketWnd) == 0x79C);
C_ASSERT(offsetof(CNIFEnchantWnd, m_by7A0)      == 0x7A0);

// 0x00EE82D4: the CNIFEnchantWnd runtime-class record (defined in CNIFEnchantWnd.cpp).
extern SGWndRuntimeClass g_CNIFEnchantWndRuntimeClass;
