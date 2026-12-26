#pragma once

#include "CRTMod.h"
#include "BSLib/PoolStl.h"

// CRTModTexAni (RTTI .?AVCRTModTexAni@@, vftable 0x00E0E7B4) : public CRTMod.
// Texture-coordinate animation modifier. Beyond the CRTMod base it owns a 4x4 texture-transform matrix,
// a frame cursor (sprite-sheet cell index) with a millisecond accumulator and a +/-1 direction, an
// "active" flag, and two stored per-frame update callbacks (TickFrames / ScrollMatrix) chosen by the
// attached mesh. The constructor stamps the base mod-type (m_field18) with 2.
//
// Byte layout (ctor 0xC82A00). sizeof 0x98:
//   +0x00 CRTMod base (0x40 bytes)
//   +0x40 m_accumMs    whole-ms accumulator feeding the frame stepper (int; ctor 0)
//   +0x44 m_frame      current sprite-sheet cell index (int; ctor 0, Start sets it)
//   +0x48 m_texMatrix  4x4 texture transform, initialised to identity by the ctor (16 floats)
//   +0x88 m_active     1 while the animation is running (byte; ctor 1)
//   +0x8C m_dir        step direction +1 / -1 (int; ctor 1)
//   +0x90 m_pUpdate[0] TickFrames  (0xC82640)
//   +0x94 m_pUpdate[1] ScrollMatrix(0xC82830)
class CRTModTexAni : public CRTMod
{
public:
    // Stored callbacks are plain function pointers in the object (self passed as the first argument),
    // matching the house style used by the sibling CRTMod* render modifiers.
    typedef int (*UpdateFn)(CRTModTexAni* self, int deltaMs);

    CRTModTexAni();                  // 0xC82A00
    virtual ~CRTModTexAni();         // real dtor 0xC825A0; scalar-deleting thunk 0xC82910 (slot 0)

    // slot 1 (0xC825B0): store the five base parameters, then, on success, (re)start the animation
    // through the virtual Start slot so a derived override can bind.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 2 (0xC82890): per-tick dispatch. When the context threshold is met, run the mesh-selected
    // update callback (TickFrames or ScrollMatrix) and return its result.
    virtual int Reserved02(int deltaMs);

    // slot 4 (0xC82970): render pass. Pushes the animated texture matrix to the device and flags the
    // render state the mesh asks for.
    virtual int Reserved04(int id, INT_PTR param2, int* pStateFlags);

    // slot 5 (0xC828C0): render teardown. Clears the texture stage the mesh bound.
    virtual int Reserved05(int id, int* pStateFlags);

    // slot 7 (0xC82930): (re)start the frame animation from the mesh's start cell.
    virtual int Reserved07();

    // 0xC825F0 (non-virtual): recompute the texture-matrix UV offset for the current cell from the
    // mesh's row/column grid.
    int UpdateCellUV();

    // The two stored per-tick callbacks (plain function pointers in the object, not vtable slots).
    static int TickFrames(CRTModTexAni* self, int deltaMs);     // 0xC82640  m_pUpdate[0]
    static int ScrollMatrix(CRTModTexAni* self, int deltaMs);   // 0xC82830  m_pUpdate[1]

public:
    int      m_accumMs;        // +0x40
    int      m_frame;          // +0x44
    float    m_texMatrix[16];  // +0x48
    BYTE     m_active;         // +0x88
    BYTE     _pad89[3];        // +0x89
    int      m_dir;            // +0x8C
    UpdateFn m_pUpdate[2];     // +0x90, +0x94
};

C_ASSERT(offsetof(CRTModTexAni, m_accumMs)  == 0x40);
C_ASSERT(offsetof(CRTModTexAni, m_frame)    == 0x44);
C_ASSERT(offsetof(CRTModTexAni, m_texMatrix)== 0x48);
C_ASSERT(offsetof(CRTModTexAni, m_active)   == 0x88);
C_ASSERT(offsetof(CRTModTexAni, m_dir)      == 0x8C);
C_ASSERT(offsetof(CRTModTexAni, m_pUpdate)  == 0x90);
C_ASSERT(sizeof(CRTModTexAni) == 0x98);
