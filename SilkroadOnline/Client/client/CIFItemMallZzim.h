#pragma once

#include <stddef.h>           // offsetof
#include "CIFItemMallShop.h"

class CIFMessageBox;
class CIFItemMallShopSlot;

// CIFItemMallZzim (RTTI .?AVCIFItemMallZzim@@): the wish-list ("zzim") page of the old item mall: one
// tab of the goods in the interface's basket (CGInterface::m_listQueuedActions), six goods slots
// (controls 61 .. 66) per page, and the lump buy of the whole basket through the mall's confirmation
// box (one buy request per package, sent one after the other while the mall's purchase lock counts
// down). sizeof 0x438 (the factory CreateObject 0x7CFDF0 allocates 1080 bytes). Runtime-class record
// 0xEEC4A8 (registered at 0xD72660; its deleter is the folded 0x7CFD50), base CIFItemMallShop.
//
// Primary vtable 0xDCAD4C (CIFItemMallShop's 55 slots); overrides:
//   0 0x7CFDA0 GetClassMetadataAddress   1 0x7CFDE0 GetClassMetadataValue   2 0x7D0E80 ~CIFItemMallZzim
//   3 0x7CFD70 GetSharedDispatchMetadata 10 0x7D08B0 OnCreate              12 0x7D0700 UpdateChildrenAndOrder
//  49 0x7CFDB0 HasShopItems  50 0x7D0EA0 SelectTab  51 0x7CFED0 ResetPages  54 0x7D0750 RefreshPage
// Message map 0xDCACE4 (dynamic initializer 0xD72670 ..): OnLumpBuyClicked (0x7D0650),
// OnConfirmationResult (0x7D0660).
class CIFItemMallZzim : public CIFItemMallShop
{
public:
    enum
    {
        SLOT_COUNT          = 6,
        CONTROL_SLOT_FIRST  = 61,
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7CFDA0): the CIFItemMallZzim runtime-class record (0xEEC4A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7CFDE0): the record's +0x0C dword (0xEEC4B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D0B30 (scalar deleting 0x7D0E80 frees through MemCacheFree).
    virtual ~CIFItemMallZzim();
    // slot 3 (0x7CFD70): the message map 0xDCACE4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7D08B0): the shop page (type 7), the goods slots and their action captions, the
    // wish-list tab, the page manager (5 buttons, 20 pixels). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7D0700): while a lump buy runs: the next package once the mall's purchase lock counted
    // down past it, or the end (CIFItemMallShop's update is not called).
    virtual void UpdateChildrenAndOrder();
    // slot 49 (0x7CFDB0): always has goods.
    virtual BYTE HasShopItems();
    // slot 50 (0x7D0EA0): the tab (the title on tab 0), the goods rebuilt from the basket, the lump-buy
    // button enabled while the basket is not empty; then CIFItemMallShop's.
    virtual void SelectTab(BYTE byTab);
    // slot 51 (0x7CFED0): the single tab back to page 0, selected.
    virtual void ResetPages();
    // slot 54 (0x7D0750): the six slots show the goods of the current page (hidden past the end).
    virtual void RefreshPage();

public:
    // 0x7CFD80
    CIFItemMallZzim();

    // 0x7CFDF0: factory create entry of the runtime-class record: MemCacheAlloc(0x438) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallZzim* CreateObject();
    // (0x7CFD50, folded with CIFItemMallShopSlot::DestroyObject): deleting destructor (slot 2, flags 1)
    // on a non-null object.
    static void DestroyObject(CIFItemMallZzim* pObject);

    // --- message-map handlers ---
    // 0x7D0650: the lump-buy button: the confirmation of the whole basket (with the button present).
    void OnLumpBuyClicked();
    // 0x7D0660: the mall's confirmation box answered: on OK for the silk-mall lump buy the purchase
    // starts (unless the interface blocks input: message 6196); the box is rebuilt. 1.
    int  OnConfirmationResult(int wParam, int lParam);

    // 0x7D0C40: the goods of the tab rebuilt from the basket (slot = basket position); the page count
    // and the current page follow.
    void RebuildBookmarks();
    // 0x7D0460: the mall's confirmation box lists the basket total (silk points allowed when a package
    // takes them), unless it is already shown.
    void ShowWishlistPurchaseConfirm();
    // 0x7CFF20: check the silk and the free inventory slots for the basket, take the mall's purchase
    // lock and send the buy request of the first package.
    void BeginWishlistPurchase();
    // 0x7D0350: the buy request of the next package of the basket.
    void ProcessNextWishlistItem();
    // 0x7CFE60: the lump buy is over: the basket emptied, the tab shown again.
    void FinishWishlistPurchase();

private:
    CIFItemMallShopSlot* GetSlot(int nIndex) const
    {
        return static_cast<CIFItemMallShopSlot**>(m_p390)[nIndex];
    }

public:
    CIFMessageBox*      m_pConfirmBox;          // +0x428 the mall's confirmation box (ShowWishlistPurchaseConfirm)
    int                 m_nPendingPackages;     // +0x42C packages still to buy
    __int64             m_llRemainingPoints;    // +0x430 the silk points left for the next requests

private:
    CIFItemMallZzim(const CIFItemMallZzim&);            // not defined
    CIFItemMallZzim& operator=(const CIFItemMallZzim&); // not defined
};

C_ASSERT(sizeof(CIFItemMallZzim) == 0x438);
C_ASSERT(offsetof(CIFItemMallZzim, m_pConfirmBox)       == 0x428);
C_ASSERT(offsetof(CIFItemMallZzim, m_nPendingPackages)  == 0x42C);
C_ASSERT(offsetof(CIFItemMallZzim, m_llRemainingPoints) == 0x430);

// 0x00EEC4A8: the CIFItemMallZzim runtime-class record (defined in CIFItemMallZzim.cpp).
extern SGWndRuntimeClass g_CIFItemMallZzimRuntimeClass;
