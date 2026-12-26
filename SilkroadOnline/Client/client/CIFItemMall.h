#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList
#include "CIFMainFrame.h"
#include "CCObjCharacter.h"

struct SGWndRuntimeClass;
class CIFSelectableArea;
class CIFMessageBox;
class CSOItem;
class CMallItemData;

// CIFItemMall (RTTI .?AVCIFItemMall@@, IFItemMall.cpp): the item mall (silk mall) window
// (resinfo\ifitemmall.txt, interface window 50): eight category tabs (consumption, avatar, pet,
// premium, alchemy, hot, package, choice list) each with its shop window (CIFItemMallShop), the
// featured page (51), the event notice (CIFMallEventPopup, 200), the silk buy / receive lists
// (59 / 60), a character preview wearing the picked avatar items (drawn in child 9) and the basket:
// the queued packages are confirmed in a lump-buy message box and bought one request at a time.
// sizeof 0x9F0 (the factory CreateObject 0x7BE180 allocates 2544 bytes). Runtime-class record
// 0xEEC2E8 (registered at 0xD71F80, deleter 0x7BD010), base CIFMainFrame.
//
// Primary vtable 0xDC899C (CIFMainFrame's 50 slots); overrides:
//   0 0x7BDEE0 GetClassMetadataAddress   1 0x7BDF00 GetClassMetadataValue   2 0x7BDFD0 ~CIFItemMall
//   3 0x7BD0A0 GetSharedDispatchMetadata 4 0x7BD0B0 ReturnMinusOneForArgument 5 0x7BD940 OnTimer
//  10 0x7C09E0 OnCreate                 12 0x7BD0F0 UpdateChildrenAndOrder  15 0x7BFF70 OnPhaseLast
//  43 0x7BD530 CloseWindow
// Secondary (CTextBoard, 0xDC8954): only slot 0 0x7BDEF0 (dtor thunk).
// Message map 0xDC88E4 (entries 0xEBF508, handlers filled by the dynamic initializer 0xD71FB0):
//   message 0x809 -> OnMessage809 (0x7BD650), click on 201 (every tab / tab icon, see slot 4) ->
//   OnCategoryClicked (0x7BD5B0), 3 -> ShowFeaturedCategory (0x7BD600), 8 -> OnExitClicked (0x7BD620),
//   5 -> ResetCharacterPreview (0x7C09C0), 4 -> ShowBasketConfirmList (0x7BF7C0), 6 -> OnSilkBuyClicked
//   (0x7BD630), 7 -> OnSilkReceiveClicked (0x7BD640), command 0x8074 -> OnConfirmationResult (0x7C0490).
class CIFItemMall : public CIFMainFrame
{
public:
    enum
    {
        CATEGORY_COUNT          = 8,    // the tabs 0..7, one shop window each
        CATEGORY_HOT            = 5,
        CATEGORY_CHOICE_LIST    = 7,
        CATEGORY_FEATURED       = 9,    // SelectCategory: the featured page
        CATEGORY_SILK_BUY       = 10,   //                 the silk buy list
        CATEGORY_SILK_RECEIVE   = 11,   //                 the silk receive list
        CATEGORY_EVENT          = 12,   //                 the event notice
        CONTROL_HOME            = 3,    // the buttons
        CONTROL_BASKET          = 4,
        CONTROL_RESET_PREVIEW   = 5,
        CONTROL_SILK_BUY        = 6,
        CONTROL_SILK_RECEIVE    = 7,
        CONTROL_EXIT            = 8,
        CONTROL_PREVIEW         = 9,    // the character preview area
        CONTROL_FEATURED        = 51,
        CONTROL_SILK_BUY_LIST   = 59,
        CONTROL_SILK_RECEIVE_LIST = 60,
        CONTROL_TRUNK           = 102,
        CONTROL_EVENT_POPUP     = 200,
        CONTROL_TAB_BASE        = 201,  // the tabs 201..208, their icons 301..308
        CONTROL_TAB_ICON_BASE   = 301,
        BUTTON_COUNT            = 6,    // controls 3..8
        TIMER_PURCHASE          = 1,    // the purchase answer timeout
        AVATAR_SLOT_COUNT       = 5,
    };
    typedef LList<CSOItem*>::Type        PreviewItemList;
    typedef LList<CMallItemData*>::Type  PurchaseList;

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7BDEE0): the CIFItemMall runtime-class record (0xEEC2E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7BDF00): the record's +0x0C dword (0xEEC2F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7BDDF0 (scalar deleting 0x7BDFD0 frees through MemCacheFree).
    virtual ~CIFItemMall();
    // slot 3 (0x7BD0A0): the message map 0xDC88E4.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x7BD0B0): a tab (201..208) or a tab icon (301..308) answers as control 201; -1 else.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x7BD940): timer 1, the purchase answer did not come: the logout notice, the interface
    // timer 11 (5 s) and the pending purchase ends.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7C09E0): CIFMainFrame::OnCreate, the layout, the tabs, the preview, the event notice,
    // the confirmation box and the stock request of the item mall shop group. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7BD0F0): CIFWnd's update, then the preview model's frame.
    virtual void UpdateChildrenAndOrder();
    // slot 15 (0x7BFF70): draw the preview character into child 9.
    virtual int OnPhaseLast();
    // slot 43 (0x7BD530): a shown confirmation box is rebuilt instead (AL=1); else a pending silk list
    // request is refreshed and, without a pending purchase, the interface's pending actions are dropped
    // and the window closes (AL=0 with a pending purchase).
    virtual char CloseWindow();

