#pragma once

#include <windows.h>
#include <stddef.h>
#include "BSLib/PoolStl.h"   // LVector / LList / LMap / LHashMap / LString over the pooled allocator
#include "CRTMesh.h"         // CRTMesh (ported, sizeof 0x20); CRTMeshDynamic derives from it

// CRTGeometry (RTTI .?AVCRTGeometry@@; primary vftable 0xE0D888, slot 0 = scalar-deleting dtor 0xC40F80).
// Root polymorphic class, no base, sizeof 0xC8. It is the runtime-geometry node of the render tree: it
// owns a pooled vector of CRTMesh* runtime meshes, a pooled vector of material batches, a pooled map of
// named dual-hash caches, five pooled vectors of per-variant material-coverage slots and a pooled hash
// map of material-pair overrides, and it borrows a foreign resource / primitive / material graph.
//
// The foreign graph it walks (CCompoundObj owner, the resource/primitive/branch/material record classes
// and the batch CPU-buffer helpers) is not yet ported, so each foreign record is modelled below as the
// minimal sized typed view the recovered bodies touch, with named fields where derivable and DWORD
// fieldNN elsewhere, every view carrying C_ASSERTs on the accessed offsets and on its model size.
// Methods not reachable through a typed view are reached through the named __thiscall function pointers
// in CRTGeometry.cpp (VC2005 forbids a free __thiscall declaration, so the receiver is the first pointer
// parameter). They are unresolved externs in the FAST client_lib and resolve when their owners land.

class CCompoundObj;   // ported (CCompoundObj.cpp); only a borrowed pointer is stored here
template<class T> class IIndexBuffer;   // IIndexBuffer.h: the resource's per-level index buffers
class CVBStatic;                        // CVBStatic.h: the resource's static vertex buffers

// Pointer-target views whose full definition follows (or stays a borrowed foreign object).
class CPrimMesh;                        // CPrimMesh.h: the mesh primitives of the resource
class CPrimTexture;                     // CPrimTexture.h: a lightmap range's texture
struct IDirect3DTexture9;
struct SCRTGeometryCacheElem;
struct SCRTGeometryBatchElem;
class CPrimMtrl;                        // a resource material (CPrimMtrl.h)
struct IDirect3DBaseTexture9;
struct ModDataProgEquipPow;             // the equipment glow modifier data (ModDataProgEquipPow.h)
class CResObject;
struct SCompoundMatrix;                 // CCompoundObj.h: a 4x4 float matrix
struct D3DXVECTOR3;
struct SSegmentHit;                     // SSegmentHit.h: IntersectSegment's result

// --------------------------------------------------------------------------------------------------
// Owned container element value types (stored by value, so they need a complete definition).
// --------------------------------------------------------------------------------------------------

// A 32-byte CPU vertex record (a material batch's CPU vertex buffer element).
struct SCRTGeometryCpuVertexElem
{
    DWORD field00, field04, field08, field0C;
    DWORD field10, field14, field18, field1C;
};
C_ASSERT(sizeof(SCRTGeometryCpuVertexElem) == 0x20);

// One accepted index run inside a material-coverage slot (56 bytes). Produced by BuildMaterialCoverage
// and, for the resource's own slots, by CResObject::BuildRenderIndexBuffers.
struct SCRTGeometryRangeElem
{
    // The default element of the original's resizes (all zero).
    SCRTGeometryRangeElem()
        : firstIndex(0), indexCount(0), baseVertex(0), vertexCount(0), pLightmapTexture(NULL), sourceRange(NULL)
    {
    }

    // 0xBC7F60 (index owner MtlMeshDataBatch): the lightmap texture of a lightmap range (NULL without one).
    IDirect3DTexture9* GetLightmapTexture() const;

    int    firstIndex;                                         // +0x00
    int    indexCount;                                         // +0x04
    int    baseVertex;                                         // +0x08  copied from source range (the draw's base vertex)
    int    vertexCount;                                        // +0x0C  copied from source range (the draw's vertex count)
    LVector<WORD>::Type indices;                               // +0x10  begin +0x14 the bone palette (stays empty in coverage:
                                                               //        CObjRendererVS uploads sourceRange's then)
    CPrimTexture* pLightmapTexture;                            // +0x20  a resource lightmap range: its mesh's texture
                                                               //        (CPrimMesh::m_pTexture); NULL elsewhere
    SCRTGeometryRangeElem* sourceRange;                        // +0x24  borrowed source range
    LVector<CPrimMesh*>::Type primitives;                     // +0x28  begin +0x2C the range's meshes (resource ranges of
                                                               //        classification 0; stays empty in coverage)
};
C_ASSERT(offsetof(SCRTGeometryRangeElem, indices) == 0x10);
C_ASSERT(offsetof(SCRTGeometryRangeElem, sourceRange) == 0x24);
C_ASSERT(offsetof(SCRTGeometryRangeElem, primitives) == 0x28);
C_ASSERT(sizeof(SCRTGeometryRangeElem) == 0x38);

// One material-coverage slot (44 bytes). CRTGeometry keeps five pooled vectors of these (one per variant).
struct SCRTGeometryMaterialSlotElem
{
    // The default element of the original's resizes (all zero).
    SCRTGeometryMaterialSlotElem() : triangleCount(0), field14(0), field18(0) {}

    // 0xBE3EA0: Clear(), then the members' own destruction (the copy constructor 0xBE50B0 is the
    // compiler's).
    ~SCRTGeometryMaterialSlotElem() { Clear(); }

    // 0xBE1DC0: reset the triangle count and empty both vectors.
    void Clear()
    {
        triangleCount = 0;
        ranges.clear();
        primitives.erase(primitives.begin(), primitives.end());
    }

    // 0xBCB100: triangleCount = the sum of the ranges' indexCount / 3.
    void RecountTriangles()
    {
        triangleCount = 0;
        for (LVector<SCRTGeometryRangeElem>::Type::const_iterator it = ranges.begin(); it != ranges.end(); ++it)
            triangleCount += it->indexCount / 3;
    }

    int    triangleCount;                                      // +0x00  sum(range.indexCount / 3)
    LVector<SCRTGeometryRangeElem>::Type ranges;               // +0x04  begin +0x08
    DWORD  field14;                                            // +0x14  copied from source slot (a resource slot: the
                                                               //        first range's base vertex)
    DWORD  field18;                                            // +0x18  copied from source slot (a resource slot: the
                                                               //        vertex count of all its ranges)
    LVector<CPrimMesh*>::Type primitives;                      // +0x1C  begin +0x20 the slot's meshes, one per range
};
C_ASSERT(offsetof(SCRTGeometryMaterialSlotElem, ranges) == 0x04);
C_ASSERT(offsetof(SCRTGeometryMaterialSlotElem, primitives) == 0x1C);
C_ASSERT(sizeof(SCRTGeometryMaterialSlotElem) == 0x2C);

// A pooled named cache record (0x50): two DWORD->DWORD hash maps, allocated from pool 0x1114368. Its
// constructor (0xC40150) and destructor (0xC3BAE0) are the compiler-generated member ones.
struct SCRTGeometryCacheElem
{
    LHashMap<DWORD, DWORD_PTR>::Type valuesA;                      // +0x00
    LHashMap<DWORD, DWORD_PTR>::Type valuesB;                      // +0x28
};
C_ASSERT(offsetof(SCRTGeometryCacheElem, valuesB) == 0x28);
C_ASSERT(sizeof(SCRTGeometryCacheElem) == 0x50);

// --------------------------------------------------------------------------------------------------
// One runtime material batch (0x80). Pooled from 0x1114310; the first 0x30 bytes form the non-virtual
// geometry-data-stream portion. Batch meshes are borrowed CRTMesh* pointers.
// --------------------------------------------------------------------------------------------------
struct SCRTGeometryBatchElem
{
    // The CPU geometry data stream (objengine\RTGeomDS.cpp), filled by CRTGeometry::RebuildGeometryDataStreams.
    // 0xC3A5B0: drop the borrowed meshes and free both CPU buffers (the mesh vector then frees itself).
    ~SCRTGeometryBatchElem();
    // 0xC3E490: no material yet (-1), empty buffers, the default material colours (grey 0.6 diffuse /
    // ambient / specular, black emissive, power 10).
    SCRTGeometryBatchElem();
    // 0xC647B0: free both CPU buffers; the used counts 0.
    void ReleaseCpuBuffers();
    // 0xC64860: size the CPU buffers for every mesh of the batch (their mesh blocks' vertices and whole
    // triangles; asserts both are non-zero), the blend parameter 0. Returns 1.
    int  AllocateCpuBuffers();
    // 0xC649A0: append pMesh's mesh-block vertices at *pVertexOffset and its indices (rebased by the
    // vertex offset) at *pIndexOffset, record the offsets in the mesh and its block, advance both.
    void AppendMeshGeometry(CRTMesh* pMesh, DWORD* pVertexOffset, int* pIndexOffset);

