#pragma once

#include "CRTMod.h"

// CRTModBumpEnv (RTTI .?AVCRTModBumpEnv@@, vftable 0x00E0E8B4) : public CRTMod.
// Bump/environment render-modifier. Beyond the base it owns two render-pass stage tokens (allocated from
// the global pass counter while rendering) and two "apply texture-stage-state" callbacks selected by the
// attached mesh material. The constructor stamps the base mod-type field (m_field18) with 4.
//
// Byte layout (ctor 0xC83E20). sizeof 0x50:
//   +0x00 CRTMod base (0x40 bytes)
//   +0x40 m_stage0     first stage token  (ctor 1)
//   +0x44 m_stage1     second stage token (ctor 2)
//   +0x48 m_pApply[0]  apply-states callback for material selector 0 (ctor = ApplyBumpPass0, 0xC83DD0)
//   +0x4C m_pApply[1]  apply-states callback for material selector 1 (ctor = ApplyBumpPass1, 0xC83B00)
class CRTModBumpEnv : public CRTMod
{
public:
    CRTModBumpEnv();                  // 0xC83E20
    virtual ~CRTModBumpEnv();         // slot 0 (real dtor 0xC83AC0; scalar-deleting thunk 0xC83AE0)

    // slot 4 (0xC83C30): apply the bump pass for the given render id (binds the bump map, sets the blend
    // stages for both stage tokens, then runs the selected ApplyBumpPassN callback).
    virtual int Reserved04(int id, INT_PTR param2, int* pStateFlags);

    // slot 5 (0xC83BA0): tear the bump pass back down and release the two stage tokens.
    virtual int Reserved05(int id, int* pStateFlags);

    // Orphan accessor (0xC83AD0): no call sites; reads a dword at +0x198 past the object. Kept for
    // module completeness (see the extended-view note in the .cpp).
    int GetField198() const;          // 0xC83AD0

    // 0xC5AEE0: bounds-checked element-address accessor for a pointer vector ("vec.first + 4*index" with
    // the _SECURE_SCL range check). A real standalone helper this compiland owns; returns the element
    // address as an int.
    static INT_PTR VectorAt(void* pVec, unsigned int index);

    // The two stored apply-states callbacks (plain function pointers in the object, not vtable slots).
    static int ApplyBumpPass0(CRTModBumpEnv* self);   // 0xC83DD0
    static int ApplyBumpPass1(CRTModBumpEnv* self);   // 0xC83B00

public:
    int  m_stage0;                               // +0x40
    int  m_stage1;                               // +0x44
    int  (*m_pApply[2])(CRTModBumpEnv* self);    // +0x48, +0x4C
};

C_ASSERT(offsetof(CRTModBumpEnv, m_stage0) == 0x40);
C_ASSERT(offsetof(CRTModBumpEnv, m_stage1) == 0x44);
C_ASSERT(offsetof(CRTModBumpEnv, m_pApply) == 0x48);
C_ASSERT(sizeof(CRTModBumpEnv) == 0x50);
