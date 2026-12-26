#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include <d3dx9math.h> // D3DXVECTOR3 (the segment tests)
#include "SSegmentHit.h" // the segment tests' result
#include "CPrim.h"           // base: CPrim : public IPrim (sizeof 0x38, LString m_name, LVector<INT_PTR> m_elements)
#include "GeoSubBlock.h"     // GeoSubBlock (+0x13C), GeoVec3
#include "MeshBlock.h"       // MeshBlock (+0x204), MeshBlockVertex / MeshBlockSkin
#include "SkinedNavMesh.h"   // SkinedNavMesh (m_node254), MeshSkinWeights2 (m_vec6b element)

class CJArchiveFm;

// CPrimMesh (RTTI .?AVCPrimMesh@@, vftable 0x00E0C7D4, 5 slots) : public CPrim.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\PrimMesh.cpp".
// The renderable mesh primitive: the ".bms" container (magic "JMXVBMS 0110", CPrim::m_formatType = 1,
// selector case 1 of CPrim::CheckFileSignature). It is pooled through
// CMemPool<"S00065", CPrimMesh, 1000, 1> (ResourceMgr.cpp, g_poolPrimMesh @0x1113630); the ctor runs
// from the pool's New() thunk AllocPrimMesh (0xBE8B20).
//
// BUG(CL-PRIMMESH-FILESTR): every embedded assert / file string in this area is
// "...\objengine\PrimGeometry.cpp" (lines 326/338/343 in the header validator, 930 in BindSkeleton),
// NOT PrimMesh.cpp as the compiland above suggests.
//
// CPrimMesh carries the full parsed geometry of one mesh. The compiler emitted the entire std::vector<T>
// template surface once per element type into PrimMesh.obj (ctor/size/operator[]/resize/insert/reserve/
// destroy, ~146 addresses); per the port META-RULE those inlined instantiations are NOT reproduced as
// functions. The members below are the real pooled library types (LString / LVector<T>::Type) and the
// compiler re-inlines every accessor/grow/teardown body. Only the genuine logic (lifecycle + the .bms
// load) is ported; the dead writer chain (0xC12370 WriteNavigationMesh, 0xC1B6D0 RebuildRuntimeData,
// both zero-xref) is skipped.
//
// EXACT byte layout (G904, verified against the ctor 0xC1B600, the factored field-init 0xC1B430, the
// factored teardown 0xC1A0A0, the base-region teardown 0xC16940 and the destructor 0xC1A3C0). sizeof 0x258.
// The geometry sub-aggregate "S" spans CPrimMesh+0x3C..+0x1A4 (objengine\PrimGeometry.cpp); its members
// are kept flat here (the original passes `this+0x3C` as a PrimGeometry* to the loader/builder helpers).
class CPrimMesh : public CPrim
{
public:
    enum
    {
        VERTEX_LIGHTMAP = 0x400,  // m_dwVertexFlags: the 52-byte vertex with a second (lightmap) texture
                                  // coordinate set; CResObject batches it into the lightmap pass
        VERTEX_80BYTE   = 0x800   // m_dwVertexFlags: the 80-byte vertex format
    };

    // ---- recovered geometry element records (sizes fix the vector strides) -----------------------
    struct Elem44 {                   // +0x80 vertex when (flags & 0xC00) == 0
        // 0xC104E0 (the element constructor of new Elem44[n]): the texture coordinates and the collapse
        // data; the position and normal stay unset.
        Elem44() : field32(0.0f), collapseParent(-1), collapseTris(0) { uv[0] = 0.0f; uv[1] = 0.0f; }
        float pos[3];                 // +0x00
        float normal[3];              // +0x0C
        float uv[2];                  // +0x18
        float field32;                // +0x20  resize fill 0.0f
        int   collapseParent;         // +0x24  progressive-mesh collapse target vertex (fill -1)
        int   collapseTris;           // +0x28  triangles removed when this vertex collapses (fill 0)
    };
    struct Elem52 {                   // +0x90 vertex when (flags & 0x400) (skinned / GPU format)
        float pos[3];                 // +0x00
        float normal[3];              // +0x0C
        float uv[2];                  // +0x18  texture coordinates (resize fill 0.0f)
        float uv2[2];                 // +0x20  lightmap texture coordinates (MeshDataBlock copies
                                      //        +0x00..+0x27 into its lightmap vertex)
        DWORD field28;                // +0x28
        int   collapseParent;         // +0x2C  fill -1
        int   collapseTris;           // +0x30  fill 0
    };
    struct Elem80 {                   // +0xA0 vertex when (flags & 0x800); no code reads inner fields
        DWORD field00[18];            // +0x00..+0x44 (stack-garbage fill)
        float f48;                    // +0x48 fill 0.0f
        float f4C;                    // +0x4C fill 0.0f
    };
    struct Elem6  {                   // +0xB0 triangle index list (fill {0,0,0})
        unsigned short a, b, c;       // indices read through (short) sign extension in the LOD code
    };
    struct Elem8  {                   // +0xD0 cloth particle definition, one per vertex (fill {1.0f, 0})
        float weight;                 // +0x00  scales gravity/wind and the share of a link correction
        DWORD pinned;                 // +0x04  1: the particle does not integrate (stays attached)
    };
    struct Elem12 {                   // +0xE0 cloth link (fill {-1,-1,0.0f}; parallel to m_vec4)
        int   particleA;              // +0x00  particle index
        int   particleB;              // +0x04  particle index
        float restLength;             // +0x08  the link is pulled back when longer than this
    };
    struct Elem24 {                   // +0x244 cloth particle state (built from vec44 positions)
        float pos[3];                 // +0x00  current position
        float prevPos[3];             // +0x0C  position of the previous step (Verlet velocity)
    };

