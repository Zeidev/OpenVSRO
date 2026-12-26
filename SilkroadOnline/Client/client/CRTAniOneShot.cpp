#include "client/CRTAniOneShot.h"
#include "client/CPrimAnimation.h"   // the played animation (GetDuration 0xC528C0)
#include "client/CRTMod.h"           // the registered modifiers (slot 8 fires an event)

#include "BSLib/PoolStl.h"   // LString (InitializeBound signature), CRTModRegistry iteration


// 0xC75CE0
CRTAniOneShot::CRTAniOneShot()
{
    // The base CRTAnimation constructor runs first (owned members, playback scalars, base Reset).
    m_fadeOutRate = 0.0f;
    m_flag84 = 0;            // re-cleared by the one-shot ctor (already 0 from the base ctor)
    Reset();                 // non-virtual dispatch: the vptr is already CRTAniOneShot here
}

// 0xC74280 (slot 1)
void CRTAniOneShot::Reset()
{
    CRTAnimation::Reset();
    m_blendWeight = 0.0f;
    m_animationKind = 1;
    m_state = 2;             // idle / stopped (overrides the base Reset's state 3)
    m_field14 = -1;
    m_status = 0;
    m_lastFrame = 0;
}

// 0xC74FC0 (slot 0)
int CRTAniOneShot::InitializeBound(DWORD_PTR field04, DWORD bindingKey, SAniTypeEntry* binding,
                                   CRTModSet* modSet, const LString& name, int bindingId)
{
    if (CRTAnimation::InitializeBound(field04, bindingKey, binding, modSet, name, bindingId))
    {
        Reset();
        return 1;
    }
    return 0;
}

// 0xC73280 (slot 4)
int CRTAniOneShot::InitializeUnbound(DWORD_PTR field04, DWORD bindingKey, CPrimAnimation* resource)
{
    if (CRTAnimation::InitializeUnbound(field04, bindingKey, resource))
    {
        Reset();
        return 1;
    }
    return 0;
}

// 0xC73340 (slot 3): the stored frame cursor, clamped to the resource's last frame.
DWORD CRTAniOneShot::GetStatus()
{
    DWORD frameCount = m_resource->GetDuration();
    if (m_status >= frameCount)
        return m_resource->GetDuration() - 1;
    return m_status;
}

// 0xC732B0
bool CRTAniOneShot::SetFade(DWORD fadeInMs, DWORD fadeOutMs)
{
    m_fadeInTotal = fadeInMs;
    m_fadeOutTotal = fadeOutMs;
    m_lastFrame = 0;

    // quirk: the state is written directly (not through SetState), so the previous-state field is left
    // untouched by SetFade.
    if (fadeInMs)
    {
        m_fadeInRemaining = fadeInMs;
        m_state = 3;                 // fading in
    }
    else
    {
        m_fadeInRemaining = 0;
        m_blendWeight = 1.0f;
        m_state = 4;                 // playing at full weight
    }

    m_fadeOutRemaining = fadeOutMs;
    return true;
}

// 0xC73310
DWORD CRTAniOneShot::StartFadeOut(DWORD fadeOutMs)
{
    float weight = m_blendWeight;
    m_state = 9;                     // weight-driven fade-out
    m_fadeOutRate = static_cast<float>(static_cast<double>(weight) / static_cast<double>(fadeOutMs));
    return fadeOutMs;
}

// 0xC748D0
void CRTAniOneShot::FireRegisteredEvents(DWORD fromFrame, DWORD toFrame)
{
    if (!m_hasRegisteredTargets)
        return;

    CRTModRegistry::iterator it = m_registeredTargets.lower_bound(fromFrame);
    CRTModRegistry::iterator end = m_registeredTargets.lower_bound(toFrame);
    for (; it != end; ++it)
    {
        it->second.modifier->Reserved08(static_cast<int>(it->second.index));   // slot 8: fire the event
    }
}

