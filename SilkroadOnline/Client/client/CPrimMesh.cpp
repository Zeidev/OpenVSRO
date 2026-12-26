#include "CPrimMesh.h"
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include "ResourceMgr.h"  // CResourceMgr::AcquirePrimitive / ReleasePrimitiveRef (the texture primitive)
#include "BSLib/BSDebug.h"   // BSDebugOutput (0x49D640)
#include <new>                            // placement new over a pooled SkinedNavMesh block
#include <string.h>                       // memset / memcpy
#include <stdlib.h>                       // _byteswap_ulong
#include "GFXFileManager/JArchiveFm.h"    // real CJArchiveFm reader (ReadValue/Read/Flush)
#include "GFXFileManager/FileManager.h"   // real IFileManager (OpenArchive 10 / Close 17 / GetFileName 34 /
                                          //                     GetFileSize 35 / Seek 38)
#include "EngineCommon/MemPool.h"         // real CMemPool (the pooled SkinedNavMesh)
#include "EngineCommon/EngineMath.h"      // NavTriangle (the segment / triangle test)
#include <math.h>                         // sqrt

// Foreign callees resolved through the sro_client coverage index (house style: named typed externs at
// their original address; the real symbols resolve at the final client link). This TU compiles into the
// client lib only. CPrim base members and the archive reader (CJArchiveFm) are the ported real symbols.



// -- dev diagnostics -----------------------------------------------------------------------------------

// -- pooled nav sub-mesh: CMemPool<"S00042", SkinedNavMesh, 1000, 1> -----------------------------------
CMemPool<0x5330303034320000ui64, SkinedNavMesh, 1000, 1> g_skinedNavMeshPool;   // 0x1114048 (static initialiser 0xD79C70)

// Source file name cited by this area's asserts (every one is PrimGeometry.cpp, not PrimMesh.cpp).
static const char s_szPrimGeometryFile[] =
    "d:\\project\\silkroadonline\\tools & plugins\\simpleviewer\\objengine\\primgeometry.cpp";

// 0xC121F0 (index name ValidateMeshFileHeader, owner free; original __stdcall). Fetch the open file's
// name for the dev asserts, require at least a 0x3C header, read it, then check the "BMS " signature
// (bytes 4..7) and the "0110" version (bytes 8..11), both stored big-endian. In retail the asserts are
// suppressed and the function returns the pass/fail (FALSE on a short file, a bad version or a missing
// "BMS "). BUG(CL-PRIMMESH-SIG): bytes 0..3 ("JMXV") are never checked.
static BOOL ValidateMeshFileHeader(CJArchiveFm* ar, CPrimMesh::PrimMeshHeader* hdr)
{
    char name[1024];
    ar->m_pFileManager->GetFileName(ar->m_hFile, name, 1024);

    if (ar->m_pFileManager->GetFileSize(ar->m_hFile, 0) < 0x3C)
    {
        if (!BSAssertDialog(326, s_szPrimGeometryFile, "%s, File Version Error.", name))
            __debugbreak();
        return FALSE;
    }

    ar->ReadRaw(hdr, 0x3C);

    const unsigned long fileSignature = _byteswap_ulong(*(const unsigned long*)(hdr->signature + 4));
    const unsigned long fileVersion   = _byteswap_ulong(*(const unsigned long*)(hdr->signature + 8));
    const BOOL isBms = (fileSignature == 0x424D5320);   // "BMS "

    BOOL ok = TRUE;
    if (fileVersion != 0x30313130)                      // "0110"
    {
        if (!BSAssertDialog(338, s_szPrimGeometryFile,
                            "%s, File Version Error. (current %d - file %d)",
                            name, 0x30313130, (int)fileVersion))
            __debugbreak();
        ok = FALSE;
    }
    if (!isBms)
    {
        if (!BSAssertDialog(343, s_szPrimGeometryFile, "%s, File Version Error.", name))
            __debugbreak();
        return FALSE;
    }
    return ok;
}

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xC1B600 (runs from AllocPrimMesh / g_poolPrimMesh.New())
CPrimMesh::CPrimMesh()
{
    // Base CPrim::CPrim() installed the chain and left m_name / m_elements empty with m_formatType =
    // 0xFFFF. The CPrimMesh vftable is installed by the compiler; m_geoSub / m_meshBlock and every
    // LString / LVector member default-construct. Re-select the format and seed the geometry defaults.
    m_formatType = 1;             // .bms selector ("JMXVBMS 0110")
    m_nMaterialIndex    = -1;

    m_dwVertexFlags  = 0;
    m_field40  = 0;
    m_field7C  = 0;

    m_bOwnWind   = 0;
    m_windDir[0] = 0.0f;
    m_windDir[1] = 0.0f;
    m_windDir[2] = 1.0f;
    m_gravity    = 9.8000002f;
    m_gravityWeightScale = 1.0f;
    m_windWeightScale    = 0.0f;
    m_friction   = 0.94999999f;
    m_windChance = 2;

    // Inverted bounding box so the first vertex expands it in every axis.
    m_boundMinX = m_boundMinY = m_boundMinZ =  9.9999997e37f;
    m_boundMaxX = m_boundMaxY = m_boundMaxZ = -9.9999997e37f;

    m_field1A4       = 0;
    m_serializedFlag = 1;
    m_pTexture       = 0;
    m_field200       = 0;
    m_node254        = 0;
}

