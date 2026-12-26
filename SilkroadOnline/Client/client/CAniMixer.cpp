#include "client/CAniMixer.h"
#include <intrin.h>                    // __debugbreak
#include <new>                         // placement new (CMemPool::New)
#include "BSLib/BSDebug.h"             // BSAssertDialog (0x49E490)
#include "client/CCompoundObj.h"       // the owner: its skeleton, geometries, node rotations, name
#include "client/CGlobalObj.h"         // g_GlobalObj: the frame-skip switch (+0x1E4)
#include "client/CPrimAnimation.h"     // the played animations: keyframe sampling
#include "client/CRTAniCyclic.h"
#include "client/CRTAniOneShot.h"
#include "client/CRTGeometry.h"        // the geometry's resource and modifier sets
#include "client/CResObject.h"         // FindAnimGroup
#include "client/CRTModSet.h"          // an animation's modifier set (RefreshModifiers)
#include "client/CRTSkeleton.h"
#include "client/CRTSocket.h"          // the posed sockets (BlendTransform, m_flags)
#include "client/PrimAniGroup.h"
#include "client/SAnimSampleCursor.h"
#include "client/STransform7.h"

// The mixer pool (0xD79D80) and the two runtime-animation pools (0xD7A700 / 0xD7A750; destroyed at exit
// by 0xD7E940 / 0xD7EA80 / 0xD7EA90).
CMemPool<0x5330303030340000ui64, CAniMixer,     1000, 1> g_poolAniMixer;        // 0x11141B0 "S00004"
CMemPool<0x5330303030300000ui64, CRTAniCyclic,  1000, 1> g_poolRTAniCyclic;     // 0x1114570 "S00000"
CMemPool<0x5330303030310000ui64, CRTAniOneShot, 1000, 1> g_poolRTAniOneShot;    // 0x11145C8 "S00001"

static const char s_szAniMixerFile[] =
    "D:\\Project\\SilkroadOnline\\TOOLS & PLUGINS\\SimpleViewer\\objengine\\AniMixer.cpp";

// 0xEDA308: the frames skipped between two poses per level of detail (CCompoundObj::m_lodIndex 0..4).
static const int s_anFrameSkipByLevel[] = { 0, 0, 0, 1, 1 };

// The event a stopped animation is reported with (m_pEventSink slot 0).
static const DWORD ANIMATION_EVENT_STOPPED = 100;

namespace
{
    // A new runtime animation for pAnimation: cyclic when the animation loops (its third .ban header
    // value), else one-shot.
    CRTAnimation* NewAnimationFor(const CPrimAnimation* pAnimation)
    {
        if (pAnimation->m_animation.m_dwHeader28)
            return g_poolRTAniCyclic.New();    // 0xC530F0
        return g_poolRTAniOneShot.New();       // 0xC53160
    }

    void ReportStopped(SRTAnimationApplySink* pSink, CRTAnimation* pAnimation)
    {
        if (pSink)
            pSink->vptr->Apply(pSink, ANIMATION_EVENT_STOPPED, pAnimation, NULL);
    }

    // Blend the keyframe at cursor of every bound track of pAnimation into its socket.
    void BlendAnimationSockets(CRTAnimation* pAnimation, const SAnimSampleCursor& cursor, STransform7* pKey,
                               int bOnlyDirty)
    {
        CRTAnimationSocketBindings& bindings = pAnimation->m_socketBindings;
        for (CRTAnimationSocketBindings::iterator it = bindings.begin(); it != bindings.end(); ++it)
        {
            if (bOnlyDirty && !(it->socket->m_flags & 1))
                continue;
            pAnimation->m_resource->SampleTrackKeyframe(cursor, it->trackIndex, pKey);
            it->socket->BlendTransform(pAnimation->m_blendWeight, pKey);   // slot 2
        }
    }
}

// 0xC52990
int CAniMixer::BindCompoundObject(CCompoundObj* pOwner)
{
    m_pOwner = pOwner;
    m_dwCycleTime = 0;
    m_dwCycleLength = 0;
    return 1;
}

// 0xC529D0
int CAniMixer::SyncToCycleAndFadeOut(CRTAniCyclic* pAnimation, DWORD dwBlendTime)
{
    if (!pAnimation)
        return 0;
    pAnimation->SetFrameRange(m_dwCycleTime, m_dwCycleLength);   // 0xC731C0
    return pAnimation->SetBlendTarget(0.0f, dwBlendTime);         // 0xC731A0
}

// 0xC52A30
CAniMixer::AnimationList* CAniMixer::GetAniTypeList(UINT nAniType)
{
    if (nAniType >= ANITYPE_NUM
        && !BSAssertDialog(517, s_szAniMixerFile, "( nAniType >= 0 ) && ( nAniType < ANITYPE_NUM)"))
        __debugbreak();
    return &m_aniTypeLists[nAniType];
}

// 0xC52A70
void CAniMixer::SetFrameSkipLevel(int nLevel)
{
    if (m_pEventSink)
    {
        m_nFrameSkipLimit = s_anFrameSkipByLevel[nLevel];
        m_nFrameSkip = s_anFrameSkipByLevel[nLevel];
    }
}

// 0xC53A60
void CAniMixer::ReleaseAnimation(CRTAnimation* pAnimation)
{
    if (pAnimation->m_flag84)
        g_poolRTAniCyclic.Delete(static_cast<CRTAniCyclic*>(pAnimation));      // 0xC535F0
    else
        g_poolRTAniOneShot.Delete(static_cast<CRTAniOneShot*>(pAnimation));    // 0xC53700
}

// 0xC53A90
void CAniMixer::BindAnimationTargets(CRTSkeleton* pSkeleton)
{
    for (AnimationList::iterator it = m_animations.begin(); it != m_animations.end(); ++it)
        (*it)->BindAnimationTargets(pSkeleton);
}

// 0xC53AE0
void CAniMixer::RemoveAnimation(DWORD /*dwKey*/, CPrimAnimation* pAnimation)
{
    AnimationList& playing = m_aniTypeLists[pAnimation->m_animation.m_dwHeader28 ? ANITYPE_CYCLIC : ANITYPE_ONESHOT];
    for (AnimationList::iterator it = playing.begin(); it != playing.end(); ++it)
    {
        if ((*it)->m_resource == pAnimation)
        {
            playing.erase(it);
            break;
        }
    }

    for (AnimationList::iterator it = m_animations.begin(); it != m_animations.end(); ++it)
    {
        if ((*it)->m_resource == pAnimation)
        {
            ReleaseAnimation(*it);
            m_animations.erase(it);
            return;
        }
    }
}

// 0xC53BF0
BOOL CAniMixer::StopOneShot(CRTAnimation* pAnimation, DWORD dwFadeOutTime)
{
    if (!pAnimation)
        return FALSE;

    AnimationList& playing = m_aniTypeLists[ANITYPE_ONESHOT];
    for (AnimationList::iterator it = playing.begin(); it != playing.end(); ++it)
    {
        if (*it != pAnimation)
            continue;
        if (dwFadeOutTime)
            static_cast<CRTAniOneShot*>(pAnimation)->StartFadeOut(dwFadeOutTime);   // 0xC73310
        else
            playing.erase(it);
        return TRUE;
    }
    return FALSE;
}

// 0xC53C90
void CAniMixer::StopAnimations(int nTypeMask, DWORD_PTR dwBindingKey)
{
    m_dwCycleTime = 0;
    m_dwCycleLength = 0;
    for (int nType = 0; nType < ANITYPE_NUM; ++nType)
    {
        if (!(nTypeMask & (1 << nType)))
            continue;
        AnimationList& playing = m_aniTypeLists[nType];
        for (AnimationList::iterator it = playing.begin(); it != playing.end(); )
        {
            CRTAnimation* pAnimation = *it;
            if (dwBindingKey && pAnimation->m_bindingKey != dwBindingKey)
            {
                ++it;
                continue;
            }
            pAnimation->Reset();   // slot 1
            it = playing.erase(it);
            ReportStopped(m_pEventSink, pAnimation);
        }
    }
}

// 0xC53DC0
BOOL CAniMixer::IsPlaying(int nAniType, CRTAnimation* pAnimation)
{
    AnimationList& playing = m_aniTypeLists[nAniType];
    for (AnimationList::iterator it = playing.begin(); it != playing.end(); ++it)
    {
        if (*it == pAnimation)
            return TRUE;
    }
    return FALSE;
}

// 0xC53E20
void CAniMixer::UpdateAnimationLayers(int /*nArg1*/, int /*nArg2*/)
{
    // The original walks both type lists and calls an empty function (0xC73130) with each of the
    // owner's first two channel records (+0x120, stride 0x1C) per animation: nothing happens.
}

