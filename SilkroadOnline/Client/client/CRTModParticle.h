#pragma once

#include "CRTMod.h"
#include "EngineCommon/MemPool.h"   // CMemPool (g_modParticlePool)
#include "CEffectParticle.h"   // the pooled per-source particle entry element (real ported ctor/dtor/type)
#include "BSLib/PoolStl.h"     // LVector (pooled std::vector)

// CRTModParticle (RTTI .?AVCRTModParticle@@; vftable 0xE0E524) : public CRTMod.
//
// The front of the particle render-modifier subsystem. On top of the 0x40-byte CRTMod base it owns one
// pooled vector of CEffectParticle* "entries" (one entry per source keyframe). Every overridden vtable
// slot walks that vector and forwards to the matching per-entry operation; the destructor destroys the
// pooled entries then releases the vector storage. sizeof 0x50.
//
// The entry behaviour (CEffectParticle's per-entry particle methods, which the index files under this
// module and which are NOT declared in CEffectParticle.h) is ported in CRTModParticle.cpp against a
// readable field-named view of the 0xD0 entry object; the foreign particle-effect runtime referenced at
// entry+0x54, the effect descriptor it is built from, and the shared render context (0x1112FB0) are
// modelled there as typed views reached through named __thiscall vtable thunks / accessor externs.
//
// Virtual slot map (overrides of CRTMod's reserved slots; base signatures are kept, semantic meaning in
// the .cpp): slot1 Initialize, slot2 Reserved02=Tick, slot3 Reserved03=RenderEntries, slot6
// Reserved06=ApplyOwnerEnabled, slot7 Reserved07=ReleaseDisabledEntries, slot8 Reserved08=NotifyEntry,
// slot9 Reserved09=RegisterEntries, slot10 Reserved10=ReleaseActiveUnattached, slot12
// Reserved12=StopUnfinishedEntries, slot13 Reserved13=ForwardRuntime, slot14 Reserved14=SetRuntimeValue.
// Slots 4, 5 and 11 are not overridden (no seed) and keep the base CRTMod bodies.

class CRTModParticle : public CRTMod
{
public:
    CRTModParticle();                 // 0xC779C0
    // real dtor 0xC77140; the vtable slot 0 scalar-deleting thunk is 0xC771D0.
    virtual ~CRTModParticle();

    // slot 1 (0xC77A20): base-init, then build one entry per ModDataParticle keyframe and (optionally)
    // enable them. Returns 1 on success, 0 on the first entry-init failure.
    virtual int Initialize(INT_PTR param0C, INT_PTR context08, int param10, INT_PTR param04, int param14);

    // slot 2 (0xC76B70): threshold-gated per-entry delay tick (forward delta to every entry).
    virtual int Reserved02(int delta);
    // slot 3 (0xC76BE0): threshold-gated per-entry render.
    virtual int Reserved03();
    // slot 6 (0xC76C40): push the owner enable/disable state onto every entry.
    virtual int Reserved06(int);
    // slot 7 (0xC76A90): release every entry that has become disabled.
    virtual int Reserved07();
    // slot 8 (0xC76470): threshold-gated, bounds-checked per-index notify (returns the entry notify).
    virtual int Reserved08(int index);
    // slot 9 (0xC778A0): register {entry.registryKey, this, entryIndex} for every entry into the
    // external registry tree passed as the argument.
    virtual int Reserved09(CRTModRegistry* pRegistry);
    // slot 10 (0xC76AF0): threshold-gated; release/detach every active, unattached entry.
    virtual int Reserved10();
    // slot 12 (0xC76CB0): stop every entry whose runtime is not already finished.
    virtual int Reserved12();
    // slot 13 (0xC76D80): forward an argument to every entry's runtime.
    virtual int Reserved13(INT_PTR argument);
    // slot 14 (0xC76D20): push a runtime value onto every entry.
    virtual int Reserved14(int value);

    // 0xC77CA0 (non-virtual): build a single runtime particle effect directly, notify it and append it.
    int CreateParticleRuntimeEffect(int selector, const LString* effect, const LString* attachment,
                                    const float* xyz, int enabled, float scale, unsigned int delay);
    // 0xC76F40 (non-virtual): pool-destroy every live entry, then clear the pointer vector (keeps capacity).
    void DestroyEntries();

public:
    // +0x40: proxy +0x40, first +0x44, last +0x48, end +0x4C (this+16..19 in the original dwords).
    LVector<CEffectParticle*>::Type m_entries;
};

C_ASSERT(offsetof(CRTModParticle, m_entries) == 0x40);
C_ASSERT(sizeof(CRTModParticle) == 0x50);

// 0x11149E8 ("S00013"; defined in CRTModParticle.cpp): the pool of the compound objects' particle
// modifiers (CCompoundObj::m_paletteModifiers; New 0xC28360).
extern CMemPool<0x5330303031330000ui64, CRTModParticle, 1000, 1> g_modParticlePool;
