#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFStatic;

// CIFVerticalSpinCtrl (RTTI .?AVCIFVerticalSpinCtrl@@): a number box with up / down arrow buttons
// (ids 2 / 3, CIFButton) on its right and the value label (id 1) over a black stretch frame. The value
// steps by m_nStep inside [m_nMin, m_nMax] (the mouse wheel too) and is shown divided by m_fDivisor
// with m_byDecimals decimals; a change is bubbled up as the slider value message (0x2806B). sizeof
// 0x388 (registration call 0xD6B550, factory 0x658530, deleter 0x6582B0). Runtime-class record
// 0xEE98E8, base CIFWnd.
//
// Primary vtable 0xD9F234 (CIFWnd's 49 slots); overrides:
//   0 0x658340 GetClassMetadataAddress   1 0x658520 GetClassMetadataValue   2 0x6585A0 ~CIFVerticalSpinCtrl
//   3 0x6582D0 GetSharedDispatchMetadata 10 0x658740 OnCreate   36 0x658690 OnMouseWheel
// Secondary (CTextBoard) 0xD9F1EC: 5 0x658370 SetLayoutValue1, 6 0x658390 SetLayoutValue2 (both passed to
// the value label). Message map 0xD9F1E0 (handlers stored by 0xD6B560): Decrement 0x658650, Increment
// 0x658670.
class CIFVerticalSpinCtrl : public CIFWnd
{
public:
    enum
    {
        CONTROL_VALUE       = 1,    // CIFStatic
        CONTROL_UP          = 2,    // CIFButton
        CONTROL_DOWN        = 3,    // CIFButton
        BUTTON_WIDTH        = 20,
        BUTTON_HEIGHT       = 12,
        MAX_DECIMALS        = 4,
        MSG_VALUE_CHANGED   = 0x2806B,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x658340): the CIFVerticalSpinCtrl runtime-class record (0xEE98E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x658520): the record's +0x0C dword (0xEE98F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x658350 (scalar deleting 0x6585A0 frees through MemCacheFree).
    virtual ~CIFVerticalSpinCtrl();
    // slot 3 (0x6582D0): the CIFVerticalSpinCtrl message map (0xD9F1E0).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x658740): the frame, the two arrow buttons and the value label. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x658690): the wheel steps the value (forward: down, back: up). 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

    // --- CTextBoard slot overrides (secondary vtable) ---
    // slot 5 (0x658370): the value label's layout value 1.
    virtual int SetLayoutValue1(int value);
    // slot 6 (0x658390): the value label's layout value 2.
    virtual int SetLayoutValue2(int value);

public:
    // 0x6582E0
    CIFVerticalSpinCtrl();

    // 0x658530: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFVerticalSpinCtrl* CreateObject();
    // 0x6582B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFVerticalSpinCtrl* pObject);

    // 0x6583B0: the value is shown divided by fDivisor (at least 0.1) with byDecimals decimals (at
    // most 4).
    void SetDisplayFormat(float fDivisor, BYTE byDecimals);
    // 0x6583F0: the label shows the value.
    void RefreshValueLabel();
    // 0x6585C0: the value nValue (clamped), shown; bNotify bubbles the change up.
    void SetValue(int nValue, BOOL bNotify);
    // 0x6586C0: the range of nFirst / nSecond (either order), the step, and the value nValue unless it
    // is 0x80000000 / 0x80000001 (keep the current); the value is clamped and shown.
    void SetRange(int nFirst, int nSecond, int nStep, int nValue);
    // 0x6584E0 (inlined)
    int  GetValue() const               { return m_nValue; }

    // --- message-map handlers ---
    // 0x658650: one step down, notified.
    void Decrement();
    // 0x658670: one step up, notified.
    void Increment();

public:
    CIFStatic*  m_pValueLabel;      // +0x36C id 1 (ctor NULL)
    float       m_fDivisor;         // +0x370 (ctor 1.0)
    BYTE        m_byDecimals;       // +0x374 (ctor 0)
    BYTE        m_pad375[3];        // +0x375
    int         m_nMin;             // +0x378 (ctor 0)
    int         m_nMax;             // +0x37C (ctor 100)
    int         m_nValue;           // +0x380 (ctor 0)
    int         m_nStep;            // +0x384 (ctor 1)

private:
    CIFVerticalSpinCtrl(const CIFVerticalSpinCtrl&);            // not defined
    CIFVerticalSpinCtrl& operator=(const CIFVerticalSpinCtrl&); // not defined
};

C_ASSERT(sizeof(CIFVerticalSpinCtrl) == 0x388);
C_ASSERT(offsetof(CIFVerticalSpinCtrl, m_pValueLabel) == 0x36C);
C_ASSERT(offsetof(CIFVerticalSpinCtrl, m_fDivisor) == 0x370);
C_ASSERT(offsetof(CIFVerticalSpinCtrl, m_byDecimals) == 0x374);
C_ASSERT(offsetof(CIFVerticalSpinCtrl, m_nMin) == 0x378);
C_ASSERT(offsetof(CIFVerticalSpinCtrl, m_nValue) == 0x380);
C_ASSERT(offsetof(CIFVerticalSpinCtrl, m_nStep) == 0x384);

// 0x00EE98E8: the CIFVerticalSpinCtrl runtime-class record (defined in CIFVerticalSpinCtrl.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFVerticalSpinCtrlRuntimeClass;
