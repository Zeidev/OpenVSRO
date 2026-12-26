#include "CIFTimeDrivenWnd.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "STimerEntry.h"                        // CObjChild::s_pCurrentTimer
#include "SGWndRuntimeClass.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwFrameTime (0x0110F800)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE75A4 (registration call 0xD652D0): "CIFTimeDrivenWnd", sizeof 0x7D4, base CIFFrame.
SGWndRuntimeClass g_CIFTimeDrivenWndRuntimeClass("CIFTimeDrivenWnd", CIFTimeDrivenWnd::CreateObject,
                                                 CIFTimeDrivenWnd::DestroyObject, &g_CIFFrameRuntimeClass,
                                                 sizeof(CIFTimeDrivenWnd), 0);

// 0xD82448: the CIFTimeDrivenWnd message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFTimeDrivenWnd, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFTimeDrivenWnd::OnTimeExpired)   // 0x4F6EE0
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFTimeDrivenWnd::OnTimeExpired)   // 0x4F6EF0
END_MSGMAP()

CIFTimeDrivenWnd* CIFTimeDrivenWnd::s_pInstance = NULL;   // 0xEE75A0

namespace
{
    const char* const s_szLayout     = "resinfo\\iftimedrivenwnd.txt";
    const char* const s_szFramePath  = "interface\\frame\\mframe_wnd_";

    const wchar_t* const s_szSecondsFormat = L"%d%s%s";          // 0xD82504
    const wchar_t* const s_szMinutesFormat = L"%d%s%d%s%s";      // 0xD824D0 holds "%d%s%s%s%s"
    const wchar_t* const s_szSecondKey     = L"PARAM_SECOND";    // 0xD82514
    const wchar_t* const s_szMinuteKey     = L"PARAM_MINUTE";    // 0xD824E8

    const DWORD COUNTDOWN_PERIOD_MS = 1000;
    const DWORD MS_PER_MINUTE       = 60000;
}

// 0x4F7800
CIFTimeDrivenWnd::CIFTimeDrivenWnd()   // : CIFFrame() (0x8151E0)
{
    m_dwRemainingMs = 0;
    // m_strText: empty - constructed by the member.
}

// 0x4F7870 (scalar deleting 0x4F79F0)
CIFTimeDrivenWnd::~CIFTimeDrivenWnd()
{
    // m_strText freed by the member; ~CIFFrame (0x815210) - implicit.
}

// 0x4F7980
CIFTimeDrivenWnd* CIFTimeDrivenWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTimeDrivenWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTimeDrivenWnd();
}

// 0x4F6E80
void CIFTimeDrivenWnd::DestroyObject(CIFTimeDrivenWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTimeDrivenWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x4F7840)
void* CIFTimeDrivenWnd::GetClassMetadataAddress()
{
    return &g_CIFTimeDrivenWndRuntimeClass;
}

// slot 1 (0x4F7860): the dword at record+0x0C (0xEE75B0).
INT_PTR CIFTimeDrivenWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTimeDrivenWndRuntimeClass.pParent;
}

// slot 3 (0x4F6EB0)
void* CIFTimeDrivenWnd::GetSharedDispatchMetadata()
{
    return &g_CIFTimeDrivenWndMessageMap;
}

// slot 43 (0x4F6EC0)
char CIFTimeDrivenWnd::CloseWindow()
{
    CIFWnd::CloseWindow();
    CGWnd::ScheduleWindowDelete(s_pInstance);
    s_pInstance = NULL;
    return 1;
}

// 0x4F6EE0 (the message-map entry 0x4F6EF0 is the same jump to slot 43)
void CIFTimeDrivenWnd::OnTimeExpired()
{
    CloseWindow();
}

// slot 10 (0x4F7CE0)
char CIFTimeDrivenWnd::OnCreate(int nParam)
{
    if ( s_pInstance )
        s_pInstance->CloseWindow();
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.FindValueByKey(CONTROL_BUTTON_1, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_BUTTON_2, true)->SetVisible(0);
    s_pInstance = this;
    return 1;
}

// 0x4F6F00
void CIFTimeDrivenWnd::EnsureCountdownTimer()
{
    if ( !HasTimer(TIMER_COUNTDOWN) )
        AddTimer(TIMER_COUNTDOWN, COUNTDOWN_PERIOD_MS);
}