public:
    // 0x7BE070
    CIFItemMall();

    // 0x7BE180: factory create entry of the runtime-class record: MemCacheAlloc(0x9F0) + ctor; NULL
    // when the allocation fails.
    static CIFItemMall* CreateObject();
    // 0x7BD010: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMall* pObject);

    // --- message-map handlers ---
    // 0x7BD650 (message 0x809): handled, nothing to do.
    int  OnMessage809(int wParam, int lParam);
    // 0x7BD5B0 (control 201): the category of the clicked tab or tab icon.
    void OnCategoryClicked();
    // 0x7BD600 (control 3): the event notice when mall_notify.txt opened it, else the featured page.
    void ShowFeaturedCategory();
    // 0x7BD620 (control 8): close (virtual slot 43).
    char OnExitClicked();
    // 0x7C09C0 (control 5): the preview back to the player's own avatar items, the basket emptied.
    void ResetCharacterPreview();
    // 0x7BF7C0 (control 4): the basket in a lump-buy confirmation box (store message 21): one row per
    // queued package with its name and silk price, the total, the silk-point edit up to the total.
    void ShowBasketConfirmList();
    // 0x7BD630 / 0x7BD640 (controls 6 / 7)
    void OnSilkBuyClicked();
    void OnSilkReceiveClicked();
    // 0x7C0490 (command 0x8074 of the confirmation box): the lump-buy box answered yes (1) starts the
    // purchase; the box is rebuilt. 1 for any other box.
    int  OnConfirmationResult(int wParam, int lParam);

    // --- categories ---
    // 0x7BD110: without a pending purchase: show the page of nCategory (CATEGORY_*, or a tab 0..7 with
    // the silk receive list) and hide the others, select its tab.
    void SelectCategory(BYTE nCategory);
    // 0x7BD360: the shop window of the shop group dwShopId (NULL: none of the eight); 0 = the current
    // category's window.
    CIFWnd* FindCategoryWindow(DWORD dwShopId);
    // 0x7BD330 / 0x7BD340 / 0x7BD350: the children 102 (the trunk), 59, 60.
    CIFWnd* GetTrunk();
    CIFWnd* GetSilkBuyList();
    CIFWnd* GetSilkReceiveList();

    // --- purchase ---
    // 0x7BD3E0: a new (hidden) confirmation box replaces the old one, centred, notifying this window.
    void CreateConfirmationWindow();
    // 0x7BD480: take the purchase lock with dwPending; FALSE while another purchase holds it.
    BOOL TryLockPendingId(DWORD dwPending);
    // 0x7BD4F0: nResult 1 (failed) / 2 (timed out) releases the purchase lock; timer 1 stops.
    void EndPendingTransaction(int nResult);
    // 0x7BFBD0: check the silk and the free inventory slots for the confirmed basket, take the lock and
    // send the buy request of the first queued package.
    void BeginPurchase();
    // 0x7C04E0: the queued package nPackageId is done; with bContinue the next one is requested.
    void RemovePurchaseAndContinue(int nPackageId, char bContinue);
    // 0x7C0680: queue pItem (a queued package of the same item type is dropped first).
    void AddPurchaseItem(CMallItemData* pItem);
    // 0x7C0410
    void ClearPurchaseQueue();

    // --- preview ---
    // 0x7C07A0: the preview wears pPreviewItem, the basket takes pPurchase.
    void AddSelectedItem(CSOItem* pPreviewItem, CMallItemData* pPurchase);
    // 0x7BFA90: an item of the same type comes off first; the model wears pItem and replays its idle.
    void AddPreviewItem(CSOItem* pItem);
    // 0x7C07C0: take pItem's item off the preview; with bRestoreOwn the player's own avatar item of
    // that type goes back on.
    void RemovePreviewItem(CSOItem* pItem, char bRestoreOwn);
    // 0x7C0370
    void ClearPreviewItems();
    // 0x7C08E0: the preview copies the player's model with its avatar items.
    void InitializeCharacterPreview();

    // 0x7BE6A0: read the event notice pszPath into the event popup. TRUE when the notice is open
    // (Mall_Open not 0) and the file was read to its end.
    BOOL LoadMallNotify(const char* pszPath);

