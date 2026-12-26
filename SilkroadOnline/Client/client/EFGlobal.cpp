#include "EFGlobal.h"

#include <string.h>                 // memset

#include "CEFMesh.h"
#include "CPrimAnimation.h"
#include "CPrimMesh.h"              // CPrimMesh::PrimMeshHeader / Elem44: the .bms header and vertex
#include "CRStateMgr.h"             // g_RStateMgr (0x01112428): the D3D9 device
#include "CVBDynamic.h"             // g_DynamicVB (0x1119F58)
#include "DDJTexture.h"             // LoadJmxDdjTextureFromFileSystem
#include "EasyFx.h"                 // g_pEFFileManager
#include "Matrix.h"
#include "SEFControllerRegistry.h"  // g_bEFControllerMode
#include "Vector.h"
#include "GFXFileManager/FileManager.h"
#include "GFXFileManager/JArchiveFm.h"

SEFResourceCaches g_EFResourceCaches;   // 0x01119ED0

// The file names of the cached values (the reverse of the caches), for the save of the effect files.
LMap<IDirect3DTexture9*, LString>::Type g_EFTextureNames;      // 0x01119FA8
LMap<CEFMesh*, LString>::Type           g_EFMeshNames;         // 0x01119FB4
LMap<CPrimAnimation*, LString>::Type    g_EFAnimationNames;    // 0x01119FC0

D3DXMATRIX g_matEFBillboard;            // 0xEDBDE8
D3DXMATRIX g_matEFBillboardUp;          // 0xEDBE28
D3DXMATRIX g_matEFView;                 // 0xEDBE68
D3DXMATRIX g_matEFProjection;           // 0xEDBEA8
D3DXMATRIX g_matEFViewProjection;       // 0xEDBEE8
D3DXMATRIX g_matEFInvViewProjection;    // 0xEDBF28

CVertexShader*           g_pEFParticleShader = NULL;    // 0x01119EB0
CIBDynamic<WORD>         g_EFDynamicIB;         // 0xEDBF68
LVector<WORD>::Type      g_EFStagingIndices;    // 0x1119F48
LVector<SEFVertex>::Type g_EFStagingVertices;   // 0x1119F98

// ---- SEFResourceCaches ---------------------------------------------------------------------------

// 0xCB86D0
SEFResourceCaches::SEFResourceCaches()
    : m_textures(256), m_meshes(256), m_animations(256)
{
    m_textures.m_pfnLoad      = &SEFResourceCaches::LoadTexture;
    m_textures.m_pfnRelease   = &SEFResourceCaches::ReleaseTexture;
    m_textures.m_pOwner       = this;
    m_meshes.m_pfnLoad        = &SEFResourceCaches::LoadMesh;
    m_meshes.m_pfnRelease     = &SEFResourceCaches::ReleaseMesh;
    m_meshes.m_pOwner         = this;
    m_animations.m_pfnLoad    = &SEFResourceCaches::LoadAnimation;
    m_animations.m_pfnRelease = &SEFResourceCaches::ReleaseAnimation;
    m_animations.m_pOwner     = this;
}

// 0xCB0E90
BOOL SEFResourceCaches::LoadTexture(void* /*pOwner*/, const LString& name, IDirect3DTexture9** ppTexture)
{
    *ppTexture = LoadJmxDdjTextureFromFileSystem(g_RStateMgr.m_pDevice, g_pEFFileManager, name, FALSE);
    return TRUE;
}

// 0xCB1D50
BOOL SEFResourceCaches::LoadMesh(void* /*pOwner*/, const LString& name, CEFMesh** ppMesh)
{
    CEFMesh* pMesh = new CEFMesh;
    *ppMesh = pMesh;

    CJArchiveFm archive;
    g_pEFFileManager->OpenArchive(&archive, name.c_str(), GENERIC_READ, 0);

    // The 0x3C-byte header ("JMXVBMS 0110", not checked): the vertex section at +0x0C, the triangle
    // section at +0x14.
    CPrimMesh::PrimMeshHeader header;
    memset(&header, 0, sizeof(header));
    archive.ReadRaw(&header, sizeof(header));

    // The vertices: positions and the first texture coordinates of the 44-byte file vertices, white.
    archive.Seek(header.field0C, FILE_BEGIN);
    int nVertices;
    archive.ReadValue(nVertices);
    SEFVertex* pVertex = pMesh->AllocVertices((WORD)nVertices);
    LVector<CPrimMesh::Elem44>::Type fileVertices(nVertices);
    archive.ReadRaw(&fileVertices[0], sizeof(CPrimMesh::Elem44) * nVertices);
    for (int i = 0; i < nVertices; ++i, ++pVertex)
    {
        const CPrimMesh::Elem44& source = fileVertices[i];
        pVertex->x = source.pos[0];
        pVertex->y = source.pos[1];
        pVertex->z = source.pos[2];
        pVertex->color = 0xFFFFFFFF;
        pVertex->u = source.uv[0];
        pVertex->v = source.uv[1];
    }

    // The triangles: three 16-bit indices each.
    archive.Seek(header.field14, FILE_BEGIN);
    int nTriangles;
    archive.ReadValue(nTriangles);
    pMesh->AllocIndices((WORD)(3 * nTriangles));
    archive.ReadRaw(pMesh->m_pIndices, 6 * nTriangles);
    return TRUE;
}

