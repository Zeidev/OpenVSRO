#include "CIFMentorMatch.h"
#include "CIFMentorMatchSlot.h"
#include "CIFPartyJoinProgress.h"
#include "CIFButton.h"
#include "CIFComboBox.h"
#include "CIFSpinButtonCtrl.h"
#include "CIFVerticalScroll.h"
#include "CIFMessageBox.h"
#include "CIFChatViewer.h"
#include "CMessageBoxManager.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData
#include "CMentorRegDataMgr.h"
#include "STrainingCampInfo.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "StringConvert.h"                      // WideToLString
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // _snprintf_s
#include <string.h>                             // strcmp
#include <algorithm>                            // std::sort, std::find
#include <functional>                           // std::less, std::greater
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBF24 (registered at 0xD70E50): "CIFMentorMatch", sizeof 0x800, base CIFMainFrame.
SGWndRuntimeClass g_CIFMentorMatchRuntimeClass("CIFMentorMatch", CIFMentorMatch::CreateObject,
                                               CIFMentorMatch::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                               sizeof(CIFMentorMatch), 0);

// 0xDB8450: the CIFMentorMatch message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFMentorMatch, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CIFMentorMatch::OnRefreshButton)                     // 0x769F70
    MSGMAP_ENTRY(0x1, 0x0, 55, 55, MSGSIG_V, CIFMentorMatch::OnSearchButton)                      // 0x771990
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFMentorMatch::OnJoinButton)                        // 0x770690
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CIFMentorMatch::OnWhisperButton)                     // 0x76F6D0
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CIFMentorMatch::OnRegisterButton)                    // 0x7693D0
    MSGMAP_ENTRY(0x1, 0x0, 19, 19, MSGSIG_V, CIFMentorMatch::OnEditButton)                        // 0x769470
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFMentorMatch::OnDeleteButton)                      // 0x769510
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CIFMentorMatch::OnSortColumn)                        // 0x7727C0
    MSGMAP_ENTRY(0x1, 0x0, 70, 70, MSGSIG_V, CIFMentorMatch::OnSelectRow)                         // 0x770E40
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFMentorMatch::OnMessageBoxResult)   // 0x76FCC0
    MSGMAP_ENTRY(0x2, 0x1, 26, 26, MSGSIG_V_MESSAGE_HWND, CIFMentorMatch::OnScroll)               // 0x770F90
    MSGMAP_ENTRY(0x1, 0x0, 25, 25, MSGSIG_V, CIFMentorMatch::OnPageControlClicked)                // 0x7699A0
END_MSGMAP()

