#pragma once

#include "CWeather.h"

// CWSnow (RTTI .?AVCWSnow@@, vftable 0xDE542C, 15 slots; runtime-class record 0x0110A5E4, registered under CWeather's
// record): a snowflake of the weather manager snow (the 3-in-4 kind). sizeof 0x88: a CWeather with the CClassLink<CWSnow> list entry (own list, statics
// 0xEC5B84..) and the two drift directions (each flips at random).
//
// vftable (declaration order is slot order; slots 0-14 are CWeather's):
//   0 GetClassMetadataAddress 0xA45640 (override)    9 Update  0xA45470 (override)
//   1 GetClassMetadataValue   0xA45650 (override)   10 Render  0xA45710 (override)
//   2 ~CWSnow / scalar dtor    0xA456F0 (override)
//   7 OnCreate                0xA45380 (override, empty)
class CWSnow : public CWeather
{
public:
    // 0xA45640 (slot 0): the CWSnow runtime-class record 0x0110A5E4.
    virtual void* GetClassMetadataAddress();
    // 0xA45650 (slot 1): the record's +0x0C dword, its base-class link.
    virtual INT_PTR GetClassMetadataValue();
    // 0xA45660; scalar deleting thunk 0xA456F0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CWSnow();

    // 0xA45380 (slot 7, `retn 4`, empty): the flake needs no creation parameter.
    virtual void OnCreate(void* pCreateParam);
    // 0xA45470 (slot 9): the flake falls 12.0 per second; below the player by 500 it is removed; every 4th
    // frame it is wrapped back to within 100 of the camera focus in x and z (by 200).
    virtual void Update();
    // 0xA45710 (slot 10): when the flake is in view, let it drift in x / z, then draw it as a camera-facing
    // triangle on each of the 3 x 3 tiles around it.
    virtual void Render();

public:
    // 0xA45610: CWeather base, the CWSnow vptr, the CClassLink<CWSnow> member constructor (0xA45570), both
    // drift directions 0.
    CWSnow();

    // 0xA45680: factory create entry of the runtime-class record: MemCacheAlloc(0x88) + ctor; NULL when the
    // allocation fails.
    static CWSnow* CreateObject();
    // 0xA45360: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CWSnow* pObject);

public:
    CClassLink<CWSnow>  m_snowLink;     // +0x74 entry in the CWSnow object list (statics 0xEC5B84..)
    BYTE               m_bDriftXPlus;  // +0x84 the x drift goes up (else down)
    BYTE               m_bDriftZPlus;  // +0x85 the z drift goes up (else down)
    BYTE               m_abyPadding86[2]; // +0x86

private:
    CWSnow(const CWSnow&);              // not defined; no copy reached in the original
    CWSnow& operator=(const CWSnow&);   // not defined
};

C_ASSERT(sizeof(CWSnow) == 0x88);
C_ASSERT(offsetof(CWSnow, m_snowLink)    == 0x74);
C_ASSERT(offsetof(CWSnow, m_bDriftXPlus) == 0x84);
C_ASSERT(offsetof(CWSnow, m_bDriftZPlus) == 0x85);

// 0x0110A5E4: the CWSnow runtime-class record (defined in CWSnow.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CWSnowRuntimeClass;
