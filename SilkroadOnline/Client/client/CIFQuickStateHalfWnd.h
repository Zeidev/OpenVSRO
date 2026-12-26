#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CIFWnd.h"

class CIFGauge;

struct SGWndRuntimeClass;

// CIFQuickStateHalfWnd (RTTI .?AVCIFQuickStateHalfWnd@@): interface window 421, the quick-state bar of
// a monster / COS target (resinfo\ifquickstatehalfwnd.txt): one HP gauge (control 1, quick_hp.ddj).
// sizeof 0x370 (the factory CreateObject 0x55E100 allocates 880 bytes). Runtime-class record 0xEE79E8
// (registered at 0xD65BE0, deleter 0x55E030), base CIFWnd.
//
// Primary vtable 0xD89A1C (CIFWnd's 49 slots); overrides:
//   0 0x55E080 GetClassMetadataAddress   1 0x55E0F0 GetClassMetadataValue   2 0x55E170 ~CIFQuickStateHalfWnd
//   3 0x55E050 GetSharedDispatchMetadata 10 0x55E190 OnCreate
// Secondary (CTextBoard): only the destructor thunk (0x55E0E0).
class CIFQuickStateHalfWnd : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x55E080): the CIFQuickStateHalfWnd runtime-class record (0xEE79E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x55E0F0): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x55E090 (scalar deleting 0x55E170 frees through MemCacheFree).
    virtual ~CIFQuickStateHalfWnd();
    // slot 3 (0x55E050): the message map 0xD899C4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x55E190): the layout; the HP gauge empty with the HP bar texture. (CIFWnd::OnCreate is not called.) AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x55E060
    CIFQuickStateHalfWnd();

    // 0x55E100: factory create entry of the runtime-class record: MemCacheAlloc(0x370) + ctor; NULL
    // when the allocation fails.
    static CIFQuickStateHalfWnd* CreateObject();
    // 0x55E030: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFQuickStateHalfWnd* pObject);

    enum { CONTROL_HP_GAUGE = 1 };

    // 0x55E0B0 (CICharactor / CICMonsterNPC): the gauge shows fFill (0..1) at once (drawn, target and
    // base fill).
    void SetFill(float fFill);

public:
    CIFGauge* m_pHpGauge;   // +0x36C control 1 (OnCreate)

private:
    CIFQuickStateHalfWnd(const CIFQuickStateHalfWnd&);            // not defined
    CIFQuickStateHalfWnd& operator=(const CIFQuickStateHalfWnd&); // not defined
};

C_ASSERT(sizeof(CIFQuickStateHalfWnd) == 0x370);
C_ASSERT(offsetof(CIFQuickStateHalfWnd, m_pHpGauge) == 0x36C);

// 0xEE79E8: the CIFQuickStateHalfWnd runtime-class record (defined in CIFQuickStateHalfWnd.cpp).
extern SGWndRuntimeClass g_CIFQuickStateHalfWndRuntimeClass;
