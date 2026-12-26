#include "CIFQuest.h"
#include "CIFQuestSlot.h"
#include "CIFQuestSlotMain.h"
#include "CIFQuestSlotSub.h"
#include "CIFScrollManager.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CQuestManager.h"
#include "SQuest.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAE94 (registered at 0xD6D5A0): "CIFQuest", sizeof 0x39C, base CIFWnd.
SGWndRuntimeClass g_CIFQuestRuntimeClass("CIFQuest", CIFQuest::CreateObject, CIFQuest::DestroyObject,
                                         &g_CIFWndRuntimeClass, sizeof(CIFQuest), 0);

// 0xDA9B24: the CIFQuest message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFQuest, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFQuest::OnSlotClicked)   // 0x6E2B10
END_MSGMAP()

namespace
{
    // 0xDA9B8C (CP949): "CIFQuest: quest add request : %d".
    const char s_szAddQuestLog[] = "CIFQuest:\xC4\xF9\xBD\xBA\xC6\xAE \xC3\xDF\xB0\xA1 \xBF\xE4\xC3\xBB : %d";
}

// 0x6E4350
CIFQuest::CIFQuest()   // : CIFWnd() (0x654520)
    : m_pBuffer394(NULL),
      m_dwSelectedQuestId(0)
{
}

// 0x6E4140: the buffer +0x394 freed; the containers free themselves; ~CIFWnd (0x653720).
CIFQuest::~CIFQuest()
{
    if ( m_pBuffer394 )
    {
        free(m_pBuffer394);
        m_pBuffer394 = NULL;
    }
}

// 0x6E4480
CIFQuest* CIFQuest::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuest));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuest();
}

// 0x6DBDA0
void CIFQuest::DestroyObject(CIFQuest* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuest();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6E42A0)
void* CIFQuest::GetClassMetadataAddress()
{
    return &g_CIFQuestRuntimeClass;
}

// slot 1 (0x6E42C0): the dword at record+0x0C (0xEEAEA0).
INT_PTR CIFQuest::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuestRuntimeClass.pParent;
}

// slot 3 (0x6DBEB0)
void* CIFQuest::GetSharedDispatchMetadata()
{
    return &g_CIFQuestMessageMap;
}

// slot 4 (0x6DBEC0)
int CIFQuest::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( nId < ROW_ID_BASE || nId >= ROW_ID_END )
        return -1;
    return ROW_ID_BASE;
}

// slot 10 (0x6DF820)
char CIFQuest::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\ifquest.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    m_pList->SetRowHeight(ROW_HEIGHT);
    m_pList->SetVisibleItemCount(ROW_COUNT);
    m_pList->SetTopOffset(0);
    m_pList->ConfigureMargins(0, 0);
    m_dwSelectedQuestId = 0;
    return 1;
}

// slot 23 (0x6E12D0)
int CIFQuest::SetVisible(unsigned char bVisible)
{
    const int nResult = CIFWnd::SetVisible(bVisible);
    if ( bVisible )
    {
        for ( QuestSlotMap::iterator it = m_mapSlotsByQuest.begin(); it != m_mapSlotsByQuest.end(); ++it )
            it->second->UpdateDifficultyIcon();
    }
    return nResult;
}

// 0x6DBEF0
SQuest* CIFQuest::FindPlayerQuest(DWORD dwQuestId)
{
    return g_pLocalPlayer->GetQuestManager()->FindQuest(dwQuestId);
}

