#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "CIDPMover.h"

// CIDPHawk (RTTI .?AVCIDPHawk@@, primary vftable 0xDE5A74, 18 slots; secondary vftable 0xDE5A68 for the
// CAnimationCallback base): the hawk a skill effect entry with script flag 4 sends out (CIDecoSkill creates it
// by class name and hands it the entry's model through OnCreate). It sits on its caster's head, flies to the
// target the server names (HandleSkillActionPacket2 -> SetAttackTarget), plays its attack animation, shows the
// hit when the animation reports event 1, hovers at the target for up to five seconds and flies back.
// Runtime-class record 0x0110A92C ("CIDPHawk", registered at 0xD77260). sizeof 0x158 (the factory allocates
// 344 bytes).
//
// vftable (declaration order is slot order; slots 0-17 are CIObject's, no new slots):
//   0 GetClassMetadataAddress (0xA56AD0)   7 OnCreate (0xA56B00)    14 OnRegionShift (0xA57200)
//   1 GetClassMetadataValue   (0xA56FF0)   9 Update   (0xA57280)
//   2 ~CIDPHawk / scalar dtor (0xA57070)
// CAnimationCallback slot 0: OnAnimationEvent (0xA57090).
class CIDPHawk : public CIDPMover
{
public:
    // m_nFlightState.
    enum
    {
        FLIGHT_PERCHED  = 0,   // on the caster's head (the idle animation 0)
        FLIGHT_APPROACH = 1,   // flying to the target (animation 7)
        FLIGHT_ATTACK   = 2,   // the attack animation 2 runs (no movement)
        FLIGHT_HOVER    = 3,   // at the target (animation 0) until the attack time runs out
        FLIGHT_RETURN   = 4,   // flying back to the caster (animation 7)
    };
    // The animation events of the model the hawk handles.
    enum
    {
        ANIMATION_EVENT_HIT = 1,     // the attack lands: the hit is shown on the target
        ANIMATION_EVENT_END = 100,   // an animation ended (the attack animation: hover)
    };

    // 0xA56AD0 (slot 0): the CIDPHawk runtime-class record 0x0110A92C.
    virtual void* GetClassMetadataAddress();
    // 0xA56FF0 (slot 1): the record's +0x0C dword (0x0110A938, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA56AE0 (vptrs, then ~CIDPMover); scalar deleting thunk 0xA57070 (slot 2, frees via MemCacheFree
    // 0xB96130).
    virtual ~CIDPHawk();
    // 0xA56B00 (slot 7, index AttachAnimatedObject): pCreateParam is the hawk's model (an ICompoundObj): it
    // becomes m_pAnimation's model, reports its animation events to this object, and its yaw is the start
    // heading.
    virtual void OnCreate(void* pCreateParam);
    // 0xA57280 (slot 9, index UpdateFlight): advance the model, fly by the flight state (see FLIGHT_*), turn
    // towards m_fTargetYaw and place the model.
    virtual void Update();
    // 0xA57200 (slot 14, index TranslatePosition): the world origin moved by *pOffset: the world position
    // follows, the region place becomes the origin region at that position, and the model moves too.
    virtual void OnRegionShift(const D3DXVECTOR3* pOffset);

    // 0xA57090 (CAnimationCallback slot 0): ANIMATION_EVENT_HIT shows the hit (m_wDamage) on the target;
    // ANIMATION_EVENT_END of the attack animation (nParam2 its handle) starts FLIGHT_HOVER. Returns 0.
    virtual int OnAnimationEvent(int nEvent, INT_PTR nParam2, int nParam3);

public:
    // 0xA56A20: the CIDPMover base, the vptrs, an own empty model wrapper; no target, perched, heading 0.
    CIDPHawk();

    // 0xA57000: factory create entry of the runtime-class record: MemCacheAlloc(0x158) + ctor; NULL when the
    // allocation fails.
    static CIDPHawk* CreateObject();
    // 0xA56A00: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDPHawk* pObject);

    // 0xA56FC0 (index SetAttackTarget): attack dwTargetGID with the hit wDamage (bit 15: the target dies,
    // bits 0-14: the damage); five seconds of attack time; FLIGHT_APPROACH.
    void SetAttackTarget(DWORD dwTargetGID, WORD wDamage);

private:
    // 0xA56B50 (index SetHeading): the heading to turn to, wrapped into [0, 2*PI].
    void SetTargetYaw(float fYaw);
    // 0xA56EA0 (index SetFlightState): leave the current state (its animation command), then start the
    // animation of nState; the attack animation's handle is kept for OnAnimationEvent.
    void SetFlightState(int nState);

public:
    DWORD   m_dw138;              // +0x138 never touched
    DWORD   m_dwTargetGID;        // +0x13C the target of the attack (0: none)
    WORD    m_wDamage;            // +0x140 the hit: bit 15 the target dies, bits 0-14 the damage
    WORD    m_wPad142;            // +0x142
    int     m_nFlightState;       // +0x144 FLIGHT_*
    int     m_nAttackTimeLeft;    // +0x148 ms the hawk stays at the target (FLIGHT_HOVER)
    void*   m_pAttackAnimation;   // +0x14C the handle of the running attack animation (PlayDefaultAnimation)
    float   m_fTargetYaw;         // +0x150 the heading the hawk turns to
    float   m_fCurrentYaw;        // +0x154 the heading of the model

private:
    CIDPHawk(const CIDPHawk&);              // not defined; no copy reached in the original
    CIDPHawk& operator=(const CIDPHawk&);   // not defined
};

C_ASSERT(sizeof(CIDPHawk) == 0x158);
C_ASSERT(offsetof(CIDPHawk, m_dwTargetGID)      == 0x13C);
C_ASSERT(offsetof(CIDPHawk, m_wDamage)          == 0x140);
C_ASSERT(offsetof(CIDPHawk, m_nFlightState)     == 0x144);
C_ASSERT(offsetof(CIDPHawk, m_nAttackTimeLeft)  == 0x148);
C_ASSERT(offsetof(CIDPHawk, m_pAttackAnimation) == 0x14C);
C_ASSERT(offsetof(CIDPHawk, m_fTargetYaw)       == 0x150);
C_ASSERT(offsetof(CIDPHawk, m_fCurrentYaw)      == 0x154);

// 0x0110A92C: the CIDPHawk runtime-class record (defined in CIDPHawk.cpp).
extern SGWndRuntimeClass g_CIDPHawkRuntimeClass;

// The free heading helpers of this .obj (cdecl; names from the index).
// 0xA56BE0 (index ComputeHeadingFromDirection): the heading of the direction pDirection in [0, 2*PI): 0 along
// -Z, PI / 2 along +X (atan of |x / -z| placed in its quadrant); PI for (0, *, +z), 0 for (0, *, -z or 0).
float ComputeHeadingFromDirection(const D3DXVECTOR3* pDirection);
// 0xA56CD0 (index ApproachAngle): fCurrent turned towards fTarget by at most fStep (radians); both are
// wrapped into [0, 2*PI] first (a value beyond +-6*PI counts as 0), the result too.
float ApproachAngle(float fCurrent, float fTarget, float fStep);
