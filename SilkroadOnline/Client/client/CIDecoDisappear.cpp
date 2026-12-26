#include "CIDecoDisappear.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIObject.h"                           // the target's model (m_pAnimation->m_pAnim)
#include "CICharactor.h"                        // GetRiderObject / GetRideObject, g_CICharactorRuntimeClass
#include "CEntityManager.h"                     // g_pEntityManager: FindEntity / DeferEntityRemoval
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime (0x0110F7FC)

namespace
{
    const float kAlphaOpaque = 255.0f;
}

// 0x0110A790 (registered at 0xD770DD): "CIDecoDisappear", sizeof 0x60, base CIDeco.
SGWndRuntimeClass g_CIDecoDisappearRuntimeClass("CIDecoDisappear", CIDecoDisappear::CreateObject,
                                             CIDecoDisappear::DestroyObject, &g_CIDecoRuntimeClass,
                                             sizeof(CIDecoDisappear), 0);

// 0xA49930
CIDecoDisappear::CIDecoDisappear()
{
    // The CIDeco base ctor (0xA47C80) runs first, then the CIDecoDisappear vptr is stored.
}

// 0xA49960
CIDecoDisappear::~CIDecoDisappear()
{
    // The vptr is set to CIDecoDisappear's vftable, then ~CIDeco (0xA47CE0) runs.
}

// 0xA499A0
CIDecoDisappear* CIDecoDisappear::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDecoDisappear));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDecoDisappear();
}

// 0xA49910
void CIDecoDisappear::DestroyObject(CIDecoDisappear* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1 (0xA49A10).
    if (pObject)
    {
        pObject->~CIDecoDisappear();
        MemCacheFree(pObject);
    }
}

// 0xA49950 (slot 0)
void* CIDecoDisappear::GetClassMetadataAddress()
{
    return &g_CIDecoDisappearRuntimeClass;
}

// 0xA49990 (slot 1)
INT_PTR CIDecoDisappear::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDecoDisappearRuntimeClass.pParent;
}

// 0xA49970
void CIDecoDisappear::SetFadeFromFull(DWORD dwTargetEntityId, float fSeconds)
{
    m_fAlpha           = kAlphaOpaque;
    m_dwTargetEntityId = dwTargetEntityId;
    m_fAlphaPerSecond  = kAlphaOpaque / fSeconds;
}

namespace
{
    // The inlined removal: FindEntity(id) guards DeferEntityRemoval.
    void RemoveEntity(CIEntity* pEntity)
    {
        if (g_pEntityManager->FindEntity(pEntity->m_dwEntityId))
            g_pEntityManager->DeferEntityRemoval(pEntity);
    }
}

// 0xA49A30 (slot 9)
void CIDecoDisappear::Update()
{
    CIObject* pTarget = static_cast<CIObject*>(g_pEntityManager->FindEntity(m_dwTargetEntityId));
    if (!pTarget)
    {
        RemoveEntity(this);
        return;
    }

    ICompoundObj* pModel = pTarget->m_pAnimation->m_pAnim;
    const bool bCharacter = pTarget->IsKindOf(&g_CICharactorRuntimeClass);
    m_fAlpha = m_fAlpha - m_fAlphaPerSecond * g_fElapsedTime;
    const float fAlpha = m_fAlpha;

    if (!bCharacter)
    {
        if (fAlpha >= 0.0f)
        {
            pModel->SetPackedOpacity((BYTE)(int)fAlpha);
            return;
        }
    }
    else
    {
        CICharactor* pCharacter = static_cast<CICharactor*>(pTarget);
        if (fAlpha >= 0.0f)
        {
            if (pCharacter->GetRideObject())
            {
                // Riding: the model fades only while the ride is registered.
                if (!pCharacter->GetRideObject()->m_dwGID)
                    return;
                pModel->SetPackedOpacity((BYTE)(int)m_fAlpha);
                return;
            }
            if (!pCharacter->GetRiderObject())
            {
                pModel->SetPackedOpacity((BYTE)(int)m_fAlpha);
                return;
            }
            // Ridden: an unregistered rider fades with the ride.
            CICharactor* pRider = pCharacter->GetRiderObject();
            pModel->SetPackedOpacity((BYTE)(int)m_fAlpha);
            if (!pRider->m_dwGID)
                pRider->m_pAnimation->m_pAnim->SetPackedOpacity((BYTE)(int)m_fAlpha);
            return;
        }

        // Transparent: an unregistered rider goes with the ride.
        if (pCharacter->GetRiderObject())
        {
            CICharactor* pRider = pCharacter->GetRiderObject();
            if (!pRider->m_dwGID)
                RemoveEntity(pRider);
        }
    }

    // Transparent: the decoration and the faded object are removed.
    RemoveEntity(this);
    RemoveEntity(pTarget);
}
