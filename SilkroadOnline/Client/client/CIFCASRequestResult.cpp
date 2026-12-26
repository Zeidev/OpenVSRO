#include "CIFCASRequestResult.h"
#include "CIFCASResultSlot.h"
#include "CIFCASUserAnswer.h"
#include "CIFScrollManager.h"
#include "CIFMessageBox.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // MultiToWide / MultiToLWString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s

// --- runtime-class record ---
// 0x00EEC808 (registered at 0xD73880): "CIFCASRequestResult", sizeof 0x7F8, base CIFFrame.
SGWndRuntimeClass g_CIFCASRequestResultRuntimeClass("CIFCASRequestResult", CIFCASRequestResult::CreateObject,
                                                    CIFCASRequestResult::DestroyObject, &g_CIFFrameRuntimeClass,
                                                    sizeof(CIFCASRequestResult), 0);

// 0xDCE4EC: the CIFCASRequestResult message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFCASRequestResult, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 37, 37, MSGSIG_V, CIFCASRequestResult::ShowUserAnswer)                      // 0x7F3CD0
    MSGMAP_ENTRY(0x1, 0x0, 36, 36, MSGSIG_V, CIFCASRequestResult::OnDeleteRequest)                     // 0x7F2F60
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFCASRequestResult::OnSlotClicked)                     // 0x7F4EC0
    MSGMAP_ENTRY(0x1, 0x0, 21, 21, MSGSIG_V, CIFCASRequestResult::OnSortClicked)                       // 0x7F5BA0
    MSGMAP_ENTRY(0x1, 0x0, 22, 22, MSGSIG_V, CIFCASRequestResult::OnSortClicked)                       // 0x7F5BA0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFCASRequestResult::OnMessageBoxResult)   // 0x7F0EE0
END_MSGMAP()

namespace
{
    const char* const s_szBarDeselect = "interface\\guild\\gil_bar02_deselect.ddj";

    // CIFScrollManager::InsertItem modes.
    const int   LIST_APPEND         = 1;
    const int   LIST_APPEND_SORTED  = 2;
    const int   LIST_INSERT_AT      = 4;

    // The confirm box of a delete (SetParam "type").
    const DWORD BOX_DELETE_REQUEST  = 300;
    const BYTE  LISTBUTTONS_YES_NO  = 1;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The rows of a sort, by their key (equal keys kept in list order).
    typedef LMultiMap<LWString, CIFCASResultSlot*>::Type SortedSlots;
}

// 0x7F5520
CIFCASRequestResult::CIFCASRequestResult()   // : CIFFrame() (0x8151E0)
    : m_nSelectedRequestId(0)
    , m_bSortAscending(TRUE)
{
}

// 0x7F5370 (scalar deleting 0x7F5610): the containers (the rows are child windows), then ~CIFFrame
// (0x815210).
CIFCASRequestResult::~CIFCASRequestResult()
{
}

// 0x7F5BE0
CIFCASRequestResult* CIFCASRequestResult::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCASRequestResult));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCASRequestResult();
}

// 0x7F0E90
void CIFCASRequestResult::DestroyObject(CIFCASRequestResult* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCASRequestResult();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7F5480)
void* CIFCASRequestResult::GetClassMetadataAddress()
{
    return &g_CIFCASRequestResultRuntimeClass;
}

// slot 1 (0x7F54A0): the dword at record+0x0C (0xEEC814).
INT_PTR CIFCASRequestResult::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCASRequestResultRuntimeClass.pParent;
}

// slot 3 (0x7F0EC0)
void* CIFCASRequestResult::GetSharedDispatchMetadata()
{
    return &g_CIFCASRequestResultMessageMap;
}

// slot 4 (0x7F1630)
int CIFCASRequestResult::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( unsigned int i = 0; i <= m_listRequests.size(); ++i )
    {
        if ( nId == (int)i + CONTROL_FIRST_SLOT )
            return CONTROL_FIRST_SLOT;
    }
    return -1;
}

// slot 10 (0x7F0ED0)
char CIFCASRequestResult::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x7F2570
void CIFCASRequestResult::ShowDeleteConfirmation(DWORD /*dwUnused*/)
{
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(GetParent(), LWString(L""),
                                                             LWString(L"UIIT_STT_CAS_CUSTOMER_CENTER_HELP_REPLY"),
                                                             LISTBUTTONS_YES_NO, this);
    if ( !pBox || !m_nSelectedRequestId )
        return;
    pBox->SetMessageText(LWString(Text(L"UIIT_MSG_CAS_CUSTOMER_CENTER_HELPLIST_DELETE_1")), 0xFFFFFFFF, 1);
    pBox->SetMessageText(LWString(Text(L"UIIT_MSG_CAS_CUSTOMER_CENTER_HELPLIST_DELETE_2")), 0xFFFFFFFF, 1);
    pBox->SetParam("type", BOX_DELETE_REQUEST);
}