// slot 5 (0x4F7690)
void CIFTimeDrivenWnd::OnTimer(DWORD dwTimerId)
{
    const DWORD dwElapsed = g_dwFrameTime - CObjChild::s_pCurrentTimer->dwLastFireTime;
    if ( dwTimerId == TIMER_COUNTDOWN )
    {
        m_dwRemainingMs = m_dwRemainingMs >= dwElapsed ? m_dwRemainingMs - dwElapsed : 0;
        UpdateTimeText();
    }
    if ( !m_dwRemainingMs )
    {
        m_dwRemainingMs = 0;
        OnTimeExpired();
    }
}

// 0x4F74F0
void CIFTimeDrivenWnd::UpdateTimeText()
{
    wchar_t szText[256];
    // Flag bit 0 chooses the seconds (the original tests m_dwFlags | 1, always true).
    if ( m_dwFlags & 1 )
    {
        swprintf_s(szText, 256, s_szSecondsFormat, m_dwRemainingMs / 1000,
                   g_TextStringManager.GetText(s_szSecondKey)->c_str(), m_strText.c_str());
    }
    else
    {
        swprintf_s(szText, 256, s_szMinutesFormat, m_dwRemainingMs / MS_PER_MINUTE,
                   g_TextStringManager.GetText(s_szMinuteKey)->c_str(), m_dwRemainingMs / 1000 % 60,
                   g_TextStringManager.GetText(s_szSecondKey)->c_str(), m_strText.c_str());
    }
    m_resource.FindValueByKey(CONTROL_TEXT, true)->SetText(szText);
}

// 0x4F7D80
void CIFTimeDrivenWnd::UpdateLayout()
{
    BYTE byButtons = 0;
    SIZE sizeButton;
    m_resource.FindValueByKey(CONTROL_BUTTON_1, true)->GetSize(&sizeButton);
    POINT ptButton;
    m_resource.FindValueByKey(CONTROL_BUTTON_1, true)->GetPosition(&ptButton);   // read, not used
    LoadFrameTextures(LString(s_szFramePath));
    if ( m_resource.FindValueByKey(CONTROL_BUTTON_1, true)->IsVisible() )
        byButtons = 1;
    if ( m_resource.FindValueByKey(CONTROL_BUTTON_2, true)->IsVisible() )
        ++byButtons;

    // The text takes its own size; the content is at least as wide as the buttons.
    CIFWnd* pText = m_resource.FindValueByKey(CONTROL_TEXT, true);
    const int nTextWidth  = pText->m_fontTexture.GetTextWidth();
    const int nTextHeight = pText->m_fontTexture.GetTextHeight();
    pText->SetExtentAlias(nTextWidth, nTextHeight);
    int nWidth = nTextWidth;
    if ( byButtons > 1 && sizeButton.cx * byButtons + 100 > nWidth )
        nWidth = sizeButton.cx * byButtons + 100;
    const int nHeight = byButtons ? nTextHeight + sizeButton.cy + 70 : nTextHeight + 50;

    m_resource.FindValueByKey(CONTROL_FRAME_12, true)->SetExtentAlias(nWidth + 65, nHeight - 30);
    SetExtentAlias(nWidth + 100, nHeight + 20);
    pText->MoveTo((nWidth - nTextWidth + 100) / 2, 50);
    pText->MoveTo((nWidth - nTextWidth + 100) / 2, 50);

    CIFWnd* pFrame15 = m_resource.FindValueByKey(CONTROL_FRAME_15, true);
    pFrame15->SetExtentAlias(nWidth + 75, 20);
    pFrame15->TranslateSubtree(0, -25);
    CIFWnd* pFrame16 = m_resource.FindValueByKey(CONTROL_FRAME_16, true);
    pFrame16->SetExtentAlias(nWidth + 90, 30);
    pFrame16->TranslateSubtree(-6, -30);
}

// 0x4F8010
void CIFTimeDrivenWnd::SetCountdown(DWORD dwMs, DWORD dwFlags, const LWString* pText)
{
    m_dwRemainingMs = dwMs;
    m_dwFlags = dwFlags;
    m_strText.assign(pText->c_str());
    if ( m_dwFlags & FLAG_BUTTON_2 )
        m_resource.FindValueByKey(CONTROL_BUTTON_2, true)->SetVisible(1);
    if ( m_dwFlags & FLAG_BUTTON_1 )
        m_resource.FindValueByKey(CONTROL_BUTTON_1, true)->SetVisible(1);
    UpdateTimeText();
    UpdateLayout();
}
