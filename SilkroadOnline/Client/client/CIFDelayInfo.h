#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFGauge;

// CIFDelayInfo (RTTI .?AVCIFDelayInfo@@): one casting gauge of the delay gauge board (layout
// resinfo\ifdelayinfo.txt): a gauge (control 10) filling up over the delay, a cancel control
// (control 11) and the caption (control 12, the item / quest / message the delay is for). The board
// (CIFDelayGaugeBoard) creates one per running delay kind and is told when the time ran out.
// sizeof 0x388 (registration 0xD71B80). Runtime-class record 0xEEC1C8 (deleter 0x7B18D0, factory
// 0x7B1AE0), base CIFWnd.
//
// Primary vtable 0xDBCC5C (CIFWnd's 49 slots); overrides:
//   0 0x7B1930 GetClassMetadataAddress   1 0x7B1AD0 GetClassMetadataValue   2 0x7B1B50 ~CIFDelayInfo
//   3 0x7B18F0 GetSharedDispatchMetadata 10 0x7B1B70 OnCreate   12 0x7B1960 UpdateChildrenAndOrder
// Secondary (CTextBoard) 0xDBCC14: only the dtor thunk. Message map 0xDBCC08 (entries 0xEBF008,
// handler stored by 0xD71BB0): its one entry -> CancelDelay 0x7B1A10.
class CIFDelayInfo : public CIFWnd
{
public:
    // The delay kinds (m_byKind); the board keeps one gauge per kind.
    enum
    {
        DELAY_TELEPORT_ITEM = 0,   // a teleport item (its caption: the item name); the item's first param ms
        DELAY_OPERATION     = 1,   // a quest collecting operation ("SN_" + the quest code name)
        DELAY_GUILD_RECALL  = 2,   // the guild recall (UIIT_MSG_GUILD_RECALL_MESSAGE)
        DELAY_TARGETING     = 3,   // a targeting item (5 seconds)
        DELAY_SILK_MALL     = 4,   // a silk-mall item (its linked skill's third param ms)
    };

    enum
    {
        CONTROL_GAUGE   = 10,
        CONTROL_CANCEL  = 11,
        CONTROL_CAPTION = 12,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7B1930): the CIFDelayInfo runtime-class record (0xEEC1C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7B1AD0): the record's +0x0C dword (0xEEC1D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7B1940 (scalar deleting 0x7B1B50 frees through MemCacheFree).
    virtual ~CIFDelayInfo();
    // slot 3 (0x7B18F0): the CIFDelayInfo message map (0xDBCC08).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7B1B70): the layout's "Create" section and the three controls. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7B1960): count the remaining time down by the frame time (at 0 the board handles the
    // expired kind) and fill the gauge with the elapsed part of the delay.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x7B1900
    CIFDelayInfo();

    // 0x7B1AE0: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFDelayInfo* CreateObject();
    // 0x7B18D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFDelayInfo* pObject);

    // 0x7B1A10 (message-map handler): cancel the casting at the server; a targeting / silk-mall delay
    // also ends at once (its gauge removed, the targeting mode left).
    void  CancelDelay();
    // 0x7B1A90
    BYTE  GetDelayKind() const               { return m_byKind; }
    // 0x7B1AA0
    DWORD SetDuration(DWORD dwMs)            { m_dwDuration = dwMs; return dwMs; }
    // 0x7B1AB0
    DWORD SetRemainingTime(DWORD dwMs)       { m_dwRemaining = dwMs; return dwMs; }
    // 0x7B1BF0: the gauge picture, caption and duration of a delay of kind byKind for dwArg (an item
    // id, a quest id) lasting dwSeconds (the kinds with a server-sent time); the gauge starts empty.
    void  SetupByType(BYTE byKind, DWORD dwArg, DWORD dwSeconds);

public:
    DWORD       m_dwRemaining;     // +0x36C ms left (0: not running)
    DWORD       m_dwDuration;      // +0x370 ms of the whole delay
    BYTE        m_byKind;          // +0x374 DELAY_* (ctor 0)
    BYTE        m_pad375[3];       // +0x375
    DWORD       m_dwArg;           // +0x378 the item / quest id the delay is for (ctor 0)
    CIFGauge*   m_pGauge;          // +0x37C control 10
    CIFWnd*     m_pCancel;         // +0x380 control 11
    CIFWnd*     m_pCaption;        // +0x384 control 12

private:
    CIFDelayInfo(const CIFDelayInfo&);            // not defined
    CIFDelayInfo& operator=(const CIFDelayInfo&); // not defined
};

C_ASSERT(sizeof(CIFDelayInfo) == 0x388);
C_ASSERT(offsetof(CIFDelayInfo, m_dwRemaining) == 0x36C);
C_ASSERT(offsetof(CIFDelayInfo, m_byKind) == 0x374);
C_ASSERT(offsetof(CIFDelayInfo, m_dwArg) == 0x378);
C_ASSERT(offsetof(CIFDelayInfo, m_pGauge) == 0x37C);
C_ASSERT(offsetof(CIFDelayInfo, m_pCaption) == 0x384);

// 0x00EEC1C8: the CIFDelayInfo runtime-class record (defined in CIFDelayInfo.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFDelayInfoRuntimeClass;
