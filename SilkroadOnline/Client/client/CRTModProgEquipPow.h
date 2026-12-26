#pragma once

#include <d3dx9math.h>   // D3DXMATRIX
#include "CRTMod.h"

// CRTModProgEquipPow (RTTI .?AVCRTModProgEquipPow@@, vftable 0xE0EACC) : public CRTMod. The "programmed
// equipment power" modifier: the glow pass of upgraded equipment. Its data (m_field04) is a
// ModDataProgEquipPow: a texture bound to stage 0 and scrolled by two texture matrices, and a texture
// factor colour pulsing between two colours. The constructor stamps the mod-type field (m_field18) 11.
// Created by the modifier factory 0xC797F0 (0xC793B0: pool allocation + constructor).
//
// Byte layout (ctor 0xC847F0, the slots below), sizeof 0xE0:
//   +0x00 CRTMod base (0x40)
//   +0x40 two words no method touches
//   +0x48 m_matScroll         uploaded transposed as vertex-shader constants c17..c20 (scroll in _41/_42)
//   +0x88 m_matTexture0       the fixed-function D3DTS_TEXTURE0 transform (scroll in _31/_32)
//   +0xC8 two words no method touches
//   +0xD0 m_dwTextureFactor   the pulse colour (0xFFrrggbb)
//   +0xD4 m_dwPulseTime       ms into the current half pulse
//   +0xD8 m_nPulseDirection   +1 rising (from -> to), -1 falling
//   +0xDC m_dwSavedStateFlags the caller's state flags, restored by slot 5
class CRTModProgEquipPow : public CRTMod
{
public:
    // 0xC847F0: both matrices identity, the mod type 11, the factor 0xFFFFFFFF, rising, time 0.
    CRTModProgEquipPow();
    // slot 0 (0xC844C0; scalar-deleting thunk 0xC845B0 is the compiler's): only the base teardown.
    virtual ~CRTModProgEquipPow();

    // slot 1 (0xC844D0): CRTMod::Initialize, then the texture factor from the data's start colour.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);
    // slot 2 (0xC845D0): advance by nElapsedMs: the pulse colour (when the data has a period) and the
    // texture scroll of both matrices.
    virtual int Reserved02(int nElapsedMs);
    // slot 4 (0xC848A0): set up the glow pass: the state flags (saved), the alpha test, the texture
    // factor, the two texture stages, the texture, the scroll constants and the texture transform.
    virtual int Reserved04(int id, INT_PTR param2, int* pStateFlags);
    // slot 5 (0xC84B00): undo slot 4 (the renderer's default texture matrix restored).
    virtual int Reserved05(int id, int* pStateFlags);

private:
    // Whether the passes apply (the base context threshold and the render signature).
    bool IsActive();

public:
    DWORD      m_field40;            // +0x40 not touched
    DWORD      m_field44;            // +0x44 not touched
    D3DXMATRIX m_matScroll;          // +0x48
    D3DXMATRIX m_matTexture0;        // +0x88
    DWORD      m_fieldC8;            // +0xC8 not touched
    DWORD      m_fieldCC;            // +0xCC not touched
    D3DCOLOR   m_dwTextureFactor;    // +0xD0
    DWORD      m_dwPulseTime;        // +0xD4
    int        m_nPulseDirection;    // +0xD8
    DWORD      m_dwSavedStateFlags;  // +0xDC
};

C_ASSERT(offsetof(CRTModProgEquipPow, m_matScroll)         == 0x48);
C_ASSERT(offsetof(CRTModProgEquipPow, m_matTexture0)       == 0x88);
C_ASSERT(offsetof(CRTModProgEquipPow, m_dwTextureFactor)   == 0xD0);
C_ASSERT(offsetof(CRTModProgEquipPow, m_nPulseDirection)   == 0xD8);
C_ASSERT(offsetof(CRTModProgEquipPow, m_dwSavedStateFlags) == 0xDC);
C_ASSERT(sizeof(CRTModProgEquipPow) == 0xE0);
