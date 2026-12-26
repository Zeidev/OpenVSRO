#pragma once

#include <windows.h>
#include <stddef.h>               // offsetof
#include <d3dx9math.h>            // D3DXVECTOR3
#include "BSLib/PoolStl.h"        // LVector, LString
#include "BSNet/CClassLink.h"     // CClassLink<T>
#include "NavMesh_new/RegionID.h" // NavPlace
#include "CIDecoStopObj.h"
#include "SSkillResult.h"

class CICharactor;
class CIEntity;
struct SSkillEffectDef;
struct stAbsorptionParticle;

// CIDecoMoveObj (RTTI .?AVCIDecoMoveObj@@, primary vftable 0xDE5734, 18 slots; secondary vftable 0xDE5720 for
// the CAnimationCallback base): a skill projectile: the effect / model of a skill effect entry flying from its
// owner (or a position) to a target position, along an arc (move types 2 / 3) or a homing trajectory (5), and
// for skills with several victims (type 10) from victim to victim. Arriving it spawns the impact effect
// (pFile74), plays the end sound, shakes the camera and shows the hits (CIDecoDamageEffect on every victim).
// Every object is also in the CClassLink<CIDecoMoveObj> list. sizeof 0x1C0 (the factory allocates 448 bytes).
//
// vftable (declaration order is slot order; slots 0-17 are CIObject's, no new slots; Render, OnTransformChanged
// and the callback's OnAnimationEvent are CIDecoStopObj's):
//   0 GetClassMetadataAddress (0xA4B1B0)   2 ~CIDecoMoveObj / scalar dtor (0xA4B3D0)   9 Update (0xA4D1A0)
//   1 GetClassMetadataValue   (0xA4B1C0)
class CIDecoMoveObj : public CIDecoStopObj
{
public:
    // The per-frame movement step chosen by Initialize.
    typedef void (CIDecoMoveObj::*MoveFunc)();

    // 0xA4B1B0 (slot 0): the CIDecoMoveObj runtime-class record 0x0110A7B0.
    virtual void* GetClassMetadataAddress();
    // 0xA4B1C0 (slot 1): the record's +0x0C dword (0x0110A7BC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA4B0D0 (vptrs, the homing particle back to its pool, then the members and ~CIDecoStopObj); scalar
    // deleting thunk 0xA4B3D0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIDecoMoveObj();
    // 0xA4D1A0 (slot 9): the delayed start sound, the effect's fade, the movement step (m_pfnMove) and, for a
    // spiral entry, a new trail effect every fColumn30 of flight.
    virtual void Update();

public:
    // 0xA4C290: the CIDecoStopObj base, the vptrs, the list link, everything else 0.
    CIDecoMoveObj();

    // 0xA4CC00: factory create entry of the runtime-class record: MemCacheAlloc(0x1C0) + ctor; NULL when the
    // allocation fails.
    static CIDecoMoveObj* CreateObject();
    // 0xA49CC0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDecoMoveObj* pObject);

    // 0xA4CC70: start the projectile of pPhase: from pOwner's target column A node (or wRegionId / *pvPosition
    // without owner) to wTargetRegionId / *pvTargetPosition, with a copy of *pEffect (or the entry's own effect
    // loaded for pOwner), turned by fYaw. Spiral entries (bColumn24) start at the fAngle28 / fColumn2C point
    // around the position; move type 5 flies a homing trajectory; type 3 picks the arc angle.
    void Initialize(CICharactor* pOwner, const SSkillEffectPhase* pPhase, const SActiveEffect* pEffect,
                    WORD wRegionId, const D3DXVECTOR3* pvPosition, WORD wTargetRegionId,
                    const D3DXVECTOR3* pvTargetPosition, float fYaw);
    // 0xA4D430: the attacker and the main target, the hits (taken over from *pHits) and the attacker's hit
    // effect (FindHighestDetectionEffect: its afterimage file).
    void SetParticipants(CICharactor* pAttacker, CIEntity* pTarget, LVector<SSkillResult>::Type* pHits);
    // 0xA4D370: take over the hits of *pHits (swapped in; pHits gets the old ones): every hit not shown yet,
    // with the victim's current position (a victim that is gone counts as shown).
    void SetHitTargets(LVector<SSkillResult>::Type* pHits);

private:
    // 0xA49CF0: advance the model and the effect; FALSE once the effect reports the end.
    BOOL UpdateEffects();
    // 0xA49D50: the arc offset (m_vOffset) of the current height and angle, turned by the yaw.
    void UpdateArcOffset();
    // 0xA4BCF0 (move type 5): fly the homing particle to the target; remove the object when it arrives.
    void UpdateParticleMovement();
    // 0xA4BDD0: show the hit *pHit: a CIDecoDamageEffect on the victim (at the projectile for the main target
    // or a multi-target skill, else at the victim), then release its reference.
    void ApplyHitEffects(SSkillResult* pHit);
    // 0xA4BF00: the arrival: the end sound at the attacker, the camera shake of the entry, every hit not
    // shown yet.
    void HandleImpact();
    // 0xA4C380: fly to the target (arc / straight), then the impact and the fade out; type 11 shows each hit
    // once the projectile passed its victim.
    void UpdateSingleTargetMovement();
    // 0xA4C8F0 (type 10): fly from victim to victim, showing each hit on arrival.
    void UpdateMultipleTargetMovement();

