#include "CRTAnimation.h"
#include "CPrimAnimation.h"   // the played animation (GetDuration, its tracks)
#include "CRTSkeleton.h"     // BindAnimationTargets: the branch and its sockets
#include "CRTModSet.h"       // the bound modifier set (its modifier list)

// ==================================================================================================
// CRTAnimation (G910 seed: ctor 0xC75BC0, dtor 0xC75AC0, GetStatus 0xC75BB0, InitializeUnbound 0xC72FE0,
// InitializeBound 0xC74F10, Reset 0xC74170, BindTargets 0xC741F0, ResetRegisteredTargets 0xC743C0).
//
// The owned vector / map / string lifetimes are the compiler-constructed members; the original's inlined
// vector-buffer / red-black-tree / SSO-string machinery (the collapse list in the analysis: 0xC73980
// iterator++, 0xC73F20 subtree erase, 0xC740A0/0xC74DC0 node alloc, 0xC75090/0xC75620 erase, 0xC75A80 map
// dtor, 0xC74EA0 vector dtor, 0x402C10/0x425BF0 string tidy/assign) re-inlines from those member types.
// The only externally reachable behaviour is the dispatch into the bound CRTModSet's modifiers.
// ==================================================================================================

// 0xC75BC0
CRTAnimation::CRTAnimation()
{
    // m_socketBindings, m_registeredTargets and m_name are compiler-constructed here, matching the
    // original's inlined empty-vector / tree-head / empty-SSO-string construction.
    m_field04 = 0;
    m_resource = NULL;
    m_animationKind = -1;
    m_field3C = 0;
    m_modSet = NULL;
    m_bindingId = -1;
    m_flag84 = 0;

    // Not in the original (fix): the original leaves m_hasRegisteredTargets (+0x40) and m_binding (+0x5C)
    // uninitialized here; both initializers set them before any use, so zeroing them only removes the
    // indeterminate values.
    m_hasRegisteredTargets = 0;
    m_binding = NULL;

    // The constructor calls the base Reset directly (not a derived virtual dispatch).
    CRTAnimation::Reset();
}

// 0xC75AC0 (non-virtual; the compiler reinstates the vptr and tears down the members).
CRTAnimation::~CRTAnimation()
{
    // Mirror the original's explicit pre-string tree clear; the member destructors of m_registeredTargets,
    // m_name and m_socketBindings then release the (now empty) tree head, the string buffer and the vector
    // buffer. Borrowed targets/socket pointees are non-owning and survive.
    m_registeredTargets.clear();
}

// 0xC75BB0 (slot 3)
DWORD CRTAnimation::GetStatus()
{
    return m_status;
}

// 0xC72FE0 (slot 4)
int CRTAnimation::InitializeUnbound(DWORD_PTR field04, DWORD bindingKey, CPrimAnimation* resource)
{
    m_field04 = field04;
    m_resource = resource;
    m_modSet = NULL;
    m_hasRegisteredTargets = 0;
    m_binding = NULL;
    m_bindingKey = bindingKey;
    m_bindingId = -1;
    // No Reset and no clearing of the owned containers/string, matching the binary.
    return 1;
}

// 0xC74F10 (slot 0)
int CRTAnimation::InitializeBound(DWORD_PTR field04, DWORD bindingKey, SAniTypeEntry* binding,
                                  CRTModSet* modSet, const LString& name, int bindingId)
{
    m_field04 = field04;
    m_bindingKey = bindingKey;
    m_resource = binding->pAnimation;   // borrowed binding dereferenced without a null check (caller contract)
    m_modSet = modSet;
    m_hasRegisteredTargets = 0;
    m_binding = binding;
    m_name.assign(name, 0, LString::npos);   // full-string assign (0x425BF0: pos 0, count 0xFFFFFFFF)
    m_bindingId = bindingId;
    BindTargets();
    return 1;
}

// 0xC74170 (slot 1)
void CRTAnimation::Reset()
{
    m_fractionalTime = 0.0f;
    m_playbackRate = 1.0f;
    m_blendWeight = 0.0f;
    m_state = 3;
    m_field60 = 0.0f;
    m_field14 = -1;
    m_status = 0;

    if (m_modSet)
    {
        // Each modifier of the set: slot 10 (reset) THEN slot 7 (refresh). The original's two
        // checked-iterator guards per node (0xB4DD85) are the pooled-list iterator's corruption check and
        // re-inline from the real container.
        for (LList<CRTMod*>::Type::iterator it = m_modSet->m_modifiers.begin();
             it != m_modSet->m_modifiers.end(); ++it)
        {
            (*it)->Reserved10();
            (*it)->Reserved07();
        }
    }

    m_blendDuration = 0;
    m_blendElapsed = 0;
}

// 0xC741F0
void CRTAnimation::BindTargets()
{
    if (!m_modSet)
        return;

    // Hand the ACTUAL embedded registry address to each target via its slot 9; a
    // callback may register entries before the final size test below.
    for (LList<CRTMod*>::Type::iterator it = m_modSet->m_modifiers.begin();
         it != m_modSet->m_modifiers.end(); ++it)
    {
        (*it)->Reserved09(&m_registeredTargets);
    }

    // BUG(CL-ANIM-BIND): the flag is set only when the registry became non-empty and is never cleared on
    // an empty registry, so a later direct BindTargets call can retain a stale flag.
    if (!m_registeredTargets.empty())
        m_hasRegisteredTargets = 1;
}

// 0xC743C0
void CRTAnimation::ResetRegisteredTargets()
{
    // Requires BOTH the borrowed target set and the registered-targets flag; a non-empty registry alone is
    // insufficient. Invokes only slot 10 (reset); no erase, clear, or flag update.
    if (!m_modSet || !m_hasRegisteredTargets)
        return;

    for (CRTModRegistry::iterator it = m_registeredTargets.begin();
         it != m_registeredTargets.end(); ++it)
    {
        it->second.modifier->Reserved10();
    }
}

// ==================================================================================================
// Per-frame helpers the derived animations' Update calls. SampleRange evaluates the bound animation
// type's blend curve (EvaluateBlendCurve 0xBFC620); ApplyRange walks its event map.
// ==================================================================================================

// 0xC73140
void CRTAnimation::SetState(int state)
{
    m_field14 = static_cast<int>(m_state);   // remember the previous state
    m_state = static_cast<DWORD>(state);
    if (state == 7 || state == 8)
        m_blendElapsed = 0;                  // entering a timed blend: restart the blend timer
}

// 0xC73020
float CRTAnimation::SampleRange(DWORD fromFrame, DWORD toFrame)
{
    if (fromFrame >= toFrame || !m_field3C || !m_binding)
        return 0.0f;

    const SAniTypeEntry::CurveVector& curve = m_binding->vecCurve;

    DWORD frameCount = m_resource->GetDuration();
    float normFrom = static_cast<float>(static_cast<double>(fromFrame) / static_cast<double>(frameCount));
    float sampleFrom = EvaluateBlendCurve(curve, normFrom);

    // The original re-runs the resource lazy-load guard before the second sample.
    frameCount = m_resource->GetDuration();
    float normTo = static_cast<float>(static_cast<double>(toFrame) / static_cast<double>(frameCount));
    float sampleTo = EvaluateBlendCurve(curve, normTo);

    return static_cast<float>(m_blendWeight * (sampleTo - sampleFrom));
}

// 0xC74440
int CRTAnimation::ApplyRange(DWORD fromFrame, DWORD toFrame, SRTAnimationApplySink* pSink)
{
    if (!pSink)
        return 0;
    if (!m_binding)
        return 0;
    SAniTypeEntry::EventMap& events = m_binding->mapEvents;
    if (events.empty())                // no events: nothing to apply
        return 0;

    // The events in [fromFrame, toFrame) (0xBFD850 lower_bound / 0xBFBD50 ++); each records how far
    // past it the range ends (dw10) and goes to the sink with its dw04.
    SAniTypeEntry::EventMap::iterator itEnd = events.lower_bound(toFrame);
    for (SAniTypeEntry::EventMap::iterator it = events.lower_bound(fromFrame); it != itEnd; ++it)
    {
        it->second.dw10 = toFrame - it->first;
        pSink->vptr->Apply(pSink, it->second.dw04, this, &it->second);
    }
    return 1;
}

// 0xC731C0
void CRTAnimation::SetFrameRange(DWORD nCycleTime, DWORD nCycleLength)
{
    if (m_state == 1)
        return;
    if (nCycleLength)
    {
        m_playbackRate = static_cast<float>(static_cast<double>(m_resource->GetDuration()) / static_cast<double>(nCycleLength));
        m_status = static_cast<DWORD>(static_cast<__int64>(m_playbackRate * static_cast<double>(nCycleTime)));
    }
    else
    {
        m_playbackRate = 1.0f;
        m_status = 0;
    }
    SetState(1);
}

// 0xC758F0
void CRTAnimation::BindAnimationTargets(CRTSkeleton* pSkeleton)
{
    if (!m_socketBindings.empty())
        return;

    const LVector<AnimationTrack>::Type& tracks = m_resource->m_animation.m_tracks;
    const DWORD nTracks = static_cast<DWORD>(tracks.size());
    for (DWORD nTrack = 0; nTrack < nTracks; ++nTrack)
    {
        // The branch is looked up again for every track (the original's inlined map find).
        CRTSkeleton::BranchMap::iterator itBranch = pSkeleton->m_branches.find(static_cast<int>(m_bindingKey));
        if (itBranch == pSkeleton->m_branches.end() || !itBranch->second)
            continue;
        CRTSocket* pSocket = itBranch->second->FindSocket(tracks[nTrack].strBoneName);   // 0xC2C820
        if (pSocket)
        {
            SCRTAnimationSocketBindingElem binding = { pSocket, nTrack };
            m_socketBindings.push_back(binding);   // 0xC757E0
        }
    }
}
