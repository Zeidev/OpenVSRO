#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LVector, LList
#include "CNIFMainFrame.h"
#include "SSilkHistoryRecord.h"

class CIFWnd;
class CNIFStatic;
class CNIFScrollBar;
class CNIFComboBox;
class CNIFSilkRecieveListSlot;
struct SNIFSilkCaptionHostView;

// CNIFSilkBuyList (RTTI .?AVCNIFSilkBuyList@@, sriflib): the silk purchase history of the item mall
// ("UIIT_STT_SILK_INQUIRY_MONTH_SILK"): a page of CNIFSilkRecieveListSlot rows over the history lines the
// server sent (packet handler 0x8990C0), a period combo box (10: one day / week / month / three months)
// with the inquiry button (request 0x711A), the status label (194), the total label (401: total +
// "UIIT_STT_ROLL_OF_CLOTH") and a scroll bar (67). The twin of CNIFSilkRecieveList. Own members
// +0x798..+0x7EB, sizeof 0x7EC (factory CreateObject 0x7EDB00 allocates 2028 bytes). Runtime-class
// record 0xEEC728 (registered at 0xD73250), base CNIFMainFrame.
//
// Primary vtable 0xDCD64C (CNIFMainFrame's layout); overrides:
//   0 0x7ED760 GetClassMetadataAddress   1 0x7ED780 GetClassMetadataValue   2 0x7EDAC0 ~CNIFSilkBuyList
//   3 0x7E9B70 GetSharedDispatchMetadata 36 0x7ECB40 OnMouseWheel            43 0x7E9B80 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xDCD4BC (base CNIFMainFrame's 0xE15F20, entries 0xEC0DD8), stored by the dynamic
// initializer 0xD73280: OnBindControls (0x7ECEF0), OnInquiryClicked (0x7ECB90), OnScrollChanged
// (0x7ECB20), OnKeyDown (0x7E9BA0).
class CNIFSilkBuyList : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x7ED760): the CNIFSilkBuyList runtime-class record (0xEEC728).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7ED780): the record's +0x0C dword (0xEEC734, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7ED660 (scalar deleting 0x7EDAC0 frees through MemCacheFree).
    virtual ~CNIFSilkBuyList();
    // slot 3 (0x7E9B70): the message map 0xDCD4BC.
    virtual void* GetSharedDispatchMetadata();
    // slot 36 (0x7ECB40): the wheel scrolls the list by one step, the rows are refreshed; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x7E9B80): closing hands over to the item mall window (167): it closes its history page.
    virtual char CloseWindow();

public:
    // 0x7EDA00
    CNIFSilkBuyList();

    // 0x7EDB00: factory create entry of the runtime-class record: MemCacheAlloc(0x7EC) + ctor; NULL
    // when the allocation fails.
    static CNIFSilkBuyList* CreateObject();
    // 0x7E9B10: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSilkBuyList* pObject);

    // 0x7ECAD0 (CIFNewItemMall 0x7D7130): first tab active, period one day, no history lines, empty
    // rows.
    void Reset();
    // 0x7ED0D0: take pSlot as one of the list's rows (the row vector is rebuilt from the row list).
    void RegisterSlot(CNIFSilkRecieveListSlot* pSlot);
    // 0x7EC5B0 (packet handler 0x8990C0): history line wIndex (0 restarts the total): the silk amount
    // dwAmount at the packed date dwDate.
    void AddRecord(WORD wIndex, DWORD dwAmount, DWORD dwDate);
    // 0x7EA6C0 (packet handler 0x8990C0): "UIIT_MSG_SILK_INQUIRY_NOT_INQUIRY" in the status label.
    void ShowNotInquired();
    // 0x7EA240 (also packet handler 0x8990C0): the scroll range for the history lines.
    void UpdateScrollRange();
    // 0x7EC630 (also packet handler 0x8990C0): fill the rows from the history at the scroll position,
    // then the total label.
    void RefreshRows();

    // --- message-map handlers ---
    // 0x7ECEF0: bind the controls, set the caption, fill the period combo box, Reset; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x7ECB90: clear the history; for a selected period ask the server (request 0x711A: BYTE 1,
    // BYTE period 1..4) and show the wait text.
    void OnInquiryClicked();
    // 0x7ECB20: the scroll position changed: refresh the rows.
    void OnScrollChanged(const int* pInfo, const void* pArgument);
    // 0x7E9BA0: Escape closes the window (slot 43); other keys are not taken.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);

    // 0x7EABE0 (CIFNewItemMall::CloseWindow while an inquiry is pending): cancel the inquiry (request
    // 0x711A: BYTE 1, BYTE 0xFF).
    void CancelInquiry();

