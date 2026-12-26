#include "CIFConsoleObj.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CRStateMgr.h"                         // g_RStateMgr
#include "STransformCache.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <string.h>                             // memcpy

// 0x00EE7888 (registered at 0xD65900): "CIFConsoleObj", sizeof 0x1A8, base CIObject.
SGWndRuntimeClass g_CIFConsoleObjRuntimeClass("CIFConsoleObj", CIFConsoleObj::CreateObject,
                                              CIFConsoleObj::DestroyObject, &g_CIObjectRuntimeClass,
                                              sizeof(CIFConsoleObj), 0);

namespace
{
    const float    kRegionCenter    = 960.0f;   // half a region (1920 units)
    const float    kBoxHalfSize     = 960.0f;
    const float    kCenterRaise     = 10.0f;    // the box centre above the player
    const float    kBoxTop          = 15.0f;    // the top corners above the centre
    const float    kBoxBottom       = 75.0f;    // the bottom corners below it
    const float    kWorldRaise      = 42.0f;    // Update: the world transform above the player
    const DWORD    kVertexFVF       = D3DFVF_XYZ | D3DFVF_DIFFUSE;
    const D3DCOLOR kRed             = 0xFFFF0000;
    const D3DCOLOR kGreen           = 0xFF00FF00;
    const D3DCOLOR kBlue            = 0xFF0000FF;
    const D3DCOLOR kWhite           = 0xFFFFFFFF;
    const D3DCOLOR kClearYellow     = 0x00FFFF00;   // (alpha 0)

    // The four walls (two triangles each) of the box: top corners 0..3, bottom corners 4..7.
    // The array has all 36 entries of the index buffer, the last 12 zero (the original fills its
    // 72-byte index buffer from a 24-index stack array, so they are whatever follows it on the stack);
    // only the first 24 are drawn.
    const WORD s_awBoxIndices[CIFConsoleObj::INDEX_CAPACITY] =
    {
        0, 3, 7,   0, 7, 4,
        1, 5, 6,   1, 6, 2,
        3, 2, 6,   3, 6, 7,
        0, 4, 5,   0, 5, 1,
    };
}

// --- lifecycle ---------------------------------------------------------------------------------------

// 0x539690
CIFConsoleObj::CIFConsoleObj()
    : m_pVertexBuffer(NULL),
      m_pIndexBuffer(NULL)
{
    D3DXMatrixIdentity(&m_matWorld);
}

// 0x537B20; scalar deleting dtor 0x539720.
CIFConsoleObj::~CIFConsoleObj()
{
    // then ~CIObject (0x9C4980).
}

// 0x53B720
CIFConsoleObj* CIFConsoleObj::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFConsoleObj));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFConsoleObj();
}

// 0x537990
void CIFConsoleObj::DestroyObject(CIFConsoleObj* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFConsoleObj();
        MemCacheFree(pObject);
    }
}

// --- slots -------------------------------------------------------------------------------------------

// 0x537B40 (slot 0)
void* CIFConsoleObj::GetClassMetadataAddress()
{
    return &g_CIFConsoleObjRuntimeClass;
}

// 0x539680 (slot 1)
INT_PTR CIFConsoleObj::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFConsoleObjRuntimeClass.pParent;
}

// 0x53CF00 (slot 7)
void CIFConsoleObj::OnCreate(void* /*pCreateParam*/)
{
    const D3DXVECTOR3 vPlayer = g_pLocalPlayer->m_vLocalPos;
    const D3DXVECTOR3 vCenter(kRegionCenter, vPlayer.y + kCenterRaise, kRegionCenter);
    m_wRegionId = g_pLocalPlayer->m_wRegionId;
    BuildBox(&vCenter, kBoxHalfSize);
}

// 0x537B50 (slot 8)
void CIFConsoleObj::OnDestroy()
{
    if ( m_pIndexBuffer )
        m_pIndexBuffer->Release();
    if ( m_pVertexBuffer )
        m_pVertexBuffer->Release();
}

// 0x537B90 (slot 9)
void CIFConsoleObj::Update()
{
    if ( g_pLocalPlayer )
        m_matWorld._42 = g_pLocalPlayer->m_vLocalPos.y + kWorldRaise;
}

