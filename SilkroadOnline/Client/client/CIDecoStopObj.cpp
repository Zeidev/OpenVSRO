#include "CIDecoStopObj.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "EngineCommon/EngineMath.h"            // Vector3 (the effect position)
#include "ICompoundObj.h"
#include "IObjRenderer.h"
#include "CCObjCharacter.h"                     // the owner's weapon (GetEquippedItemData)
#include "CICharactor.h"
#include "CICPlayer.h"                          // g_pLocalPlayer (0x00EEF5EC)
#include "CEntityManager.h"                     // g_pEntityManager: FindEntity / DeferEntityRemoval
#include "CGEffSoundBody.h"                     // g_pSoundBody (0x0110AAD8): PlayOneShotSound
#include "CGInterface.h"                        // g_pCGInterface (0x0110F80C): ShowSystemMessageColorFormat
#include "CGlobalObj.h"                         // g_GlobalObj: the renderer / the effect manager
#include "CGame.h"                              // GetCurrentDisplayConfig (0x4F9CD0)
#include "SDisplayConfig.h"
#include "SSkillEffectPhase.h"
#include "IEasyFxSystem.h"
#include "DecoEffectPlacement.h"              // ShouldDisplayEntityEffect (0xA50DC0)
#include "StringConvert.h"                      // MultiToLWString (0x4FC780)
#include "Data/CItemData.h"                     // SItemRecord (strModelFile)
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8), g_nFrameTickDelta (0x0110F7F4)
#include "Landscape/MapEngine/ModelResourceCache.h" // the model instances (0x9EF0C0 / 0x9EF2F0)

// --- unported callees (typed externs with their addresses) ------------------------------------------------

// 0x0110A8A8 (registered at 0xD771B0): "CIDecoStopObj", sizeof 0x134, base CIObject.
SGWndRuntimeClass g_CIDecoStopObjRuntimeClass("CIDecoStopObj", CIDecoStopObj::CreateObject,
                                              CIDecoStopObj::DestroyObject, &g_CIObjectRuntimeClass,
                                              sizeof(CIDecoStopObj), 0);

// 0x0110A7D8
CCObjAnimation g_DecoAnimationPlayer;

namespace
{
    const BYTE  kAlphaOpaque  = 255;
    const float kSoundScale   = 1.0f;
    const DWORD kGmTextColor  = 0xFFFF1E00;
    const int   kGmTextAlpha  = 255;

    // The resource kinds of a skill effect entry (SSkillEffectPhase::byResourceKind) LoadEffect loads.
    enum
    {
        RESOURCE_MODEL  = 1,   // a .bsr model
        RESOURCE_EFFECT = 2,   // an .efp effect
        RESOURCE_WEAPON = 5,   // the owner's weapon model
    };
    // The equipment slot of the weapon.
    const UINT kWeaponSlot = 6;
    // The default animations LoadEffect / InitializeSkillEffect start on a model.
    const int kAnimationLoad  = 0;
    const int kAnimationSkill = 2;

    // "BSR missing (File:%s)" (0xDE59BC).
    const wchar_t s_szBsrMissing[] = L"BSR \uC5C6\uC74C(File:%s)";

    // The owner's scale, times fScript94 when the entry has SCRIPT_0x2000 with a nonzero value.
    float GetEffectScale(const SSkillEffectPhase* pPhase, const CICharactor* pOwner)
    {
        if ((pPhase->dwScriptFlags & SSkillEffectPhase::SCRIPT_0x2000) && pPhase->fScript94 != 0.0f)
            return pOwner->m_fScale * pPhase->fScript94;
        return pOwner->m_fScale;
    }

    // Start the default animation nIndex of the loose model pModel through the shared player.
    void PlayModelDefaultAnimation(ICompoundObj* pModel, int nIndex)
    {
        g_DecoAnimationPlayer.m_pAnim = pModel;
        g_DecoAnimationPlayer.PlayDefaultAnimation(nIndex, 0, 0, 0, 1.0f, 1.0f);
        g_DecoAnimationPlayer.m_pAnim = NULL;
    }
}

