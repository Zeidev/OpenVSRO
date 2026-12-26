#include "CIFPartyMatch.h"
#include "CIFChatViewer.h"
#include "CIFPartyJoinProgress.h"
#include "CIFPartyMatchRegister.h"
#include "CIFPartyMatchSlot.h"
#include "CIFButton.h"
#include "CIFComboBox.h"
#include "CIFEdit.h"
#include "CIFSpinButtonCtrl.h"
#include "CIFVerticalScroll.h"
#include "CIFMessageBox.h"
#include "CMessageBoxManager.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData
#include "CPartyRegDataMgr.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // _snprintf_s
#include <stdlib.h>                             // _wtol
#include <algorithm>                            // std::sort
#include <functional>                           // std::less, std::greater
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB8CC (registered at 0xD6FA50): "CIFPartyMatch", sizeof 0x800, base CIFMainFrame.
SGWndRuntimeClass g_CIFPartyMatchRuntimeClass("CIFPartyMatch", CIFPartyMatch::CreateObject,
                                              CIFPartyMatch::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                              sizeof(CIFPartyMatch), 0);

// 0xDB3740: the CIFPartyMatch message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFPartyMatch, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CIFPartyMatch::OnRefreshButton)                     // 0x732A80
    MSGMAP_ENTRY(0x1, 0x0, 55, 55, MSGSIG_V, CIFPartyMatch::OnSearchButton)                      // 0x73BB80
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFPartyMatch::OnJoinButton)                        // 0x739500
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CIFPartyMatch::OnWhisperButton)                     // 0x7386E0
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CIFPartyMatch::OnAutoMatchButton)                   // 0x7396E0
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CIFPartyMatch::OnRegisterButton)                    // 0x7397B0
    MSGMAP_ENTRY(0x1, 0x0, 19, 19, MSGSIG_V, CIFPartyMatch::OnEditButton)                        // 0x739900
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFPartyMatch::OnDeleteButton)                      // 0x738A30
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CIFPartyMatch::OnSortColumn)                        // 0x73E050
    MSGMAP_ENTRY(0x1, 0x0, 70, 70, MSGSIG_V, CIFPartyMatch::OnSelectRow)                         // 0x73AAB0
    MSGMAP_ENTRY(0x1, 0x0, 25, 25, MSGSIG_V, CIFPartyMatch::OnPageChanged)                       // 0x732630
    MSGMAP_ENTRY(0x2, 0x1, 26, 26, MSGSIG_V_MESSAGE_HWND, CIFPartyMatch::OnScroll)               // 0x73AB40
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFPartyMatch::OnMessageBoxResult)   // 0x732680
END_MSGMAP()

// 0x00EEB8C8
BYTE CIFPartyMatch::s_bDeleteForReRegister = 0;

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
// CIFChatViewer (interface window 1, unported; copied from CIFStallNetwork): whisper to a name.

namespace
{
    const char* const s_szLayout      = "resinfo\\ifpartymatch.txt";
    const int   MESSAGE_TYPE_NOTICE   = 4;          // CGInterface::ShowSystemMessageByType
    const int   DEFAULT_MIN_LEVEL     = 1;
    const int   DEFAULT_MAX_LEVEL     = 110;
    const int   REGISTER_MIN_LEVEL    = 5;
    const int   NAME_LENGTH           = 12;
    const int   LEVEL_LENGTH          = 3;
    const int   PURPOSE_ROWS          = 5;
    const int   PURPOSE_ALL           = 4;          // the "all" entry of the purpose combo
    const DWORD EDIT_STYLE_NUMBER     = 1;          // CIFEdit::AddEditStyle
    const int   ALIGN_RIGHT           = 2;          // CTextBoard::SetLayoutValue1
    const DWORD REFRESH_DELAY         = 2000;
    const DWORD ROWS_DELAY            = 1000;
    const int   MSG_TYPE_DELETE       = 1;          // the "type" param of the delete confirmation
    const int   RESULT_OK             = 1;
    const BYTE  MODE_EXP_SHARED       = 0x01;       // SPartyRegEntry::byPartyMode

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    CPartyRegDataMgr& PartyReg()
    {
        return g_charDependentData.m_partyReg;    // 0xEEEC58
    }

    // inline 0x6EC4B0: a party proposal box is shown (the window ignores its buttons meanwhile).
    CIFMessageBox* FindPartyProposalBox()
    {
        return g_pCGInterface->GetMessageBoxManager()->FindMessageBox(CIFMessageBox::MSGBOX_PARTY_PROPOSAL);
    }

    void EnableButton(CIFWnd* pWnd, bool bEnabled)
    {
        static_cast<CIFButton*>(pWnd)->SetEnabled(bEnabled);
    }

    // The own registration was made by the local character (its master is the local name).
    bool IsOwnRegistration(const SPartyRegEntry& own)
    {
        return own.dwRegId && own.strTitle == g_pLocalPlayer->m_strName;
    }

    // --- the sort orders of the columns (0x7326E0 .. 0x7329C0, 0x73BC50 .. 0x73C230): the
    // registrations of the current page by id; a missing first one sorts first. ---
    bool FindPair(DWORD dwLeft, DWORD dwRight, SPartyRegEntry*& pLeft, SPartyRegEntry*& pRight)
    {
        CPartyRegData* pPage = PartyReg().GetCurrentPageRegistrations();
        if ( !pPage )
            return false;
        pLeft = pPage->FindEntry(dwLeft);
        pRight = pPage->FindEntry(dwRight);
        return true;
    }

    // The member column text "members/maximum" (the original compares it through a std::set).
    LString MemberText(const SPartyRegEntry* pEntry)
    {
        char szText[128];
        _snprintf_s(szText, sizeof(szText), _TRUNCATE, "%01d/%01d", pEntry->byMemberCount,
                    (pEntry->byPartyMode & MODE_EXP_SHARED) ? 8 : 4);
        return LString(szText);
    }

    LString LevelText(const SPartyRegEntry* pEntry)
    {
        char szText[128];
        _snprintf_s(szText, sizeof(szText), _TRUNCATE, "%03d~%03d", pEntry->byMinLevel, pEntry->byMaxLevel);
        return LString(szText);
    }

#define PARTY_MATCH_ORDER(Name, Expression)                                       \
    bool Name(DWORD dwLeft, DWORD dwRight)                                        \
    {                                                                             \
        SPartyRegEntry* pLeft = NULL;                                             \
        SPartyRegEntry* pRight = NULL;                                            \
        if ( !FindPair(dwLeft, dwRight, pLeft, pRight) )                          \
            return false;                                                         \
        if ( !pLeft )                                                             \
            return true;                                                          \
        if ( !pRight )                                                            \
            return false;                                                         \
        return (Expression);                                                      \
    }

    // 0x7326E0 / 0x732750: the party mode (experience shared).
    PARTY_MATCH_ORDER(ModeLess, (pLeft->byPartyMode & 1) < (pRight->byPartyMode & 1))
    PARTY_MATCH_ORDER(ModeGreater, (pLeft->byPartyMode & 1) > (pRight->byPartyMode & 1))
    // 0x7327C0 / 0x732820: the race.
    PARTY_MATCH_ORDER(RaceLess, pLeft->byCountry < pRight->byCountry)
    PARTY_MATCH_ORDER(RaceGreater, pLeft->byCountry > pRight->byCountry)
    // 0x732880 / 0x7328F0: the master's name.
    PARTY_MATCH_ORDER(MasterLess, WStringLessNoCase(&pLeft->strTitle, &pRight->strTitle) != 0)
    PARTY_MATCH_ORDER(MasterGreater, WStringLessNoCase(&pRight->strTitle, &pLeft->strTitle) != 0)
    // 0x732960 / 0x7329C0: the purpose.
    PARTY_MATCH_ORDER(PurposeLess, pLeft->byPurpose < pRight->byPurpose)
    PARTY_MATCH_ORDER(PurposeGreater, pLeft->byPurpose > pRight->byPurpose)
    // 0x73BC50 / 0x73BE50: the member text (the smaller of the two texts, equal ones included).
    PARTY_MATCH_ORDER(MembersLess, !(MemberText(pRight) < MemberText(pLeft)))
    PARTY_MATCH_ORDER(MembersGreater, !(MemberText(pLeft) < MemberText(pRight)))
    // 0x73C050 / 0x73C230: the level range text.
    PARTY_MATCH_ORDER(LevelsLess, !(LevelText(pRight) < LevelText(pLeft)))
    PARTY_MATCH_ORDER(LevelsGreater, !(LevelText(pLeft) < LevelText(pRight)))

#undef PARTY_MATCH_ORDER
}

// 0x73A630
CIFPartyMatch::CIFPartyMatch()   // : CIFMainFrame() (0x816F20)
    : m_bSortAscending(1)
    , m_pSelectedSlot(NULL)
    , m_bySortColumn(0)
    , m_byReserved7F1(0)
    , m_pPageSpin(NULL)
    , m_dwReserved7F8(0)
    , m_pScrollBar(NULL)
{
}

// 0x737690 (scalar deleting 0x738090, CTextBoard thunk 0x737750): the row list and the two id
// vectors (compiler-emitted member destruction), then ~CIFMainFrame (0x816F60).
CIFPartyMatch::~CIFPartyMatch()
{
}

// 0x73AE20
CIFPartyMatch* CIFPartyMatch::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPartyMatch));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPartyMatch();
}

// 0x732510
void CIFPartyMatch::DestroyObject(CIFPartyMatch* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPartyMatch();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x737740)
void* CIFPartyMatch::GetClassMetadataAddress()
{
    return &g_CIFPartyMatchRuntimeClass;
}

// slot 1 (0x737760): the dword at record+0x0C (0xEEB8D8).
INT_PTR CIFPartyMatch::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPartyMatchRuntimeClass.pParent;
}

// slot 3 (0x7325A0)
void* CIFPartyMatch::GetSharedDispatchMetadata()
{
    return &g_CIFPartyMatchMessageMap;
}

// slot 4 (0x7325B0)
int CIFPartyMatch::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( nId >= CONTROL_ROW && nId <= CONTROL_ROW_LAST )
        return CONTROL_ROW;
    if ( nId >= CONTROL_HEADER && nId <= CONTROL_HEADER_LAST )
        return CONTROL_HEADER;
    return -1;
}

// slot 5 (0x73AB60)
void CIFPartyMatch::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_REFRESH )
    {
        EnableButton(m_resource.FindValueByKey(CONTROL_REFRESH, true), true);
        KillTimer(TIMER_REFRESH);
    }
    else if ( dwTimerId == TIMER_ROWS )
    {
        RefreshMemberRows();
        KillTimer(TIMER_ROWS);
    }
}

// slot 10 (0x73AE90)
char CIFPartyMatch::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("SearchInfo"), this);
    m_resource.CreateControlsFromLayout(LString("SlotListButton"), this);
    m_resource.CreateControlsFromLayout(LString("SlotList"), this);
    m_resource.FindValueByKey(CONTROL_TOTAL, true)->SetText(L"~");
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_NAME, true))->SetMaxLength(NAME_LENGTH);

    // The level range: three digits, numbers 1 .. 110 (clamped).
    const int anLevelControls[2] = { CONTROL_MIN_LEVEL, CONTROL_MAX_LEVEL };
    const int anLevelDefaults[2] = { DEFAULT_MIN_LEVEL, DEFAULT_MAX_LEVEL };
    for ( int i = 0; i < 2; ++i )
    {
        CIFEdit* pLevel = static_cast<CIFEdit*>(m_resource.FindValueByKey(anLevelControls[i], true));
        pLevel->SetMaxLength(LEVEL_LENGTH);
        pLevel->AddEditStyle(EDIT_STYLE_NUMBER);
        pLevel->SetNumericLowerBound(DEFAULT_MIN_LEVEL);
        pLevel->SetMaxNumber(DEFAULT_MAX_LEVEL);
        pLevel->SetClampToMin(1);
        pLevel->SetClampToMax(1);
        pLevel->SetText(FormatToStaticWString(L"%d", anLevelDefaults[i]));
    }

    CIFComboBox* pPurpose = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_PURPOSE, true));
    pPurpose->SetMaxVisibleItems(PURPOSE_ROWS);
    pPurpose->SetLayoutValue1(ALIGN_RIGHT);
    pPurpose->AppendItem(Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_OBJECTCOMBAT"));
    pPurpose->AppendItem(Text(L"UIIT_STT_QUEST"));
    pPurpose->AppendItem(Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_FIND_OBJECTTRADER"));
    pPurpose->AppendItem(Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_FIND_OBJECTTHIEF"));
    pPurpose->AppendItem(Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_OBJECTALL"));
    pPurpose->SetCurrentSelection(PURPOSE_ALL);

    m_pScrollBar = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScrollBar->SetRange(0, 0, 0);
    m_pScrollBar->SetPos(0);
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_listSlots.push_back(static_cast<CIFPartyMatchSlot*>(m_resource.FindValueByKey(CONTROL_ROW + i, true)));
    m_pPageSpin = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_PAGE, true));
    ClearPartyLists();
    CIFMessageBox* pProposal = FindPartyProposalBox();
    if ( !pProposal || !pProposal->IsVisible() )
        RequestListPage(0);
    RefreshButtonStates();
    AddTimer(TIMER_ROWS, ROWS_DELAY);
    return 1;
}

// slot 36 (0x732A20)
int CIFPartyMatch::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < m_pScrollBar->m_nMax )
        m_pScrollBar->ScrollBy(0);
    return 1;
}

// slot 43 (0x7333F0)
char CIFPartyMatch::CloseWindow()
{
    if ( !IsJoinProgressOpen() )
    {
        CIFWnd::CloseWindow();
        g_pCGInterface->TogglePartyMatchWnd(0);
    }
    return 0;
}

// 0x732610
char CIFPartyMatch::RequestListPage(BYTE byPage)
{
    PartyReg().SetEntry(NULL);
    g_InterfaceNetSender.SendPartyMatchListRequest(byPage);
    return 1;
}

// 0x732630 (control 25)
void CIFPartyMatch::OnPageChanged()
{
    if ( FindPartyProposalBox() )
        return;
    if ( m_pSelectedSlot )
    {
        m_pSelectedSlot->SetSelected(0);
        m_pSelectedSlot = NULL;
    }
    RequestListPage((BYTE)m_pPageSpin->GetValue());
}

// 0x732680 (message 0x8077)
int CIFPartyMatch::OnMessageBoxResult(int nBoxId, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(nBoxId));
    if ( pBox->GetParam("type") == MSG_TYPE_DELETE && nResult == RESULT_OK )
        g_InterfaceNetSender.SendPartyMatchDelete((DWORD)pBox->GetParam("reg_id"));
    g_pCGInterface->CloseSimpleMsgBox(nBoxId);
    return 1;
}

// 0x732A70
int CIFPartyMatch::GetSelectedPage()
{
    return m_pPageSpin->GetValue();
}

// 0x732A80 (control 56)
void CIFPartyMatch::OnRefreshButton()
{
    if ( FindPartyProposalBox() )
        return;
    RequestListPage((BYTE)m_pPageSpin->GetValue());
    EnableButton(m_resource.FindValueByKey(CONTROL_REFRESH, true), false);
    AddTimer(TIMER_REFRESH, REFRESH_DELAY);
}

// 0x732AE0
bool CIFPartyMatch::IsJoinProgressOpen()
{
    return m_resource.FindValueByKey(CONTROL_JOIN_PROGRESS, true) != NULL;
}

// 0x7384A0
void CIFPartyMatch::RefreshButtonStates()
{
    const SPartyRegEntry own = *PartyReg().GetEntry();
    CICPlayer* pPlayer = g_pLocalPlayer;

    // Join / auto match: no registration, no party, a level, and parties listed.
    const bool bCanJoin = !own.dwRegId && !g_charDependentData.IsPartyActive() && pPlayer->m_byLevel
                          && !m_vecShownIds.empty();
    EnableButton(m_resource.FindValueByKey(CONTROL_JOIN, true), bCanJoin);
    EnableButton(m_resource.FindValueByKey(CONTROL_AUTO_MATCH, true), bCanJoin);
    EnableButton(m_resource.FindValueByKey(CONTROL_WHISPER, true), !m_vecShownIds.empty());

    // Register: no registration, and either alone from level 5 on or the master of a party with room.
    const bool bCanRegister = !own.dwRegId
        && ((!g_charDependentData.IsPartyActive() && pPlayer->m_byLevel >= REGISTER_MIN_LEVEL)
            || (g_charDependentData.IsLocalPartyLeader() && !g_charDependentData.IsPartyFull()));
    EnableButton(m_resource.FindValueByKey(CONTROL_REGISTER, true), bCanRegister);

    // Edit / delete: the own registration.
    const bool bOwn = IsOwnRegistration(own);
    EnableButton(m_resource.FindValueByKey(CONTROL_EDIT, true), bOwn);
    EnableButton(m_resource.FindValueByKey(CONTROL_DELETE, true), bOwn);
    EnableButton(m_resource.FindValueByKey(CONTROL_SEARCH, true), true);
    // CGInterface +0x64C: a party-match join request is pending (0xB06D).
    if ( g_pCGInterface->m_autoMatchQueue.bActive )
        SetButtonsDisabled(1);
    AddTimer(TIMER_REFRESH, REFRESH_DELAY);
}

// 0x7386E0 (control 16)
void CIFPartyMatch::OnWhisperButton()
{
    if ( !m_pSelectedSlot || !m_pSelectedSlot->m_bValid )
        return;
    const DWORD dwRegId = m_pSelectedSlot->GetRegId();
    CPartyRegData* pPage = PartyReg().GetCurrentPageRegistrations();
    if ( !pPage )
        return;
    const SPartyRegEntry own = *PartyReg().GetEntry();
    if ( own.dwRegId == dwRegId )
        return;
    SPartyRegEntry* pEntry = pPage->FindEntry(dwRegId);
    if ( !pEntry )
        return;
    static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer())->SetWhisperPrefix(&pEntry->strTitle);   // inlined 0x777D10
    static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer())->GetInputEdit()->SetFocusWindow();       // 0x7A9A70
}

