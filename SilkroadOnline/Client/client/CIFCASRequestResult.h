#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap / LList
#include "CIFFrame.h"
#include "SCASRequest.h"

struct SGWndRuntimeClass;
class CIFCASResultSlot;
class CIFScrollManager;

// CIFCASRequestResult (RTTI .?AVCIFCASRequestResult@@): the "conduct" page of the customer-service
// window (CIFCASRequestService control 11): the list of the player's requests (eleven CIFCASResultSlot
// rows in a scroll manager, sortable by date or text), the answer of the selected one (ShowUserAnswer)
// and its delete confirmation. sizeof 0x7F8 (the factory CreateObject 0x7F5BE0 allocates 2040 bytes).
// Runtime-class record 0xEEC808 (registered at 0xD73880, deleter 0x7F0E90), base CIFFrame.
//
// In the original nothing fills m_listRequests (the only caller of RefreshRequestList is the dead
// RemoveRequest 0x7F5120; RebuildRequestList 0x7F5C80 and GetSlotAt 0x7F4910 are dead too), and neither
// m_ppSortButtons nor m_pList is ever set: the page stays an empty frame.
//
// Primary vtable 0xDCE6D4 (CIFFrame's layout); overrides:
//   0 0x7F5480 GetClassMetadataAddress   1 0x7F54A0 GetClassMetadataValue   2 0x7F5610 ~CIFCASRequestResult
//   3 0x7F0EC0 GetSharedDispatchMetadata 4 0x7F1630 ReturnMinusOneForArgument 10 0x7F0ED0 OnCreate
// Message map 0xDCE4EC (entries built by the dynamic initializer at 0xD73890): 0x7F3CD0 ShowUserAnswer,
// 0x7F2F60 OnDeleteRequest, 0x7F4EC0 OnSlotClicked, 0x7F5BA0 OnSortClicked (two entries).
class CIFCASRequestResult : public CIFFrame
{
public:
    enum
    {
        CONTROL_FIRST_SLOT  = 100,      // the rows: 100 + FindAvailableSlotId
        CONTROL_COUNT       = 12,       // the request count
        CONTROL_USER_ANSWER = 200,      // CIFCASUserAnswer (layout section "UserAnswer")
        VISIBLE_ROWS        = 11,
        ROW_WIDTH           = 360,
        ROW_HEIGHT          = 24,
        SORT_KEY_COUNT      = 2,
    };
    // m_bySortKey / SortRequests.
    enum
    {
        SORT_BY_DATE        = 0,
        SORT_BY_TEXT        = 1,
    };

    typedef LMap<int, CIFCASResultSlot*>::Type      SlotMap;
    typedef LList<CIFCASResultSlot*>::Type          SlotList;
    typedef LList<SCASRequest>::Type                RequestList;

    // --- CIFFrame slot overrides ---
    // slot 0 (0x7F5480): the CIFCASRequestResult runtime-class record (0xEEC808).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7F54A0): the record's +0x0C dword (0xEEC814, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7F5370 (scalar deleting 0x7F5610 frees through MemCacheFree).
    virtual ~CIFCASRequestResult();
    // slot 3 (0x7F0EC0): the message map 0xDCE4EC.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x7F1630): the row ids 100 .. 100 + request count map to the shared entry 100; else -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x7F0ED0): nothing (not even CIFFrame's). AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7F5520
    CIFCASRequestResult();

    // 0x7F5BE0: factory create entry of the runtime-class record: MemCacheAlloc(0x7F8) + ctor; NULL
    // when the allocation fails.
    static CIFCASRequestResult* CreateObject();
    // 0x7F0E90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCASRequestResult* pObject);

