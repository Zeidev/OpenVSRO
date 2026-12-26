#include "CIFTaxManagement.h"
#include "CIFSliderCtrl.h"
#include "CIFMessageBox.h"                      // g_CIFMessageBoxRuntimeClass
#include "CIFCheckBox.h"
#include "CIFButton.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the fortress records
#include "SSiegeFortressRecord.h"
#include "CCharacterDependentData.h"            // g_charDependentData: the guild master test
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _i64tow_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBE40 (registered at 0xD70B40): "CIFTaxManagement", sizeof 0x8D0, base CIFMainFrame.
SGWndRuntimeClass g_CIFTaxManagementRuntimeClass("CIFTaxManagement", CIFTaxManagement::CreateObject,
                                                 CIFTaxManagement::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                 sizeof(CIFTaxManagement), 0);

// 0x00DB746C: the CIFTaxManagement message map (the change / levy buttons -> OnChangeTaxClicked /
// OnCollectTaxClicked, the confirm boxes -> OnTaxDialogResult; registered by the dynamic initializer
// 0xD70B50).
BEGIN_MSGMAP(CIFTaxManagement, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 70, 70, MSGSIG_V, CIFTaxManagement::OnChangeTaxClicked)               // 0x764F70
    MSGMAP_ENTRY(0x1, 0x0, 71, 71, MSGSIG_V, CIFTaxManagement::OnCollectTaxClicked)              // 0x764F50
    MSGMAP_ENTRY(0x2, 0x806b, 80, 80, MSGSIG_V_MESSAGE_HWND, CIFTaxManagement::OnRateSliderChanged) // 0x763D60
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFTaxManagement::OnTaxDialogResult) // 0x763E40
END_MSGMAP()

namespace
{
    const char* const s_szLayout          = "resinfo\\iftaxmanagement.txt";
    const char* const s_szSliderThumb     = "interface\\ifcommon\\com_scroll_button.ddj";
    const char* const s_szSliderInc       = "interface\\ifcommon\\com_qst_rightarrow_button.ddj";
    const char* const s_szSliderDec       = "interface\\ifcommon\\com_qst_lefttarrow_button.ddj";

    const int   CONTROL_TOOLTIP_TARGET    = 19;
    const int   CONTROL_TOOLTIP_CHANGE    = 20;
    const int   CONTROL_TOOLTIP_LEVY      = 21;
    const int   CONTROL_FORTRESS_NAME     = 27;
    const int   CONTROL_TAX_TARGET        = 30;    // 30..36
    const int   CONTROL_RATE_VALUE        = 52;
    const int   CONTROL_RATE_UNIT         = 53;
    const int   CONTROL_RATE_MARK_FIRST   = 54;    // the slider marks 54..58: -20 .. +20 %
    const int   RATE_MARK_COUNT           = 5;
    const int   RATE_MARK_STEP            = 10;
    const int   CONTROL_TAX_VALUE         = 67;
    const int   CONTROL_CHANGE_BUTTON     = 70;
    const int   CONTROL_LEVY_BUTTON       = 71;
    const int   CONTROL_SLIDER            = 80;

    const int   RATE_OFFSET               = 20;    // slider position = tax rate + 20
    const int   SLIDER_RANGE              = 40;
    const int   SLIDER_TRACK_LENGTH       = 234;

    const BYTE  REQUEST_TAX_CHANGE        = 1;     // m_info.byType of the requests
    const BYTE  REQUEST_TAX_LEVY          = 2;

    const RECT  s_rcChangeDialog          = { 0, 0, 292, 178 };
    const RECT  s_rcLevyDialog            = { 0, 0, 286, 151 };

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x764AC0
CIFTaxManagement::CIFTaxManagement()   // : CIFMainFrame() (0x816F20), m_info (0x565EC0)
{
    m_pSlider       = NULL;
    m_pDialog       = NULL;
    m_pChangeButton = NULL;
    m_pLevyButton   = NULL;
}

// 0x764470 (scalar deleting 0x764540)
CIFTaxManagement::~CIFTaxManagement()
{
    // m_info (0x565C70) and ~CIFMainFrame (0x816F60) - implicit.
}

// 0x764D50
CIFTaxManagement* CIFTaxManagement::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTaxManagement));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTaxManagement();
}

// 0x763D30
void CIFTaxManagement::DestroyObject(CIFTaxManagement* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTaxManagement();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7644A0)
void* CIFTaxManagement::GetClassMetadataAddress()
{
    return &g_CIFTaxManagementRuntimeClass;
}

// slot 1 (0x7644C0): the dword at record+0x0C (0xEEBE4C).
INT_PTR CIFTaxManagement::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTaxManagementRuntimeClass.pParent;
}

// slot 3 (0x763D50)
void* CIFTaxManagement::GetSharedDispatchMetadata()
{
    return &g_CIFTaxManagementMessageMap;
}

