#include "CIDamageText.h"
#include "SGWndRuntimeClass.h"
#include "CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0)
#include "SDisplayConfig.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime
#include "CICharactor.h"                        // the victim (GID, model height, place)
#include "CICUser.h"                            // g_CICUserRuntimeClass (the victim's colour)
#include "SSkillResult.h"
#include "GlobalEffectManager.h"                // g_GlobalEffectManager: the hit mark / digit textures
#include "CPSMission.h"                         // g_pGameProcess: the weather manager owns the texts
#include "CGWeatherManager.h"
#include "CGEffSoundBody.h"                     // g_pSoundBody: "snd_blocking"
#include <math.h>                               // log10

// The CIDamageText list auto-links its members (flag 0x00EC5C3C is 1 in .data).
template <> BOOL CClassLink<CIDamageText>::ms_bAutoLink = TRUE;

// 0x0110A730 (registered at 0xD77050): "CIDamageText", sizeof 0x1E8, base CIOBillboard.
SGWndRuntimeClass g_CIDamageTextRuntimeClass("CIDamageText", CIDamageText::CreateObject,
                                             CIDamageText::DestroyObject, &g_CIOBillboardRuntimeClass,
                                             sizeof(CIDamageText), 0);

namespace
{
    // The text lives this long (ms).
    const DWORD kLifetimeMs = 3000;
    // The layout the offsets and sizes are given for; the text is scaled to the real screen.
    const double kLayoutWidth  = 1600.0;
    const double kLayoutHeight = 1200.0;
    // The alpha blend is 0 .. 1; the colour byte is 0 .. 255.
    const double kAlphaByteScale = 255.0;
    const int    kAlphaShift     = 24;
    // m_byDirection value of a rising text.
    const BYTE   kDirectionUp = 1;

    // InitFloatingNumber (0xA47720).
    const BYTE   kFlagResist        = 0x10;          // SSkillResult::byFlags bit of a resisted hit
    const DWORD  kColorHitByObject     = 0xFFFF713A; // attacker not a character
    const DWORD  kColorUserHitByObject = 0xFFFFD33A; // ... on a user
    const DWORD  kColorRising          = 0xFF3A3AFF; // m_byDirection 1
    const DWORD  kColorHit             = 0xFFFFFFFF;
    const DWORD  kColorUserHit         = 0xFFFF3A3A;
    const double kRaiseHeight       = 20.0;          // above the victim's position (not rising)
    const float  kRiseDistance      = 50.0f;         // the vertical blend's target
    const float  kMarkScale         = 2.0f;          // the scale of a blocking / resist mark
    const float  kMarkScaleSeconds  = 3.0f;
    const float  kAlphaStart        = 2.0f;          // the alpha blend runs from 2 (clamped to 1) to 0
    const double kCriticalMarkDrop  = 45.0;          // the "critical" quad sits lower

    // 0x00EC5C48: the quad size of each mark (x width, y height; z unused), by kind.
    const D3DXVECTOR3 s_avMarkSize[4] =
    {
        D3DXVECTOR3( 0.0f,  0.0f, 0.0f),
        D3DXVECTOR3(96.0f, 24.0f, 0.0f),   // critical
        D3DXVECTOR3(60.0f, 28.0f, 0.0f),   // blocking
        D3DXVECTOR3(60.0f, 28.0f, 0.0f),   // resist
    };
    // 0x00EC5C78: the digit size and spacing (z) of a normal and of a critical number.
    const D3DXVECTOR3 s_avDigitSize[2] =
    {
        D3DXVECTOR3(24.0f, 40.0f, 22.0f),
        D3DXVECTOR3(36.0f, 60.0f, 33.0f),
    };
}

// 0xA468F0
CIDamageText::CIDamageText()
{
    // The CIOBillboard base ctor (0xA62E90) runs first, then both vptrs and the CClassLink<CIDamageText>
    // member ctor (0xA46700). The three blends are left untouched (exact).
    m_pVictim     = NULL;
    m_byKind      = KIND_NORMAL;
    m_byDirection = 0;
}

// 0xA46950
CIDamageText::~CIDamageText()
{
    // Both vptrs are set to CIDamageText's tables, the link member is destroyed (0xA46400 unlinks it), then
    // ~CIOBillboard (0xA62500) runs.
}

