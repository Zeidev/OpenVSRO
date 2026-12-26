#pragma once

#include "CWeather.h"

// CWSnow2 (RTTI .?AVCWSnow2@@, vftable 0xDE547C, 15 slots; runtime-class record 0x0110A6D4, registered under CWeather's
// record): a snowflake of the weather manager snow (the 1-in-4 kind; a copy of CWSnow with its own statics, a slower fall). sizeof 0x88: a CWeather with the CClassLink<CWSnow2> list entry (own list, statics
// 0xEC5BE0..) and the two drift directions (each flips at random).
//
// vftable (declaration order is slot order; slots 0-14 are CWeather's):
//   0 GetClassMetadataAddress 0xA45E00 (override)    9 Update  0xA45C30 (override)
//   1 GetClassMetadataValue   0xA45E10 (override)   10 Render  0xA45ED0 (override)
//   2 ~CWSnow2 / scalar dtor    0xA45EB0 (override)
//   7 OnCreate                0xA45B40 (override, empty)
class CWSnow2 : public CWeather
{
public:
    // 0xA45E00 (slot 0): the CWSnow2 runtime-class record 0x0110A6D4.
    virtual void* GetClassMetadataAddress();
    // 0xA45E10 (slot 1): the record's +0x0C dword, its base-class link.
    virtual INT_PTR GetClassMetadataValue();
    // 0xA45E20; scalar deleting thunk 0xA45EB0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CWSnow2();

    // 0xA45B40 (slot 7, `retn 4`, empty): the flake needs no creation parameter.
    virtual void OnCreate(void* pCreateParam);
    // 0xA45C30 (slot 9): the flake falls 10.0 per second; below the player by 500 it is removed; every 4th
    // frame it is wrapped back to within 100 of the camera focus in x and z (by 200).
    virtual void Update();
    // 0xA45ED0 (slot 10): when the flake is in view, let it drift in x / z, then draw it as a camera-facing
    // triangle on each of the 3 x 3 tiles around it.
    virtual void Render();

public:
    // 0xA45DD0: CWeather base, the CWSnow2 vptr, the CClassLink<CWSnow2> member constructor (0xA45D30), both
    // drift directions 0.
    CWSnow2();

    // 0xA45E40: factory create entry of the runtime-class record: MemCacheAlloc(0x88) + ctor; NULL when the
    // allocation fails.
    static CWSnow2* CreateObject();
    // 0xA45B20: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CWSnow2* pObject);

public:
    CClassLink<CWSnow2>  m_snowLink;     // +0x74 entry in the CWSnow2 object list (statics 0xEC5BE0..)
    BYTE               m_bDriftXPlus;  // +0x84 the x drift goes up (else down)
    BYTE               m_bDriftZPlus;  // +0x85 the z drift goes up (else down)
    BYTE               m_abyPadding86[2]; // +0x86

private:
    CWSnow2(const CWSnow2&);              // not defined; no copy reached in the original
    CWSnow2& operator=(const CWSnow2&);   // not defined
};

C_ASSERT(sizeof(CWSnow2) == 0x88);
C_ASSERT(offsetof(CWSnow2, m_snowLink)    == 0x74);
C_ASSERT(offsetof(CWSnow2, m_bDriftXPlus) == 0x84);
C_ASSERT(offsetof(CWSnow2, m_bDriftZPlus) == 0x85);

// 0x0110A6D4: the CWSnow2 runtime-class record (defined in CWSnow2.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CWSnow2RuntimeClass;
