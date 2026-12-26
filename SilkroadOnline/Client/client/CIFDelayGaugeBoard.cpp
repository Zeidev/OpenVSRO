#include "CIFDelayGaugeBoard.h"
#include "CIFDelayInfo.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "SDisplayConfig.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIFCOSManager.h"
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EEC1A8 (registered at 0xD71B50): "CIFDelayGaugeBoard", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFDelayGaugeBoardRuntimeClass("CIFDelayGaugeBoard", CIFDelayGaugeBoard::CreateObject,
                                                   CIFDelayGaugeBoard::DestroyObject, &g_CIFWndRuntimeClass,
                                                   sizeof(CIFDelayGaugeBoard), 0);


namespace
{
    const int   WND_COS_MANAGER  = 39;      // CGInterface window: CIFCOSManager (0x799360)

    const int   GAUGE_WIDTH      = 192;     // a CIFDelayInfo (control id 100 + kind)
    const int   GAUGE_HEIGHT     = 36;
    const int   GAUGE_ID_BASE    = 100;
    const int   GAUGE_SPACING    = 38;      // the gauges stack upwards from the board's rect
    const int   GAUGE_FIRST_Y    = 76;

    const int   BOARD_X_800      = 405;     // an 800-wide screen
    const int   BOARD_BOTTOM     = 165;     // the board's top above the screen bottom
    const int   BOARD_BOTTOM_COS = 198;     // ... with the COS bar shown

    const char* const s_szGaugeWindowPicture = "interface\\ifcommon\\com_casting_window.ddj";
}

// 0x7B0C80
CIFDelayGaugeBoard::CIFDelayGaugeBoard()   // : CIFWnd() (0x654520)
{
    m_bCasting       = 0;
    m_bConsumeMouse  = 0;   // the board itself lets the mouse through
    m_nLayoutOffsetX = 0;
    m_dwSilkMallArg  = 0;
}

// 0x7B0B40 (scalar deleting 0x7B0C20)
CIFDelayGaugeBoard::~CIFDelayGaugeBoard()
{
    m_bCasting = 0;
    m_delays.clear();
    // m_delays' head node freed by the member; ~CIFWnd (0x653720) - implicit.
}

// 0x7B0D10
CIFDelayGaugeBoard* CIFDelayGaugeBoard::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFDelayGaugeBoard));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFDelayGaugeBoard();
}

// 0x7B0730
void CIFDelayGaugeBoard::DestroyObject(CIFDelayGaugeBoard* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFDelayGaugeBoard();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B0B90)
void* CIFDelayGaugeBoard::GetClassMetadataAddress()
{
    return &g_CIFDelayGaugeBoardRuntimeClass;
}

// slot 1 (0x7B0BB0): the dword at record+0x0C (0xEEC1B4).
INT_PTR CIFDelayGaugeBoard::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFDelayGaugeBoardRuntimeClass.pParent;
}

// slot 10 (0x7B0760)
char CIFDelayGaugeBoard::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 12 (0x7B0770)
void CIFDelayGaugeBoard::UpdateChildrenAndOrder()
{
}

// 0x7B1300
void CIFDelayGaugeBoard::ClearDelays()
{
    for ( DelayList::iterator it = m_delays.begin(); it != m_delays.end(); ++it )
        CGWnd::ScheduleWindowDelete(*it);
    m_delays.clear();
    m_bCasting = 0;
}

// 0x7B1380
DWORD CIFDelayGaugeBoard::GetOperationIdByType(BYTE byKind)
{
    for ( DelayList::iterator it = m_delays.begin(); it != m_delays.end(); ++it )
    {
        if ( (*it)->GetDelayKind() == byKind )
            return (*it)->m_dwArg;
    }
    return 0;
}

// 0x7B1470
void CIFDelayGaugeBoard::LayoutDelays()
{
    const SDisplayConfig* pDisplay = GetCurrentDisplayConfig();
    // 800 x 600 (the original compares the width with both, so this placement is never taken).
    if ( pDisplay->nScreenWidth == 800 && pDisplay->nScreenHeight == 600
         && static_cast<CIFCOSManager*>(g_pCGInterface->m_windows.FindValueByKey(WND_COS_MANAGER, true))->GetActiveCOSControlState() )
    {
        MoveTo(BOARD_X_800, pDisplay->nScreenHeight - BOARD_BOTTOM_COS);
    }
    else if ( pDisplay->nScreenWidth == 800 )
    {
        MoveTo(BOARD_X_800, pDisplay->nScreenHeight - BOARD_BOTTOM);
    }
    else
    {
        MoveTo((pDisplay->nScreenWidth - GAUGE_WIDTH) / 2, pDisplay->nScreenHeight - BOARD_BOTTOM);
    }

    RECT rcBoard;
    GetRect(&rcBoard);
    int nOffsetY = GAUGE_FIRST_Y;
    for ( DelayList::reverse_iterator it = m_delays.rbegin(); it != m_delays.rend(); ++it )
    {
        (*it)->MoveTo(rcBoard.left, rcBoard.top + nOffsetY);
        nOffsetY -= GAUGE_SPACING;
    }
}

// 0x7B15A0
void CIFDelayGaugeBoard::AddDelay(BYTE byKind, DWORD dwArg, DWORD dwSeconds, int nSilkMallArg)
{
    for ( DelayList::iterator it = m_delays.begin(); it != m_delays.end(); ++it )
    {
        if ( (*it)->GetDelayKind() == byKind )
        {
            CGWnd::ScheduleWindowDelete(*it);
            m_delays.erase(it);
            break;
        }
    }

    RECT rcGauge = { 0, 0, GAUGE_WIDTH, GAUGE_HEIGHT };   // {x, y, cx, cy}
    CIFDelayInfo* pGauge = static_cast<CIFDelayInfo*>(
        CGWnd::CreateWnd(this, &g_CIFDelayInfoRuntimeClass, &rcGauge, byKind + GAUGE_ID_BASE, 0));
    pGauge->SetPrimaryTextureName(LString(s_szGaugeWindowPicture), 0, 0);
    pGauge->SetupByType(byKind, dwArg, dwSeconds);
    m_delays.push_back(pGauge);

    switch ( byKind )
    {
    case CIFDelayInfo::DELAY_OPERATION:
    case CIFDelayInfo::DELAY_TARGETING:
        m_bCasting = 1;
        break;
    case CIFDelayInfo::DELAY_SILK_MALL:
        m_dwSilkMallArg = nSilkMallArg;
        m_bCasting = 1;
        break;
    }
    LayoutDelays();
}

// 0x7B1740
void CIFDelayGaugeBoard::RemoveDelay(BYTE byKind)
{
    for ( DelayList::iterator it = m_delays.begin(); it != m_delays.end(); ++it )
    {
        if ( (*it)->GetDelayKind() == byKind )
        {
            CGWnd::ScheduleWindowDelete(*it);
            m_delays.erase(it);
            break;
        }
    }

    if ( byKind == CIFDelayInfo::DELAY_OPERATION || byKind == CIFDelayInfo::DELAY_TARGETING )
    {
        m_bCasting = 0;
    }
    else if ( byKind == CIFDelayInfo::DELAY_SILK_MALL )
    {
        m_bCasting = 0;
        m_dwSilkMallArg = 0;
    }
    LayoutDelays();
}

// 0x7B1800
void CIFDelayGaugeBoard::OnDelayExpired(BYTE byKind)
{
    // The kind is read back from the gauge found (the last one looked at when none matches).
    CIFDelayInfo* pGauge = NULL;
    for ( DelayList::iterator it = m_delays.begin(); it != m_delays.end(); ++it )
    {
        pGauge = *it;
        if ( pGauge->GetDelayKind() == byKind )
            break;
    }

    switch ( pGauge->GetDelayKind() )
    {
    case CIFDelayInfo::DELAY_OPERATION:
    case CIFDelayInfo::DELAY_SILK_MALL:
        RemoveDelay(byKind);
        break;
    case CIFDelayInfo::DELAY_TARGETING:
        RemoveDelay(byKind);
        g_pCGInterface->SendUseItemPacket(g_pCGInterface->GetTargetingContext(), -1, -1);
        g_pCGInterface->ClearTargetHighlights();
        g_pCGInterface->SetTargetingMode(0);
        break;
    }
}
