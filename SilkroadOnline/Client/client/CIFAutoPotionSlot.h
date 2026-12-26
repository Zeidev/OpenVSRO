#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CIFCheckBox;
class CIFComboBox;
class CIFSliderCtrl;

// CIFAutoPotionSlot (RTTI .?AVCIFAutoPotionSlot@@): one HP / MP line of the auto potion window (layout
// resinfo\ifautopotionslot.txt): the switch (check box, control 1), the caption (2), the percent
// slider (15, 1 .. 100 %) with its value (6) and scale labels (17 / 18 / 19), and the quick slot of
// the potion as F-key bar (combo 11, F1 .. F4) and slot (combo 13, 1 .. 0). sizeof 0x388 (registration
// call 0xD70050, factory 0x741E30, deleter 0x741C20). Runtime-class record 0xEEB98C, base CIFWnd.
//
// Primary vtable 0xDB4634 (CIFWnd's 49 slots); overrides:
//   0 0x741C90 GetClassMetadataAddress   1 0x741E20 GetClassMetadataValue   2 0x741EA0 ~CIFAutoPotionSlot
//   10 0x741F20 OnCreate   45 0x741EC0 SetText (the caption)
// Secondary (CTextBoard) 0xDB45EC: only the dtor thunk.
class CIFAutoPotionSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_SWITCH          = 1,
        CONTROL_CAPTION         = 2,
        CONTROL_PERCENT         = 6,
        CONTROL_PERCENT_SIGN    = 7,
        CONTROL_SHORTCUT_BAR    = 11,
        CONTROL_SHORTCUT_SLOT   = 13,
        CONTROL_SLIDER          = 15,
        CONTROL_SCALE_MIN       = 17,
        CONTROL_SCALE_MID       = 18,
        CONTROL_SCALE_MAX       = 19,

        SHORTCUT_BARS           = 4,      // F1 .. F4
        SHORTCUT_SLOTS          = 10,     // 1 .. 9, 0
        SHORTCUT_MAX            = 40,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x741C90): the CIFAutoPotionSlot runtime-class record (0xEEB98C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x741E20): the record's +0x0C dword (0xEEB998, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x741CA0 (scalar deleting 0x741EA0 frees through MemCacheFree).
    virtual ~CIFAutoPotionSlot();
    // slot 10 (0x741F20): the controls, the shortcut lists, the slider (1 .. 100) and its labels; the
    // switch shows the current state. AL=1.
    virtual char OnCreate(int nParam);
    // slot 45 (0x741EC0): the caption takes pszText; 0 without a text or caption.
    virtual char SetText(const wchar_t* pszText);

public:
    // 0x741C40
    CIFAutoPotionSlot();

    // 0x741E30: factory create entry of the runtime-class record: MemCacheAlloc(0x388) + ctor; NULL
    // when the allocation fails.
    static CIFAutoPotionSlot* CreateObject();
    // 0x741C20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFAutoPotionSlot* pObject);

    // 0x741CC0: the line is on / off: the slider follows.
    void SetPotionSlotMode(BYTE bActive);
    // 0x741CE0: the percent, shown.
    void SetThreshold(BYTE byPercent);
    // 0x741D30: the quick slot 1 .. 40 shown as F-key bar and slot.
    void SetShortcut(BYTE byShortcut);
    // 0x741D80: the chosen quick slot 1 .. 40.
    BYTE GetShortcut();
    // 0x741DC0: the switch and the line on / off.
    void SetEnabled(BYTE bEnabled);
    // 0x741DF0: the slider at byPercent (notified, so the percent label follows).
    void SetThresholdSlider(BYTE byPercent);

public:
    BYTE            m_bActive;          // +0x36C (ctor 0)
    BYTE            m_pad36D[3];        // +0x36D
    CIFWnd*         m_pCaption;         // +0x370 control 2
    CIFCheckBox*    m_pSwitch;          // +0x374 control 1
    CIFComboBox*    m_pShortcutBar;     // +0x378 control 11
    CIFComboBox*    m_pShortcutSlot;    // +0x37C control 13
    CIFSliderCtrl*  m_pSlider;          // +0x380 control 15
    BYTE            m_byPercent;        // +0x384 (ctor 0)
    BYTE            m_byShortcut;       // +0x385 (ctor 0)
    BYTE            m_pad386[2];        // +0x386

private:
    CIFAutoPotionSlot(const CIFAutoPotionSlot&);            // not defined
    CIFAutoPotionSlot& operator=(const CIFAutoPotionSlot&); // not defined
};

C_ASSERT(sizeof(CIFAutoPotionSlot) == 0x388);
C_ASSERT(offsetof(CIFAutoPotionSlot, m_pCaption) == 0x370);
C_ASSERT(offsetof(CIFAutoPotionSlot, m_pShortcutBar) == 0x378);
C_ASSERT(offsetof(CIFAutoPotionSlot, m_pSlider) == 0x380);
C_ASSERT(offsetof(CIFAutoPotionSlot, m_byPercent) == 0x384);
C_ASSERT(offsetof(CIFAutoPotionSlot, m_byShortcut) == 0x385);

// 0x00EEB98C: the CIFAutoPotionSlot runtime-class record (defined in CIFAutoPotionSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFAutoPotionSlotRuntimeClass;
