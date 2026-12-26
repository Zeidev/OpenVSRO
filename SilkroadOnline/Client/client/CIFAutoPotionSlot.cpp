#include "CIFAutoPotionSlot.h"
#include "CIFCheckBox.h"
#include "CIFComboBox.h"
#include "CIFSliderCtrl.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB98C (registration call 0xD70050): "CIFAutoPotionSlot", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFAutoPotionSlotRuntimeClass("CIFAutoPotionSlot", CIFAutoPotionSlot::CreateObject,
                                                  CIFAutoPotionSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                  sizeof(CIFAutoPotionSlot), 0);

namespace
{
    const char* const s_szLayout       = "resinfo\\ifautopotionslot.txt";
    const char* const s_szSliderThumb  = "interface\\ifcommon\\com_scroll_button.ddj";
    const char* const s_szSliderRight  = "interface\\ifcommon\\com_qst_rightarrow_button.ddj";
    const char* const s_szSliderLeft   = "interface\\ifcommon\\com_qst_lefttarrow_button.ddj";

    const int   COMBO_VISIBLE_ROWS     = 4;
    const int   SLIDER_MIN_PERCENT     = 1;
    const int   SLIDER_MAX_PERCENT     = 100;
    const int   SLIDER_TRACK_LENGTH    = 276;
}

// 0x741C40
CIFAutoPotionSlot::CIFAutoPotionSlot()   // : CIFWnd() (0x654520)
{
    m_bActive       = 0;
    m_pCaption      = NULL;
    m_pSwitch       = NULL;
    m_pShortcutBar  = NULL;
    m_pShortcutSlot = NULL;
    m_pSlider       = NULL;
    m_byPercent     = 0;
    m_byShortcut    = 0;
}

// 0x741CA0 (scalar deleting 0x741EA0)
CIFAutoPotionSlot::~CIFAutoPotionSlot()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x741E30
CIFAutoPotionSlot* CIFAutoPotionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFAutoPotionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFAutoPotionSlot();
}

// 0x741C20
void CIFAutoPotionSlot::DestroyObject(CIFAutoPotionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFAutoPotionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x741C90)
void* CIFAutoPotionSlot::GetClassMetadataAddress()
{
    return &g_CIFAutoPotionSlotRuntimeClass;
}

// slot 1 (0x741E20): the dword at record+0x0C (0xEEB998).
INT_PTR CIFAutoPotionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFAutoPotionSlotRuntimeClass.pParent;
}

// slot 45 (0x741EC0)
char CIFAutoPotionSlot::SetText(const wchar_t* pszText)
{
    if ( !pszText || !m_pCaption )
        return 0;
    LWString strText(pszText);   // a copy the original makes and drops
    m_pCaption->SetText(pszText);
    return 1;
}

// slot 10 (0x741F20)
char CIFAutoPotionSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pCaption      = m_resource.FindValueByKey(CONTROL_CAPTION, true);
    m_pSwitch       = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_SWITCH, true));
    m_pSlider       = static_cast<CIFSliderCtrl*>(m_resource.FindValueByKey(CONTROL_SLIDER, true));
    m_pShortcutBar  = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_SHORTCUT_BAR, true));
    m_pShortcutSlot = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_SHORTCUT_SLOT, true));

    m_pShortcutBar->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pShortcutBar->SetLayoutValue1(1);
    for ( int i = 1; i <= SHORTCUT_BARS; ++i )
        m_pShortcutBar->AppendItem(FormatToStaticWString(L"F%d", i));
    m_pShortcutBar->SetCurrentSelection(0);

    m_pShortcutSlot->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pShortcutSlot->SetLayoutValue1(1);
    for ( int i = 1; i <= SHORTCUT_SLOTS; ++i )
        m_pShortcutSlot->AppendItem(FormatToStaticWString(L"%d", i % 10));
    m_pShortcutSlot->SetCurrentSelection(0);

    m_pSlider->CreateTrackImages(LString(s_szSliderLeft), LString(s_szSliderRight), LString(s_szSliderThumb));
    m_pSlider->PositionTrackChildren(0, 0, 312, 0, 20, 2);
    m_pSlider->SetTrackLength(SLIDER_TRACK_LENGTH);
    m_pSlider->SetRange(SLIDER_MIN_PERCENT, SLIDER_MAX_PERCENT, 1, 1);

    // The scale labels (the minimum and maximum read back as bytes).
    m_resource.FindValueByKey(CONTROL_SCALE_MIN, true)->SetText(FormatToStaticWString(L"%d", (char)m_pSlider->GetMinimum()));
    m_resource.FindValueByKey(CONTROL_SCALE_MID, true)->SetText(FormatToStaticWString(L"%d", m_pSlider->GetMaximum() / 2));
    m_resource.FindValueByKey(CONTROL_SCALE_MAX, true)->SetText(FormatToStaticWString(L"%d", (char)m_pSlider->GetMaximum()));
    m_resource.FindValueByKey(CONTROL_PERCENT, true)->SetText(FormatToStaticWString(L"%d", m_pSlider->m_nPos));
    m_resource.FindValueByKey(CONTROL_PERCENT_SIGN, true)->SetText(L"%");   // 0xDB46F8

    SetPotionSlotMode(m_bActive);
    static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_SWITCH, true))->SetChecked(m_bActive);
    return 1;
}

// 0x741CC0
void CIFAutoPotionSlot::SetPotionSlotMode(BYTE bActive)
{
    m_bActive = bActive;
    m_pSlider->SetEnabled(bActive != 0);
}

// 0x741CE0
void CIFAutoPotionSlot::SetThreshold(BYTE byPercent)
{
    m_byPercent = byPercent;
    m_resource.FindValueByKey(CONTROL_PERCENT, true)->SetText(FormatToStaticWString(L"%d", (char)byPercent));
}

// 0x741D30
void CIFAutoPotionSlot::SetShortcut(BYTE byShortcut)
{
    m_byShortcut = byShortcut;
    const BYTE byIndex = (BYTE)(byShortcut - 1);
    if ( byIndex <= SHORTCUT_MAX - 1 )
    {
        m_pShortcutBar->SetCurrentSelection(byIndex / SHORTCUT_SLOTS);
        m_pShortcutSlot->SetCurrentSelection(byIndex % SHORTCUT_SLOTS);
    }
}

// 0x741D80
BYTE CIFAutoPotionSlot::GetShortcut()
{
    const BYTE byBar = (BYTE)m_pShortcutBar->GetSelection();
    const int nShortcut = (BYTE)(m_pShortcutSlot->GetSelection() + 1) + SHORTCUT_SLOTS * byBar;
    return (BYTE)(nShortcut >= SHORTCUT_MAX ? SHORTCUT_MAX : nShortcut);
}

// 0x741DC0
void CIFAutoPotionSlot::SetEnabled(BYTE bEnabled)
{
    m_pSwitch->SetChecked(bEnabled);
    SetPotionSlotMode(bEnabled);
}

// 0x741DF0
void CIFAutoPotionSlot::SetThresholdSlider(BYTE byPercent)
{
    m_pSlider->SetPos(byPercent, TRUE);
}
