#pragma once

#include "CRTMod.h"

// CRTModEnvMap (RTTI .?AVCRTModEnvMap@@, vftable 0x00E0E874) : public CRTMod.
// Environment-map render-modifier. Beyond the base CRTMod it adds a render-pass token and two "apply
// texture-stage-state" callbacks selected by the attached mesh's material flags. The constructor stamps
// the base mod-type field (m_field18) with 3.
//
// Byte layout (ctor 0xC83A90). sizeof 0x4C:
//   +0x00 CRTMod base (0x40 bytes)
//   +0x40 m_passToken   render-pass / render-state index (ctor 1, reset to 0 while rendering)
//   +0x44 m_pApply[0]   apply-states callback for material selector 0 (ctor = ApplyPass0, 0xC83520)
//   +0x48 m_pApply[1]   apply-states callback for material selector 1 (ctor = ApplyPass1, 0xC833F0)
class CRTModEnvMap : public CRTMod
{
public:
    CRTModEnvMap();                   // 0xC83A90
    virtual ~CRTModEnvMap();          // slot 0 (real dtor 0xC833A0; scalar-deleting thunk 0xC833D0)

    // slot 4 (0xC83690): apply this env-map pass for the given render id. Sets up the texture blend
    // stages (directly, or via the selected ApplyPassN callback) and returns the last cached setter result.
    virtual int Reserved04(int id, INT_PTR param2, int* pStateFlags);

    // slot 5 (0xC83910): tear the env-map pass back down for the given render id.
    virtual int Reserved05(int id, int* pStateFlags);

    // Two orphan accessors (0xC833B0 / 0xC833C0): no call sites, and they read fields far past the end of
    // the constructed object; see the extended-view note in the .cpp. Kept for module completeness.
    int GetField194() const;          // 0xC833B0
    int GetField1E0() const;          // 0xC833C0

    // The two stored apply-states callbacks (not vtable slots; plain function pointers in the object).
    static void ApplyPass0(CRTModEnvMap* self);   // 0xC83520
    static void ApplyPass1(CRTModEnvMap* self);   // 0xC833F0

public:
    int  m_passToken;                             // +0x40
    void (*m_pApply[2])(CRTModEnvMap* self);      // +0x44, +0x48
};

C_ASSERT(offsetof(CRTModEnvMap, m_passToken) == 0x40);
C_ASSERT(offsetof(CRTModEnvMap, m_pApply)    == 0x44);
C_ASSERT(sizeof(CRTModEnvMap) == 0x4C);
