#include "CIFTimerWnd.h"
#include "CICPlayer.h"                          // g_pLocalPlayer (0x00EEF5EC)
#include "CGEffSoundBody.h"                     // g_pSoundBody (0x0110AAD8): PlayOneShotSound
#include "CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0)
#include "SGWndRuntimeClass.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // sprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7B20 (registered at 0xD65EF0): "CIFTimerWnd", sizeof 0x3AC, base CIFWnd.
SGWndRuntimeClass g_CIFTimerWndRuntimeClass("CIFTimerWnd",
                                            CIFTimerWnd::CreateObject,
                                            CIFTimerWnd::DestroyObject,
                                            &g_CIFWndRuntimeClass,
                                            sizeof(CIFTimerWnd), 0);

// 0xD8A544: the CIFTimerWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFTimerWnd, CIFWnd)
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\iftimerwnd.txt";
    const char* const s_szDigitFormat   = "interface\\timer\\timer_%d.ddj";
    const char* const s_szGoFormat      = "interface\\gngwc\\go_0%d.ddj";
    const char* const s_szTickSound     = "prim\\snd\\ui\\countdown.wav";
    const char* const s_szStartSound    = "prim\\snd\\ui\\countstart.wav";
    const char* const s_szEndSound      = "prim\\snd\\ui\\countend.wav";

    enum
    {
        CONTROL_MINUTE_TENS = 1,
        CONTROL_MINUTE_ONES = 2,
        CONTROL_COLON       = 3,
        CONTROL_SECOND_TENS = 4,
        CONTROL_SECOND_ONES = 5,
        CONTROL_STAGE_GO    = 11,
        CONTROL_STAGE_START = 12,
        CONTROL_STAGE_END   = 13,

        TIMER_TICK          = 1,      // redraws the time every second
        TIMER_HIDE_STAGE    = 2,      // hides the stage pictures
        TIMER_INTERVAL      = 1000,

        COUNTDOWN_MODE_RED  = 2,      // m_byCountdownMode
        COUNTDOWN_RED_MS    = 60000,  // the last minute
        COUNTDOWN_TICK_SECS = 5,      // a tick sound every 5 seconds
        STAGE_SECONDS       = 4000,   // the start delay shows its seconds below this

        STAGE_DELAY         = 1,
        STAGE_START         = 2,
        STAGE_END           = 3,

        DIGIT_COLOR_RED     = 0xFFFF0000
    };

    const float kSoundScale = 1.0f;
}

// 0x566170
CIFTimerWnd::CIFTimerWnd()   // : CIFWnd() (0x654520)
{
    m_dwRemaining = 0;
    m_bDigitsRed = 0;
    m_bTicking = 0;
    m_bDelayPending = 0;
    m_byState = STATE_STOPPED;
    m_byCountdownMode = 1;
}

// 0x5661D0 (scalar deleting 0x566350): the timers are killed, then ~CIFWnd (0x653720).
CIFTimerWnd::~CIFTimerWnd()
{
    KillTimer(TIMER_TICK);
}

// 0x5662E0
CIFTimerWnd* CIFTimerWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTimerWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTimerWnd();
}

// 0x566130
void CIFTimerWnd::DestroyObject(CIFTimerWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTimerWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5661C0)
void* CIFTimerWnd::GetClassMetadataAddress()
{
    return &g_CIFTimerWndRuntimeClass;
}

// slot 1 (0x5662D0): the dword at record+0x0C (0xEE7B2C).
INT_PTR CIFTimerWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTimerWndRuntimeClass.pParent;
}

// slot 3 (0x566160)
void* CIFTimerWnd::GetSharedDispatchMetadata()
{
    return &g_CIFTimerWndMessageMap;
}

// slot 5 (0x566D40)
void CIFTimerWnd::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_TICK )
    {
        if ( m_dwRemaining < m_dwDuration )
            UpdateTimeDisplay();
        if ( m_dwRemaining == 0 )
        {
            m_bTicking = 0;
            ShowCountdownStage(STAGE_END);
            KillTimer(TIMER_TICK);
            m_byState = STATE_STOPPED;
            AddTimer(TIMER_HIDE_STAGE, TIMER_INTERVAL);
        }
    }
    else if ( dwTimerId == TIMER_HIDE_STAGE )
    {
        m_pStageGo->SetVisible(0);
        m_pStageStart->SetVisible(0);
        m_pStageEnd->SetVisible(0);
        KillTimer(TIMER_HIDE_STAGE);
    }
}

