#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

class CIFAutoPotionSlot;
class CIFCheckBox;
class CIFComboBox;
class CIFVerticalSpinCtrl;

// CIFAutoPotion (RTTI .?AVCIFAutoPotion@@): the auto potion settings window (interface toggle
// ToggleAutoPotionWnd, layout resinfo\ifautopotion.txt, sections "Create", "AbnormalSlot" and
// "PotionDelaySlot"): the HP and MP lines (CIFAutoPotionSlot, controls 10 / 11), the abnormal-state
// cure (switch 15, quick slot as F-key bar 18 and slot 20) and the custom potion delay (switch 25,
// spin 27: 0.5 .. 9.5 seconds). Apply copies the changed values into the CAutoPotion settings and
// sends them. sizeof 0x7EC (registration call 0xD6FE50, factory 0x7417F0, deleter 0x7412C0).
// Runtime-class record 0xEEB96C, base CIFMainFrame.
//
// Primary vtable 0xDB4474 (CIFMainFrame's 50 slots); overrides:
//   0 0x741380 GetClassMetadataAddress   1 0x7417E0 GetClassMetadataValue   2 0x741860 ~CIFAutoPotion
//   3 0x741310 GetSharedDispatchMetadata 10 0x741980 OnCreate   43 0x7413B0 CloseWindow
// Secondary (CTextBoard) 0xDB442C: only the dtor thunk. Message map 0xDB441C (handlers stored by
// 0xD6FE60): OnTogglePotion 0x741460 (both line switches), OnApply 0x741590, OnCancel 0x7417C0,
// OnThresholdChanged 0x741540 (both sliders).
class CIFAutoPotion : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_HP_SLOT          = 10,
        CONTROL_MP_SLOT          = 11,
        CONTROL_ABNORMAL_SWITCH  = 15,
        CONTROL_ABNORMAL_BAR     = 18,
        CONTROL_ABNORMAL_SLOT    = 20,
        CONTROL_DELAY_SWITCH     = 25,
        CONTROL_DELAY_SPIN       = 27,
        CONTROL_30               = 30,
        CONTROL_31               = 31,

        HP_SWITCH_ID             = 101,   // the HP line's switch (sender control id)
        MP_SWITCH_ID             = 201,
        HP_SLIDER_ID             = 115,   // the HP line's slider
        MP_SLIDER_ID             = 215,
    };

    // CAutoPotion entries.
    enum
    {
        POTION_HP       = 0,
        POTION_MP       = 1,
        POTION_ABNORMAL = 2,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x741380): the CIFAutoPotion runtime-class record (0xEEB96C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7417E0): the record's +0x0C dword (0xEEB978, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x741390 (scalar deleting 0x741860 frees through MemCacheFree).
    virtual ~CIFAutoPotion();
    // slot 3 (0x741310): the CIFAutoPotion message map (0xDB441C).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x741980): CIFMainFrame's, the three layout sections, the captions, the shortcut
    // lists, the delay spin, the current settings. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x7413B0): CIFWnd's close, then the interface toggle. AL=1.
    virtual char CloseWindow();

public:
    // 0x741320
    CIFAutoPotion();

    // 0x7417F0: factory create entry of the runtime-class record: MemCacheAlloc(0x7EC) + ctor; NULL
    // when the allocation fails.
    static CIFAutoPotion* CreateObject();
    // 0x7412C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFAutoPotion* pObject);

    // 0x7413D0: the abnormal-state quick slot 1 .. 40 shown as F-key bar and slot.
    void SetAbnormalShortcut(BYTE byShortcut);
    // 0x741420: the chosen abnormal-state quick slot 1 .. 40.
    BYTE GetAbnormalShortcut();
    // 0x741880: the controls from the CAutoPotion settings.
    void LoadSettings();

    // --- message-map handlers ---
    // 0x741460: a line's switch clicked: the line on / off; switched on, its slider takes the saved
    // percent.
    void OnTogglePotion();
    // 0x741540: a line's slider moved: its percent label follows (pInfo[3] the value).
    void OnThresholdChanged(const int* pInfo, int nArgument);
    // 0x741590: the changed lines, the abnormal-state cure and the delay into the settings; any change
    // is sent. The window closes.
    void OnApply();
    // 0x7417C0: CloseWindow (slot 43).
    void OnCancel();

public:
    BYTE                    m_bThresholdEditing;  // +0x7BC set while OnThresholdChanged runs (ctor 0)
    BYTE                    m_pad7BD[3];          // +0x7BD
    CIFAutoPotionSlot*      m_pHPSlot;            // +0x7C0 control 10
    CIFAutoPotionSlot*      m_pMPSlot;            // +0x7C4 control 11
    CIFCheckBox*            m_pAbnormalSwitch;    // +0x7C8 control 15
    CIFComboBox*            m_pAbnormalBar;       // +0x7CC control 18
    CIFComboBox*            m_pAbnormalSlot;      // +0x7D0 control 20
    CIFCheckBox*            m_pDelaySwitch;       // +0x7D4 control 25
    CIFVerticalSpinCtrl*    m_pDelaySpin;         // +0x7D8 control 27
    CIFWnd*                 m_pControl30;         // +0x7DC control 30
    CIFWnd*                 m_pControl31;         // +0x7E0 control 31
    BYTE                    m_byAbnormalShortcut; // +0x7E4 SetAbnormalShortcut (ctor 0)
    BYTE                    m_pad7E5[3];          // +0x7E5
    int                     m_nDelay;             // +0x7E8 the spin value LoadSettings showed

private:
    CIFAutoPotion(const CIFAutoPotion&);            // not defined
    CIFAutoPotion& operator=(const CIFAutoPotion&); // not defined
};

C_ASSERT(sizeof(CIFAutoPotion) == 0x7EC);
C_ASSERT(offsetof(CIFAutoPotion, m_bThresholdEditing) == 0x7BC);
C_ASSERT(offsetof(CIFAutoPotion, m_pHPSlot) == 0x7C0);
C_ASSERT(offsetof(CIFAutoPotion, m_pAbnormalBar) == 0x7CC);
C_ASSERT(offsetof(CIFAutoPotion, m_pDelaySpin) == 0x7D8);
C_ASSERT(offsetof(CIFAutoPotion, m_byAbnormalShortcut) == 0x7E4);
C_ASSERT(offsetof(CIFAutoPotion, m_nDelay) == 0x7E8);

// 0x00EEB96C: the CIFAutoPotion runtime-class record (defined in CIFAutoPotion.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFAutoPotionRuntimeClass;
