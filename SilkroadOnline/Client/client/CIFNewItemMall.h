#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LString, LWString
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CNIFWnd;
class CIFEdit;
class CIFRenderStatic;
class CSOItem;
class CMallItemData;
class CIFNewItemSlotPopupWnd;
class CIFNewItemMallShopSlot;

// CIFNewItemMall (RTTI .?AVCIFNewItemMall@@, IFNewItemMall.cpp): the new item mall window
// (resinfo\ifnewitemmall.txt sections "Create" and "MyInfo", interface window 167): the shop panel
// (CIFNewItemMallShopSlot 105: category tabs, item tiles, search), the item tile popup (100), the
// search edit (106), the character preview (CIFRenderStatic 123 over the area 111) wearing the
// picked avatar items, the event notice button (103, image from event\mall_notify.txt), the purchase
// / gift history windows (the .2dt windows 38 / 83) and the lump-buy of the selected items (a
// CIFNewItemMallMessageBox 122, then one buy request per item). Successor of CIFItemMall. sizeof
// 0x860 (the factory CreateObject 0x7D7D10 allocates 2144 bytes). Runtime-class record 0xEEC5E8
// (registered at 0xD72AF0, deleter 0x7D6CD0), base CIFMainFrame.
//
// Primary vtable 0xDCC08C (CIFMainFrame's 50 slots); overrides:
//   0 0x7D73C0 GetClassMetadataAddress   1 0x7D73E0 GetClassMetadataValue   2 0x7D73F0 ~CIFNewItemMall
//   3 0x7D6D70 GetSharedDispatchMetadata 5 0x7D7230 OnTimer               10 0x7D8EF0 OnCreate
//  12 0x7D6E40 UpdateChildrenAndOrder (empty)  15 0x7D6E50 OnPhaseLast (empty)  43 0x7D7020 CloseWindow
// Secondary (CTextBoard, 0xDCC044): only slot 0 0x7D73D0 (dtor thunk).
// Message map 0xDCBFF0: OnSearchKey 0x7D7650 (the keys), the buttons (purchase all 0x7D7080, purchase
// / gift history 0x7D7130 / 0x7D71B0, reset preview 0x7D8D30, search 0x7D7410, ...).
class CIFNewItemMall : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_SLOT_POPUP      = 100,
        CONTROL_EVENT_PANEL     = 101,
        CONTROL_EVENT_BUTTON    = 103,
        CONTROL_CATEGORY_HOST   = 104,
        CONTROL_SHOP_SLOT       = 105,
        CONTROL_SEARCH_EDIT     = 106,
        CONTROL_CAPTION_1       = 109,
        CONTROL_CAPTION_2       = 110,
        CONTROL_PREVIEW_AREA    = 111,
        CONTROL_PURCHASE_ALL    = 122,  // the lump-buy message box
        CONTROL_PREVIEW         = 123,
        CONTROL_PURCHASE_HISTORY_BUTTON = 131,
        CONTROL_RECEIVE_HISTORY_BUTTON  = 132,
        WINDOW_PURCHASE_HISTORY = 38,   // CNInterfaceResource ids of the .2dt windows
        WINDOW_RECEIVE_HISTORY  = 83,
        TIMER_PURCHASE_TIMEOUT  = 1,    // OnTimer
        TIMER_PURCHASE          = 150,  // stopped by EndPendingTransaction / ReleasePendingPurchase
        AVATAR_SLOT_COUNT       = 5,
    };

    typedef LList<DWORD>::Type           PreviewItemList;   // the ref item ids worn by the preview
    typedef LList<CMallItemData*>::Type  PurchaseList;

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7D73C0): the CIFNewItemMall runtime-class record (0xEEC5E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D73E0): the record's +0x0C dword (0xEEC5F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D7290 (scalar deleting 0x7D73F0 frees through MemCacheFree).
    virtual ~CIFNewItemMall();
    // slot 3 (0x7D6D70): the message map 0xDCBFF0.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x7D7230): timer 1, the purchase answer did not come: the logout notice, the interface
    // timer 11 (5 s) and the pending purchase ends.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7D8EF0): CIFMainFrame::OnCreate, the layout, the shop panel, the controls, the
    // preview, the event notice and the history windows. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7D6E40, an empty function): no per-frame update.
    virtual void UpdateChildrenAndOrder();
    // slot 15 (0x7D6E50, an empty function).
    virtual int OnPhaseLast();
    // slot 43 (0x7D7020): with a history window shown nothing happens (AL=0); else the pending
    // purchase history request is sent again, the purchase history window goes and, without a pending
    // purchase, the interface's pending actions are dropped and the window closes.
    virtual char CloseWindow();

public:
    // 0x7D7520
    CIFNewItemMall();

    // 0x7D7D10: factory create entry of the runtime-class record: MemCacheAlloc(0x860) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemMall* CreateObject();
    // 0x7D6CD0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemMall* pObject);

    // --- message-map handlers ---
    // 0x7D6EA0: the category host (104): the shop slot goes back to its start view.
    void OnCategoryHostClicked();
    // 0x7D7650 (the keys): Enter in the search edit searches; Escape leaves the edit, else closes the
    // window. 1 when handled.
    int  OnSearchKey(int nKey, int nParam2, int nParam3);

    // --- purchase ---
    // 0x7D6D80: take the purchase lock with dwPending; FALSE while another purchase holds it.
    BOOL TryLockPendingId(DWORD dwPending);
    // 0x7D6DA0: one bought item answered: while buying (from the basket or the lump-buy) the pending
    // count goes down, else to 0; timer 150 stops.
    void ReleasePendingPurchase();
    // 0x7D6DE0: nResult 1 (failed) / 2 (timed out) releases the purchase lock; timer 150 stops.
    void EndPendingTransaction(int nResult);
    // 0x7D7080: without a pending purchase or a shown history: the selected items in a new lump-buy
    // message box (centred, modal).
    void ShowPurchaseAllDialog();
    // 0x7D7D80: buy nCount items for llTotal: check the silk and the free inventory slots, take the
    // lock and send the buy request of the first selected item (the silk points typed in the lump-buy
    // box pay as much of it as they cover).
    void PurchaseItems(int nCount, __int64 llTotal);
    // 0x7D8140: the selected item nPackageId is done; with bContinue the next one is requested.
    char RemovePurchaseAndContinue(int nPackageId, char bContinue);
    // 0x7D8720: select pItem (a selected item of the same type is dropped first).
    void AddPurchaseItem(CMallItemData* pItem);
    // 0x7D8840
    void ClearPurchaseSelection();

    // --- history windows ---
    // 0x7D6EB0 / 0x7D6F50: load the purchase / gift history window (hidden, centred) or remove it
    // (without it, the history button is disabled).
    void SetPurchaseHistoryWindowEnabled(BYTE bEnable);
    void SetReceiveHistoryWindowEnabled(BYTE bEnable);
    // 0x7D7130 / 0x7D71B0: show the purchase / gift history window (the other one hides), refreshed;
    // modal.
    void ShowPurchaseHistory();
    void ShowReceiveHistory();
    // 0x7D6FF0: the shown history window hides; not modal any more.
    void CloseHistoryWindow();

    // --- preview / search ---
    // 0x7D6E60: the preview replaces the event notice.
    void ShowPreviewPanel();
    // 0x7D7410: the shop panel shows the items whose name holds the search edit's text.
    void SearchItems();
    // 0x7D88C0: the preview wears pItem (an item of the same type comes off first).
    void AddPreviewItem(CSOItem* pItem);
    // 0x7D8500: take the item dwRefItemId off the preview; with bRestoreOwn the player's own avatar
    // item of that type goes back on.
    void RemovePreviewItem(DWORD dwRefItemId, char bRestoreOwn);
    // 0x7D8BD0: the preview wears pPreviewItem, the selection takes pPurchase.
    void AddSelectedItem(CSOItem* pPreviewItem, CMallItemData* pPurchase);
    // 0x7D8480: nothing worn, the preview's models gone.
    void ClearPreviewItems();
    // 0x7D8BF0: the preview copies the player's model with its avatar items.
    void InitializeCharacterPreview();
    // 0x7D8D30: (not while modal) the preview back to the player's own avatar items, the selection
    // emptied.
    void ResetCharacterPreview();
    // 0x7D8D60: a new shop panel replaces the old one, keeping its selected category / sub-category.
    char RefreshPreview();
    // 0x7D76E0: read the event notice pszPath. TRUE when the notice is open (Mall_Open not 0, the
    // server time inside Mall_BeginTime .. Mall_EndTime) and the file was read to its end; the
    // notice button image (Mall_FrontImg) goes to m_strEventButtonImage.
    BOOL LoadMallConfiguration(const char* pszPath);

public:
    CNIFWnd*            m_pPurchaseHistoryWnd;  // +0x7BC window 38 (res_ui\silksearch.2dt)
    CNIFWnd*            m_pReceiveHistoryWnd;   // +0x7C0 window 83 (res_ui\silkrecievelist.2dt)
    CNIFWnd*            m_pOpenHistoryWnd;      // +0x7C4 the shown one of the two
    BYTE                m_bModalActive;         // +0x7C8 a history window or a dialog is shown
    BYTE                m_bBuyFromBasket;       // +0x7C9 the buy dialog came from the basket
    BYTE                m_bRefreshing;          // +0x7CA RefreshPreview runs
    BYTE                m_byPad7CB;             // +0x7CB
    CIFNewItemMallShopSlot* m_pShopSlot;        // +0x7CC control 105
    CIFWnd*             m_pActiveDialog;        // +0x7D0 the shown buy / item information dialog
    CIFNewItemSlotPopupWnd* m_pSlotPopup;       // +0x7D4 control 100
    CIFWnd*             m_pPurchaseAllDialog;   // +0x7D8 control 122, a CIFNewItemMallMessageBox
    DWORD               m_dwPendingPurchase;    // +0x7DC items whose buy answer is pending (the lock)
    __int64             m_llRemainingPoints;    // +0x7E0 silk points left for the next items
    BYTE                m_bPurchasing;          // +0x7E8
    BYTE                m_bShowEventNotice;     // +0x7E9 (only cleared)
    BYTE                m_abyPad7EA[2];         // +0x7EA
    LString             m_strEventButtonImage;  // +0x7EC Mall_FrontImg of mall_notify.txt
    DWORD               m_dwSelectedItemId;     // +0x808 (ctor 0)
    DWORD               m_dw80C;                // +0x80C (not accessed)
    PreviewItemList     m_listPreviewItems;     // +0x810
    PurchaseList        m_listPurchases;        // +0x81C the selection (lump-buy)
    LList<DWORD>::Type  m_list828;              // +0x828 (only constructed / destroyed)
    CIFEdit*            m_pSearchEdit;          // +0x834 control 106
    CIFWnd*             m_pPreviewArea;         // +0x838 control 111
    CIFWnd*             m_pEventButton;         // +0x83C control 103
    DWORD               m_dw840;                // +0x840 (not accessed)
    DWORD               m_dw844;                // +0x844 (not accessed)
    CIFWnd*             m_pEventPanel;          // +0x848 control 101
    CIFWnd*             m_pCategoryHost;        // +0x84C control 104 (its id: the default category)
    CIFRenderStatic*    m_pPreview;             // +0x850 control 123
    int                 m_nPreviewCharIndex;    // +0x854 the player model in m_pPreview
    int                 m_nPreviewRightIndex;   // +0x858 the attached model at x +4.5 (-1: none)
    int                 m_nPreviewLeftIndex;    // +0x85C the attached model at x -5.5 (-1: none)

private:
    CIFNewItemMall(const CIFNewItemMall&);            // not defined
    CIFNewItemMall& operator=(const CIFNewItemMall&); // not defined
};

C_ASSERT(sizeof(CIFNewItemMall) == 0x860);
C_ASSERT(offsetof(CIFNewItemMall, m_pPurchaseHistoryWnd) == 0x7BC);
C_ASSERT(offsetof(CIFNewItemMall, m_pOpenHistoryWnd)     == 0x7C4);
C_ASSERT(offsetof(CIFNewItemMall, m_bModalActive)        == 0x7C8);
C_ASSERT(offsetof(CIFNewItemMall, m_bBuyFromBasket)      == 0x7C9);
C_ASSERT(offsetof(CIFNewItemMall, m_bRefreshing)         == 0x7CA);
C_ASSERT(offsetof(CIFNewItemMall, m_pShopSlot)           == 0x7CC);
C_ASSERT(offsetof(CIFNewItemMall, m_pActiveDialog)       == 0x7D0);
C_ASSERT(offsetof(CIFNewItemMall, m_pSlotPopup)          == 0x7D4);
C_ASSERT(offsetof(CIFNewItemMall, m_pPurchaseAllDialog)  == 0x7D8);
C_ASSERT(offsetof(CIFNewItemMall, m_dwPendingPurchase)   == 0x7DC);
C_ASSERT(offsetof(CIFNewItemMall, m_llRemainingPoints)   == 0x7E0);
C_ASSERT(offsetof(CIFNewItemMall, m_bPurchasing)         == 0x7E8);
C_ASSERT(offsetof(CIFNewItemMall, m_strEventButtonImage) == 0x7EC);
C_ASSERT(offsetof(CIFNewItemMall, m_dwSelectedItemId)    == 0x808);
C_ASSERT(offsetof(CIFNewItemMall, m_listPreviewItems)    == 0x810);
C_ASSERT(offsetof(CIFNewItemMall, m_listPurchases)       == 0x81C);
C_ASSERT(offsetof(CIFNewItemMall, m_list828)             == 0x828);
C_ASSERT(offsetof(CIFNewItemMall, m_pSearchEdit)         == 0x834);
C_ASSERT(offsetof(CIFNewItemMall, m_pEventButton)        == 0x83C);
C_ASSERT(offsetof(CIFNewItemMall, m_pEventPanel)         == 0x848);
C_ASSERT(offsetof(CIFNewItemMall, m_pCategoryHost)       == 0x84C);
C_ASSERT(offsetof(CIFNewItemMall, m_pPreview)            == 0x850);
C_ASSERT(offsetof(CIFNewItemMall, m_nPreviewLeftIndex)   == 0x85C);

// 0x00EEC5E8: the CIFNewItemMall runtime-class record (defined in CIFNewItemMall.cpp).
extern SGWndRuntimeClass g_CIFNewItemMallRuntimeClass;