    // The 0x3C-byte ".bms" file header (C121F0 / C1C170 / C1B800). Only bytes 4..7 / 8..11 of the
    // signature and the two offsets at +0x28 / +0x2C are consulted; the rest is zeroed and skipped.
    struct PrimMeshHeader {
        char  signature[12];          // +0x00  "JMXVBMS 0110" (bytes 0..3 "JMXV" are NOT checked)
        DWORD field0C;                // +0x0C
        DWORD field10, field14, field18, field1C, field20, field24;   // section offsets (unused)
        DWORD flagField28;            // +0x28  -> m_field1A4 = (value != 0)
        DWORD navOffset;              // +0x2C  absolute file offset of the nav sub-mesh (0 = none)
        DWORD field30, field34, field38;
    };

    // 0xC1B600 (runs from AllocPrimMesh/New): base CPrim::CPrim already set name/elements empty and
    // m_formatType = 0xFFFF; this installs the CPrimMesh vftable, re-selects m_formatType = 1 (.bms),
    // seeds the geometry scalar/float defaults (gravity 9.8, friction 0.95, inverted +/-1e37 bounds).
    // The two embedded sub-objects (m_geoSub, m_meshBlock) now default-construct as real members.
    CPrimMesh();

    // vtable slot 0 (dtor 0xC1A3C0; scalar-deleting thunk 0xC1AF40). Body = CPrimMesh::ClearElements();
    // the rest is compiler-emitted member/base teardown in reverse layout order.
    virtual ~CPrimMesh();

    // vtable slot 1 (0xC1C170) overrides CPrim::OnQueryName: open the .bms named by the argument and
    // load the whole mesh (header, geometry, bones, bounds, navigation), then build the LOD / bounds.
    virtual int OnQueryName(void* pNamePath, INT_PTR nContext);

    // vtable slot 2 (0xC16940) overrides CPrim::ClearElements: release the base children, the resource
    // handle, the LOD / bounds vectors and the pooled nav node (own vectors/strings keep stale data).
    virtual void ClearElements();

    // vtable slot 3 (0xC124C0) overrides CPrim::WriteToArchive (nFlags: also write m_serializedFlag).
    virtual int WriteToArchive(CJArchiveFm* pAr, int nFlags);

    // vtable slot 4 (0xC12510) overrides CPrim::ReadFromArchive (bKeepData: also read m_serializedFlag).
    virtual int ReadFromArchive(CJArchiveFm* pAr, BOOL bKeepData);

    // ---- .bms load chain (non-virtual) -----------------------------------------------------------

    // 0xC1BB20: read the whole geometry body from the archive in exact stream order (flags, strings,
    // vertex list by format, bone names + skin, triangles, cloth, bounds, collision sub-mesh).
    void ReadMeshData(CJArchiveFm& ar);

    // 0xC1B800: lazily allocate the pooled nav sub-mesh and read it from hdr.navOffset. Returns 1.
    int LoadNavigationMesh(CJArchiveFm& ar, const PrimMeshHeader& hdr);

    // 0xC1B3C0: g_skinedNavMeshPool.New() (NULL when the pool is exhausted).
    SkinedNavMesh* CreateSkinedNavMesh();

