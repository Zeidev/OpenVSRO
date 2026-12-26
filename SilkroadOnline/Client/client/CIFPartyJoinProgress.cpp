#include "CIFPartyJoinProgress.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFStatic.h"
#include "CIFGauge.h"
#include "CIFPartyMatch.h"
#include "CIFMentorMatch.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB8A8: "CIFPartyJoinProgress", sizeof 0x7C8, base CIFFrame (deleter 0x731E20, factory 0x731F50).
SGWndRuntimeClass g_CIFPartyJoinProgressRuntimeClass("CIFPartyJoinProgress", CIFPartyJoinProgress::CreateObject,
                                                     CIFPartyJoinProgress::DestroyObject, &g_CIFFrameRuntimeClass,
                                                     sizeof(CIFPartyJoinProgress), 0);

// --- unported callees ---

namespace
{
    const char* const s_szLayout = "resinfo\\ifpartyjoinprogress.txt";
    const int   WND_PARTY_MATCH     = 130;          // CGInterface panel: CIFPartyMatch (0x799680)
    const int   WND_MENTOR_MATCH    = 153;          // CGInterface panel: the mentor match (0x7996C0)
    const DWORD PROGRESS_INTERVAL   = 200;          // ms
    const DWORD PARTY_MATCH_WAIT    = 10000;        // ms
    const DWORD MENTOR_MATCH_WAIT   = 15000;        // ms
    const int   HEADER_LEFT         = 10;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   TITLE_TOP           = 11;
    const int   TITLE_HEIGHT        = 12;
    const int   DRAG_AREA_HEIGHT    = 34;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x731E40
CIFPartyJoinProgress::CIFPartyJoinProgress()   // : CIFFrame() (0x8151E0)
    : m_pTitle(NULL)
    , m_pDragArea(NULL)
    , m_pGauge(NULL)
    , m_fDuration(0.0f)
    , m_byJoinState(STATE_NONE)
{
}

// 0x731E90 (scalar deleting 0x731FC0): ~CIFFrame (0x815210).
CIFPartyJoinProgress::~CIFPartyJoinProgress()
{
}

// 0x731F50
CIFPartyJoinProgress* CIFPartyJoinProgress::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPartyJoinProgress));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPartyJoinProgress();
}

// 0x731E20
void CIFPartyJoinProgress::DestroyObject(CIFPartyJoinProgress* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPartyJoinProgress();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x731E80)
void* CIFPartyJoinProgress::GetClassMetadataAddress()
{
    return &g_CIFPartyJoinProgressRuntimeClass;
}

// slot 1 (0x731F40): the dword at record+0x0C (0xEEB8B4).
INT_PTR CIFPartyJoinProgress::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPartyJoinProgressRuntimeClass.pParent;
}

// slot 10 (0x7320E0)
char CIFPartyJoinProgress::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    const RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);

    // The title line and the drag area over the frame's head (x, y, cx, cy).
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    m_pTitle->SetClientMargins(&rcNoMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pTitle->SetText(Text(L"UIIT_PAG_PARTYMATCH_JOINPROGRESS"));

    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);

    m_pGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_GAUGE, true));
    m_pGauge->m_fCurrent = 0.0f;
    m_pGauge->m_fTarget  = 0.0f;
    m_fDuration = 0.0f;
    AddTimer(TIMER_PROGRESS, PROGRESS_INTERVAL);
    m_dwStartTick = GetTickCount();
    return 1;
}

// slot 5 (0x7322E0)
void CIFPartyJoinProgress::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_PROGRESS )
        return;
    const DWORD dwNow = GetTickCount();
    DWORD dwWait;
    if ( m_byJoinState == STATE_PARTY_MATCH )
        dwWait = PARTY_MATCH_WAIT;
    else if ( m_byJoinState == STATE_MENTOR_MATCH )
        dwWait = MENTOR_MATCH_WAIT;
    else
        return;

    const DWORD dwElapsed = dwNow - m_dwStartTick;
    if ( dwElapsed < dwWait )
    {
        m_pGauge->m_fCurrent = (float)((double)dwElapsed / (double)dwWait);
        m_pGauge->m_fTarget  = m_pGauge->m_fCurrent;
        return;
    }

    // The wait ran out: the gauge is full and the owner window closes the progress.
    m_fDuration = (float)dwWait;
    m_pGauge->m_fCurrent = 1.0f;
    m_pGauge->m_fTarget  = 1.0f;
    KillTimer(TIMER_PROGRESS);
    if ( m_byJoinState == STATE_PARTY_MATCH )
    {
        CIFWnd* pPartyMatch = g_pCGInterface->m_windows.FindValueByKey(WND_PARTY_MATCH, true);
        if ( pPartyMatch )
            static_cast<CIFPartyMatch*>(pPartyMatch)->ShowJoinProgress(0, LWString(L""), LWString(L""));
    }
    else
    {
        CIFWnd* pMentorMatch = g_pCGInterface->m_windows.FindValueByKey(WND_MENTOR_MATCH, true);
        if ( pMentorMatch )
            static_cast<CIFMentorMatch*>(pMentorMatch)->ShowJoinProgress(0, LString(""), LString(""));
    }
}

// slot 21 (0x731FE0)
int CIFPartyJoinProgress::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    return LayoutHeader();
}

// 0x731EB0
int CIFPartyJoinProgress::LayoutHeader()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int cxHeader = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(cxHeader, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    return m_pDragArea->SetExtentAlias(cxHeader, DRAG_AREA_HEIGHT);
}

// 0x732000
void CIFPartyJoinProgress::SetJoinState(BYTE byState, const LWString* pRequester, const LWString* /*pMaster*/)
{
    m_byJoinState = byState;
    if ( byState == STATE_PARTY_MATCH )
    {
        CIFWnd* pMessage = m_resource.FindValueByKey(CONTROL_MESSAGE, true);
        pMessage->SetText(FormatToStaticWString(Text(L"UIIT_STT_PARTYMATCH_JOIN_PROGRESS"), pRequester->c_str()));
    }
    else if ( byState == STATE_MENTOR_MATCH )
    {
        m_resource.FindValueByKey(CONTROL_MESSAGE, true)->SetText(Text(L"UIIT_MSG_TC_JOIN_ERROR_DUPLE"));
    }
}
