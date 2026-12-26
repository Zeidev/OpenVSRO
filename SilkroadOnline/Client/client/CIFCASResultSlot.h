#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFCASResultSlot (RTTI .?AVCIFCASResultSlot@@): one row of the customer-service request list
// (CIFCASRequestResult, layout resinfo\ifcasresultslot.txt): the request text cut to 170 pixels
// (control 11) and its date (control 10) on a guild-style bar that shows the selection. A click on a
// row with a request bubbles the row's control id to the list. sizeof 0x3CC (the factory CreateObject
// 0x7F6500 allocates 972 bytes). Runtime-class record 0xEEC848 (registered at 0xD73A10, deleter
// 0x7F6330), base CIFWnd.
//
// Primary vtable 0xDCE9A4 (CIFWnd's layout); overrides:
//   0 0x7F6400 GetClassMetadataAddress   1 0x7F6420 GetClassMetadataValue   2 0x7F6570 ~CIFCASResultSlot
//  10 0x7F66A0 OnCreate                 17 0x7F6350 DispatchInputTree
class CIFCASResultSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_DATE    = 10,
        CONTROL_TEXT    = 11,
        TEXT_WIDTH      = 170,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7F6400): the CIFCASResultSlot runtime-class record (0xEEC848).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7F6420): the record's +0x0C dword (0xEEC854, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7F6430 (scalar deleting 0x7F6570 frees through MemCacheFree).
    virtual ~CIFCASResultSlot();
    // slot 10 (0x7F66A0): the layout and the two text controls. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x7F6350): a left-button release on a row with a request bubbles the row's control id
    // (message 0). 1.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x7F6390
    CIFCASResultSlot();

    // 0x7F6500: factory create entry of the runtime-class record: MemCacheAlloc(0x3CC) + ctor; NULL
    // when the allocation fails.
    static CIFCASResultSlot* CreateObject();
    // 0x7F6330: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCASResultSlot* pObject);

    // 0x7F6590 (CIFCASRequestResult::AddRequestSlot): the request dwRequestId with its text and date.
    void SetRequestData(DWORD dwRequestId, LWString strText, LWString strDate);
    // 0x7F6710: the selected / plain bar.
    void SetSelected(bool bSelected);
    // 0x7F2350 (CIFCASRequestResult::SortRequests): a copy of the date (sort key 0).
    LWString GetDate() const { return m_strDate; }
    // 0x7F2390 (CIFCASRequestResult::SortRequests): a copy of the text (sort key 1).
    LWString GetRequestText() const { return m_strText; }

public:
    DWORD       m_dwRequestId;      // +0x36C the shown request (0: an empty row)
    CIFWnd*     m_pText;            // +0x370 control 11
    CIFWnd*     m_pDate;            // +0x374 control 10
    LWString    m_strReserved;      // +0x378 never written by the original
    LWString    m_strDate;          // +0x394 "yyyy-mm-dd hh:mm:ss"
    LWString    m_strText;          // +0x3B0

private:
    CIFCASResultSlot(const CIFCASResultSlot&);            // not defined
    CIFCASResultSlot& operator=(const CIFCASResultSlot&); // not defined
};

C_ASSERT(sizeof(CIFCASResultSlot) == 0x3CC);
C_ASSERT(offsetof(CIFCASResultSlot, m_dwRequestId) == 0x36C);
C_ASSERT(offsetof(CIFCASResultSlot, m_pText)       == 0x370);
C_ASSERT(offsetof(CIFCASResultSlot, m_pDate)       == 0x374);
C_ASSERT(offsetof(CIFCASResultSlot, m_strReserved) == 0x378);
C_ASSERT(offsetof(CIFCASResultSlot, m_strDate)     == 0x394);
C_ASSERT(offsetof(CIFCASResultSlot, m_strText)     == 0x3B0);

// 0x00EEC848: the CIFCASResultSlot runtime-class record (defined in CIFCASResultSlot.cpp).
extern SGWndRuntimeClass g_CIFCASResultSlotRuntimeClass;
