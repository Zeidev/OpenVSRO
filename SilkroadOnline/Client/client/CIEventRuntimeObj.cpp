#include "CIEventRuntimeObj.h"
#include "SGWndRuntimeClass.h"
#include "CIDecoAppear.h"                        // CIDecoAppear::SetFadeFromZero (0xA48A20)
#include "CEntityManager.h"                     // g_pEntityManager (0x0110F7D8)
#include "CCObjAnimation.h"                     // the model
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer::ReadBytes
#include "SEventZoneRecord.h"
#include "Data/CCharacterData.h"                // CCharacterData / SCharacterRecord::strModelFile
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <string.h>                             // memset
#include <new>                                  // placement new

// --- runtime-class record and class data (the unported class registration) ---
// 0x00EE77D8 (registered at 0xD656E0): "CIEventRuntimeObj", sizeof 0x2E8, base CIRuntimeStruct.
SGWndRuntimeClass g_CIEventRuntimeObjRuntimeClass("CIEventRuntimeObj", CIEventRuntimeObj::CreateObject,
                                                  CIEventRuntimeObj::DestroyObject, &g_CIRuntimeStructRuntimeClass,
                                                  sizeof(CIEventRuntimeObj), 0);

// 0x00EE77CC
LSet<DWORD>::Type g_setActiveEventZones;

extern SGWndRuntimeClass g_CIDecoAppearRuntimeClass;   // 0x0110A770  CIDecoAppear (the spawn fade-in)


namespace
{
    // The empty bounding box: min +1e38, max -1e38 (flt_E1B858 / flt_E1B85C).
    const float kEmptyBoundsExtent = 1.0e38f;
    const float kSpawnFadeSeconds  = 2.0f;        // flt_D86ECC

    void ResetTransform(Matrix44* pMatrix)
    {
        memset(pMatrix, 0, sizeof(*pMatrix));
        pMatrix->_11 = 1.0f;
        pMatrix->_22 = 1.0f;
        pMatrix->_33 = 1.0f;
        pMatrix->_44 = 1.0f;
    }
}

// 0x535580
CIEventRuntimeObj::CIEventRuntimeObj()
{
    // The CIRuntimeStruct base ctor (0x56DE60) runs first, then both vptrs.
    m_bounds.min.x = kEmptyBoundsExtent;
    m_bounds.min.y = kEmptyBoundsExtent;
    m_bounds.min.z = kEmptyBoundsExtent;
    m_bounds.max.x = -kEmptyBoundsExtent;
    m_bounds.max.y = -kEmptyBoundsExtent;
    m_bounds.max.z = -kEmptyBoundsExtent;
    ResetTransform(&m_matTransform);
    m_dwZoneId     = 0;
    m_byUnknown284 = 0;
}

// 0x5354F0; scalar deleting dtor 0x535560
CIEventRuntimeObj::~CIEventRuntimeObj()
{
    // Both vptrs are reset, then ~CIRuntimeStruct (0x56DEC0) follows.
}

// 0x535640
CIEventRuntimeObj* CIEventRuntimeObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIEventRuntimeObj));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIEventRuntimeObj();
}

// 0x5354D0
void CIEventRuntimeObj::DestroyObject(CIEventRuntimeObj* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CIEventRuntimeObj();
        MemCacheFree(pObject);
    }
}

// 0x535530 (slot 0)
void* CIEventRuntimeObj::GetClassMetadataAddress()
{
    return &g_CIEventRuntimeObjRuntimeClass;
}

// 0x535550 (slot 1)
INT_PTR CIEventRuntimeObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CIEventRuntimeObjRuntimeClass.pParent;
}

// 0x5356F0 (slot 19)
void CIEventRuntimeObj::Despawn(int bImmediate)
{
    CIGIDObject::Despawn(bImmediate);                          // 0x9C32F0
    g_setActiveEventZones.erase(m_dwZoneId);
}

// 0x535980 (slot 25)
void CIEventRuntimeObj::ReadSpawnData(CMsgStreamBuffer* pMsg)
{
    CIRuntimeStruct::ReadSpawnData(pMsg);                      // 0x56DFA0
    pMsg->ReadBytes(&m_dwZoneId, 4);
    pMsg->ReadBytes(&m_byUnknown284, 1);
    UpdateVisualState();
}

// 0x5359C0
void CIEventRuntimeObj::SetVisualState(BYTE byMode)
{
    m_byUnknown261 = byMode;
    UpdateVisualState();
}

// 0x535750
void CIEventRuntimeObj::UpdateVisualState()
{
    const BYTE byMode = m_byUnknown261;
    if (byMode == MODE_APPEAR)
    {
        g_setActiveEventZones.insert(m_dwZoneId);

        // The zone table is keyed by the full zone id (fix, see FindEventZone). An unknown zone has no model, fade or
        // placement.
        SEventZoneRecord* pZone = g_GlobalDataManager.FindEventZone(m_dwZoneId);
        CCharacterData* pCharacter =
            pZone ? g_GlobalDataManager.FindCharacterDataByCodeName(pZone->astrText50[0]) : NULL;
        if (pCharacter)
        {
            LString strModelPath(pCharacter->GetRecord()->strModelFile);
            if (!strModelPath.empty())
            {
                // The old model is not released (the object has none yet).
                m_pAnimation = new CCObjAnimation();
                LoadModelWithFallback(&strModelPath, 1);
                // No fade-in while the entity manager is locked (the original writes through NULL).
                CIEntity* pAppear = g_pEntityManager->CreateEntity(&g_CIDecoAppearRuntimeClass, NULL);
                if (pAppear)
                    static_cast<CIDecoAppear*>(pAppear)->SetFadeFromZero(m_dwEntityId, kSpawnFadeSeconds);
                m_wRegionId = m_wSpawnRegionId;
                m_vLocalPos = m_vSpawnPos;
                SetAngle(m_fSpawnAngle);
                UpdateWorldPosition(1);
                ResetTransform(&m_matTransform);
                m_pAnimation->PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);   // CCObjAnimation slot 3
            }
        }
    }
    else if (byMode == MODE_HIDE)
    {
        g_setActiveEventZones.erase(m_dwZoneId);
        AddRenderFlags(RENDER_HIDDEN);
    }
}
