#pragma once

// CAniMixer.h: CAniMixer (vftable 0xE0DDA4, 1 slot: the scalar deleting destructor 0xC549B0; source
// objengine\AniMixer.cpp). The animation mixer of a CCompoundObj (CCompoundObj::m_pMixer, pooled in
// g_poolAniMixer): it owns every runtime animation created for the object (m_animations) and plays the
// ones started on its two animation-type lists: type 0 the cyclic animations, blended by weight and
// synchronised to one common cycle (m_dwCycleTime of m_dwCycleLength), type 1 the one-shot animations.
// Each frame Update advances them and ApplyAnimations poses the skeleton sockets from their keyframes.
// sizeof 0x44 (CMemPool<"S00004", CAniMixer, 1000, 1> at 0x11141B0).

#include <windows.h>
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LList / LString
#include "EngineCommon/MemPool.h"

class CCompoundObj;
class CPrimAnimation;
class CRTAnimation;
class CRTAniCyclic;
class CRTAniOneShot;
class CRTSkeleton;
struct SRTAnimationApplySink;

class CAniMixer
{
public:
    typedef LList<CRTAnimation*>::Type AnimationList;

    enum
    {
        ANITYPE_CYCLIC  = 0,   // m_aniTypeLists[0]: CRTAniCyclic
        ANITYPE_ONESHOT = 1,   // m_aniTypeLists[1]: CRTAniOneShot
        ANITYPE_NUM     = 2
    };

    // 0xC52990 (CCompoundObj, when the mixer is created): the owner, the cycle cleared. Returns 1.
    int BindCompoundObject(CCompoundObj* pOwner);
    // 0xC529D0 (CCompoundObj's queued command 2): sync pAnimation to the mixer cycle and fade it out
    // over dwBlendTime. 0 for no animation.
    int SyncToCycleAndFadeOut(CRTAniCyclic* pAnimation, DWORD dwBlendTime);
    // 0xC52A30 (CRTModDriver::RebuildAniSets): the list of an animation type (asserts the type).
    AnimationList* GetAniTypeList(UINT nAniType);
    // 0xC52A70 (CCompoundObj::SetNormalizedLod): with an event sink, ApplyAnimations poses the
    // skeleton only every (n+1)th frame at level nLevel (0..4) while frame skipping is on.
    void SetFrameSkipLevel(int nLevel);
    // 0xC53A90 (CCompoundObj, a new skeleton): bind every animation's tracks to the skeleton sockets.
    void BindAnimationTargets(CRTSkeleton* pSkeleton);
    // 0xC53AE0 (CCompoundObj, a resource leaves): take the animation of pAnimation off its type list,
    // release the first owned animation playing it.
    void RemoveAnimation(DWORD dwKey, CPrimAnimation* pAnimation);
    // 0xC53BF0 (CCompoundObj's queued command 5): stop the playing one-shot pAnimation: fade it out over
    // dwFadeOutTime, or take it off the list at once. FALSE when it is not playing.
    BOOL StopOneShot(CRTAnimation* pAnimation, DWORD dwFadeOutTime);
    // 0xC53C90 (CCompoundObj's queued command 3): stop (reset, take off, report to the sink) every
    // playing animation of the types in nTypeMask (bit 0 cyclic, bit 1 one-shot) bound to dwBindingKey
    // (0: all), and clear the cycle.
    void StopAnimations(int nTypeMask, DWORD_PTR dwBindingKey);
    // 0xC53DC0: whether pAnimation is on the list of nAniType.
    BOOL IsPlaying(int nAniType, CRTAnimation* pAnimation);
    // 0xC53E20: an empty per-animation pass (it calls an empty function for each one).
    void UpdateAnimationLayers(int nArg1, int nArg2);
    // 0xC53E80 (CCompoundObj::Update): advance every playing animation by dwElapsed, drop the finished
    // ones, advance the common cycle from the cyclic ones' weights and rates and play it on them.
    // Returns the summed curve samples (the movement of the frame).
    float Update(DWORD dwElapsed);
    // 0xC54200 (CCompoundObj::Update / CObjRendererVS): pose the skeleton: reset the socket blends,
    // blend in every playing animation's keyframe at its position, flush, update the owner's node
    // rotations and evaluate the branches (bOnlyDirty: the dirty sockets only).
    void ApplyAnimations(DWORD dwElapsed, int bOnlyDirty);
    // 0xC54630: release every owned animation and empty the lists; no owner.
    void Clear();

    // 0xC549F0
    CAniMixer();
    // 0xC54860 (scalar deleting destructor 0xC549B0, slot 0): Clear, then the lists.
    virtual ~CAniMixer();

    // 0xC550D0 (CCompoundObj::SetGeometryAnimation): a new animation playing pAnimation (cyclic when
    // the animation loops) for the geometry dwKey, bound to pSkeleton's sockets when given. NULL when
    // the animation cannot be loaded or initialised.
    CRTAnimation* CreatePrimitiveAnimation(DWORD dwKey, CPrimAnimation* pAnimation, CRTSkeleton* pSkeleton);
    // 0xC551A0 (CCompoundObj::FindOrCreateAnimation): a new animation of the type dwAniType of the
    // animation group strGroup of the geometry dwKey's resource, with that geometry's modifier set of
    // the group (else of "default"). NULL when there is none or it cannot be loaded (asserts).
    CRTAnimation* CreateAnimation(DWORD dwKey, const LString& strGroup, DWORD dwAniType, CRTSkeleton* pSkeleton);
    // 0xC55360 (CCompoundObj's queued commands 0 / 7): play the cyclic pAnimation at fRate, blending
    // its weight to fTargetWeight over dwBlendTime (a zero weight on a playing one just takes it off).
    // NULL (after an assert) for a non-cyclic animation.
    CRTAnimation* PlayCyclic(CRTAniCyclic* pAnimation, float fTargetWeight, DWORD dwBlendTime, float fRate);
    // 0xC554E0 (CCompoundObj's queued command 1): (re)start the one-shot pAnimation with these fades.
    // NULL (after an assert) for a non-one-shot animation.
    CRTAnimation* PlayOneShot(CRTAniOneShot* pAnimation, DWORD dwFadeInTime, DWORD dwFadeOutTime);

private:
    // 0xC53A60: an owned animation back to the pool of its kind.
    static void ReleaseAnimation(CRTAnimation* pAnimation);

public:
    // vptr occupies +0x00.
    CCompoundObj*          m_pOwner;                       // +0x04
    DWORD                  m_dwCycleLength;                // +0x08  the weighted length of the cyclic animations
    DWORD                  m_dwCycleTime;                  // +0x0C  the position in that cycle
    DWORD                  m_dw10;                         // +0x10  not touched
    SRTAnimationApplySink* m_pEventSink;                   // +0x14  receives the animation events (and 100 on a stop)
    AnimationList          m_animations;                   // +0x18  every animation created (owned)
    AnimationList          m_aniTypeLists[ANITYPE_NUM];    // +0x24  the playing animations per type
    int                    m_nFrameSkip;                   // +0x3C  frames skipped since the last pose
    int                    m_nFrameSkipLimit;              // +0x40  frames to skip between poses
};

C_ASSERT(sizeof(CAniMixer) == 0x44);
C_ASSERT(offsetof(CAniMixer, m_pOwner)          == 0x04);
C_ASSERT(offsetof(CAniMixer, m_pEventSink)      == 0x14);
C_ASSERT(offsetof(CAniMixer, m_animations)      == 0x18);
C_ASSERT(offsetof(CAniMixer, m_aniTypeLists)    == 0x24);
C_ASSERT(offsetof(CAniMixer, m_nFrameSkip)      == 0x3C);
C_ASSERT(offsetof(CAniMixer, m_nFrameSkipLimit) == 0x40);

// 0x11141B0 ("S00004", static initialiser 0xD79D80): the mixers of the compound objects.
extern CMemPool<0x5330303030340000ui64, CAniMixer, 1000, 1> g_poolAniMixer;
