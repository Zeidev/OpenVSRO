#pragma once

#include <stddef.h>           // offsetof
#include "CIFItemMallShop.h"
#include "BSLib/PoolStl.h"    // LMap

class CIFScrollManager;
class CIFStatic;
class CIFComboBox;

// CIFSilkBuyList (RTTI .?AVCIFSilkBuyList@@): the bought-silk history page of the old item mall
// (layout sections "SilkUseList" / "BuySilkPeriodCombo", shop type 10): one tab, a period combo (one
// day .. three months) whose choice requests the history (0x711A {1, period + 1}), the rows of the
// answer (controls 80 .. 93 in the list 34) and the total. sizeof 0x498 (the factory CreateObject
// 0x7D5C00 allocates 1176 bytes). Runtime-class record 0xEEC588 (registered at 0xD72980, deleter
// 0x7D3B60), base CIFItemMallShop.
//
// Primary vtable 0xDCBB3C (CIFItemMallShop's 55 slots); overrides:
//   0 0x7D5AB0 GetClassMetadataAddress   1 0x7D5AD0 GetClassMetadataValue   2 0x7D5BE0 ~CIFSilkBuyList
//   3 0x7D3B80 GetSharedDispatchMetadata (message map 0xDCB820)   10 0x7D4940 OnCreate
// Secondary (CTextBoard): only the dtor thunk 0x7D5AC0.
class CIFSilkBuyList : public CIFItemMallShop
{
public:
    enum
    {
        ROW_COUNT    = 14,      // the visible rows (controls 80 .. 93)
        HEADER_COUNT = 3,       // the column headers (controls 30 .. 32)
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7D5AB0): the CIFSilkBuyList runtime-class record (0xEEC588).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D5AD0): the record's +0x0C dword (0xEEC594, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D5A10 (scalar deleting 0x7D5BE0 frees through MemCacheFree).
    virtual ~CIFSilkBuyList();
    // slot 3 (0x7D3B80): the message map 0xDCB820.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7D4940): CIFItemMallShop::OnCreate, the history emptied, the layouts, the headers, the
    // period combo, the tab, the total, the list. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7D5AE0
    CIFSilkBuyList();

    // 0x7D5C00: factory create entry of the runtime-class record: MemCacheAlloc(0x498) + ctor; NULL
    // when the allocation fails.
    static CIFSilkBuyList* CreateObject();
    // 0x7D3B60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSilkBuyList* pObject);

    // 0x7D3B90 (CIFItemMall::CloseWindow): a history request is outstanding.
    BYTE IsRequestPending() const       { return m_bRequestPending; }

    // --- message-map handlers ---
    // 0x7D40C0: the period combo changed: the wait text and the history request 0x711A {1, period + 1}.
    void RequestSilkInquiry();

public:
    LMap<int, DWORD>::Type  m_mapBuyHistory;        // +0x428 (24-byte nodes; only emptied here, by
                                                    //   OnCreate and the dtor; filled elsewhere)
    CIFScrollManager*   m_pList;                    // +0x434 control 34
    BYTE                m_bRequestPending;          // +0x438 a history request is outstanding
    BYTE                m_abyPad439[3];
    int                 m_nPeriod;                  // +0x43C the combo's start selection (OnCreate 0)
    int                 m_nTotal;                   // +0x440 the silk total (OnCreate 0)
    CIFStatic*          m_pTotalText;               // +0x444 control 26 "%d%s"
    CIFWnd*             m_apHeaders[HEADER_COUNT];  // +0x448 controls 30 .. 32
    CIFWnd*             m_apRows[ROW_COUNT];        // +0x454 controls 80 .. 93
    DWORD               m_dwReserved48C;            // +0x48C (ctor 0)
    CIFComboBox*        m_pPeriodCombo;             // +0x490 control 70
    CIFWnd*             m_pTitle;                   // +0x494 control 40

private:
    CIFSilkBuyList(const CIFSilkBuyList&);            // not defined
    CIFSilkBuyList& operator=(const CIFSilkBuyList&); // not defined
};

C_ASSERT(sizeof(CIFSilkBuyList) == 0x498);
C_ASSERT(offsetof(CIFSilkBuyList, m_mapBuyHistory)   == 0x428);
C_ASSERT(offsetof(CIFSilkBuyList, m_pList)           == 0x434);
C_ASSERT(offsetof(CIFSilkBuyList, m_bRequestPending) == 0x438);
C_ASSERT(offsetof(CIFSilkBuyList, m_nPeriod)         == 0x43C);
C_ASSERT(offsetof(CIFSilkBuyList, m_nTotal)          == 0x440);
C_ASSERT(offsetof(CIFSilkBuyList, m_pTotalText)      == 0x444);
C_ASSERT(offsetof(CIFSilkBuyList, m_apHeaders)       == 0x448);
C_ASSERT(offsetof(CIFSilkBuyList, m_apRows)          == 0x454);
C_ASSERT(offsetof(CIFSilkBuyList, m_pPeriodCombo)    == 0x490);
C_ASSERT(offsetof(CIFSilkBuyList, m_pTitle)          == 0x494);

// 0x00EEC588: the CIFSilkBuyList runtime-class record (defined in CIFSilkBuyList.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFSilkBuyListRuntimeClass;
