#include "CIObject.h"
#include "CCObjCharacter.h"               // the character model (m_pAnimation)
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "StringConvert.h"                      // WideToLString
#include "Landscape/MapEngine/SWorld.h"
#include "CFrustum.h"                           // the view frustum g_World.FindRegion returns
#include "CGlobalObj.h"                        // g_GlobalObj (0x01112FB0): the render context
#include "CICharactor.h"         // the character part of Render's LOD pick
#include "CICMonster.h"          // CICMonster rarity
#include "CIGIDObject.h"                         // the GID / name of a character (static_cast below)
#include "CGame.h"                      // g_Game (its options / settings / pack files)
#include "CGInterface.h"
#include "gfx/gfxmainframe/FrameTime.h"   // g_dwElapsedTime / g_fElapsedTime / g_dwFrameTime
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// 0x00EC4B7C: the auto-link flag of the list is 1 in the client, so every object links itself in its constructor.
template <> BOOL CClassLink<CIObject>::ms_bAutoLink = TRUE;

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// 0x00EEF6B0 (registered at 0xD763A0): "CIObject", sizeof 0xDC, base CIEntity.
SGWndRuntimeClass g_CIObjectRuntimeClass("CIObject", CIObject::CreateObject, CIObject::DestroyObject,
                                         &g_CIEntityRuntimeClass, sizeof(CIObject), 0);
// Runtime-class records passed to IsKindOf / IsExactKindOf (each class's slot 0 returns its record).
extern SGWndRuntimeClass g_CICharactorRuntimeClass;   // 0x00EF1A5C  CICharactor (CICharactor slot 0, 0x9D2AB0)
extern SGWndRuntimeClass g_CICMonsterRuntimeClass;   // 0x00EF1A84  CICMonster  (CICMonster slot 0, 0x9D3320)
extern SGWndRuntimeClass g_CICPlayerRuntimeClass;   // 0x00EF1B44  CICPlayer   (CICPlayer slot 0, 0x9DA6B0)
// The world's origin region: UpdateWorldPosition places every region relative to it.
extern WORD  g_wOriginRegionId;      // 0x00EEF68C
// The game world SWorld (g_World; accessor 0x9EDD60 inlined), the engine render context, the client
// settings (accessor 0x4F9CA0 inlined) and the CGInterface singleton pointer.

// --- foreign functions (thiscall members modelled as typed pointers; VC8 forbids __thiscall on a free
// function, so the first parameter is the ECX receiver) -----------------------------------------------

namespace
{
    const double kTwoPi             = 6.2831854820251465;   // dbl_D81930: (float)(2*PI) as a double
    const float  kEmptyBoundsExtent = 1.0e38f;               // flt_E1B85C / flt_E1B858 (+/-)
    const int    kWorldOptionModelLod = 23;                  // SWorld option: per-object model LOD
    const double kLodDistanceUnit   = 800.0;                 // dbl_D83080: GetLodDistance / 800 = LOD
    const double kLodLevelsClamped  = 4.0;                   // dbl_E1B860: ICompoundObj's trunc(lod*4)
    const double kLodLevelsRaw      = 5.0;                   // dbl_D81950 (no character LOD data)
    const BYTE   kLodDataFullDetail = 0x04;                  // SCharLodData::byFlags bit

    // The renderer behind the render context (0xBBDA90 -> 0xBC1030, re-read at every call as the
    // original does).
    IObjRenderer* GetModelRenderer()
    {
        return g_GlobalObj.m_pRenderer;
    }

    // The [0,1] clamp ICompoundObj::SetNormalizedLod applies; Render repeats it only to print levels.
    float ClampLod(float fLod)
    {
        if (fLod < 0.0f)
            return 0.0f;
        if (fLod >= 1.0f)
            return 1.0f;
        return fLod;
    }
}