// 0xC749A0 (slot 2)
int CRTAniOneShot::Update(int delta, float* output, DWORD_PTR context)
{
    DWORD dt = static_cast<DWORD>(delta);
    int frameStep = 0;
    int status = 0;

    // State 5: the end-of-play fade-out wait.
    if (m_state == 5)
    {
        if (m_fadeOutRemaining)
        {
            if (m_fadeOutRemaining > dt)
            {
                m_fadeOutRemaining -= dt;
                m_status = m_resource->GetDuration();
                m_blendWeight = static_cast<float>(
                    static_cast<double>(m_fadeOutRemaining) / static_cast<double>(m_fadeOutTotal));
                return 3;
            }
            m_blendWeight = 0.0f;
            m_fadeOutRemaining = 0;
            SetState(2);
        }
        return 1;
    }

    // Timed fade-in: consume fade-in time before any frame advance.
    if (m_fadeInRemaining)
    {
        if (m_fadeInRemaining <= dt)
        {
            dt -= m_fadeInRemaining;
            m_blendWeight = 1.0f;
            m_fadeInRemaining = 0;
            SetState(4);
        }
        else
        {
            m_fadeInRemaining -= dt;
            m_blendWeight = 1.0f - static_cast<float>(
                static_cast<double>(static_cast<int>(m_fadeInRemaining)) / static_cast<double>(m_fadeInTotal));
            dt = 0;
            status = 2;              // fade-in tick: no frame step this call
        }
    }

    // Advance the frame cursor unless the fade-in consumed the whole tick.
    if ((status & 2) == 0)
    {
        float cursor = m_playbackRate * static_cast<double>(static_cast<int>(dt)) + m_fractionalTime;
        int step = static_cast<int>(cursor);
        m_status += step;
        frameStep = step;
        m_fractionalTime = cursor - static_cast<double>(step);

        if (step >= 0)
        {
            DWORD frameCount = m_resource->GetDuration();
            if (m_lastFrame <= frameCount)
            {
                FireRegisteredEvents(m_lastFrame, GetStatus());
                ApplyRange(m_lastFrame, GetStatus(), reinterpret_cast<SRTAnimationApplySink*>(context));
                *output = SampleRange(m_lastFrame, GetStatus());
            }
        }
        m_lastFrame = GetStatus();
    }

    switch (m_state)
    {
    case 4:
        {
            // Playing steady: keep going until the cursor reaches the end.
            if (m_status < m_resource->GetDuration())
                return status;

            SetState(5);
            status |= 5;
            ResetRegisteredTargets();

            if (m_fadeOutRemaining)
            {
                DWORD overrun = m_status - m_resource->GetDuration();
                if (m_fadeOutRemaining < overrun)
                {
                    m_fadeOutRemaining = 0;
                }
                else
                {
                    m_fadeOutRemaining -= overrun;
                    status |= 2;
                    m_status = m_resource->GetDuration();
                }
            }
            return m_fadeOutRemaining ? status : (status & ~2);
        }
    case 7:
        {
            // Timed blend up.
            DWORD duration = m_blendDuration;
            m_blendElapsed += static_cast<DWORD>(
                static_cast<__int64>(m_playbackRate * static_cast<double>(frameStep)));
            if (m_blendElapsed >= duration)
            {
                SetState(4);
                m_blendWeight = 1.0f;
            }
            else
            {
                m_blendWeight = static_cast<float>(
                    static_cast<double>(m_blendElapsed) / static_cast<double>(duration));
            }
            return status;
        }
    case 8:
        {
            // Timed blend down.
            m_blendElapsed += static_cast<DWORD>(
                static_cast<__int64>(m_playbackRate * static_cast<double>(frameStep)));
            DWORD duration = m_blendDuration;
            if (m_blendElapsed >= duration)
            {
                SetState(4);
                m_blendWeight = 0.0f;
            }
            else
            {
                m_blendWeight = 1.0f - static_cast<float>(
                    static_cast<double>(m_blendElapsed) / static_cast<double>(duration));
            }
            return status;
        }
    case 9:
        {
            // Weight-driven fade-out: drop the weight by rate * frames this step.
            float weight = m_blendWeight -
                static_cast<float>(m_fadeOutRate * static_cast<double>(frameStep) * m_playbackRate);
            m_blendWeight = weight;
            if (weight >= 0.0f)
                return status;
            m_blendWeight = 0.0f;
            return status | 1;
        }
    default:
        return status;
    }
}