// 0x763D60
void CIFTaxManagement::OnRateSliderChanged(const int* pInfo, int /*nArgument*/)
{
    // pInfo[3]: the slider position of the notification.
    m_resource.FindValueByKey(CONTROL_RATE_VALUE, true)->SetText(FormatToStaticWString(L"%d", pInfo[3] - RATE_OFFSET));
}

// slot 43 (0x763DA0)
char CIFTaxManagement::CloseWindow()
{
    CIFWnd::CloseWindow();
    g_pCGInterface->ToggleTaxManagementWnd(0);
    return 1;
}

// 0x763DC0
char CIFTaxManagement::CloseTaxDialog()
{
    if ( m_pDialog )
    {
        const int nId = m_pDialog->GetControlId();
        if ( nId == DIALOG_TAX_CHANGE || nId == DIALOG_TAX_LEVY )
        {
            CGWnd::ScheduleWindowDelete(m_pDialog);
            m_pDialog = NULL;
        }
    }
    return 1;
}

// 0x763E40
int CIFTaxManagement::OnTaxDialogResult(CIFMessageBox* pBox, int nResult)
{
    if ( pBox->m_byLayout == CIFMessageBox::LAYOUT_TAX_MODIFY )   // inline 0x63B5D0
    {
        if ( nResult != 1 )
            return 0;
        if ( m_info.wField0C == m_info.wField0E )
        {
            g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_FORT_MANAGER_TAX_ERROR_03"));
            return 0;
        }
    }
    else if ( pBox->m_byLayout != CIFMessageBox::LAYOUT_TAX_LEVY || nResult != 1 )
    {
        return 0;
    }
    pBox->m_request.dwField00 = m_info.dwField00;                // inline 0x63C000
    g_InterfaceNetSender.SendUIEvent(&pBox->m_request);
    return 0;
}

// slot 10 (0x763F00)
char CIFTaxManagement::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("TexListSlot"), this);
    m_resource.CreateControlsFromLayout(LString("TexChangeSlot"), this);
    m_resource.CreateControlsFromLayout(LString("TaxLevySlot"), this);

    m_pSlider = static_cast<CIFSliderCtrl*>(m_resource.FindValueByKey(CONTROL_SLIDER, true));
    m_pSlider->CreateTrackImages(LString(s_szSliderDec), LString(s_szSliderInc), LString(s_szSliderThumb));
    m_pSlider->PositionTrackChildren(0, 0, 270, 0, 20, 2);
    m_pSlider->SetTrackLength(SLIDER_TRACK_LENGTH);
    m_pSlider->SetRange(0, SLIDER_RANGE, 1, 1);

    m_pChangeButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_CHANGE_BUTTON, true));
    m_pChangeButton->FontTexture().SetMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_SHADOW);
    m_pChangeButton->m_bConsumeMouse = 0;
    m_pLevyButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_LEVY_BUTTON, true));
    m_pLevyButton->FontTexture().SetMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_SHADOW);
    m_pLevyButton->m_bConsumeMouse = 0;

    m_resource.FindValueByKey(CONTROL_RATE_VALUE, true)
        ->SetText(FormatToStaticWString(L"%d", m_pSlider->m_nPos - RATE_OFFSET));
    m_resource.FindValueByKey(CONTROL_RATE_UNIT, true)->SetText(FormatToStaticWString(L"%%"));
    for ( int nMark = 0; nMark < RATE_MARK_COUNT; ++nMark )
        m_resource.FindValueByKey(CONTROL_RATE_MARK_FIRST + nMark, true)
            ->SetText(FormatToStaticWString(L"%d%%", nMark * RATE_MARK_STEP - RATE_OFFSET));

    LWString strTooltip(*g_TextStringManager.GetText(L"UIIT_MSG_TP_FORT_TAX_TARGET"));
    m_resource.FindValueByKey(CONTROL_TOOLTIP_TARGET, true)->SetTooltipText(&strTooltip);
    m_resource.FindValueByKey(CONTROL_TOOLTIP_TARGET, true)->AddStyle(CIFWnd::STYLE_TOOLTIP);
    strTooltip = *g_TextStringManager.GetText(L"UIIT_MSG_TP_FORT_TAX_CHANGE");
    m_resource.FindValueByKey(CONTROL_TOOLTIP_CHANGE, true)->SetTooltipText(&strTooltip);
    m_resource.FindValueByKey(CONTROL_TOOLTIP_CHANGE, true)->AddStyle(CIFWnd::STYLE_TOOLTIP);
    strTooltip = *g_TextStringManager.GetText(L"UIIT_MSG_TP_FORT_TAX_LEVY");
    m_resource.FindValueByKey(CONTROL_TOOLTIP_LEVY, true)->SetTooltipText(&strTooltip);
    m_resource.FindValueByKey(CONTROL_TOOLTIP_LEVY, true)->AddStyle(CIFWnd::STYLE_TOOLTIP);

    for ( int nTarget = 0; nTarget < TAX_TARGET_COUNT; ++nTarget )
        m_apTaxTargets[nTarget] = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_TAX_TARGET + nTarget, true));
    return 1;
}

// 0x764590
void CIFTaxManagement::RefreshTaxInfo()
{
    LMap<DWORD, SSiegeFortressRecord*>::Type* pFortresses = g_GlobalDataManager.GetSiegeFortressMap();
    LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = pFortresses->find(m_info.dwSenderId);
    if ( it != pFortresses->end() )
    {
        const SSiegeFortressRecord* pFortress = it->second;
        const LWString strName = g_GlobalDataManager.GetSiegeFortressName(m_info.dwSenderId);
        m_resource.FindValueByKey(CONTROL_FORTRESS_NAME, true)->SetText(FormatToStaticWString(L"%s", strName.c_str()));

        // The taxed targets: one bit each in the record's column 11.
        const WORD wTargets = pFortress->wValue96;
        for ( int nTarget = 0; nTarget < TAX_TARGET_COUNT; ++nTarget )
            m_apTaxTargets[nTarget]->SetChecked((wTargets >> nTarget) & 1);
        for ( int nTarget = 0; nTarget < TAX_TARGET_COUNT; ++nTarget )
            m_apTaxTargets[nTarget]->SetEnabled(false);
    }

    m_pSlider->SetPos((short)m_info.wField0C + RATE_OFFSET, 1);
    wchar_t szTax[256];
    _i64tow_s(m_info.nValue18, szTax, 256, 10);
    m_resource.FindValueByKey(CONTROL_TAX_VALUE, true)->SetText(szTax);

    const bool bGuildMaster = g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->GetCharName());
    m_pChangeButton->SetEnabled(bGuildMaster);
    m_pLevyButton->SetEnabled(bGuildMaster);
}

// 0x764870
void CIFTaxManagement::OnTaxRateChanged(WORD wTaxRate)
{
    if ( !m_info.dwField00 )
        return;
    m_info.wField0C = wTaxRate;
    RefreshTaxInfo();
    const LWString strName = g_GlobalDataManager.GetSiegeFortressName(m_info.dwSenderId);
    wchar_t szLine[512];
    swprintf_s(szLine, 512, Text(L"UIIT_MSG_FORT_MANAGER_TAXCHANGE_COMPLETE"), strName.c_str(),
               (int)(short)m_info.wField0C);
    g_pCGInterface->ShowSystemMessageByType(0, szLine);
}

// 0x764990
void CIFTaxManagement::OnTaxCollected(__int64 nAmount)
{
    if ( !m_info.dwField00 )
        return;
    m_info.nValue18 -= nAmount;
    RefreshTaxInfo();
}

// 0x764DC0
char CIFTaxManagement::ShowTaxDialog(int nDialog)
{
    if ( m_pDialog && !CloseTaxDialog() )
        return 0;

    BYTE byLayout, byInputBox;
    const RECT* pRect;
    if ( nDialog == DIALOG_TAX_CHANGE )
    {
        pRect      = &s_rcChangeDialog;
        byLayout   = CIFMessageBox::LAYOUT_TAX_MODIFY;
        byInputBox = CIFMessageBox::INPUTBOX_TAX_CHANGE;
    }
    else if ( nDialog == DIALOG_TAX_LEVY )
    {
        pRect      = &s_rcLevyDialog;
        byLayout   = CIFMessageBox::LAYOUT_TAX_LEVY;
        byInputBox = CIFMessageBox::INPUTBOX_TAX_LEVY;
    }
    else
    {
        return 0;
    }

    m_pDialog = static_cast<CIFMessageBox*>(CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, pRect, nDialog, 0));
    m_pDialog->SetContext(m_info);   // the copy 0x764B40
    m_pDialog->SwitchBoxType(byLayout);
    m_pDialog->SetInputBoxLayout(byInputBox);
    m_pDialog->SetVisible(1);
    m_pDialog->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pDialog, 0);
    return nDialog == DIALOG_TAX_LEVY ? 1 : 0;
}

// 0x764F50
char CIFTaxManagement::OnCollectTaxClicked()
{
    m_info.byType = REQUEST_TAX_LEVY;
    return ShowTaxDialog(DIALOG_TAX_LEVY);
}

// 0x764F70
char CIFTaxManagement::OnChangeTaxClicked()
{
    m_info.wField0E = (WORD)(m_pSlider->m_nPos - RATE_OFFSET);
    m_info.byType   = REQUEST_TAX_CHANGE;
    return ShowTaxDialog(DIALOG_TAX_CHANGE);
}

// 0x764FA0
void CIFTaxManagement::OnTaxInfoReceived(const SUIEventInfo* pInfo)
{
    m_info = *pInfo;   // operator= 0x644790
    if ( m_info.byType <= REQUEST_TAX_LEVY )
        RefreshTaxInfo();
}