// 0x9C4860
CIObject::CIObject()
{
    // CIEntity base ctor (0xB93AF0), the CAnimationCallback vptr (0xDD76D4), then both CIObject vptrs
    // (0xDE1F14 / 0xDE1F04), then the CClassLink<CIObject> member ctor (0x9C4690). +0x58/+0x5C,
    // m_fYaw and m_vWorldPos are left untouched (exact).
    m_vLocalPos      = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_dwUnknown74    = 0;
    m_dwUnknown78    = 0;
    m_wRegionId      = 0;

    m_bounds.min.x   = kEmptyBoundsExtent;
    m_bounds.min.y   = kEmptyBoundsExtent;
    m_bounds.min.z   = kEmptyBoundsExtent;
    m_bounds.max.x   = -kEmptyBoundsExtent;
    m_bounds.max.y   = -kEmptyBoundsExtent;
    m_bounds.max.z   = -kEmptyBoundsExtent;

    m_fScale             = 1.0f;
    m_fAnimSpeed         = 1.0f;
    m_pAnimation         = NULL;
    m_bAnimationStopped  = 0;
    m_fAnimUpdateParam   = 0.0f;
    m_dwRenderFlags      = 0;
    m_fLodDistance       = 0.0f;
    m_dwLastRenderFrame  = 0;
    m_dwObjectFlags      = 0;
    m_bSkipCullOnce      = 0;
    m_fUnknownC8         = 1.0f;
    m_bVisible           = 1;
}

// 0x9C4980
CIObject::~CIObject()
{
    // The model is deleted through its virtual deleting destructor (CCObjAnimation slot 0, flags 1).
    if (m_pAnimation)
    {
        delete m_pAnimation;
        m_pAnimation = NULL;
    }
    // m_link's destructor (vptr 0xDE1EFC + Unlink 0x9C43C0) and ~CIEntity (0xB94080) follow.
}

// 0x9C4A10
CIObject* CIObject::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIObject));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIObject();
}

// 0x9C4040
void CIObject::DestroyObject(CIObject* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1: virtual destruction,
    // then MemCacheFree of the block.
    if (pObject)
    {
        pObject->~CIObject();
        MemCacheFree(pObject);
    }
}

// 0x9C4960 (slot 0)
void* CIObject::GetClassMetadataAddress()
{
    return &g_CIObjectRuntimeClass;
}

// 0x9C4970 (slot 1)
INT_PTR CIObject::GetClassMetadataValue()
{
    return (INT_PTR)g_CIObjectRuntimeClass.pParent;
}

// 0x9C4130
void CIObject::SetInactive(int bInactive)
{
    if (bInactive)
        m_dwObjectFlags |= OBJECT_INACTIVE;
    else
        m_dwObjectFlags &= ~OBJECT_INACTIVE;
}

// 0x9C4180 (slot 9, UpdateModelAnimation)
void CIObject::Update()
{
    if (IsInactive() || !m_pAnimation)
        return;

    int bActive = (m_bVisible && !m_bAnimationStopped) ? 1 : 0;
    // fimul of the signed frame time, truncating fistp to 64 bits; the low dword is passed.
    int nElapsedMs = (int)(__int64)(m_fAnimSpeed * (double)(int)g_dwElapsedTime);
    m_pAnimation->SetAnimationBlendTimeEx(bActive, nElapsedMs, m_fAnimUpdateParam);
}

// 0x9C4200
void CIObject::SetRegionPosition(WORD wRegionId, const D3DXVECTOR3* pLocalPos)
{
    m_wRegionId = wRegionId;
    m_vLocalPos = *pLocalPos;
}

// 0x9C4230 (slot 14)
void CIObject::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    if (IsInactive())
        return;
    if (m_pAnimation && m_pAnimation->m_pAnim)
        GetCompoundObj()->OnRegionShift(pOffset);   // ICompoundObj slot 11
}

// 0x4DF110 (slot 15)
void CIObject::OnTransformChanged(int /*nKind*/, INT_PTR /*nParam*/)
{
}

// 0x4DF120 (slot 16)
void CIObject::RefreshModel()
{
    m_pAnimation->RefreshAnimation();               // CCObjAnimation slot 8
}

// 0x4DF130 (slot 17)
float CIObject::GetLodDistance()
{
    return m_fLodDistance;
}

