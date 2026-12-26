#pragma once

#include <windows.h>
#include <mmsystem.h>
#include <stddef.h>   // offsetof
#include "CPrim.h"    // primary base: CPrim : public IPrim (sizeof 0x38)
#include "SPrimSoundDesc.h"
#include "CWaveFile.h"   // the wave reader the sound buffers are filled from

// IPrimSound (RTTI .?AVIPrimSound@@, vftable 0x00E0C964): the secondary polymorphic base of CPrimSound,
// laid down at +0x38. Only the vptr is proven state here (sizeof 0x04, like IPrim); CPrimSound owns all the
// sound data and overrides the slots below. The full IPrimSound interface is larger, but the slots
// CPrimSound overrides (G903 secondary vtable 0x00E0CA88, in order) are declared here so the overrides bind
// to the correct vtable positions. The adjustor thunks the original emits for this base (0xC1E290 secondary
// ~dtor, 0xC1E280 GetNameHolder) are re-emitted by the compiler from these declarations.
class IPrimSound
{
public:
    virtual ~IPrimSound();                                         // slot 0
    virtual int  OnCreateFromArchive(const LString* pName, const void* pDesc) = 0;  // slot 1
    virtual int  Update3D(int channel, float* pListener) = 0;      // slot 2
    virtual int  Play(int nPriority, int bRestart, int nFlags, const float* pPosition) = 0;   // slot 3
    virtual void SetVolumeDistanceScale(float scale) = 0;          // slot 4
    virtual int  IsPlaying() = 0;                                  // slot 5
    virtual const LString* GetName() = 0;                          // slot 6
    virtual void SetAttenuation(LONG lVolume) = 0;                 // slot 7
    virtual int  Stop() = 0;                                       // slot 8
    virtual BOOL IsValid() = 0;                                    // slot 9
    virtual void SetVolume(float v) = 0;                           // slot 10
};
C_ASSERT(sizeof(IPrimSound) == 0x04);

// CPrimSound (RTTI .?AVCPrimSound@@, primary vftable 0x00E0CAB8, secondary 0x00E0CA88)
//   : public CPrim, public IPrimSound.
//
// Source compiland: "D:\Project\SilkroadOnline\TOOLS & PLUGINS\SimpleViewer\objengine\Dx3DSoundBuffer.cpp".
// A 3D-sound primitive. Beyond the CPrim base it owns two parallel per-channel DirectSound buffer arrays
// (the raw buffers and their IDirectSound3DBuffer interfaces), a 0x30-byte serialized 3D configuration
// block (flags, channel count, frequency, pan, 3D parameters), and the derived playback state (duration,
// byte size, distance/volume scalars). The wave decoding is performed by an embedded DXUT-style CWaveFile
// reader (the C66xxx helpers), which the Dx3DSoundBuffer.obj compiland emits into the same module and the
// index therefore attributes to CPrimSound.
//
// Byte layout (G903 ctor 0xC1E1E0 / dtor 0xC1E2A0). sizeof 0x84:
//   +0x00 CPrim base (vptr, m_formatType = 5 "sound", m_name, m_elements)
//   +0x38 IPrimSound base (secondary vptr)
//   +0x3C m_soundBuffers      void** per-channel IDirectSoundBuffer array (0 until created)
//   +0x40 m_sound3DBuffers    void** per-channel IDirectSound3DBuffer array (0 until created)
//   +0x44 m_desc              the 0x30-byte SPrimSoundDesc the primitive was created from
//   +0x74 m_durationMs        playback length in ms
//   +0x78 m_bufferBytes       sound buffer byte size
//   +0x7C m_volumeDistScale   distance attenuation scalar (ctor 1.0)
//   +0x80 m_volume            normalized 0..1 volume (ctor 1.0)
class CPrimSound : public CPrim, public IPrimSound
{
public:
    // 0xC1E1E0: CPrim::CPrim (base), install both vptrs, construct the embedded config sub-object, default
    // the scalars (distance scale / volume = 1), and set m_formatType = 5 (sound).
    CPrimSound();

    // primary vtable slot 0 (dtor body 0xC1E2A0; scalar-deleting thunk 0xC1E820, compiler re-emitted):
    // release the sound buffers (ClearElements), then CPrim::~CPrim.
    virtual ~CPrimSound();

    // primary vtable slot 2 (0xC1D980) — overrides CPrim::ClearElements: release the 3D-buffer array and
    // the sound-buffer array (Release each interface, free the arrays).
    virtual void ClearElements();

    // primary vtable slot 1 — overrides CPrim::OnQueryName: the original puts the OnCreateFromArchive body
    // (0xC1EE40) itself in this slot too (one function overriding CPrim slot 1 and IPrimSound slot 1), so
    // CResourceMgr::LoadPrimitive (kind 5) loads the sound. The names differ here, so this forwards.
    virtual int OnQueryName(void* pName, INT_PTR nContext);

    // ---- IPrimSound overrides (secondary vtable 0x00E0CA88) --------------------------------------------

    // slot 1 body (0xC1EE40; thunk 0xC1EF00, retn 8): acquire the sound device, store the base prim name,
    // copy the 0x30 descriptor (SPrimSoundDesc), create the sound buffers, prime every channel, and build
    // the 3D buffers when 3D.
    virtual int OnCreateFromArchive(const LString* pName, const void* pDesc);

    // slot 2 (0xC1ED50): recompute and apply this channel's 3D pan + frequency from the listener position.
    virtual int Update3D(int channel, float* pListener);

    // slot 3 (0xC1E670): pick/restore a free channel and start it playing (nFlags: DSBPLAY_LOOPING);
    // with a position the channel is first panned / attenuated for it (Update3D).
    virtual int Play(int nPriority, int bRestart, int nFlags, const float* pPosition);

    // slot 4 (0xC1E270): set the distance-attenuation scalar.
    virtual void SetVolumeDistanceScale(float scale);

    // slot 5 (0xC1DDA0): nonzero when a channel is playing (the OR of IsChannelPlaying).
    virtual int IsPlaying();

    // slot 6 (0xC1E280): the CPrim name (0xBC4A10 = &m_name; the thunk adjusts this back to the CPrim base).
    virtual const LString* GetName();

    // slot 7 (0xC1DE50): the DirectSound volume (attenuation) of every channel, when the volume-control
    // flag bit (0x80) is set; kept in m_desc.lVolume.
    virtual void SetAttenuation(LONG lVolume);

    // slot 8 (0xC1DC30): stop every channel buffer (when the sound device is up).
    virtual int Stop();

    // slot 9 (0xC1DBE0): true when the sound-buffer array exists.
    virtual BOOL IsValid();

    // slot 10 (0xC1DBF0): set the normalized volume, clamped to [0, 1].
    virtual void SetVolume(float v);

    // ---- non-virtual members / helpers ----------------------------------------------------------------

    // 0xC1DDE0: set the 3D minimum / maximum distance (m_desc.fMinDistance / fMaxDistance) and push it
    // to every 3D channel (when the 3D flag bit is set). (Name kept; the pair is not a stereo pan.)
    void SetPan(float left, float right);

    // 0xC1DB70: pick a not-currently-playing channel; falls back to a random channel. Returns -1 if empty.
    int PickChannel();

    // 0xC1DC90: stop one channel (vtable release). 0xC1DD00: reset one channel to its start.
    // 0xC1DD60: 1 when the channel's buffer is playing (GetStatus & DSBSTATUS_PLAYING).
    int StopChannel(int channel);
    int IsChannelPlaying(int channel);
    int ResetChannel(int channel);

    // 0xC1DFD0 / 0xC1E000: set one channel's frequency / volume (guarded by the 3D flag bits).
    int SetChannelFrequency(int channel, int value);
    int SetChannelVolume(int channel, int value);

    // 0xC1E310: create the per-channel IDirectSound3DBuffer interfaces and seed their 3D parameters.
    int CreateSound3DBuffers();

    // 0xC1E840: create the primary sound buffer (and its duplicates), then fill it with wave data.
    int CreateSoundBuffer(const LString* pName, int nLoop);

    // 0xC1EBB0: compute the 3D pan range index and the per-sample pan value from the listener geometry.
    static void Compute3DPan(float* pSelf, float* pListenerPos, int* pOutRange, DWORD* pOutPan);

    // 0xC1E460: lock the sound buffer and fill it from the wave file (looping/one-shot). Returns 1/0/<0.
    static int FillBufferWithSound(CPrimSound* pSelf, CWaveFile* pWaveFile, INT_PTR pBuffer, int loop);

    // ---- the wave file ----------------------------------------------------------------------------

    // 0xC1DA40: open the wave file into pWaveFile and validate its format against the sound flags.
    static int OpenWaveFormat(CWaveFile* pWaveFile, const LString* pName, char flags);

    // 0xC1DB10: restore a lost DirectSound buffer (DSBUFFER restore loop).
    static int RestoreBuffer(INT_PTR pBuffer);


public:
    void** m_soundBuffers;     // +0x3C
    void** m_sound3DBuffers;   // +0x40
    SPrimSoundDesc m_desc;     // +0x44  (dwFlags 0x10 = 3D, 0x40 / 0x80 = per-channel apply bits)
    int    m_durationMs;       // +0x74
    int    m_bufferBytes;      // +0x78
    float  m_volumeDistScale;  // +0x7C
    float  m_volume;           // +0x80
};

C_ASSERT(sizeof(CPrimSound)                     == 0x84);
C_ASSERT(offsetof(CPrimSound, m_soundBuffers)   == 0x3C);
C_ASSERT(offsetof(CPrimSound, m_sound3DBuffers) == 0x40);
C_ASSERT(offsetof(CPrimSound, m_desc)           == 0x44);
C_ASSERT(offsetof(CPrimSound, m_durationMs)     == 0x74);
C_ASSERT(offsetof(CPrimSound, m_volumeDistScale) == 0x7C);
C_ASSERT(offsetof(CPrimSound, m_volume)         == 0x80);
