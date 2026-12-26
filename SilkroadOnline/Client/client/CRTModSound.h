#pragma once

#include "CRTMod.h"               // base + LString (PoolStl)
#include "BSLib/PoolStl.h"        // LVector
#include "SndSet.h"               // SndSet / SndTrack (the track set the modifier drives)

// CRTModSound (RTTI .?AVCRTModSound@@, vftable 0x00E0E8F4) : public CRTMod.
// Sound render-modifier. It drives up to MAX_SOUND_TRACK_PER_ANI (15) sound tracks for the animation it is
// attached to: it holds a pointer to the animation's SndSet (its Tracks) plus two parallel 15-entry arrays (an
// "active" flag and the started channel handle for each track). The constructor stamps the base mod-type
// field (m_field18) with 6.
//
// Byte layout (ctor 0xC83E60). sizeof 0xBC:
//   +0x00 CRTMod base (0x40 bytes)
//   +0x40 m_pSndSet     the sound set of the animation (ctor 0; set by Initialize)
//   +0x44 m_active[15]  per-track active flag       (ctor 0)
//   +0x80 m_channels[15] per-track started channel  (ctor -1)
class CRTModSound : public CRTMod
{
public:
    enum { MAX_SOUND_TRACK_PER_ANI = 15 };

    CRTModSound();                    // 0xC83E60
    virtual ~CRTModSound();           // slot 0 (real dtor 0xC83EC0; scalar-deleting thunk 0xC83FA0)

    // slot 1 (0xC83FC0): CRTMod::Initialize, then look the animation's sound set up (param04 is the
    // ModDataSound) into m_pSndSet.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 2 (0xC84170): re-start any track whose channel is no longer playing (when the modifier is active).
    virtual int Reserved02(int);

    // slot 7 (0xC840C0): mark every track active and (when the mesh listener flag is set) stop its channel.
    virtual int Reserved07();

    // slot 8 (0xC83ED0): start the single track at `index`, returning the channel handle.
    virtual int Reserved08(int index);

    // slot 9 (0xC84240): register every non-null track with the given registry map.
    virtual int Reserved09(CRTModRegistry* pRegistry);

    // slot 11 (0xC83EB0): set the attenuation of every track (SndSet::SetAttenuation, 0xC5DDA0).
    virtual int Reserved11(int param);

    // 0xC84080: checked "advance one element" iterator helper. No call sites in the module; kept for
    // completeness. Copies the iterator pair into `out`, range-checks it, and advances the source cursor.
    static void* AdvanceIterator(void* self, void* out, int unused);

public:
    SndSet*                          m_pSndSet;              // +0x40
    int                              m_active[15];           // +0x44
    int                              m_channels[15];         // +0x80
};

C_ASSERT(offsetof(CRTModSound, m_pSndSet)  == 0x40);
C_ASSERT(offsetof(CRTModSound, m_active)   == 0x44);
C_ASSERT(offsetof(CRTModSound, m_channels) == 0x80);
C_ASSERT(sizeof(CRTModSound) == 0xBC);