// slot 10 (0x5664C0): CIFWnd's OnCreate is not called.
char CIFTimerWnd::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    m_pMinuteTens = m_resource.FindValueByKey(CONTROL_MINUTE_TENS, true);
    m_pMinuteOnes = m_resource.FindValueByKey(CONTROL_MINUTE_ONES, true);
    m_pColon      = m_resource.FindValueByKey(CONTROL_COLON, true);
    m_pSecondTens = m_resource.FindValueByKey(CONTROL_SECOND_TENS, true);
    m_pSecondOnes = m_resource.FindValueByKey(CONTROL_SECOND_ONES, true);
    m_pStageGo    = m_resource.FindValueByKey(CONTROL_STAGE_GO, true);
    m_pStageStart = m_resource.FindValueByKey(CONTROL_STAGE_START, true);
    m_pStageEnd   = m_resource.FindValueByKey(CONTROL_STAGE_END, true);
    m_pStageGo->SetVisible(0);
    m_pStageStart->SetVisible(0);
    m_pStageEnd->SetVisible(0);
    return 1;
}

// slot 12 (0x566DE0): CIFWnd's UpdateChildrenAndOrder is not called.
void CIFTimerWnd::UpdateChildrenAndOrder()
{
    if ( m_dwRemaining && m_bTicking )
    {
        const int nRemaining = (int)m_dwRemaining - (int)g_dwElapsedTime;
        m_dwRemaining = nRemaining <= 0 ? 0 : nRemaining;
    }
    if ( m_dwStartDelay && m_bDelayPending )
    {
        const DWORD dwOldDelay = m_dwStartDelay;
        const int nDelay = (int)dwOldDelay - (int)g_dwElapsedTime;
        const DWORD dwDelay = nDelay <= 0 ? 0 : nDelay;
        m_dwStartDelay = dwDelay;
        if ( dwDelay <= 1000 )
        {
            m_bDelayPending = 0;
            m_dwStartDelay = 0;
            ShowCountdownStage(STAGE_START);
            AddTimer(TIMER_HIDE_STAGE, TIMER_INTERVAL);
            m_bTicking = 1;
            UpdateTimeDisplay();
            AddTimer(TIMER_TICK, TIMER_INTERVAL);
        }
        else if ( dwDelay < STAGE_SECONDS && dwOldDelay / 1000 != dwDelay / 1000 )
        {
            ShowCountdownStage(STAGE_DELAY);
        }
    }
}

// 0x566240
void CIFTimerWnd::SetTimeRange(DWORD dwDuration, DWORD dwDelay)
{
    m_dwRemaining = dwDelay + dwDuration;
    m_dwDuration = dwDelay + dwDuration;
    m_dwStartDelay = dwDelay;
}

// 0x566270
char CIFTimerWnd::GetRemainingTime(DWORD* pdwRemaining)
{
    if ( m_byState == STATE_STOPPED )
        return 0;
    *pdwRemaining = m_dwRemaining;
    return 1;
}

// 0x5662A0
BYTE CIFTimerWnd::GetTimerState()
{
    return m_byState;
}

// 0x5662B0
void CIFTimerWnd::SetCountdownMode(BYTE byMode)
{
    m_byCountdownMode = byMode;
}

// 0x566970
char CIFTimerWnd::Start()
{
    if ( m_byState == STATE_RUNNING )
        return 0;
    const bool bNoDelay = (m_dwStartDelay == 0);
    m_byState = STATE_RUNNING;
    m_bTicking = 1;
    if ( bNoDelay )
    {
        AddTimer(TIMER_TICK, TIMER_INTERVAL);
        UpdateTimeDisplay();
    }
    else
    {
        m_bDelayPending = 1;
    }
    return 1;
}

// 0x5669C0
char CIFTimerWnd::Stop()
{
    if ( m_byState == STATE_STOPPED )
        return 0;
    if ( m_bDelayPending )
    {
        m_bDelayPending = 0;
        m_dwStartDelay = 0;
        m_pStageGo->SetVisible(0);
        m_pStageStart->SetVisible(0);
        m_pStageEnd->SetVisible(0);
        KillTimer(TIMER_HIDE_STAGE);
    }
    m_byState = STATE_STOPPED;
    m_bTicking = 0;
    KillTimer(TIMER_TICK);
    m_dwRemaining = 0;
    UpdateTimeDisplay();
    return 1;
}

// 0x566ED0
void CIFTimerWnd::StopTimer()
{
    Stop();
    if ( m_bDelayPending )
    {
        m_bDelayPending = 0;
        m_dwStartDelay = 0;
        ShowCountdownStage(STAGE_END);
        AddTimer(TIMER_HIDE_STAGE, TIMER_INTERVAL);
    }
}

