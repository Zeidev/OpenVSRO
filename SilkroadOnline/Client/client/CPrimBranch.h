#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
struct BoneData;
class CPrimNode;
#include "CPrim.h"    // base: CPrim : public IPrim (sizeof 0x38)

// CPrimBranch (RTTI .?AVCPrimBranch@@, vftable 0x00E0C0A8, 5 slots) : public CPrim.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\PrimSkeleton.cpp"
// (the BSAssertDialog file strings in Load name it). CPrimBranch is the skeleton / bone-branch primitive:
// beyond the CPrim base (child-handle vector at +0x28) it owns two small payload vectors, a second name
// string (the skeleton/mesh name, serialised in addition to the prim name), and a small block of physics
// tuning values (an axis vector + a gravity magnitude) used by the branch animation.
//
// Byte layout (G903, all 25 obj-range seeds; ctor 0xBFB0C0 / dtor 0xBFB170 fix the offsets). sizeof 0x88:
//   +0x00 CPrim base (vptr, m_formatType = 2 "KSB", m_name, m_elements child handles)
//   +0x38 m_pairs     pooled LVector of 8-byte records   (proxy +0x38, first/last/end +0x3C..+0x47)
//   +0x48 m_triples   pooled LVector of 12-byte records  (proxy +0x48, first/last/end +0x4C..+0x57)
//   +0x58 m_meshName  pooled LString (proxy +0x58, buffer +0x5C, length +0x6C, capacity +0x70)
//   +0x74 m_dw74      scalar, zeroed by ctor
//   +0x78 m_axis      float[3] physics axis, ctor sets (0, 0, 1)
//   +0x84 m_gravity   float, ctor sets 9.8
//
// The two payload vectors are not populated by any of the 25 obj-range functions (they are filled by the
// skeleton animation path outside this translation unit); their element records are modelled as typed
// named-field structs so the pooled LVector layout and teardown match the original.
class CPrimBranch : public CPrim
{
public:
    // 8-byte payload record held in m_pairs (+0x38 vector); exact fields set outside this obj range.
    struct Pair
    {
        int a;   // +0x00
        int b;   // +0x04
    };

    // 12-byte payload record held in m_triples (+0x48 vector); exact fields set outside this obj range.
    struct Triple
    {
        int a;   // +0x00
        int b;   // +0x04
        int c;   // +0x08
    };

    // 0xBFB0C0: CPrim::CPrim (base), install vptr, zero both payload vectors, default the mesh-name string
    // to empty/cap-15, set m_dw74 = 0, m_axis = (0,0,1), m_gravity = 9.8, and m_formatType = 2 (skeleton).
    CPrimBranch();

    // vtable slot 0 (dtor 0xBFB170; scalar-deleting thunk 0xBFB260, compiler re-emitted): free both payload
    // vectors and the mesh-name heap buffer, run CPrim::ClearElements, then CPrim::~CPrim.
    virtual ~CPrimBranch();

    // vtable slot 1 (0xBFB580) — overrides CPrim::OnQueryName: open the archive named by the base, read the
    // bone-branch record set, instantiate each child primitive (CPrim::CreatePrimByFormat) into
    // CPrim::m_elements, then link the hierarchy. Returns 1 on success, 0 on failure.
    virtual int OnQueryName(void* pNamePath, INT_PTR nContext);

    // vtable slot 3 (0xBFA0F0) — overrides CPrim::WriteToArchive: write the base prim name, then append
    // the mesh-name string (length prefix + bytes). Returns 1.
    virtual int WriteToArchive(CJArchiveFm* pAr, int nFlags);

    // vtable slot 4 (0xBFAD90) — overrides CPrim::ReadFromArchive: run the base, then read back the mesh
    // name WriteToArchive appended (0xA09210 on &m_meshName) and return 1.
    virtual int ReadFromArchive(CJArchiveFm* pAr, BOOL bKeepData);

    // 0xBCB220: both record vectors hold data (CResObject::HasWeightedGeometry).
    BOOL HasVertexAndIndexData() const   { return !m_pairs.empty() && !m_triples.empty(); }

    // (slot 2 ClearElements is NOT overridden; CPrimBranch inherits CPrim::ClearElements, which the dtor
    //  invokes directly.)

    // ---- bone-branch record helpers emitted into PrimSkeleton.obj (index owner = CPrimBranch) ----------

    // 0xBFB430: a new bone record from the pool (constructed by BoneData::BoneData 0xBFB350).
    static BoneData* AllocBoneRecord();

    // 0xBFAE90: deserialize one bone record from the archive stream (flag byte, two names, three 7-float
    // transforms, then a counted list of child names).
    static CJArchiveFm& ReadBoneRecord(CJArchiveFm& ar, BoneData* pRecord);

    // 0xBF9FD0: read one transform (a quaternion + a 3-float translation).
    static CJArchiveFm& ReadTransform(CJArchiveFm& ar, float* pTransform);

    // ---- child-prim lookup / hierarchy linking (std::map<name, node> internals) ------------------------

    // 0xBFA720: the child node in m_elements whose name equals name (case-insensitive), NULL when none.
    CPrimNode* FindChildByName(const LString& name) const;

    // 0xBFA7B0 (MeshBlock::BuildTwoInfluenceSkinWeights): the index in m_elements of the child whose name
    // equals name (case-insensitive; NULL entries skipped), -1 when none.
    int FindChildIndexByName(const LString& name) const;

    // 0xBFAFD0: recursively link a child primitive into the hierarchy node its record names, then descend
    // into that child's own records.
    static void LinkHierarchy(CPrimNode* pNode);

    // 0xBFAE10 / 0xBFAE20 / 0xBFAE70 / 0xBFAE80: _Tree default-construct helpers (zero left/right/parent of
    // a node image). Four emitted copies.
    static DWORD* InitTreeNodeA(DWORD* pNode);
    static DWORD* InitTreeNodeB(DWORD* pNode);
    static DWORD* InitTreeNodeC(DWORD* pNode);
    static DWORD* InitTreeNodeD(DWORD* pNode);

    // 0xBF9EC0: checked std::vector<int>::operator[] (returns element a2, validating the index).
    static int VectorAt(DWORD* pVec, unsigned int index);

    // 0xBF9F80 / 0xBFA0C0 / 0xBFA0E0 / 0xBF9F40: trivial emitted template bodies (iterator/allocator
    // constructs that return their object). Retained at their original addresses for coverage.
    static DWORD* InitPairImage(DWORD* pImage, int nContainer, int nPtr);
    static void*   IdentityA(void* p, int nUnused);
    static void*   IdentityB(void* p, int nUnused);
    static void*   IdentityC(void* p, int nUnused);

public:
    LVector<CPrimBranch::Pair>::Type   m_pairs;    // +0x38
    LVector<CPrimBranch::Triple>::Type m_triples;  // +0x48
    LString m_meshName;   // +0x58
    DWORD   m_dw74;       // +0x74
    float   m_axis[3];    // +0x78  (0, 0, 1)
    float   m_gravity;    // +0x84  9.8
};

C_ASSERT(sizeof(CPrimBranch)             == 0x88);
C_ASSERT(offsetof(CPrimBranch, m_pairs)    == 0x38);
C_ASSERT(offsetof(CPrimBranch, m_triples)  == 0x48);
C_ASSERT(offsetof(CPrimBranch, m_meshName) == 0x58);
C_ASSERT(offsetof(CPrimBranch, m_dw74)     == 0x74);
C_ASSERT(offsetof(CPrimBranch, m_axis)     == 0x78);
C_ASSERT(offsetof(CPrimBranch, m_gravity)  == 0x84);
