#include "CIFStateSlot.h"
#include "CIFStatic.h"
#include "CIFGauge.h"
#include "CIFMagicStateBoard.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CRStateMgr.h"                         // g_RStateMgr
#include "IFDrawHelpers.h"                      // CalculateAtlasCoordinates, IFDraw::DrawQuadFan
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC948 (registered at 0xD73C80): "CIFStateSlot", sizeof 0x398, base CIFWnd.
SGWndRuntimeClass g_CIFStateSlotRuntimeClass("CIFStateSlot", CIFStateSlot::CreateObject,
                                             CIFStateSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFStateSlot), 0);

namespace
{
    const char* const s_szAdmittanceBack = "icon\\stateodd\\s_admittance_back.ddj";
    const char* const s_szAdmittanceIcon = "icon\\stateodd\\s_admittance_icon.ddj";
    const char* const s_szFrameAtlas     = "interface\\ifcommon\\window_all.ddj";

    // The disappear effect atlas: 512 x 64 pixels of 50 x 52 cells, 9 frames.
    const float EFFECT_ATLAS_WIDTH  = 512.0f;
    const float EFFECT_ATLAS_HEIGHT = 64.0f;
    const int   EFFECT_CELL_WIDTH   = 50;
    const int   EFFECT_CELL_HEIGHT  = 52;
    const BYTE  EFFECT_FRAME_COUNT  = 9;
    const BYTE  EFFECT_FADE_FRAME   = 4;
    const BYTE  EFFECT_FADE_STEP    = 85;
    const DWORD EFFECT_FRAME_MS     = 100;
    const int   GAUGE_HEIGHT        = 4;
    const int   FRAME_BORDER        = 2;

    // The cells of window_all.ddj framing a slot (u left / right, v bottom).
    const float FRAME_U_LEFT      = 0.93164003f;
    const float FRAME_U_RIGHT     = 0.95507801f;
    const float FRAME_ALT_U_LEFT  = 0.95605397f;
    const float FRAME_ALT_U_RIGHT = 0.97949201f;
    const float FRAME_V_BOTTOM    = 0.052733999f;

    // Show the effect's atlas cell nFrame.
    void ShowEffectFrame(CIFStatic* pEffect, int nFrame)
    {
        float afTopLeft[2], afTopRight[2], afBottomRight[2], afBottomLeft[2];
        CalculateAtlasCoordinates(EFFECT_ATLAS_WIDTH, EFFECT_ATLAS_HEIGHT, (float)EFFECT_CELL_WIDTH,
                                  (float)EFFECT_CELL_HEIGHT, nFrame, 0, afTopLeft, afTopRight,
                                  afBottomRight, afBottomLeft);
        pEffect->SetUVRect(afTopLeft[0], afTopLeft[1], afTopRight[0], afTopRight[1],
                           afBottomRight[0], afBottomRight[1], afBottomLeft[0], afBottomLeft[1]);
    }
}

// 0x8064F0
CIFStateSlot::CIFStateSlot()   // : CIFWnd() (0x654520)
    : m_bAdmittance(0)
    , m_nIconWidth(0)
    , m_nIconHeight(0)
    , m_pIcon(NULL)
    , m_pFrame(NULL)
    , m_pGauge(NULL)
    , m_pSecondGauge(NULL)
    , m_pAdmittanceBack(NULL)
    , m_pAdmittanceIcon(NULL)
{
    // The effect pointer and the effect bytes are left to OnCreate / SetEffectTexture.
    m_bConsumeMouse = FALSE;
}

// 0x806A90 (scalar deleting 0x806D30): the effect window, the admittance pictures, then ~CIFWnd
// (0x653720).
CIFStateSlot::~CIFStateSlot()
{
    if ( m_pEffect )
        CGWnd::ScheduleWindowDelete(m_pEffect);
    if ( m_pAdmittanceBack )
        ReleaseCachedTextureByName(LString(s_szAdmittanceBack));
    if ( m_pAdmittanceIcon )
        ReleaseCachedTextureByName(LString(s_szAdmittanceIcon));
}

// 0x806720
CIFStateSlot* CIFStateSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStateSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStateSlot();
}

// 0x8064D0
void CIFStateSlot::DestroyObject(CIFStateSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStateSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x806550)
void* CIFStateSlot::GetClassMetadataAddress()
{
    return &g_CIFStateSlotRuntimeClass;
}

// slot 1 (0x806710): the dword at record+0x0C (0xEEC954).
INT_PTR CIFStateSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStateSlotRuntimeClass.pParent;
}