    DWORD  vertexBlendParam;                                   // +0x00  ctor sets 0xFFFFFFFF (-1)
    DWORD  field04;                                            // +0x04
    DWORD  vertexCapacity;                                     // +0x08
    DWORD  indexCapacity;                                      // +0x0C  indices, not triangles
    SCRTGeometryCpuVertexElem* vertexBuffer;                   // +0x10  owned raw buffer
    WORD*  indexBuffer;                                        // +0x14  owned raw buffer
    LVector<CRTMesh*>::Type meshes;                            // +0x18  begin +0x1C  (borrowed pointers)
    int    usedVertexCount;                                    // +0x28
    int    usedIndexCount;                                     // +0x2C
    DWORD  materialId;                                         // +0x30  ctor sets 0xFFFFFFFF (-1)
    float  diffuse[4];                                         // +0x34  source material +0x10..0x1C
    float  field44[4];                                         // +0x44  ctor 0.6,0.6,0.6,1
    float  specular[4];                                        // +0x54  source material +0x30..0x3C
    float  field64[4];                                         // +0x64  ctor 0,0,0,1
    float  power;                                              // +0x74  ctor 10, then source material +0x50
    IDirect3DTexture9* pTexture;                               // +0x78  the material's texture (CPrimMtrl::GetTexture)
    DWORD  dwMaterialFlags;                                    // +0x7C  source material +0x70 (CObjRenderer MTRL_*)
};
C_ASSERT(offsetof(SCRTGeometryBatchElem, meshes) == 0x18);
C_ASSERT(offsetof(SCRTGeometryBatchElem, usedVertexCount) == 0x28);
C_ASSERT(offsetof(SCRTGeometryBatchElem, materialId) == 0x30);
C_ASSERT(offsetof(SCRTGeometryBatchElem, power) == 0x74);
C_ASSERT(sizeof(SCRTGeometryBatchElem) == 0x80);

// --------------------------------------------------------------------------------------------------

class CRTGeometry
{
public:
    CRTGeometry();                                             // 0xC40620
    virtual ~CRTGeometry();                                    // 0xC40910 (slot 0 -> deleting thunk 0xC40F80)

    // Runtime geometry lifecycle.
    BOOL InitializeRuntimeGeometry(CCompoundObj* owner, CResObject* resource, int materialSet); // 0xC3FF50
    BOOL BuildRuntimeGeometry();                              // 0xC3F970
    void RebuildGeometryDataStreams();                        // 0xC38F50
    void BuildMaterialCoverage();                             // 0xC40A50
    void Clear();                                             // 0xC40710

    // Queries.
    int  CountGeometryTriangles() const;                     // 0xC39050
    int  CountGeometryVertices() const;                      // 0xC390C0
    // 0xC391E0: the bounds (min.xyz, max.xyz) of every runtime mesh's vertices placed by pMatrix
    // (empty bounds first).
    void CalculateTransformedBounds(float* pOutBounds, const SCompoundMatrix* pMatrix);
    void ApplyMeshState(int enabled);                        // 0xC392A0
    // 0xC337F0: the segment pStart..pEnd against the resource's meshes (CResObject::IntersectSegment);
    // the fourth argument is not used.
    BOOL IntersectSegment(const D3DXVECTOR3* pStart, const D3DXVECTOR3* pEnd, SSegmentHit* pHit, int nUnused);
    // 0xC39F70: the texture of material dwMaterialId: the m_materialOverrides object of (m_materialSet << 16 |
    // dwMaterialId) when it has one, else the resource material's (0xBF8280); NULL without a material.
    IDirect3DBaseTexture9* GetMaterialTexture(DWORD dwMaterialId);
    // 0xC35050 (index owner CRTGeometry): enable / disable mesh nIndex (out of range: nothing).
    void SetMeshState(int nIndex, int enabled);
    CRTMesh* FindMeshByPrimitive(CPrimMesh* primitive) const; // 0xC39300
    // 0xC337C0 (index owner CRTMesh, but the body reads CRTGeometry's +0x04 / +0x28): the owner's level
    // of detail when the resource's classification is 0, 1 or 5, else 0 (the slot of apIndexBuffer).
    int  GetIndexBufferVariant() const;
    // 0xC35030 (index owner CRTMesh, but the body reads CRTGeometry's +0x28): the lightmap pass's index
    // buffer - the resource's own, else the level of detail's (as CObjRendererVS::SelectIndexBuffer).
    IIndexBuffer<unsigned short>* GetLightmapIndexBuffer() const;

    // Named dual-hash cache access.
    DWORD_PTR FindNamedGeometryValueA(const LString& name, DWORD key);              // 0xC3A970
    DWORD_PTR FindNamedGeometryValueB(const LString& name, DWORD key);              // 0xC3A9E0
    DWORD_PTR* SetNamedGeometryCacheValueA(const LString& name, DWORD key, DWORD_PTR value); // 0xC40230
    DWORD_PTR* SetNamedGeometryCacheValueB(const LString& name, DWORD key, DWORD_PTR value); // 0xC40340

    // Material-pair overrides and effect modifier data.
    BOOL SetMaterialPairOverride(unsigned first, unsigned second, DWORD_PTR value);  // 0xC3F880
    BOOL ConfigureGeometryEffectData(int modifierKey, const float* pScroll, const LString* pTexture,
                                     DWORD dwStage0ColorOp, DWORD dwStage1ColorOp, const float* pColorFrom,
                                     const float* pColorTo, DWORD dwPulsePeriod, BOOL bAlphaTest); // 0xC350A0

    // 0xC405C0 (also called by CCompoundObj): the material coverage of the runtime meshes is dropped.
    void ClearMaterialCoverage();

private:
    void ClearRuntimeMeshes();                               // 0xC3ACF0

public:
    // vptr occupies +0x00.
    CCompoundObj*                                   m_owner;                  // +0x04  borrowed
    LVector<CRTMesh*>::Type                         m_meshes;                 // +0x08  owns pooled meshes
    LVector<SCRTGeometryBatchElem*>::Type           m_batches;                // +0x18  owns pooled batches
    CResObject*                                     m_resource;               // +0x28  borrowed
    int                                             m_materialSet;            // +0x2C  0..4
    LMap<LString, SCRTGeometryCacheElem*>::Type     m_namedCaches;            // +0x30  owns pooled caches
    CRTMesh*                                        m_alternateMesh;          // +0x3C  borrowed snapshot
    int                                             m_hasGeometryData;        // +0x40
    BYTE                                            m_materialCoverageBuilt;  // +0x44
    BYTE                                            m_padding45[3];           // +0x45
    LVector<SCRTGeometryMaterialSlotElem>::Type     m_materialSlots[5];       // +0x48  per-variant coverage
    DWORD                                           m_field98;                // +0x98  ctor writes 1
    LHashMap<DWORD, DWORD_PTR>::Type                m_materialOverrides;      // +0x9C  packed-pair -> payload
    ModDataProgEquipPow*                            m_effectData;             // +0xC4  owned equipment glow (class id 0x70000)
};

C_ASSERT(sizeof(void*) == 4);
C_ASSERT(sizeof(LString) == 0x1C);
C_ASSERT(sizeof(LVector<CRTMesh*>::Type) == 0x10);
C_ASSERT(sizeof(LList<DWORD>::Type) == 0x0C);
C_ASSERT(sizeof(LMap<LString, SCRTGeometryCacheElem*>::Type) == 0x0C);
C_ASSERT(sizeof(LHashMap<DWORD, DWORD_PTR>::Type) == 0x28);
C_ASSERT(offsetof(CRTGeometry, m_owner) == 0x04);
C_ASSERT(offsetof(CRTGeometry, m_meshes) == 0x08);
C_ASSERT(offsetof(CRTGeometry, m_batches) == 0x18);
C_ASSERT(offsetof(CRTGeometry, m_resource) == 0x28);
C_ASSERT(offsetof(CRTGeometry, m_materialSet) == 0x2C);
C_ASSERT(offsetof(CRTGeometry, m_namedCaches) == 0x30);
C_ASSERT(offsetof(CRTGeometry, m_alternateMesh) == 0x3C);
C_ASSERT(offsetof(CRTGeometry, m_hasGeometryData) == 0x40);
C_ASSERT(offsetof(CRTGeometry, m_materialCoverageBuilt) == 0x44);
C_ASSERT(offsetof(CRTGeometry, m_materialSlots) == 0x48);
C_ASSERT(offsetof(CRTGeometry, m_field98) == 0x98);
C_ASSERT(offsetof(CRTGeometry, m_materialOverrides) == 0x9C);
C_ASSERT(offsetof(CRTGeometry, m_effectData) == 0xC4);
C_ASSERT(sizeof(CRTGeometry) == 0xC8);