private:
    enum
    {
        CONTROL_PERIOD_COMBO = 10,
        CONTROL_TAB_FIRST    = 17,
        CONTROL_SCROLL_BAR   = 67,
        CONTROL_STATUS       = 194,
        CONTROL_CAPTION_HOST = 400,
        CONTROL_TOTAL        = 401
    };
    enum { COMBO_VISIBLE_ITEMS = 4, MAX_PERIOD_SELECTION = 3 };
    enum { OPCODE_SILK_HISTORY = 0x711A, HISTORY_KIND_PURCHASE = 1, HISTORY_PERIOD_CANCEL = 0xFF };

    // 0x7EBB70: empty every row, zero the total, clear the status label.
    void ClearRows();

public:
    CIFWnd*                                 m_pCaption;         // +0x798 control 400's caption
    SNIFSilkCaptionHostView*                m_pCaptionHost;     // +0x79C control 400
    CNIFWnd*                                m_pStatus;          // +0x7A0 control 194
    CNIFStatic*                             m_pTotal;           // +0x7A4 control 401
    DWORD                                   adwReserved7A8[2];
    CNIFComboBox*                           m_pPeriodCombo;     // +0x7B0 control 10
    CNIFScrollBar*                          m_pScrollBar;       // +0x7B4 control 67
    DWORD                                   adwReserved7B8[1];
    BYTE                                    m_bBusy;            // +0x7BC an inquiry is pending
    BYTE                                    abyReserved7BD[3];
    DWORD                                   m_dwTotal;          // +0x7C0 the silk of the listed lines
    LMap<DWORD, SSilkHistoryRecord>::Type   m_mapRecords;       // +0x7C4 the history lines by index
    LList<CNIFSilkRecieveListSlot*>::Type   m_listSlots;        // +0x7D0 the registered rows
    LVector<CNIFSilkRecieveListSlot*>::Type m_vecSlots;         // +0x7DC the rows, last registered first

private:
    CNIFSilkBuyList(const CNIFSilkBuyList&);            // not defined
    CNIFSilkBuyList& operator=(const CNIFSilkBuyList&); // not defined
};

C_ASSERT(sizeof(CNIFSilkBuyList) == 0x7EC);
C_ASSERT(offsetof(CNIFSilkBuyList, m_pCaption)     == 0x798);
C_ASSERT(offsetof(CNIFSilkBuyList, m_pStatus)      == 0x7A0);
C_ASSERT(offsetof(CNIFSilkBuyList, m_pTotal)       == 0x7A4);
C_ASSERT(offsetof(CNIFSilkBuyList, m_pPeriodCombo) == 0x7B0);
C_ASSERT(offsetof(CNIFSilkBuyList, m_pScrollBar)   == 0x7B4);
C_ASSERT(offsetof(CNIFSilkBuyList, m_bBusy)        == 0x7BC);
C_ASSERT(offsetof(CNIFSilkBuyList, m_dwTotal)      == 0x7C0);
C_ASSERT(offsetof(CNIFSilkBuyList, m_mapRecords)   == 0x7C4);
C_ASSERT(offsetof(CNIFSilkBuyList, m_listSlots)    == 0x7D0);
C_ASSERT(offsetof(CNIFSilkBuyList, m_vecSlots)     == 0x7DC);

// 0x00EEC728: the CNIFSilkBuyList runtime-class record (defined in CNIFSilkBuyList.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFSilkBuyListRuntimeClass;
