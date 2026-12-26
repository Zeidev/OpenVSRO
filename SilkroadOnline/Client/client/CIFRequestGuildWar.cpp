#include "CIFRequestGuildWar.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFButton.h"
#include "CIFStatic.h"
#include "CIFEdit.h"
#include "CIFComboBox.h"
#include "CIFMessageBox.h"                      // the gold box, g_CIFMessageBoxRuntimeClass
#include "CIFMainPopup.h"
#include "CIFInventory.h"                       // the gold of the inventory
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData: the own guild
#include "SGuildInfo.h"
#include "CNIFOpenMarketBalanceWnd.h"           // GetGoldAmountColor
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CGame.h"                              // g_Game: the name filter
#include "CGFXMainFrame.h"                      // g_pMainFrame: GetFontHandle
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // WideToLString
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB530 (registered at 0xD6F250): "CIFRequestGuildWar", sizeof 0x858, base CIFFrame.
SGWndRuntimeClass g_CIFRequestGuildWarRuntimeClass("CIFRequestGuildWar", CIFRequestGuildWar::CreateObject,
                                                   CIFRequestGuildWar::DestroyObject, &g_CIFFrameRuntimeClass,
                                                   sizeof(CIFRequestGuildWar), 0);

// 0xDB1838: the CIFRequestGuildWar message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFRequestGuildWar, CIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFRequestGuildWar::OnKeyChar)     // 0x71A6F0
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CIFRequestGuildWar::OnButtonClicked)                      // 0x71C480
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CIFRequestGuildWar::OnButtonClicked)                      // 0x71C480
    MSGMAP_ENTRY(0x1, 0x0, 28, 28, MSGSIG_V, CIFRequestGuildWar::OnGoldClicked)                      // 0x71AE80
    MSGMAP_ENTRY(0x2, 0x806F, 24, 24, MSGSIG_V_MESSAGE_HWND, CIFRequestGuildWar::OnPeriodSelected)   // 0x71A5A0
    MSGMAP_ENTRY(0x2, 0x806F, 25, 25, MSGSIG_V_MESSAGE_HWND, CIFRequestGuildWar::OnPeriodSelected)   // 0x71A5A0
    MSGMAP_ENTRY(0x2, 0x806F, 26, 26, MSGSIG_V_MESSAGE_HWND, CIFRequestGuildWar::OnPeriodSelected)   // 0x71A5A0
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFRequestGuildWar::OnGoldBoxResult)     // 0x71A880
END_MSGMAP()


// --- unported callees ---
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const char* const s_szSourceFile        = "D:\\vss-od\\Silkroad\\Client\\client\\IFRequestGuildWar.cpp";
    const int         ASSERT_LINE_VICTORY   = 375;
    const char* const s_szLayoutRequest     = "resinfo\\ifguildwarrequest.txt";
    const char* const s_szLayoutConfirm     = "resinfo\\ifguildwarconfirm.txt";
    const char* const s_szLayoutAgreement   = "resinfo\\ifguildwaragree.txt";
    const char* const s_szSectionCreate     = "Create";
    const char* const s_szSectionCondition  = "Condition";
    const char* const s_szSectionMessage    = "Message";
    const char* const s_szSectionInputGuild = "InputGuild";
    const char* const s_szFramePrefix       = "interface\\messagebox\\msgbox2_window_";
    const char* const s_szGoldIcon          = "icon\\mini_gold_icon.ddj";

    const char* const s_szParamType         = "type";
    const char* const s_szParamVictoryPoint = "victory_point_id";
    const char* const s_szParamWarPeriod    = "war_period_data";
    const char* const s_szParamJobId        = "overlapped_job_id";
    const char* const s_szParamSenderJid    = "sender_jid";

    const wchar_t* const s_szTitleRequest   = L"UIIT_STT_INPUT_BOX";
    const wchar_t* const s_szTitleConfirm   = L"UIIT_STT_CONFIRM_BOX";
    const wchar_t* const s_szTitleAgreement = L"UIIT_STT_AGREEMENT_BOX";
    const wchar_t* const s_szUnlimited      = L"UIIT_CTL_GUILDWAR_UNLIMITED";
    const wchar_t* const s_szDay            = L"PARAM_DAY";
    const wchar_t* const s_szHour           = L"PARAM_HOUR";
    const wchar_t* const s_szMinute         = L"PARAM_MINUTE";
    const wchar_t* const s_szSanctionWar    = L"UIIT_MSG_GUILDWAR_SANCTIONWAR_01";
    const wchar_t* const s_szConsentWar     = L"UIIT_MSG_GUILDWAR_CONSENTWAR_01";
    const wchar_t* const s_szErrSelfWar     = L"UIIT_MSG_GUILDWARERR_SELFWAR";
    const wchar_t* const s_szErrNameLength  = L"UIIT_MSG_GUILDERR_INVALID_GUILDNAME_LEN";
    const wchar_t* const s_szErrInput       = L"UIIT_MSG_GUILDWARERR_ERRINPUT";
    const wchar_t* const s_szErrNoName      = L"UIIT_MSG_GUILDWAR_HGN_INPUT";
    const wchar_t* const s_szErrGoldLimit   = L"UIIT_MSG_GUILDWARERR_LIMIT_COMPENSATION";
    const wchar_t* const s_szWarRefusal     = L"UIIT_MSG_GUILDWAR_WARREFUSAL";

    // The victory points of the victory point combo (0xDB1844).
    const DWORD s_adwVictoryPoints[] = { 5000, 10000, 50000, 100000, 150000, 250000, 300000 };

    const __int64 GOLD_LIMIT            = 500000000;    // the most gold a war may carry
    const int   GUILD_NAME_MIN          = 2;            // the guild name's narrow length
    const int   GUILD_NAME_MAX          = 12;
    const int   DIALOG_CX               = 350;
    const int   DIALOG_CY_REQUEST       = 257;
    const int   DIALOG_CY               = 222;
    const int   COMBO_TEXT_LAYOUT       = 2;            // the combos' texts centred
    const int   COMBO_ROWS              = 7;
    const int   STOREMSG_GOLD           = 9;            // CIFMessageBox::SetMessageType: a gold amount
    const int   EDIT_STYLE_NUMERIC_1    = 1;
    const int   EDIT_STYLE_NUMERIC_2    = 2;
    const int   GOLD_BOX_CX             = 308;
    const int   GOLD_BOX_CY             = 148;
    const int   KEY_ESCAPE              = 27;
    const int   TEXT_BUFFER_LENGTH      = 24;

    CIFInventory* GetInventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // "NN<suffix>" for each of nCount values (step nStep) into *pvecTexts, then the unlimited text.
    void FillPeriodTexts(LVector<LWString>::Type* pvecTexts, int nCount, int nStep, const wchar_t* pszSuffixKey,
                         const LWString& strUnlimited)
    {
        pvecTexts->reserve(nCount + 1);
        for ( int i = 0; i < nCount; ++i )
        {
            wchar_t szText[TEXT_BUFFER_LENGTH];
            swprintf_s(szText, TEXT_BUFFER_LENGTH, L"%0.2d%s", i * nStep,
                       g_TextStringManager.GetText(pszSuffixKey)->c_str());
            pvecTexts->push_back(LWString(szText));
        }
        pvecTexts->push_back(strUnlimited);
    }

    // The combo control nId: nRows rows, the texts of vecTexts, entry nSelection selected.
    void FillCombo(CInterfaceResource* pResource, int nId, int nRows, const LVector<LWString>::Type& vecTexts,
                   int nSelection)
    {
        CIFComboBox* pCombo = static_cast<CIFComboBox*>(pResource->FindValueByKey(nId, true));
        pCombo->SetMaxVisibleItems(nRows);
        pCombo->SetLayoutValue1(COMBO_TEXT_LAYOUT);
        for ( LVector<LWString>::Type::const_iterator it = vecTexts.begin(); it != vecTexts.end(); ++it )
            pCombo->AppendItem(it->c_str());
        pCombo->SetCurrentSelection(nSelection);
    }

    // The gold label nId shows n64Gold in its gold colour.
    void ShowGold(CIFWnd* pLabel, __int64 n64Gold)
    {
        pLabel->FontTexture().SetAllColorSlots(GetGoldAmountColor(n64Gold));
        LWString strGold;
        FormatInt64Grouped(&strGold, n64Gold, 3, NULL);
        pLabel->SetText(strGold.c_str());
    }

    // The error text of pszKey as a system message and a notification.
    void ShowError(const wchar_t* pszKey)
    {
        const LWString strKey(pszKey);
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(strKey)->c_str());
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(strKey));
    }
}

// 0x71B790
CIFRequestGuildWar::CIFRequestGuildWar()   // : CIFFrame() (0x8151E0)
    : m_byDialogMode(0)
    , m_n64Gold(0)
    , m_pOkButton(NULL)
    , m_pCancelButton(NULL)
    , m_pTitle(NULL)
    , m_pDragArea(NULL)
    , m_pGoldBox(NULL)
{
}

// 0x71AEE0 (scalar deleting 0x71B020, CTextBoard thunk 0x71AFD0): the vectors, the parameters and the
// guild name free themselves; then ~CIFFrame (0x815210).
CIFRequestGuildWar::~CIFRequestGuildWar()
{
}

// 0x71BEC0
CIFRequestGuildWar* CIFRequestGuildWar::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFRequestGuildWar));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFRequestGuildWar();
}

// 0x71A4C0
void CIFRequestGuildWar::DestroyObject(CIFRequestGuildWar* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFRequestGuildWar();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x71AFC0)
void* CIFRequestGuildWar::GetClassMetadataAddress()
{
    return &g_CIFRequestGuildWarRuntimeClass;
}

// slot 1 (0x71AFE0): the dword at record+0x0C (0xEEB53C).
INT_PTR CIFRequestGuildWar::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFRequestGuildWarRuntimeClass.pParent;
}

// slot 3 (0x71A4E0)
void* CIFRequestGuildWar::GetSharedDispatchMetadata()
{
    return &g_CIFRequestGuildWarMessageMap;
}

// --- the war period ---

// 0x71A780: days in bits 10..14, hours in bits 15..19, ten minutes in bits 20..25.
void CIFRequestGuildWar::DecodeWarPeriod(DWORD dwPeriod, DWORD* pdwDays, DWORD* pdwHours, DWORD* pdwMinutes)
{
    if ( dwPeriod == WAR_PERIOD_UNLIMITED )
    {
        *pdwDays    = DAYS_UNLIMITED;
        *pdwHours   = HOURS_UNLIMITED;
        *pdwMinutes = MINUTES_UNLIMITED;
        return;
    }
    *pdwDays = (dwPeriod >> 10) & 0x1F;
    DWORD dwHours = (dwPeriod >> 15) & 0x1F;
    if ( dwHours >= HOURS_UNLIMITED )
        dwHours = HOURS_UNLIMITED;
    *pdwHours = dwHours;
    const DWORD dwMinutes = (dwPeriod >> 20) & 0x3F;
    *pdwMinutes = ( dwMinutes > 50 ) ? MINUTES_UNLIMITED : dwMinutes / 10;
}

// 0x71A810
void CIFRequestGuildWar::EncodeWarPeriod(DWORD dwDays, DWORD dwHours, DWORD dwMinutes, DWORD* pdwPeriod)
{
    if ( dwDays == DAYS_UNLIMITED || dwHours == HOURS_UNLIMITED || dwMinutes == MINUTES_UNLIMITED )
        *pdwPeriod = WAR_PERIOD_UNLIMITED;
    else
        *pdwPeriod = ((dwMinutes * 0xA00000) & 0x3F00000) | (((dwDays & 0x1F) | ((dwHours & 0x1F) << 5)) << 10);
}

// --- parameters ---

// 0x71B690
DWORD CIFRequestGuildWar::GetParam(const char* pszName)
{
    LHashMap<LString, DWORD>::Type::iterator it = m_params.find(LString(pszName));
    if ( it == m_params.end() )
        return (DWORD)-1;
    return it->second;
}

// 0x71BE10
void CIFRequestGuildWar::SetParam(const char* pszName, DWORD dwValue)
{
    m_params[LString(pszName)] = dwValue;
}

// --- layout ---

// slot 10 (0x71B8A0)
char CIFRequestGuildWar::OnCreate(int nParam)
{
    RequestTailReorder();
    CIFFrame::OnCreate(nParam);

    // The title (200) and the drag area (201) across the top.
    RECT rcMargins = { 0, 0, 0, 0 };
    RECT rcSelf;
    GetRect(&rcSelf);
    RECT rcTitle = { 10, 11, rcSelf.right - 21, 12 };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcTitle, CONTROL_TITLE, 0));
    m_pTitle->SetClientMargins(&rcMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    RECT rcDrag = { 10, 0, rcSelf.right - 21, 34 };
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rcDrag,
                                                        CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetClientMargins(&rcMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);

    // The texts of the combos: the victory points, then days, hours and ten minutes, each list
    // ending with "unlimited".
    const LWString strUnlimited(g_TextStringManager.GetText(s_szUnlimited)->c_str());
    m_vecVictoryPoints.reserve(8);
    for ( int i = 0; i < (int)(sizeof(s_adwVictoryPoints) / sizeof(s_adwVictoryPoints[0])); ++i )
    {
        wchar_t szText[TEXT_BUFFER_LENGTH];
        swprintf_s(szText, TEXT_BUFFER_LENGTH, L"%d", s_adwVictoryPoints[i]);
        m_vecVictoryPoints.push_back(LWString(szText));
    }
    m_vecVictoryPoints.push_back(strUnlimited);
    FillPeriodTexts(&m_vecDays, DAYS_UNLIMITED, 1, s_szDay, strUnlimited);
    FillPeriodTexts(&m_vecHours, HOURS_UNLIMITED, 1, s_szHour, strUnlimited);
    FillPeriodTexts(&m_vecMinutes, MINUTES_UNLIMITED, 10, s_szMinute, strUnlimited);
    return 1;
}

// slot 21 (0x71A740)
int CIFRequestGuildWar::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutTitle();
    return 1;
}

// 0x71A4F0
void CIFRequestGuildWar::LayoutTitle()
{
    RECT rc;
    GetRect(&rc);
    const int cxTitle = rc.right - 21;
    m_pTitle->MoveTo(rc.left + 10, rc.top + 11);
    m_pTitle->SetExtentAlias(cxTitle, 12);
    m_pDragArea->MoveTo(rc.left + 10, rc.top);
    m_pDragArea->SetExtentAlias(cxTitle, 34);
}

// slot 43 (0x71A760)
char CIFRequestGuildWar::CloseWindow()
{
    DestroyGoldBox();
    CIFWnd::CloseWindow();
    return 1;
}

// 0x71B620
BYTE CIFRequestGuildWar::SetDialogMode(BYTE byMode)
{
    switch ( byMode )
    {
    case MODE_REQUEST:   LoadRequestLayout();   break;
    case MODE_CONFIRM:   LoadConfirmLayout();   break;
    case MODE_AGREEMENT: LoadAgreementLayout(); break;
    default:
        return 0;
    }
    m_pOkButton     = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_OK, true));
    m_pCancelButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_CANCEL, true));
    m_byDialogMode  = byMode;
    return 1;
}

// 0x71B070
void CIFRequestGuildWar::LoadRequestLayout()
{
    m_resource.SetResourceNameAndHash(s_szLayoutRequest);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCondition), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionMessage), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionInputGuild), this);
    SetPrimaryTextureName(LString(s_szFramePrefix), 0, 0);
    SetExtentAlias(DIALOG_CX, DIALOG_CY_REQUEST);
    m_pTitle->SetText(g_TextStringManager.GetText(s_szTitleRequest)->c_str());

    FillCombo(&m_resource, CONTROL_VICTORY_POINT, (int)m_vecVictoryPoints.size(), m_vecVictoryPoints, 2);
    FillCombo(&m_resource, CONTROL_DAYS, COMBO_ROWS, m_vecDays, 1);
    FillCombo(&m_resource, CONTROL_HOURS, COMBO_ROWS, m_vecHours, 0);
    FillCombo(&m_resource, CONTROL_MINUTES, COMBO_ROWS, m_vecMinutes, 0);

    m_n64Gold = 0;
    static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GOLD, true))->SetTextFormatted(L"%I64d", m_n64Gold);  // 0xE1800C
    CIFEdit* pNameEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_GUILD_NAME, true));
    pNameEdit->SetMaxLength(GUILD_NAME_MAX);
    pNameEdit->SetText(L"");
    pNameEdit->AddEditStyle(EDIT_STYLE_NUMERIC_2);
    pNameEdit->SetFocusWindow();
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_OK, true))->SetEnabled(true);
}

// 0x71AAD0
void CIFRequestGuildWar::LoadConfirmLayout()
{
    m_resource.SetResourceNameAndHash(s_szLayoutConfirm);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCondition), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionMessage), this);
    SetPrimaryTextureName(LString(s_szFramePrefix), 0, 0);
    SetExtentAlias(DIALOG_CX, DIALOG_CY);
    m_pTitle->SetText(g_TextStringManager.GetText(s_szTitleConfirm)->c_str());
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_OK, true))->SetEnabled(true);
}

// 0x71A9B0
void CIFRequestGuildWar::LoadAgreementLayout()
{
    m_resource.SetResourceNameAndHash(s_szLayoutAgreement);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCondition), this);
    m_resource.CreateControlsFromLayout(LString(s_szSectionMessage), this);
    SetPrimaryTextureName(LString(s_szFramePrefix), 0, 0);
    SetExtentAlias(DIALOG_CX, DIALOG_CY);
    m_pTitle->SetText(g_TextStringManager.GetText(s_szTitleAgreement)->c_str());
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_OK, true))->SetEnabled(true);
}

// 0x71BF30
void CIFRequestGuildWar::SetWarDetails(LWString strGuildName, DWORD dwVictoryPointId, DWORD dwWarPeriod,
                                       __int64 n64Gold)
{
    if ( m_byDialogMode == MODE_REQUEST )
    {
        // The request again: the name and the combos.
        if ( CIFWnd* pNameEdit = m_resource.FindValueByKey(CONTROL_GUILD_NAME, true) )
            pNameEdit->SetText(strGuildName.c_str());
        CIFComboBox* pVictory = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_VICTORY_POINT, true));
        CIFComboBox* pDays    = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_DAYS, true));
        CIFComboBox* pHours   = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_HOURS, true));
        CIFComboBox* pMinutes = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_MINUTES, true));
        if ( pVictory )
            pVictory->SetCurrentSelection((int)dwVictoryPointId);
        if ( pDays && pHours && pMinutes )
        {
            DWORD dwDays = 0, dwHours = 0, dwMinutes = 0;
            DecodeWarPeriod(dwWarPeriod, &dwDays, &dwHours, &dwMinutes);
            pDays->SetCurrentSelection((int)dwDays);
            pHours->SetCurrentSelection((int)dwHours);
            pMinutes->SetCurrentSelection((int)dwMinutes);
        }
    }
    else
    {
        if ( m_byDialogMode == MODE_CONFIRM )
        {
            if ( CIFStatic* pText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_TEXT, true)) )
                pText->SetTextFormatted(g_TextStringManager.GetText(s_szSanctionWar)->c_str(), strGuildName.c_str());
        }
        else if ( m_byDialogMode == MODE_AGREEMENT )
        {
            if ( CIFStatic* pText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_TEXT, true)) )
                pText->SetTextFormatted(g_TextStringManager.GetText(s_szConsentWar)->c_str(), strGuildName.c_str());
            // The war asks for more gold than the inventory holds: no agreement.
            if ( n64Gold > GetInventory()->m_n64Gold )
                static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_OK, true))->SetEnabled(false);
        }

        if ( CIFWnd* pVictoryText = m_resource.FindValueByKey(CONTROL_VICTORY_TEXT, true) )
        {
            if ( m_vecVictoryPoints.size() <= dwVictoryPointId
                 && !BSAssertDialog(ASSERT_LINE_VICTORY, s_szSourceFile, "m_vecStrVictoryPoint.size() > (DWORD)nPointID") )
                __debugbreak();
            pVictoryText->SetText(m_vecVictoryPoints.at(dwVictoryPointId).c_str());
        }
        if ( CIFWnd* pPeriodText = m_resource.FindValueByKey(CONTROL_PERIOD_TEXT, true) )
        {
            DWORD dwDays = 0, dwHours = 0, dwMinutes = 0;
            DecodeWarPeriod(dwWarPeriod, &dwDays, &dwHours, &dwMinutes);
            wchar_t szText[128];
            if ( dwDays == DAYS_UNLIMITED || dwHours == HOURS_UNLIMITED || dwMinutes == MINUTES_UNLIMITED )
                swprintf_s(szText, 128, L"%s", m_vecDays.at(DAYS_UNLIMITED).c_str());
            else
                swprintf_s(szText, 128, L"%s %s %s", m_vecDays.at(dwDays).c_str(),                 // 0xD8FD38
                           m_vecHours.at(dwHours).c_str(), m_vecMinutes.at(dwMinutes).c_str());
            pPeriodText->SetText(szText);
        }
        SetParam(s_szParamVictoryPoint, dwVictoryPointId);
        SetParam(s_szParamWarPeriod, dwWarPeriod);
    }

    m_strGuildName = strGuildName;
    if ( CIFWnd* pGold = m_resource.FindValueByKey(CONTROL_GOLD, true) )
    {
        ShowGold(pGold, n64Gold);
        m_n64Gold = n64Gold;
    }
}

// --- the gold box ---

// 0x71A570
void CIFRequestGuildWar::DestroyGoldBox()
{
    if ( m_pGoldBox )
    {
        CGWnd::ScheduleWindowDelete(m_pGoldBox);
        m_pGoldBox = NULL;
    }
}

// 0x71ABF0
void CIFRequestGuildWar::OpenGoldBox()
{
    if ( g_pCGInterface->m_by7B4 )
        return;
    DestroyGoldBox();
    RECT rcBox = { 0, 0, GOLD_BOX_CX, GOLD_BOX_CY };
    m_pGoldBox = static_cast<CIFMessageBox*>(CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox,
                                                              CONTROL_GOLD_BOX, 0));
    m_pGoldBox->SwitchBoxType(2);
    m_pGoldBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pGoldBox, 0);
    m_pGoldBox->SwitchBoxType(3);
    m_pGoldBox->SetParam(s_szParamType, 0);
    static_cast<CIFWnd*>(GetParent())->RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    m_pGoldBox->SetVisible(1);
    m_pGoldBox->SetAlpha(255);
    m_pGoldBox->SetMessageType(STOREMSG_GOLD);
    m_pGoldBox->SetInputMode(2);
    m_pGoldBox->m_pQuantityFrame->SetVisible(0);

    // A numeric edit from 0 up to the inventory's gold (at most the war limit).
    CIFEdit* pEdit = m_pGoldBox->m_pQuantityEdit;
    pEdit->SetFocusWindow();
    wchar_t szZero[256];
    swprintf_s(szZero, 256, L"%d", 0);
    pEdit->SetText(szZero);
    pEdit->SetHighlighted(1);
    pEdit->AddEditStyle(EDIT_STYLE_NUMERIC_1);
    pEdit->AddEditStyle(EDIT_STYLE_NUMERIC_2);
    pEdit->SetClampToMin(0);
    pEdit->SetClampToMax(1);
    const __int64 n64Gold = GetInventory()->m_n64Gold;
    pEdit->SetMaxNumber(n64Gold >= GOLD_LIMIT ? GOLD_LIMIT : n64Gold);
    m_pGoldBox->m_pStoreIcon->SetPrimaryTextureName(LString(s_szGoldIcon), 0, 0);
}

// --- message-map handlers ---

// 0x71A6F0
int CIFRequestGuildWar::OnKeyChar(int nChar, int /*nParam2*/, int /*nParam3*/)
{
    if ( nChar != KEY_ESCAPE )
        return 0;
    g_pCGInterface->ToggleRequestGuildWarWnd(0, 0);
    return 1;
}

// 0x71AE80
void CIFRequestGuildWar::OnGoldClicked()
{
    // Not while the storage (26) or a shown stall (33) is open, nor in the modal state +0x7B5.
    if ( g_pCGInterface->m_windows.FindValueByKey(26, true)->IsVisible() )
        return;
    if ( CIFWnd* pStall = g_pCGInterface->m_windows.FindValueByKey(33, true) )
    {
        if ( pStall->IsVisible() )
            return;
    }
    if ( g_pCGInterface->m_by7B5 )
        return;
    if ( !m_pGoldBox )
        OpenGoldBox();
}

// 0x71A880
int CIFRequestGuildWar::OnGoldBoxResult(CIFMessageBox* pBox, int nResult)
{
    if ( (BYTE)pBox->GetParam(s_szParamType) == 0 && nResult == 1 )
    {
        CIFWnd* pGold = m_resource.FindValueByKey(CONTROL_GOLD, true);
        ShowGold(pGold, pBox->m_nQuantity);
        // (only the low DWORD of the typed amount is kept)
        m_n64Gold = (DWORD)pBox->m_nQuantity;
    }
    DestroyGoldBox();
    return 1;
}

// 0x71A5A0
void CIFRequestGuildWar::OnPeriodSelected(const int* pInfo, const void* /*pArgument*/)
{
    const int nSender = CGWnd::GetMessageSenderControlId();
    CIFComboBox* pDays    = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_DAYS, true));
    CIFComboBox* pHours   = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_HOURS, true));
    CIFComboBox* pMinutes = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_MINUTES, true));
    const int nSelection = pInfo[3];

    if ( nSender == CONTROL_DAYS || nSender == CONTROL_HOURS || nSender == CONTROL_MINUTES )
    {
        // An unlimited entry makes the period unlimited in all three combos; a limited one takes the
        // others off unlimited.
        if ( nSender == CONTROL_DAYS && nSelection == DAYS_UNLIMITED )
        {
            pHours->SetCurrentSelection(HOURS_UNLIMITED);
            pMinutes->SetCurrentSelection(MINUTES_UNLIMITED);
        }
        else if ( nSender == CONTROL_HOURS && nSelection == HOURS_UNLIMITED )
        {
            pDays->SetCurrentSelection(DAYS_UNLIMITED);
            pMinutes->SetCurrentSelection(MINUTES_UNLIMITED);
        }
        else if ( nSender == CONTROL_MINUTES && nSelection == MINUTES_UNLIMITED )
        {
            pDays->SetCurrentSelection(DAYS_UNLIMITED);
            pHours->SetCurrentSelection(HOURS_UNLIMITED);
        }
        else
        {
            if ( pDays->GetSelection() == DAYS_UNLIMITED )
                pDays->SetCurrentSelection(0);
            if ( pHours->GetSelection() == HOURS_UNLIMITED )
                pHours->SetCurrentSelection(0);
            if ( pMinutes->GetSelection() == MINUTES_UNLIMITED )
                pMinutes->SetCurrentSelection(0);
        }
    }

    // OK needs a period that is not zero.
    if ( !m_pOkButton )
        return;
    if ( pDays->GetSelection() || pHours->GetSelection() || pMinutes->GetSelection() )
    {
        if ( !m_pOkButton->IsEnabled() )
            m_pOkButton->SetEnabled(true);
    }
    else if ( m_pOkButton->IsEnabled() )
    {
        m_pOkButton->SetEnabled(false);
    }
}

