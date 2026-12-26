#pragma once

#include "CWeather.h"
#include "SBillboardVertexXYZ.h"

// CWRainWave (RTTI .?AVCWRainWave@@, vftable 0xDE5374, 15 slots; runtime-class record 0x0110A470, registered
// under CWeather's record): the expanding ring a rain drop leaves on the water (CWRain::Update creates it).
// sizeof 0x84: a CWeather with the CClassLink<CWRainWave> list entry (own list, statics 0xEC5AB4..). It grows
// and fades for 1.2 s, then removes itself.
//
// vftable (declaration order is slot order; slots 0-14 are CWeather's):
//   0 GetClassMetadataAddress 0xA44D00 (override)    9 Update  0xA44A00 (override)
//   1 GetClassMetadataValue   0xA44D10 (override)   10 Render  0xA44ED0 (override)
//   2 ~CWRainWave / scalar    0xA44E90 (override)
//   7 OnCreate                0xA44810 (override, empty)
class CWRainWave : public CWeather
{
public:
    // 0xA44D00 (slot 0): the CWRainWave runtime-class record 0x0110A470.
    virtual void* GetClassMetadataAddress();
    // 0xA44D10 (slot 1): the record's +0x0C dword, its base-class link.
    virtual INT_PTR GetClassMetadataValue();
    // 0xA44D20; scalar deleting thunk 0xA44E90 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CWRainWave();

    // 0xA44810 (slot 7, `retn 4`, empty): the wave needs no creation parameter.
    virtual void OnCreate(void* pCreateParam);
    // 0xA44A00 (slot 9): the wave is removed once it is older than 1200 ms.
    virtual void Update();
    // 0xA44ED0 (slot 10): when the wave is in view, draw the flat quad on the water, scaled by age / 300 ms
    // (up to 4) and fading out.
    virtual void Render();

public:
    // 0xA44CE0: CWeather base, the CWRainWave vptr, then the CClassLink<CWRainWave> member constructor
    // (0xA44BA0).
    CWRainWave();

    // 0xA44DB0: factory create entry of the runtime-class record: MemCacheAlloc(0x84) + ctor; NULL when the
    // allocation fails.
    static CWRainWave* CreateObject();
    // 0xA447D0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CWRainWave* pObject);

    // The unit quad on the water (corners (+-1, 0, +-1), texture corners 0 / 1) both CWRainWave and
    // CWRainWaveSplash scale into s_aQuadVertices (statics 0x0110A490 / 0x0110A4E0, initialisers 0xD76B60 /
    // 0xD76C90).
    enum { kQuadCorners = 4 };
    static const SBillboardVertexXYZ s_aQuadTemplate[kQuadCorners];
    static SBillboardVertexXYZ       s_aQuadVertices[kQuadCorners];

public:
    CClassLink<CWRainWave>  m_waveLink;   // +0x74 entry in the CWRainWave object list (statics 0xEC5AB4..)

private:
    CWRainWave(const CWRainWave&);              // not defined; no copy reached in the original
    CWRainWave& operator=(const CWRainWave&);   // not defined
};

C_ASSERT(sizeof(CWRainWave) == 0x84);
C_ASSERT(offsetof(CWRainWave, m_waveLink) == 0x74);

// 0x0110A470: the CWRainWave runtime-class record (defined in CWRainWave.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CWRainWaveRuntimeClass;
