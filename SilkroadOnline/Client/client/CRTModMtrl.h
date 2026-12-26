#pragma once

#include "CRTMod.h"

// CRTModMtrl (RTTI .?AVCRTModMtrl@@, vftable 0x00E0E774) : public CRTMod.
// Material render modifier: animates a mesh's material colours and alpha over time and programs the fixed
// -function material/lighting render states for the pass. Beyond the base it holds a frame-advance phase
// (with a ping-pong direction), four RGBA colour slots, a specular power, an animated alpha (packed into
// a D3DRS_TEXTUREFACTOR word), and three stored frame-advance callbacks selected by the mesh. The ctor
// leaves the base mod-type (m_field18) at 0.
//
// Byte layout (ctor 0xC81CB0). sizeof 0xA8:
//   +0x00 CRTMod base (0x40 bytes)
//   +0x40 m_frameMode    ping-pong direction state for FrameAdvancePingPong (int; ctor 1)
//   +0x44 m_phase        frame-time accumulator (int; ctor 0)
//   +0x48 m_flags48      material render mode (int; ctor 517, Initialize overwrites from the record)
//   +0x4C m_colors[16]   four RGBA colour slots; Initialize fills them from the matched record
//   +0x8C m_power        specular power (float; ctor 10.0)
//   +0x90 m_packedAlpha  current alpha packed as (byte)<<24 for D3DRS_TEXTUREFACTOR (ctor 0)
//   +0x94 m_alpha        animated alpha value (float; ctor 0)
//   +0x98 m_alphaDir     alpha animation direction, 0 = fade down / 1 = fade up (int; ctor 1)
//   +0x9C m_pAdvance[0]  FrameAdvanceWrap     (0xC81B50)
//   +0xA0 m_pAdvance[1]  FrameAdvancePingPong (0xC81B80)
//   +0xA4 m_pAdvance[2]  FrameAdvanceClamp    (0xC81BD0)
class CRTModMtrl : public CRTMod
{
public:
    typedef unsigned (*AdvanceFn)(CRTModMtrl* self, int dt);

    CRTModMtrl();                    // 0xC81CB0
    virtual ~CRTModMtrl();           // real dtor 0xC81A50; scalar-deleting thunk 0xC81D60 (slot 0)

    // slot 1 (0xC82050): store the base parameters, then look the material record up in the context's
    // material map and copy its colour block / mode into this modifier.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 2 (0xC821A0): per-tick update. Advances the frame phase through the mesh-selected callback,
    // then updates the pulsing alpha and the keyframed colours.
    virtual int Reserved02(int deltaMs);

    // slot 4 (0xC821F0): render pass. Programs the material/lighting render states the mesh requests and
    // writes the current material colour block to the output material struct.
    virtual int Reserved04(int id, INT_PTR param2, int* pStateFlags);

    // slot 5 (0xC82450): render teardown. Restores the material/lighting render states to their defaults.
    virtual int Reserved05(int id, int* pStateFlags);

    // 0xC81A60 (non-virtual): advance the pulsing alpha within the mesh's [min,max] band and repack it.
    void UpdateAlpha(int deltaMs);

    // 0xC81E40 (non-virtual): interpolate the keyframed colours and specular power at the current phase.
    int UpdateColorKeyframes(int deltaMs);

    // 0xC82590 (orphan accessor, no call sites): returns the address of the base name field (this+0x1C).
    char* GetNameStorage();

    static unsigned FrameAdvanceWrap(CRTModMtrl* self, int dt);      // 0xC81B50  m_pAdvance[0]
    static unsigned FrameAdvancePingPong(CRTModMtrl* self, int dt);  // 0xC81B80  m_pAdvance[1]
    static unsigned FrameAdvanceClamp(CRTModMtrl* self, int dt);     // 0xC81BD0  m_pAdvance[2]

public:
    int       m_frameMode;    // +0x40
    int       m_phase;        // +0x44
    int       m_flags48;      // +0x48
    float     m_colors[16];   // +0x4C
    float     m_power;        // +0x8C
    int       m_packedAlpha;  // +0x90
    float     m_alpha;        // +0x94
    int       m_alphaDir;     // +0x98
    AdvanceFn m_pAdvance[3];  // +0x9C, +0xA0, +0xA4
};

C_ASSERT(offsetof(CRTModMtrl, m_frameMode)   == 0x40);
C_ASSERT(offsetof(CRTModMtrl, m_phase)       == 0x44);
C_ASSERT(offsetof(CRTModMtrl, m_flags48)     == 0x48);
C_ASSERT(offsetof(CRTModMtrl, m_colors)      == 0x4C);
C_ASSERT(offsetof(CRTModMtrl, m_power)       == 0x8C);
C_ASSERT(offsetof(CRTModMtrl, m_packedAlpha) == 0x90);
C_ASSERT(offsetof(CRTModMtrl, m_alpha)       == 0x94);
C_ASSERT(offsetof(CRTModMtrl, m_alphaDir)    == 0x98);
C_ASSERT(offsetof(CRTModMtrl, m_pAdvance)    == 0x9C);
C_ASSERT(sizeof(CRTModMtrl) == 0xA8);
