#pragma once

#include <windows.h>
#include <stddef.h>   // offsetof
#include "CPrim.h"    // base: CPrim : public IPrim (sizeof 0x38, LString m_name, LVector<INT_PTR> m_elements)
#include "Animation.h" // m_animation (+0x38)
#include "SAnimSampleCursor.h"
#include "STransform7.h"

// CPrimAnimation (RTTI .?AVCPrimAnimation@@, vftable 0x00E0C1C4) : public CPrim.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\PrimAnimation.cpp".
// The ".ban" animation-set primitive (magic "JMXVBAN 0102"). Beyond the CPrim base it owns an Animation
// sub-object, a second name string, a loaded flag and the key-time -> keyframe-index map.
class CPrimAnimation : public CPrim
{
public:
    // 0xC01950: CPrim::CPrim (base) then construct the Animation sub-object, the name string and the key
    // list, set m_formatType = 3 ("JMXVBAN" selector) and clear the loaded flag.
    CPrimAnimation();

    // vtable slot 0 (dtor 0xC01A00; scalar-deleting thunk 0xC01AE0, compiler re-emitted): CPrim's
    // ClearElements, destroy the key list / name string / Animation sub-object, then CPrim::~CPrim.
    virtual ~CPrimAnimation();

    // vtable slot 1 (0xBFF080) — overrides CPrim::OnQueryName: store the source path (base m_name and the
    // local name string), clear the loaded flag, return 1. The actual file read is done by Load().
    virtual int OnQueryName(void* pNamePath, INT_PTR nContext);

    // 0xC01E20: open the .ban archive named by pPath through pFileManager, validate the header, read the
    // animation data into the Animation sub-object and map each keyframe time to its index. Idempotent
    // (returns 1 immediately once loaded). Non-virtual. Returns 1 on success, 0 on failure.
    int Load(void* pFileManager, void* pPath);

    // 0xC02050: load the set on first use (from m_name2 through file manager 0); 1 once loaded, 0 when
    // no source path is set or the load fails.
    int IsResourceReady();

    // 0xC528C0: the animation length in ms (the set is loaded first).
    DWORD GetDuration()   { if (!m_loaded) IsResourceReady(); return m_animation.m_dwDuration; }

    // 0xBFB9F0: the base primitive record (CPrim's slot 3 with no flags).
    BOOL WriteToArchive(CJArchiveFm* pAr)   { return CPrim::WriteToArchive(pAr, 0) != 0; }
    // 0xBFBA10: read it back (CPrim's slot 4, the data not kept).
    BOOL ReadFromArchive(CJArchiveFm* pAr)  { return CPrim::ReadFromArchive(pAr, FALSE) != 0; }

    // 0xBFCE70: the keyframe of track nTrack at the cursor: keyframe nKey0, and when nKey1 differs the
    // translation lerped and the rotation slerped toward keyframe nKey1 by fBlend.
    void SampleTrackKeyframe(const SAnimSampleCursor& cursor, DWORD nTrack, STransform7* pOut) const;

    // 0xBFDFE0: bracket cursor.dwTime by the keyframe times: the first key after the time and the one
    // before it (or the first key when the time precedes it, then both indices equal and fBlend 0).
    // Returns 0 (cursor untouched) when no key lies after the time, 1 otherwise.
    BOOL FindKeyframeSpan(SAnimSampleCursor& cursor) const;

public:
    typedef LMap<DWORD, DWORD>::Type KeyTimeIndexMap;   // keyframe time (ms) -> keyframe index

    Animation            m_animation;  // +0x38  Animation sub-object (ctor 0xC00D90 / dtor 0xC01550)
    LString              m_name2;      // +0x84  second copy of the source path (set by OnQueryName)
    BYTE                 m_loaded;     // +0xA0  non-zero once Load() has populated the set
    KeyTimeIndexMap      m_keyTimeIndex; // +0xA4 each Animation::m_vecKeyTimes entry -> its index
};

C_ASSERT(sizeof(CPrimAnimation)               == 0xB0);
C_ASSERT(offsetof(CPrimAnimation, m_animation) == 0x38);
C_ASSERT(offsetof(CPrimAnimation, m_name2)     == 0x84);
C_ASSERT(offsetof(CPrimAnimation, m_loaded)    == 0xA0);
C_ASSERT(offsetof(CPrimAnimation, m_keyTimeIndex) == 0xA4);