// 0x5665D0
void CIFTimerWnd::UpdateTimeDisplay()
{
    char szTexture[256];

    const DWORD dwTotalSeconds = m_dwRemaining / 1000;
    const DWORD dwMinutes = dwTotalSeconds / 60;
    const DWORD dwSeconds = dwTotalSeconds % 60;

    const DWORD dwMinuteTens = dwMinutes / 10;
    sprintf_s(szTexture, sizeof(szTexture), s_szDigitFormat, dwMinuteTens);
    m_pMinuteTens->SetPrimaryTextureName(LString(szTexture), 0, 0);
    sprintf_s(szTexture, sizeof(szTexture), s_szDigitFormat, dwMinutes - 10 * dwMinuteTens);
    m_pMinuteOnes->SetPrimaryTextureName(LString(szTexture), 0, 0);
    const DWORD dwSecondTens = dwSeconds / 10;
    sprintf_s(szTexture, sizeof(szTexture), s_szDigitFormat, dwSecondTens);
    m_pSecondTens->SetPrimaryTextureName(LString(szTexture), 0, 0);
    sprintf_s(szTexture, sizeof(szTexture), s_szDigitFormat, dwSeconds - 10 * dwSecondTens);
    m_pSecondOnes->SetPrimaryTextureName(LString(szTexture), 0, 0);

    if ( m_byCountdownMode != COUNTDOWN_MODE_RED )
        return;

    if ( m_dwRemaining < COUNTDOWN_RED_MS )
    {
        if ( !m_bDigitsRed )
        {
            m_dwSavedColor = m_pMinuteTens->m_textureFactorColor;
            m_bDigitsRed = 1;
            m_pMinuteTens->m_textureFactorColor = DIGIT_COLOR_RED;
            m_pMinuteOnes->m_textureFactorColor = DIGIT_COLOR_RED;
            m_pColon->m_textureFactorColor = DIGIT_COLOR_RED;
            m_pSecondTens->m_textureFactorColor = DIGIT_COLOR_RED;
            m_pSecondOnes->m_textureFactorColor = DIGIT_COLOR_RED;
        }
        if ( dwSeconds && dwSeconds % COUNTDOWN_TICK_SECS == 0 && g_pLocalPlayer )
        {
            g_pSoundBody->PlayOneShotSound(LString(s_szTickSound),
                                           reinterpret_cast<const Vector3*>(&g_pLocalPlayer->m_vWorldPos),
                                           kSoundScale);
        }
    }
    if ( m_dwRemaining == 0 )
    {
        m_pMinuteTens->m_textureFactorColor = m_dwSavedColor;
        m_pMinuteOnes->m_textureFactorColor = m_dwSavedColor;
        m_pColon->m_textureFactorColor = m_dwSavedColor;
        m_pSecondTens->m_textureFactorColor = m_dwSavedColor;
        m_pSecondOnes->m_textureFactorColor = m_dwSavedColor;
        m_bDigitsRed = 0;
    }
}

// 0x566A50
void CIFTimerWnd::ShowCountdownStage(BYTE byStage)
{
    const int nScreenWidth = GetCurrentDisplayConfig()->nScreenWidth;
    const int nScreenHeight = GetCurrentDisplayConfig()->nScreenHeight;
    RECT rcClient;

    m_pStageGo->SetVisible(0);
    m_pStageStart->SetVisible(0);
    m_pStageEnd->SetVisible(0);

    CIFWnd* pStage = NULL;
    switch ( byStage )
    {
    case STAGE_DELAY:
        if ( m_dwStartDelay / 1000 )
        {
            char szTexture[256];
            sprintf_s(szTexture, sizeof(szTexture), s_szGoFormat, m_dwStartDelay / 1000);
            m_pStageGo->SetPrimaryTextureName(LString(szTexture), 0, 0);
            pStage = m_pStageGo;
        }
        break;
    case STAGE_START:
        pStage = m_pStageStart;
        break;
    case STAGE_END:
        pStage = m_pStageEnd;
        break;
    }
    if ( !pStage )
        return;

    pStage->GetClientAreaRect(&rcClient);
    pStage->MoveTo((nScreenWidth - rcClient.right) / 2, (nScreenHeight - rcClient.bottom) / 2);
    pStage->AddToTopLevelList();
    pStage->SetVisible(1);

    if ( byStage == STAGE_START )
    {
        if ( g_pLocalPlayer && g_pSoundBody )
            g_pSoundBody->PlayOneShotSound(LString(s_szStartSound),
                                           reinterpret_cast<const Vector3*>(&g_pLocalPlayer->m_vWorldPos),
                                           kSoundScale);
    }
    else if ( byStage == STAGE_END )
    {
        if ( g_pLocalPlayer && g_pSoundBody )
            g_pSoundBody->PlayOneShotSound(LString(s_szEndSound),
                                           reinterpret_cast<const Vector3*>(&g_pLocalPlayer->m_vWorldPos),
                                           kSoundScale);
    }
}