// 0x5523E0 (slot 10)
void CIFConsoleObj::Render()
{
    IDirect3DDevice9* pDevice = g_RStateMgr.m_pDevice;

    // The states touched below, saved (texture-stage states from the cache, else from the device).
    DWORD dwColorOp = g_RStateMgr.GetCachedTextureStageState(0, D3DTSS_COLOROP);
    if ( dwColorOp == CRStateMgr::kInvalidState )
        pDevice->GetTextureStageState(0, D3DTSS_COLOROP, &dwColorOp);
    DWORD dwColorArg1 = g_RStateMgr.GetCachedTextureStageState(0, D3DTSS_COLORARG1);
    if ( dwColorArg1 == CRStateMgr::kInvalidState )
        pDevice->GetTextureStageState(0, D3DTSS_COLORARG1, &dwColorArg1);
    DWORD dwLighting, dwCullMode, dwFillMode;
    g_RStateMgr.GetRenderState(D3DRS_LIGHTING, &dwLighting);
    g_RStateMgr.GetRenderState(D3DRS_CULLMODE, &dwCullMode);
    g_RStateMgr.GetRenderState(D3DRS_FILLMODE, &dwFillMode);
    const D3DMATRIX matSavedWorld = g_RStateMgr.m_pTransformCache->matWorld;

    // Diffuse colour only, unlit, both sides.
    g_RStateMgr.SetFVF(kVertexFVF);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    pDevice->SetStreamSource(0, m_pVertexBuffer, 0, sizeof(SConsoleDebugVertex));
    pDevice->SetIndices(m_pIndexBuffer);
    g_RStateMgr.m_pTransformCache->matWorld = m_matWorld;
    pDevice->SetTransform(D3DTS_WORLD, &m_matWorld);
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, VERTEX_COUNT, 0, INDEX_COUNT / 3);

    // Restore.
    g_RStateMgr.m_pTransformCache->matWorld = matSavedWorld;
    pDevice->SetTransform(D3DTS_WORLD, &matSavedWorld);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, dwColorOp);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, dwColorArg1);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, dwLighting);
    g_RStateMgr.SetRenderState(D3DRS_CULLMODE, dwCullMode);
    g_RStateMgr.SetRenderState(D3DRS_FILLMODE, dwFillMode);
}

// --- box ---------------------------------------------------------------------------------------------

// 0x539740
void CIFConsoleObj::BuildBox(const D3DXVECTOR3* pCenter, float fHalfSize)
{
    const float xMin = pCenter->x - fHalfSize, xMax = pCenter->x + fHalfSize;
    const float zMin = pCenter->z - fHalfSize, zMax = pCenter->z + fHalfSize;
    const float yTop = pCenter->y + kBoxTop,   yBottom = pCenter->y - kBoxBottom;
    const SConsoleDebugVertex aCorners[VERTEX_COUNT] =
    {
        { xMin, yTop,    zMax, kRed   },
        { xMax, yTop,    zMax, kGreen },
        { xMax, yTop,    zMin, kBlue  },
        { xMin, yTop,    zMin, kWhite },
        { xMin, yBottom, zMax, kRed   },
        { xMax, yBottom, zMax, kRed   },
        { xMax, yBottom, zMin, kRed   },
        { xMin, yBottom, zMin, kClearYellow },
    };
    memcpy(m_aVertices, aCorners, sizeof(m_aVertices));

    IDirect3DDevice9* pDevice = g_RStateMgr.m_pDevice;
    if ( !m_pVertexBuffer )
        pDevice->CreateVertexBuffer(sizeof(m_aVertices), 0, kVertexFVF, D3DPOOL_DEFAULT, &m_pVertexBuffer, NULL);
    void* pData;
    m_pVertexBuffer->Lock(0, sizeof(m_aVertices), &pData, 0);
    memcpy(pData, m_aVertices, sizeof(m_aVertices));
    m_pVertexBuffer->Unlock();

    if ( !m_pIndexBuffer )
        pDevice->CreateIndexBuffer(sizeof(s_awBoxIndices), 0, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &m_pIndexBuffer, NULL);
    m_pIndexBuffer->Lock(0, sizeof(s_awBoxIndices), &pData, 0);
    memcpy(pData, s_awBoxIndices, sizeof(s_awBoxIndices));
    m_pIndexBuffer->Unlock();
}