// 0x9C4260
void CIObject::SetAngle(float fYaw)
{
    // Each step is rounded to float (the original spills to its float argument slot).
    float fNormalized = fYaw;
    while (fNormalized >= kTwoPi)
        fNormalized = (float)(fNormalized - kTwoPi);
    while (fNormalized < 0.0f)
        fNormalized = (float)(fNormalized + kTwoPi);

    m_fYaw = fNormalized;
    // A model that is not loaded yet is skipped (the original tests m_pAnimation only).
    if (m_pAnimation && m_pAnimation->m_pAnim)
        GetCompoundObj()->SetYaw(m_fYaw);           // ICompoundObj slot 12
    OnTransformChanged(TRANSFORM_ANGLE, 0);
}

// 0x9C4510
void CIObject::SetScale(float fScale)
{
    m_fScale = fScale;
    if (!m_pAnimation || !m_pAnimation->m_pAnim)
        return;

    // ICompoundObj slot 4 returns the model's local AABB.
    m_bounds = *static_cast<const SCompoundBounds*>(GetCompoundObj()->GetBounds());
    m_bounds.min.x *= m_fScale;
    m_bounds.min.y *= m_fScale;
    m_bounds.min.z *= m_fScale;
    m_bounds.max.x *= m_fScale;
    m_bounds.max.y *= m_fScale;
    m_bounds.max.z *= m_fScale;
    GetCompoundObj()->SetAnimationSpeed(m_fScale);  // ICompoundObj slot 9
}

// 0x9C4610
void CIObject::UpdateWorldPosition(int bMoveModel)
{
    if (IsInactive())
        return;

    g_World.GetRegionOffset(m_wRegionId, g_wOriginRegionId, &m_vWorldPos);
    m_vWorldPos.x = m_vLocalPos.x + m_vWorldPos.x;
    m_vWorldPos.y = m_vLocalPos.y + m_vWorldPos.y;
    m_vWorldPos.z = m_vLocalPos.z + m_vWorldPos.z;

    if (bMoveModel && m_pAnimation && m_pAnimation->m_pAnim)
        GetCompoundObj()->SetPosition(&m_vWorldPos);    // ICompoundObj slot 10
    OnTransformChanged(TRANSFORM_POSITION, 0);
}

// 0x9C4EC0
void CIObject::LoadModelWithFallback(LString* pPath, int nFlags)
{
    m_pAnimation->LoadAnimationByName(pPath, nFlags);
    if (!m_pAnimation->m_pAnim)
    {
        // Function-local static (guard bit 0 of 0xEEF688, storage 0xEEF66C, atexit dtor 0xD7CF30).
        static LString s_strFallbackModel("res\\mob\\china\\mangnyang.bsr");
        m_pAnimation->LoadAnimationByName(&s_strFallbackModel, nFlags);
    }

    m_bounds = *static_cast<const SCompoundBounds*>(GetCompoundObj()->GetBounds());   // slot 4
    GetCompoundObj()->SetAttachedCallback(static_cast<CAnimationCallback*>(this));    // slot 7
    m_fYaw = 0.0f;
}

// 0x9DAF60
int CIObject::GetEquipmentVariant(int nSlot)
{
    return static_cast<CCObjCharacter*>(m_pAnimation)->GetEquipPlus(nSlot);
}

