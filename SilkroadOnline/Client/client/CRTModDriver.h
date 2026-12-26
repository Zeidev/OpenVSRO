#pragma once

#include <windows.h>
#include <d3dx9math.h>    // D3DXVECTOR3 (OnRegionShift)
#include <stddef.h>          // offsetof
#include "BSLib/PoolStl.h"   // LList / LVector / LMap / LString : the client's pooled (allocator_nonthread) STL
#include "CRTModSet.h"       // CRTModSet (ported); the elements of every container here are CRTModSet*

// CRTModDriver (RTTI .?AVCRTModDriver@@, vftable 0xE0DAD4). Pool CMemPool<0x5330303030350000,
// CRTModDriver,1000,1>. One of these lives inside every CCompoundObj (at CCompoundObj+0x110, created by
// CCompoundObj::CreateModDriver 0xC2A060, which calls SetModDriverSources(this+0xFC, *(this+0xF8))).
//
// Despite the "CRTMod" prefix it is NOT a render modifier - it has no CRTMod base and no Render path.
// It is the per-compound-object "named modifier-set activation" manager:
//   * m_namedValues maps a modifier-set name (e.g. "!prog_modset") to an integer value.
//   * When a name is activated it asks every palette owned by the FX source (CFxModManager) for the
//     CRTModSet* registered under that name, stamps name+value onto the set, activates it and keeps it
//     in m_activeSets (high-priority sets at the front).
//   * m_aniSets caches the CRTModSet*s currently driven by the animation mixer so a value change can be
//     broadcast to them too (rebuilt from the mixer on demand).
//
// The three containers are the real pooled STL types, so their inlined construct/destruct/insert/erase
// machinery (the ~21 std:: template thunks in the dump) is re-inlined by the compiler and never written
// by hand.

// CFxModManager, CRTModPalette and CAniMixer are ported; the driver calls their real members.
#include "CFxModManager.h"   // brings the real CFxModManager and CRTModPalette
class CAniMixer;            // the animation mixer, *(CCompoundObj+0xF8)
struct SCompoundMaterial;    // CCompoundObj.h: the model's D3DMATERIAL9-shaped material (CCompoundObj+0x04)

class CRTModDriver
{
public:
    // 0xC47520: install vftable, default-construct the three containers (the original's sentinel/head
    // node allocations), null the two source pointers.
    CRTModDriver();

    // 0xC47110: Clear() then the implicit container teardown. Slot 0 is the scalar-deleting destructor
    // 0xC475C0 (compiler-generated: ~CRTModDriver(); if(flags&1) free(this)).
    virtual ~CRTModDriver();

    // 0xC437B0: store the two FX / animation sources; always returns TRUE.
    BOOL SetModDriverSources(CFxModManager* pModSource, CAniMixer* pAniMixer);

    // 0xC475E0: m_namedValues[name]=value, then across every palette find the set named `name`, stamp
    // name+value, and (unless it is already active) activate it into m_activeSets.
    BOOL ActivateModSet(const LString& name, DWORD value);

    // 0xC47810: ask the FX source to create the program modifier, then ActivateModSet("!prog_modset",0).
    BOOL ActivateProgramModSet(DWORD id, DWORD_PTR param);

    // 0xC465D0: if no palette owns `id` return FALSE; else, when the FX source removed it as a program
    // modifier return TRUE, otherwise unlink its set from m_activeSets and DeactivateModSet("!prog_modset").
    BOOL DeactivateProgramModSet(DWORD id, DWORD param);

    // 0xC46130: erase `name` from m_namedValues (FALSE if absent); then across every palette deactivate
    // the set named `name` and drop it from m_activeSets. Returns TRUE.
    BOOL DeactivateModSet(const LString& name);

    // 0xC46580: m_activeSets.clear(); m_aniSets.clear(); ClearNamedModSets(). Called by the destructor.
    void Clear();

    // 0xC45FA0: for every named set, deactivate it on every palette and drop it from m_activeSets, then
    // empty m_namedValues. (Index lists it under owner "free"; it is really a CRTModDriver member.)
    void ClearNamedModSets();