public:
    BYTE                m_byCategory;               // +0x7BC CATEGORY_* / tab of SelectCategory
    BYTE                m_abyPad7BD[3];             // +0x7BD
    CIFSelectableArea** m_ppCategoryTabs;           // +0x7C0 operator new(0x20): the 8 tabs (201..208)
    CIFSelectableArea** m_ppCategoryIcons;          // +0x7C4 operator new(0x20): their icons (301..308)
    CIFWnd*             m_pPreviewArea;             // +0x7C8 control 9
    CIFWnd*             m_apButtons[BUTTON_COUNT];  // +0x7CC controls 3..8 (not zeroed by the ctor)
    CIFWnd*             m_pFeaturedPage;            // +0x7E4 control 51
    CIFWnd*             m_pEventPopup;              // +0x7E8 control 200, a CIFMallEventPopup
    CIFWnd*             m_apShopWindows[CATEGORY_COUNT];    // +0x7EC CIFItemMallShop: controls 53, 55,
                                                    //        56, 61, 62, 52, 57, 58
    CIFWnd*             m_pSilkBuyList;             // +0x80C control 59, a CIFSilkBuyList
    CIFWnd*             m_pSilkReceiveList;         // +0x810 control 60, a CIFSilkRecieveList
    CIFMessageBox*      m_pConfirmBox;              // +0x814 the lump-buy confirmation (not zeroed by
                                                    //        the ctor)
    BYTE                m_bConfirmBoxShown;         // +0x818
    BYTE                m_abyPad819[3];             // +0x819
    DWORD               m_dwPendingPurchase;        // +0x81C the purchase lock (TryLockPendingId)
    CCObjCharacter      m_previewChar;              // +0x820 the preview model (no owner)
    PreviewItemList     m_listPreviewItems;         // +0x9C4 the items the preview wears
    PurchaseList        m_listPurchases;            // +0x9D0 the basket
    DWORD               m_dw9DC;                    // +0x9DC (alignment)
    __int64             m_llRemainingPoints;        // +0x9E0 the silk points left for the next requests
    BYTE                m_bPurchasing;              // +0x9E8
    BYTE                m_bShowEventFirst;          // +0x9E9 the event notice is the start page

private:
    CIFItemMall(const CIFItemMall&);            // not defined
    CIFItemMall& operator=(const CIFItemMall&); // not defined
};

C_ASSERT(sizeof(CIFItemMall) == 0x9F0);
C_ASSERT(offsetof(CIFItemMall, m_byCategory)        == 0x7BC);
C_ASSERT(offsetof(CIFItemMall, m_ppCategoryTabs)    == 0x7C0);
C_ASSERT(offsetof(CIFItemMall, m_pPreviewArea)      == 0x7C8);
C_ASSERT(offsetof(CIFItemMall, m_apButtons)         == 0x7CC);
C_ASSERT(offsetof(CIFItemMall, m_pFeaturedPage)     == 0x7E4);
C_ASSERT(offsetof(CIFItemMall, m_pEventPopup)       == 0x7E8);
C_ASSERT(offsetof(CIFItemMall, m_apShopWindows)     == 0x7EC);
C_ASSERT(offsetof(CIFItemMall, m_pSilkBuyList)      == 0x80C);
C_ASSERT(offsetof(CIFItemMall, m_pConfirmBox)       == 0x814);
C_ASSERT(offsetof(CIFItemMall, m_bConfirmBoxShown)  == 0x818);
C_ASSERT(offsetof(CIFItemMall, m_dwPendingPurchase) == 0x81C);
C_ASSERT(offsetof(CIFItemMall, m_previewChar)       == 0x820);
C_ASSERT(offsetof(CIFItemMall, m_listPreviewItems)  == 0x9C4);
C_ASSERT(offsetof(CIFItemMall, m_listPurchases)     == 0x9D0);
C_ASSERT(offsetof(CIFItemMall, m_llRemainingPoints) == 0x9E0);
C_ASSERT(offsetof(CIFItemMall, m_bPurchasing)       == 0x9E8);
C_ASSERT(offsetof(CIFItemMall, m_bShowEventFirst)   == 0x9E9);

// 0x00EEC2E8: the CIFItemMall runtime-class record (defined in CIFItemMall.cpp).
extern SGWndRuntimeClass g_CIFItemMallRuntimeClass;