// 0x00EEBF20
BYTE CIFMentorMatch::s_byPullDeleteKind = 0;

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const char* const s_szLayout      = "resinfo\\ifmentormatch.txt";
    // The "state" parameter of the registration box: the address of the literal (the original stores
    // the pointer in the DWORD parameter and compares the text it points to).
    const char* const s_szStateRegister = "register";
    const char* const s_szStateModify   = "modify";
    const int   MESSAGE_TYPE_ERROR    = 0;          // CGInterface::ShowSystemMessageByType
    const int   MESSAGE_TYPE_NOTICE   = 4;
    const int   ALIGN_RIGHT           = 2;          // CTextBoard::SetLayoutValue1
    const int   HONOR_LEVELS          = 5;
    const int   HONOR_ROWS            = 6;
    const int   KIND_ROWS             = 3;
    const int   MASTER_MIN_LEVEL      = 60;         // a camp master; below it a character may join
    const DWORD REFRESH_DELAY         = 2000;
    const int   RESULT_OK             = 1;
    const int   REGISTER_BOX_WIDTH    = 360;
    const int   REGISTER_BOX_HEIGHT   = 215;
    const BYTE  GRADE_GUARDIAN        = 1;          // CCharacterDependentData::IsCategoryFull
    const BYTE  GRADE_STUDENT         = 2;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    CMentorRegDataMgr& MentorReg()
    {
        return g_charDependentData.m_mentorReg;   // 0xEEECB4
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

    // --- the sort orders of the columns (0x769550 .. 0x7698D0, 0x7715F0 / 0x7717C0): the registrations
    // of the current page by id; a missing first one sorts first. ---
    bool FindPair(DWORD dwLeft, DWORD dwRight, SMentorRegEntry*& pLeft, SMentorRegEntry*& pRight)
    {
        CMentorRegData* pPage = MentorReg().GetCurrentPageRegistrations();
        if ( !pPage )
            return false;
        pLeft = pPage->FindEntry(dwLeft);
        pRight = pPage->FindEntry(dwRight);
        return true;
    }

    // The member column text (the original compares it through a std::set; it counts the students
    // only, unlike the row, which shows all the members).
    LString MemberText(const SMentorRegEntry* pEntry)
    {
        char szText[128];
        _snprintf_s(szText, sizeof(szText), _TRUNCATE, "%01d/%01d", pEntry->dwStudentCount, 8);
        return LString(szText);
    }

#define MENTOR_MATCH_ORDER(Name, Expression)                                      \
    bool Name(DWORD dwLeft, DWORD dwRight)                                        \
    {                                                                             \
        SMentorRegEntry* pLeft = NULL;                                            \
        SMentorRegEntry* pRight = NULL;                                           \
        if ( !FindPair(dwLeft, dwRight, pLeft, pRight) )                          \
            return false;                                                         \
        if ( !pLeft )                                                             \
            return true;                                                          \
        if ( !pRight )                                                            \
            return false;                                                         \
        return (Expression);                                                      \
    }

    // 0x769550 / 0x7695B0: the highest level.
    MENTOR_MATCH_ORDER(LevelLess, pLeft->byMaxLevel < pRight->byMaxLevel)
    MENTOR_MATCH_ORDER(LevelGreater, pLeft->byMaxLevel > pRight->byMaxLevel)
    // 0x769610 / 0x769670: the race.
    MENTOR_MATCH_ORDER(RaceLess, pLeft->byCountry < pRight->byCountry)
    MENTOR_MATCH_ORDER(RaceGreater, pLeft->byCountry > pRight->byCountry)
    // 0x7696D0 / 0x769740: the master's name (the original's second order is ascending as well).
    MENTOR_MATCH_ORDER(MasterLess, WStringLessNoCase(&pLeft->strName, &pRight->strName) != 0)
    MENTOR_MATCH_ORDER(MasterGreater, WStringLessNoCase(&pRight->strName, &pLeft->strName) != 0)
    // 0x7697B0 / 0x769810: the value +0x14.
    MENTOR_MATCH_ORDER(Value14Less, pLeft->dwValue14 < pRight->dwValue14)
    MENTOR_MATCH_ORDER(Value14Greater, pLeft->dwValue14 > pRight->dwValue14)
    // 0x7715F0 / 0x7717C0: the member text (the smaller of the two texts, equal ones included).
    MENTOR_MATCH_ORDER(MembersLess, !(MemberText(pRight) < MemberText(pLeft)))
    MENTOR_MATCH_ORDER(MembersGreater, !(MemberText(pLeft) < MemberText(pRight)))
    // 0x769870 / 0x7698D0: the honor level.
    MENTOR_MATCH_ORDER(HonorLess, pLeft->byHonorLevel < pRight->byHonorLevel)
    MENTOR_MATCH_ORDER(HonorGreater, pLeft->byHonorLevel > pRight->byHonorLevel)

#undef MENTOR_MATCH_ORDER
}

// 0x770850
CIFMentorMatch::CIFMentorMatch()   // : CIFMainFrame() (0x816F20)
    : m_pRegisterBox(NULL)
    , m_pScrollBar(NULL)
    , m_pPageSpin(NULL)
    , m_pSelectedSlot(NULL)
    , m_dwReserved7FC(0)
{
    // The original leaves the sort state unset; it starts at 0 here (a first click sets both anyway,
    // unless the garbage column equals the clicked one).
    m_bSortAscending = 0;
    m_bySortColumn = 0;
}

// 0x76E5E0 (scalar deleting 0x76F180, CTextBoard thunk 0x76E6A0): the row list and the two id vectors
// (compiler-emitted member destruction), then ~CIFMainFrame (0x816F60).
CIFMentorMatch::~CIFMentorMatch()
{
}

// 0x770FF0
CIFMentorMatch* CIFMentorMatch::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMentorMatch));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMentorMatch();
}

// 0x7692E0
void CIFMentorMatch::DestroyObject(CIFMentorMatch* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMentorMatch();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x76E690)
void* CIFMentorMatch::GetClassMetadataAddress()
{
    return &g_CIFMentorMatchRuntimeClass;
}

// slot 1 (0x76E6B0): the dword at record+0x0C (0xEEBF30).
INT_PTR CIFMentorMatch::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMentorMatchRuntimeClass.pParent;
}

// slot 3 (0x769360)
void* CIFMentorMatch::GetSharedDispatchMetadata()
{
    return &g_CIFMentorMatchMessageMap;
}

// slot 4 (0x769370)
int CIFMentorMatch::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( nId >= CONTROL_ROW && nId <= CONTROL_ROW_LAST )
        return CONTROL_ROW;
    if ( nId >= CONTROL_HEADER && nId <= CONTROL_HEADER_LAST )
        return CONTROL_HEADER;
    return -1;
}

// slot 5 (0x770F40)
void CIFMentorMatch::OnTimer(DWORD dwTimerId)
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

// slot 10 (0x770910)
char CIFMentorMatch::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("SearchInfo"), this);
    m_resource.CreateControlsFromLayout(LString("SlotListButton"), this);
    m_resource.CreateControlsFromLayout(LString("SlotList"), this);

    m_pScrollBar = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScrollBar->SetRange(0, 0, 0);
    m_pScrollBar->SetPos(0);
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_listSlots.push_back(static_cast<CIFMentorMatchSlot*>(m_resource.FindValueByKey(CONTROL_ROW + i, true)));

    // The honor level combo: 1 .. 5 and "all"; the recruit kind combo: student, guardian and "all".
    CIFComboBox* pHonor = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_HONOR_LEVEL, true));
    CIFComboBox* pKind = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_RECRUIT_KIND, true));
    pHonor->SetMaxVisibleItems(HONOR_ROWS);
    pHonor->SetLayoutValue1(ALIGN_RIGHT);
    pKind->SetLayoutValue1(ALIGN_RIGHT);
    for ( int nLevel = 1; nLevel <= HONOR_LEVELS; ++nLevel )
        pHonor->AppendItem(FormatToStaticWString(L"%d", nLevel));
    pHonor->AppendItem(Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_OBJECTALL"));
    pHonor->SetCurrentSelection(HONOR_LEVELS);
    pKind->SetMaxVisibleItems(KIND_ROWS);
    pKind->AppendItem(Text(L"UIIT_STT_TC_STUDENT"));
    pKind->AppendItem(Text(L"UIIT_STT_TC_ASSISTANT_GUARDIAN"));
    pKind->AppendItem(Text(L"UIIT_CTL_PARTYMATCH_PSEARCH_OBJECTALL"));
    pKind->SetCurrentSelection(KIND_ROWS - 1);

    m_pPageSpin = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_PAGE, true));
    RequestListPage(0);
    RefreshButtonStates();
    return 1;
}

// slot 36 (0x769950)
int CIFMentorMatch::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < m_pScrollBar->m_nMax )
        m_pScrollBar->ScrollBy(0);
    return 1;
}

// slot 43 (0x769F40)
char CIFMentorMatch::CloseWindow()
{
    if ( !IsJoinProgressOpen() )
    {
        CIFWnd::CloseWindow();
        g_pCGInterface->ToggleMentorMatchWnd(0);
    }
    return 0;
}

// 0x769530
bool CIFMentorMatch::IsJoinProgressOpen()
{
    return m_resource.FindValueByKey(CONTROL_JOIN_PROGRESS, true) != NULL;
}

// 0x769930
char CIFMentorMatch::RequestListPage(BYTE byPage)
{
    MentorReg().SetEntry(NULL);
    g_InterfaceNetSender.SendMentorMatchListRequest(byPage);
    return 1;
}

