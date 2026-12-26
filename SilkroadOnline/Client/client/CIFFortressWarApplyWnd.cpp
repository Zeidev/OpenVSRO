#include "CIFFortressWarApplyWnd.h"
#include "CIFFortressWarApplyWndSlot.h"
#include "CIFScrollManager.h"
#include "CICharactor.h"                        // GetEffectiveReferenceData (the selected NPC)
#include "CIGIDObject.h"                        // GetGidObjectChecked
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (the fortress records)
#include "SSiegeFortressRecord.h"
#include "Data/SObjectDefinition.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdlib.h>                             // free

// --- runtime-class record ---
// 0x00EEBE00 (registered at 0xD70A20): "CIFFortressWarApplyWnd", sizeof 0x8D8, base CIFMainFrame.
SGWndRuntimeClass g_CIFFortressWarApplyWndRuntimeClass("CIFFortressWarApplyWnd",
                                                       CIFFortressWarApplyWnd::CreateObject,
                                                       CIFFortressWarApplyWnd::DestroyObject,
                                                       &g_CIFMainFrameRuntimeClass,
                                                       sizeof(CIFFortressWarApplyWnd), 0);

// 0xDB6CC4: the CIFFortressWarApplyWnd message map (filled by a dynamic initializer).
BEGIN_MSGMAP(CIFFortressWarApplyWnd, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 511, 511, MSGSIG_V, CIFFortressWarApplyWnd::OnSortClicked)   // 0x762F30
    MSGMAP_ENTRY(0x1, 0x0, 512, 512, MSGSIG_V, CIFFortressWarApplyWnd::OnSortClicked)   // 0x762F30
END_MSGMAP()

// 0x653A20 (index FormatWString, cdecl): *pOut = the formatted text; returns pOut.
extern LWString* __cdecl FormatWString(LWString* pOut, const wchar_t* pszFormat, ...);

namespace
{
    const char* const s_szLayout       = "resinfo\\iffortresswarapplywnd.txt";
    const char* const s_szSourceFile   = "D:\\vss-od\\Silkroad\\Client\\client\\IFFortressWarApplyWnd.cpp";
    const char* const s_szRowPicture   = "interface\\guild\\gil_bar02_deselect.ddj";
    const int         ROW_WIDTH        = 397;
    const int         ROW_HEIGHT       = 33;
    const int         LIST_ROW_HEIGHT  = 32;
    // The application information kinds (SUIEventInfo::byType of the fortress answer).
    const BYTE        INFO_APPLICATIONS  = 6;
    const BYTE        INFO_APPLIED       = 7;
    const BYTE        INFO_APPLY_CANCELLED = 8;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x762730
CIFFortressWarApplyWnd::CIFFortressWarApplyWnd()   // : CIFMainFrame() (0x816F20), m_info (0x565EC0)
    : m_pList(NULL)
    , m_pInfoHeader(NULL)
    , m_ppHeaders(NULL)
    , m_pbSortAscending(NULL)
{
    m_info.Reset();
}

// 0x762560 (scalar deleting 0x762830)
CIFFortressWarApplyWnd::~CIFFortressWarApplyWnd()
{
    // Both arrays were allocated with operator new (malloc in this CRT).
    if ( m_ppHeaders )
    {
        free(m_ppHeaders);
        m_ppHeaders = NULL;
    }
    if ( m_pbSortAscending )
    {
        free(m_pbSortAscending);
        m_pbSortAscending = NULL;
    }
    // m_info (0x565C70), m_spareSlots, m_mapSlotsByFortress, m_mapSlotsById and ~CIFMainFrame
    // (0x816F60) - implicit.
}

// 0x7628C0
CIFFortressWarApplyWnd* CIFFortressWarApplyWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressWarApplyWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressWarApplyWnd();
}

// 0x75EA70
void CIFFortressWarApplyWnd::DestroyObject(CIFFortressWarApplyWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressWarApplyWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x762690)
void* CIFFortressWarApplyWnd::GetClassMetadataAddress()
{
    return &g_CIFFortressWarApplyWndRuntimeClass;
}

// slot 1 (0x7626B0): the dword at record+0x0C (0xEEBE0C).
INT_PTR CIFFortressWarApplyWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFortressWarApplyWndRuntimeClass.pParent;
}

// slot 3 (0x75EA90)
void* CIFFortressWarApplyWnd::GetSharedDispatchMetadata()
{
    return &g_CIFFortressWarApplyWndMessageMap;
}