// 0xA556B0
CIDecoStopObj::CIDecoStopObj()
{
    // The CIObject base ctor (0x9C4860) runs first, then both vptrs; m_effect gets the opaque, finished fade.
    m_effect.fHeightOffset = 0.0f;
    m_effect.byFlag30  = 1;
    m_effect.pModel    = NULL;
    m_effect.pEffect   = NULL;
    m_effect.dwEntityId = 0;
    m_effect.pChildren = NULL;
    m_byRotationAxis   = ROTATION_AXIS_Y;
    m_bSoundPending    = 1;
    m_vOffset          = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    m_nSoundDelay      = 0;
    m_bStopped         = 0;
    m_pPhase           = NULL;
}

// 0xA55340
CIDecoStopObj::~CIDecoStopObj()
{
    if (m_effect.pModel)
        AnimInstance_Release(m_effect.pModel, NULL);
    if (m_effect.pEffect)
        m_effect.pEffect->Release();
    m_effect.ClearChildEffects();
    // ~CIObject (0x9C4980) follows.
}

// 0xA55780
CIDecoStopObj* CIDecoStopObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDecoStopObj));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDecoStopObj();
}

// 0xA55320
void CIDecoStopObj::DestroyObject(CIDecoStopObj* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1 (0xA554E0).
    if (pObject)
    {
        pObject->~CIDecoStopObj();
        MemCacheFree(pObject);
    }
}

// 0xA553E0 (slot 0)
void* CIDecoStopObj::GetClassMetadataAddress()
{
    return &g_CIDecoStopObjRuntimeClass;
}

// 0xA554D0 (slot 1)
INT_PTR CIDecoStopObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDecoStopObjRuntimeClass.pParent;
}

// 0xA553F0 (slot 10)
void CIDecoStopObj::Render()
{
    CIObject::Render();
    if (m_effect.pModel && !m_bStopped)
        g_GlobalObj.GetRenderer()->QueueRenderItem(m_effect.pModel, NULL);   // accessor 0xBBDA90
    if (m_effect.pEffect)
        m_effect.pEffect->Render();
    m_effect.RenderChildEffects();
}

// 0xA55450
void CIDecoStopObj::InitializeEffectAtPosition(const LString* pstrEffect, WORD wRegionId,
                                               const D3DXVECTOR3* pvPosition, float fYaw)
{
    IEasyFxSystem* pEffects = g_GlobalObj.GetEffectManager();   // accessor 0xBBDBA0
    pEffects->CreateEffect(pstrEffect, &m_effect.pEffect);
    m_effect.pEffect->SetAlpha(kAlphaOpaque);
    m_wRegionId = wRegionId;
    m_vLocalPos = *pvPosition;
    UpdateWorldPosition(1);
    SetAngle(fYaw);
}

// 0xA55500 (slot 15)
void CIDecoStopObj::OnTransformChanged(int nKind, INT_PTR /*nParam*/)
{
    if (nKind == TRANSFORM_POSITION)
    {
        m_vWorldPos += m_vOffset;
        if (m_effect.pModel)
            m_effect.pModel->SetPosition(&m_vWorldPos);
        if (m_effect.pEffect)
            m_effect.pEffect->SetPosition(&m_vWorldPos);
    }
    else if (nKind == TRANSFORM_ANGLE)
    {
        if (m_effect.pModel)
            m_effect.pModel->SetYaw(m_fYaw);
        if (m_effect.pEffect)
        {
            // The yaw around the effect's axis (0x9ECC10 / 0x43CDA0 / 0xA4D820), placed at the offset position.
            D3DXMATRIX matTransform;
            switch (m_byRotationAxis)
            {
            case ROTATION_AXIS_X: D3DXMatrixRotationX(&matTransform, m_fYaw); break;
            case ROTATION_AXIS_Y: Matrix44_RotationY(reinterpret_cast<Matrix44*>(&matTransform), m_fYaw); break;   // the transpose of D3DXMatrixRotationY
            case ROTATION_AXIS_Z: D3DXMatrixRotationZ(&matTransform, m_fYaw); break;
            default:              D3DXMatrixIdentity(&matTransform);          break;
            }
            matTransform._41 = m_vWorldPos.x + m_vOffset.x;
            matTransform._42 = m_vWorldPos.y + m_vOffset.y;
            matTransform._43 = m_vWorldPos.z + m_vOffset.z;
            m_effect.pEffect->SetTransform(&matTransform);
        }
    }
}

