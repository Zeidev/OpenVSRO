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

// CNIFSilkRecieveList (RTTI .?AVCNIFSilkRecieveList@@, sriflib): the silk gift history of the item mall
// ("UIIT_STT_SILK_INQUIRY_MONTH_GIFT"): a page of CNIFSilkRecieveListSlot rows over the history lines the
// server sent (packet handler 0x8990C0), a period combo box (10: one day / week / month / three months),
// the status label (66), the total label (401: total + "UIIT_STT_ROLL_OF_CLOTH") and a scroll bar (67).
// The twin of CNIFSilkBuyList. Own members +0x798..+0x7E3, sizeof 0x7E4 (factory CreateObject 0x7ED990
// allocates 2020 bytes). Runtime-class record 0xEEC748 (registered at 0xD73320), base CNIFMainFrame.
//
// Primary vtable 0xDCD764 (CNIFMainFrame's layout); overrides:
//   0 0x7ED860 GetClassMetadataAddress   1 0x7ED880 GetClassMetadataValue   2 0x7EDAE0 ~CNIFSilkRecieveList
//   3 0x7E9BC0 GetSharedDispatchMetadata 36 0x7ECD80 OnMouseWheel            43 0x7E9BD0 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xDCD4C4 (base CNIFMainFrame's 0xE15F20, entries 0xEC0EA0), stored by the dynamic
// initializer 0xD73350: OnBindControls (0x7ED1E0), OnTabClicked (0x7ECDD0, two entries),
// OnPeriodChanged (0x7ECE10), OnScrollChanged (0x7ECD60), OnKeyDown (0x7E9BF0).
class CNIFSilkRecieveList : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x7ED860): the CNIFSilkRecieveList runtime-class record (0xEEC748).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7ED880): the record's +0x0C dword (0xEEC754, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7ED890 (scalar deleting 0x7EDAE0 frees through MemCacheFree).
    virtual ~CNIFSilkRecieveList();
    // slot 3 (0x7E9BC0): the message map 0xDCD4C4.
    virtual void* GetSharedDispatchMetadata();
    // slot 36 (0x7ECD80): the wheel scrolls the list by one step, the rows are refreshed; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x7E9BD0): closing hands over to the item mall window (167): it closes its history page.
    virtual char CloseWindow();

public:
    // 0x7ED790
    CNIFSilkRecieveList();

    // 0x7ED990: factory create entry of the runtime-class record: MemCacheAlloc(0x7E4) + ctor; NULL
    // when the allocation fails.
    static CNIFSilkRecieveList* CreateObject();
    // 0x7E9B30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFSilkRecieveList* pObject);

    // 0x7ECCF0 (CIFNewItemMall::ShowReceiveHistory 0x7D71B0): first tab active, period one day, no
    // history lines, empty rows.
    void Reset();
    // 0x7ED3D0: take pSlot as one of the list's rows (the row vector is rebuilt from the row list).
    void RegisterSlot(CNIFSilkRecieveListSlot* pSlot);
    // 0x7EC750 (packet handler 0x8990C0): history line wIndex (0 restarts the total): the silk amount
    // dwAmount at the packed date dwDate, for the list byKind.
    void AddRecord(WORD wIndex, DWORD dwAmount, DWORD dwDate, BYTE byKind);
    // 0x7EA700 (packet handler 0x8990C0): "UIIT_MSG_SILK_INQUIRY_NOT_INQUIRY" in the status label.
    void ShowNotInquired();
    // 0x7EA2A0 (also packet handler 0x8990C0): the scroll range for the history lines.
    void UpdateScrollRange();
    // 0x7EC7F0 (also packet handler 0x8990C0): fill the rows from the history at the scroll position
    // (list byKind), then the total label.
    void RefreshRows(BYTE byKind);

    // --- message-map handlers ---
    // 0x7ED1E0: bind the controls, set the caption, fill the period combo box, Reset; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x7ECDD0: back to the first period; the history is cleared.
    void OnTabClicked();
    // 0x7ECE10: the history is cleared.
    void OnPeriodChanged();
    // 0x7ECD60: the scroll position changed: refresh the rows.
    void OnScrollChanged(const int* pInfo, const void* pArgument);
    // 0x7E9BF0: Escape closes the window (slot 43); other keys are not taken.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);

private:
    enum
    {
        CONTROL_PERIOD_COMBO = 10,
        CONTROL_TAB_FIRST    = 17,
        CONTROL_STATUS       = 66,
        CONTROL_SCROLL_BAR   = 67,
        CONTROL_TAB_SECOND   = 131,
        CONTROL_CAPTION_HOST = 400,
        CONTROL_TOTAL        = 401
    };
    enum { COMBO_VISIBLE_ITEMS = 4 };

    // 0x7EBBE0: empty every row, zero the total, clear the status label.
    void ClearRows();

public:
    BYTE                                    m_byKind;           // +0x798 (ctor 0xFF; never set here)
    BYTE                                    m_bBusy;            // +0x799 an inquiry is pending
    BYTE                                    abyReserved79A[2];
    DWORD                                   m_dwTotal;          // +0x79C the silk of the listed lines
    CIFWnd*                                 m_pCaption;         // +0x7A0 control 400's caption
    SNIFSilkCaptionHostView*                m_pCaptionHost;     // +0x7A4 control 400
    CNIFWnd*                                m_pStatus;          // +0x7A8 control 66
    CNIFStatic*                             m_pTotal;           // +0x7AC control 401
    DWORD                                   dwReserved7B0;
    CNIFComboBox*                           m_pPeriodCombo;     // +0x7B4 control 10
    CNIFScrollBar*                          m_pScrollBar;       // +0x7B8 control 67
    LMap<DWORD, SSilkHistoryRecord>::Type   m_mapRecords;       // +0x7BC the history lines by index
    LList<CNIFSilkRecieveListSlot*>::Type   m_listSlots;        // +0x7C8 the registered rows
    LVector<CNIFSilkRecieveListSlot*>::Type m_vecSlots;         // +0x7D4 the rows, last registered first

private:
    CNIFSilkRecieveList(const CNIFSilkRecieveList&);            // not defined
    CNIFSilkRecieveList& operator=(const CNIFSilkRecieveList&); // not defined
};

C_ASSERT(sizeof(CNIFSilkRecieveList) == 0x7E4);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_byKind)       == 0x798);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_bBusy)        == 0x799);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_dwTotal)      == 0x79C);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_pCaption)     == 0x7A0);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_pStatus)      == 0x7A8);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_pTotal)       == 0x7AC);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_pPeriodCombo) == 0x7B4);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_pScrollBar)   == 0x7B8);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_mapRecords)   == 0x7BC);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_listSlots)    == 0x7C8);
C_ASSERT(offsetof(CNIFSilkRecieveList, m_vecSlots)     == 0x7D4);

// 0x00EEC748: the CNIFSilkRecieveList runtime-class record (defined in CNIFSilkRecieveList.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFSilkRecieveListRuntimeClass;
