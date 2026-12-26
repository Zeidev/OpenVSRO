#pragma once

#include "CRTMod.h"

// CRTModDyVertex (RTTI .?AVCRTModDyVertex@@, vftable 0x00E0EA0C) : public CRTMod.
// A "dynamic vertex" render-modifier. It carries no state beyond the base CRTMod: the constructor only
// stamps the base mod-type field (m_field18) with 8. It overrides three of the base vtable slots:
//   slot 0  scalar-deleting destructor (0xC84360 -> real dtor 0xC84350 -> ~CRTMod)
//   slot 1  Initialize (0xC84310): CRTMod::Initialize with the result normalized to a 0/1 BOOL
//   slot 2  Reserved02 (0xC84340): returns MeetsContextThreshold()
class CRTModDyVertex : public CRTMod
{
public:
    CRTModDyVertex();                 // 0xC842E0
    virtual ~CRTModDyVertex();        // slot 0 (real dtor 0xC84350; scalar-deleting thunk 0xC84360)

    // slot 1 (0xC84310): store the five configuration parameters via the base, return the boolean form.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 2 (0xC84340): this reserved slot is bound to the base context-threshold test.
    virtual int Reserved02(int);
};

C_ASSERT(sizeof(CRTModDyVertex) == 0x40);   // no members beyond CRTMod