// 0xC53E80
float CAniMixer::Update(DWORD dwElapsed)
{
    float fMovement = 0.0f;
    float fSample = 0.0f;

    // The one-shot animations.
    AnimationList& oneShots = m_aniTypeLists[ANITYPE_ONESHOT];
    for (AnimationList::iterator it = oneShots.begin(); it != oneShots.end(); )
    {
        CRTAnimation* pAnimation = *it;
        const int nFlags = pAnimation->Update((int)dwElapsed, &fSample, (DWORD_PTR)m_pEventSink);   // slot 2
        if (nFlags & 1)
        {
            if (nFlags & 4)
                ReportStopped(m_pEventSink, pAnimation);
            if (pAnimation->m_modSet)   // the animation's modifier set
                pAnimation->m_modSet->RefreshModifiers();   // 0xC7B140
            if (!(nFlags & 2))
            {
                pAnimation->Reset();   // slot 1
                it = oneShots.erase(it);
                fMovement += fSample;
                continue;
            }
        }
        ++it;
        fMovement += fSample;
    }

    // The cyclic animations; those not driven by their own cursor (state 0) make up the common cycle.
    float fWeightSum = 0.0f;
    double dRateSum = 0.0;
    DWORD dwLengthSum = 0;
    AnimationList& cyclics = m_aniTypeLists[ANITYPE_CYCLIC];
    for (AnimationList::iterator it = cyclics.begin(); it != cyclics.end(); )
    {
        CRTAnimation* pAnimation = *it;
        const int nFlags = pAnimation->Update((int)dwElapsed, &fSample, (DWORD_PTR)m_pEventSink);   // slot 2
        if (nFlags & 1)
        {
            if (nFlags & 4)
                ReportStopped(m_pEventSink, pAnimation);
            if (!(nFlags & 2))
            {
                pAnimation->Reset();   // slot 1
                it = cyclics.erase(it);
                continue;
            }
        }
        else if (!pAnimation->m_state)
        {
            const float fWeight = pAnimation->m_blendWeight;
            fWeightSum += fWeight;
            dwLengthSum += (DWORD)(__int64)((double)pAnimation->m_resource->GetDuration() * fWeight);
            dRateSum = (double)dwElapsed * pAnimation->m_blendWeight * pAnimation->m_playbackRate + dRateSum;
        }
        ++it;
    }

    if (fWeightSum <= 0.0f)
    {
        m_dwCycleLength = 0;
    }
    else
    {
        m_dwCycleTime += (DWORD)(__int64)(dRateSum / fWeightSum);
        m_dwCycleLength = (DWORD)(__int64)((double)dwLengthSum / fWeightSum);
    }
    if (m_dwCycleLength)
    {
        if (m_dwCycleTime >= m_dwCycleLength)
            m_dwCycleTime %= m_dwCycleLength;
    }
    else
    {
        m_dwCycleTime = 0;
    }

    for (AnimationList::iterator it = cyclics.begin(); it != cyclics.end(); ++it)
    {
        CRTAniCyclic* pAnimation = static_cast<CRTAniCyclic*>(*it);
        pAnimation->AdvanceCycle(m_dwCycleTime, m_dwCycleLength, &fSample, m_pEventSink);   // 0xC74610
        if (!pAnimation->m_state)
            fMovement += fSample;
    }
    return fMovement;
}

