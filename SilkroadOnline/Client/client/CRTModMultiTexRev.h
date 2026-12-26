#pragma once

#include "CRTMod.h"
#include "BSLib/PoolStl.h"   // LString : the client's pooled narrow std::string

// CRTModMultiTexRev (RTTI .?AVCRTModMultiTexRev@@, vftable 0x00E0E834) : public CRTMod.
// "Reverse" multi-texture render modifier, a near-twin of CRTModMultiTex: it owns the same stage token,
// a by-name texture-resource handle, a pooled name string, an "apply" callback pair and a "teardown"
// callback pair. It differs in its render path (it binds the detail texture to sampler 0 and sets extra
// state flags) and in its mod-type id, which the ctor stamps as 10.
//
// Byte layout (ctor 0xC83350). sizeof 0x74:
//   +0x00 CRTMod base (0x40 bytes)
//   +0x40 m_stage          render-pass stage/sampler token (ctor 1)
//   +0x44 m_pDetailTexture the acquired detail-texture primitive (ctor 0)
//   +0x48 m_name2          pooled texture name (LString, 0x1C bytes)
//   +0x64 m_pApply[0]      ApplyPass0 (0xC83300)
//   +0x68 m_pApply[1]      ApplyPass1 (0xC82F40)
//   +0x6C m_pTeardown[0]   TeardownPass0 (0xC83080)
//   +0x70 m_pTeardown[1]   TeardownPass1 (0xC830C0)
class CPrimTexture;

class CRTModMultiTexRev : public CRTMod
{
public:
    typedef int (*StageFn)(CRTModMultiTexRev* self);

    CRTModMultiTexRev();             // 0xC83350
    virtual ~CRTModMultiTexRev();    // real dtor 0xC831E0; scalar-deleting thunk 0xC83270 (slot 0)

    // slot 1 (0xC83290): store the base parameters, then copy the mesh's name into m_name2.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 4 (0xC83160): render pass. Allocates the stage token, lazily loads the detail texture, runs
    // the selected apply callback, binds the resolved sampler to stage 0, and sets the pass flags.
    virtual int Reserved04(int id, INT_PTR param2, int* pStateFlags);

    // slot 5 (0xC83020): render teardown. Unbinds the sampler, runs the selected teardown callback, and
    // releases the stage token.
    virtual int Reserved05(int id, int* pStateFlags);

    // 0xC82F10 (non-virtual): release the loaded detail-texture resource back to the manager.
    void ReleaseResource();

    // 0xC83130 (non-virtual): acquire the detail texture named by m_name2 into m_pDetailTexture.
    int AcquireResource();

    static int ApplyPass0(CRTModMultiTexRev* self);      // 0xC83300  m_pApply[0]
    static int ApplyPass1(CRTModMultiTexRev* self);      // 0xC82F40  m_pApply[1]
    static int TeardownPass0(CRTModMultiTexRev* self);   // 0xC83080  m_pTeardown[0]
    static int TeardownPass1(CRTModMultiTexRev* self);   // 0xC830C0  m_pTeardown[1]

public:
    int     m_stage;           // +0x40
    CPrimTexture* m_pDetailTexture;  // +0x44
    LString m_name2;           // +0x48
    StageFn m_pApply[2];       // +0x64, +0x68
    StageFn m_pTeardown[2];    // +0x6C, +0x70
};

C_ASSERT(offsetof(CRTModMultiTexRev, m_stage)          == 0x40);
C_ASSERT(offsetof(CRTModMultiTexRev, m_pDetailTexture) == 0x44);
C_ASSERT(offsetof(CRTModMultiTexRev, m_name2)          == 0x48);
C_ASSERT(offsetof(CRTModMultiTexRev, m_pApply)         == 0x64);
C_ASSERT(offsetof(CRTModMultiTexRev, m_pTeardown)      == 0x6C);
C_ASSERT(sizeof(CRTModMultiTexRev) == 0x74);