// 0xCB3590
BOOL SEFResourceCaches::LoadAnimation(void* /*pOwner*/, const LString& name, CPrimAnimation** ppAnimation)
{
    *ppAnimation = new CPrimAnimation;
    LString path(name);
    if (!(*ppAnimation)->Load(g_pEFFileManager, &path))
    {
        delete *ppAnimation;
        *ppAnimation = NULL;
        return FALSE;
    }
    return TRUE;
}

// 0xCAFCD0
void SEFResourceCaches::ReleaseTexture(void* /*pOwner*/, IDirect3DTexture9* pTexture)
{
    if (pTexture)
        pTexture->Release();
}

// 0xCAFCF0
void SEFResourceCaches::ReleaseMesh(void* /*pOwner*/, CEFMesh* pMesh)
{
    delete pMesh;
}

// 0xCAFD10
void SEFResourceCaches::ReleaseAnimation(void* /*pOwner*/, CPrimAnimation* pAnimation)
{
    delete pAnimation;
}

// ---- acquire / release by name -------------------------------------------------------------------

namespace
{
    // The shared body of 0xCB8770 / 0xCB87C0 / 0xCB8810.
    template <class V>
    V AcquireByName(SRefCache<LString, V>& cache, typename LMap<V, LString>::Type& names, const LString& name)
    {
        if (name.empty())
            return NULL;
        V value = cache.Acquire(name);
        names[value] = name;
        return value;
    }

    // The shared body of 0xCB7180 / 0xCB7210 / 0xCB72A0: the last reference forgets the name.
    template <class V>
    void ReleaseValue(SRefCache<LString, V>& cache, typename LMap<V, LString>::Type& names, V value)
    {
        if (!value)
            return;
        typename LMap<V, LString>::Type::iterator it = names.find(value);
        if (it != names.end() && !cache.Release(it->second))
            names.erase(it);
    }

    // The shared body of 0xCB39E0 / 0xCB3A50 / 0xCB3AC0.
    template <class V>
    void GetName(typename LMap<V, LString>::Type& names, V value, LString& name)
    {
        if (!value)
            return;
        typename LMap<V, LString>::Type::iterator it = names.find(value);
        if (it != names.end())
            name = it->second;
    }
}

// 0xCB8770
IDirect3DTexture9* AcquireEFTextureByName(const LString& name)
{
    return AcquireByName(g_EFResourceCaches.m_textures, g_EFTextureNames, name);
}

// 0xCB87C0
CEFMesh* AcquireEFMeshByName(const LString& name)
{
    return AcquireByName(g_EFResourceCaches.m_meshes, g_EFMeshNames, name);
}

// 0xCB8810
CPrimAnimation* AcquireEFAnimationByName(const LString& name)
{
    return AcquireByName(g_EFResourceCaches.m_animations, g_EFAnimationNames, name);
}

// 0xCB7180
void ReleaseEFTexture(IDirect3DTexture9* pTexture)
{
    ReleaseValue(g_EFResourceCaches.m_textures, g_EFTextureNames, pTexture);
}

// 0xCB7210
void ReleaseEFMesh(CEFMesh* pMesh)
{
    ReleaseValue(g_EFResourceCaches.m_meshes, g_EFMeshNames, pMesh);
}

// 0xCB72A0
void ReleaseEFAnimation(CPrimAnimation* pAnimation)
{
    ReleaseValue(g_EFResourceCaches.m_animations, g_EFAnimationNames, pAnimation);
}

// 0xCB39E0
void GetEFTextureName(IDirect3DTexture9* pTexture, LString& name)
{
    GetName(g_EFTextureNames, pTexture, name);
}

// 0xCB3A50
void GetEFMeshName(CEFMesh* pMesh, LString& name)
{
    GetName(g_EFMeshNames, pMesh, name);
}

// 0xCB3AC0
void GetEFAnimationName(CPrimAnimation* pAnimation, LString& name)
{
    GetName(g_EFAnimationNames, pAnimation, name);
}

