#include "CIParticleObj.h"
#include "CEntityManager.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CCObjAnimation.h"
#include "Data/RefShopLookups.h"                // g_GlobalDataManager, SItemRecord (GetItemData 0x93F5F0)
#include "GlobalEffectManager.h"                // g_GlobalEffectManager.FindSkillEffectDefByName
#include "SSkillEffectDef.h"
#include "SSkillEffectPhaseGroup.h"
#include "SSkillEffectPhaseTable.h"
#include "SParticleObjCreateParam.h"
#include "CIDecoSkill.h"

// The runtime-class record and class id of CIParticleObj (data of the class registration).
// 0x00EEF6D0 (registered at 0xD763D0): "CIParticleObj", sizeof 0x79C, base CICharactor.
SGWndRuntimeClass g_CIParticleObjRuntimeClass("CIParticleObj", CIParticleObj::CreateObject, CIParticleObj::DestroyObject,
                                              &g_CICharactorRuntimeClass, sizeof(CIParticleObj), 0);



namespace
{
    const double kBoundsRaise       = 500.0;   // dbl_DD24B8: the culling box reaches 500 higher
    const double kEmitHeight        = 8.0;     // dbl_D89240: effects start 8 above the position
    const DWORD  kEmitIntervalMs    = 2000;
}

// 0x9C5010
CIParticleObj::CIParticleObj()
{
    // A plain model; CIObject's ctor left m_pAnimation NULL, CIObject's dtor deletes it.
    m_pAnimation = new CCObjAnimation();
}

// 0x9C50A0; scalar deleting dtor 0x9C51B0.
CIParticleObj::~CIParticleObj()
{
    // Nothing of its own; ~CICharactor (0x9D2900) follows.
}

// 0x9C5140
CIParticleObj* CIParticleObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIParticleObj));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIParticleObj();
}

// 0x9C4FF0
void CIParticleObj::DestroyObject(CIParticleObj* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CIParticleObj();
        MemCacheFree(pObject);
    }
}

// 0x9C5090 (slot 0)
void* CIParticleObj::GetClassMetadataAddress()
{
    return &g_CIParticleObjRuntimeClass;
}

// 0x9C5130 (slot 1)
INT_PTR CIParticleObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CIParticleObjRuntimeClass.pParent;
}

// 0x9C5340 (slot 7)
void CIParticleObj::OnCreate(void* pCreateParam)
{
    const SParticleObjCreateParam* pParam = static_cast<const SParticleObjCreateParam*>(pCreateParam);
    const CICharactor* pSource = pParam->pSource;

    // The source's place (CIObject +0x74..+0x8F), server position and world position.
    m_dwUnknown74 = pSource->m_dwUnknown74;
    m_dwUnknown78 = pSource->m_dwUnknown78;
    m_wRegionId   = pSource->m_wRegionId;
    m_wPad7E      = pSource->m_wPad7E;
    m_vLocalPos   = pSource->m_vLocalPos;
    m_fYaw        = pSource->m_fYaw;
    m_movement.serverPos = pSource->m_movement.serverPos;
    m_vWorldPos   = pSource->m_vWorldPos;

    SItemRecord* pItem = g_GlobalDataManager.GetItemData(pParam->dwItemId);
    m_pSkillRow = g_GlobalEffectManager.FindSkillEffectDefByName(pItem->strCodeName);
    LoadModelWithFallback(&pItem->strAssocFileDrop, 1);
    UpdateWorldPosition(1);
    m_bounds.max.y = (float)(m_bounds.max.y + kBoundsRaise);

    // The repeat count of the first entry of the first group of the particle phase (both
    // bounds-checked).
    const SSkillEffectPhaseGroup* pGroup = m_pSkillRow->apPhaseTables[SSkillEffectDef::PHASE_PARTICLE]->vecGroups[0];
    m_dwEmitCount = pGroup->vecPhase[0].byRepeatCount;
    m_dwEmittedCount = 0;
    m_dwEmitIntervalMs = kEmitIntervalMs;
}

// 0x9C5460 (slot 9)
void CIParticleObj::Update()
{
    CICharactor::Update();
    if (m_dwEmittedCount >= m_dwEmitCount)
    {
        // All started: remove the object once the last effect has finished.
        if (m_decoList.empty() && g_pEntityManager->FindEntity(m_dwEntityId))
            g_pEntityManager->DeferEntityRemoval(this);
        return;
    }
    if (m_dwEmittedCount * m_dwEmitIntervalMs > m_dwElapsedTime)
        return;

    ++m_dwEmittedCount;
    CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
    m_vWorldPos.y = (float)(m_vWorldPos.y + kEmitHeight);
    pDeco->StartSkillAction(0, this, m_pSkillRow, 0, 1, 0);
    m_vWorldPos.y = (float)(m_vWorldPos.y - kEmitHeight);
    AddAttachedEntity(pDeco);
}

// 0x9C50C0 (slot 10)
void CIParticleObj::Render()
{
    CICharactor::Render();
}
