#pragma once

#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "CIGIDObject.h"

class CMsgStreamBuffer;
class CSkillData;
struct SSkillEffectDef;
struct IEasyFxEffect;

// CISkillObj (RTTI .?AVCISkillObj@@): a server-spawned skill object on the ground (a trap, an area
// effect): a looping effect or a model of the skill row's visual, hidden from players whose detection
// levels do not see through the skill's stealth levels. Base CIGIDObject @0 (ctor 0x9DF840 calls
// 0x9C2340, dtor 0x9DF880 ends in 0x9C2460). sizeof 0x268: the factory CreateObject (0x9DFA70)
// allocates 616 bytes.
//
// Primary vftable 0xDE3084 (34 slots), CAnimationCallback table 0xDE3078 (not overridden). Overrides
// slots 0-2, 5 OnTimer, 9 Update, 10 Render, 14 OnRegionShift, 15 OnTransformChanged, 19 Despawn,
// 25 ReadSpawnData and 26 ReadSpawnType. Runtime-class record 0xEF1C08 (its registration names
// CIGIDObject's record 0xEEF62C as the base), class id 0xEF1C14.
class CISkillObj : public CIGIDObject
{
public:
    // Timer id of the detection check (armed by ReadSpawnData for a stealthy skill).
    enum
    {
        TIMER_DETECTION = 1,
    };

    // 0x9DF870 (slot 0): the runtime-class record 0x00EF1C08. No object access.
    virtual void* GetClassMetadataAddress();
    // 0x9DFA60 (slot 1): the class id dword 0x00EF1C14. No object access.
    virtual INT_PTR GetClassMetadataValue();
    // 0x9DF880; scalar deleting dtor 0x9DFAE0 (slot 2, frees via MemCacheFree 0xB96130). Releases
    // the effect.
    virtual ~CISkillObj();

    // 0x9DFDB0 (slot 5): TIMER_DETECTION: the object becomes visible for good once the local player
    // lists it among its detected skill effects.
    virtual void OnTimer(DWORD dwTimerId);
    // 0x9DFE90 (slot 9): advance the effect (a finished one removes the object) and the model.
    virtual void Update();
    // 0x9DF920 (slot 10): unless hidden by stealth, draw the effect and hand the model to the renderer.
    virtual void Render();
    // 0x9DF900 (slot 14): move the effect by the region-change offset.
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset);
    // 0x9DFB00 (slot 15): on TRANSFORM_POSITION place the effect 10 units above the world position.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);
    // 0x9DFF00 (slot 19): unregister; a looping effect is told to stop looping (it ends by itself and
    // Update removes the object), else the entity manager removes the object.
    virtual void Despawn(int bImmediate);
    // 0x9DFB70 (slot 25): skill id, spawn position, the visual of the skill row, the place on the
    // navigation mesh; a stealthy skill arms TIMER_DETECTION every second.
    virtual void ReadSpawnData(CMsgStreamBuffer* pMsg);
    // 0x9DFB50 (slot 26): read the 1-byte spawn type (CIGIDObject::ReadSpawnType's body, duplicated).
    virtual void ReadSpawnType(CMsgStreamBuffer* pMsg);

public:
    // 0x9DF840: CIGIDObject base, yaw 0, no effect, not detected.
    CISkillObj();

    // 0x9DFA70: factory create entry: MemCacheAlloc(0x268) + ctor; NULL when the allocation fails.
    static CISkillObj* CreateObject();
    // 0x9DF820 (no function in the IDA DB, bytes identical to CIItem's 0x9E1370): factory destroy
    // entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CISkillObj* pObject);

public:
    DWORD                   m_bDetected;    // +0x254 the local player sees through the stealth (OnTimer)
    DWORD                   m_dwSkillId;    // +0x258 spawn data
    CSkillData*             m_pSkillData;   // +0x25C the skill record (stealth levels)
    const SSkillEffectDef*  m_pSkillRow;    // +0x260 the skill effect definition (the visual)
    IEasyFxEffect*    m_pEffect;      // +0x264 the running effect (VISUAL_EFFECT), else NULL

private:
    CISkillObj(const CISkillObj&);              // not defined
    CISkillObj& operator=(const CISkillObj&);   // not defined
};

C_ASSERT(offsetof(CISkillObj, m_bDetected)  == 0x254);
C_ASSERT(offsetof(CISkillObj, m_dwSkillId)  == 0x258);
C_ASSERT(offsetof(CISkillObj, m_pSkillData) == 0x25C);
C_ASSERT(offsetof(CISkillObj, m_pSkillRow)  == 0x260);
C_ASSERT(offsetof(CISkillObj, m_pEffect)    == 0x264);
C_ASSERT(sizeof(CISkillObj) == 0x268);

// 0x00EF1C08: the CISkillObj runtime-class record (defined in CISkillObj.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CISkillObjRuntimeClass;