// 0xA46B70
CIDamageText* CIDamageText::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDamageText));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDamageText();
}

// 0xA46320
void CIDamageText::DestroyObject(CIDamageText* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction, then
    // MemCacheFree of the block (0xA46BE0).
    if (pObject)
    {
        pObject->~CIDamageText();
        MemCacheFree(pObject);
    }
}

// 0xA46930 (slot 0)
void* CIDamageText::GetClassMetadataAddress()
{
    return &g_CIDamageTextRuntimeClass;
}

// 0xA46940 (slot 1)
INT_PTR CIDamageText::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDamageTextRuntimeClass.pParent;
}

// 0xA465A0 (slot 9)
void CIDamageText::Update()
{
    if (m_dwElapsedTime > kLifetimeMs)
    {
        RequestRemoval();
        return;
    }

    float fScaleX = (float)((double)GetCurrentDisplayConfig()->nScreenWidth / kLayoutWidth);
    float fScaleY = (float)((double)GetCurrentDisplayConfig()->nScreenHeight / kLayoutHeight);
    m_vertical.Step(g_fElapsedTime);
    m_scale.Step(g_fElapsedTime);
    m_alpha.Step(g_fElapsedTime);

    BYTE byAlpha;
    float fAlpha = m_alpha.vCurrent;
    if (fAlpha > 1.0)
        byAlpha = 0xFF;
    else
        byAlpha = (BYTE)(int)(fAlpha * kAlphaByteScale);

    float fScale = m_scale.vCurrent;
    m_vScale.x = fScale * fScaleX;
    m_vScale.y = fScale * fScaleY;
    if (m_byDirection == kDirectionUp)
        m_vOrigin.y = (float)(fScaleY * m_vertical.vCurrent);
    else
        m_vOrigin.y = (float)(fScaleY * -m_vertical.vCurrent);
    m_dwColor &= 0x00FFFFFF;
    m_dwColor |= (DWORD)byAlpha << kAlphaShift;
    UpdateBillboardElements();
}

// 0xA46350 (slot 10)
void CIDamageText::Render()
{
    RenderBillboard();
}

// 0xA46980
void CIDamageText::OffsetVerticalAnimation(float fOffset)
{
    float fNewCurrent = fOffset + m_vertical.vCurrent;
    float fNewTarget  = (float)((double)fOffset + m_vertical.vTarget);
    m_vertical.Reset(fNewCurrent);
    m_vertical.SetTarget(fNewTarget);
}