// 0x6E2440
void CIFQuest::ClearRows()
{
    m_dwSelectedQuestId = 0;
    if ( !m_mapSlotsByQuest.empty() )
    {
        for ( QuestSlotMap::iterator it = m_mapSlotsByQuest.begin(); it != m_mapSlotsByQuest.end(); ++it )
        {
            CIFQuestSlotMain* pSlot = it->second;
            RowMap::iterator itRow = m_mapRows.find(pSlot->GetControlId() - ROW_ID_BASE);
            pSlot->RemoveObjectiveSlots(&m_mapRows);
            m_pList->RemoveItem(pSlot);
            CGWnd::ScheduleWindowDelete(pSlot);
            m_mapRows.erase(itRow);
        }
        m_mapSlotsByQuest.clear();
    }
    if ( !m_listEmptyRows.empty() )
    {
        for ( LList<CIFWnd*>::Type::iterator it = m_listEmptyRows.begin(); it != m_listEmptyRows.end(); ++it )
        {
            CIFWnd* pRow = *it;
            RowMap::iterator itRow = m_mapRows.find(pRow->GetControlId() - ROW_ID_BASE);
            m_pList->RemoveItem(pRow);
            CGWnd::ScheduleWindowDelete(pRow);
            m_mapRows.erase(itRow);
        }
        m_listEmptyRows.clear();
    }
    m_pList->ClearItemList();
    m_mapRows.clear();
}

// 0x6E2720
int CIFQuest::NextMainRowIndex()
{
    int nLast = 0;
    bool bAny = false;
    for ( RowMap::iterator it = m_mapRows.begin(); it != m_mapRows.end(); ++it )
    {
        if ( it->second->IsExactKindOf(&g_CIFQuestSlotSubRuntimeClass) )
            continue;
        if ( (unsigned int)(it->first - nLast) > 1 )
            return nLast + 1;
        nLast = it->first;
        bAny = true;
    }
    return bAny ? nLast + 1 : 0;
}

// 0x6E27C0
int CIFQuest::NextSubRowIndex()
{
    int nLast = SUB_ROW_INDEX_BASE;
    bool bAny = false;
    for ( RowMap::iterator it = m_mapRows.begin(); it != m_mapRows.end(); ++it )
    {
        if ( !it->second->IsExactKindOf(&g_CIFQuestSlotSubRuntimeClass) )
            continue;
        if ( (unsigned int)(it->first - nLast) > 1 )
            return nLast + 1;
        nLast = it->first;
        bAny = true;
    }
    return bAny ? nLast + 1 : SUB_ROW_INDEX_BASE;
}

// 0x6E2870
void CIFQuest::FillEmptyRows()
{
    const int nItems = m_pList->m_nItemCount;   // 0x812520 (inline)
    if ( nItems >= ROW_COUNT )
        return;
    for ( int nMissing = ROW_COUNT - nItems; nMissing > 0; --nMissing )
    {
        const int nIndex = NextMainRowIndex();
        const RECT rcRow = { 0, 0, ROW_WIDTH, ROW_HEIGHT };   // {x, y, cx, cy}
        CIFWnd* pRow = static_cast<CIFWnd*>(
            CGWnd::CreateWnd(m_pList, &g_CIFQuestSlotRuntimeClass, &rcRow, nIndex + ROW_ID_BASE, 0));
        m_pList->InsertItem(pRow, CIFScrollManager::INSERT_BACK, 0);
        m_mapRows.insert(std::make_pair(nIndex, pRow));
        m_listEmptyRows.push_back(pRow);
    }
}

// 0x6E2950
void CIFQuest::TrimEmptyRows()
{
    const int nItems = m_pList->m_nItemCount;   // 0x812520 (inline)
    if ( nItems <= ROW_COUNT )
        return;
    const int nEmpty = (int)m_listEmptyRows.size();
    const int nQuests = (int)m_mapSlotsByQuest.size();
    const int nObjectives = nItems - nEmpty - nQuests;
    if ( nObjectives + nQuests > ROW_COUNT )
        return;
    const int nRemove = nEmpty + nObjectives + nQuests - ROW_COUNT;
    for ( int i = 0; i < nRemove; ++i )
    {
        CIFWnd* pRow = m_listEmptyRows.front();
        RowMap::iterator itRow = m_mapRows.find(pRow->GetControlId() - ROW_ID_BASE);
        m_pList->RemoveItem(pRow);
        CGWnd::ScheduleWindowDelete(pRow);
        m_mapRows.erase(itRow);
        m_listEmptyRows.erase(m_listEmptyRows.begin());
    }
}

// 0x6E2A50
void CIFQuest::SelectQuest(DWORD dwQuestId)
{
    QuestSlotMap::iterator itSelected = m_mapSlotsByQuest.find(m_dwSelectedQuestId);
    if ( itSelected != m_mapSlotsByQuest.end() )
    {
        itSelected->second->SetSelected(0);
        if ( m_dwSelectedQuestId == dwQuestId )
        {
            m_dwSelectedQuestId = 0;
            return;
        }
    }
    QuestSlotMap::iterator it = m_mapSlotsByQuest.find(dwQuestId);
    if ( it == m_mapSlotsByQuest.end() )
        return;
    m_dwSelectedQuestId = dwQuestId;
    it->second->SetSelected(1);
}

// 0x6E2B10
void CIFQuest::OnSlotClicked()
{
    RowMap::iterator it = m_mapRows.find(CGWnd::GetMessageSenderControlId() - ROW_ID_BASE);
    if ( it == m_mapRows.end() )
        return;
    CIFWnd* pRow = it->second;
    if ( !pRow->IsExactKindOf(&g_CIFQuestSlotMainRuntimeClass) )
        return;
    CIFQuestSlotMain* pSlot = static_cast<CIFQuestSlotMain*>(pRow);
    if ( pSlot->IsLayoutDirty() )
    {
        pSlot->SetLayoutDirty(0);
        if ( pSlot->IsExpanded() )
            TrimEmptyRows();
        else
            FillEmptyRows();
    }
    if ( pSlot->m_dwQuestId )
        SelectQuest(pSlot->m_dwQuestId);
}

// 0x6E3100
void CIFQuest::AddQuest(DWORD dwQuestId, SQuest* pQuest)
{
    BSDebugOutput(s_szAddQuestLog, dwQuestId);
    if ( !pQuest )
        pQuest = FindPlayerQuest(dwQuestId);
    const int nIndex = NextMainRowIndex();
    const RECT rcRow = { 0, 0, ROW_WIDTH, ROW_HEIGHT };   // {x, y, cx, cy}
    CIFQuestSlotMain* pSlot = static_cast<CIFQuestSlotMain*>(
        CGWnd::CreateWnd(m_pList, &g_CIFQuestSlotMainRuntimeClass, &rcRow, nIndex + ROW_ID_BASE, 0));
    pSlot->SetQuest(pQuest, CIFQuestSlotMain::SET_NEW);

    // The rows are ordered by quest id: before the first row of a higher id, else after the last quest
    // (and its shown objectives).
    if ( m_mapSlotsByQuest.empty() || pSlot->m_dwQuestId < m_mapSlotsByQuest.begin()->second->m_dwQuestId )
    {
        m_pList->InsertItem(pSlot, CIFScrollManager::INSERT_FRONT, 0);
    }
    else
    {
        bool bPlaced = false;
        QuestSlotMap::iterator it = m_mapSlotsByQuest.begin();
        for ( ++it; it != m_mapSlotsByQuest.end(); ++it )
        {
            if ( pSlot->m_dwQuestId < it->second->m_dwQuestId )
            {
                m_pList->InsertItem(pSlot, CIFScrollManager::INSERT_BEFORE_ID, it->second->GetControlId());
                bPlaced = true;
                break;
            }
        }
        if ( !bPlaced )
        {
            CIFQuestSlotMain* pLast = (--m_mapSlotsByQuest.end())->second;
            const int nAfterId = pLast->IsExpanded() ? pLast->GetLastVisibleSlotId() : pLast->GetControlId();
            m_pList->InsertItem(pSlot, CIFScrollManager::INSERT_AFTER_ID, nAfterId);
        }
    }
    m_mapRows.insert(std::make_pair(nIndex, static_cast<CIFWnd*>(pSlot)));
    m_mapSlotsByQuest.insert(std::make_pair(pQuest->m_questId, pSlot));

    // The objective rows.
    for ( SQuestInfo::ContentsMap::iterator it = pQuest->m_contents.begin(); it != pQuest->m_contents.end(); ++it )
    {
        const int nSubIndex = NextSubRowIndex();
        CIFQuestSlotSub* pSub = pSlot->CreateObjectiveSlot(it->second, nSubIndex);
        m_mapRows.insert(std::make_pair(nSubIndex, static_cast<CIFWnd*>(pSub)));
    }
    TrimEmptyRows();
}
