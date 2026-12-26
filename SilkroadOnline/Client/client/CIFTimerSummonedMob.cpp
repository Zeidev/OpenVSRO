#include "CIFTimerSummonedMob.h"
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC288 (registered at 0xD71EB0): "CIFTimerSummonedMob", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFTimerSummonedMobRuntimeClass("CIFTimerSummonedMob", CIFTimerSummonedMob::CreateObject, CIFTimerSummonedMob::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFTimerSummonedMob), 0);

namespace
{
    const int   TIME_WIDTH         = 41;
    const int   TIME_HEIGHT        = 17;
    const int   TIME_FONT          = 4;
    const int   TEXT_MASK_SLOT     = 5;
    const DWORD BLINK_START        = 60;        // seconds left when the blinking starts
    const DWORD BLINK_INTERVAL     = 300;       // ms
    const DWORD SECOND_INTERVAL    = 1000;      // ms
    const DWORD COLOR_BLINK_RED    = 0xFFFF0000;
    const DWORD COLOR_NORMAL       = 0xFFFFFFA0;
}

// 0x7BC3E0
CIFTimerSummonedMob::CIFTimerSummonedMob()   // : CIFWnd() (0x654520)
{
    m_nSecondsLeft = -1;
    m_bBlinkRed    = false;
    m_pTimeText    = NULL;
}

// 0x7BC430: ~CIFWnd (0x653720).
CIFTimerSummonedMob::~CIFTimerSummonedMob()
{
}

// 0x7BC5E0
CIFTimerSummonedMob* CIFTimerSummonedMob::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTimerSummonedMob));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTimerSummonedMob();
}

// 0x7BC3C0
void CIFTimerSummonedMob::DestroyObject(CIFTimerSummonedMob* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTimerSummonedMob();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7BC420)
void* CIFTimerSummonedMob::GetClassMetadataAddress()
{
    return &g_CIFTimerSummonedMobRuntimeClass;
}

// slot 1 (0x7BC5D0): the dword at record+0x0C.
INT_PTR CIFTimerSummonedMob::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTimerSummonedMobRuntimeClass.pParent;
}

// slot 5 (0x7BC670)
void CIFTimerSummonedMob::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_SECOND )
    {
        if ( --m_nSecondsLeft < 0 )
        {
            m_nSecondsLeft = -1;
            CloseWindow();
            return;
        }
        if ( m_nSecondsLeft <= (int)BLINK_START && !HasTimer(TIMER_BLINK) )
            AddTimer(TIMER_BLINK, BLINK_INTERVAL);
        RefreshTimeText();
    }
    else if ( dwTimerId == TIMER_BLINK )
    {
        m_bBlinkRed = !m_bBlinkRed;
        m_pTimeText->FontTexture().SetAllColorSlots(m_bBlinkRed ? COLOR_BLINK_RED : COLOR_NORMAL);
    }
}

// slot 10 (0x7BC450)
char CIFTimerSummonedMob::OnCreate(int /*nParam*/)
{
    const RECT rcNoMargins = { 0, 0, 0, 0 };
    const RECT rcTime = { 0, 0, TIME_WIDTH, TIME_HEIGHT };   // x, y, cx, cy
    m_pTimeText = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcTime, CONTROL_TIME, 0));
    m_pTimeText->SetClientMargins(&rcNoMargins);
    m_pTimeText->SetFontHandle(g_pMainFrame->GetFontHandle(TIME_FONT));
    m_pTimeText->FontTexture().AddMaskSlot(TEXT_MASK_SLOT, 1);
    m_pTimeText->FontTexture().AddMaskSlot(TEXT_MASK_SLOT, 2);
    m_pTimeText->SetLayoutValue1(1);
    m_pTimeText->SetLayoutValue2(1);
    m_pTimeText->SetVisible(1);
    return 1;
}

// slot 43 (0x7BC540)
char CIFTimerSummonedMob::CloseWindow()
{
    KillTimer(TIMER_SECOND);
    KillTimer(TIMER_BLINK);
    g_pCGInterface->ShowSummonedMobTimer(0, 0);
    return 1;
}

// 0x7BC570
void CIFTimerSummonedMob::RefreshTimeText()
{
    if ( m_pTimeText )
        m_pTimeText->SetText(FormatToStaticWString(L"%d:%0.2d", m_nSecondsLeft / 60, m_nSecondsLeft % 60));
}

// 0x7BC710
void CIFTimerSummonedMob::StartCountdown(int nSeconds)
{
    m_nSecondsLeft = nSeconds;
    m_bBlinkRed = false;
    RefreshTimeText();
    m_pTimeText->FontTexture().SetAllColorSlots(COLOR_NORMAL);
    AddTimer(TIMER_SECOND, SECOND_INTERVAL);
    KillTimer(TIMER_BLINK);
}