// slot 5 (0x806790)
void CIFStateSlot::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_EFFECT )
        return;
    ShowEffectFrame(m_pEffect, ++m_byEffectFrame);
    if ( m_byEffectFrame == EFFECT_FRAME_COUNT )
    {
        m_byEffectState = EFFECT_STATE_DONE;
        m_pEffect->SetVisible(0);
        m_byEffectFrame = 0;
        KillTimer(TIMER_EFFECT);
    }
    else if ( m_byEffectFrame >= EFFECT_FADE_FRAME )
    {
        SetAlpha(m_currentAlpha > EFFECT_FADE_STEP ? (BYTE)(m_currentAlpha - EFFECT_FADE_STEP) : 0);
    }
}

// slot 10 (0x806560)
char CIFStateSlot::OnCreate(int /*nParam*/)
{
    m_bAdmittance = 0;
    SIZE size;
    GetSize(&size);
    m_nIconWidth = size.cx;
    m_byEffectFrame = 0;
    m_byEffectState = 0;
    m_pEffect = NULL;
    m_byEffectMode = 0;
    m_nIconHeight = size.cy;
    return 1;
}

// slot 15 (0x8071C0)
int CIFStateSlot::OnPhaseLast()
{
    SIFVertex aQuad[4];
    for ( int i = 0; i < 4; ++i )
        aQuad[i] = m_aVertices[i];
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    if ( !m_pAdmittanceBack || !m_bAdmittance )
        return 0;

    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    const float fLeft   = (float)rcWindow.left;
    const float fTop    = (float)rcWindow.top;
    const float fRight  = (float)((double)m_nIconWidth + fLeft);
    const float fBottom = (float)(fTop + (double)m_nIconHeight);
    aQuad[0].x = fLeft;   aQuad[0].y = fTop;    aQuad[0].u = 0.0f; aQuad[0].v = 0.0f;
    aQuad[1].x = fRight;  aQuad[1].y = fTop;    aQuad[1].u = 1.0f; aQuad[1].v = 0.0f;
    aQuad[2].x = fRight;  aQuad[2].y = fBottom; aQuad[2].u = 1.0f; aQuad[2].v = 1.0f;
    aQuad[3].x = fLeft;   aQuad[3].y = fBottom; aQuad[3].u = 0.0f; aQuad[3].v = 1.0f;
    g_RStateMgr.SetTexture(0, m_pAdmittanceBack);
    IFDraw::DrawQuadFan(aQuad);
    g_RStateMgr.SetTexture(0, m_pAdmittanceIcon);
    IFDraw::DrawQuadFan(aQuad);
    return 0;
}

// slot 48 (0x806640)
void CIFStateSlot::ShowTooltip()
{
    CGWnd* pParent = GetParent();
    if ( pParent->IsKindOf(&g_CIFMagicStateBoardRuntimeClass) )
    {
        static_cast<CIFMagicStateBoard*>(GetParent())->ShowStateTooltip();   // the board's slot 49
        return;
    }
    // The rest is CIFWnd's slot 48 inlined.
    CIFWnd::ShowTooltip();
}

// 0x8068A0
void CIFStateSlot::SetIcon(const LString& strTexture)
{
    m_pIcon->SetPrimaryTextureName(strTexture, 0, 0);
}

// 0x8068F0
void CIFStateSlot::SetEffectTexture(LString strTexture, BYTE byMode)
{
    m_byEffectMode = byMode;
    m_byEffectState = 0;
    m_byEffectFrame = 0;
    m_pEffect->SetPrimaryTextureName(strTexture, 0, 0);
    POINT ptSlot;
    GetPosition(&ptSlot);
    if ( byMode != EFFECT_MODE_DISAPPEAR )
        return;
    m_pEffect->SetExtentAlias(EFFECT_CELL_WIDTH, EFFECT_CELL_HEIGHT);
    m_pEffect->MoveTo(((m_nIconWidth - EFFECT_CELL_WIDTH) >> 1) + ptSlot.x,
                      ((m_nIconHeight - EFFECT_CELL_HEIGHT) >> 1) + ptSlot.y);
    ShowEffectFrame(m_pEffect, m_byEffectFrame);
}

// 0x8065D0
void CIFStateSlot::StartDisappearEffect()
{
    if ( m_byEffectMode != EFFECT_MODE_DISAPPEAR )
        return;
    m_pEffect->SetVisible(1);
    m_byEffectState = EFFECT_STATE_PLAYING;
    AddTimer(TIMER_EFFECT, EFFECT_FRAME_MS);
    if ( m_pGauge )
        m_pGauge->SetVisible(0);
    if ( m_pSecondGauge )
        m_pSecondGauge->SetVisible(0);
}

