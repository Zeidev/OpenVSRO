#include "CIFEvent2006WorldCup.h"
#include "CIFStatic.h"                          // g_CIFStaticRuntimeClass
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, g_RStateMgr
#include "SGWndRuntimeClass.h"
#include "EngineCommon/EngineMath.h"            // Vector3
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC888 (registration call 0xD73AC0): "CIFEvent2006WorldCup", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFEvent2006WorldCupRuntimeClass("CIFEvent2006WorldCup", CIFEvent2006WorldCup::CreateObject,
                                                     CIFEvent2006WorldCup::DestroyObject, &g_CIFWndRuntimeClass,
                                                     sizeof(CIFEvent2006WorldCup), 0);

namespace
{
    const char* const s_szEffectPicture = "icon\\etc\\e060607_worldcup_effect.ddj";
    const char* const s_szCompleteSound = "prim\\snd\\ui\\eventcomplete.wav";

    // The letters G, O, A, L, E.
    const char* const s_apszLetterIcons[CIFEvent2006WorldCup::LETTER_COUNT] =
    {
        "icon\\item\\etc\\e060607_worldcup_g.ddj",
        "icon\\item\\etc\\e060607_worldcup_o.ddj",
        "icon\\item\\etc\\e060607_worldcup_a.ddj",
        "icon\\item\\etc\\e060607_worldcup_l.ddj",
        "icon\\item\\etc\\e060607_worldcup_e.ddj",
    };
    // Their rects {x, y, cx, cy}: the G larger, the others stacked below it.
    const RECT s_arcLetters[CIFEvent2006WorldCup::LETTER_COUNT] =
    {
        { 0,   0, 36, 32 },
        { 0,  30, 32, 28 },
        { 0,  58, 32, 28 },
        { 0,  86, 32, 28 },
        { 0, 114, 32, 28 },
    };

    const DWORD EFFECT_FRAME_MS     = 150;
    const float EFFECT_FRAME_WIDTH  = 33.0f;
    const float EFFECT_TEXTURE_SIZE = 512.0f;        // 0.001953125 = 1 / 512
    const float EFFECT_FRAME_BOTTOM = 0.55078125f;   // 282 / 512
}

// 0x7F7A90
CIFEvent2006WorldCup::CIFEvent2006WorldCup()   // : CIFWnd() (0x654520)
{
    m_pEffectTexture = NULL;
    m_nEffectFrame   = 0;
    m_bCompleted     = 0;
}

// 0x7F75E0 (scalar deleting 0x7F7890)
CIFEvent2006WorldCup::~CIFEvent2006WorldCup()
{
    ReleaseCachedTextureByName(LString(s_szEffectPicture));
    // m_vecLetters' buffer freed by the member; ~CIFWnd (0x653720) - implicit.
}

// 0x7F7DD0
CIFEvent2006WorldCup* CIFEvent2006WorldCup::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEvent2006WorldCup));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEvent2006WorldCup();
}

// 0x7F6C00
void CIFEvent2006WorldCup::DestroyObject(CIFEvent2006WorldCup* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEvent2006WorldCup();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7F76E0)
void* CIFEvent2006WorldCup::GetClassMetadataAddress()
{
    return &g_CIFEvent2006WorldCupRuntimeClass;
}

// slot 1 (0x7F7700): the dword at record+0x0C (0xEEC894).
INT_PTR CIFEvent2006WorldCup::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFEvent2006WorldCupRuntimeClass.pParent;
}

// slot 43 (0x7F6C50)
char CIFEvent2006WorldCup::CloseWindow()
{
    return 1;
}

// slot 5 (0x7F6C20)
void CIFEvent2006WorldCup::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_EFFECT && --m_nEffectFrame <= 0 )
        m_nEffectFrame = EFFECT_FRAMES;
}

// slot 10 (0x7F7E40)
char CIFEvent2006WorldCup::OnCreate(int /*nParam*/)
{
    m_vecLetters.reserve(LETTER_COUNT);
    for ( int i = 0; i < LETTER_COUNT; ++i )
    {
        RECT rc = s_arcLetters[i];
        CIFStatic* pLetter = static_cast<CIFStatic*>(
            CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_LETTER_FIRST + i, 0));
        pLetter->SetVisible(0);
        pLetter->SetPrimaryTextureName(LString(s_apszLetterIcons[i]), 0, 0);
        m_vecLetters.push_back(pLetter);
    }
    m_bCompleted   = 0;
    m_nEffectFrame = 0;
    m_pEffectTexture = AcquireCachedTextureByName(LString(s_szEffectPicture));
    return 1;
}

// slot 13 (0x7F8370)
int CIFEvent2006WorldCup::DispatchEnabledPhases()
{
    int nResult = CIFWnd::DispatchEnabledPhases();
    RenderCompletionEffect();
    return nResult;
}

// 0x7F7B10
void CIFEvent2006WorldCup::HideLetterIcons()
{
    for ( LetterVector::iterator it = m_vecLetters.begin(); it != m_vecLetters.end(); ++it )
        (*it)->SetVisible(0);
}

// 0x7F7B70
void CIFEvent2006WorldCup::SetCompleted(BYTE bCompleted)
{
    m_bCompleted = bCompleted;
    KillTimer(TIMER_EFFECT);
    if ( !m_bCompleted )
        return;
    HideLetterIcons();
    AddTimer(TIMER_EFFECT, EFFECT_FRAME_MS);
    Vector3 vPlayer;
    vPlayer.x = g_pLocalPlayer->m_vWorldPos.x;
    vPlayer.y = g_pLocalPlayer->m_vWorldPos.y;
    vPlayer.z = g_pLocalPlayer->m_vWorldPos.z;
    g_pSoundBody->PlayOneShotSound(LString(s_szCompleteSound), &vPlayer, 1.0f);
}

// 0x7F80D0
void CIFEvent2006WorldCup::CollectLetter(int nLetter)
{
    if ( m_bCompleted == 1 || nLetter < 0 || nLetter >= (int)m_vecLetters.size() )
        return;
    m_vecLetters.at(nLetter)->SetVisible(1);
    for ( LetterVector::iterator it = m_vecLetters.begin(); it != m_vecLetters.end(); ++it )
    {
        if ( !(*it)->IsVisible() )
            return;
    }
    SetCompleted(1);
}

// 0x7F81F0
void CIFEvent2006WorldCup::RenderCompletionEffect()
{
    if ( !m_bCompleted || m_nEffectFrame <= 0 )
        return;

    // The window quad with the texture coordinates of the current frame.
    SIFVertex aQuad[4];
    for ( int i = 0; i < 4; ++i )
        aQuad[i] = m_aVertices[i];
    g_RStateMgr.SetFVF(IFDraw::IF_FVF);
    g_RStateMgr.SetTexture(0, m_pEffectTexture);

    const int nFrame = EFFECT_FRAMES - m_nEffectFrame;
    const float fLeft  = (float)nFrame * EFFECT_FRAME_WIDTH / EFFECT_TEXTURE_SIZE;
    const float fRight = EFFECT_FRAME_WIDTH * (float)(nFrame + 1) / EFFECT_TEXTURE_SIZE;
    aQuad[0].u = fLeft;   aQuad[0].v = 0.0f;
    aQuad[1].u = fRight;  aQuad[1].v = 0.0f;
    aQuad[2].u = fRight;  aQuad[2].v = EFFECT_FRAME_BOTTOM;
    aQuad[3].u = fLeft;   aQuad[3].v = EFFECT_FRAME_BOTTOM;
    IFDraw::DrawQuadFan(aQuad);
}