// 0xA557F0
void CIDecoStopObj::LoadEffect(const SSkillEffectPhase* pPhase, CICharactor* pOwner)
{
    const BYTE byDisplay = GetCurrentDisplayConfig()->current.byEffectDetail;
    if (pOwner && !ShouldDisplayEntityEffect(byDisplay, pOwner->m_dwEntityId))
        return;

    switch (pPhase->byResourceKind)
    {
    case RESOURCE_MODEL:
        m_effect.pModel = AnimInstance_Acquire(pPhase->pResourceFile, 0, 1);
        if (m_effect.pModel)
        {
            if (pOwner)
                m_effect.pModel->SetAnimationSpeed(GetEffectScale(pPhase, pOwner));   // the model's scale
            PlayModelDefaultAnimation(m_effect.pModel, kAnimationLoad);
        }
        else if (g_pCGInterface && g_pLocalPlayer->GetAccountFlag0())
        {
            // A GM sees the missing model file.
            const LWString strFile = MultiToLWString(pPhase->pResourceFile->c_str());
            g_pCGInterface->ShowSystemMessageColorFormat(kGmTextAlpha, kGmTextColor, 1, s_szBsrMissing,
                                                         strFile.c_str());
        }
        break;

    case RESOURCE_EFFECT:
    {
        IEasyFxSystem* pEffects = g_GlobalObj.GetEffectManager();   // accessor 0xBBDBA0
        pEffects->CreateEffect(pPhase->pResourceFile, &m_effect.pEffect);
        m_effect.pEffect->SetAlpha(kAlphaOpaque);
        if (pOwner)
            m_effect.pEffect->SetScale(GetEffectScale(pPhase, pOwner));
        break;
    }

    case RESOURCE_WEAPON:
        if (pOwner)
        {
            const CCObjCharacter* pModel = static_cast<const CCObjCharacter*>(pOwner->m_pAnimation);
            SItemRecord* pWeapon = pModel->GetEquippedItemData(kWeaponSlot);
            if (pWeapon && !pWeapon->strModelFile.empty())
            {
                m_effect.pModel = AnimInstance_Acquire(&pWeapon->strModelFile, 0, 1);
                pOwner->ApplyActionFlagRule(1, 1, 1, NULL, 0, 0, 0);
            }
        }
        break;
    }
}

// 0xA55AC0
void CIDecoStopObj::InitializeSkillEffect(const SSkillEffectPhase* pPhase, WORD wRegionId,
                                          const D3DXVECTOR3* pvPosition, float fYaw)
{
    m_pPhase = pPhase;
    LoadEffect(pPhase, NULL);
    if (m_effect.pModel)
    {
        m_effect.pModel->SetAttachedCallback(static_cast<CAnimationCallback*>(this));
        PlayModelDefaultAnimation(m_effect.pModel, kAnimationSkill);
    }
    m_wRegionId = wRegionId;
    m_vLocalPos = *pvPosition;
    UpdateWorldPosition(1);
    SetAngle(fYaw);
}

// 0xA55B70
void CIDecoStopObj::FinishEffect()
{
    if (m_pPhase && m_pPhase->pSound9C)
        g_pSoundBody->PlayOneShotSound(*m_pPhase->pSound9C, reinterpret_cast<const Vector3*>(&m_vWorldPos),
                                       kSoundScale);
    if (g_pEntityManager->FindEntity(m_dwEntityId))
        g_pEntityManager->DeferEntityRemoval(this);
}

// 0xA55BD0 (CAnimationCallback slot 1)
int CIDecoStopObj::OnAnimationEvent(int nEvent, INT_PTR /*nParam2*/, int /*nParam3*/)
{
    if (nEvent != ANIMATION_EVENT_END)
        return 0;
    if (g_pEntityManager->FindEntity(m_dwEntityId))
        g_pEntityManager->DeferEntityRemoval(this);
    return 0;
}

// 0xA55C10 (slot 9)
void CIDecoStopObj::Update()
{
    if (m_bSoundPending)
    {
        m_nSoundDelay -= g_dwElapsedTime;
        if (m_nSoundDelay > 0)
            return;
        m_bSoundPending = 0;
        if (m_pPhase && m_pPhase->pSound98)
            g_pSoundBody->PlayOneShotSound(*m_pPhase->pSound98, reinterpret_cast<const Vector3*>(&m_vWorldPos),
                                           kSoundScale);
    }
    if (m_effect.pModel)
        m_effect.pModel->Update(g_dwElapsedTime, 1, 0.0f);
    if (m_effect.pEffect && !m_effect.pEffect->Update(g_nFrameTickDelta))
        FinishEffect();
}
