#pragma once

// CRTAniCyclic.h: CRTAniCyclic (RTTI .?AVCRTAniCyclic@@, complete-object vftable 0xE0E4D8). A looping
// runtime animation node (the animation of a CAniMixer's type-0 list and its cycle-synchronised main
// list): its frame cursor wraps at the animation length and its blend weight moves toward a target
// weight over a given time. Derives CRTAnimation (0x88) and adds five words: sizeof 0x9C. Pooled via
// CMemPool<"S00000", CRTAniCyclic, 1000, 1> (0x1114570, CAniMixer.cpp). Slot 3 (GetStatus) is inherited.

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CRTAnimation.h"

class CRTAniCyclic : public CRTAnimation
{
public:
    // 0xC75C80: base construct, mark the node cyclic (m_flag84 1), then Reset.
    CRTAniCyclic();

    // slot 0 (0xC74F70): base InitializeBound, then Reset on success.
    virtual int InitializeBound(DWORD_PTR field04, DWORD bindingKey, SAniTypeEntry* binding,
                                CRTModSet* modSet, const LString& name, int bindingId);
    // slot 1 (0xC74240): base Reset, then weight 0 / target 0, kind 0, state 0, the cycle words 0.
    virtual void Reset();
    // slot 2 (0xC74790): advance the cursor by delta * rate (the fraction carried), wrap it at the
    // animation length, and blend the weight toward the target; 5 once the blend reached a zero target
    // (the registered targets reset), else 0. *output is 0.
    virtual int Update(int delta, float* output, DWORD_PTR context);
    // slot 4 (0xC73170): base InitializeUnbound, then Reset on success.
    virtual int InitializeUnbound(DWORD_PTR field04, DWORD bindingKey, CPrimAnimation* resource);

    // 0xC731A0: blend the weight to fTargetWeight over dwBlendTime ms. Returns 1.
    int SetBlendTarget(float fTargetWeight, DWORD dwBlendTime);
    // 0xC74540: fire the per-frame event callback of every registered target keyed in
    // [fromFrame, toFrame) and remember toFrame.
    void FireRegisteredEvents(DWORD fromFrame, DWORD toFrame);
    // 0xC74610 (CAniMixer::Update): play the cycle position nCycleTime of nCycleLength (or the own cursor
    // in state 1) since the last call: fire the events, apply them to pSink and sum the curve samples
    // into *pOutput, wrapping at the animation end.
    void AdvanceCycle(DWORD nCycleTime, DWORD nCycleLength, float* pOutput, SRTAnimationApplySink* pSink);

public:
    DWORD m_blendRemaining;   // +0x88  ms left in the weight blend
    float m_targetWeight;     // +0x8C  the weight the blend ends at
    DWORD m_lastEventFrame;   // +0x90  the end of the last fired event range
    DWORD m_lastStep;         // +0x94  the frames the last Update advanced
    DWORD m_cycleFrame;       // +0x98  the frame AdvanceCycle played up to
};

C_ASSERT(sizeof(CRTAniCyclic) == 0x9C);
C_ASSERT(offsetof(CRTAniCyclic, m_blendRemaining) == 0x88);
C_ASSERT(offsetof(CRTAniCyclic, m_targetWeight)   == 0x8C);
C_ASSERT(offsetof(CRTAniCyclic, m_lastEventFrame) == 0x90);
C_ASSERT(offsetof(CRTAniCyclic, m_cycleFrame)     == 0x98);