// 0x7F2F60
void CIFCASRequestResult::OnDeleteRequest()
{
    if ( m_nSelectedRequestId )
        ShowDeleteConfirmation(m_nSelectedRequestId);
}

// 0x7F3CD0
void CIFCASRequestResult::ShowUserAnswer()
{
    m_resource.CreateControlsFromLayout(LString("UserAnswer"), GetParent());
    CIFCASUserAnswer* pAnswer = static_cast<CIFCASUserAnswer*>(m_resource.FindValueByKey(CONTROL_USER_ANSWER, true));
    pAnswer->AddToTopLevelList();
    LWString strSubject;
    LWString strContents;
    for ( RequestList::iterator it = m_listRequests.begin(); it != m_listRequests.end(); ++it )
    {
        if ( m_nSelectedRequestId != (int)it->dwRequestId )
            continue;
        MultiToWide(it->szSubject, &strSubject);
        MultiToWide(it->szContents, &strContents);
        pAnswer->SetSubject(strSubject);
        pAnswer->SetContents(strContents);
        pAnswer->RefreshAnswerText();
        pAnswer->SetVisible(1);
        break;
    }
}

// 0x7F47A0
int CIFCASRequestResult::FindAvailableSlotId()
{
    int nPrev = 0;
    bool bAny = false;
    for ( SlotMap::iterator it = m_mapSlotsByControl.begin(); it != m_mapSlotsByControl.end(); ++it )
    {
        if ( (unsigned int)(it->first - nPrev) > 1 )
            return nPrev + 1;
        nPrev = it->first;
        bAny = true;
    }
    return bAny ? nPrev + 1 : 0;
}

// 0x7F4820
void CIFCASRequestResult::RemoveExcessEmptySlots()
{
    if ( m_pList->m_nItemCount <= VISIBLE_ROWS )   // inline 0x812520
        return;
    const int nRequestRows = (int)m_mapSlotsByRequest.size();
    if ( nRequestRows > VISIBLE_ROWS )
        return;
    const int nExcess = (int)m_listEmptySlots.size() + nRequestRows - VISIBLE_ROWS;
    for ( int i = 0; i < nExcess; ++i )
    {
        CIFCASResultSlot* pSlot = m_listEmptySlots.front();
        SlotMap::iterator itSlot = m_mapSlotsByControl.find(pSlot->GetControlId() - CONTROL_FIRST_SLOT);
        m_pList->RemoveItem(pSlot);
        CGWnd::ScheduleWindowDelete(pSlot);
        m_mapSlotsByControl.erase(itSlot);
        m_listEmptySlots.pop_front();
    }
}

// 0x7F4990
void CIFCASRequestResult::SelectRequest(int nRequestId)
{
    if ( nRequestId == m_nSelectedRequestId )
        return;
    for ( SlotMap::iterator it = m_mapSlotsByRequest.begin(); it != m_mapSlotsByRequest.end(); ++it )
    {
        if ( m_nSelectedRequestId == it->first )
            it->second->SetSelected(false);
        if ( nRequestId == it->first )
            it->second->SetSelected(true);
    }
    m_nSelectedRequestId = nRequestId;
}

// 0x7F4AF0
void CIFCASRequestResult::FillEmptySlots()
{
    const int nListed = m_pList->m_nItemCount;
    if ( nListed >= VISIBLE_ROWS )
        return;
    for ( int i = VISIBLE_ROWS - nListed; i > 0; --i )
    {
        const int nRow = FindAvailableSlotId();
        RECT rc = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
        CIFCASResultSlot* pSlot = static_cast<CIFCASResultSlot*>(
            CGWnd::CreateWnd(m_pList, &g_CIFCASResultSlotRuntimeClass, &rc, nRow + CONTROL_FIRST_SLOT, 0));
        pSlot->SetPrimaryTextureName(LString(s_szBarDeselect), 0, 0);
        m_pList->InsertItem(pSlot, LIST_APPEND, 0);
        // Keyed by its row number (the original keys every filler row 0).
        m_mapSlotsByControl.insert(SlotMap::value_type(nRow, pSlot));
        m_listEmptySlots.push_back(pSlot);
    }
}

// 0x7F4C10
void CIFCASRequestResult::AddRequestSlot(DWORD dwRequestId, const SCASRequest* pRequest)
{
    const LWString strText = MultiToLWString(pRequest->szContents);
    wchar_t szDate[256];
    swprintf_s(szDate, 256, L"%04d-%02d-%02d %02d:%02d:%02d", pRequest->nYear, pRequest->wMonth, pRequest->wDay,
               pRequest->wHour, pRequest->wMinute, pRequest->wSecond);
    const LWString strDate(szDate);

    const int nRow = FindAvailableSlotId();
    RECT rc = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
    CIFCASResultSlot* pSlot = static_cast<CIFCASResultSlot*>(
        CGWnd::CreateWnd(this, &g_CIFCASResultSlotRuntimeClass, &rc, nRow + CONTROL_FIRST_SLOT, 0));
    pSlot->SetPrimaryTextureName(LString(s_szBarDeselect), 0, 0);
    const int nRequestRows = (int)m_mapSlotsByRequest.size();
    if ( nRequestRows >= VISIBLE_ROWS )
        m_pList->InsertItem(pSlot, LIST_APPEND, 0);
    else
        m_pList->InsertItem(pSlot, LIST_INSERT_AT, nRequestRows);
    pSlot->SetRequestData(dwRequestId, strText, strDate);
    m_mapSlotsByControl.insert(SlotMap::value_type(nRow, pSlot));
    m_mapSlotsByRequest.insert(SlotMap::value_type((int)dwRequestId, pSlot));
    RemoveExcessEmptySlots();
}

// 0x7F4FF0
void CIFCASRequestResult::RefreshRequestList()
{
    m_pList->ClearItemList();
    for ( RequestList::iterator it = m_listRequests.begin(); it != m_listRequests.end(); ++it )
        AddRequestSlot(it->dwRequestId, &*it);
    FillEmptySlots();
    wchar_t szCount[256];
    swprintf_s(szCount, 256, L"%d", (int)m_listRequests.size());
    m_resource.FindValueByKey(CONTROL_COUNT, true)->SetText(szCount);
}

// 0x7F4EC0
void CIFCASRequestResult::OnSlotClicked()
{
    SlotMap::iterator it = m_mapSlotsByControl.find(CGWnd::GetMessageSenderControlId() - CONTROL_FIRST_SLOT);
    if ( it != m_mapSlotsByControl.end() )
        SelectRequest(it->second->m_dwRequestId);
}

// 0x7F5630
void CIFCASRequestResult::SortRequests(BYTE bySortKey)
{
    if ( bySortKey == m_bySortKey )
        m_bSortAscending = !m_bSortAscending;
    m_pList->ClearItemList();
    if ( !m_mapSlotsByRequest.empty() && bySortKey < SORT_KEY_COUNT )
    {
        SortedSlots sorted;
        for ( SlotMap::iterator it = m_mapSlotsByRequest.begin(); it != m_mapSlotsByRequest.end(); ++it )
        {
            CIFCASResultSlot* pSlot = it->second;
            const LWString strKey = bySortKey == SORT_BY_DATE ? pSlot->GetDate() : pSlot->GetRequestText();
            sorted.insert(SortedSlots::value_type(strKey, pSlot));
        }
        if ( m_bSortAscending )
        {
            for ( SortedSlots::iterator it = sorted.begin(); it != sorted.end(); ++it )
                m_pList->InsertItem(it->second, LIST_APPEND_SORTED, 0);
        }
        else
        {
            for ( SortedSlots::reverse_iterator it = sorted.rbegin(); it != sorted.rend(); ++it )
                m_pList->InsertItem(it->second, LIST_APPEND_SORTED, 0);
        }
    }
    m_bySortKey = bySortKey;
}

// 0x7F5BA0
void CIFCASRequestResult::OnSortClicked()
{
    const int nSender = CGWnd::GetMessageSenderId();
    for ( int i = 0; i < SORT_KEY_COUNT; ++i )
    {
        if ( nSender == (int)m_ppSortButtons[i]->GetWindowId() )
        {
            SortRequests((BYTE)i);
            FillEmptySlots();
            return;
        }
    }
}

// 0x7F0EE0
int CIFCASRequestResult::OnMessageBoxResult(int /*wParam*/, int /*lParam*/)
{
    return 1;
}
