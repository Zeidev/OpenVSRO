#pragma once

#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LSet
#include "EngineCommon/EngineMath.h"   // Matrix44
#include "CCompoundObj.h"         // SCompoundBounds
#include "CIRuntimeStruct.h"

class CMsgStreamBuffer;

// CIEventRuntimeObj (RTTI .?AVCIEventRuntimeObj@@): the visible structure of an event zone (the model
// the zone's code name names), spawned by the server (type id 4 / 2). Base CIRuntimeStruct @0. The
// spawn data names the event zone and, while the structure is entered, the zone is listed in
// g_setActiveEventZones. sizeof 0x2E8 (the factory CreateObject 0x535640 allocates 744 bytes).
// Runtime-class record 0xEE77D8, class id 0xEE77E4.
//
// Primary vftable 0xD871DC (34 slots, CIGIDObject's layout); CAnimationCallback table 0xD871CC (only
// the destructor thunk). Overrides slots 0-2, 19 Despawn and 25 ReadSpawnData.
class CIEventRuntimeObj : public CIRuntimeStruct
{
public:
    // Values of the mode byte (CIRuntimeStruct::m_byUnknown261, the second byte of the spawn block).
    enum
    {
        MODE_APPEAR = 0,   // the zone is active: model, fade-in, the zone is entered into the set
        MODE_HIDE   = 1,   // the zone is inactive: the zone is removed from the set, the model hidden
    };

    // 0x535530 (slot 0): the runtime-class record 0x00EE77D8. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x535550 (slot 1): the class id dword 0x00EE77E4.
    virtual INT_PTR GetClassMetadataValue();
    // 0x5354F0; scalar deleting dtor 0x535560 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIEventRuntimeObj();
    // 0x5356F0 (slot 19, index OnLeave): CIGIDObject::Despawn, then the zone is removed from
    // g_setActiveEventZones.
    virtual void Despawn(int bImmediate);
    // 0x535980 (slot 25, index OnEnter): the base spawn data, the zone id (4 bytes) and one more byte,
    // then UpdateVisualState.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);

public:
    // 0x535580: CIRuntimeStruct base, both vptrs, empty bounds (+/-1e38), identity matrix, no zone.
    CIEventRuntimeObj();

    // 0x535640: factory create entry: MemCacheAlloc(0x2E8) + ctor; NULL when the allocation fails.
    static CIEventRuntimeObj* CreateObject();
    // 0x5354D0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIEventRuntimeObj* pObject);

    // 0x535750: show or hide the structure by the mode byte. MODE_APPEAR: enter the zone into the set,
    // load the model of the zone's character record, fade it in and place it at the spawn position.
    // MODE_HIDE: remove the zone from the set and hide the model.
    void UpdateVisualState();
    // 0x5359C0 (CNetProcessThird::OnEventObjectState): the mode byte byMode (MODE_*), then
    // UpdateVisualState.
    void SetVisualState(BYTE byMode);

public:
    DWORD           m_dwZoneId;         // +0x280 the event zone (CGlobalDataManager::FindEventZone key)
    BYTE            m_byUnknown284;     // +0x284 the byte read after the zone id (0 after construction)
    BYTE            m_abPad285[3];      // +0x285
    SCompoundBounds m_bounds;           // +0x288 +/-1e38 (never narrowed in the class)
    BYTE            m_abUnknown2A0[8];  // +0x2A0 not touched
    Matrix44        m_matTransform;     // +0x2A8 identity (never used after the reset)

private:
    CIEventRuntimeObj(const CIEventRuntimeObj&);              // not defined
    CIEventRuntimeObj& operator=(const CIEventRuntimeObj&);   // not defined
};

C_ASSERT(sizeof(CIEventRuntimeObj) == 0x2E8);
C_ASSERT(offsetof(CIEventRuntimeObj, m_dwZoneId)     == 0x280);
C_ASSERT(offsetof(CIEventRuntimeObj, m_byUnknown284) == 0x284);
C_ASSERT(offsetof(CIEventRuntimeObj, m_bounds)       == 0x288);
C_ASSERT(offsetof(CIEventRuntimeObj, m_abUnknown2A0) == 0x2A0);
C_ASSERT(offsetof(CIEventRuntimeObj, m_matTransform) == 0x2A8);

// 0x00EE77D8: the CIEventRuntimeObj runtime-class record (defined in CIEventRuntimeObj.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIEventRuntimeObjRuntimeClass;

// 0x00EE77CC: the event zones entered (MODE_APPEAR adds, MODE_HIDE / Despawn remove); read by
// OnEventZoneObject.
extern LSet<DWORD>::Type g_setActiveEventZones;