// slot 43 (0x75EAA0)
char CIFFortressWarApplyWnd::CloseWindow()
{
    CIFWnd::CloseWindow();
    g_pCGInterface->ToggleFortressWarApplyWnd(0);
    return 1;
}

// 0x75FB30
LWString CIFFortressWarApplyWnd::FormatApplicationTime(BYTE byPeriod)
{
    LWString strResult;
    LWString strPeriod;
    // (The original formats uninitialized times for a byPeriod above 1; they are zero here.)
    SYSTEMTIME stFrom = { 0 };
    SYSTEMTIME stTo   = { 0 };
    if ( byPeriod == 0 )
    {
        stFrom = m_info.aSchedule[1];
        stTo   = m_info.aSchedule[2];
        strResult = Text(L"UIIT_STT_FORT_OFFICAL_TEXT1");
    }
    else if ( byPeriod == 1 )
    {
        stFrom = m_info.aSchedule[3];
        stTo   = m_info.aSchedule[4];
        strResult = Text(L"UIIT_STT_FORT_OFFICAL_TEXT2");
    }

    LWString strFormatted;
    FormatWString(&strFormatted, Text(L"UIIT_STT_SCHEDULE_PERIOD"), stFrom.wMonth, stFrom.wDay, stFrom.wHour,
                  stFrom.wMinute, stTo.wMonth, stTo.wDay, stTo.wHour, stTo.wMinute);
    strPeriod = strFormatted;
    FormatWString(&strFormatted, L"%s : %s", strResult.c_str(), strPeriod.c_str());
    strResult = strFormatted;
    return strResult;
}

// slot 10 (0x760480)
char CIFFortressWarApplyWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("FortressInfoSolt"), this);

    // The column headers: masked text, a tooltip each.
    LWString strTooltip;
    m_ppHeaders = static_cast<CIFWnd**>(::operator new(sizeof(CIFWnd*) * HEADER_COUNT));

    strTooltip = Text(L"UIIT_MSG_TP_FORT_WARAPPLY_FORTRESS");
    m_ppHeaders[0] = m_resource.FindValueByKey(CONTROL_HEADER_FORTRESS, true);
    m_ppHeaders[0]->FontTexture().AddMaskSlot(5, 1);
    m_ppHeaders[0]->SetTooltipText(&strTooltip);
    m_ppHeaders[0]->AddStyle(CIFWnd::STYLE_TOOLTIP);

    strTooltip = Text(L"UIIT_MSG_TP_FORT_WARAPPLY_GUILD");
    m_ppHeaders[1] = m_resource.FindValueByKey(CONTROL_HEADER_GUILD, true);
    m_ppHeaders[1]->FontTexture().AddMaskSlot(5, 1);
    m_ppHeaders[1]->SetExtentAlias(140, 24);
    m_ppHeaders[1]->SetTooltipText(&strTooltip);
    m_ppHeaders[1]->AddStyle(CIFWnd::STYLE_TOOLTIP);

    strTooltip = Text(L"UIIT_MSG_TP_FORT_WARAPPLY_APPLICATION");
    m_ppHeaders[2] = m_resource.FindValueByKey(CONTROL_HEADER_APPLY, true);
    m_ppHeaders[2]->FontTexture().AddMaskSlot(5, 1);
    m_ppHeaders[2]->SetTooltipText(&strTooltip);
    m_ppHeaders[2]->AddStyle(CIFWnd::STYLE_TOOLTIP);

    strTooltip = Text(L"UIIT_MSG_TP_FORT_WARAPPLY_INFO");
    m_pInfoHeader = m_resource.FindValueByKey(CONTROL_INFO_HEADER, true);
    m_pInfoHeader->SetTooltipText(&strTooltip);
    m_pInfoHeader->AddStyle(CIFWnd::STYLE_TOOLTIP);

    m_pbSortAscending = static_cast<BYTE*>(::operator new(SORT_COLUMN_COUNT));
    for ( int i = 0; i < SORT_COLUMN_COUNT; ++i )
        m_pbSortAscending[i] = 1;

    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    m_pList->SetRowHeight(LIST_ROW_HEIGHT);
    m_pList->SetVisibleItemCount(VISIBLE_ROWS);
    m_pList->SetTopOffset(0);
    m_pList->ConfigureMargins(0, 0);
    return 1;
}