    // 0xC1A4A0 / 0xC1A7C0: progressive-mesh LOD index tables (5 levels) over the non-skinned (vec44)
    // and skinned (vec52) vertex lists respectively.
    void BuildLodIndices();
    void BuildSkinnedLodIndices();

    // 0xC1AF60: per-vertex bounds (min == max == vertex position) from vec44.
    void BuildVertexBounds();

    // 0xC13860: release and/or (re)acquire the skinned-format vertex-buffer resource named by m_str3.
    void EnsureVertexBuffer(int bRelease);

    // 0xC14F10 / 0xC15180: the hit of the segment pStart -> pEnd with the mesh triangles (m_vec6a) over
    // the 44- / 52-byte vertices that lies nearest to pStart. 1 on a hit, else 0.
    int FindSegmentHit44(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd, SSegmentHit* pHit);
    int FindSegmentHit52(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd, SSegmentHit* pHit);

    // 0xC1BA00 (sole caller 0xBD34D0 CResObject::PrepareWeightedResourceMeshes): bind a skeleton and
    // (re)build the MeshBlock vertices/indices, then the two-influence skin weights.
    void BindSkeleton(CPrim* skeleton, int bReset);

    // 0xC11BC0: vertex count = size of the vector selected by the format flags.
    int VertexCount() const;

    // 0xBCE1A0: cloth present = m_vec8 and m_vec12 both non-empty.
    bool HasClothData() const;

    // 0xBCE1F0 (index name HasSkinFaces; called from foreign code 0xBE3FB0): per-vertex skin present.
    bool HasSkinWeights() const;

public:
    // ---- CPrimMesh-added members (CPrim occupies +0x00..+0x37) ------------------------------------
    int         m_nMaterialIndex; // +0x38  ctor = -1: the material of the owning resource's current
                                  //        material set (CResObject::LoadMesh; -1 == unbound)
    int         m_dwVertexFlags;  // +0x3C  ctor = 0 (S+0: vertex-format flags; VERTEX_LIGHTMAP 0x400,
                                  //        VERTEX_80BYTE 0x800)
    int         m_field40;        // +0x40  ctor = 0
    LString     m_str1;           // +0x44  pooled narrow string (0x1C)
    LString     m_str2;           // +0x60  pooled narrow string (0x1C)
    int         m_field7C;        // +0x7C  ctor = 0 (collapsible-vertex count used by the LOD formula)
    LVector<Elem44>::Type m_vec44;  // +0x80  non-skinned vertices (stride 44)
    LVector<Elem52>::Type m_vec52;  // +0x90  skinned-format vertices (stride 52)
    LVector<Elem80>::Type m_vec80;  // +0xA0  80-byte-format vertices (stride 80)
    LVector<Elem6>::Type  m_vec6a;  // +0xB0  triangle index list (stride 6)
    LVector<MeshSkinWeights2>::Type m_vec6b;  // +0xC0  per-vertex skin influences (stride 6)
    LVector<Elem8>::Type  m_vec8;   // +0xD0  cloth constraints (stride 8)
    LVector<Elem12>::Type m_vec12;  // +0xE0  cloth links (stride 12)
    LVector<int>::Type    m_vec4;   // +0xF0  cloth link indices (stride 4, parallel to m_vec12)
    // The 0x24-byte cloth physics block (read in one piece, +0x100..+0x123).
    int         m_bOwnWind;       // +0x100 ctor = 0: use m_windDir instead of the object's wind
    float       m_windDir[3];     // +0x104 ctor = (0, 0, 1)
    float       m_gravity;        // +0x110 ctor = 9.8
    float       m_gravityWeightScale; // +0x114 ctor = 1.0: gravity *= 1 + this * particle weight
    float       m_windWeightScale;    // +0x118 ctor = 0.0: wind *= 1 + this * particle weight
    float       m_friction;       // +0x11C ctor = 0.95 (velocity damping per step)
    int         m_windChance;     // +0x120 ctor = 2: wind blows on a particle with chance 1/this
    float       m_boundMinX;      // +0x124 ctor = +1e37
    float       m_boundMinY;      // +0x128 ctor = +1e37
    float       m_boundMinZ;      // +0x12C ctor = +1e37
    float       m_boundMaxX;      // +0x130 ctor = -1e37
    float       m_boundMaxY;      // +0x134 ctor = -1e37
    float       m_boundMaxZ;      // +0x138 ctor = -1e37
    GeoSubBlock m_geoSub;         // +0x13C collision / occluder sub-mesh
    LVector<LString>::Type m_vec28;  // +0x178 bone-name list (stride 0x1C = sizeof(LString))
    LString     m_str3;           // +0x188 pooled narrow string (0x1C): skinned vertex-buffer resource name
    int         m_field1A4;       // +0x1A4 ctor = 0 (= hdr.flagField28 != 0)
    LVector<unsigned short>::Type m_wideVec[5]; // +0x1A8 five 16-bit LOD index buffers (0x50 total)
    int         m_serializedFlag; // +0x1F8 ctor = 1; written by WriteToArchive, read by ReadFromArchive
    CPrim*      m_pTexture;       // +0x1FC ctor = 0: the texture primitive (cache kind 4) named by m_str3
    INT_PTR         m_field200;       // +0x200 ctor = 0 (bound skeleton CPrim*, set by BindSkeleton)
    MeshBlock   m_meshBlock;      // +0x204 runtime vertex/index/skin buffers
    LVector<Elem24>::Type m_vec24;  // +0x244 per-vertex bounds (stride 24)
    SkinedNavMesh* m_node254;     // +0x254 ctor = 0 (pooled nav sub-mesh)
};

C_ASSERT(sizeof(CPrimMesh)                      == 0x258);
C_ASSERT(offsetof(CPrimMesh, m_nMaterialIndex)         == 0x38);
C_ASSERT(offsetof(CPrimMesh, m_str1)            == 0x44);
C_ASSERT(offsetof(CPrimMesh, m_str2)            == 0x60);
C_ASSERT(offsetof(CPrimMesh, m_field7C)         == 0x7C);
C_ASSERT(offsetof(CPrimMesh, m_vec44)           == 0x80);
C_ASSERT(offsetof(CPrimMesh, m_vec52)           == 0x90);
C_ASSERT(offsetof(CPrimMesh, m_vec80)           == 0xA0);
C_ASSERT(offsetof(CPrimMesh, m_vec6a)           == 0xB0);
C_ASSERT(offsetof(CPrimMesh, m_vec6b)           == 0xC0);
C_ASSERT(offsetof(CPrimMesh, m_vec8)            == 0xD0);
C_ASSERT(offsetof(CPrimMesh, m_vec12)           == 0xE0);
C_ASSERT(offsetof(CPrimMesh, m_vec4)            == 0xF0);
C_ASSERT(offsetof(CPrimMesh, m_bOwnWind)        == 0x100);
C_ASSERT(offsetof(CPrimMesh, m_gravity)         == 0x110);
C_ASSERT(offsetof(CPrimMesh, m_windChance)      == 0x120);
C_ASSERT(offsetof(CPrimMesh, m_boundMinX)       == 0x124);
C_ASSERT(offsetof(CPrimMesh, m_boundMaxX)       == 0x130);
C_ASSERT(offsetof(CPrimMesh, m_geoSub)          == 0x13C);
C_ASSERT(offsetof(CPrimMesh, m_vec28)           == 0x178);
C_ASSERT(offsetof(CPrimMesh, m_str3)            == 0x188);
C_ASSERT(offsetof(CPrimMesh, m_field1A4)        == 0x1A4);
C_ASSERT(offsetof(CPrimMesh, m_wideVec)         == 0x1A8);
C_ASSERT(offsetof(CPrimMesh, m_serializedFlag)  == 0x1F8);
C_ASSERT(offsetof(CPrimMesh, m_pTexture)         == 0x1FC);
C_ASSERT(offsetof(CPrimMesh, m_field200)        == 0x200);
C_ASSERT(offsetof(CPrimMesh, m_meshBlock)       == 0x204);
C_ASSERT(offsetof(CPrimMesh, m_vec24)           == 0x244);
C_ASSERT(offsetof(CPrimMesh, m_node254)         == 0x254);
C_ASSERT(sizeof(CPrimMesh::Elem44) == 44 && sizeof(CPrimMesh::Elem52) == 52);
C_ASSERT(sizeof(CPrimMesh::Elem80) == 80 && sizeof(CPrimMesh::Elem6)  == 6);
C_ASSERT(sizeof(CPrimMesh::Elem8)  == 8  && sizeof(CPrimMesh::Elem12) == 12);
C_ASSERT(sizeof(CPrimMesh::Elem24) == 24);
C_ASSERT(sizeof(CPrimMesh::PrimMeshHeader) == 0x3C);
