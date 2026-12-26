#pragma once

#include "CRTMod.h"

// CRTModDyJoint (RTTI .?AVCRTModDyJoint@@, vftable 0x00E0EA4C) : public CRTMod.
// A "dynamic joint" render-modifier, identical in shape to CRTModDyVertex: no state beyond the base; the
// constructor stamps the base mod-type field (m_field18) with 7. Overrides:
//   slot 0  scalar-deleting destructor (0xC84400 -> real dtor 0xC843F0 -> ~CRTMod)
//   slot 1  Initialize (0xC843B0): CRTMod::Initialize with the result normalized to a 0/1 BOOL
//   slot 2  Reserved02 (0xC843E0): returns MeetsContextThreshold()
class CRTModDyJoint : public CRTMod
{
public:
    CRTModDyJoint();                  // 0xC84380
    virtual ~CRTModDyJoint();         // slot 0 (real dtor 0xC843F0; scalar-deleting thunk 0xC84400)

    // slot 1 (0xC843B0): store the five configuration parameters via the base, return the boolean form.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 2 (0xC843E0): this reserved slot is bound to the base context-threshold test.
    virtual int Reserved02(int);
};

C_ASSERT(sizeof(CRTModDyJoint) == 0x40);   // no members beyond CRTMod