// 0xC54200
void CAniMixer::ApplyAnimations(DWORD dwElapsed, int bOnlyDirty)
{
    if (g_GlobalObj.m_bManyCharacters)   // frame skipping on
    {
        if (m_nFrameSkip < m_nFrameSkipLimit)
        {
            ++m_nFrameSkip;
            return;
        }
        m_nFrameSkip = 0;
    }

    CRTSkeleton* pSkeleton = m_pOwner->m_pSkeleton;
    pSkeleton->ResetBlends(bOnlyDirty);   // 0xC4C3F0

    STransform7 key;
    key.quat[0] = 0.0f;
    key.quat[1] = 0.0f;
    key.quat[2] = 0.0f;
    key.quat[3] = 1.0f;
    SAnimSampleCursor cursor;

    // The one-shot animations at their own frame.
    CRTAnimation* pLastOneShot = NULL;
    AnimationList& oneShots = m_aniTypeLists[ANITYPE_ONESHOT];
    for (AnimationList::iterator it = oneShots.begin(); it != oneShots.end(); ++it)
    {
        CRTAnimation* pAnimation = *it;
        pLastOneShot = pAnimation;
        const DWORD dwFrame = pAnimation->GetStatus();   // slot 3
        cursor.dwTime = dwFrame % pAnimation->m_resource->GetDuration();
        if (pAnimation->m_resource->FindKeyframeSpan(cursor))
            BlendAnimationSockets(pAnimation, cursor, &key, bOnlyDirty);
    }
    if (pLastOneShot)
        pSkeleton->FlushBlends(bOnlyDirty);   // 0xC4C370

    // The cyclic animations at their own frame (state 1) or at the common cycle's position.
    CRTAnimation* pLastCyclic = NULL;
    AnimationList& cyclics = m_aniTypeLists[ANITYPE_CYCLIC];
    for (AnimationList::iterator it = cyclics.begin(); it != cyclics.end(); ++it)
    {
        CRTAnimation* pAnimation = *it;
        pLastCyclic = pAnimation;
        DWORD dwFrame;
        if (pAnimation->m_state)
            dwFrame = pAnimation->GetStatus();   // slot 3
        else if (m_dwCycleLength)
            dwFrame = (DWORD)(__int64)((double)pAnimation->m_resource->GetDuration() / (double)m_dwCycleLength
                                       * (double)m_dwCycleTime);
        else
            dwFrame = 0;
        cursor.dwTime = dwFrame % pAnimation->m_resource->GetDuration();
        pAnimation->m_resource->FindKeyframeSpan(cursor);   // the span is used even when none is found
        BlendAnimationSockets(pAnimation, cursor, &key, bOnlyDirty);
    }
    if (pLastCyclic)
        pSkeleton->FlushBlends(bOnlyDirty);   // 0xC4C370

    m_pOwner->UpdateNodeRotations((int)dwElapsed);   // 0xC2F850
    if (pLastOneShot || pLastCyclic)
        pSkeleton->EvaluateRootBranches(bOnlyDirty);   // 0xC4C320
}

// 0xC54630
void CAniMixer::Clear()
{
    for (AnimationList::iterator it = m_animations.begin(); it != m_animations.end(); ++it)
        ReleaseAnimation(*it);
    m_animations.clear();
    m_pOwner = NULL;
    m_dwCycleTime = 0;
    m_dwCycleLength = 0;
    m_aniTypeLists[ANITYPE_CYCLIC].clear();
    m_aniTypeLists[ANITYPE_ONESHOT].clear();
}

// 0xC549F0
CAniMixer::CAniMixer()
    : m_pOwner(NULL)
    , m_dwCycleLength(0)
    , m_dwCycleTime(0)
    , m_pEventSink(NULL)
    , m_nFrameSkip(0)
    , m_nFrameSkipLimit(0)
{
    // m_dw10 is left uninitialised; the three lists construct themselves.
}

// 0xC54860 (scalar deleting destructor 0xC549B0)
CAniMixer::~CAniMixer()
{
    Clear();
}

// 0xC550D0
CRTAnimation* CAniMixer::CreatePrimitiveAnimation(DWORD dwKey, CPrimAnimation* pAnimation, CRTSkeleton* pSkeleton)
{
    if (!pAnimation && !BSAssertDialog(97, s_szAniMixerFile, "pPrimAni"))
        __debugbreak();
    if (!pAnimation->m_loaded && !pAnimation->IsResourceReady())
        return NULL;

    CRTAnimation* pRuntime = NewAnimationFor(pAnimation);
    if (!pRuntime->InitializeUnbound((DWORD_PTR)m_pOwner, dwKey, pAnimation))   // slot 4
    {
        ReleaseAnimation(pRuntime);
        return NULL;
    }
    m_animations.push_back(pRuntime);
    if (pSkeleton)
        pRuntime->BindAnimationTargets(pSkeleton);   // 0xC758F0
    return pRuntime;
}

