#pragma once

#include "CRTMod.h"

// CRTModDyLattice (RTTI .?AVCRTModDyLattice@@, vftable 0x00E0EA8C) : public CRTMod.
// A "dynamic lattice" render-modifier, identical in shape to CRTModDyVertex/CRTModDyJoint: no state
// beyond the base; the constructor stamps the base mod-type field (m_field18) with 9. Overrides:
//   slot 0  scalar-deleting destructor (0xC844A0 -> real dtor 0xC84490 -> ~CRTMod)
//   slot 1  Initialize (0xC84450): CRTMod::Initialize with the result normalized to a 0/1 BOOL
//   slot 2  Reserved02 (0xC84480): returns MeetsContextThreshold()
class CRTModDyLattice : public CRTMod
{
public:
    CRTModDyLattice();                // 0xC84420
    virtual ~CRTModDyLattice();       // slot 0 (real dtor 0xC84490; scalar-deleting thunk 0xC844A0)

    // slot 1 (0xC84450): store the five configuration parameters via the base, return the boolean form.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 2 (0xC84480): this reserved slot is bound to the base context-threshold test.
    virtual int Reserved02(int);
};

C_ASSERT(sizeof(CRTModDyLattice) == 0x40);   // no members beyond CRTMod