// 0x7387C0
void CIFPartyMatch::ReRegisterOwnParty()
{
    const SPartyRegEntry own = *PartyReg().GetEntry();
    SPartyInfo* pParty = g_charDependentData.GetParty();
    if ( pParty && pParty->bActive && own.strTitle == g_pLocalPlayer->m_strName && own.dwRegId
         && g_charDependentData.IsPartyFull() )
    {
        s_bDeleteForReRegister = 1;
        g_InterfaceNetSender.SendPartyMatchDelete(own.dwRegId);
    }
}

// 0x738890
void CIFPartyMatch::SetButtonsDisabled(char bDisabled)
{
    if ( !bDisabled )
    {
        RefreshButtonStates();
        return;
    }
    const int anButtons[] = { CONTROL_JOIN, CONTROL_AUTO_MATCH, CONTROL_REGISTER, CONTROL_EDIT, CONTROL_DELETE,
                              CONTROL_SEARCH, CONTROL_REFRESH };
    for ( int i = 0; i < (int)(sizeof(anButtons) / sizeof(anButtons[0])); ++i )
        EnableButton(m_resource.FindValueByKey(anButtons[i], true), false);
}

// 0x738940
CIFMessageBox* CIFPartyMatch::ShowDeleteConfirmation(char bShow)
{
    if ( bShow != 1 )
        return NULL;
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
        this, LWString(Text(L"UIIT_STT_PARTYMATCH_DELETE_CONFIRM")), LWString(L"UIIT_STT_CONFIRM_BOX"), 1, this);
    pBox->AddToTopLevelList();
    pBox->SetParam("type", MSG_TYPE_DELETE);
    return pBox;
}

// 0x738A30 (control 20)
void CIFPartyMatch::OnDeleteButton()
{
    if ( FindPartyProposalBox() )
        return;
    const SPartyRegEntry own = *PartyReg().GetEntry();
    if ( IsOwnRegistration(own) )
    {
        if ( CIFMessageBox* pBox = ShowDeleteConfirmation(1) )
            pBox->SetParam("reg_id", own.dwRegId);
    }
}

// 0x7390B0
void CIFPartyMatch::ShowJoinProgress(char bShow, LWString strRequester, LWString strMaster)
{
    CIFWnd* pProgress = m_resource.FindValueByKey(CONTROL_JOIN_PROGRESS, true);
    unsigned char bEnable;
    if ( bShow )
    {
        if ( !pProgress )
        {
            m_resource.CreateControlsFromLayout(LString("JoinProgress"), this);
            pProgress = m_resource.FindValueByKey(CONTROL_JOIN_PROGRESS, true);
            g_pCGInterface->CenterWndOnScreen(pProgress, (INT_PTR)this);
            static_cast<CIFPartyJoinProgress*>(pProgress)->SetJoinState(CIFPartyJoinProgress::STATE_PARTY_MATCH,
                                                                        &strRequester, &strMaster);
            pProgress->AddToTopLevelList();
        }
        bEnable = 0;
    }
    else
    {
        if ( pProgress )
            m_resource.DestroyControlsFromLayout(LString("JoinProgress"));
        if ( g_pCGInterface->m_autoMatchQueue.bActive )
        {
            SetButtonsDisabled(1);
            return;
        }
        bEnable = 1;
    }
    EnableButton(m_resource.FindValueByKey(CONTROL_REGISTER, true), bEnable != 0);
    EnableButton(m_resource.FindValueByKey(CONTROL_AUTO_MATCH, true), bEnable != 0);
    EnableButton(m_resource.FindValueByKey(CONTROL_JOIN, true), bEnable != 0);
    EnableButton(m_resource.FindValueByKey(CONTROL_SEARCH, true), bEnable != 0);
    EnableButton(m_resource.FindValueByKey(CONTROL_REFRESH, true), bEnable != 0);
}

// 0x7392C0
void CIFPartyMatch::ShowRegistrationDialog(char bShow, char bEdit)
{
    CIFWnd* pRegister = m_resource.FindValueByKey(CONTROL_REGISTER_WND, true);
    bool bEnable;
    if ( bShow )
    {
        if ( !pRegister )
        {
            m_resource.CreateControlsFromLayout(LString("PartyRegister"), this);
            pRegister = m_resource.FindValueByKey(CONTROL_REGISTER_WND, true);
            static_cast<CIFPartyMatchRegister*>(pRegister)->m_bEditMode = bEdit;
            g_pCGInterface->CenterWndOnScreen(pRegister, (INT_PTR)this);
            pRegister->AddToTopLevelList();
        }
        bEnable = false;
    }
    else
    {
        if ( pRegister )
            m_resource.DestroyControlsFromLayout(LString("PartyRegister"));
        bEnable = true;
    }
    EnableButton(m_resource.FindValueByKey(CONTROL_JOIN, true), bEnable);
    EnableButton(m_resource.FindValueByKey(CONTROL_AUTO_MATCH, true), bEnable);
    EnableButton(m_resource.FindValueByKey(CONTROL_SEARCH, true), bEnable);
    EnableButton(m_resource.FindValueByKey(CONTROL_REFRESH, true), bEnable);
}