// 0x769F70 (control 56)
void CIFMentorMatch::OnRefreshButton()
{
    if ( FindPartyProposalBox() )
        return;
    RequestListPage((BYTE)m_pPageSpin->GetValue());
    EnableButton(m_resource.FindValueByKey(CONTROL_REFRESH, true), false);
    AddTimer(TIMER_REFRESH, REFRESH_DELAY);
}

// 0x771990 (control 55)
void CIFMentorMatch::OnSearchButton()
{
    FilterMatchList();
    RefreshMemberRows();
}

// 0x770690 (control 15)
void CIFMentorMatch::OnJoinButton()
{
    if ( FindPartyProposalBox() || !m_pSelectedSlot || !m_pSelectedSlot->m_bValid )
        return;
    const DWORD dwRegId = m_pSelectedSlot->GetRegId();
    CMentorRegData* pPage = MentorReg().GetCurrentPageRegistrations();
    if ( !pPage || !pPage->FindEntry(dwRegId) )
        return;
    g_InterfaceNetSender.SendMentorMatchJoinRequest(dwRegId);
    ShowJoinProgress(1, LString(""), LString(""));
}

// 0x76F6D0 (control 16)
void CIFMentorMatch::OnWhisperButton()
{
    if ( !m_pSelectedSlot || !m_pSelectedSlot->m_bValid )
        return;
    const DWORD dwRegId = m_pSelectedSlot->GetRegId();
    CMentorRegData* pPage = MentorReg().GetCurrentPageRegistrations();
    if ( !pPage )
        return;
    const SMentorRegEntry own = *MentorReg().GetEntry();
    if ( own.dwRegId == dwRegId )
        return;
    SMentorRegEntry* pEntry = pPage->FindEntry(dwRegId);
    if ( !pEntry )
        return;
    CIFChatViewer* pChat = static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer());
    pChat->SetWhisperPrefix(&pEntry->strName);      // inlined 0x777D10
    pChat->FocusInput();                            // 0x7A9A70
}

// 0x7693D0 / 0x769470: the registration box (control 100, message box layout 8) centred, its "state"
// parameter set, shown.
void CIFMentorMatch::ShowRegisterBox(const char* pszState)
{
    POINT pos;
    GetPosition(&pos);
    const RECT rc = { pos.x, pos.y, REGISTER_BOX_WIDTH, REGISTER_BOX_HEIGHT };   // {x, y, cx, cy}
    m_pRegisterBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rc, CONTROL_REGISTER_BOX, 0));
    m_pRegisterBox->SwitchBoxType(CIFMessageBox::LAYOUT_MENTOR);
    g_pCGInterface->CenterWndOnScreen(m_pRegisterBox, 0);
    m_pRegisterBox->SetParam("state", (DWORD_PTR)pszState);
    m_pRegisterBox->SetVisible(1);
}

// 0x7693D0 (control 18)
void CIFMentorMatch::OnRegisterButton()
{
    ShowRegisterBox(s_szStateRegister);
}

// 0x769470 (control 19)
void CIFMentorMatch::OnEditButton()
{
    ShowRegisterBox(s_szStateModify);
}

// 0x769510 (control 20)
void CIFMentorMatch::OnDeleteButton()
{
    g_InterfaceNetSender.SendMentorMatchDelete(MentorReg().GetEntry()->dwRegId);
}

// 0x76F430
void CIFMentorMatch::RefreshButtonStates()
{
    const SMentorRegEntry own = *MentorReg().GetEntry();
    CICPlayer* pPlayer = g_pLocalPlayer;

    // Join: no registration, below the master level, camps listed.
    EnableButton(m_resource.FindValueByKey(CONTROL_JOIN, true),
                 !own.dwRegId && pPlayer->m_byLevel < MASTER_MIN_LEVEL && !m_vecShownIds.empty());
    EnableButton(m_resource.FindValueByKey(CONTROL_WHISPER, true), !m_vecShownIds.empty());

    // Register: no registration, the master of a camp with room for a guardian or a student.
    bool bCanRegister = false;
    STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();
    if ( !own.dwRegId && pCamp->byValue20 && pPlayer->m_byLevel >= MASTER_MIN_LEVEL
         && pCamp->strName == pPlayer->GetCharName() )                                // inlined 0x989D20
        bCanRegister = !g_charDependentData.IsCategoryFull(GRADE_GUARDIAN)
                       || !g_charDependentData.IsCategoryFull(GRADE_STUDENT);
    EnableButton(m_resource.FindValueByKey(CONTROL_REGISTER, true), bCanRegister);

    // Edit / delete: the own registration.
    const bool bOwn = own.dwRegId && own.strName == pPlayer->GetCharName();
    EnableButton(m_resource.FindValueByKey(CONTROL_EDIT, true), bOwn);
    EnableButton(m_resource.FindValueByKey(CONTROL_DELETE, true), bOwn);
    EnableButton(m_resource.FindValueByKey(CONTROL_SEARCH, true), true);
    AddTimer(TIMER_REFRESH, REFRESH_DELAY);
}

// 0x76F7B0
void CIFMentorMatch::DeleteRegistrationIfCampFull()
{
    const SMentorRegEntry own = *MentorReg().GetEntry();
    STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();
    if ( !pCamp )
        return;
    const bool bMaster = pCamp->byValue20 && own.strName == g_pLocalPlayer->GetCharName();   // 0x4E9530
    if ( !bMaster || !own.dwRegId )
        return;
    if ( g_charDependentData.IsCategoryFull(GRADE_GUARDIAN) && own.byRecruitKind == SMentorRegEntry::RECRUIT_GUARDIAN )
    {
        s_byPullDeleteKind = 1;
        g_InterfaceNetSender.SendMentorMatchDelete(own.dwRegId);
    }
    else if ( g_charDependentData.IsCategoryFull(GRADE_STUDENT) && own.byRecruitKind == SMentorRegEntry::RECRUIT_STUDENT )
    {
        s_byPullDeleteKind = 2;
        g_InterfaceNetSender.SendMentorMatchDelete(own.dwRegId);
    }
    else
    {
        s_byPullDeleteKind = 0;
    }
}

// 0x770050
void CIFMentorMatch::ShowJoinProgress(char bShow, LString /*strRequester*/, LString /*strMaster*/)
{
    const bool bWasOpen = IsJoinProgressOpen();
    bool bEnable;
    if ( bShow )
    {
        if ( !bWasOpen )
        {
            m_resource.CreateControlsFromLayout(LString("JoinProgress"), this);
            CIFWnd* pProgress = m_resource.FindValueByKey(CONTROL_JOIN_PROGRESS, true);
            g_pCGInterface->CenterWndOnScreen(pProgress, (INT_PTR)this);
            const LWString strEmpty;
            static_cast<CIFPartyJoinProgress*>(pProgress)->SetJoinState(CIFPartyJoinProgress::STATE_MENTOR_MATCH,
                                                                        &strEmpty, &strEmpty);
            pProgress->AddToTopLevelList();
        }
        EnableButton(m_resource.FindValueByKey(CONTROL_REGISTER, true), false);
        EnableButton(m_resource.FindValueByKey(CONTROL_JOIN, true), false);
        EnableButton(m_resource.FindValueByKey(CONTROL_SEARCH, true), false);
        bEnable = false;
    }
    else
    {
        if ( bWasOpen )
            m_resource.DestroyControlsFromLayout(LString("JoinProgress"));
        EnableButton(m_resource.FindValueByKey(CONTROL_JOIN, true), true);
        EnableButton(m_resource.FindValueByKey(CONTROL_SEARCH, true), true);
        bEnable = true;
    }
    EnableButton(m_resource.FindValueByKey(CONTROL_REFRESH, true), bEnable);
}

