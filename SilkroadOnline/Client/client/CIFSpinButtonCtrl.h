#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFSpinButtonCtrl (RTTI .?AVCIFSpinButtonCtrl@@): a page / number spinner - a value label (control 0)
// between a decrement button (control 1) and an increment button (control 2) from the layout
// resinfo\ifspincontrol.txt, on the str_slot_02 background. The value runs from m_nMinimum to
// m_nMaximum and is shown one-based; a step notifies the parent with the control id. sizeof 0x384 (the
// factory CreateObject 0x658090 allocates 900 bytes). Runtime-class record 0xEE98C8 (registered at
// 0xD6B4C0, deleter 0x657F00), base CIFWnd.
//
// Primary vtable 0xD9F0EC (CIFWnd's 49 slots); overrides:
//   0 0x657F70 GetClassMetadataAddress   1 0x658080 GetClassMetadataValue   2 0x658100 ~CIFSpinButtonCtrl
//   3 0x657F20 GetSharedDispatchMetadata 10 0x6581A0 OnCreate             17 0x657FA0 DispatchInputTree
// Secondary (CTextBoard, 0xD9F0A4): only slot 0 0x658070 (dtor thunk).
// Message map 0xD9F094 (entries filled by the dynamic initializer after 0xD6B4C0): OnDecrement
// (0x658120, button 1) and OnIncrement (0x658160, button 2).
class CIFSpinButtonCtrl : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x657F70): the CIFSpinButtonCtrl runtime-class record (0xEE98C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x658080): the record's +0x0C dword (0xEE98D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x657F80 (scalar deleting 0x658100 frees through MemCacheFree).
    virtual ~CIFSpinButtonCtrl();
    // slot 3 (0x657F20): the message map 0xD9F094.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6581A0): build the layout (CIFWnd's own OnCreate is not called), take the three
    // controls, the background picture and show the value. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x657FA0): no input of its own (AL=0).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x657F30
    CIFSpinButtonCtrl();

    // 0x658090: factory create entry of the runtime-class record: MemCacheAlloc(0x384) + ctor; NULL
    // when the allocation fails.
    static CIFSpinButtonCtrl* CreateObject();
    // 0x657F00: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSpinButtonCtrl* pObject);

    // 0x658010 / 0x658020 (inlined)
    int  SetMaximum(int nMaximum)     { m_nMaximum = nMaximum; return nMaximum; }
    int  GetMaximum() const           { return m_nMaximum; }
    // 0x658030 / 0x658040 (inlined)
    int  SetMinimum(int nMinimum)     { m_nMinimum = nMinimum; return nMinimum; }
    int  GetMinimum() const           { return m_nMinimum; }
    // 0x658050 / 0x658060 (inlined)
    int  SetValue(int nValue)         { m_nValue = nValue; return nValue; }
    int  GetValue() const             { return m_nValue; }

    // 0x657FB0: the label shows the value one-based ("%d").
    void UpdateValueText();

    // --- message-map handlers ---
    // 0x658120: button 1: one down unless at the minimum; the label, then the parent is told (the
    // message carries this control id, no sender).
    void OnDecrement();
    // 0x658160: button 2: one up unless at the maximum; as OnDecrement.
    void OnIncrement();

    enum
    {
        CONTROL_VALUE     = 0,
        CONTROL_DECREMENT = 1,
        CONTROL_INCREMENT = 2
    };

public:
    CIFWnd* m_pDecrementButton;   // +0x36C control 1 (ctor NULL)
    CIFWnd* m_pIncrementButton;   // +0x370 control 2 (ctor NULL)
    CIFWnd* m_pValueText;         // +0x374 control 0 (not set by the ctor)
    int     m_nMaximum;           // +0x378 (ctor 1)
    int     m_nMinimum;           // +0x37C (ctor 0)
    int     m_nValue;             // +0x380 (ctor 0)

private:
    // The value notification: the parent gets this control id.
    void NotifyParent();

    CIFSpinButtonCtrl(const CIFSpinButtonCtrl&);            // not defined
    CIFSpinButtonCtrl& operator=(const CIFSpinButtonCtrl&); // not defined
};

C_ASSERT(sizeof(CIFSpinButtonCtrl) == 0x384);
C_ASSERT(offsetof(CIFSpinButtonCtrl, m_pDecrementButton) == 0x36C);
C_ASSERT(offsetof(CIFSpinButtonCtrl, m_pIncrementButton) == 0x370);
C_ASSERT(offsetof(CIFSpinButtonCtrl, m_pValueText)       == 0x374);
C_ASSERT(offsetof(CIFSpinButtonCtrl, m_nMaximum)         == 0x378);
C_ASSERT(offsetof(CIFSpinButtonCtrl, m_nMinimum)         == 0x37C);
C_ASSERT(offsetof(CIFSpinButtonCtrl, m_nValue)           == 0x380);

// 0x00EE98C8: the CIFSpinButtonCtrl runtime-class record (defined in CIFSpinButtonCtrl.cpp).
extern SGWndRuntimeClass g_CIFSpinButtonCtrlRuntimeClass;
