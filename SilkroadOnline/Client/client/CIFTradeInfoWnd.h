#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LVector, LWString
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFVerticalScroll;
class CIFTradeInfoWndStoreSlot;
class CIFTradeInfoWndQuotationSlot;

// One quotation of the selected store (the 0x74D4 answer): the item and its price rate in percent.
// 8 bytes (push_back 0x56A3C0 stores {DWORD, WORD}).
struct STradeQuotation
{
    DWORD   dwRefItemId;        // +0 the traded item (CGlobalDataManager::FindItemDataOnDemand)
    WORD    wPriceRate;         // +4 shown as "%d%%"
    WORD    wPad6;              // +6
};
C_ASSERT(sizeof(STradeQuotation) == 8);

// CIFTradeInfoWnd (RTTI .?AVCIFTradeInfoWnd@@): the trade information window (interface window 159,
// CGInterface::ToggleTradeInfoWnd; layout resinfo\iftradeinfo.txt sections "Create" and "SlotList").
// The left list shows the special-NPC stores (11 rows, controls 21..31, scroll 35), the right list the
// quotations of the selected store (11 rows, controls 51..61, scroll 36); the request button (41) asks
// the server (0x74D4) and stays disabled for 5 seconds (timer 10). sizeof 0x800 (the factory
// CreateObject 0x569BE0 allocates 2048 bytes). Runtime-class record 0xEE7B68 (registered at 0xD65F50,
// deleter 0x566F10), base CIFMainFrame.
//
// Primary vtable 0xD8AA14 (CIFTileWnd's 50 slots); overrides:
//   0 0x569A70 GetClassMetadataAddress   1 0x569A90 GetClassMetadataValue   2 0x569F00 ~CIFTradeInfoWnd
//   3 0x566FB0 GetSharedDispatchMetadata 4 0x566FC0 ReturnMinusOneForArgument 5 0x5670C0 OnTimer
//  10 0x569F20 OnCreate                 36 0x566FF0 OnMouseWheel             43 0x5670F0 CloseWindow
// Message map 0xD8A720 (entries built by the dynamic initializer near 0xD65F50): OnKeyDown 0x567100,
// OnStoreSlotClicked 0x569430, RequestQuotations 0x569DD0, OnStoreScroll 0x569AA0, OnQuotationScroll
// 0x569AE0.
class CIFTradeInfoWnd : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_STORE_AREA          = 3,    // the store list (wheel hit test)
        CONTROL_QUOTATION_AREA      = 4,    // the quotation list (wheel hit test)
        CONTROL_HEADER_FIRST        = 11,   // CIFBarWnd column headers 11..14
        CONTROL_HEADER_LAST         = 14,
        CONTROL_STORE_SLOT_FIRST    = 21,   // CIFTradeInfoWndStoreSlot 21..31
        CONTROL_STORE_SLOT_LAST     = 31,
        CONTROL_STORE_SCROLL        = 35,   // CIFVerticalScroll
        CONTROL_QUOTATION_SCROLL    = 36,   // CIFVerticalScroll
        CONTROL_REQUEST             = 41,   // CIFButton
        CONTROL_QUOTATION_SLOT_FIRST = 51,  // CIFTradeInfoWndQuotationSlot 51..61
    };
    enum
    {
        VISIBLE_ROWS        = 11,
        TIMER_REQUEST       = 10,
        REQUEST_DELAY_MS    = 5000,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x569A70): the CIFTradeInfoWnd runtime-class record (0xEE7B68).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x569A90): the record's +0x0C dword (0xEE7B74, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x569C50 (scalar deleting 0x569F00 frees through MemCacheFree).
    virtual ~CIFTradeInfoWnd();
    // slot 3 (0x566FB0): the message map 0xD8A720.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x566FC0): the store slot ids 21..31 dispatch as 21; -1 otherwise.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 5 (0x5670C0): timer 10 enables the request button again and stops.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x569F20): the layout, the store and quotation rows, the store list. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x566FF0): the wheel over a list scrolls it by one line. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x5670F0): the interface closes the window. 0.
    virtual char CloseWindow();

