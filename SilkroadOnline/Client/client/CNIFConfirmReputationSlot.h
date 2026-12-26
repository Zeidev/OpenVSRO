#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFSlot.h"

class CNIFStatic;
class CNIFBothSidesGauge;
struct SGWndRuntimeClass;

// CNIFConfirmReputationSlot (RTTI .?AVCNIFConfirmReputationSlot@@, sriflib): one shrine of the Egypt
// shrine reputation window (CNIFConfirmReputation, controls 4 / 20): the entering unions (8), the
// entrance time (10), the reputation period (12), the two-sided reputation gauge (14) and its two values
// (18 / 19). sizeof 0x360 (factory CreateObject 0x590920 allocates 864 bytes). Runtime-class record
// 0xEE82B0 (registered at 0xD66E10), base CNIFSlot.
//
// Primary vtable (CNIFSlot's layout); overrides:
//   0 0x590890 GetClassMetadataAddress   1 0x590910 GetClassMetadataValue
//   2 0x590990 ~CNIFConfirmReputationSlot  3 0x590860 GetSharedDispatchMetadata
//  10 0x5908C0 OnCreate
// Secondary (CNIFTextBoard): 0 0x590900 dtor thunk.
// Message map 0xD8E8E0: one entry, the shared stub 0x5908D0 (`xor eax, eax; retn 8`, not ported).
class CNIFConfirmReputationSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x590890): the CNIFConfirmReputationSlot runtime-class record (0xEE82B0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x590910): the record's +0x0C dword (0xEE82BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5908A0 (scalar deleting 0x590990 frees through MemCacheFree).
    virtual ~CNIFConfirmReputationSlot();
    // slot 3 (0x590860): the message map 0xD8E8E0.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x5908D0: command 0x8065 (the layout is loaded): nothing to bind. 0.
    int OnBindControls(const int* pInfo, const void* pArgument);
    // slot 10 (0x5908C0, `retn 4`): accept (1).
    virtual char OnCreate(int nParam);

public:
    // 0x590870
    CNIFConfirmReputationSlot();

    // 0x590920: factory create entry of the runtime-class record: MemCacheAlloc(0x360) + ctor; NULL
    // when the allocation fails.
    static CNIFConfirmReputationSlot* CreateObject();
    // 0x590840: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFConfirmReputationSlot* pObject);

    // 0x590C70 (CNIFConfirmReputation): the bold "[ title ]" headers and the controls; the gauge's
    // green / orange halves with 10 % minimum fills.
    void InitializeControls();
    // 0x5909B0 (CNIFConfirmReputation): the two reputation values ("<n>pt") and the gauge.
    void SetReputation(int nReputationA, int nReputationB);
    // 0x590B30 (stdcall in the original, this unused): the text of the entering unions byUnionKind.
    LWString BuildUnionText(BYTE byUnionKind);
    // 0x591010 (CNIFConfirmReputation): the unions, the entrance time and the period
    // "<period start> ~ <entrance time>" (each four numbers of "UIIT_STT_SCHEDULE").
    void SetShrineSchedule(BYTE byUnionKind, const BYTE* pbyEntranceTime, const BYTE* pbyPeriodStart);

private:
    enum
    {
        CONTROL_UNION_TITLE  = 7,
        CONTROL_UNION        = 8,
        CONTROL_TIME_TITLE   = 9,
        CONTROL_TIME         = 10,
        CONTROL_PERIOD_TITLE = 11,
        CONTROL_PERIOD       = 12,
        CONTROL_GAUGE        = 14,
        CONTROL_VALUE_A      = 18,
        CONTROL_VALUE_B      = 19,
    };
    // BuildUnionText's kinds.
    enum { UNION_NONE = 0, UNION_MERCHANT_HUNTER = 1, UNION_THIEF = 2, UNION_ALL = 3 };
    enum { GAUGE_MIN_FILL_PERCENT = 10 };

public:
    CNIFStatic*         m_pUnion;     // +0x348 control 8
    CNIFStatic*         m_pTime;      // +0x34C control 10
    CNIFStatic*         m_pPeriod;    // +0x350 control 12
    CNIFBothSidesGauge* m_pGauge;     // +0x354 control 14
    CNIFStatic*         m_pValueA;    // +0x358 control 18
    CNIFStatic*         m_pValueB;    // +0x35C control 19

private:
    CNIFConfirmReputationSlot(const CNIFConfirmReputationSlot&);            // not defined
    CNIFConfirmReputationSlot& operator=(const CNIFConfirmReputationSlot&); // not defined
};

C_ASSERT(sizeof(CNIFConfirmReputationSlot) == 0x360);
C_ASSERT(offsetof(CNIFConfirmReputationSlot, m_pUnion)  == 0x348);
C_ASSERT(offsetof(CNIFConfirmReputationSlot, m_pGauge)  == 0x354);
C_ASSERT(offsetof(CNIFConfirmReputationSlot, m_pValueB) == 0x35C);

// 0x00EE82B0: the CNIFConfirmReputationSlot runtime-class record (defined in CNIFConfirmReputationSlot.cpp).
extern SGWndRuntimeClass g_CNIFConfirmReputationSlotRuntimeClass;
