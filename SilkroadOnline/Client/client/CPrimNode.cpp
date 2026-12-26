#include "client/CPrimNode.h"
#include "EngineCommon/AllocPoolAlign16.h"   // CAllocPoolAlign16 (pose pool)
#include "EngineCommon/MemPool.h"            // CMemPool (BoneData pool)

#include <string.h>   // memset

// --- pools (named; defined by the engine's static pool initialisers) ------------------------------
// 0x1113A70: the 192-byte 16-aligned pose-matrix pool ("S00080"); one pose triple per node.
CAllocPoolAlign16<0x5330303038300000ULL, 192, 1000, 1> g_poseMatrixPool192_1113A70;   // static initialiser 0xD79840
// 0x1113AC0: the BoneData pool ("S00043").
extern CMemPool<0x5330303034330000ULL, BoneData, 1000, 1> g_boneDataPool_1113AC0;

// ------------------------------------------------------------------------------------------------
// Lifecycle
// ------------------------------------------------------------------------------------------------

// 0xBFAAD0
CPrimNode::CPrimNode()
{
    // CSubPrim() has run; m_children constructs itself (its sentinel head is allocated here).
    m_pBoneData = NULL;
    m_pParent = NULL;
    m_field04 = 0x1FFFF;   // base format word; re-stored here (redundant with CSubPrim's ctor)
    m_pPose = NULL;
}

// 0xBFB890 (reached from the slot-0 deleting thunk 0xBFB910, which the compiler generates).
CPrimNode::~CPrimNode()
{
    Release();            // non-virtual direct call (0xBFB500)
    m_children.clear();
    // The list sentinel head and the CSubPrim base are released by the compiler-emitted destruction.
}

// slot 1 (0xBFA240)
int CPrimNode::Load(void* /*pArchive*/, void* pOwner)
{
    m_field08 = reinterpret_cast<INT_PTR>(pOwner);   // base +0x08 = the owning CPrimBranch

    // quirk: the original does not null-check the pose allocation before writing the three matrices.
    m_pPose = static_cast<D3DXMATRIX*>(g_poseMatrixPool192_1113A70.Alloc());
    for (int i = 0; i < 3; ++i)
    {
        D3DXMATRIX& matrix = m_pPose[i];
        memset(&matrix, 0, sizeof(D3DXMATRIX));
        matrix.m[0][0] = 1.0f;
        matrix.m[1][1] = 1.0f;
        matrix.m[2][2] = 1.0f;
        matrix.m[3][3] = 1.0f;
    }
    return 1;
}

// slot 2 (0xBFAB40)
const LString* CPrimNode::GetName()
{
    // quirk: dereferences (m_pBoneData + 4) even when m_pBoneData is NULL (returns 4).
    return &m_pBoneData->name1;
}

// slot 3 (0xBFB500)
void CPrimNode::Release()
{
    if (m_pBoneData)
    {
        g_boneDataPool_1113AC0.Delete(m_pBoneData);   // 0xBFB4A0
        m_pBoneData = NULL;
    }

    // A CPrimNode destroyed before Load ran has no pose (the original frees the NULL pose into the
    // pool and corrupts its free list).
    if (m_pPose)
    {
        g_poseMatrixPool192_1113A70.Free(m_pPose);
        m_pPose = NULL;
    }
}

// 0xBF9E60
void CPrimNode::SetBoneData(BoneData* pRecord)
{
    m_pBoneData = pRecord;
    const float* apTransforms[3] = { pRecord->transform0, pRecord->transform1, pRecord->transform2 };
    for (int i = 0; i < 3; ++i)
    {
        // 0xBF9CC0 is d3dx's D3DXMatrixRotationQuaternion (it writes the whole matrix, translation 0).
        D3DXMatrixRotationQuaternion(&m_pPose[i], reinterpret_cast<const D3DXQUATERNION*>(apTransforms[i]));
        m_pPose[i]._41 = apTransforms[i][4];
        m_pPose[i]._42 = apTransforms[i][5];
        m_pPose[i]._43 = apTransforms[i][6];
    }
}
