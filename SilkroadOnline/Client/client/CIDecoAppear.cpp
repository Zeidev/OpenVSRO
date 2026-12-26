#include "CIDecoAppear.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIObject.h"                           // the target's model (m_pAnimation->m_pAnim)
#include "CEntityManager.h"                     // g_pEntityManager: FindEntity / DeferEntityRemoval
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime (0x0110F7FC)

namespace
{
    const float kAlphaOpaque = 255.0f;
}

// 0x0110A770 (registered at 0xD770AD): "CIDecoAppear", sizeof 0x60, base CIDeco.
SGWndRuntimeClass g_CIDecoAppearRuntimeClass("CIDecoAppear", CIDecoAppear::CreateObject,
                                             CIDecoAppear::DestroyObject, &g_CIDecoRuntimeClass,
                                             sizeof(CIDecoAppear), 0);

// 0xA489E0
CIDecoAppear::CIDecoAppear()
{
    // The CIDeco base ctor (0xA47C80) runs first, then the CIDecoAppear vptr is stored.
}

// 0xA48A10
CIDecoAppear::~CIDecoAppear()
{
    // The vptr is set to CIDecoAppear's vftable, then ~CIDeco (0xA47CE0) runs.
}

// 0xA48A50
CIDecoAppear* CIDecoAppear::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIDecoAppear));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIDecoAppear();
}

// 0xA489C0
void CIDecoAppear::DestroyObject(CIDecoAppear* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1 (0xA48AC0).
    if (pObject)
    {
        pObject->~CIDecoAppear();
        MemCacheFree(pObject);
    }
}

// 0xA48A00 (slot 0)
void* CIDecoAppear::GetClassMetadataAddress()
{
    return &g_CIDecoAppearRuntimeClass;
}

// 0xA48A40 (slot 1)
INT_PTR CIDecoAppear::GetClassMetadataValue()
{
    return (INT_PTR)g_CIDecoAppearRuntimeClass.pParent;
}

// 0xA48A20
void CIDecoAppear::SetFadeFromZero(DWORD dwTargetEntityId, float fSeconds)
{
    m_fAlpha           = 0.0f;
    m_dwTargetEntityId = dwTargetEntityId;
    m_fAlphaPerSecond  = kAlphaOpaque / fSeconds;
}

// 0xA48AE0 (slot 9)
void CIDecoAppear::Update()
{
    CIObject* pTarget = static_cast<CIObject*>(g_pEntityManager->FindEntity(m_dwTargetEntityId));
    if (pTarget)
    {
        ICompoundObj* pModel = pTarget->m_pAnimation->m_pAnim;
        if (pModel)
        {
            m_fAlpha = m_fAlphaPerSecond * g_fElapsedTime + m_fAlpha;
            if (m_fAlpha <= kAlphaOpaque)
            {
                pModel->SetPackedOpacity((BYTE)(int)m_fAlpha);
                return;
            }
            pModel->SetPackedOpacity(255);
        }
    }

    // Opaque, or nothing left to fade: the decoration removes itself.
    if (g_pEntityManager->FindEntity(m_dwEntityId))
        g_pEntityManager->DeferEntityRemoval(this);
}
