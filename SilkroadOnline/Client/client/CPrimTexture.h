#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CPrim.h"    // base: CPrim : public IPrim (sizeof 0x38)
#include "CTextureRuntime.h"   // the real embedded runtime texture (sizeof 0x54) held at +0x50

// CPrimTexture (RTTI .?AVCPrimTexture@@, vftable 0x00E0C8C4) : public CPrim.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\PrimTexture.cpp".
// A texture primitive: beyond the CPrim base it caches the surface dimensions/format and owns a
// CTextureRuntime that performs the actual (async or synchronous) device-texture loading.
class CPrimTexture : public CPrim
{
public:
    // 0xC1C9F0: CPrim::CPrim (base) then construct m_runtime; default the surface fields and set
    // m_formatType = 4 ("texture" format selector).
    CPrimTexture();

    // vtable slot 2 (0xC1CA70) — overrides CPrim::ClearElements: clear the base child handles, then reset
    // the texture runtime (release any device texture).
    virtual void ClearElements();

    // vtable slot 0 (dtor 0xC1CFB0; scalar-deleting thunk 0xC1D460, compiler re-emitted): ClearElements,
    // destroy m_runtime, then CPrim::~CPrim.
    virtual ~CPrimTexture();

    // vtable slot 1 (0xC1D020; thunk 0xC1D480) — overrides CPrim::OnQueryName: store the path (base), load
    // the texture file through the runtime (packed via the resource file-manager, else loose), then read
    // back the surface description and cache width/height/format. Returns 1 on success, 0 on failure.
    virtual int OnQueryName(void* pNamePath, INT_PTR nContext);

    // 0xC1D100: create a blank managed device texture of the given size/format/levels and hand it to the
    // runtime. Returns 1 on success, 0 if CreateTexture fails. Non-virtual.
    int LoadFromParams(int width, int height, int format, int levels);

    // 0xC1D1E0: convert the (locked) height/bump texture in place into a tangent-space normal map; stamps
    // m_state = 2 when done. Returns 1 on success, 0 if the surface cannot be locked. Non-virtual.
    int BuildNormalMap();

    // 0xC1CC40: validate that width/height are powers of two and return the mip-level count
    // (max(log2 w, log2 h) + 1) through pOut. Returns 1 when valid, 0 on a non-power-of-two size.
    static int ComputeMipLevels(int width, int height, int* pOut);

    // 0xC1CCC0: pack a unit normal (n[0..2]) plus a height sample into one 32-bit texel (the exact
    // round-to-nearest-even scaling the original uses).
    static int PackNormalColor(const float* normal, float height);

    // 0xC1CE70: stub that accepts unconditionally (returns 1). Free helper (__stdcall), source name
    // unresolved; behaviour-faithful best-effort name.
    static int QueryReady(int nContext);

    // 0xC1CFA0: getter reading +0x1DC of its owner. No callers and the offset lies well beyond
    // CPrimTexture, so the real owner is a larger object compiled into PrimTexture.obj; ported as a
    // raw-offset accessor only for coverage completeness.
    static int GetField0x1DC(void* pOwner);

public:
    int             m_width;      // +0x38
    int             m_height;     // +0x3C
    int             m_blockSize;  // +0x40  bytes per format block (from the D3D format)
    int             m_mipLevels;  // +0x44
    int             m_format;     // +0x48  D3DFORMAT
    int             m_state;      // +0x4C  0 = fresh, 2 = normal-map built
    CTextureRuntime m_runtime;    // +0x50
};

C_ASSERT(sizeof(CPrimTexture)              == 0xA4);
C_ASSERT(offsetof(CPrimTexture, m_width)   == 0x38);
C_ASSERT(offsetof(CPrimTexture, m_format)  == 0x48);
C_ASSERT(offsetof(CPrimTexture, m_runtime) == 0x50);
