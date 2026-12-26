#include "CIFJobRank.h"
#include "CIFJobRankSlot.h"
#include "CIFSpinButtonCtrl.h"
#include "CGInterface.h"                        // g_pCGInterface: the ranking lists, the window toggle
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetLevelData
#include "Data/LevelData.h"                     // SLevelRecord: the job experience of a level
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGInterfaceTextRowA.h"
#include "StringConvert.h"                      // MultiToLWString (0x4FC780)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s

// --- runtime-class record ---
// 0x00EEBA54 (registered at 0xD703C0): "CIFJobRank", sizeof 0x7EC, base CIFMainFrame.
SGWndRuntimeClass g_CIFJobRankRuntimeClass("CIFJobRank", CIFJobRank::CreateObject, CIFJobRank::DestroyObject,
                                           &g_CIFMainFrameRuntimeClass, sizeof(CIFJobRank), 0);

// 0xDB5394: the CIFJobRank message map (OnPageChanged 0x74D2D0 for the page spin, stored by the
// dynamic initializer 0xD703C0).
BEGIN_MSGMAP(CIFJobRank, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CIFJobRank::OnPageChanged)                          // 0x74D2D0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifjobrank.txt";

    // The window titles of the jobs (SetJobType).
    const wchar_t* const s_szTitleTrader = L"UIIT_STT_JOBGUILD_TRADER_MENU_JOBRANK";
    const wchar_t* const s_szTitleThief  = L"UIIT_STT_JOBGUILD_THIEF_MENU_JOBRANK";
    const wchar_t* const s_szTitleHunter = L"UIIT_STT_JOBGUILD_HUNTER_MENU_JOBRANK";

    // The job class text of a level (RefreshPage): the Chinese (row kind 0) / European (1) key.
    const wchar_t* const s_szClassMerchant   = L"UIIT_STT_CLASS_MERCHANT_%d";
    const wchar_t* const s_szClassEuMerchant = L"UIIT_STT_CLASS_EU_MERCHANT_%d";
    const wchar_t* const s_szClassThief      = L"UIIT_STT_CLASS_THIEF_%d";
    const wchar_t* const s_szClassEuThief    = L"UIIT_STT_CLASS_EU_THIEF_%d";
    const wchar_t* const s_szClassHunter     = L"UIIT_STT_CLASS_HUNTER_%d";
    const wchar_t* const s_szClassEuHunter   = L"UIIT_STT_CLASS_EU_HUNTER_%d";

    const BYTE ROW_KIND_CHINESE  = 0;
    const BYTE ROW_KIND_EUROPEAN = 1;
    const BYTE FULL_PERCENT      = 100;      // a level without a job experience limit (-1)
}

// 0x74CAD0
CIFJobRank::CIFJobRank()   // : CIFMainFrame() (0x816F20)
    : m_byJobType(0)
    , m_pPageSpin(NULL)
{
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i] = NULL;
}

// 0x74CB50 (scalar deleting 0x74CC60): ~CIFMainFrame (0x816F60).
CIFJobRank::~CIFJobRank()
{
}

// 0x74CBF0
CIFJobRank* CIFJobRank::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFJobRank));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFJobRank();
}

// 0x74CAA0
void CIFJobRank::DestroyObject(CIFJobRank* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFJobRank();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x74CB40)
void* CIFJobRank::GetClassMetadataAddress()
{
    return &g_CIFJobRankRuntimeClass;
}

// slot 1 (0x74CBE0): the dword at record+0x0C.
INT_PTR CIFJobRank::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFJobRankRuntimeClass.pParent;
}

// slot 3 (0x74CAC0)
void* CIFJobRank::GetSharedDispatchMetadata()
{
    return &g_CIFJobRankMessageMap;
}

// slot 43 (0x74CB70)
char CIFJobRank::CloseWindow()
{
    g_pCGInterface->ToggleJobActiveRankWnd(0, 0);
    return 0;
}

// slot 10 (0x74CDB0)
char CIFJobRank::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPageSpin = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_PAGE, true));
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i] = static_cast<CIFJobRankSlot*>(m_resource.FindValueByKey(CONTROL_ROW_FIRST + i, true));
    return 1;
}

