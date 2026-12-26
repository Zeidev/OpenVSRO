#include "CCamerWorkingObject.h"
#include "CCameraScenario.h"
#include "CRStateMgr.h"                         // g_RStateMgr
#include "STransformCache.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <string.h>                             // memcpy

#include "STrackedSizePool.h"                   // g_TrackedSizePool, TrackedSizePool_Allocate

// 0x00EE73A0 (registered at 0xD65140): "CCamerWorkingObject", sizeof 0x18C, base CIObject.
SGWndRuntimeClass g_CCamerWorkingObjectRuntimeClass("CCamerWorkingObject", CCamerWorkingObject::CreateObject,
                                                    CCamerWorkingObject::DestroyObject, &g_CIObjectRuntimeClass,
                                                    sizeof(CCamerWorkingObject), 0);

namespace
{
    const DWORD kVertexFVF   = D3DFVF_XYZ | D3DFVF_DIFFUSE;
    const DWORD kFarColor    = 0xFFFF0000;   // red: the far face and the path line
    const DWORD kNearColor   = 0xFF0000FF;   // blue: the near face
    const float kNearScale   = 0.5f;         // the near face is half as large
    const float kGizmoSize   = 5.0f;         // OnCreate's half size
    // The 12 triangles of the gizmo.
    const WORD s_awGizmoIndices[CCamerWorkingObject::INDEX_COUNT] =
    {
        0, 1, 2,  0, 2, 3,  4, 6, 5,  4, 7, 6,  0, 3, 7,  0, 7, 4,
        1, 5, 6,  1, 6, 2,  3, 2, 6,  3, 6, 7,  0, 4, 5,  0, 5, 1,
    };
}

// 0x4E0180
CCamerWorkingObject::CCamerWorkingObject()
    : m_pVertexBuffer(NULL)
    , m_pIndexBuffer(NULL)
    , m_bDrawPath(TRUE)
    , m_pScenario(NULL)
{
}

// 0x4DF0F0
CCamerWorkingObject::~CCamerWorkingObject()
{
    // Nothing of its own; ~CIObject (0x9C4980) follows.
}

// 0x4E0EF0
CCamerWorkingObject* CCamerWorkingObject::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CCamerWorkingObject));
    if (!pBlock)
        return NULL;
    return new (pBlock) CCamerWorkingObject();
}

// 0x4DF090
void CCamerWorkingObject::DestroyObject(CCamerWorkingObject* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1 (0x4E01C0).
    if (pObject)
    {
        pObject->~CCamerWorkingObject();
        MemCacheFree(pObject);
    }
}

// 0x4DF140 (slot 0)
void* CCamerWorkingObject::GetClassMetadataAddress()
{
    return &g_CCamerWorkingObjectRuntimeClass;
}

// 0x4DFF50 (slot 1)
INT_PTR CCamerWorkingObject::GetClassMetadataValue()
{
    return (INT_PTR)g_CCamerWorkingObjectRuntimeClass.pParent;
}

// 0x4E76E0 (slot 7)
void CCamerWorkingObject::OnCreate(void* /*pCreateParam*/)
{
    m_pScenario = new CCameraScenario;
    const D3DXVECTOR3 vOrigin(0.0f, 0.0f, 0.0f);
    CreateDebugMesh(&vOrigin, kGizmoSize);
}

// 0x4E7F30 (slot 8)
void CCamerWorkingObject::OnDestroy()
{
    if (m_pIndexBuffer)
        m_pIndexBuffer->Release();
    if (m_pVertexBuffer)
        m_pVertexBuffer->Release();
    if (m_pScenario)
    {
        delete m_pScenario;
        m_pScenario = NULL;
    }
}

// 0x4E04E0
void CCamerWorkingObject::SetCameraPose(const WORD* pwRegionId, const D3DXVECTOR3* pvLookAt, const float* pafTrack)
{
    m_wRegionId = *pwRegionId;
    m_vLookAt   = *pvLookAt;
    for (int i = 0; i < 4; ++i)
        m_afTrack[i] = pafTrack[i];
}

// 0x4E0540
void CCamerWorkingObject::GetCameraPose(WORD* pwRegionId, D3DXVECTOR3* pvLookAt, float* pafTrack) const
{
    *pwRegionId = m_wRegionId;
    *pvLookAt   = m_vLookAt;
    for (int i = 0; i < 4; ++i)
        pafTrack[i] = m_afTrack[i];
}

// 0x4E01E0
void CCamerWorkingObject::CreateDebugMesh(const D3DXVECTOR3* pvCenter, float fHalfSize)
{
    const float x = pvCenter->x, y = pvCenter->y, z = pvCenter->z;
    const float h = fHalfSize;
    const float n = kNearScale * fHalfSize;
    const SConsoleDebugVertex aCorners[VERTEX_COUNT] =
    {
        { x - h, y + h, z + h, kFarColor  },
        { x + h, y + h, z + h, kFarColor  },
        { x + n, y + n, z - n, kNearColor },
        { x - n, y + n, z - n, kNearColor },
        { x - h, y - h, z + h, kFarColor  },
        { x + h, y - h, z + h, kFarColor  },
        { x + n, y - n, z - n, kNearColor },
        { x - n, y - n, z - n, kNearColor },
    };
    memcpy(m_aVertices, aCorners, sizeof(m_aVertices));

    IDirect3DDevice9* pDevice = g_RStateMgr.m_pDevice;
    void* pData;
    pDevice->CreateVertexBuffer(sizeof(m_aVertices), 0, kVertexFVF, D3DPOOL_DEFAULT, &m_pVertexBuffer, NULL);
    m_pVertexBuffer->Lock(0, sizeof(m_aVertices), &pData, 0);
    memcpy(pData, m_aVertices, sizeof(m_aVertices));
    m_pVertexBuffer->Unlock();

    pDevice->CreateIndexBuffer(sizeof(s_awGizmoIndices), 0, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &m_pIndexBuffer, NULL);
    m_pIndexBuffer->Lock(0, sizeof(s_awGizmoIndices), &pData, 0);
    memcpy(pData, s_awGizmoIndices, sizeof(s_awGizmoIndices));
    m_pIndexBuffer->Unlock();
}

// 0x4E7770 (slot 10)
void CCamerWorkingObject::Render()
{
    if (!m_bDrawPath || !m_pScenario->GetFrames())
        return;
    IDirect3DDevice9* pDevice = g_RStateMgr.m_pDevice;

    // The states touched below, saved (texture-stage states from the cache, else from the device).
    DWORD dwColorOp = g_RStateMgr.GetCachedTextureStageState(0, D3DTSS_COLOROP);
    if (dwColorOp == CRStateMgr::kInvalidState)
        pDevice->GetTextureStageState(0, D3DTSS_COLOROP, &dwColorOp);
    DWORD dwColorArg1 = g_RStateMgr.GetCachedTextureStageState(0, D3DTSS_COLORARG1);
    if (dwColorArg1 == CRStateMgr::kInvalidState)
        pDevice->GetTextureStageState(0, D3DTSS_COLORARG1, &dwColorArg1);
    DWORD dwLighting;
    g_RStateMgr.GetRenderState(D3DRS_LIGHTING, &dwLighting);
    const D3DMATRIX matSavedWorld = g_RStateMgr.m_pTransformCache->matWorld;

    // Diffuse colour only, unlit.
    g_RStateMgr.SetFVF(kVertexFVF);
    g_RStateMgr.SetTexture(0, NULL);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    pDevice->SetStreamSource(0, m_pVertexBuffer, 0, sizeof(SConsoleDebugVertex));
    pDevice->SetIndices(m_pIndexBuffer);

    // The gizmo at every preview frame.
    LList<SCameraScenarioFrame*>::Type* pFrames = m_pScenario->GetFrames();
    for (LList<SCameraScenarioFrame*>::Type::iterator it = pFrames->begin(); it != pFrames->end(); ++it)
    {
        const D3DXMATRIX& matFrame = (*it)->matRotation;
        g_RStateMgr.m_pTransformCache->matWorld = matFrame;
        pDevice->SetTransform(D3DTS_WORLD, &matFrame);
        g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, VERTEX_COUNT, 0, INDEX_COUNT / 3);
    }

    // The current key's gizmo in wireframe.
    const D3DXMATRIX* pmatCurrent = m_pScenario->GetCurrentFrameMatrix();
    if (pmatCurrent)
    {
        g_RStateMgr.SetRenderState(D3DRS_FILLMODE, D3DFILL_WIREFRAME);
        g_RStateMgr.m_pTransformCache->matWorld = *pmatCurrent;
        pDevice->SetTransform(D3DTS_WORLD, pmatCurrent);
        g_RStateMgr.DrawIndexedPrimitive(D3DPT_TRIANGLELIST, 0, 0, VERTEX_COUNT, 0, INDEX_COUNT / 3);
        g_RStateMgr.SetRenderState(D3DRS_FILLMODE, D3DFILL_SOLID);
    }

    // A red line through the frames' eye points (look-at + to-eye), one segment per draw.
    const UINT nFrames = pFrames->size();
    if (nFrames >= 2)
    {
        SConsoleDebugVertex* pLine = static_cast<SConsoleDebugVertex*>(
            TrackedSizePool_Allocate(nFrames * sizeof(SConsoleDebugVertex)));
        SConsoleDebugVertex* pVertex = pLine;
        LList<SCameraScenarioFrame*>::Type::iterator it = pFrames->begin();
        for (UINT i = 0; i < nFrames; ++i, ++it, ++pVertex)
        {
            const SCameraScenarioFrame* pFrame = *it;
            pVertex->x       = pFrame->vLookAt.x + pFrame->vToEye.x;
            pVertex->y       = pFrame->vLookAt.y + pFrame->vToEye.y;
            pVertex->z       = pFrame->vLookAt.z + pFrame->vToEye.z;
            pVertex->dwColor = kFarColor;
        }
        D3DXMATRIX matIdentity;
        D3DXMatrixIdentity(&matIdentity);
        g_RStateMgr.m_pTransformCache->matWorld = matIdentity;
        pDevice->SetTransform(D3DTS_WORLD, &matIdentity);
        g_RStateMgr.SetFVF(kVertexFVF);
        for (UINT i = 0; i + 1 < nFrames; ++i)
            g_RStateMgr.DrawPrimitiveUP(D3DPT_LINELIST, 1, &pLine[i], sizeof(SConsoleDebugVertex));
        g_TrackedSizePool.Free(pLine);
    }

    // Restore.
    g_RStateMgr.m_pTransformCache->matWorld = matSavedWorld;
    pDevice->SetTransform(D3DTS_WORLD, &matSavedWorld);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, dwColorOp);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, dwColorArg1);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, dwLighting);
}
