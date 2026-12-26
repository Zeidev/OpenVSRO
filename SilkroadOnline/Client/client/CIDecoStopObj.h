#pragma once

#include <windows.h>
#include <stddef.h>          // offsetof
#include <d3dx9math.h>       // D3DXVECTOR3
#include "BSLib/PoolStl.h"   // LString
#include "CIObject.h"
#include "CCObjAnimation.h"
#include "SActiveEffect.h"

class CICharactor;
struct SSkillEffectPhase;

// CIDecoStopObj (RTTI .?AVCIDecoStopObj@@, primary vftable 0xDE5974, 18 slots; secondary vftable 0xDE5964 for
// the CAnimationCallback base): a placed effect object: one engine effect (an .efp effect or a .bsr model, or
// the owner's weapon model) at a region position, turned by its yaw around one axis, with a delayed start sound
// and an end sound. It removes itself when its effect ends (FinishEffect) or its model reports the animation
// event 100. Created through the entity manager (runtime class 0x0110A8A8) by the script command S_EffectCreate
// (InitializeEffectAtPosition) and the skill decorations (InitializeSkillEffect). Base of CIDecoMoveObj and
// CIDPMover. sizeof 0x134 (the factory allocates 308 bytes).
//
// vftable (declaration order is slot order; slots 0-17 are CIObject's, no new slots):
//   0 GetClassMetadataAddress (0xA553E0)    9 Update (0xA55C10)             15 OnTransformChanged (0xA55500)
//   1 GetClassMetadataValue   (0xA554D0)   10 Render (0xA553F0)
//   2 ~CIDecoStopObj / scalar dtor (0xA554E0)
// CAnimationCallback slot 1: OnAnimationEvent (0xA55BD0).
class CIDecoStopObj : public CIObject
{
public:
    // The axis m_byRotationAxis turns the effect around (by the yaw).
    enum
    {
        ROTATION_AXIS_X = 0,
        ROTATION_AXIS_Y = 1,   // the constructor's default
        ROTATION_AXIS_Z = 2,
    };
    // The animation event of the model that removes the object.
    enum { ANIMATION_EVENT_END = 100 };

    // 0xA553E0 (slot 0): the CIDecoStopObj runtime-class record 0x0110A8A8.
    virtual void* GetClassMetadataAddress();
    // 0xA554D0 (slot 1): the record's +0x0C dword (0x0110A8B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // 0xA55340 (vptrs, the model and the effect released, the child effects cleared, then ~CIObject); scalar
    // deleting thunk 0xA554E0 (slot 2, frees via MemCacheFree 0xB96130).
    virtual ~CIDecoStopObj();
    // 0xA55C10 (slot 9): count the start sound down (and play it), advance the model, and advance the effect:
    // FinishEffect once it reports the end.
    virtual void Update();
    // 0xA553F0 (slot 10): CIObject::Render, then queue the model (unless m_bStopped), draw the effect and its
    // children.
    virtual void Render();
    // 0xA55500 (slot 15): POSITION: move the world position by m_vOffset and place the model and the effect
    // there; ANGLE: turn the model by the yaw and place the effect with the yaw around m_byRotationAxis.
    virtual void OnTransformChanged(int nKind, INT_PTR nParam);

    // 0xA55BD0 (CAnimationCallback slot 1): the animation event ANIMATION_EVENT_END removes the object.
    // Returns 0.
    virtual int OnAnimationEvent(int nEvent, INT_PTR nParam2, int nParam3);

public:
    // 0xA556B0: the CIObject base, the vptrs, axis Y, the start sound pending without delay, an opaque effect
    // slot without effect, model, children or entry; offset 0.
    CIDecoStopObj();

    // 0xA55780: factory create entry of the runtime-class record: MemCacheAlloc(0x134) + ctor; NULL when the
    // allocation fails.
    static CIDecoStopObj* CreateObject();
    // 0xA55320: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIDecoStopObj* pObject);

    // 0xA55450: start the effect file *pstrEffect (opaque) at *pvPosition of region wRegionId, turned by fYaw.
    void InitializeEffectAtPosition(const LString* pstrEffect, WORD wRegionId, const D3DXVECTOR3* pvPosition,
                                    float fYaw);
    // 0xA557F0: load the resource of the skill effect entry pPhase (when pOwner's effects are shown): 1 a .bsr
    // model (its default animation 0 started; a missing file is reported to a GM), 2 an .efp effect, 5 the
    // weapon model of pOwner. The effect / model takes pOwner's scale (times fScript94 with SCRIPT_0x2000).
    void LoadEffect(const SSkillEffectPhase* pPhase, CICharactor* pOwner);
    // 0xA55AC0: the skill effect of pPhase (without owner) at *pvPosition of region wRegionId, turned by fYaw;
    // a model calls back this object and starts its default animation 2.
    void InitializeSkillEffect(const SSkillEffectPhase* pPhase, WORD wRegionId, const D3DXVECTOR3* pvPosition,
                               float fYaw);
    // 0xA55B70: play the entry's end sound (pSound9C) at the world position and remove the object.
    void FinishEffect();

public:
    BYTE                     m_byRotationAxis;   // +0xDC ROTATION_AXIS_* (another value: no rotation)
    BYTE                     m_bSoundPending;    // +0xDD the entry's start sound (pSound98) is still to play
    BYTE                     m_abyPadDE[2];      // +0xDE
    int                      m_nSoundDelay;      // +0xE0 ms until the start sound
    SActiveEffect            m_effect;           // +0xE4 the effect (pEffect) or model (pModel)
    D3DXVECTOR3              m_vOffset;          // +0x120 added to the world position of the effect
    DWORD                    m_bStopped;       // +0x12C nonzero: stopped (CIDecoMoveObj: arrived); the model is not queued for rendering
    const SSkillEffectPhase* m_pPhase;           // +0x130 the skill effect entry (InitializeSkillEffect; NULL)

private:
    CIDecoStopObj(const CIDecoStopObj&);              // not defined; no copy reached in the original
    CIDecoStopObj& operator=(const CIDecoStopObj&);   // not defined
};

C_ASSERT(sizeof(CIDecoStopObj) == 0x134);
C_ASSERT(offsetof(CIDecoStopObj, m_byRotationAxis) == 0xDC);
C_ASSERT(offsetof(CIDecoStopObj, m_bSoundPending)  == 0xDD);
C_ASSERT(offsetof(CIDecoStopObj, m_nSoundDelay)    == 0xE0);
C_ASSERT(offsetof(CIDecoStopObj, m_effect)         == 0xE4);
C_ASSERT(offsetof(CIDecoStopObj, m_vOffset)        == 0x120);
C_ASSERT(offsetof(CIDecoStopObj, m_bStopped)     == 0x12C);
C_ASSERT(offsetof(CIDecoStopObj, m_pPhase)         == 0x130);

// 0x0110A8A8: the CIDecoStopObj runtime-class record (defined in CIDecoStopObj.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIDecoStopObjRuntimeClass;

// 0x0110A7D8: the animation player the decorations borrow to start the default animation of a loose model:
// its m_pAnim (0x0110A7DC) is set to the model for the one call and cleared again.
extern CCObjAnimation g_DecoAnimationPlayer;
