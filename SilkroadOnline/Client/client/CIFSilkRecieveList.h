#pragma once

#include <stddef.h>           // offsetof
#include "CIFItemMallShop.h"

class CIFComboBox;
class CIFScrollManager;
class CIFStatic;
class CIFSilkRecieveListSlot;

// CIFSilkRecieveList (RTTI .?AVCIFSilkRecieveList@@): the silk history page of the old item mall
// (layout sections "SilkUseList" / "RecieveSilkPeriodCombo", shop type 11): two tabs (the gift silk,
// category 2, and the received silk, category 3), each with a period combo (one day .. three months)
// whose change asks the server for the history (request 0x711A {category, period}); the history lines
// (CIFItemMallShop::m_aHistoryEntries, filled by the answer) are listed as CIFSilkRecieveListSlot rows
// in a CIFScrollManager (control 34) with their total. sizeof 0x4A4 (the factory CreateObject 0x7D5DB0
// allocates 1188 bytes). Runtime-class record 0xEEC5A8 (registered at 0xD72A10, deleter 0x7D5C70),
// base CIFItemMallShop.
//
// Primary vtable 0xDCBC8C (CIFItemMallShop's 55 slots); overrides:
//   0 0x7D5D50 GetClassMetadataAddress   1 0x7D5DA0 GetClassMetadataValue   2 0x7D5E20 ~CIFSilkRecieveList
//   3 0x7D5C90 GetSharedDispatchMetadata 10 0x7D60E0 OnCreate              50 0x7D6840 SelectTab
// Secondary (CTextBoard) 0xDCBC44: only slot 0 (dtor thunk).
// Message map 0xDCBC28 (dynamic initializer 0xD72A20 ..): RequestSelectedPeriod (0x7D5EA0, the combos).
class CIFSilkRecieveList : public CIFItemMallShop
{
public:
    enum
    {
        CATEGORY_GIFT       = 2,    // tab 0
        CATEGORY_RECEIVED   = 3,    // tab 1
        ROW_COUNT           = 14,

        CONTROL_TOTAL       = 26,
        CONTROL_GIFT_COMBO  = 27,
        CONTROL_HEADER      = 30,   // 30 .. 32
        CONTROL_LIST        = 34,
        CONTROL_TITLE       = 40,
        CONTROL_GET_COMBO   = 60,
        CONTROL_ROW         = 80,   // 80 .. 93
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7D5D50): the CIFSilkRecieveList runtime-class record (0xEEC5A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D5DA0): the record's +0x0C dword (0xEEC5B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D5D60 (scalar deleting 0x7D5E20 frees through MemCacheFree).
    virtual ~CIFSilkRecieveList();
    // slot 3 (0x7D5C90): the message map 0xDCBC28.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7D60E0): the layouts, the headers, the two period combos, the two tabs, the list. AL=1.
    virtual char OnCreate(int nParam);
    // slot 50 (0x7D6840): CIFItemMallShop's; tab 0 lists the gift silk, tab 1 the received silk (the
    // title, the rows and the combo of the category). Then the page refresh.
    virtual void SelectTab(BYTE byTab);

public:
    // 0x7D5CA0
    CIFSilkRecieveList();

    // 0x7D5DB0: factory create entry of the runtime-class record: MemCacheAlloc(0x4A4) + ctor; NULL
    // when the allocation fails.
    static CIFSilkRecieveList* CreateObject();
    // 0x7D5C70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSilkRecieveList* pObject);

    // 0x7D5D80 (CIFItemMall::CloseWindow): a history request is outstanding.
    BYTE IsRequestPending() const       { return m_bRequestPending; }
    // 0x7D6000 (CIFItemMall::CloseWindow): request 0x711A {2, 0xFF} (the mall closes during a request).
    void CancelSilkHistoryRequest();
    // 0x7D65F0: the rows of the category byCategory (2 / 3) rebuilt from its history lines, the total
    // shown; the request is answered.
    void RebuildReceiveRows(BYTE byCategory);

    // --- message-map handlers ---
    // 0x7D5EA0: the period combo of the shown category changed: the wait text and the history request
    // 0x711A {category, period + 1}.
    void RequestSelectedPeriod();

public:
    BYTE                m_bRequestPending;      // +0x428 a history request is outstanding
    BYTE                m_abyPad429[3];
    DWORD               m_dwReserved42C;        // +0x42C (ctor 0)
    BYTE                m_abyPeriod[2];         // +0x430 the combos' start selection (OnCreate 0)
    BYTE                m_byPad432;
    BYTE                m_byCategory;           // +0x433 CATEGORY_* shown
    int                 m_anTotals[2];          // +0x434 the silk total per category (2 / 3)
    CIFWnd*             m_apRows[ROW_COUNT];    // +0x43C controls 80 .. 93
    CIFSilkRecieveListSlot* m_pLastRow;         // +0x474 the row created last
    CIFScrollManager*   m_pList;                // +0x478 control 34
    DWORD               m_adwReserved47C[2];    // +0x47C
    CIFStatic*          m_pTotalText;           // +0x484 control 26 "%d%s"
    CIFWnd*             m_apHeaders[3];         // +0x488 controls 30 .. 32
    CIFComboBox*        m_apPeriodCombos[2];    // +0x494 controls 27 / 60 (gift / received)
    DWORD               m_dwReserved49C;        // +0x49C (ctor 0)
    CIFWnd*             m_pTitle;               // +0x4A0 control 40

private:
    CIFSilkRecieveList(const CIFSilkRecieveList&);            // not defined
    CIFSilkRecieveList& operator=(const CIFSilkRecieveList&); // not defined
};

C_ASSERT(sizeof(CIFSilkRecieveList) == 0x4A4);
C_ASSERT(offsetof(CIFSilkRecieveList, m_bRequestPending)  == 0x428);
C_ASSERT(offsetof(CIFSilkRecieveList, m_abyPeriod)        == 0x430);
C_ASSERT(offsetof(CIFSilkRecieveList, m_byCategory)       == 0x433);
C_ASSERT(offsetof(CIFSilkRecieveList, m_anTotals)         == 0x434);
C_ASSERT(offsetof(CIFSilkRecieveList, m_apRows)           == 0x43C);
C_ASSERT(offsetof(CIFSilkRecieveList, m_pLastRow)         == 0x474);
C_ASSERT(offsetof(CIFSilkRecieveList, m_pList)            == 0x478);
C_ASSERT(offsetof(CIFSilkRecieveList, m_pTotalText)       == 0x484);
C_ASSERT(offsetof(CIFSilkRecieveList, m_apHeaders)        == 0x488);
C_ASSERT(offsetof(CIFSilkRecieveList, m_apPeriodCombos)   == 0x494);
C_ASSERT(offsetof(CIFSilkRecieveList, m_pTitle)           == 0x4A0);

// 0x00EEC5A8: the CIFSilkRecieveList runtime-class record (defined in CIFSilkRecieveList.cpp).
extern SGWndRuntimeClass g_CIFSilkRecieveListRuntimeClass;