// 0x761A90
void CIFFortressWarApplyWnd::TrimApplicationSlots()
{
    if ( m_pList->m_nItemCount <= VISIBLE_ROWS )   // inline 0x812520
        return;
    if ( (int)m_mapSlotsByFortress.size() > VISIBLE_ROWS )
        return;

    const int nDrop = (int)m_spareSlots.size() + (int)m_mapSlotsByFortress.size() - VISIBLE_ROWS;
    for ( int i = 0; i < nDrop; ++i )
    {
        CIFFortressWarApplyWndSlot* pSlot = m_spareSlots.front();
        LMap<int, CIFFortressWarApplyWndSlot*>::Type::iterator it =
            m_mapSlotsById.find(pSlot->GetControlId() - ROW_ID_BASE);
        m_pList->RemoveItem(pSlot);
        CGWnd::ScheduleWindowDelete(pSlot);
        m_mapSlotsById.erase(it);
        m_spareSlots.pop_front();
    }
}

// 0x761B80
int CIFFortressWarApplyWnd::FindUnusedSlotId()
{
    int nPrevious = 0;
    bool bAny = false;
    for ( LMap<int, CIFFortressWarApplyWndSlot*>::Type::iterator it = m_mapSlotsById.begin();
          it != m_mapSlotsById.end(); ++it )
    {
        if ( (unsigned int)(it->first - nPrevious) > 1 )
            return nPrevious + 1;
        nPrevious = it->first;
        bAny = true;
    }
    return bAny ? nPrevious + 1 : 0;
}

// 0x761D40
void CIFFortressWarApplyWnd::AddApplicationSlot(DWORD dwFortressId)
{
    const int nSlotId = FindUnusedSlotId();
    const RECT rc = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
    CIFFortressWarApplyWndSlot* pSlot = static_cast<CIFFortressWarApplyWndSlot*>(
        CGWnd::CreateWnd(m_pList, &g_CIFFortressWarApplyWndSlotRuntimeClass, &rc, dwFortressId + ROW_ID_BASE, 0));
    pSlot->SetPrimaryTextureName(LString(s_szRowPicture), 0, 0);
    if ( (int)m_mapSlotsByFortress.size() >= VISIBLE_ROWS )
        m_pList->InsertItem(pSlot, 1, 0);
    else
        m_pList->InsertItem(pSlot, 4, (int)m_mapSlotsByFortress.size());
    pSlot->SetApplicationInfo(&m_info);
    pSlot->SetFortressId(dwFortressId);
    m_mapSlotsById.insert(std::make_pair(nSlotId, pSlot));
    m_mapSlotsByFortress.insert(std::make_pair(dwFortressId, pSlot));
    TrimApplicationSlots();
}

// 0x761E50
void CIFFortressWarApplyWnd::FillEmptyApplicationSlots()
{
    const int nRows = m_pList->m_nItemCount;   // inline 0x812520
    if ( nRows >= VISIBLE_ROWS )
        return;
    for ( int i = VISIBLE_ROWS - nRows; i != 0; --i )
    {
        // Filed as in CIFFortressMakeItemWnd, so each empty row gets an id of its own.
        const int nSlotId = FindUnusedSlotId();
        const RECT rc = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
        CIFFortressWarApplyWndSlot* pSlot = static_cast<CIFFortressWarApplyWndSlot*>(
            CGWnd::CreateWnd(m_pList, &g_CIFFortressWarApplyWndSlotRuntimeClass, &rc, nSlotId + ROW_ID_BASE, 0));
        pSlot->SetPrimaryTextureName(LString(s_szRowPicture), 0, 0);
        m_pList->InsertItem(pSlot, 1, 0);
        m_mapSlotsById.insert(std::make_pair(nSlotId, pSlot));
    }
}