    // 0xC46AB0: rebuild m_activeSets - first every palette's active program set, then re-apply every
    // (name,value) in m_namedValues across every palette.
    void ReactivateAllModSets();

    // 0xC44F40: for every set in m_activeSets and m_aniSets whose id matches, push the 56-slot value.
    void SetNamedModsValue(DWORD id, DWORD value);

    // 0xC47380: RebuildAniSets(), then pass the region-change offset to every set in m_activeSets and
    // m_aniSets (CCompoundObj::OnRegionShift).
    void OnRegionShift(const D3DXVECTOR3* pOffset);

    // 0xC471E0: m_aniSets.clear(); for each of the mixer's two ani-type lists, push each entry's set.
    void RebuildAniSets();

    // 0xC472E0: sibling of OnRegionShift (same 158-byte shape); RebuildAniSets() then the C7B350 value
    // walk over m_activeSets. Called from CCompoundObj::Update. (Index owner "free"; a CRTModDriver member.)
    void RefreshActiveMods(DWORD mode);

    // The render-pass hooks CObjRendererVS calls around a geometry (dwSetId = the geometry's key in the
    // model) and around each of its materials. Each one forwards to every set in m_activeSets and
    // m_aniSets whose id (+0x04) is dwSetId; the sets pass it on to their modifiers, which may change the
    // pass's modifier flags (*pModifierFlags).
    // 0xC44FF0: reset every set's modifiers (after the model is drawn).
    void ResetModifiers();
    // 0xC45080 (CCompoundObj::Update while the object is not updated): every set's
    // StopUnfinishedParticles.
    void StopUnfinishedParticles();
    // 0xC45110: before a geometry (RenderObjects): the model's material and the pass flags.
    void SetModifierRange(DWORD dwSetId, SCompoundMaterial* pMaterial, DWORD* pModifierFlags);
    // 0xC452B0: after a geometry (RenderObjects).
    void SetModifierValue(DWORD dwSetId, DWORD* pModifierFlags);
    // 0xC451E0: before one material of a geometry (the mesh passes).
    void SetModifierParameters(DWORD dwSetId, DWORD dwMaterialId, SCompoundMaterial* pMaterial,
                               DWORD* pModifierFlags);
    // 0xC45360: after one material of a geometry (the mesh passes).
    void SetModifierValues(DWORD dwSetId, DWORD dwMaterialId, DWORD* pModifierFlags);

public:
    // Exact byte layout. The polymorphic vptr occupies +0x00, so the first declared member is at +0x04.
    LList<CRTModSet*>::Type    m_activeSets;   // +0x04  active sets (12B: proxy, head +0x08, size +0x0C)
    LVector<CRTModSet*>::Type  m_aniSets;      // +0x10  sets driven by the mixer (16B: proxy, first +0x14, last +0x18, end +0x1C)
    LMap<LString, DWORD>::Type m_namedValues;  // +0x20  name -> value (12B: proxy, head +0x24, size +0x28; 48B nodes)
    CFxModManager*             m_pModSource;   // +0x2C  FX source (CCompoundObj+0xFC)
    CAniMixer*                 m_pAniMixer;    // +0x30  animation mixer (*(CCompoundObj+0xF8))
};

C_ASSERT(sizeof(CRTModDriver) == 0x34);
C_ASSERT(offsetof(CRTModDriver, m_activeSets)  == 0x04);
C_ASSERT(offsetof(CRTModDriver, m_aniSets)     == 0x10);
C_ASSERT(offsetof(CRTModDriver, m_namedValues) == 0x20);
C_ASSERT(offsetof(CRTModDriver, m_pModSource)  == 0x2C);
C_ASSERT(offsetof(CRTModDriver, m_pAniMixer)   == 0x30);
C_ASSERT(sizeof(LList<CRTModSet*>::Type)    == 12);
C_ASSERT(sizeof(LVector<CRTModSet*>::Type)  == 16);
C_ASSERT(sizeof(LMap<LString, DWORD>::Type) == 12);
C_ASSERT(sizeof(LMap<LString, DWORD>::Type::value_type) == 32);   // 28 (LString) + 4 (DWORD)
