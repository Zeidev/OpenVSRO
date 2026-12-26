#pragma once

#include "CWeather.h"

// CWRain (RTTI .?AVCWRain@@, vftable 0xDE5314, 15 slots; runtime-class record 0x0110A3E0, registered under
// CWeather's record): one falling rain drop of CGWeatherManager's rain. sizeof 0x88: a CWeather with the
// CClassLink<CWRain> list entry (own list, statics 0xEC5A24..) and the height of the water below the drop.
// The drop falls from m_fStartY with gravity 4.9 over its age; at the water it spawns a CWRainWave and removes
// itself.
//
// vftable (declaration order is slot order; slots 0-14 are CWeather's):
//   0 GetClassMetadataAddress 0xA44490 (override)    9 Update       0xA442C0 (override)
//   1 GetClassMetadataValue   0xA444A0 (override)   10 Render       0xA44560 (override)
//   2 ~CWRain / scalar dtor   0xA44540 (override)   14 SetFallTime  0xA44190 (override)
//   7 OnCreate                0xA44140 (override, index name SetPosition)
class CWRain : public CWeather
{
public:
    // 0xA44490 (slot 0): the CWRain runtime-class record 0x0110A3E0.
    virtual void* GetClassMetadataAddress();
    // 0xA444A0 (slot 1): the record's +0x0C dword, its base-class link.
    virtual INT_PTR GetClassMetadataValue();
    // 0xA444B0; scalar deleting thunk 0xA44540 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CWRain();

    // 0xA44140 (slot 7, `retn 4`; the creation parameter is the const D3DXVECTOR3* start position): take the
    // position, remember its height as the fall start and ask the world for the water height below it
    // (default -1e38 when there is none).
    virtual void OnCreate(void* pCreateParam);
    // 0xA442C0 (slot 9): the drop's height follows the fall from m_fStartY over its age (+10 s); below the
    // player by 500 it is removed; when it reaches the water it spawns a CWRainWave there and is removed.
    virtual void Update();
    // 0xA44560 (slot 10): when the drop is in view, draw it as a three-corner streak on each of the 3 x 3
    // tiles around it, turned towards the camera.
    virtual void Render();
    // 0xA44190 (slot 14): add the fall of fSeconds to the start height (gravity 4.9).
    virtual void SetFallTime(float fSeconds);

public:
    // 0xA44470: CWeather base, the CWRain vptr, then the CClassLink<CWRain> member constructor (0xA443D0).
    CWRain();

    // 0xA444D0: factory create entry of the runtime-class record: MemCacheAlloc(0x88) + ctor; NULL when the
    // allocation fails.
    static CWRain* CreateObject();
    // 0xA44120: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CWRain* pObject);

public:
    CClassLink<CWRain>  m_rainLink;       // +0x74 entry in the CWRain object list (statics 0xEC5A24..)
    float               m_fWaterHeight;   // +0x84 the water height under the drop (OnCreate)

private:
    CWRain(const CWRain&);              // not defined; no copy reached in the original
    CWRain& operator=(const CWRain&);   // not defined
};

C_ASSERT(sizeof(CWRain) == 0x88);
C_ASSERT(offsetof(CWRain, m_rainLink)     == 0x74);
C_ASSERT(offsetof(CWRain, m_fWaterHeight) == 0x84);

// 0x0110A3E0: the CWRain runtime-class record (defined in CWRain.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CWRainRuntimeClass;