    // The CIObject region place (+0x74: m_dwUnknown74, m_dwUnknown78, m_wRegionId, m_vLocalPos) as the NavPlace
    // the original passes to the movement helpers.
    NavPlace* GetPlace() { return reinterpret_cast<NavPlace*>(&m_dwUnknown74); }

public:
    CClassLink<CIDecoMoveObj>     m_link;               // +0x134 entry in the CIDecoMoveObj object list
    DWORD                         m_dw144;              // +0x144 never touched
    MoveFunc                      m_pfnMove;            // +0x148 the movement step (a pointer to member, 8 bytes)
    NavPlace                      m_target;             // +0x150 where the projectile flies to
    DWORD                         m_dw168;              // +0x168 never touched
    stAbsorptionParticle*         m_pParticle;          // +0x16C move type 5: the homing particle (pool S10002)
    DWORD                         m_dwAttackerId;       // +0x170 entity id of the owner / attacker
    DWORD                         m_dwMainTargetId;     // +0x174 entity id of the main target
    float                         m_fTotalDistance;     // +0x178 XZ distance of the flight
    float                         m_fTravelled;         // +0x17C distance flown (reset by each spiral trail)
    LVector<SSkillResult>::Type   m_vecHits;            // +0x180 the hits to show
    DWORD                         m_bHasHits;           // +0x190 SetHitTargets ran
    const LString*                m_pHitEffectFile;     // +0x194 the attacker's hit effect (NULL: none)
    int                           m_nHitEffectId;       // +0x198 its effect id (the damage sound parameter)
    SSkillResult*                 m_pPendingHit;        // +0x19C type 10: the hit shown on the next arrival
    float                         m_fArcHeight;         // +0x1A0 the current arc height
    float                         m_fArcAngle;          // +0x1A4 type 3: the arc's tilt (radians; 0: no turn)
    float                         m_fArcSin;            // +0x1A8 sin(m_fArcAngle)
    float                         m_fArcCos;            // +0x1AC cos(m_fArcAngle)
    float                         m_fStartYaw;          // +0x1B0 Initialize fYaw
    float                         m_fStartYawSin;       // +0x1B4
    float                         m_fStartYawCos;       // +0x1B8
    const SSkillEffectDef*        m_pSkillDef;          // +0x1BC the skill effect definition (bColumnFA: the
                                                        //        victim's own hit effect); NULL: shown

private:
    CIDecoMoveObj(const CIDecoMoveObj&);              // not defined; no copy reached in the original
    CIDecoMoveObj& operator=(const CIDecoMoveObj&);   // not defined
};

C_ASSERT(sizeof(CClassLink<CIDecoMoveObj>) == 0x10);
C_ASSERT(sizeof(CIDecoMoveObj::MoveFunc) == 8);
C_ASSERT(sizeof(CIDecoMoveObj) == 0x1C0);
C_ASSERT(offsetof(CIDecoMoveObj, m_link)           == 0x134);
C_ASSERT(offsetof(CIDecoMoveObj, m_pfnMove)        == 0x148);
C_ASSERT(offsetof(CIDecoMoveObj, m_target)         == 0x150);
C_ASSERT(offsetof(CIDecoMoveObj, m_pParticle)      == 0x16C);
C_ASSERT(offsetof(CIDecoMoveObj, m_dwAttackerId)   == 0x170);
C_ASSERT(offsetof(CIDecoMoveObj, m_fTotalDistance) == 0x178);
C_ASSERT(offsetof(CIDecoMoveObj, m_vecHits)        == 0x180);
C_ASSERT(offsetof(CIDecoMoveObj, m_bHasHits)       == 0x190);
C_ASSERT(offsetof(CIDecoMoveObj, m_pHitEffectFile) == 0x194);
C_ASSERT(offsetof(CIDecoMoveObj, m_pPendingHit)    == 0x19C);
C_ASSERT(offsetof(CIDecoMoveObj, m_fArcHeight)     == 0x1A0);
C_ASSERT(offsetof(CIDecoMoveObj, m_fArcAngle)      == 0x1A4);
C_ASSERT(offsetof(CIDecoMoveObj, m_fStartYaw)      == 0x1B0);
C_ASSERT(offsetof(CIDecoMoveObj, m_pSkillDef)      == 0x1BC);
// GetPlace: the CIObject fields form a NavPlace.
C_ASSERT(offsetof(CIObject, m_wRegionId) - offsetof(CIObject, m_dwUnknown74) == offsetof(NavPlace, wRegionID));
C_ASSERT(offsetof(CIObject, m_vLocalPos) - offsetof(CIObject, m_dwUnknown74) == offsetof(NavPlace, pos));

// 0x0110A7B0: the CIDecoMoveObj runtime-class record (defined in CIDecoMoveObj.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIDecoMoveObjRuntimeClass;
