#pragma once

#include "CRTMod.h"
#include "BSLib/PoolStl.h"   // LString : the client's pooled narrow std::string

// CRTModMultiTex (RTTI .?AVCRTModMultiTex@@, vftable 0x00E0E7F4) : public CRTMod.
// Multi-texture (detail) render modifier. Beyond the base it owns a render-pass stage token, a loaded
// texture-resource handle acquired by name, a pooled name string, and two pairs of stored callbacks: an
// "apply" pair (selected by the mesh) that programs the extra texture stage, and a "teardown" pair that
// restores it. The constructor stamps the base mod-type (m_field18) with 1.
//
// Byte layout (ctor 0xC82EC0). sizeof 0x74:
//   +0x00 CRTMod base (0x40 bytes)
//   +0x40 m_stage          render-pass stage/sampler token (ctor 1)
//   +0x44 m_pDetailTexture the acquired detail-texture primitive (ctor 0)
//   +0x48 m_name2          pooled texture name (LString, 0x1C bytes)
//   +0x64 m_pApply[0]      ApplyPass0 (0xC82E70)
//   +0x68 m_pApply[1]      ApplyPass1 (0xC82AC0)
//   +0x6C m_pTeardown[0]   TeardownPass0 (0xC82C00)
//   +0x70 m_pTeardown[1]   TeardownPass1 (0xC82C40)
class CPrimTexture;

class CRTModMultiTex : public CRTMod
{
public:
    typedef int (*StageFn)(CRTModMultiTex* self);   // plain fn ptr in the object (house style)

    CRTModMultiTex();                // 0xC82EC0
    virtual ~CRTModMultiTex();       // real dtor 0xC82D50; scalar-deleting thunk 0xC82DE0 (slot 0)

    // slot 1 (0xC82E00): store the base parameters, then copy the mesh's name into m_name2.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 4 (0xC82CE0): render pass. Allocates the stage token, lazily loads the detail texture, binds
    // its resolved sampler, and runs the mesh-selected apply callback.
    virtual int Reserved04(int id, INT_PTR param2, int* pStateFlags);

    // slot 5 (0xC82BA0): render teardown. Unbinds the sampler, runs the selected teardown callback, and
    // releases the stage token.
    virtual int Reserved05(int id, int* pStateFlags);

    // 0xC82A90 (non-virtual): release the loaded detail-texture resource back to the manager.
    void ReleaseResource();

    // 0xC82CB0 (non-virtual): acquire the detail texture named by m_name2 into m_pDetailTexture.
    int AcquireResource();

    static int ApplyPass0(CRTModMultiTex* self);      // 0xC82E70  m_pApply[0]
    static int ApplyPass1(CRTModMultiTex* self);      // 0xC82AC0  m_pApply[1]
    static int TeardownPass0(CRTModMultiTex* self);   // 0xC82C00  m_pTeardown[0]
    static int TeardownPass1(CRTModMultiTex* self);   // 0xC82C40  m_pTeardown[1]

public:
    int     m_stage;           // +0x40
    CPrimTexture* m_pDetailTexture;  // +0x44
    LString m_name2;           // +0x48
    StageFn m_pApply[2];       // +0x64, +0x68
    StageFn m_pTeardown[2];    // +0x6C, +0x70
};

C_ASSERT(offsetof(CRTModMultiTex, m_stage)          == 0x40);
C_ASSERT(offsetof(CRTModMultiTex, m_pDetailTexture) == 0x44);
C_ASSERT(offsetof(CRTModMultiTex, m_name2)          == 0x48);
C_ASSERT(offsetof(CRTModMultiTex, m_pApply)         == 0x64);
C_ASSERT(offsetof(CRTModMultiTex, m_pTeardown)      == 0x6C);
C_ASSERT(sizeof(CRTModMultiTex) == 0x74);