public:
    // 0x5699B0
    CIFTradeInfoWnd();

    // 0x569BE0: factory create entry of the runtime-class record: MemCacheAlloc(0x800) + ctor; NULL
    // when the allocation fails.
    static CIFTradeInfoWnd* CreateObject();
    // 0x566F10: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTradeInfoWnd* pObject);

    // 0x568440 (free in the index): the localized title of the NPC dwNpcId (its NameStrID + "_T").
    static LWString GetNpcTitle(DWORD dwNpcId);

    // 0x56A3C0 (push_back, index: library): one quotation of the 0x74D4 answer.
    void AddQuotation(DWORD dwRefItemId, WORD wPriceRate)
    {
        STradeQuotation quotation = { dwRefItemId, wPriceRate, 0 };
        m_vecQuotations.push_back(quotation);
    }
    // 0x5676C0: the quotation scroll range for the quotations received.
    void UpdateQuotationScroll();
    // 0x5694C0: the store rows from the store scroll position.
    void RefreshStoreSlots();
    // 0x5696C0: the quotation rows from the quotation scroll position.
    void FillQuotationSlots();

    // --- message-map handlers ---
    // 0x567100: Escape closes. 1 when handled.
    int  OnKeyDown(int nKey, int nParam2, int nParam3);
    // 0x569430: the clicked store row becomes the selected one.
    void OnStoreSlotClicked();
    // 0x569DD0: ask the quotations of the selected store (0x74D4); the button waits 5 seconds.
    void RequestQuotations();
    // 0x569AA0: the store scroll moved.
    void OnStoreScroll(int nParam1, int nParam2);
    // 0x569AE0: the quotation scroll moved.
    void OnQuotationScroll(int nParam1, int nParam2);

public:
    typedef LList<CIFTradeInfoWndStoreSlot*>::Type      StoreSlotList;
    typedef LList<CIFTradeInfoWndQuotationSlot*>::Type  QuotationSlotList;

    StoreSlotList                       m_lstStoreSlots;        // +0x7BC rows 21..31
    LVector<DWORD>::Type                m_vecStoreNpcIds;       // +0x7C8 special NPCs with a title
    QuotationSlotList                   m_lstQuotationSlots;    // +0x7D8 rows 51..61
    LVector<STradeQuotation>::Type      m_vecQuotations;        // +0x7E4 the selected store's quotations
    CIFVerticalScroll*                  m_pStoreScroll;         // +0x7F4 control 35
    CIFVerticalScroll*                  m_pQuotationScroll;     // +0x7F8 control 36
    CIFTradeInfoWndStoreSlot*           m_pSelectedStore;       // +0x7FC

private:
    CIFTradeInfoWnd(const CIFTradeInfoWnd&);            // not defined
    CIFTradeInfoWnd& operator=(const CIFTradeInfoWnd&); // not defined
};

C_ASSERT(sizeof(CIFTradeInfoWnd) == 0x800);
C_ASSERT(offsetof(CIFTradeInfoWnd, m_lstStoreSlots)     == 0x7BC);
C_ASSERT(offsetof(CIFTradeInfoWnd, m_vecStoreNpcIds)    == 0x7C8);
C_ASSERT(offsetof(CIFTradeInfoWnd, m_lstQuotationSlots) == 0x7D8);
C_ASSERT(offsetof(CIFTradeInfoWnd, m_vecQuotations)     == 0x7E4);
C_ASSERT(offsetof(CIFTradeInfoWnd, m_pStoreScroll)      == 0x7F4);
C_ASSERT(offsetof(CIFTradeInfoWnd, m_pQuotationScroll)  == 0x7F8);
C_ASSERT(offsetof(CIFTradeInfoWnd, m_pSelectedStore)    == 0x7FC);

// 0x00EE7B68: the CIFTradeInfoWnd runtime-class record (defined in CIFTradeInfoWnd.cpp).
extern SGWndRuntimeClass g_CIFTradeInfoWndRuntimeClass;