// 0xC1A3C0 (scalar-deleting thunk 0xC1AF40). Body is ClearElements() only; the member / base teardown is
// compiler-emitted in reverse layout order (m_vec24, ~MeshBlock, the five wideVec, the S block, ~CPrim).
// The call is qualified so a derived override cannot run (the original calls it non-virtually here).
CPrimMesh::~CPrimMesh()
{
    CPrimMesh::ClearElements();
}

// ------------------------------------------------------------------------------------------------
// Virtuals
// ------------------------------------------------------------------------------------------------

// 0xC124C0 (vtable slot 3) - overrides CPrim::WriteToArchive
int CPrimMesh::WriteToArchive(CJArchiveFm* pAr, int nFlags)
{
    if (!CPrim::WriteToArchive(pAr, 0))
        return 0;
    if (nFlags)
        pAr->WriteValue(m_serializedFlag);
    return 1;
}

// 0xC12510 (vtable slot 4) - overrides CPrim::ReadFromArchive
int CPrimMesh::ReadFromArchive(CJArchiveFm* pAr, BOOL bKeepData)
{
    if (!CPrim::ReadFromArchive(pAr, bKeepData))
        return 0;
    if (bKeepData)
        pAr->ReadValue(m_serializedFlag);
    return 1;
}

// 0xC1C170 (vtable slot 1, index name LoadFromFile) - overrides CPrim::OnQueryName
int CPrimMesh::OnQueryName(void* pNamePath, INT_PTR nContext)
{
    // Base stores the source path into CPrim::m_name (see the CPrim::OnQueryName fix).
    if (!CPrim::OnQueryName(pNamePath, nContext))
        return 0;

    CJArchiveFm ar;
    IFileManager* fm = g_GlobalObj.GetFileManager(0);
    if (!fm->OpenArchive(&ar, ((LString*)pNamePath)->c_str(), 0x80000000 /*GENERIC_READ*/, 0))
        return 0;

    PrimMeshHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    memcpy(hdr.signature, "JMXVBMS 0110", 12);
    if (!ValidateMeshFileHeader(&ar, &hdr))
        return 0;

    m_field1A4 = (hdr.flagField28 != 0);

    DWORD discard;
    ar.ReadValue(discard);   // BUG(CL-PRIMMESH-SKIP): one DWORD at file offset 0x3C is read and dropped

    ReadMeshData(ar);
    if (hdr.navOffset)
        LoadNavigationMesh(ar, hdr);

    // Explicit early close before the LOD / bounds build.
    if (ar.m_hFile != INVALID_HANDLE_VALUE)
    {
        ar.Flush();
        ar.m_pFileManager->Close(ar.m_hFile);
    }
    ar.m_hFile = INVALID_HANDLE_VALUE;

    if (HasClothData())
        BuildVertexBounds();
    else if (m_dwVertexFlags & 0x400)
    {
        BuildSkinnedLodIndices();
        EnsureVertexBuffer(0);
    }
    else
        BuildLodIndices();

    return 1;
}

// 0xC16940 (vtable slot 2) - overrides CPrim::ClearElements
// BUG(CL-PRIMMESH-STALE): only the base children, the resource handle, the five LOD buffers, the per-
// vertex bounds and the pooled nav node are released; the raw geometry vectors / strings / GeoSubBlock /
// MeshBlock keep their data until the next OnQueryName resize()s over them.
void CPrimMesh::ClearElements()
{
    CPrim::ClearElements();
    m_field1A4 = 0;

    if (m_pTexture)
    {
        g_GlobalObj.GetResourceManager()->ReleasePrimitiveRef(m_pTexture);
        m_pTexture = 0;
    }

    for (int i = 0; i < 5; ++i)
        m_wideVec[i].clear();
    m_vec24.clear();

    if (m_node254)
    {
        g_skinedNavMeshPool.Delete(m_node254);
        m_node254 = 0;
    }
}

// ------------------------------------------------------------------------------------------------
// .bms load chain
// ------------------------------------------------------------------------------------------------

// 0xC1BB20. Exact stream order; every read is the refill-aware CJArchiveFm::ReadValue / Read. The
// original receives the geometry block S (this+0x3C) in ECX; the members are flat here.
void CPrimMesh::ReadMeshData(CJArchiveFm& ar)
{
    ar.ReadValue(m_dwVertexFlags);         // 1. vertex-format flags
    ar.ReadValue(m_field40);         // 2.
    ar.ReadString(m_str1); // 3.
    ar.ReadString(m_str2); // 4.
    ar.ReadValue(m_field7C);         // 5. collapsible-vertex count
    int vertexCount = 0;
    ar.ReadValue(vertexCount);       // 6.

    // 7. vertices, by format.
    if (m_dwVertexFlags & 0x400)
    {
        Elem52 fill;
        memset(&fill, 0, sizeof(fill));
        fill.collapseParent = -1;
        fill.collapseTris   = 0;
        m_vec52.reserve(vertexCount);
        m_vec52.resize(vertexCount, fill);
        if (vertexCount > 0)
            ar.ReadRaw(&m_vec52[0], 52 * vertexCount);
        ar.ReadString(m_str3);   // skinned vertex-buffer resource name
    }
    else if (m_dwVertexFlags & 0x800)
    {
        Elem80 fill;
        memset(&fill, 0, sizeof(fill));
        m_vec80.reserve(vertexCount);
        m_vec80.resize(vertexCount, fill);
        if (vertexCount > 0)
            ar.ReadRaw(&m_vec80[0], 80 * vertexCount);
    }
    else
    {
        Elem44 fill;
        memset(&fill, 0, sizeof(fill));
        fill.collapseParent = -1;
        fill.collapseTris   = 0;
        m_vec44.reserve(vertexCount);
        m_vec44.resize(vertexCount, fill);
        if (vertexCount > 0)
            ar.ReadRaw(&m_vec44[0], 44 * vertexCount);
    }

    // 8. bone names + per-vertex skin influences (present only when the file has bone names; the skin
    // block uses the VERTEX count, not the bone-name count).
    int boneNameCount = 0;
    ar.ReadValue(boneNameCount);
    if (boneNameCount > 0)
    {
        for (int i = 0; i < boneNameCount; ++i)
        {
            LString boneName;
            ar.ReadString(boneName);
            // BUG(CL-PRIMMESH-SPINE): the root bone is renamed at load (exact, case-sensitive);
            // later bone lookup is case-INSENSITIVE.
            if (boneName == "Bip01 Spine")
                boneName.assign("Spine_Base", 10);
            m_vec28.push_back(boneName);
        }

        MeshSkinWeights2 skinFill;
        skinFill.inf[0].nameIdx = 0xFF;
        skinFill.inf[0].weight  = 0;
        skinFill.inf[1].nameIdx = 0xFF;
        skinFill.inf[1].weight  = 0;
        m_vec6b.reserve(vertexCount);
        m_vec6b.resize(vertexCount, skinFill);
        if (vertexCount > 0)
            ar.ReadRaw(&m_vec6b[0], 6 * vertexCount);
    }

    // 9. triangle list.
    int triangleCount = 0;
    ar.ReadValue(triangleCount);
    Elem6 triFill;
    triFill.a = 0;
    triFill.b = 0;
    triFill.c = 0;
    m_vec6a.reserve(triangleCount);
    m_vec6a.resize(triangleCount, triFill);
    if (triangleCount > 0)
        ar.ReadRaw(&m_vec6a[0], 6 * triangleCount);

    // 10. cloth constraints.
    int clothConstraintCount = 0;
    ar.ReadValue(clothConstraintCount);
    Elem8 clothFill;
    clothFill.weight = 1.0f;
    clothFill.pinned = 0;
    m_vec8.reserve(clothConstraintCount);
    m_vec8.resize(clothConstraintCount, clothFill);
    if (clothConstraintCount > 0)
        ar.ReadRaw(&m_vec8[0], 8 * clothConstraintCount);

    // 11. cloth links + parallel index list + the 0x24-byte physics block (only when non-empty).
    int clothLinkCount = 0;
    ar.ReadValue(clothLinkCount);
    if (clothLinkCount > 0)
    {
        Elem12 linkFill;
        linkFill.particleA  = -1;
        linkFill.particleB  = -1;
        linkFill.restLength = 0.0f;
        m_vec12.reserve(clothLinkCount);
        m_vec12.resize(clothLinkCount, linkFill);
        m_vec4.reserve(clothLinkCount);
        m_vec4.resize(clothLinkCount, 0);
        ar.ReadRaw(&m_vec12[0], 12 * clothLinkCount);
        ar.ReadRaw(&m_vec4[0], 4 * clothLinkCount);
        ar.ReadRaw(&m_bOwnWind, 0x24);
    }

    // 12. bounding box (two 12-byte reads).
    GeoVec3 boundMin;
    GeoVec3 boundMax;
    ar.ReadValue(boundMin);
    ar.ReadValue(boundMax);
    m_boundMinX = boundMin.x; m_boundMinY = boundMin.y; m_boundMinZ = boundMin.z;
    m_boundMaxX = boundMax.x; m_boundMaxY = boundMax.y; m_boundMaxZ = boundMax.z;

    // 13. optional collision / occluder sub-mesh.
    int hasGeoSub = 0;
    ar.ReadValue(hasGeoSub);
    if (hasGeoSub == 1)
        m_geoSub.Read(ar);

    // 14. trailing DWORD (only advances the cursor).
    DWORD trailing;
    ar.ReadValue(trailing);
}