// 0x9C4AA0 (slot 10)
void CIObject::Render()
{
    if ((m_dwRenderFlags & RENDER_HIDDEN) || IsInactive() || !m_pAnimation)
        return;

    if (m_bSkipCullOnce || (m_dwRenderFlags & RENDER_NO_CULL))
    {
        m_bSkipCullOnce = 0;
    }
    else
    {
        // World-space box: the local AABB moved to the world position (CopyVec6 0x9C4430 inlined).
        SCompoundBounds box = m_bounds;
        box.max.x = m_vWorldPos.x + box.max.x;
        box.max.y = m_vWorldPos.y + box.max.y;
        box.max.z = m_vWorldPos.z + box.max.z;
        box.min.x = m_vWorldPos.x + box.min.x;
        box.min.y = m_vWorldPos.y + box.min.y;
        box.min.z = m_vWorldPos.z + box.min.z;

        // The view frustum of the object's region kind (field / dungeon); slot 5 tests the {min, max} box.
        CFrustum* pFrustum = g_World.FindRegion(&m_wRegionId);
        if (!pFrustum->IntersectsAxisAlignedBox(&box.min.x))
        {
            // Culled: only an object not drawn yet this frame becomes invisible.
            if (m_dwLastRenderFrame != m_dwFrameStamp)
                m_bVisible = 0;
            return;
        }
    }

    m_dwLastRenderFrame = m_dwFrameStamp;
    m_bVisible = 1;
    ICompoundObj* pModel = GetCompoundObj();

    // Model LOD: GetLodDistance / 800. Characters scale it by their height; uniques (CICMonster
    // rarity 3/8) and players always draw at full detail (0).
    float fLod = 0.0f;
    if (g_World.IsOptionEnabled(kWorldOptionModelLod))
    {
        fLod = (float)(GetLodDistance() / kLodDistanceUnit);
        if (IsKindOf(&g_CICharactorRuntimeClass))
        {
            // The original downcasts this to the character classes here.
            CICharactor* pChar = static_cast<CICharactor*>(this);
            CIGIDObject* pGidObject = pChar;

            // Unique monsters are drawn at full detail.
            bool bUnique = false;
            if (IsExactKindOf(&g_CICMonsterRuntimeClass))
            {
                CICMonster* pMonster = static_cast<CICMonster*>(this);
                if (pMonster->m_byRarity == CICMonster::RARITY_UNIQUE
                    || pMonster->m_byRarity == CICMonster::RARITY_UNIQUE_EVENT)
                    bUnique = true;
            }

            if (IsExactKindOf(&g_CICPlayerRuntimeClass) || bUnique)
            {
                fLod = 0.0f;
            }
            else
            {
                int nLevelBefore;
                int nLevelAfter;
                if (pChar->m_pLodData)
                {
                    float fScaledHeight = pChar->GetScaledHeight();
                    double dHeightTerm  = g_Game.m_settings.fLodHeightFactor * fScaledHeight;
                    float  fHeightScale = (float)(g_Game.m_settings.fLodHeightBias + dHeightTerm);

                    nLevelBefore = (int)(ClampLod(fLod) * kLodLevelsClamped);
                    fLod = fLod * fHeightScale;
                    nLevelAfter  = (int)(ClampLod(fLod) * kLodLevelsClamped);
                    if (pChar->m_pLodData->byFlags & kLodDataFullDetail)
                        fLod = 0.0f;
                }
                else
                {
                    nLevelBefore = (int)(fLod * kLodLevelsRaw);
                    nLevelAfter  = nLevelBefore;
                }

                // Debug log for the selected object.
                if (g_Game.m_settings.bLodDebug && g_Game.m_settings.bLodDebugTarget
                    && g_pCGInterface->m_dwSelectedObjectId == pGidObject->m_dwGID)
                {
                    LString strName = WideToLString(pGidObject->m_strName);
                    char szLine[512];
                    // Without LOD data the scale prints as 0 (the original reads through NULL).
                    StringCchPrintfA(szLine, 512, "[%s] LOD Level Change [scale : %f ] (%d) => (%d)",
                                     strName.c_str(),
                                     pChar->m_pLodData ? (double)pChar->GetScaledHeight() : 0.0,
                                     nLevelBefore, nLevelAfter);
                    g_Game.m_settings.strDebugText = szLine;
                }
            }
        }
    }

    pModel->SetNormalizedLod(fLod, 0);                                   // ICompoundObj slot 2
    GetModelRenderer()->QueueRenderItem(GetCompoundObj(), 0);
    GetModelRenderer()->ResetAlphaTestState();
    GetModelRenderer()->RenderQueue();
    GetModelRenderer()->ResetQueue();
}

// 0x9C4A80 (slot 2): scalar deleting destructor. Compiler-emitted from the virtual ~CIObject; it calls
// ~CIObject, frees this via MemCacheFree (0xB96130) when flags bit 0 is set, returns this.
