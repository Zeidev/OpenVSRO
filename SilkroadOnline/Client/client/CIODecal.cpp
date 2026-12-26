#include "CIODecal.h"
#include "SGWndRuntimeClass.h"
#include <new>                                  // placement new
#include <string.h>                             // strlen
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CIGIDObject.h"                        // GetGidObject (the tracked object)
#include "CICharactor.h"                        // g_CICharactorRuntimeClass
#include "Landscape/MapEngine/SWorld.h"         // g_World (accessor 0x9EDD60 inlined)

// 0x0110AAB8 (registered at 0xD779A0): "CIODecal", sizeof 0x13C, base CIObject.
SGWndRuntimeClass g_CIODecalRuntimeClass("CIODecal", CIODecal::CreateObject, CIODecal::DestroyObject,
                                         &g_CIObjectRuntimeClass, sizeof(CIODecal), 0);

namespace
{
    const float    kDefaultSize  = 10.0f;        // the constructor's decal size
    const D3DCOLOR kDecalColor   = 0xFFFFFFFF;   // Render: -1 (white, opaque)
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0xA62FD0
CIODecal::CIODecal()
    : m_fSize(kDefaultSize),
      m_bShown(TRUE),
      m_nTextureIndex(0),
      m_dwTrackedGID(0)
{
    for (int i = 0; i < TEXTURE_SLOT_COUNT; ++i)
    {
        m_apTexture[i]       = NULL;
        m_apszTextureName[i] = NULL;
    }
    SetAngle(0.0f);
}

// 0xA632B0; scalar deleting dtor 0xA63470.
CIODecal::~CIODecal()
{
    for (int i = 0; i < TEXTURE_SLOT_COUNT; ++i)
    {
        if (m_apszTextureName[i])
        {
            ReleaseCachedTextureByName(LString(m_apszTextureName[i]));
            m_apszTextureName[i] = NULL;
        }
    }
    // then ~CIObject (0x9C4980).
}

// 0xA63230
CIODecal* CIODecal::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIODecal));
    if (!pBlock)
        return NULL;
    return new (pBlock) CIODecal();
}

// 0xA62FB0
void CIODecal::DestroyObject(CIODecal* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if (pObject)
    {
        pObject->~CIODecal();
        MemCacheFree(pObject);
    }
}

// 0xA630D0 (slot 0)
void* CIODecal::GetClassMetadataAddress()
{
    return &g_CIODecalRuntimeClass;
}

// 0xA63220 (slot 1)
INT_PTR CIODecal::GetClassMetadataValue()
{
    return (INT_PTR)g_CIODecalRuntimeClass.pParent;
}

// --- slots ---------------------------------------------------------------------------------------------

// 0xA630E0 (slot 9)
void CIODecal::Update()
{
    if (!m_dwTrackedGID)
        return;

    CIGIDObject* pTarget = CIGIDObject::GetGidObject(m_dwTrackedGID);
    if (pTarget && (!pTarget->IsKindOf(&g_CICharactorRuntimeClass) || pTarget->IsVisible()))
    {
        SetRegionPosition(pTarget->m_wRegionId, &pTarget->m_vLocalPos);
        UpdateWorldPosition(1);
    }
    else
    {
        m_dwTrackedGID = 0;
        m_bShown       = FALSE;
    }
}

// 0xA63160 (slot 10)
void CIODecal::Render()
{
    if (!m_bShown)
        return;

    IDirect3DTexture9* pTexture = m_apTexture[m_nTextureIndex];
    if (pTexture)
        g_World.RenderProjectedShadow(pTexture, &m_vWorldPos, m_fSize, m_fYaw, kDecalColor, TRUE, NULL);
}

// --- members -------------------------------------------------------------------------------------------

// 0xA631E0
void CIODecal::SetPosition(WORD wRegionId, const D3DXVECTOR3* pLocalPos)
{
    m_dwTrackedGID = 0;
    SetRegionPosition(wRegionId, pLocalPos);
    UpdateWorldPosition(1);
    m_nTextureIndex = 0;
    m_bShown        = TRUE;
}

// 0xA633A0
void CIODecal::SetTextureSlot(int nSlot, const char* pszName)
{
    m_apszTextureName[nSlot] = pszName;
    m_apTexture[nSlot]       = AcquireCachedTextureByName(LString(pszName, strlen(pszName)));
}