    // 0x7F2570: the "delete this request?" box (two text lines, type 300) when a request is selected.
    // dwUnused is not read.
    void ShowDeleteConfirmation(DWORD dwUnused);
    // 0x7F47A0: the first free row number: one past the first gap of m_mapSlotsByControl's keys (0
    // when the map is empty).
    int  FindAvailableSlotId();
    // 0x7F4820: with more than VISIBLE_ROWS rows listed, delete the empty filler rows that are no
    // longer needed.
    void RemoveExcessEmptySlots();
    // 0x7F4990: select the row of the request nRequestId (the bar of the old one is cleared).
    void SelectRequest(int nRequestId);
    // 0x7F4AF0: add empty rows until VISIBLE_ROWS rows are listed.
    void FillEmptySlots();
    // 0x7F4C10: a row for the request dwRequestId (*pRequest) under the listed ones.
    void AddRequestSlot(DWORD dwRequestId, const SCASRequest* pRequest);
    // 0x7F4FF0: the rows of every request, the filler rows and the request count.
    void RefreshRequestList();
    // 0x7F5630: relist the request rows by bySortKey (SORT_BY_*); the same key again flips the order.
    void SortRequests(BYTE bySortKey);

    // --- message-map handlers ---
    // 0x7F0EE0: command 0x8077 (a message box answered): consumed (1).
    int OnMessageBoxResult(int wParam, int lParam);
    // 0x7F3CD0: open the answer window (layout section "UserAnswer") with the selected request.
    void ShowUserAnswer();
    // 0x7F2F60: ShowDeleteConfirmation when a request is selected.
    void OnDeleteRequest();
    // 0x7F4EC0: select the request of the clicked row.
    void OnSlotClicked();
    // 0x7F5BA0: sort by the clicked sort button, then refill the empty rows.
    void OnSortClicked();

public:
    SlotMap             m_mapSlotsByControl;    // +0x7B0 every row by its row number (control id - 100)
    SlotMap             m_mapSlotsByRequest;    // +0x7BC the request rows by request id
    SlotList            m_listEmptySlots;       // +0x7C8 the filler rows, oldest first
    RequestList         m_listRequests;         // +0x7D4
    int                 m_nSelectedRequestId;   // +0x7E0 0: none
    BYTE                m_bySortKey;            // +0x7E4 SORT_BY_* of the last sort (not initialised)
    BYTE                m_pad7E5[3];            // +0x7E5
    CIFWnd**            m_ppSortButtons;        // +0x7E8 SORT_KEY_COUNT buttons (never set)
    CIFScrollManager*   m_pList;                // +0x7EC the rows (never set)
    BOOL                m_bSortAscending;       // +0x7F0 1 after construction
    DWORD               m_dw7F4;                // +0x7F4 not used

private:
    CIFCASRequestResult(const CIFCASRequestResult&);            // not defined
    CIFCASRequestResult& operator=(const CIFCASRequestResult&); // not defined
};

C_ASSERT(sizeof(CIFCASRequestResult) == 0x7F8);
C_ASSERT(offsetof(CIFCASRequestResult, m_mapSlotsByControl)  == 0x7B0);
C_ASSERT(offsetof(CIFCASRequestResult, m_mapSlotsByRequest)  == 0x7BC);
C_ASSERT(offsetof(CIFCASRequestResult, m_listEmptySlots)     == 0x7C8);
C_ASSERT(offsetof(CIFCASRequestResult, m_listRequests)       == 0x7D4);
C_ASSERT(offsetof(CIFCASRequestResult, m_nSelectedRequestId) == 0x7E0);
C_ASSERT(offsetof(CIFCASRequestResult, m_bySortKey)          == 0x7E4);
C_ASSERT(offsetof(CIFCASRequestResult, m_ppSortButtons)      == 0x7E8);
C_ASSERT(offsetof(CIFCASRequestResult, m_pList)              == 0x7EC);
C_ASSERT(offsetof(CIFCASRequestResult, m_bSortAscending)     == 0x7F0);

// 0x00EEC808: the CIFCASRequestResult runtime-class record (defined in CIFCASRequestResult.cpp).
extern SGWndRuntimeClass g_CIFCASRequestResultRuntimeClass;
