#pragma once

// CRTAniOneShot.h: CRTAniOneShot (RTTI .?AVCRTAniOneShot@@, complete-object vftable 0xE0E4F0). A
// one-shot runtime animation node: it plays its bound keyframe track once, with an optional timed
// fade-in at the start and a fade-out at the end. Derives the ported abstract root CRTAnimation
// (0x88); adds six playback scalars for a total extent of 0xA0. Pooled via
// CMemPool<0x5330303030310000, CRTAniOneShot, 1000, 1>. One class per file.

#include <windows.h>
#include <stddef.h>          // offsetof
#include "CRTAnimation.h"

#include "BSLib/PoolStl.h"   // LString: InitializeBound takes the bound name by reference

class CRTAniOneShot : public CRTAnimation
{
public:
    // 0xC75CE0: base construct, zero the fade-out rate, install the vptr, then Reset.
    CRTAniOneShot();

    // All five CRTAnimation slots are overridden (declaration order == vtable slot order):
    // slot 0 (0xC74FC0): base InitializeBound, then Reset on success.
    virtual int InitializeBound(DWORD_PTR field04, DWORD bindingKey, SAniTypeEntry* binding,
                                CRTModSet* modSet, const LString& name, int bindingId);
    // slot 1 (0xC74280): base Reset, then the one-shot playback defaults (idle state 2).
    virtual void Reset();
    // slot 2 (0xC749A0): advance one frame step; drive fade-in/out, keyframe events, apply and sampling.
    virtual int Update(int delta, float* output, DWORD_PTR context);
    // slot 3 (0xC73340): current frame, clamped to the resource's last frame.
    virtual DWORD GetStatus();
    // slot 4 (0xC73280): base InitializeUnbound, then Reset on success.
    virtual int InitializeUnbound(DWORD_PTR field04, DWORD bindingKey, CPrimAnimation* resource);

    // 0xC732B0: set the fade-in / fade-out durations (ms). A zero fade-in starts playing (state 4) at
    // full weight; a nonzero fade-in starts fading in (state 3). Writes the state directly (not SetState).
    bool SetFade(DWORD fadeInMs, DWORD fadeOutMs);
    // 0xC73310: begin a weight-driven fade-out (state 9) that drops the blend weight by a per-frame rate
    // derived from the given duration. Returns the duration.
    DWORD StartFadeOut(DWORD fadeOutMs);
    // 0xC748D0: fire the per-frame event callback for every registered target whose keyframe falls in
    // [fromFrame, toFrame).
    void FireRegisteredEvents(DWORD fromFrame, DWORD toFrame);

public:
    DWORD m_lastFrame;         // +0x88  previous-update frame cursor
    DWORD m_fadeInRemaining;   // +0x8C  ms left in the fade-in
    DWORD m_fadeOutRemaining;  // +0x90  ms left in the fade-out (state 5)
    DWORD m_fadeInTotal;       // +0x94  fade-in duration (denominator)
    DWORD m_fadeOutTotal;      // +0x98  fade-out duration (denominator)
    float m_fadeOutRate;       // +0x9C  state-9 weight drop per frame step
};

C_ASSERT(sizeof(CRTAniOneShot) == 0xA0);
C_ASSERT(offsetof(CRTAniOneShot, m_lastFrame)        == 0x88);
C_ASSERT(offsetof(CRTAniOneShot, m_fadeInRemaining)  == 0x8C);
C_ASSERT(offsetof(CRTAniOneShot, m_fadeOutRemaining) == 0x90);
C_ASSERT(offsetof(CRTAniOneShot, m_fadeInTotal)      == 0x94);
C_ASSERT(offsetof(CRTAniOneShot, m_fadeOutTotal)     == 0x98);
C_ASSERT(offsetof(CRTAniOneShot, m_fadeOutRate)      == 0x9C);