// 0x71C480
void CIFRequestGuildWar::OnButtonClicked()
{
    if ( !m_pOkButton || !m_pCancelButton )
        return;
    const int nSender = CGWnd::GetMessageSenderControlId();
    const bool bOk = m_pOkButton->GetControlId() == nSender;

    if ( m_byDialogMode == MODE_REQUEST )
    {
        if ( bOk )
        {
            // The enemy guild's name: not the own guild, 2 .. 12 narrow characters, past the filter;
            // the gold within the limit. Then the confirmation of the request.
            const LWString strName(m_resource.FindValueByKey(CONTROL_GUILD_NAME, true)->GetText());
            const LString strNarrow = WideToLString(strName);
            if ( strNarrow.empty() )
            {
                ShowError(s_szErrNoName);
                return;
            }
            if ( strName == g_charDependentData.GetGuild()->strName )
            {
                ShowError(s_szErrSelfWar);
                return;
            }
            if ( (unsigned int)(strNarrow.size() - GUILD_NAME_MIN) > GUILD_NAME_MAX - GUILD_NAME_MIN )
            {
                ShowError(s_szErrNameLength);
                return;
            }
            if ( !g_Game.m_pStringCheck->IsAllowedGuildName(strName) )
            {
                ShowError(s_szErrInput);
                return;
            }
            if ( m_n64Gold > GOLD_LIMIT )
            {
                LWString strLimit;
                FormatInt64Grouped(&strLimit, GOLD_LIMIT, 3, NULL);
                wchar_t szText[256];
                swprintf_s(szText, 256, g_TextStringManager.GetText(s_szErrGoldLimit)->c_str(), strLimit.c_str());
                const LWString strMessage(szText);
                g_pCGInterface->ShowSystemMessageByType(0, strMessage.c_str());
                g_pCGInterface->ShowNotificationIfNonEmpty(&strMessage);
                return;
            }

            CIFComboBox* pVictory = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_VICTORY_POINT, true));
            CIFComboBox* pDays    = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_DAYS, true));
            CIFComboBox* pHours   = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_HOURS, true));
            CIFComboBox* pMinutes = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_MINUTES, true));
            const DWORD dwVictoryPointId = (DWORD)pVictory->GetSelection();
            DWORD dwPeriod = 0;
            EncodeWarPeriod((DWORD)pDays->GetSelection(), (DWORD)pHours->GetSelection(), (DWORD)pMinutes->GetSelection(),
                            &dwPeriod);
            const __int64 n64Gold = m_n64Gold;
            // (this window is destroyed by the first toggle; the confirmation is a new one)
            g_pCGInterface->ToggleRequestGuildWarWnd(0, 0);
            g_pCGInterface->ToggleRequestGuildWarWnd(1, MODE_CONFIRM);
            if ( CIFRequestGuildWar* pConfirm = static_cast<CIFRequestGuildWar*>(
                     g_pCGInterface->m_windows.FindValueByKey(59, true)) )
                pConfirm->SetWarDetails(strName, dwVictoryPointId, dwPeriod, n64Gold);
            return;
        }
    }
    else if ( m_byDialogMode == MODE_AGREEMENT )
    {
        const DWORD dwJobId     = GetParam(s_szParamJobId);
        const DWORD dwSenderJid = GetParam(s_szParamSenderJid);
        if ( bOk )
        {
            g_InterfaceNetSender.SendGuildWarResponse(dwJobId, dwSenderJid, 1);
        }
        else
        {
            g_InterfaceNetSender.SendGuildWarResponse(dwJobId, dwSenderJid, 0);
            const LWString strOwnGuild(g_charDependentData.GetGuild()->strName);
            wchar_t szText[256];
            swprintf_s(szText, 256, g_TextStringManager.GetText(s_szWarRefusal)->c_str(), strOwnGuild.c_str());
            g_pCGInterface->ShowSystemMessageByType(0, szText);
            const LWString strMessage(szText);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strMessage);
        }
    }
    else if ( m_byDialogMode == MODE_CONFIRM && bOk )
    {
        const BYTE byVictoryPointId = (BYTE)GetParam(s_szParamVictoryPoint);
        const DWORD dwPeriod = GetParam(s_szParamWarPeriod);
        g_InterfaceNetSender.SendGuildWarRequest(&m_strGuildName, byVictoryPointId, dwPeriod, m_n64Gold);
    }
    g_pCGInterface->ToggleRequestGuildWarWnd(0, 0);
}
