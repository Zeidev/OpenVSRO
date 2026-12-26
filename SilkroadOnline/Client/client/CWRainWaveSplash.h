#pragma once

#include "CWeather.h"

// CWRainWaveSplash (RTTI .?AVCWRainWaveSplash@@, vftable 0xDE53B4, 15 slots; runtime-class record 0x0110A530,
// registered under CWeather's record): the splash quad on the water (the unit quad of CWRainWave). sizeof 0x94:
// a CWeather with the CClassLink<CWRainWaveSplash> list entry (own list, statics 0xEC5AD0..), the start delay,
// the current scale and colour, and the started flag. It swells from 0 to 10 while the delay runs, then fades
// out over 2 s and removes itself.
//
// vftable (declaration order is slot order; slots 0-14 are CWeather's):
//   0 GetClassMetadataAddress 0xA44D70 (override)    9 Update  0xA44A40 (override)
//   1 GetClassMetadataValue   0xA44D80 (override)   10 Render  0xA45140 (override)
//   2 ~CWRainWaveSplash / scalar 0xA44EB0 (override)
//   7 OnCreate                0xA44820 (override, index name SetStartDelay)
class CWRainWaveSplash : public CWeather
{
public:
    // 0xA44D70 (slot 0): the CWRainWaveSplash runtime-class record 0x0110A530.
    virtual void* GetClassMetadataAddress();
    // 0xA44D80 (slot 1): the record's +0x0C dword, its base-class link.
    virtual INT_PTR GetClassMetadataValue();
    // 0xA44D90; scalar deleting thunk 0xA44EB0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CWRainWaveSplash();

    // 0xA44820 (slot 7, `retn 4`; the creation parameter is the start delay in ms, not a pointer): set the
    // delay and arm the start.
    virtual void OnCreate(void* pCreateParam);
    // 0xA44A40 (slot 9): before the delay the scale and alpha rise with age / delay; after it the splash
    // swells and fades out over 2000 ms, then it is removed.
    virtual void Update();
    // 0xA45140 (slot 10): draw the flat quad (the CWRainWave quad) scaled by m_fScale with m_dwColor as the
    // texture factor; no visibility test.
    virtual void Render();

public:
    // 0xA44D40: CWeather base, the CWRainWaveSplash vptr, the CClassLink<CWRainWaveSplash> member constructor
    // (0xA44C10), scale 0 and colour 0 (start delay and started flag stay untouched).
    CWRainWaveSplash();

    // 0xA44E20: factory create entry of the runtime-class record: MemCacheAlloc(0x94) + ctor; NULL when the
    // allocation fails.
    static CWRainWaveSplash* CreateObject();
    // 0xA447F0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CWRainWaveSplash* pObject);

public:
    CClassLink<CWRainWaveSplash>  m_splashLink;    // +0x74 entry in the CWRainWaveSplash list (statics 0xEC5AD0..)
    DWORD                         m_dwStartDelay;  // +0x84 age (ms) at which the splash starts to fade
    float                         m_fScale;        // +0x88 the quad scale
    DWORD                         m_dwColor;       // +0x8C texture factor (alpha in the top byte)
    BYTE                          m_bStarted;      // +0x90 the fade phase began
    BYTE                          m_abyPadding91[3]; // +0x91

private:
    CWRainWaveSplash(const CWRainWaveSplash&);              // not defined; no copy reached in the original
    CWRainWaveSplash& operator=(const CWRainWaveSplash&);   // not defined
};

C_ASSERT(sizeof(CWRainWaveSplash) == 0x94);
C_ASSERT(offsetof(CWRainWaveSplash, m_splashLink)   == 0x74);
C_ASSERT(offsetof(CWRainWaveSplash, m_dwStartDelay) == 0x84);
C_ASSERT(offsetof(CWRainWaveSplash, m_fScale)       == 0x88);
C_ASSERT(offsetof(CWRainWaveSplash, m_dwColor)      == 0x8C);
C_ASSERT(offsetof(CWRainWaveSplash, m_bStarted)     == 0x90);

// 0x0110A530: the CWRainWaveSplash runtime-class record (defined in CWRainWaveSplash.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CWRainWaveSplashRuntimeClass;