// 0x761FD0
void CIFFortressWarApplyWnd::RefreshApplications()
{
    const BYTE byType = m_info.byType;
    if ( byType == INFO_APPLICATIONS )
    {
        LWString strPeriod;
        strPeriod = FormatApplicationTime(0);
        m_resource.FindValueByKey(CONTROL_PERIOD_1, true)->SetText(strPeriod.c_str());
        strPeriod = FormatApplicationTime(1);
        m_resource.FindValueByKey(CONTROL_PERIOD_2, true)->SetText(strPeriod.c_str());

        LMap<DWORD, SSiegeFortressRecord*>::Type* pFortresses = g_GlobalDataManager.GetSiegeFortressMap();
        m_pList->ClearItemList();
        m_mapSlotsById.clear();
        m_mapSlotsByFortress.clear();

        // The fortresses of the selected NPC (its code name in the record's column 14).
        // (Without a selected object the original reads an uninitialized pointer; no rows here.)
        CIGIDObject* pObject = CIGIDObject::GetGidObjectChecked(g_pCGInterface->GetSelectedObjectId(),
                                                                s_szSourceFile, 159);
        SObjectDefinition* pNpcRecord =
            pObject ? static_cast<CICharactor*>(pObject)->GetEffectiveReferenceData() : NULL;
        for ( LMap<DWORD, SSiegeFortressRecord*>::Type::iterator it = pFortresses->begin();
              it != pFortresses->end(); ++it )
        {
            if ( it->second && pNpcRecord && it->second->strText20 == pNpcRecord->strCodeName )
                AddApplicationSlot(it->first);
        }
        FillEmptyApplicationSlots();
    }
    else if ( byType == INFO_APPLIED || byType == INFO_APPLY_CANCELLED )
    {
        for ( LMap<DWORD, CIFFortressWarApplyWndSlot*>::Type::iterator it = m_mapSlotsByFortress.begin();
              it != m_mapSlotsByFortress.end(); ++it )
        {
            if ( !it->second )
                continue;
            it->second->SetApplicationInfo(&m_info);
            // (The original tests the key against the applied fortress; both paths pass the key.)
            it->second->SetFortressId(it->first);
        }
    }
}

// 0x762350
void CIFFortressWarApplyWnd::OnApplicationInfoReceived(const SUIEventInfo* pInfo)
{
    if ( pInfo->byType == INFO_APPLICATIONS )
    {
        m_info.Reset();
        m_info.byType = pInfo->byType;
        for ( int i = 1; i <= 4; ++i )
            m_info.aSchedule[i] = pInfo->aSchedule[i];
        m_info.byField21 = pInfo->byField21;
        if ( m_info.byField21 )
        {
            m_info.dwField24 = pInfo->dwField24;
            m_info.byField28 = pInfo->byField28;
        }
        RefreshApplications();
    }
    else if ( pInfo->byType == INFO_APPLIED || pInfo->byType == INFO_APPLY_CANCELLED )
    {
        m_info.Reset();
        m_info.byType    = pInfo->byType;
        m_info.byField21 = pInfo->byField21;
        m_info.dwField24 = pInfo->dwField24;
        m_info.byField28 = pInfo->byField28;
        RefreshApplications();
    }
}

// 0x762930
void CIFFortressWarApplyWnd::SortApplications(BYTE bySort)
{
    m_pList->ClearItemList();
    if ( m_mapSlotsByFortress.empty() || bySort > SORT_BY_GUILD )
        return;

    LMultiMap<LWString, CIFFortressWarApplyWndSlot*>::Type sorted;
    for ( LMap<DWORD, CIFFortressWarApplyWndSlot*>::Type::iterator it = m_mapSlotsByFortress.begin();
          it != m_mapSlotsByFortress.end(); ++it )
    {
        CIFFortressWarApplyWndSlot* pSlot = it->second;
        if ( pSlot )
            sorted.insert(std::make_pair(bySort == SORT_BY_GUILD ? pSlot->GetGuildName() : pSlot->GetFortressName(),
                                         pSlot));
    }

    // Walked from the last name down: mode 2 puts each row in front (ascending), mode 1 appends it
    // (descending); the next click on the column flips the order.
    const int nMode = m_pbSortAscending[bySort] ? 2 : 1;
    for ( LMultiMap<LWString, CIFFortressWarApplyWndSlot*>::Type::reverse_iterator it = sorted.rbegin();
          it != sorted.rend(); ++it )
        m_pList->InsertItem(it->second, nMode, 0);
    m_pbSortAscending[bySort] = m_pbSortAscending[bySort] ? 0 : 1;
}

// 0x762F30
void CIFFortressWarApplyWnd::OnSortClicked()
{
    const int nSenderId = CGWnd::GetMessageSenderId();
    for ( int i = 0; i < SORT_COLUMN_COUNT; ++i )
    {
        if ( nSenderId == (int)m_ppHeaders[i]->GetWindowId() )
        {
            SortApplications((BYTE)i);
            return;
        }
    }
}
