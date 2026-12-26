#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LList

class CIFDelayInfo;

// CIFDelayGaugeBoard (RTTI .?AVCIFDelayGaugeBoard@@): the casting gauges above the quick slots
// (interface window 40). It holds one CIFDelayInfo per running delay kind (a teleport item, a quest
// operation, the guild recall, a targeting item, a silk-mall item), stacked upwards 38 pixels apart,
// and ends the delay when its gauge runs out. sizeof 0x388 (the factory CreateObject 0x7B0D10
// allocates 904 bytes). Runtime-class record 0xEEC1A8 (registered at 0xD71B50, deleter 0x7B0730),
// base CIFWnd; no message map of its own.
//
// Primary vtable 0xDBCB04 (CIFWnd's 49 slots); overrides:
//   0 0x7B0B90 GetClassMetadataAddress   1 0x7B0BB0 GetClassMetadataValue   2 0x7B0C20 ~CIFDelayGaugeBoard
//   10 0x7B0760 OnCreate   12 0x7B0770 UpdateChildrenAndOrder (empty)
// Secondary (CTextBoard) 0xDBCABC: only the dtor thunk.
class CIFDelayGaugeBoard : public CIFWnd
{
public:
    typedef LList<CIFDelayInfo*>::Type DelayList;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7B0B90): the CIFDelayGaugeBoard runtime-class record (0xEEC1A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7B0BB0): the record's +0x0C dword (0xEEC1B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7B0B40 (scalar deleting 0x7B0C20 frees through MemCacheFree).
    virtual ~CIFDelayGaugeBoard();
    // slot 10 (0x7B0760): nothing to build (the gauges are created per delay). AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7B0770): no per-frame update.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x7B0C80
    CIFDelayGaugeBoard();

    // 0x7B0D10: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFDelayGaugeBoard* CreateObject();
    // 0x7B0730: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFDelayGaugeBoard* pObject);

    // 0x7B07A0 (inlined): the silk-mall item argument of the running DELAY_SILK_MALL gauge.
    DWORD GetDelayState() const      { return m_dwSilkMallArg; }

    // 0x7B1300: delete every gauge window and empty the list; no casting.
    void  ClearDelays();
    // 0x7B1380: the id (item / quest) of the gauge of kind byKind; 0 when none runs.
    DWORD GetOperationIdByType(BYTE byKind);
    // 0x7B1470: place the board above the quick slots (centred, or at x 405 on an 800-wide screen)
    // and stack the gauges upwards from its rect, the newest lowest.
    void  LayoutDelays();
    // 0x7B15A0: start a gauge of kind byKind for dwArg lasting dwSeconds (replacing a running one of
    // that kind); the operation / targeting / silk-mall kinds count as casting, a silk-mall gauge
    // keeps nSilkMallArg.
    void  AddDelay(BYTE byKind, DWORD dwArg, DWORD dwSeconds, int nSilkMallArg);
    // 0x7B1740: delete the gauge of kind byKind (if any); the casting kinds end the casting.
    void  RemoveDelay(BYTE byKind);
    // 0x7B1800: the gauge of kind byKind ran out: the operation / silk-mall gauges are removed; a
    // targeting gauge is removed and the targeting item is used on what was picked.
    void  OnDelayExpired(BYTE byKind);

public:
    BYTE        m_bCasting;         // +0x36C a casting kind runs (ctor 0)
    BYTE        m_pad36D[3];        // +0x36D
    DelayList   m_delays;           // +0x370 the gauges, oldest first
    int         m_nLayoutOffsetX;   // +0x37C (ctor 0; only the dead setter 0x7B0780 writes these)
    int         m_nLayoutOffsetY;   // +0x380
    DWORD       m_dwSilkMallArg;    // +0x384 AddDelay's argument of a DELAY_SILK_MALL gauge (ctor 0)

private:
    CIFDelayGaugeBoard(const CIFDelayGaugeBoard&);            // not defined
    CIFDelayGaugeBoard& operator=(const CIFDelayGaugeBoard&); // not defined
};

C_ASSERT(sizeof(CIFDelayGaugeBoard) == 0x388);
C_ASSERT(offsetof(CIFDelayGaugeBoard, m_bCasting) == 0x36C);
C_ASSERT(offsetof(CIFDelayGaugeBoard, m_delays) == 0x370);
C_ASSERT(offsetof(CIFDelayGaugeBoard, m_nLayoutOffsetX) == 0x37C);
C_ASSERT(offsetof(CIFDelayGaugeBoard, m_dwSilkMallArg) == 0x384);

// 0x00EEC1A8: the CIFDelayGaugeBoard runtime-class record (defined in CIFDelayGaugeBoard.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFDelayGaugeBoardRuntimeClass;
