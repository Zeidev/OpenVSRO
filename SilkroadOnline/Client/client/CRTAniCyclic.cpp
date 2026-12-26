#include "client/CRTAniCyclic.h"
#include "client/CPrimAnimation.h"   // the played animation (GetDuration)
#include "client/CRTMod.h"           // the registered modifiers (slot 8 fires an event)

// 0xC75C80
CRTAniCyclic::CRTAniCyclic()
{
    // The base CRTAnimation constructor runs first.
    m_flag84 = 1;   // cyclic (CAniMixer releases it to the cyclic pool)
    CRTAniCyclic::Reset();
}

// 0xC74F70 (slot 0)
int CRTAniCyclic::InitializeBound(DWORD_PTR field04, DWORD bindingKey, SAniTypeEntry* binding,
                                  CRTModSet* modSet, const LString& name, int bindingId)
{
    if (!CRTAnimation::InitializeBound(field04, bindingKey, binding, modSet, name, bindingId))
        return 0;
    Reset();
    return 1;
}

// 0xC74240 (slot 1)
void CRTAniCyclic::Reset()
{
    CRTAnimation::Reset();
    m_blendWeight = 0.0f;
    m_targetWeight = 0.0f;
    m_animationKind = 0;
    m_state = 0;
    m_field14 = -1;
    m_blendRemaining = 0;
    m_lastEventFrame = 0;
    m_lastStep = 0;
    m_cycleFrame = 0;
}

// 0xC74790 (slot 2)
int CRTAniCyclic::Update(int delta, float* output, DWORD_PTR /*context*/)
{
    const DWORD dwDuration = m_resource->GetDuration();
    if (m_status > dwDuration)
        m_status %= m_resource->GetDuration();
    *output = 0.0f;

    const float fFrames = m_playbackRate * (float)delta + m_fractionalTime;
    const DWORD dwStep = (DWORD)(__int64)fFrames;
    m_lastStep = dwStep;
    m_status += dwStep;
    m_fractionalTime = fFrames - (float)(int)dwStep;

    if (m_blendRemaining > dwStep)
    {
        const float fPart = (float)((double)dwStep / (double)m_blendRemaining);
        m_blendRemaining -= dwStep;
        m_blendWeight = fPart * m_targetWeight + (1.0f - fPart) * m_blendWeight;
        return 0;
    }

    m_blendRemaining = 0;
    m_blendWeight = m_targetWeight;
    if (m_blendWeight == 0.0f)
    {
        ResetRegisteredTargets();   // faded out
        return 5;
    }
    return 0;
}

// 0xC73170 (slot 4)
int CRTAniCyclic::InitializeUnbound(DWORD_PTR field04, DWORD bindingKey, CPrimAnimation* resource)
{
    if (!CRTAnimation::InitializeUnbound(field04, bindingKey, resource))
        return 0;
    Reset();
    return 1;
}

// 0xC731A0
int CRTAniCyclic::SetBlendTarget(float fTargetWeight, DWORD dwBlendTime)
{
    m_blendRemaining = dwBlendTime;
    m_targetWeight = fTargetWeight;
    return 1;
}

// 0xC74540
void CRTAniCyclic::FireRegisteredEvents(DWORD fromFrame, DWORD toFrame)
{
    if (!m_hasRegisteredTargets)
        return;

    m_lastEventFrame = toFrame;
    CRTModRegistry::iterator it = m_registeredTargets.lower_bound(fromFrame);
    CRTModRegistry::iterator end = m_registeredTargets.lower_bound(toFrame);
    for (; it != end; ++it)
    {
        it->second.modifier->Reserved08(static_cast<int>(it->second.index));   // slot 8: fire the event
    }
}

// 0xC74610
void CRTAniCyclic::AdvanceCycle(DWORD nCycleTime, DWORD nCycleLength, float* pOutput, SRTAnimationApplySink* pSink)
{
    if (!m_resource->GetDuration())
        return;

    *pOutput = 0.0f;
    DWORD dwFrame = m_status;
    if (!m_state)
    {
        // Driven by the mixer cycle: the same position within the animation.
        dwFrame = (DWORD)(__int64)((double)m_resource->GetDuration() / (double)nCycleLength * (double)nCycleTime);
    }

    // The frames played since the last call (across the wrap).
    DWORD dwFrom = m_cycleFrame;
    int nRemaining = (dwFrame < dwFrom) ? (int)(dwFrame + m_resource->GetDuration() - dwFrom)
                                        : (int)(dwFrame - dwFrom);
    while (nRemaining > 0)
    {
        DWORD dwTo = dwFrom + nRemaining;
        if (dwTo <= m_resource->GetDuration())
        {
            nRemaining = 0;
        }
        else
        {
            dwTo = m_resource->GetDuration();
            nRemaining += dwFrom - dwTo;
        }
        FireRegisteredEvents(dwFrom, dwTo);
        ApplyRange(dwFrom, dwTo, pSink);
        *pOutput = SampleRange(dwFrom, dwTo) + *pOutput;
        dwFrom = 0;
    }
    m_cycleFrame = dwFrame % m_resource->GetDuration();
}