// 0x74CF90
void CIFJobRank::RefreshPage()
{
    LList<SGInterfaceTextRowA>::Type* pList = g_pCGInterface->GetTextRowListA(m_byJobType);

    // Skip the earlier pages; a page past the list's end leaves the rows as they are.
    LList<SGInterfaceTextRowA>::Type::iterator it = pList->begin();
    const int nSkip = ROW_COUNT * m_pPageSpin->GetValue();
    for ( int i = 0; i < nSkip; ++i )
    {
        if ( it == pList->end() )
            return;
        ++it;
    }

    int nRow = 0;
    for ( ; it != pList->end(); ++it, ++nRow )
    {
        if ( nRow == ROW_COUNT )
            return;
        const SGInterfaceTextRowA& row = *it;
        const SLevelRecord* pLevel = g_GlobalDataManager.GetLevelData(row.by20);

        // Not in the original (fix): for a row kind other than 0 / 1 the original looked up whatever the
        // uninitialised buffer held; the key starts empty.
        wchar_t szClassKey[256];
        szClassKey[0] = L'\0';
        int nLevelJobExp;
        switch ( m_byJobType )
        {
        case JOB_TRADER:
            if ( row.by28 == ROW_KIND_EUROPEAN )
                swprintf_s(szClassKey, 256, s_szClassEuMerchant, row.by20);
            else if ( row.by28 == ROW_KIND_CHINESE )
                swprintf_s(szClassKey, 256, s_szClassMerchant, row.by20);
            nLevelJobExp = pLevel->nJobExp_Trader;
            break;
        case JOB_THIEF:
            if ( row.by28 == ROW_KIND_EUROPEAN )
                swprintf_s(szClassKey, 256, s_szClassEuThief, row.by20);
            else if ( row.by28 == ROW_KIND_CHINESE )
                swprintf_s(szClassKey, 256, s_szClassThief, row.by20);
            nLevelJobExp = pLevel->nJobExp_Robber;
            break;
        case JOB_HUNTER:
            if ( row.by28 == ROW_KIND_EUROPEAN )
                swprintf_s(szClassKey, 256, s_szClassEuHunter, row.by20);
            else if ( row.by28 == ROW_KIND_CHINESE )
                swprintf_s(szClassKey, 256, s_szClassHunter, row.by20);
            nLevelJobExp = pLevel->nJobExp_Hunter;
            break;
        default:
            // Another job: the row is skipped but keeps its old text.
            continue;
        }

        BYTE byPercent;
        if ( nLevelJobExp == -1 )
            byPercent = FULL_PERCENT;
        else
            byPercent = (BYTE)(int)((double)(int)row.dw24 / (double)nLevelJobExp * 100.0);

        LWString strClass(g_TextStringManager.GetText(szClassKey)->c_str());
        m_apRows[nRow]->SetRow(row.byRank, MultiToLWString(row.strText), row.by20, byPercent, strClass);
    }

    for ( ; nRow < ROW_COUNT; ++nRow )
        m_apRows[nRow]->ClearRow();
}

// 0x74D2D0
void CIFJobRank::OnPageChanged()
{
    if ( m_pPageSpin )
        RefreshPage();
}

// 0x74D2E0
void CIFJobRank::SetJobType(BYTE byJobType)
{
    const wchar_t* pszTitle;
    switch ( byJobType )
    {
    case JOB_TRADER: pszTitle = s_szTitleTrader; break;
    case JOB_THIEF:  pszTitle = s_szTitleThief;  break;
    case JOB_HUNTER: pszTitle = s_szTitleHunter; break;
    default:
        return;
    }
    SetText(g_TextStringManager.GetText(pszTitle)->c_str());
    m_byJobType = byJobType;

    const int nEntries = (int)g_pCGInterface->GetTextRowListA(byJobType)->size();
    int nPages = nEntries / ROW_COUNT;
    if ( nPages <= 0 )
        nPages = 1;
    else if ( nEntries % ROW_COUNT > 0 )
        ++nPages;
    m_pPageSpin->SetMaximum(nPages - 1);
    m_pPageSpin->SetValue(0);
    if ( nEntries )
        RefreshPage();
}