// 0x770BC0
void CIFMentorMatch::RefreshMemberRows()
{
    IdVector::iterator itId = m_vecShownIds.begin();
    if ( !m_vecShownIds.empty() )
        itId += m_pScrollBar->m_nPos;
    SlotList::iterator itSlot = m_listSlots.begin();
    const SMentorRegEntry own = *MentorReg().GetEntry();
    // The own registration takes the first row.
    if ( own.dwRegId && itSlot != m_listSlots.end() )
    {
        (*itSlot)->SetEntry(&own, 1);
        ++itSlot;
    }
    if ( CMentorRegData* pPage = MentorReg().GetCurrentPageRegistrations() )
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

// 0x770DD0
void CIFMentorMatch::ClearMatchLists()
{
    m_vecShownIds.clear();
    m_vecAllIds.clear();
}

// 0x770E40 (control 70)
void CIFMentorMatch::OnSelectRow()
{
    const int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( SlotList::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
    {
        CIFMentorMatchSlot* pSlot = *it;
        if ( pSlot->GetControlId() != nSenderId )
            continue;
        if ( m_pSelectedSlot )
            m_pSelectedSlot->SetSelected(0);
        m_pSelectedSlot = pSlot;
        if ( !pSlot->SetSelected(1) )
            m_pSelectedSlot = NULL;
    }
}

// 0x770ED0
void CIFMentorMatch::RemoveMatchId(DWORD dwRegId)
{
    IdVector::iterator it = std::find(m_vecShownIds.begin(), m_vecShownIds.end(), dwRegId);
    if ( it != m_vecShownIds.end() )
        m_vecShownIds.erase(it);
}

// 0x770F90 (scroll bar 26)
void CIFMentorMatch::OnScroll(int /*wParam*/, int /*lParam*/)
{
    if ( m_pScrollBar && !m_listSlots.empty() )
        RefreshMemberRows();
}

// 0x771060
void CIFMentorMatch::AppendMatchId(DWORD dwRegId)
{
    m_vecShownIds.push_back(dwRegId);
    m_vecAllIds.push_back(dwRegId);
}

// The scroll range of the shown list (shared by OnMatchListReceived and FilterMatchList).
void CIFMentorMatch::UpdateScrollRange()
{
    const int nCount = (int)m_vecShownIds.size();
    if ( nCount > ROW_COUNT )
        m_pScrollBar->SetRange(0, nCount - ROW_COUNT, 1);
    else
        m_pScrollBar->SetRange(0, 0, 0);
}

// 0x771090
void CIFMentorMatch::OnMatchListReceived()
{
    ClearMatchLists();
    if ( CMentorRegData* pPage = MentorReg().GetCurrentPageRegistrations() )
    {
        const SMentorRegEntry own = *MentorReg().GetEntry();
        CMentorRegData::EntryMap* pEntries = pPage->GetEntries();
        for ( CMentorRegData::EntryMap::iterator it = pEntries->begin(); it != pEntries->end(); ++it )
        {
            if ( own.dwRegId != it->first )
                AppendMatchId(it->first);
        }
    }
    UpdateScrollRange();
    const BYTE byPageCount = MentorReg().m_byPageCount;
    m_pPageSpin->SetMaximum(byPageCount ? byPageCount - 1 : 0);
    RefreshMemberRows();
}

// 0x771270
void CIFMentorMatch::FilterMatchList()
{
    CMentorRegData* pPage = MentorReg().GetCurrentPageRegistrations();
    if ( !pPage )
        return;
    CIFComboBox* pHonor = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_HONOR_LEVEL, true));
    CIFComboBox* pKind = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_RECRUIT_KIND, true));
    const int nHonorAll = pHonor->GetItemCount() - 1;
    const int nKindAll = pKind->GetItemCount() - 1;
    const LWString strName = m_resource.FindValueByKey(CONTROL_NAME, true)->GetText();
    const int nHonor = pHonor->GetSelection();
    const int nKind = pKind->GetSelection();

    IdVector vecFound;
    for ( IdVector::iterator it = m_vecAllIds.begin(); it != m_vecAllIds.end(); ++it )
    {
        const SMentorRegEntry* pEntry = pPage->FindEntry(*it);   // not checked for NULL (as original)
        if ( !strName.empty() && strName != pEntry->strName )
            continue;
        if ( nHonor != nHonorAll && nHonor + 1 != pEntry->byHonorLevel )
            continue;
        if ( nKind != nKindAll && nKind + 1 != pEntry->byRecruitKind )
            continue;
        vecFound.push_back(*it);
    }
    m_vecShownIds.clear();
    if ( vecFound.empty() )
    {
        g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_NOTICE, Text(L"UIIT_STT_TC_MACHING_REFERENCE_ERROR"));
        return;
    }
    m_vecShownIds.insert(m_vecShownIds.begin(), vecFound.begin(), vecFound.end());
    UpdateScrollRange();
}

