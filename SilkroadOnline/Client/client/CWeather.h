#pragma once

#include <windows.h>
#include <stddef.h>       // offsetof
#include <d3dx9math.h>    // D3DXVECTOR3
#include "BSNet/CClassLink.h"   // CClassLink<T>
#include "CIEntity.h"

// CWeather (RTTI .?AVCWeather@@, vftable 0xDE52B4, 15 slots; runtime-class record 0x0110A344, registered at
// 0xD769ED under CIEntity's record): the base of the weather particles CGWeatherManager spawns (CWRain,
// CWRainWave, CWRainWaveSplash, CWSnow, CWSnow2). sizeof 0x74: a CIEntity with the CClassLink<CWeather> list
// entry (every weather particle is in the CWeather list as well as in its own class list), the world
// position of the particle and one float the derived classes use.
//
// vftable (declaration order is slot order; slots 0-13 are CIEntity's):
//   0 GetClassMetadataAddress 0xA44040 (override)    7 OnCreate 0x52EA70 (inherited; the derived classes override)
//   1 GetClassMetadataValue   0xA44060 (override)   14 SetFallTime 0xA44050 (new, empty)
//   2 ~CWeather / scalar dtor 0xA44100 (override)
class CWeather : public CIEntity
{
public:
    // 0xA44040 (slot 0): the CWeather runtime-class record 0x0110A344.
    virtual void* GetClassMetadataAddress();
    // 0xA44060 (slot 1): the record's +0x0C dword, its base-class link.
    virtual INT_PTR GetClassMetadataValue();
    // 0xA44070; scalar deleting thunk 0xA44100 (slot 2, frees via MemCacheFree 0xB96130). Resets the
    // CClassLink<CWeather> member (unlinks), then ~CIEntity.
    virtual ~CWeather();

    // 0xA44050 (slot 14, `retn 4`, empty): advance the particle by fSeconds of fall time (CWRain only).
    virtual void SetFallTime(float fSeconds);

public:
    // 0xA44020: CIEntity base, the CWeather vptr, then the CClassLink<CWeather> member constructor (0xA43F80:
    // links the object into the CWeather list, whose auto-link flag 0x00EC59C4 is 1).
    CWeather();

    // 0xA44090: factory create entry of the runtime-class record: MemCacheAlloc(0x74) + ctor; NULL when the
    // allocation fails.
    static CWeather* CreateObject();
    // 0xA43E80: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CWeather* pObject);

    // The 3 x 3 grid of tile offsets (x, z in {-50, 0, 50}, y 0; the CWeather statics 0x0110A368 / 0x0110A550 /
    // 0x0110A640 of the original, one copy each) a rain or snow particle is drawn at around its position.
    enum { kTileCount = 9 };
    static const D3DXVECTOR3 s_avTileOffsets[kTileCount];

public:
    CClassLink<CWeather>  m_weatherLink;   // +0x54 entry in the CWeather object list (statics 0xEC59C4..)
    D3DXVECTOR3           m_vPos;          // +0x64 world position of the particle
    float                 m_fStartY;       // +0x70 CWRain: the height the drop started falling from; CWSnow /
                                           //       CWSnow2: the spawn height (never read)

private:
    CWeather(const CWeather&);              // not defined; no copy reached in the original
    CWeather& operator=(const CWeather&);   // not defined
};

C_ASSERT(sizeof(CWeather) == 0x74);
C_ASSERT(offsetof(CWeather, m_weatherLink) == 0x54);
C_ASSERT(offsetof(CWeather, m_vPos)        == 0x64);
C_ASSERT(offsetof(CWeather, m_fStartY)     == 0x70);

// 0x0110A344: the CWeather runtime-class record (defined in CWeather.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CWeatherRuntimeClass;
