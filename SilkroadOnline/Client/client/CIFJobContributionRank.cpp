#include "CIFJobContributionRank.h"
#include "CIFJobContributionRankSlot.h"
#include "CIFSpinButtonCtrl.h"
#include "CGInterface.h"                        // g_pCGInterface (the rank lists)
#include "SGInterfaceTextRowB.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // MultiToLWString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBA14 (registered at 0xD70310): "CIFJobContributionRank", sizeof 0x7EC, base CIFMainFrame.
SGWndRuntimeClass g_CIFJobContributionRankRuntimeClass("CIFJobContributionRank", CIFJobContributionRank::CreateObject,
                                                       CIFJobContributionRank::DestroyObject,
                                                       &g_CIFMainFrameRuntimeClass, sizeof(CIFJobContributionRank), 0);

// 0xDB4ED0: the CIFJobContributionRank message map (data; its entry is built by the dynamic initializer).
BEGIN_MSGMAP(CIFJobContributionRank, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CIFJobContributionRank::OnPageChanged)              // 0x74C0F0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifjobcontributionrank.txt";

    const BYTE JOB_TRADER = 1;
    const BYTE JOB_HUNTER = 2;
    const BYTE JOB_THIEF  = 3;

    void SetTextKey(CIFWnd* pWnd, const wchar_t* pszKey)
    {
        pWnd->SetText(g_TextStringManager.GetText(pszKey)->c_str());
    }
}

// 0x74B990
CIFJobContributionRank::CIFJobContributionRank()   // : CIFMainFrame() (0x816F20)
    : m_byJobType(0)
    , m_pPage(NULL)
{
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i] = NULL;
}

// 0x74BA10 (scalar deleting 0x74BB20): ~CIFMainFrame (0x816F60).
CIFJobContributionRank::~CIFJobContributionRank()
{
}

// 0x74BAB0
CIFJobContributionRank* CIFJobContributionRank::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFJobContributionRank));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFJobContributionRank();
}

// 0x74B960
void CIFJobContributionRank::DestroyObject(CIFJobContributionRank* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFJobContributionRank();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x74BA00)
void* CIFJobContributionRank::GetClassMetadataAddress()
{
    return &g_CIFJobContributionRankRuntimeClass;
}

// slot 1 (0x74BAA0): the dword at record+0x0C (0xEEBA20).
INT_PTR CIFJobContributionRank::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFJobContributionRankRuntimeClass.pParent;
}

// slot 3 (0x74B980)
void* CIFJobContributionRank::GetSharedDispatchMetadata()
{
    return &g_CIFJobContributionRankMessageMap;
}

// slot 10 (0x74BC70)
char CIFJobContributionRank::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPage = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_PAGE, true));
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i] = static_cast<CIFJobContributionRankSlot*>(m_resource.FindValueByKey(CONTROL_ROW_FIRST + i, true));
    return 1;
}

// slot 43 (0x74BA30)
char CIFJobContributionRank::CloseWindow()
{
    g_pCGInterface->ToggleJobContributionRankWnd(0, 0);
    return 0;
}

// 0x74BE50
void CIFJobContributionRank::RefreshRankPage()
{
    LList<SGInterfaceTextRowB>::Type* pRows = g_pCGInterface->GetTextRowListB(m_byJobType);
    LList<SGInterfaceTextRowB>::Type::iterator it = pRows->begin();

    // Skip the earlier pages; a page past the list's end leaves the rows as they are.
    const int nSkip = ROW_COUNT * m_pPage->GetValue();
    for ( int i = 0; i < nSkip; ++i )
    {
        if ( it == pRows->end() )
            return;
        ++it;
    }

    int nRow = 0;
    for ( ; it != pRows->end(); ++it, ++nRow )
    {
        if ( nRow == ROW_COUNT )
            return;
        m_apRows[nRow]->SetRow(it->byRank, MultiToLWString(it->strText), it->by20, it->dw24);
    }
    for ( ; nRow < ROW_COUNT; ++nRow )
        m_apRows[nRow]->ClearRow();
}

// 0x74C100
void CIFJobContributionRank::SetJobType(BYTE byJobType)
{
    // Only a member of the job with an alias and job data sees his own contribution.
    const bool bShowOwn = g_pLocalPlayer->GetJobType() == byJobType
                       && !g_pLocalPlayer->GetJobAlias().empty()
                       && g_pLocalPlayer->GetJobData0();
    for ( int nId = CONTROL_MY_FIRST; nId <= CONTROL_MY_LAST; ++nId )
        m_resource.FindValueByKey(nId, true)->SetVisible(bShowOwn);
    m_resource.FindValueByKey(CONTROL_NOT_MEMBER, true)->SetVisible(!bShowOwn);

    if ( bShowOwn )
    {
        if ( byJobType == JOB_TRADER )
        {
            m_resource.FindValueByKey(CONTROL_MY_TITLE, true)->SetText(FormatToStaticWString(
                g_TextStringManager.GetText(L"UIIT_STT_JOBGUILD_MYCONTRIBUTE")->c_str(),
                g_pLocalPlayer->GetJobAlias().c_str()));
            SetTextKey(m_resource.FindValueByKey(CONTROL_MY_POINTS_LABEL, true), L"UIIT_STT_DONATION");
        }
        else if ( byJobType == JOB_HUNTER || byJobType == JOB_THIEF )
        {
            m_resource.FindValueByKey(CONTROL_MY_TITLE, true)->SetText(FormatToStaticWString(
                g_TextStringManager.GetText(L"UIIT_STT_JOBGUILD_MYCONTRIBUTE2")->c_str(),
                g_pLocalPlayer->GetJobAlias().c_str()));
            SetTextKey(m_resource.FindValueByKey(CONTROL_MY_POINTS_LABEL, true), L"UIIT_STT_CONTRIBUTE");
        }
        m_resource.FindValueByKey(CONTROL_MY_ALIAS, true)->SetText(g_pLocalPlayer->GetJobAlias().c_str());
        m_resource.FindValueByKey(CONTROL_MY_LEVEL, true)->SetText(
            FormatToStaticWString(L"%d", g_pLocalPlayer->GetJobLevel()));
        m_resource.FindValueByKey(CONTROL_MY_POINTS, true)->SetText(
            FormatToStaticWString(L"%d", g_pLocalPlayer->GetJobData1()));
    }

    if ( byJobType == JOB_TRADER )
    {
        SetTextKey(this, L"UIIT_STT_JOBGUILD_TRADER_MENU_DONATIONRANK");
        SetTextKey(m_resource.FindValueByKey(CONTROL_RANK_TITLE, true), L"UIIT_STT_JOBGUILD_CONTRIBUTERANK");
        SetTextKey(m_resource.FindValueByKey(CONTROL_POINTS_HEADER, true), L"UIIT_STT_DONATION");
    }
    else if ( byJobType == JOB_HUNTER || byJobType == JOB_THIEF )
    {
        SetTextKey(this, L"UIIT_STT_JOBGUILD_HUNTER_MENU_CONTRIBUTERANK");
        SetTextKey(m_resource.FindValueByKey(CONTROL_RANK_TITLE, true), L"UIIT_STT_JOBGUILD_CONTRIBUTERANK2");
        SetTextKey(m_resource.FindValueByKey(CONTROL_POINTS_HEADER, true), L"UIIT_STT_CONTRIBUTE");
    }
    else
    {
        return;
    }

    m_byJobType = byJobType;
    const int nCount = (int)g_pCGInterface->GetTextRowListB(byJobType)->size();
    int nPages = nCount / ROW_COUNT;
    if ( nPages <= 0 )
        nPages = 1;
    else if ( nCount % ROW_COUNT > 0 )
        ++nPages;
    m_pPage->SetMaximum(nPages - 1);
    m_pPage->SetValue(0);
    if ( nCount )
        RefreshRankPage();
}

// 0x74C0F0
void CIFJobContributionRank::OnPageChanged()
{
    if ( m_pPage )
        RefreshRankPage();
}