// 0x739400
void CIFPartyMatch::ShowAutoMatchDialog(char bShow)
{
    CIFWnd* pAutoMatch = m_resource.FindValueByKey(CONTROL_AUTO_MATCH_WND, true);
    if ( bShow )
    {
        if ( !pAutoMatch )
        {
            m_resource.CreateControlsFromLayout(LString("AutoMatch"), this);
            pAutoMatch = m_resource.FindValueByKey(CONTROL_AUTO_MATCH_WND, true);
            g_pCGInterface->CenterWndOnScreen(pAutoMatch, (INT_PTR)this);
            pAutoMatch->AddToTopLevelList();
        }
        EnableButton(m_resource.FindValueByKey(CONTROL_REGISTER, true), false);
        EnableButton(m_resource.FindValueByKey(CONTROL_JOIN, true), false);
        EnableButton(m_resource.FindValueByKey(CONTROL_SEARCH, true), false);
        EnableButton(m_resource.FindValueByKey(CONTROL_REFRESH, true), false);
    }
    else if ( pAutoMatch )
    {
        m_resource.DestroyControlsFromLayout(LString("AutoMatch"));
        RefreshButtonStates();
    }
}

// 0x739500 (control 15)
void CIFPartyMatch::OnJoinButton()
{
    if ( FindPartyProposalBox() || !m_pSelectedSlot || !m_pSelectedSlot->m_bValid )
        return;
    const DWORD dwRegId = m_pSelectedSlot->GetRegId();
    CPartyRegData* pPage = PartyReg().GetCurrentPageRegistrations();
    if ( !pPage )
        return;
    SPartyRegEntry* pEntry = pPage->FindEntry(dwRegId);
    if ( !pEntry )
        return;
    // The original also builds "*"-masked copies of both names for a trader / thief party but never
    // uses them: the join progress gets the plain names.
    g_InterfaceNetSender.SendPartyMatchJoinRequest(dwRegId);
    ShowJoinProgress(1, g_pLocalPlayer->m_strName, pEntry->strTitle);
}

// 0x7396E0 (control 17)
void CIFPartyMatch::OnAutoMatchButton()
{
    if ( FindPartyProposalBox() )
        return;
    const SPartyRegEntry own = *PartyReg().GetEntry();
    if ( !own.dwRegId && !g_charDependentData.IsPartyActive() && g_pLocalPlayer->m_byLevel
         && !m_vecShownIds.empty() )
        ShowAutoMatchDialog(1);
}

// 0x7397B0 (control 18)
void CIFPartyMatch::OnRegisterButton()
{
    if ( FindPartyProposalBox() )
        return;
    if ( PartyReg().GetEntry()->dwRegId )
    {
        g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_NOTICE, Text(L"UIIT_MSG_PARTYMATCH_RECORD_ERROR_AGAIN"));
        return;
    }
    if ( !g_charDependentData.IsPartyActive() && g_pLocalPlayer->m_byLevel < REGISTER_MIN_LEVEL )
    {
        g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_NOTICE, Text(L"UIIT_MSG_PARTYMATCH_JOIN_ERROR_LEVEL"));
        return;
    }
    if ( g_charDependentData.IsPartyActive() )
    {
        if ( !g_charDependentData.IsLocalPartyLeader() )
        {
            g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_NOTICE, Text(L"UIIT_MSG_PARTYMATCH_JOIN_ERROR_PARTY"));
            return;
        }
        if ( g_charDependentData.IsPartyFull() )
        {
            g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_NOTICE, Text(L"UIIT_MSG_PARTYERR_ALREADY_FULL"));
            return;
        }
    }
    ShowRegistrationDialog(1, 0);
}

// 0x739900 (control 19)
void CIFPartyMatch::OnEditButton()
{
    if ( FindPartyProposalBox() )
        return;
    const SPartyRegEntry own = *PartyReg().GetEntry();
    if ( IsOwnRegistration(own) )
    {
        ShowRegistrationDialog(1, 1);
        static_cast<CIFPartyMatchRegister*>(m_resource.FindValueByKey(CONTROL_REGISTER_WND, true))->SetRegistration(&own);
    }
}

// 0x73A700
void CIFPartyMatch::RemovePartyId(DWORD dwRegId)
{
    IdVector::iterator it = std::find(m_vecShownIds.begin(), m_vecShownIds.end(), dwRegId);
    if ( it != m_vecShownIds.end() )
        m_vecShownIds.erase(it);
}

// 0x73A770
void CIFPartyMatch::RefreshMemberRows()
{
    IdVector::iterator itId = m_vecShownIds.begin();
    if ( !m_vecShownIds.empty() )
        itId += m_pScrollBar->m_nPos;
    SlotList::iterator itSlot = m_listSlots.begin();
    const SPartyRegEntry own = *PartyReg().GetEntry();
    // The own registration takes the first row.
    if ( own.dwRegId && itSlot != m_listSlots.end() )
    {
        (*itSlot)->SetEntry(&own, 1);
        ++itSlot;
    }
    if ( CPartyRegData* pPage = PartyReg().GetCurrentPageRegistrations() )
    {
        while ( itSlot != m_listSlots.end() && itId != m_vecShownIds.end() )
        {
            if ( own.dwRegId == *itId )
            {
                ++itId;
                continue;
            }
            (*itSlot)->SetEntry(pPage->FindEntry(*itId), 0);
            ++itId;
            ++itSlot;
        }
    }
    for ( ; itSlot != m_listSlots.end(); ++itSlot )
    {
        if ( (*itSlot)->m_bValid )
            (*itSlot)->SetEntry(NULL, 0);
    }
}

// 0x73A980
void CIFPartyMatch::UpdatePartySlot(DWORD dwRegId)
{
    char bOwn = 0;
    SPartyRegEntry* pEntry = NULL;
    if ( PartyReg().GetEntry()->dwRegId == dwRegId )
    {
        pEntry = PartyReg().GetEntry();
        bOwn = 1;
    }
    else
    {
        CPartyRegData* pPage = PartyReg().GetCurrentPageRegistrations();
        if ( !pPage )
            return;
        pEntry = pPage->FindEntry(dwRegId);
        if ( !pEntry )
            return;
    }
    for ( SlotList::iterator it = m_listSlots.begin(); it != m_listSlots.end() && (*it)->m_bValid; ++it )
    {
        if ( pEntry->dwRegId == (*it)->GetRegId() )
        {
            (*it)->SetEntry(pEntry, bOwn);
            return;
        }
    }
}

// 0x73AA40
void CIFPartyMatch::ClearPartyLists()
{
    m_vecShownIds.clear();
    m_vecAllIds.clear();
}

// 0x73AAB0 (control 70)
void CIFPartyMatch::OnSelectRow()
{
    const int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( SlotList::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
    {
        CIFPartyMatchSlot* pSlot = *it;
        if ( pSlot->GetControlId() != nSenderId )
            continue;
        if ( m_pSelectedSlot )
            m_pSelectedSlot->SetSelected(0);
        m_pSelectedSlot = pSlot;
        if ( !pSlot->SetSelected(1) )
            m_pSelectedSlot = NULL;
    }
}

// 0x73AB40 (scroll bar 26)
void CIFPartyMatch::OnScroll(int /*wParam*/, int /*lParam*/)
{
    if ( m_pScrollBar && !m_listSlots.empty() )
        RefreshMemberRows();
}

// 0x73B4D0
void CIFPartyMatch::AppendPartyId(DWORD dwRegId)
{
    m_vecShownIds.push_back(dwRegId);
    m_vecAllIds.push_back(dwRegId);
}

// The scroll range of the shown list (shared by RefreshPartyList and FilterPartyList).
void CIFPartyMatch::UpdateScrollRange()
{
    const int nCount = (int)m_vecShownIds.size();
    if ( nCount > ROW_COUNT )
        m_pScrollBar->SetRange(0, nCount - ROW_COUNT, 1);
    else
        m_pScrollBar->SetRange(0, 0, 0);
}

// 0x73B5B0
void CIFPartyMatch::RefreshPartyList()
{
    ClearPartyLists();
    if ( CPartyRegData* pPage = PartyReg().GetCurrentPageRegistrations() )
    {
        const SPartyRegEntry own = *PartyReg().GetEntry();
        CPartyRegData::EntryMap* pEntries = pPage->GetEntries();
        for ( CPartyRegData::EntryMap::iterator it = pEntries->begin(); it != pEntries->end(); ++it )
        {
            if ( own.dwRegId != it->first )
                AppendPartyId(it->first);
        }
    }
    UpdateScrollRange();
    const BYTE byPageCount = PartyReg().m_byPageCount;
    m_pPageSpin->SetMaximum(byPageCount ? byPageCount - 1 : 0);
    RefreshMemberRows();
}

// 0x73B780
void CIFPartyMatch::FilterPartyList()
{
    CPartyRegData* pPage = PartyReg().GetCurrentPageRegistrations();
    if ( !pPage )
        return;
    CIFComboBox* pPurpose = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_PURPOSE, true));
    const int nPurposeAll = pPurpose->GetItemCount() - 1;
    const LWString strName = m_resource.FindValueByKey(CONTROL_NAME, true)->GetText();
    const int nPurpose = pPurpose->m_nSelection;
    // The original tests only the low byte of the minimum ("<= 1" -> 1).
    int nMinLevel = DEFAULT_MIN_LEVEL;
    if ( (BYTE)_wtol(m_resource.FindValueByKey(CONTROL_MIN_LEVEL, true)->GetText()) > 1 )
        nMinLevel = _wtol(m_resource.FindValueByKey(CONTROL_MIN_LEVEL, true)->GetText());
    int nMaxLevel = _wtol(m_resource.FindValueByKey(CONTROL_MAX_LEVEL, true)->GetText());
    if ( !nMaxLevel )
        nMaxLevel = DEFAULT_MAX_LEVEL;
    if ( nMinLevel > nMaxLevel )
        return;

    IdVector vecFound;
    for ( IdVector::iterator it = m_vecAllIds.begin(); it != m_vecAllIds.end(); ++it )
    {
        const SPartyRegEntry* pEntry = pPage->FindEntry(*it);
        if ( !strName.empty() && strName != pEntry->strTitle )
            continue;
        if ( nPurpose != nPurposeAll && nPurpose != pEntry->byPurpose )
            continue;
        // The wanted range overlaps the search range.
        const int nEntryMin = pEntry->byMinLevel;
        const int nEntryMax = pEntry->byMaxLevel;
        if ( (nMinLevel <= nEntryMin && nEntryMax <= nMaxLevel)
             || (nMaxLevel >= nEntryMin && nEntryMax >= nMaxLevel)
             || (nMinLevel >= nEntryMin && nEntryMax >= nMinLevel) )
            vecFound.push_back(*it);
    }
    m_vecShownIds.clear();
    if ( vecFound.empty() )
    {
        g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_NOTICE, Text(L"UIIT_MSG_PARTYMATCH_PSEARCH_NORESULT"));
        return;
    }
    m_vecShownIds.insert(m_vecShownIds.begin(), vecFound.begin(), vecFound.end());
    UpdateScrollRange();
}

// 0x73BB80 (control 55)
void CIFPartyMatch::OnSearchButton()
{
    if ( FindPartyProposalBox() )
        return;
    FilterPartyList();
    RefreshMemberRows();
}

// 0x73E050 (control 60)
void CIFPartyMatch::OnSortColumn()
{
    typedef bool (*Order)(DWORD, DWORD);
    struct SColumn { int nControl; Order pfnFirst; Order pfnSecond; };
    // The order used while m_bSortAscending is set / clear (the id column uses std::less / greater).
    static const SColumn s_aColumns[] =
    {
        { 61, ModeLess,    ModeGreater },
        { 62, RaceLess,    RaceGreater },
        { 63, MasterLess,  MasterGreater },
        { 65, PurposeLess, PurposeGreater },
        { 66, MembersLess, MembersGreater },
        { 67, LevelsLess,  LevelsGreater },
    };
    if ( FindPartyProposalBox() || m_vecShownIds.empty() )
        return;
    const DWORD dwSenderId = CGWnd::GetMessageSenderId();
    if ( dwSenderId == m_resource.FindValueByKey(CONTROL_HEADER, true)->GetWindowId() )
    {
        if ( m_bySortColumn != 1 )
        {
            m_bSortAscending = 0;
            m_bySortColumn = 1;
        }
        if ( m_bSortAscending )
            std::sort(m_vecShownIds.begin(), m_vecShownIds.end(), std::less<DWORD>());
        else
            std::sort(m_vecShownIds.begin(), m_vecShownIds.end(), std::greater<DWORD>());
        m_bSortAscending = m_bSortAscending == 0;
    }
    else
    {
        for ( int i = 0; i < (int)(sizeof(s_aColumns) / sizeof(s_aColumns[0])); ++i )
        {
            if ( dwSenderId != m_resource.FindValueByKey(s_aColumns[i].nControl, true)->GetWindowId() )
                continue;
            const BYTE byColumn = (BYTE)(i + 2);
            if ( m_bySortColumn != byColumn )
            {
                m_bSortAscending = 0;
                m_bySortColumn = byColumn;
            }
            std::sort(m_vecShownIds.begin(), m_vecShownIds.end(),
                      m_bSortAscending ? s_aColumns[i].pfnFirst : s_aColumns[i].pfnSecond);
            m_bSortAscending = m_bSortAscending == 0;
            break;
        }
    }
    if ( m_pSelectedSlot )
    {
        m_pSelectedSlot->SetSelected(0);
        m_pSelectedSlot = NULL;
    }
    RefreshMemberRows();
}
