#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CSOItem;
class CSOPackageItem;

// CIFSpecialtyDeal (RTTI .?AVCIFSpecialtyDeal@@, IFSpecialtyDeal.cpp): the specialty (trade goods)
// deal window (interface window 67, resinfo\ifspecialtydeal.txt) that the COS inventory and the
// specialty store open. It sells a COS item to the store or buys an item / a package for the COS: the
// quantity edit (30), the price lines (31 / 32 / 33), the trade-scale combo (34, buying only) and the
// "ok" button (40) that starts the deal - one item move request per stack, the next one when the
// server confirms (AddDealCount), with a progress message box for multi-stack deals and a 5 s
// timeout. sizeof 0x808 (the factory CreateObject 0x74E400 allocates 2056 bytes). Runtime-class
// record 0xEEBAB4 (registered at 0xD704F0, deleter 0x74E010), base CIFMainFrame.
//
// Primary vtable 0xDB58B4 (CIFMainFrame's 50 slots); overrides:
//   0 0x74E0E0 GetClassMetadataAddress   1 0x74E3F0 GetClassMetadataValue   2 0x74E470 ~CIFSpecialtyDeal
//   3 0x74E030 GetSharedDispatchMetadata  5 0x74E490 OnTimer              10 0x74EDD0 OnCreate
//  43 0x74E110 CloseWindow
// Secondary (CTextBoard, 0xDB586C): only slot 0 0x74E3E0 (dtor thunk).
// Message map 0xDB585C (entries 0xEBD3B8, handlers filled by the dynamic initializer 0xD70500):
//   control 40 clicked -> OnOkClicked (0x74FBF0), control 30 changed -> OnQuantityChanged (0x74E9E0),
//   control 34 selection (0x2806F) -> OnTradeScaleChanged (0x74FCE0), message 0x8077 (message box
//   result) -> OnMessageBoxResult (0x74E350).
class CIFSpecialtyDeal : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_TITLE        = 18,
        CONTROL_22           = 22,  // grey caption lines of the buy view
        CONTROL_23           = 23,
        CONTROL_24           = 24,  // grey caption line of the sell view
        CONTROL_QUANTITY     = 30,  // CIFEdit
        CONTROL_PRICE        = 31,  // the price of the quantity
        CONTROL_PROFIT       = 32,  // sell view: what the store pays minus the price
        CONTROL_SELL_PRICE   = 33,  // sell view: what the store pays
        CONTROL_TRADE_SCALE  = 34,  // CIFComboBox
        CONTROL_OK           = 40,
        TIMER_DEAL_TIMEOUT   = 1,
        DEAL_TIMEOUT_MS      = 5000,
        MSG_TYPE_PROGRESS    = 1,   // the "msg_type" parameter of the progress message box
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x74E0E0): the CIFSpecialtyDeal runtime-class record (0xEEBAB4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x74E3F0): the record's +0x0C dword (0xEEBAC0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x74E0F0 (scalar deleting 0x74E470 frees through MemCacheFree).
    virtual ~CIFSpecialtyDeal();
    // slot 3 (0x74E030): the message map 0xDB585C.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x74E490): timer 1 (the server did not answer in time) ends the deal.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x74EDD0): CIFMainFrame::OnCreate and the layout. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x74E110): refused (0) while a deal runs; else the interface closes the window. 1.
    virtual char CloseWindow();

