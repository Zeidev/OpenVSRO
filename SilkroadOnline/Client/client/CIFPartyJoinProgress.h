#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFGauge;

// CIFPartyJoinProgress (RTTI .?AVCIFPartyJoinProgress@@, IFPartyJoinProgress.cpp): the "waiting for
// the party master" frame (resinfo\ifpartyjoinprogress.txt) the party match (state 1, 10 s) and the
// mentor match (state 2, 15 s) open while a join request is pending: a title, a message line and a
// gauge that fills over the waiting time; when it is full the owner window closes it again. sizeof
// 0x7C8 (the factory CreateObject 0x731F50 allocates 1992 bytes). Runtime-class record 0xEEB8A8
// (deleter 0x731E20), base CIFFrame.
//
// Primary vtable 0xDB3564 (CIFFrame's slots); overrides:
//   0 0x731E80 GetClassMetadataAddress   1 0x731F40 GetClassMetadataValue   2 0x731FC0 ~CIFPartyJoinProgress
//   5 0x7322E0 OnTimer                  10 0x7320E0 OnCreate              21 0x731FE0 SetExtentAlias
class CIFPartyJoinProgress : public CIFFrame
{
public:
    enum
    {
        CONTROL_MESSAGE   = 5,
        CONTROL_GAUGE     = 11,
        CONTROL_TITLE     = 50,     // created by OnCreate
        CONTROL_DRAG_AREA = 51,
        // SetJoinState
        STATE_NONE         = 0,
        STATE_PARTY_MATCH  = 1,
        STATE_MENTOR_MATCH = 2,
        TIMER_PROGRESS     = 1,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x731E80): the CIFPartyJoinProgress runtime-class record (0xEEB8A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x731F40): the record's +0x0C dword (0xEEB8B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x731E90 (scalar deleting 0x731FC0 frees through MemCacheFree).
    virtual ~CIFPartyJoinProgress();
    // slot 5 (0x7322E0): timer 1 fills the gauge over the waiting time; when it is full the timer stops
    // and the owner window (party match / mentor match) closes the progress.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7320E0): CIFFrame's create, the layout, the title and the drag area, the empty gauge;
    // the 200 ms progress timer starts. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x731FE0): CIFTileWnd's resize, then the title and the drag area follow the width.
    virtual int SetExtentAlias(int cx, int cy);

public:
    // 0x731E40
    CIFPartyJoinProgress();

    // 0x731F50: factory create entry of the runtime-class record: MemCacheAlloc(0x7C8) + ctor; NULL
    // when the allocation fails.
    static CIFPartyJoinProgress* CreateObject();
    // 0x731E20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPartyJoinProgress* pObject);

    // 0x732000: the request state; state 1 shows "<pRequester> ..." (pMaster is not used), state 2 the
    // duplicate-request error text.
    void SetJoinState(BYTE byState, const LWString* pRequester, const LWString* pMaster);

private:
    // 0x731EB0: the title and the drag area span the width (less 21 pixels); the drag area's resize result.
    int LayoutHeader();

public:
    CIFStatic*  m_pTitle;           // +0x7B0 control 50
    CIFWnd*     m_pDragArea;        // +0x7B4 control 51 (a CIFDragableArea)
    CIFGauge*   m_pGauge;           // +0x7B8 control 11
    float       m_fDuration;        // +0x7BC the waiting time once it ran out (10000 / 15000 ms; else 0)
    DWORD       m_dwStartTick;      // +0x7C0 GetTickCount at OnCreate
    BYTE        m_byJoinState;      // +0x7C4 SetJoinState
    BYTE        m_pad7C5[3];        // +0x7C5

private:
    CIFPartyJoinProgress(const CIFPartyJoinProgress&);            // not defined
    CIFPartyJoinProgress& operator=(const CIFPartyJoinProgress&); // not defined
};

C_ASSERT(sizeof(CIFPartyJoinProgress) == 0x7C8);
C_ASSERT(offsetof(CIFPartyJoinProgress, m_pTitle)      == 0x7B0);
C_ASSERT(offsetof(CIFPartyJoinProgress, m_pGauge)      == 0x7B8);
C_ASSERT(offsetof(CIFPartyJoinProgress, m_fDuration)   == 0x7BC);
C_ASSERT(offsetof(CIFPartyJoinProgress, m_dwStartTick) == 0x7C0);
C_ASSERT(offsetof(CIFPartyJoinProgress, m_byJoinState) == 0x7C4);

// 0x00EEB8A8: the CIFPartyJoinProgress runtime-class record (defined in CIFPartyJoinProgress.cpp).
extern SGWndRuntimeClass g_CIFPartyJoinProgressRuntimeClass;