// 0xC1B3C0
SkinedNavMesh* CPrimMesh::CreateSkinedNavMesh()
{
    return g_skinedNavMeshPool.New();   // NULL when the pool is exhausted
}

// 0xC1B800
int CPrimMesh::LoadNavigationMesh(CJArchiveFm& ar, const PrimMeshHeader& hdr)
{
    if (!m_node254)
    {
        // Not in the original (fix): the original dereferenced the pool allocation without a NULL check;
        // the load fails without it.
        m_node254 = CreateSkinedNavMesh();
        SkinedNavMesh* nav = m_node254;
        if (!nav)
            return 0;

        // Rewind over the unread buffered bytes, then seek to the absolute nav offset; the next Read
        // refills from there.
        ar.Flush();
        ar.m_pFileManager->Seek(ar.m_hFile, (LONG)hdr.navOffset, FILE_BEGIN);

        int vertexCount = 0;
        ar.ReadValue(vertexCount);
        nav->m_verts.reserve(vertexCount);
        nav->m_verts.resize(vertexCount);
        if (vertexCount > 0)
            ar.ReadRaw(&nav->m_verts[0], 12 * vertexCount);

        int indexCount = 0;
        ar.ReadValue(indexCount);
        nav->m_indices.resize(indexCount, 0);
        if (indexCount > 0)
            ar.ReadRaw(&nav->m_indices[0], 2 * indexCount);

        MeshSkinWeights2 skinFill;
        skinFill.inf[0].nameIdx = 0xFF;
        skinFill.inf[0].weight  = 0;
        skinFill.inf[1].nameIdx = 0xFF;
        skinFill.inf[1].weight  = 0;
        int skinCount = 0;
        ar.ReadValue(skinCount);
        nav->m_skin.reserve(skinCount);
        nav->m_skin.resize(skinCount, skinFill);
        if (skinCount > 0)
            ar.ReadRaw(&nav->m_skin[0], 6 * skinCount);
    }
    return 1;
}

// 0xC1A4A0. Progressive-mesh LOD index tables over the non-skinned (vec44) vertex list.
// Not in the original (fix): a 0x800-format mesh reaches here with an empty vec44, so the original's
// m_vec44[index] was out of range (its checked iterator terminates). The collapse walk stops at
// the end of vec44, so such a mesh keeps its full triangle list at every LOD.
void CPrimMesh::BuildLodIndices()
{
    int vertexCount   = VertexCount();
    int triangleCount = (int)m_vec6a.size();

    m_wideVec[0].resize(3 * triangleCount);
    for (int t = 0; t < triangleCount; ++t)
    {
        const Elem6& tri = m_vec6a[t];
        m_wideVec[0][3 * t + 0] = tri.a;
        m_wideVec[0][3 * t + 1] = tri.b;
        m_wideVec[0][3 * t + 2] = tri.c;
    }

    for (int lod = 1; lod < 5; ++lod)
    {
        float f   = (4.0f - lod) * 0.25f;
        int   cut = vertexCount - (int)((1.0 - f) * (double)m_field7C);

        int remainingTris = triangleCount;
        for (int v = (int)m_vec44.size() - 1; v >= cut; --v)
            remainingTris -= m_vec44[v].collapseTris;

        m_wideVec[lod].resize(3 * remainingTris);
        for (int t = 0; t < remainingTris; ++t)
        {
            const Elem6& tri = m_vec6a[t];
            unsigned short corner[3] = { tri.a, tri.b, tri.c };
            for (int c = 0; c < 3; ++c)
            {
                unsigned index = (unsigned)(short)corner[c];
                while ((int)index >= cut && index < m_vec44.size())
                    index = (unsigned)m_vec44[index].collapseParent;
                m_wideVec[lod][3 * t + c] = (unsigned short)index;
            }
        }
    }
}

// 0xC1A7C0. Identical to BuildLodIndices but over the skinned (vec52) vertex list.
void CPrimMesh::BuildSkinnedLodIndices()
{
    int vertexCount   = VertexCount();
    int triangleCount = (int)m_vec6a.size();

    m_wideVec[0].resize(3 * triangleCount);
    for (int t = 0; t < triangleCount; ++t)
    {
        const Elem6& tri = m_vec6a[t];
        m_wideVec[0][3 * t + 0] = tri.a;
        m_wideVec[0][3 * t + 1] = tri.b;
        m_wideVec[0][3 * t + 2] = tri.c;
    }

    for (int lod = 1; lod < 5; ++lod)
    {
        float f   = (4.0f - lod) * 0.25f;
        int   cut = vertexCount - (int)((1.0 - f) * (double)m_field7C);

        int remainingTris = triangleCount;
        for (int v = (int)m_vec52.size() - 1; v >= cut; --v)
            remainingTris -= m_vec52[v].collapseTris;

        m_wideVec[lod].resize(3 * remainingTris);
        for (int t = 0; t < remainingTris; ++t)
        {
            const Elem6& tri = m_vec6a[t];
            unsigned short corner[3] = { tri.a, tri.b, tri.c };
            for (int c = 0; c < 3; ++c)
            {
                unsigned index = (unsigned)(short)corner[c];
                while ((int)index >= cut)
                    index = (unsigned)m_vec52[index].collapseParent;
                m_wideVec[lod][3 * t + c] = (unsigned short)index;
            }
        }
    }
}

// 0xC1AF60. Per-vertex bounds: min == max == the vertex position (the original writes the position
// into the max triple, then copies it into the min triple).
void CPrimMesh::BuildVertexBounds()
{
    m_vec24.resize(m_vec44.size());
    for (size_t i = 0; i < m_vec44.size(); ++i)
    {
        const Elem44& vertex = m_vec44[i];
        Elem24& bounds = m_vec24[i];
        bounds.prevPos[0] = vertex.pos[0];
        bounds.prevPos[1] = vertex.pos[1];
        bounds.prevPos[2] = vertex.pos[2];
        bounds.pos[0] = bounds.prevPos[0];
        bounds.pos[1] = bounds.prevPos[1];
        bounds.pos[2] = bounds.prevPos[2];
    }
}

// 0xC13860. Release and/or (re)acquire the texture primitive named by m_str3 (cache kind 4).
void CPrimMesh::EnsureVertexBuffer(int bRelease)
{
    CResourceMgr* pResourceMgr = g_GlobalObj.GetResourceManager();

    if (bRelease && m_pTexture)
    {
        pResourceMgr->ReleasePrimitiveRef(m_pTexture);
        m_pTexture = 0;
    }

    if (!m_pTexture && !m_str3.empty())
    {
        BYTE byLoadContext;     // the original's empty constructor (0xBC49B0) leaves it unset
        pResourceMgr->AcquirePrimitive(4, m_str3, &byLoadContext, &m_pTexture);
    }
}