// 0x806D50
void CIFStateSlot::CreateSlotContents(BYTE bGauge, BYTE bSecondGauge, BYTE bFrame, BYTE bAltFrame,
                                      BYTE bAdmittance)
{
    ClearChildren();
    RECT rcGauge = { 0, m_nIconHeight, m_nIconWidth, GAUGE_HEIGHT };   // {x, y, cx, cy}
    if ( bGauge )
    {
        m_pGauge = static_cast<CIFGauge*>(
            CGWnd::CreateWnd(this, &g_CIFGaugeRuntimeClass, &rcGauge, CONTROL_GAUGE, 0));
        if ( bSecondGauge )
        {
            m_pGauge->SetPrimaryTextureName(LString("icon\\stateodd\\s_stateodd_time02_gauge.ddj"), 0, 0);
            m_pGauge->SetBackgroundTexture(LString("icon\\stateodd\\s_stateodd_time.ddj"));
            m_pSecondGauge = static_cast<CIFGauge*>(
                CGWnd::CreateWnd(this, &g_CIFGaugeRuntimeClass, &rcGauge, CONTROL_SECOND_GAUGE, 0));
            m_pSecondGauge->SetPrimaryTextureName(LString("icon\\stateodd\\s_stateodd_time_gauge.ddj"), 0, 0);
        }
        else
        {
            m_pGauge->SetPrimaryTextureName(LString("icon\\stateodd\\s_stateodd_time_gauge.ddj"), 0, 0);
            m_pGauge->SetBackgroundTexture(LString("icon\\stateodd\\s_stateodd_time.ddj"));
        }
    }
    if ( bFrame )
    {
        // A frame 2 pixels around the icon (and the gauge).
        RECT rcFrame = { -FRAME_BORDER, -FRAME_BORDER, m_nIconWidth + 2 * FRAME_BORDER,
                         m_nIconHeight + 2 * FRAME_BORDER };
        if ( m_pGauge )
        {
            SIZE sizeGauge;
            m_pGauge->GetSize(&sizeGauge);
            rcFrame.bottom += sizeGauge.cy;
        }
        m_pFrame = static_cast<CIFStatic*>(
            CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcFrame, CONTROL_FRAME, 0));
        const float fLeft  = bAltFrame ? FRAME_ALT_U_LEFT : FRAME_U_LEFT;
        const float fRight = bAltFrame ? FRAME_ALT_U_RIGHT : FRAME_U_RIGHT;
        m_pFrame->SetPrimaryTextureName(LString(s_szFrameAtlas), 0, 0);
        m_pFrame->SetUVRect(fLeft, 0.0f, fRight, 0.0f, fRight, FRAME_V_BOTTOM, fLeft, FRAME_V_BOTTOM);
    }
    RECT rcIcon = { 0, 0, m_nIconWidth, m_nIconHeight };
    m_pIcon = static_cast<CIFStatic*>(
        CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcIcon, CONTROL_ICON, 0));
    m_pEffect = static_cast<CIFStatic*>(
        CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcIcon, CONTROL_EFFECT, 0));
    m_pEffect->SetVisible(0);
    m_byEffectState = 0;
    if ( bAdmittance )
    {
        m_pAdmittanceBack = AcquireCachedTextureByName(LString(s_szAdmittanceBack));
        m_pAdmittanceIcon = AcquireCachedTextureByName(LString(s_szAdmittanceIcon));
    }
    SIZE size;
    GetSize(&size);
    int nHeight = size.cy;
    if ( m_pGauge )
    {
        SIZE sizeGauge;
        m_pGauge->GetSize(&sizeGauge);
        nHeight += sizeGauge.cy;
    }
    SetExtentAlias(size.cx, nHeight);
}

// 0x806BD0
void CIFStateSlot::ClearChildren()
{
    if ( m_pIcon )
    {
        CGWnd::ScheduleWindowDelete(m_pIcon);
        m_pIcon = NULL;
    }
    if ( m_pGauge )
    {
        CGWnd::ScheduleWindowDelete(m_pGauge);
        m_pGauge = NULL;
    }
    if ( m_pSecondGauge )
    {
        CGWnd::ScheduleWindowDelete(m_pSecondGauge);
        m_pSecondGauge = NULL;
    }
    if ( m_pFrame )
    {
        CGWnd::ScheduleWindowDelete(m_pFrame);
        m_pFrame = NULL;
    }
    if ( m_pAdmittanceBack )
    {
        ReleaseCachedTextureByName(LString(s_szAdmittanceBack));
        m_pAdmittanceBack = NULL;
    }
    if ( m_pAdmittanceIcon )
    {
        ReleaseCachedTextureByName(LString(s_szAdmittanceIcon));
        m_pAdmittanceIcon = NULL;
    }
}