public:
    // 0x74E040
    CIFSpecialtyDeal();

    // 0x74E400: factory create entry of the runtime-class record: MemCacheAlloc(0x808) + ctor; NULL
    // when the allocation fails.
    static CIFSpecialtyDeal* CreateObject();
    // 0x74E010: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSpecialtyDeal* pObject);

    // --- message-map handlers ---
    // 0x74FBF0 (control 40): the deal starts (a progress box when it needs several moves).
    void OnOkClicked();
    // 0x74E9E0 (control 30): the quantity typed; the prices and the trade scale follow.
    void OnQuantityChanged();
    // 0x74FCE0 (control 34): a trade scale picked: the quantity that reaches it (scale 5: what the
    // transport COS holds) goes into the edit. pInfo is the combo's selection info (index 3: the row).
    void OnTradeScaleChanged(const int* pInfo, int nArg2);
    // 0x74E350 (message 0x8077): the progress box answered (dwBoxId must be ours): cancelled ends the
    // deal, anything else just closes the box. 1.
    int  OnMessageBoxResult(DWORD dwBoxId, int nResult);

    // --- the deal set-up (the window is shown by CGInterface::ShowSpecialtyDeal) ---
    // 0x74E4C0: buy pItem (a store item) for the COS dwCosRefId.
    void SetupItemPurchase(CSOItem* pItem, DWORD dwCosRefId);
    // 0x74EE30: buy the package pPackage for the COS dwCosRefId.
    void SetupSpecialtyPurchase(CSOPackageItem* pPackage, DWORD dwCosRefId);
    // 0x74F430: sell pItem of the COS dwCosRefId.
    void SetupItemSale(CSOItem* pItem, DWORD dwCosRefId);
    // 0x74E130: the item move the deal sends (source area / slot, target area / slot).
    void SetTransactionValues(int nSrcArea, int nSrcSlot, int nDstArea, int nDstSlot);

    // --- the deal ---
    // 0x74E180: a deal runs (the quantity edit and the scale combo are disabled when it starts).
    void SetDealing(BYTE bDealing);
    // 0x74F960: nAdded more units arrived; the next stack is requested (or the deal ends).
    void AddDealCount(int nAdded);
    // 0x74E1D0: the progress box closes, the deal ends and the window closes.
    void CloseDeal();
    // 0x74E900: the progress box (once).
    void ShowPurchaseProgress();
    // 0x74E230: the trade scale (row of the scale table) of the deal - computed from n64Total
    // (fix: the original uses the current quantity).
    int  CalculateTradeScale(unsigned __int64 n64Total);
    // 0x74E340: the scale combo's selection reports are taken (OnTradeScaleChanged).
    void SetScaleChangeEnabled(BYTE bEnabled) { m_bScaleChangeEnabled = bEnabled; }

public:
    CSOItem*            m_pItem;                // +0x7BC the item sold / bought
    CSOPackageItem*     m_pPackage;             // +0x7C0 the package bought
    DWORD               m_dwCosRefId;           // +0x7C4 the COS of the deal
    BYTE                m_bBuying;              // +0x7C8
    BYTE                m_pad7C9[3];
    DWORD               m_nCount;               // +0x7CC the quantity
    __int64             m_n64UnitPrice;         // +0x7D0 the store price of one unit
    __int64             m_n64SellUnitPrice;     // +0x7D8 what the store pays for one unit
    unsigned __int64    m_n64SellTotal;         // +0x7E0 what the store pays for the stack
    BYTE                m_bDealing;             // +0x7E8 a deal runs (CloseWindow refuses)
    BYTE                m_pad7E9[3];
    DWORD               m_nDealt;               // +0x7EC the units moved so far
    int                 m_nSrcArea;             // +0x7F0 SetTransactionValues
    int                 m_nSrcSlot;             // +0x7F4
    int                 m_nDstArea;             // +0x7F8
    int                 m_nDstSlot;             // +0x7FC
    BYTE                m_bScaleChangeEnabled;  // +0x800 (ctor 1)
    BYTE                m_pad801[3];
    DWORD               m_dwSimpleMsgBoxId;     // +0x804 the progress box

private:
    CIFSpecialtyDeal(const CIFSpecialtyDeal&);            // not defined
    CIFSpecialtyDeal& operator=(const CIFSpecialtyDeal&); // not defined
};

C_ASSERT(sizeof(CIFSpecialtyDeal) == 0x808);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_pItem)               == 0x7BC);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_bBuying)             == 0x7C8);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_nCount)              == 0x7CC);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_n64UnitPrice)        == 0x7D0);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_n64SellTotal)        == 0x7E0);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_bDealing)            == 0x7E8);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_nSrcArea)            == 0x7F0);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_bScaleChangeEnabled) == 0x800);
C_ASSERT(offsetof(CIFSpecialtyDeal, m_dwSimpleMsgBoxId)    == 0x804);

// 0x00EEBAB4: the CIFSpecialtyDeal runtime-class record (defined in CIFSpecialtyDeal.cpp).
extern SGWndRuntimeClass g_CIFSpecialtyDealRuntimeClass;