// 0xC1BA00. Bind a skeleton and (re)build the MeshBlock. Sole caller: 0xBD34D0.
void CPrimMesh::BindSkeleton(CPrim* skeleton, int bReset)
{
    if (bReset)
    {
        m_meshBlock.Clear();
        m_field200 = 0;
    }

    if (m_meshBlock.m_state)           // already built against some skeleton
    {
        if (m_field200 == (INT_PTR)skeleton)
            return;
        // BUG(CL-PRIMMESH-REBIND): binding a DIFFERENT skeleton logs the three names and trips a dev
        // assert; in retail the assert returns non-zero and it silently rebinds (keeping the old state).
        if (m_field200 && skeleton)
            BSDebugOutput("Skeleton usage error : (%s) %s -> %s ",   // original cp949 text
                           m_name.c_str(),
                           ((CPrim*)m_field200)->m_name.c_str(),
                           skeleton->m_name.c_str());
        if (!BSAssertDialog(930, s_szPrimGeometryFile, "NULL"))
            __debugbreak();
    }

    m_field200 = (INT_PTR)skeleton;
    m_meshBlock.BuildVerticesAndIndices(*this);
    m_meshBlock.m_state = 1;
    if (m_field200 && !m_vec6b.empty())
        m_meshBlock.BuildTwoInfluenceSkinWeights(*this, skeleton);
}

// 0xC11BC0
int CPrimMesh::VertexCount() const
{
    if (m_dwVertexFlags & 0x400)
        return (int)m_vec52.size();
    if (m_dwVertexFlags & 0x800)
        return (int)m_vec80.size();
    return (int)m_vec44.size();
}

// 0xBCE1A0
bool CPrimMesh::HasClothData() const
{
    return !m_vec8.empty() && !m_vec12.empty();
}

// 0xBCE1F0 (index name HasSkinFaces; called from 0xBE3FB0)
bool CPrimMesh::HasSkinWeights() const
{
    return !m_vec6b.empty();
}

// --------------------------------------------------------------------------------------------------
// Segment tests (0xC14F10 / 0xC15180): one body per vertex format; the vertex position is the first
// member of both records.
// --------------------------------------------------------------------------------------------------

namespace
{
    template <class TVertex>
    int FindNearestSegmentHit(const LVector<CPrimMesh::Elem6>::Type& triangles,
                              const typename LVector<TVertex>::Type& vertices,
                              const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd, SSegmentHit* pHit)
    {
        pHit->distance = -1.0f;
        for (LVector<CPrimMesh::Elem6>::Type::const_iterator it = triangles.begin(); it != triangles.end(); ++it)
        {
            NavTriangle triangle;
            const float* pA = vertices[it->a].pos;   // _SECURE_SCL checked access, as the original
            const float* pB = vertices[it->b].pos;
            const float* pC = vertices[it->c].pos;
            triangle.v[0].x = pA[0]; triangle.v[0].y = pA[1]; triangle.v[0].z = pA[2];
            triangle.v[1].x = pB[0]; triangle.v[1].y = pB[1]; triangle.v[1].z = pB[2];
            triangle.v[2].x = pC[0]; triangle.v[2].y = pC[1]; triangle.v[2].z = pC[2];
            triangle.ComputePlane();   // 0x45C420

            Vector3 vStart = { pStart->x, pStart->y, pStart->z };
            Vector3 vEnd = { pEnd->x, pEnd->y, pEnd->z };
            Vector3 vHit;
            if (triangle.IntersectSegment(&vHit, &vEnd, &vStart))   // 0x45C750
            {
                const float dx = pStart->x - vHit.x;
                const float dy = pStart->y - vHit.y;
                const float dz = pStart->z - vHit.z;
                const float distanceSq = dy * dy + dx * dx + dz * dz;
                if (distanceSq < pHit->distance || pHit->distance < 0.0f)
                {
                    pHit->distance = distanceSq;
                    pHit->point.x = vHit.x;
                    pHit->point.y = vHit.y;
                    pHit->point.z = vHit.z;
                }
            }
        }
        if (pHit->distance < 0.0f)
            return 0;
        pHit->distance = static_cast<float>(sqrt(pHit->distance));
        return 1;
    }
}

// 0xC14F10
int CPrimMesh::FindSegmentHit44(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd, SSegmentHit* pHit)
{
    return FindNearestSegmentHit<Elem44>(m_vec6a, m_vec44, pStart, pEnd, pHit);
}

// 0xC15180
int CPrimMesh::FindSegmentHit52(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd, SSegmentHit* pHit)
{
    return FindNearestSegmentHit<Elem52>(m_vec6a, m_vec52, pStart, pEnd, pHit);
}
