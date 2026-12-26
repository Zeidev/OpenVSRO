#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LList

struct SGWndRuntimeClass;

// CAlramGuideMgrWnd (RTTI .?AVCAlramGuideMgrWnd@@): interface control 158, the row of alarm-guide icons
// (40 x 40, one per guide kind, created on demand by control id) laid out right to left from the
// window's position, 42 pixels apart, wrapping every 4 icons to a new row 44 pixels lower. sizeof 0x37C
// (the factory CreateObject 0x65C000 allocates 892 bytes). Runtime-class record 0xEE99A8 (registered at
// 0xD6B830, deleter 0x65BB60), base CIFWnd.
//
// Primary vtable 0xD9FA94 (CIFWnd's 49 slots); overrides:
//   0 0x65BFD0 GetClassMetadataAddress   1 0x65BFF0 GetClassMetadataValue   2 0x65C900 ~CAlramGuideMgrWnd
//  10 0x65BB80 OnCreate
// Secondary (CTextBoard): only the destructor thunk.
class CAlramGuideMgrWnd : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x65BFD0): the CAlramGuideMgrWnd runtime-class record (0xEE99A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65BFF0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65C660 (scalar deleting 0x65C900 frees through MemCacheFree).
    virtual ~CAlramGuideMgrWnd();
    // slot 10 (0x65BB80): shown; accept. (CIFWnd::OnCreate is not called.)
    virtual char OnCreate(int nParam);

public:
    // 0x65BF50
    CAlramGuideMgrWnd();

    // 0x65C000: factory create entry of the runtime-class record: MemCacheAlloc(0x37C) + ctor; NULL
    // when the allocation fails.
    static CAlramGuideMgrWnd* CreateObject();
    // 0x65BB60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CAlramGuideMgrWnd* pObject);

    enum
    {
        GUIDE_EVENT                 = 41,       // CIFEventGuide
        GUIDE_QUEST_INFO            = 46,       // CIFQuestInfoGuide
        GUIDE_LETTER_ALARM          = 55,       // CIFLetterAlarmGuide
        GUIDE_CONFIRM_REPUTATION    = 165,      // CIFConfirmReputationGuide
        GUIDE_SERVER_EVENT          = 179,      // CIFServerEventGuide
        GUIDE_OPEN_MARKET           = 198,      // CIFOpenMarketAlramGuide
        GUIDE_EVENT_SECOND          = 30006,    // CIFEventGuideSecond
    };

    // 0x65C540 (the open market packets): a guide window with control id nControlId exists.
    char HasGuideWindow(int nControlId);
    // 0x65C6F0: the guide window of nControlId, created (40 x 40) and appended when missing; NULL for an
    // unknown id (a NULL entry is still appended).
    CIFWnd* GetOrCreateGuideWindow(UINT nControlId);
    // 0x65C870: the guide window of nControlId scheduled for deletion and dropped; the rest laid out.
    void RemoveGuideWindow(int nControlId);

private:
    // 0x65C430: the icons placed right to left from the window's position.
    void LayoutGuideWindows();
    // 0x65C4F0: every guide window scheduled for deletion (the list is kept).
    void DestroyGuideWindows();

public:
    BYTE                    m_byCreatedCount;   // +0x36C guides created so far (never decreased; ctor 0)
    BYTE                    m_abyPad36D[3];     // +0x36D
    LList<CIFWnd*>::Type     m_listGuides;       // +0x370 the guide windows, in creation order

private:
    CAlramGuideMgrWnd(const CAlramGuideMgrWnd&);            // not defined
    CAlramGuideMgrWnd& operator=(const CAlramGuideMgrWnd&); // not defined
};

C_ASSERT(sizeof(CAlramGuideMgrWnd) == 0x37C);
C_ASSERT(offsetof(CAlramGuideMgrWnd, m_byCreatedCount) == 0x36C);
C_ASSERT(offsetof(CAlramGuideMgrWnd, m_listGuides)     == 0x370);

// 0xEE99A8: the CAlramGuideMgrWnd runtime-class record (defined in CAlramGuideMgrWnd.cpp).
extern SGWndRuntimeClass g_CAlramGuideMgrWndRuntimeClass;