// 0xA47720
void CIDamageText::InitFloatingNumber(CICharactor* pVictim, const SSkillResult* pResult, int bAttackerNotCharacter,
                                      BYTE byDirection)
{
    m_byDirection = byDirection;
    m_pVictim = pVictim;

    // The kind: a blocked hit shows "blocking", a critical normal / knock-back hit "critical", a flag
    // 0x10 hit without its second value "resist".
    switch ( pResult->byType )
    {
    case 0:
    case SSkillResult::TYPE_KNOCKBACK:
        m_byKind = (pResult->byFlags & SSkillResult::FLAG_CRITICAL) ? KIND_CRITICAL : KIND_NORMAL;
        break;
    case SSkillResult::TYPE_BLOCK:
        m_byKind = KIND_BLOCKING;
        break;
    default:
        m_byKind = KIND_NORMAL;
        break;
    }
    if ( (pResult->byFlags & kFlagResist) && pResult->dwExtra == 0 )
        m_byKind = KIND_RESIST;

    const bool bVictimIsUser = pVictim->IsKindOf(&g_CICUserRuntimeClass);
    if ( bAttackerNotCharacter )
        m_dwColor = bVictimIsUser ? kColorUserHitByObject : kColorHitByObject;
    else if ( byDirection == kDirectionUp )
        m_dwColor = kColorRising;
    else
        m_dwColor = bVictimIsUser ? kColorUserHit : kColorHit;

    // The victim's place (the 0x1C bytes from +0x74), raised above it.
    m_dwUnknown74 = pVictim->m_dwUnknown74;
    m_dwUnknown78 = pVictim->m_dwUnknown78;
    m_wRegionId   = pVictim->m_wRegionId;
    m_wPad7E      = pVictim->m_wPad7E;
    m_vLocalPos   = pVictim->m_vLocalPos;
    m_fYaw        = pVictim->m_fYaw;
    if ( m_byDirection == kDirectionUp )
        m_vLocalPos.y = (float)(pVictim->m_fModelHeight * 0.5 + m_vLocalPos.y);
    else
        m_vLocalPos.y = (float)(m_vLocalPos.y + kRaiseHeight);
    UpdateWorldPosition(1);

    m_vertical.Reset(0.0f, 1.0f);
    switch ( m_byKind )
    {
    case KIND_NORMAL:
    case KIND_CRITICAL:
        m_vertical.SetTarget(kRiseDistance);
        m_scale.Reset(1.0f, 1.0f);
        break;
    case KIND_BLOCKING:
    case KIND_RESIST:
        m_vertical.SetTarget(kRiseDistance);
        m_scale.Reset(kMarkScale, kMarkScaleSeconds);
        break;
    }
    m_alpha.Reset(kAlphaStart, 1.0f);
    m_alpha.SetTarget(0.0f);

    // One quad for the mark, one per decimal digit of the damage (normal / critical numbers only).
    int nDigits = 0;
    unsigned int nQuads = (m_byKind != KIND_NORMAL) ? 1 : 0;
    if ( pResult->nDamage != 0 && m_byKind <= KIND_CRITICAL )
    {
        nDigits = (int)(float)log10((double)(unsigned int)pResult->nDamage) + 1;
        nQuads += nDigits;
    }
    m_elements.resize(nQuads, SBillboardElement());

    unsigned int nQuad = 0;
    if ( m_byKind != KIND_NORMAL )
    {
        SBillboardElement& mark = m_elements[0];
        nQuad = 1;
        IDirect3DTexture9* pMark = NULL;
        mark.pTextureFirst  = g_GlobalEffectManager.GetHitMarkTextures(m_byKind, &pMark);
        mark.pTextureSecond = pMark;
        mark.SetCenteredRect(s_avMarkSize[m_byKind]);
        if ( m_byKind == KIND_CRITICAL )
            mark.fOffsetY = (float)(mark.fOffsetY + kCriticalMarkDrop);
    }

    if ( m_byKind > KIND_CRITICAL )
        return;
    const D3DXVECTOR3& vDigitSize = s_avDigitSize[m_byKind == KIND_CRITICAL ? 1 : 0];
    const int nLast = nDigits - 1;
    unsigned int nValue = (unsigned int)pResult->nDamage;
    // From the least significant digit (rightmost) to the most significant one.
    for ( int nPlace = nLast; nPlace >= 0; --nPlace )
    {
        SBillboardElement& digit = m_elements[nQuad++];
        digit.SetCenteredRect(vDigitSize);
        digit.fOffsetX = (float)(digit.fOffsetX - ((double)nLast * 0.5 - nPlace) * vDigitSize.z);
        IDirect3DTexture9* pDigit = NULL;
        digit.pTextureFirst  = g_GlobalEffectManager.GetHitDigitTextures((BYTE)(nValue % 10), &pDigit);
        digit.pTextureSecond = pDigit;
        nValue /= 10;
    }
}

// 0xA47BF0
void SpawnHitNumberEffect(CICharactor* pVictim, const SSkillResult* pResult, int bAttackerNotCharacter,
                          BYTE byDirection)
{
    if ( pVictim->m_dwGID )
    {
        // The weather manager owns (updates and draws) the damage texts.
        CIEntity::s_dwPendingCreatorId = g_pGameProcess->m_pWeather->m_dwEntityId;
        // The record's factory (g_CIDamageTextRuntimeClass +0x18); no NULL check in the original.
        CIDamageText* pText = CIDamageText::CreateObject();
        pText->OnCreate(NULL);
        pText->InitFloatingNumber(pVictim, pResult, bAttackerNotCharacter, byDirection);
    }
    if ( pResult->byType == SSkillResult::TYPE_BLOCK )
        g_pSoundBody->PlayDispatchedSound(L"snd_blocking", pVictim, 0);
}
