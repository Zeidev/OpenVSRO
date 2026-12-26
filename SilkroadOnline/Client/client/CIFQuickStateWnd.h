#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

class CIFGauge;

struct SGWndRuntimeClass;

// CIFQuickStateWnd (RTTI .?AVCIFQuickStateWnd@@): interface window 420, the quick-state bars of a
// player target (resinfo\ifquickstatewnd.txt): the HP gauge (control 1, quick_hp.ddj) and the MP gauge
// (control 2, quick_mp.ddj). sizeof 0x374 (the factory CreateObject 0x55E350 allocates 884 bytes).
// Runtime-class record 0xEE7A30 (registered at 0xD65C40, deleter 0x55E250), base CIFWnd.
//
// Primary vtable 0xD89B8C (CIFWnd's 49 slots); overrides:
//   0 0x55E2A0 GetClassMetadataAddress   1 0x55E340 GetClassMetadataValue   2 0x55E3C0 ~CIFQuickStateWnd
//   3 0x55E270 GetSharedDispatchMetadata 10 0x55E3E0 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x55E330).
class CIFQuickStateWnd : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x55E2A0): the CIFQuickStateWnd runtime-class record (0xEE7A30).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55E340): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55E2B0 (scalar deleting 0x55E3C0 frees through MemCacheFree).
    virtual ~CIFQuickStateWnd();
    // slot 3 (0x55E270): the message map 0xD89B38.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x55E3E0): the layout; both gauges empty with their bar textures. (CIFWnd::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x55E280
    CIFQuickStateWnd();

    // 0x55E350: factory create entry of the runtime-class record: MemCacheAlloc(0x374) + ctor; NULL
    // when the allocation fails.
    static CIFQuickStateWnd* CreateObject();
    // 0x55E250: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuickStateWnd* pObject);

    enum { CONTROL_HP_GAUGE = 1, CONTROL_MP_GAUGE = 2 };

    // 0x55E2D0 (CICharactor): the HP gauge shows fFill (0..1) at once (drawn, target and base fill).
    void SetPrimaryFill(float fFill);
    // 0x55E300 (CICharactor): the MP gauge likewise.
    void SetSecondaryFill(float fFill);

public:
    CIFGauge* m_pHpGauge;   // +0x36C control 1 (OnCreate)
    CIFGauge* m_pMpGauge;   // +0x370 control 2 (OnCreate)

private:
    CIFQuickStateWnd(const CIFQuickStateWnd&);            // not defined
    CIFQuickStateWnd& operator=(const CIFQuickStateWnd&); // not defined
};

C_ASSERT(sizeof(CIFQuickStateWnd) == 0x374);
C_ASSERT(offsetof(CIFQuickStateWnd, m_pHpGauge) == 0x36C);
C_ASSERT(offsetof(CIFQuickStateWnd, m_pMpGauge) == 0x370);

// 0xEE7A30: the CIFQuickStateWnd runtime-class record (defined in CIFQuickStateWnd.cpp).
extern SGWndRuntimeClass g_CIFQuickStateWndRuntimeClass;