// 0x7727C0 (control 60)
void CIFMentorMatch::OnSortColumn()
{
    typedef bool (*Order)(DWORD, DWORD);
    struct SColumn { int nControl; BYTE byColumn; Order pfnFirst; Order pfnSecond; };
    // The order used while m_bSortAscending is set / clear (the id column uses std::less / greater).
    // The honor column has a number of its own (the original reuses 2, the level column's).
    static const SColumn s_aColumns[] =
    {
        { 61, 2, LevelLess,   LevelGreater },
        { 62, 3, RaceLess,    RaceGreater },
        { 63, 4, MasterLess,  MasterGreater },
        { 65, 5, Value14Less, Value14Greater },
        { 66, 6, MembersLess, MembersGreater },
        { 67, 7, HonorLess,   HonorGreater },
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
            if ( m_bySortColumn != s_aColumns[i].byColumn )
            {
                m_bSortAscending = 0;
                m_bySortColumn = s_aColumns[i].byColumn;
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

// 0x76FCC0 (message 0x8077)
int CIFMentorMatch::OnMessageBoxResult(CIFMessageBox* pBox, int nResult)
{
    if ( pBox->m_byLayout != CIFMessageBox::LAYOUT_MENTOR )
        return 1;
    if ( nResult == RESULT_OK )
    {
        const LWString strText = pBox->GetInputText();
        const int nKind = pBox->GetSelectedRadio();
        SMentorRegPacket packet;
        packet.byRecruitKind = (BYTE)nKind;
        packet.strMessage = WideToLString(strText);                    // 0x4FC8E0
        packet.dwCampId = g_charDependentData.GetTrainingCamp()->dwCampId;
        const LString strState((const char*)pBox->GetParam("state"));
        const bool bRegister = strcmp(strState.c_str(), s_szStateRegister) == 0;
        if ( bRegister || strState == s_szStateModify )
        {
            if ( packet.strMessage.empty() )
            {
                // The box stays open for a text.
                g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_ERROR, Text(L"UIIT_STT_TC_MACHING_TITLE_ERROR"));
                return 0;
            }
            if ( nKind == SMentorRegEntry::RECRUIT_GUARDIAN && g_charDependentData.IsCategoryFull(GRADE_GUARDIAN) )
                g_pCGInterface->ShowNotificationIfNonEmpty(
                    g_TextStringManager.GetText(L"UIIT_MSG_TC_ERROR_SECOND_GUARDIAN_COUNT_OVER"));
            else if ( nKind == SMentorRegEntry::RECRUIT_STUDENT && g_charDependentData.IsCategoryFull(GRADE_STUDENT) )
                g_pCGInterface->ShowNotificationIfNonEmpty(
                    g_TextStringManager.GetText(L"UIIT_MSG_TC_ERROR_STUDENT_COUNT_OVER"));
            else if ( bRegister )
                g_InterfaceNetSender.SendMentorMatchRegister(&packet);
            else
            {
                packet.dwRegId = MentorReg().GetEntry()->dwRegId;
                g_InterfaceNetSender.SendMentorMatchUpdate(&packet);
            }
        }
    }
    if ( m_pRegisterBox )
    {
        CGWnd::ScheduleWindowDelete(m_pRegisterBox);
        m_pRegisterBox = NULL;
    }
    return 1;
}

// 0x7699A0
void CIFMentorMatch::OnPageControlClicked()
{
}