// 0xC551A0
CRTAnimation* CAniMixer::CreateAnimation(DWORD dwKey, const LString& strGroup, DWORD dwAniType, CRTSkeleton* pSkeleton)
{
    CRTGeometry* pGeometry = m_pOwner->FindRuntimeGeometry(dwKey);   // 0xC1F720
    PrimAniGroup* pGroup = pGeometry->m_resource->FindAnimGroup(strGroup);   // 0xBD68E0
    if (!pGroup)
        return NULL;
    SAniTypeEntry* pEntry = pGroup->FindAnimationType(dwAniType);   // 0xC0E950
    if (!pEntry || !pEntry->pAnimation)
        return NULL;

    CPrimAnimation* pAnimation = pEntry->pAnimation;
    if (!pAnimation->m_loaded && !pAnimation->IsResourceReady())
    {
        if (!BSAssertDialog(154, s_szAniMixerFile, "(%s) - Animation Loading Error.\r\n%s",
                            m_pOwner->m_generalInfo.name.c_str(), pAnimation->GetKey().c_str()))
            __debugbreak();
        return NULL;
    }

    CRTAnimation* pRuntime = NewAnimationFor(pAnimation);
    // The geometry's modifier set of the group, else of "default" (0xC3A9E0).
    DWORD_PTR dwTargets = pGeometry->FindNamedGeometryValueB(strGroup, dwAniType);
    if (!dwTargets)
        dwTargets = pGeometry->FindNamedGeometryValueB(LString("default"), dwAniType);

    if (!pRuntime->InitializeBound((DWORD_PTR)m_pOwner, dwKey, pEntry, reinterpret_cast<CRTModSet*>(dwTargets),
                                   strGroup, (int)dwAniType))   // slot 0
    {
        ReleaseAnimation(pRuntime);
        return NULL;
    }
    m_animations.push_back(pRuntime);   // 0xC55000
    if (pSkeleton)
        pRuntime->BindAnimationTargets(pSkeleton);   // 0xC758F0
    return pRuntime;
}

// 0xC55360
CRTAnimation* CAniMixer::PlayCyclic(CRTAniCyclic* pAnimation, float fTargetWeight, DWORD dwBlendTime, float fRate)
{
    if (!pAnimation)
        return NULL;

    AnimationList& cyclics = m_aniTypeLists[ANITYPE_CYCLIC];
    if (fTargetWeight == 0.0f)
    {
        // Fading to nothing: a playing animation just leaves the list.
        for (AnimationList::iterator it = cyclics.begin(); it != cyclics.end(); ++it)
        {
            if (*it == pAnimation)
            {
                cyclics.erase(it);
                return pAnimation;
            }
        }
    }

    // (The original calls an empty function, 0xC73130, for each of the owner's four channel records.)
    if (pAnimation->m_animationKind)
    {
        // "[%s] %s(%x) is not a cyclic animation. Please check." (CP949)
        if (!BSAssertDialog(315, s_szAniMixerFile,
                            "[%s] %s(%x) \xb4\xc2 \xb9\xdd\xba\xb9\xc7\xfc \xbf\xa1\xb4\xcf\xb8\xde\xc0\xcc\xbc\xc7\xc0\xcc \xbe\xc6\xb4\xd5\xb4\xcf\xb4\xd9. \xc8\xae\xc0\xce\xb9\xd9\xb6\xf8\xb4\xcf\xb4\xd9.",
                            m_pOwner->m_generalInfo.name.c_str(), pAnimation->m_resource->m_animation.m_strName.c_str(),
                            pAnimation))
            __debugbreak();
        return NULL;
    }

    if (IsPlaying(ANITYPE_CYCLIC, pAnimation))
        pAnimation->Reset();   // slot 1
    else
        cyclics.push_back(pAnimation);
    pAnimation->SetPlaybackRate(fRate);                    // 0xC72FD0
    pAnimation->SetBlendTarget(fTargetWeight, dwBlendTime);   // 0xC731A0
    return pAnimation;
}

// 0xC554E0
CRTAnimation* CAniMixer::PlayOneShot(CRTAniOneShot* pAnimation, DWORD dwFadeInTime, DWORD dwFadeOutTime)
{
    if (!pAnimation)
        return NULL;

    if (pAnimation->m_animationKind != 1)
    {
        // "[%s] is a cyclic animation type, not a one-shot animation. Please check." (CP949)
        if (!BSAssertDialog(474, s_szAniMixerFile,
                            "[%s]\xb4\xc2 \xbf\xa1\xb4\xcf\xb8\xde\xc0\xcc\xbc\xc7 \xc5\xb8\xc0\xd4\xc0\xcc \xb9\xdd\xba\xb9 \xbf\xa1\xb4\xcf\xb8\xde\xc0\xcc\xbc\xc7 \xc0\xd4\xb4\xcf\xb4\xd9. \xc8\xae\xc0\xce\xb9\xd9\xb6\xf8\xb4\xcf\xb4\xd9.",
                            pAnimation->m_resource->m_animation.m_strName.c_str()))
            __debugbreak();
        return NULL;
    }

    // (The original calls an empty function, 0xC73130, for each of the owner's four channel records.)
    pAnimation->Reset();   // slot 1
    if (!IsPlaying(ANITYPE_ONESHOT, pAnimation))
        m_aniTypeLists[ANITYPE_ONESHOT].push_back(pAnimation);
    pAnimation->SetFade(dwFadeInTime, dwFadeOutTime);   // 0xC732B0
    return pAnimation;
}
