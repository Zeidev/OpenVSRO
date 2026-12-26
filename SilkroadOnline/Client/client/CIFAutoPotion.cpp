#include "CIFAutoPotion.h"
#include "CIFAutoPotionSlot.h"
#include "CIFCheckBox.h"
#include "CIFComboBox.h"
#include "CIFVerticalSpinCtrl.h"
#include "CGInterface.h"                        // g_pCGInterface: the auto potion settings
#include "AutoPotion.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB96C (registration call 0xD6FE50): "CIFAutoPotion", sizeof 0x7EC, base CIFMainFrame.
SGWndRuntimeClass g_CIFAutoPotionRuntimeClass("CIFAutoPotion", CIFAutoPotion::CreateObject,
                                              CIFAutoPotion::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                              sizeof(CIFAutoPotion), 0);

// 0xDB441C: the CIFAutoPotion message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFAutoPotion, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFAutoPotion::OnTogglePotion)                       // 0x741460
    MSGMAP_ENTRY(0x1, 0x0, 201, 201, MSGSIG_V, CIFAutoPotion::OnTogglePotion)                       // 0x741460
    MSGMAP_NULL_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V)
    MSGMAP_NULL_ENTRY(0x1, 0x0, 25, 25, MSGSIG_V)
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CIFAutoPotion::OnApply)                                // 0x741590
    MSGMAP_ENTRY(0x1, 0x0, 31, 31, MSGSIG_V, CIFAutoPotion::OnCancel)                               // 0x7417C0
    MSGMAP_ENTRY(0x2, 0x806B, 115, 115, MSGSIG_V_MESSAGE_HWND, CIFAutoPotion::OnThresholdChanged)   // 0x741540
    MSGMAP_ENTRY(0x2, 0x806B, 215, 215, MSGSIG_V_MESSAGE_HWND, CIFAutoPotion::OnThresholdChanged)   // 0x741540
    MSGMAP_NULL_ENTRY(0x2, 0x806F, 111, 111, MSGSIG_V_MESSAGE_HWND)
    MSGMAP_NULL_ENTRY(0x2, 0x806F, 113, 113, MSGSIG_V_MESSAGE_HWND)
    MSGMAP_NULL_ENTRY(0x2, 0x806F, 211, 211, MSGSIG_V_MESSAGE_HWND)
    MSGMAP_NULL_ENTRY(0x2, 0x806F, 213, 213, MSGSIG_V_MESSAGE_HWND)
    MSGMAP_NULL_ENTRY(0x2, 0x806F, 18, 18, MSGSIG_V_MESSAGE_HWND)
    MSGMAP_NULL_ENTRY(0x2, 0x806F, 20, 20, MSGSIG_V_MESSAGE_HWND)
    MSGMAP_NULL_ENTRY(0x2, 0x806B, 27, 27, MSGSIG_V_MESSAGE_HWND)
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifautopotion.txt";

    const int   COMBO_VISIBLE_ROWS  = 4;
    const float DELAY_DIVISOR       = 1000.0f;    // the delay is shown in seconds, one decimal
    const BYTE  DELAY_DECIMALS      = 1;
    const int   DELAY_MIN_MS        = 500;
    const int   DELAY_MAX_MS        = 9500;
    const int   DELAY_STEP_MS       = 500;
    const int   SPIN_KEEP_VALUE     = (int)0x80000001;

    CAutoPotion* AutoPotion()
    {
        return g_pCGInterface->GetAutoPotionManager();
    }

    // A line differs from its saved entry.
    bool LineChanged(SAutoPotionConfig* pConfig, CIFAutoPotionSlot* pSlot)
    {
        return pConfig->bEnabled != pSlot->m_pSwitch->IsChecked() || pConfig->byPercent != pSlot->m_byPercent
               || pConfig->action.dwSlot != pSlot->GetShortcut();
    }

    // The saved entry takes the line.
    void StoreLine(CAutoPotion* pAutoPotion, BYTE byType, CIFAutoPotionSlot* pSlot)
    {
        pAutoPotion->SetPotionEnabled(byType, pSlot->m_pSwitch->IsChecked());
        pAutoPotion->SetPotionPercentage(byType, pSlot->m_byPercent);
        pAutoPotion->SetPotionSlotValue(byType, AUTO_POTION_ACTION_USE_SHORTCUT, pSlot->GetShortcut());
    }

    // The line shows the saved entry.
    void LoadLine(SAutoPotionConfig* pConfig, CIFAutoPotionSlot* pSlot)
    {
        pSlot->SetEnabled(pConfig->bEnabled);
        pSlot->SetShortcut((BYTE)pConfig->action.dwSlot);
        pSlot->SetThresholdSlider(pConfig->byPercent);
    }
}

// 0x741320
CIFAutoPotion::CIFAutoPotion()   // : CIFMainFrame() (0x816F20)
{
    m_bThresholdEditing  = 0;
    m_pHPSlot            = NULL;
    m_pMPSlot            = NULL;
    m_pAbnormalSwitch    = NULL;
    m_pAbnormalBar       = NULL;
    m_pAbnormalSlot      = NULL;
    m_pDelaySwitch       = NULL;
    m_pDelaySpin         = NULL;
    m_byAbnormalShortcut = 0;
}

// 0x741390 (scalar deleting 0x741860)
CIFAutoPotion::~CIFAutoPotion()
{
    // ~CIFMainFrame (0x816F60) - implicit.
}

// 0x7417F0
CIFAutoPotion* CIFAutoPotion::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFAutoPotion));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFAutoPotion();
}

// 0x7412C0
void CIFAutoPotion::DestroyObject(CIFAutoPotion* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFAutoPotion();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x741380)
void* CIFAutoPotion::GetClassMetadataAddress()
{
    return &g_CIFAutoPotionRuntimeClass;
}

// slot 1 (0x7417E0): the dword at record+0x0C (0xEEB978).
INT_PTR CIFAutoPotion::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFAutoPotionRuntimeClass.pParent;
}

// slot 3 (0x741310)
void* CIFAutoPotion::GetSharedDispatchMetadata()
{
    return &g_CIFAutoPotionMessageMap;
}

// slot 43 (0x7413B0)
char CIFAutoPotion::CloseWindow()
{
    CIFWnd::CloseWindow();
    g_pCGInterface->ToggleAutoPotionWnd(0);
    return 1;
}

// slot 10 (0x741980)
char CIFAutoPotion::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("AbnormalSlot"), this);
    m_resource.CreateControlsFromLayout(LString("PotionDelaySlot"), this);

    m_pControl30      = m_resource.FindValueByKey(CONTROL_30, true);
    m_pControl31      = m_resource.FindValueByKey(CONTROL_31, true);
    m_pHPSlot         = static_cast<CIFAutoPotionSlot*>(m_resource.FindValueByKey(CONTROL_HP_SLOT, true));
    m_pMPSlot         = static_cast<CIFAutoPotionSlot*>(m_resource.FindValueByKey(CONTROL_MP_SLOT, true));
    m_pAbnormalSwitch = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_ABNORMAL_SWITCH, true));
    m_pAbnormalBar    = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_ABNORMAL_BAR, true));
    m_pAbnormalSlot   = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_ABNORMAL_SLOT, true));
    m_pDelaySwitch    = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_DELAY_SWITCH, true));
    m_pDelaySpin      = static_cast<CIFVerticalSpinCtrl*>(m_resource.FindValueByKey(CONTROL_DELAY_SPIN, true));

    m_pHPSlot->SetText(g_TextStringManager.GetText(L"UIIT_STT_MACROPOTION_HP")->c_str());
    m_pMPSlot->SetText(g_TextStringManager.GetText(L"UIIT_STT_MACROPOTION_MP")->c_str());

    m_pAbnormalBar->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pAbnormalBar->SetLayoutValue1(1);
    for ( int i = 1; i <= CIFAutoPotionSlot::SHORTCUT_BARS; ++i )
        m_pAbnormalBar->AppendItem(FormatToStaticWString(L"F%d", i));
    m_pAbnormalSlot->SetMaxVisibleItems(COMBO_VISIBLE_ROWS);
    m_pAbnormalSlot->SetLayoutValue1(1);
    for ( int i = 1; i <= CIFAutoPotionSlot::SHORTCUT_SLOTS; ++i )
        m_pAbnormalSlot->AppendItem(FormatToStaticWString(L"%d", i % 10));

    m_pDelaySpin->SetDisplayFormat(DELAY_DIVISOR, DELAY_DECIMALS);
    m_pDelaySpin->SetRange(DELAY_MIN_MS, DELAY_MAX_MS, DELAY_STEP_MS, SPIN_KEEP_VALUE);
    LoadSettings();
    m_bThresholdEditing = 0;
    return 1;
}

// 0x7413D0
void CIFAutoPotion::SetAbnormalShortcut(BYTE byShortcut)
{
    m_byAbnormalShortcut = byShortcut;
    const BYTE byIndex = (BYTE)(byShortcut - 1);
    if ( byIndex <= CIFAutoPotionSlot::SHORTCUT_MAX - 1 )
    {
        m_pAbnormalBar->SetCurrentSelection(byIndex / CIFAutoPotionSlot::SHORTCUT_SLOTS);
        m_pAbnormalSlot->SetCurrentSelection(byIndex % CIFAutoPotionSlot::SHORTCUT_SLOTS);
    }
}

// 0x741420
BYTE CIFAutoPotion::GetAbnormalShortcut()
{
    const BYTE byBar = (BYTE)m_pAbnormalBar->GetSelection();
    const int nShortcut = (BYTE)(m_pAbnormalSlot->GetSelection() + 1) + CIFAutoPotionSlot::SHORTCUT_SLOTS * byBar;
    return (BYTE)(nShortcut >= CIFAutoPotionSlot::SHORTCUT_MAX ? CIFAutoPotionSlot::SHORTCUT_MAX : nShortcut);
}

// 0x741880
void CIFAutoPotion::LoadSettings()
{
    CAutoPotion* pAutoPotion = AutoPotion();
    LoadLine(pAutoPotion->GetPotionConfig(POTION_HP), m_pHPSlot);
    LoadLine(pAutoPotion->GetPotionConfig(POTION_MP), m_pMPSlot);
    SAutoPotionConfig* pAbnormal = pAutoPotion->GetPotionConfig(POTION_ABNORMAL);
    m_pAbnormalSwitch->SetChecked(pAbnormal->bEnabled ? 1 : 0);
    SetAbnormalShortcut((BYTE)pAbnormal->action.dwSlot);
    m_pDelaySwitch->SetChecked(pAutoPotion->IsCustomIntervalEnabled());
    m_pDelaySpin->SetValue(pAutoPotion->GetInterval(), 1);
    m_nDelay = m_pDelaySpin->GetValue();
}

// 0x741460
void CIFAutoPotion::OnTogglePotion()
{
    CAutoPotion* pAutoPotion = AutoPotion();
    const int nSenderId = GetMessageSenderControlId();
    if ( !CGWnd::s_pMessageSender->IsKindOf(&g_CIFCheckBoxRuntimeClass) )
        return;
    CIFCheckBox* pSwitch = static_cast<CIFCheckBox*>(CGWnd::s_pMessageSender);

    CIFAutoPotionSlot* pSlot = NULL;
    BYTE byType = POTION_HP;
    if ( nSenderId == HP_SWITCH_ID )
    {
        pSlot = m_pHPSlot;
        byType = POTION_HP;
    }
    else if ( nSenderId == MP_SWITCH_ID )
    {
        pSlot = m_pMPSlot;
        byType = POTION_MP;
    }
    if ( !pSlot )
        return;

    SAutoPotionConfig* pConfig = pAutoPotion->GetPotionConfig(byType);
    pSlot->SetPotionSlotMode(pSwitch->IsChecked());
    if ( pSwitch->IsChecked() )
        pSlot->SetThresholdSlider(pConfig->byPercent);
}

// 0x741540
void CIFAutoPotion::OnThresholdChanged(const int* pInfo, int /*nArgument*/)
{
    const int nSenderId = GetMessageSenderControlId();
    m_bThresholdEditing = 1;
    CIFAutoPotionSlot* pSlot = NULL;
    if ( nSenderId == HP_SLIDER_ID )
        pSlot = m_pHPSlot;
    else if ( nSenderId == MP_SLIDER_ID )
        pSlot = m_pMPSlot;
    if ( pSlot )
    {
        // The original returns here with the flag still set.
        pSlot->SetThreshold((BYTE)pInfo[3]);
        return;
    }
    m_bThresholdEditing = 0;
}

// 0x741590
void CIFAutoPotion::OnApply()
{
    CAutoPotion* pAutoPotion = AutoPotion();
    bool bChanged = false;
    if ( LineChanged(pAutoPotion->GetPotionConfig(POTION_HP), m_pHPSlot) )
    {
        StoreLine(pAutoPotion, POTION_HP, m_pHPSlot);
        bChanged = true;
    }
    if ( LineChanged(pAutoPotion->GetPotionConfig(POTION_MP), m_pMPSlot) )
    {
        StoreLine(pAutoPotion, POTION_MP, m_pMPSlot);
        bChanged = true;
    }
    SAutoPotionConfig* pAbnormal = pAutoPotion->GetPotionConfig(POTION_ABNORMAL);
    if ( pAbnormal->bEnabled != m_pAbnormalSwitch->IsChecked() || pAbnormal->action.dwSlot != GetAbnormalShortcut() )
    {
        pAutoPotion->SetPotionEnabled(POTION_ABNORMAL, m_pAbnormalSwitch->IsChecked());
        pAutoPotion->SetPotionSlotValue(POTION_ABNORMAL, AUTO_POTION_ACTION_USE_SHORTCUT, GetAbnormalShortcut());
        bChanged = true;
    }
    if ( m_pDelaySwitch->IsChecked() != pAutoPotion->IsCustomIntervalEnabled()
         || pAutoPotion->GetInterval() != (DWORD)m_pDelaySpin->GetValue() )
    {
        pAutoPotion->SetCustomIntervalEnabled(m_pDelaySwitch->IsChecked());
        pAutoPotion->SetInterval(m_pDelaySpin->GetValue());
        bChanged = true;
    }
    if ( bChanged )
        pAutoPotion->SendSettings();
    CloseWindow();
}

// 0x7417C0
void CIFAutoPotion::OnCancel()
{
    CloseWindow();
}
