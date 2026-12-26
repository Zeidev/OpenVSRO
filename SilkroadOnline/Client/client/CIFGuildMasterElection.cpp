#include "CIFGuildMasterElection.h"
#include "CIFGuildMasterElectionSlot.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CIFScrollManager.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIF_NPCWindow.h"                      // GetNpcUniqueId
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CCharacterDependentData.h"            // g_charDependentData (votes, guild members)
#include "SGuildVote.h"
#include "SGuildMember.h"
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEB2C8 (registered at 0xD6E960): "CIFGuildMasterElection", sizeof 0x7D8, base CIFFrame.
SGWndRuntimeClass g_CIFGuildMasterElectionRuntimeClass("CIFGuildMasterElection", CIFGuildMasterElection::CreateObject, CIFGuildMasterElection::DestroyObject,
                                   &g_CIFFrameRuntimeClass, sizeof(CIFGuildMasterElection), 0);

// 0xDAFD08: the CIFGuildMasterElection message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFGuildMasterElection, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFGuildMasterElection::OnVote)                   // 0x708310
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFGuildMasterElection::OnCancel)                 // 0x708370
    MSGMAP_ENTRY(0x1, 0x0, 301, 301, MSGSIG_V, CIFGuildMasterElection::UpdateSelectionIndex)   // 0x709600
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifguildmasterelection.txt";
    const int   HEADER_LEFT         = 10;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   TITLE_TOP           = 12;
    const int   TITLE_HEIGHT        = 12;
    const int   DRAG_AREA_HEIGHT    = 34;
    const int   ROW_WIDTH           = 221;
    const int   ROW_HEIGHT          = 24;
    const int   LIST_ROW_HEIGHT     = 23;
    const int   LIST_VISIBLE_ROWS   = 7;
    const int   BUTTON_MASK_SLOT    = 5;
    const DWORD MS_PER_MINUTE       = 60000;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The title / drag area setup of OnCreate.
    void SetupHeaderControl(CIFWnd* pWnd)
    {
        const RECT rcNoMargins = { 0, 0, 0, 0 };
        pWnd->SetClientMargins(&rcNoMargins);
        pWnd->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pWnd->SetLayoutValue1(1);
        pWnd->SetLayoutValue2(0);
    }
}

// 0x708860
CIFGuildMasterElection::CIFGuildMasterElection()   // : CIFFrame() (0x8151E0)
{
    m_pTimeText      = NULL;
    m_pTitle         = NULL;
    m_pDragArea      = NULL;
    m_dwVoteId       = 0;
    m_nSelectedIndex = NO_SELECTION;
}

// 0x708730: ~CIFFrame (0x815210).
CIFGuildMasterElection::~CIFGuildMasterElection()
{
}

// 0x7088F0
CIFGuildMasterElection* CIFGuildMasterElection::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildMasterElection));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildMasterElection();
}

// 0x708210
void CIFGuildMasterElection::DestroyObject(CIFGuildMasterElection* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildMasterElection();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x708770)
void* CIFGuildMasterElection::GetClassMetadataAddress()
{
    return &g_CIFGuildMasterElectionRuntimeClass;
}

// slot 1 (0x708790): the dword at record+0x0C.
INT_PTR CIFGuildMasterElection::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildMasterElectionRuntimeClass.pParent;
}

// slot 3 (0x708240)
void* CIFGuildMasterElection::GetSharedDispatchMetadata()
{
    return &g_CIFGuildMasterElectionMessageMap;
}

// slot 10 (0x708D50)
char CIFGuildMasterElection::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("ListWnd"), this);

    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    SetupHeaderControl(m_pTitle);
    m_pTitle->SetText(Text(L"UIIT_CTL_MRELEASE_PROGRESSWINDOW"));
    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    SetupHeaderControl(m_pDragArea);

    m_resource.FindValueByKey(CONTROL_VOTE, true)->FontTexture().AddMaskSlot(BUTTON_MASK_SLOT, 1);
    m_resource.FindValueByKey(CONTROL_CANCEL, true)->FontTexture().AddMaskSlot(BUTTON_MASK_SLOT, 1);
    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    m_pList->SetRowHeight(LIST_ROW_HEIGHT);
    m_pList->SetVisibleItemCount(LIST_VISIBLE_ROWS);
    m_pList->SetTopOffset(0);
    m_pList->ConfigureMargins(0, 0);
    m_pVoteButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_VOTE, true));
    m_pVoteButton->SetEnabled(false);
    m_nSelectedIndex = NO_SELECTION;
    m_pTimeText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_TIME, true));
    return 1;
}

// slot 21 (0x7082D0)
int CIFGuildMasterElection::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutControls();
    return 0;   // the original returns LayoutControls' residue
}

// slot 43 (0x7082F0)
char CIFGuildMasterElection::CloseWindow()
{
    g_pCGInterface->ToggleGuildMasterElectionWnd(0, 0, -1);
    return 1;
}

// 0x708250
void CIFGuildMasterElection::LayoutControls()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int cxHeader = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(cxHeader, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    m_pDragArea->SetExtentAlias(cxHeader, DRAG_AREA_HEIGHT);
}

// 0x708310 (control 11)
void CIFGuildMasterElection::OnVote()
{
    if ( m_nSelectedIndex < 0 )
        return;
    CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
    g_InterfaceNetSender.SendRequest7107(pNpcWindow->GetNpcUniqueId(), m_dwVoteId, (BYTE)m_nSelectedIndex);
    CloseWindow();
}

// 0x708370 (control 12)
void CIFGuildMasterElection::OnCancel()
{
    CloseWindow();
}

// 0x708540
void CIFGuildMasterElection::SetRemainingTime(DWORD dwRemainingMs)
{
    m_pTimeText->SetTextFormatted(L"%d%s", dwRemainingMs / MS_PER_MINUTE, Text(L"PARAM_MINUTE"));   // 0xDA2AA4 / 0xD824E8
}

// 0x708960
CIFGuildMasterElectionSlot* CIFGuildMasterElection::CreateCandidateSlot(DWORD dwCandidateId, LWString strName,
                                                                        BYTE byVotes)
{
    const RECT rcRow = { 0, 0, ROW_WIDTH, ROW_HEIGHT };   // x, y, cx, cy
    CIFGuildMasterElectionSlot* pSlot = static_cast<CIFGuildMasterElectionSlot*>(
        CGWnd::CreateWnd(m_pList, &g_CIFGuildMasterElectionSlotRuntimeClass, &rcRow, CONTROL_CANDIDATE, 0));
    pSlot->SetCandidateData(dwCandidateId, strName, byVotes);
    return pSlot;
}

// 0x709340
void CIFGuildMasterElection::ResetListAndFill(DWORD dwVoteId, DWORD dwRemainingMs)
{
    if ( !m_listSlots.empty() )
    {
        for ( LList<CIFGuildMasterElectionSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
            CGWnd::DestroyWnd(*it);
        m_listSlots.clear();
        m_pList->ClearItemList();
    }
    m_dwVoteId = dwVoteId;

    SGuildVote* pVote = g_charDependentData.FindVote(dwVoteId);
    for ( LList<SGuildVoteChoice>::Type::iterator it = pVote->listChoices.begin(); it != pVote->listChoices.end(); ++it )
    {
        SGuildMember* pCandidate = g_charDependentData.FindGuildMember(it->dwChoiceId);
        m_listSlots.push_back(CreateCandidateSlot(it->dwChoiceId, pCandidate->strName, it->byCount));
    }
    for ( LList<CIFGuildMasterElectionSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_pList->InsertItem(*it, 1, 0);
    SetRemainingTime(dwRemainingMs);
}

// 0x709590
void CIFGuildMasterElection::RefreshListItems()
{
    for ( LList<CIFGuildMasterElectionSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
    {
        CIFGuildMasterElectionSlot* pSlot = *it;
        SGuildVote* pVote = g_charDependentData.FindVote(m_dwVoteId);
        pSlot->SetVoteCount(pVote->GetVoteCount(pSlot->m_dwCandidateId));
    }
}

// 0x709600 (control 301)
void CIFGuildMasterElection::UpdateSelectionIndex()
{
    const int nSenderId = CGWnd::GetMessageSenderId();
    int nIndex = 0;
    for ( LList<CIFGuildMasterElectionSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end();
          ++it, ++nIndex )
    {
        CIFGuildMasterElectionSlot* pSlot = *it;
        if ( (int)pSlot->GetWindowId() == nSenderId )
            m_nSelectedIndex = pSlot->IsChecked() ? nIndex : NO_SELECTION;
        else if ( pSlot->IsChecked() )
            pSlot->SetChecked(0);
    }
    if ( m_nSelectedIndex < 0 )
    {
        if ( m_pVoteButton->IsEnabled() )
            m_pVoteButton->SetEnabled(false);
    }
    else if ( !m_pVoteButton->IsEnabled() )
    {
        m_pVoteButton->SetEnabled(true);
    }
}