// ---- camera matrices -----------------------------------------------------------------------------

// 0xCB0EE0
void UpdateEFViewMatrices()
{
    g_matEFViewProjection = g_matEFView;
    g_matEFViewProjection *= g_matEFProjection;

    // The transposed view: its 3x3 is the inverse view rotation; the translation row is cleared.
    D3DXMatrixTranspose(&g_matEFBillboard, &g_matEFView);
    g_matEFBillboard._41 = 0.0f;
    g_matEFBillboard._42 = 0.0f;
    g_matEFBillboard._43 = 0.0f;
    // The same with its second row replaced by the world up axis.
    D3DXMatrixTranspose(&g_matEFBillboardUp, &g_matEFView);
    g_matEFBillboardUp._21 = 0.0f;
    g_matEFBillboardUp._22 = 1.0f;
    g_matEFBillboardUp._23 = 0.0f;

    D3DXMatrixInverse(&g_matEFInvViewProjection, NULL, &g_matEFViewProjection);
}

// ---- renderer buffers ----------------------------------------------------------------------------

// 0xCB7140
void AllocateEFStagingBuffers()
{
    size_t nCount = g_bEFControllerMode ? 25000 : 2500;
    g_EFStagingIndices.resize(nCount, 0);
    g_EFStagingVertices.resize(nCount, SEFVertex());
}

// 0xCB1740
void CreateEFDeviceObjects()
{
    UINT nIndices = 0x100000;
    g_EFDynamicIB.Create(&nIndices, 0);
    int nFvf = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;   // 0x142
    int nVertices = 0xAAAA;
    g_DynamicVB.InitializeDescriptor(&nFvf, sizeof(SEFVertex), &nVertices, 0);
}

// 0xCB0F60
void ReleaseEFDeviceObjects()
{
    g_EFDynamicIB.Release();
    g_DynamicVB.Release();
}

// ---- animation samples ---------------------------------------------------------------------------

// 0xCB1790
void SampleAnimationPositions(CPrimAnimation* pAnimation, LVector<Vector>::Type* pPositions, int nCount)
{
    if (!pAnimation->m_loaded)
        pAnimation->IsResourceReady();

    const DWORD dwDuration = pAnimation->m_animation.m_dwDuration;
    if (!dwDuration)
        return;

    const float fStep = (float)((double)dwDuration / (double)nCount);
    STransform7 key;
    key.quat[0] = 0.0f;
    key.quat[1] = 0.0f;
    key.quat[2] = 0.0f;
    key.quat[3] = 1.0f;

    SAnimSampleCursor cursor;   // the key indices carry over when FindKeyframeSpan finds no span
    float fTime = 0.0f;
    for (int i = 0; i < nCount; ++i)
    {
        cursor.dwTime = (DWORD)(__int64)fTime;
        pAnimation->FindKeyframeSpan(cursor);
        pAnimation->SampleTrackKeyframe(cursor, 0, &key);

        Vector& position = (*pPositions)[i];
        position.x = key.trans[0];
        position.y = key.trans[1];
        position.z = key.trans[2];
        fTime += fStep;
    }
}

// 0xCB7330
void BuildAnimationSampleMatrices(CPrimAnimation* pAnimation, LVector<Matrix>::Type* pMatrices, int nCount)
{
    if (!pAnimation->m_loaded)
        pAnimation->IsResourceReady();

    const DWORD dwDuration = pAnimation->m_animation.m_dwDuration;
    if (!dwDuration)
        return;

    const float fStep = (float)((double)dwDuration / (double)nCount);
    STransform7 key;
    key.quat[0] = 0.0f;
    key.quat[1] = 0.0f;
    key.quat[2] = 0.0f;
    key.quat[3] = 1.0f;

    SAnimSampleCursor cursor;
    float fTime = 0.0f;
    for (int i = 0; i < nCount; ++i)
    {
        cursor.dwTime = (DWORD)(__int64)fTime;
        pAnimation->FindKeyframeSpan(cursor);
        pAnimation->SampleTrackKeyframe(cursor, 0, &key);

        Matrix matKey;   // identity
        D3DXMatrixRotationQuaternion(&matKey, reinterpret_cast<const D3DXQUATERNION*>(key.quat));
        matKey._41 = key.trans[0];
        matKey._42 = key.trans[1];
        matKey._43 = key.trans[2];

        Matrix& out = (*pMatrices)[i];
        out = matKey;
        // The original then zeroes the translation row it just stored: only the rotation is kept.
        out._41 = 0.0f;
        out._42 = 0.0f;
        out._43 = 0.0f;
        fTime += fStep;
    }
}
