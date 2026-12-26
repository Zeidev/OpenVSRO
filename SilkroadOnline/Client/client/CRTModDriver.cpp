#include "CRTModDriver.h"
#include "CAniMixer.h"     // the animation mixer (its animation-type lists)
#include "CRTAnimation.h"

// --------------------------------------------------------------------------------------------------
// CFxModManager, CRTModPalette, CAniMixer and CRTModSet are ported; the driver calls their real members.
// --------------------------------------------------------------------------------------------------

// Name of the implicit "program modifier" set (12 chars).
static const char PROG_MODSET_NAME[] = "!prog_modset";

// --------------------------------------------------------------------------------------------------

// 0xC47520
CRTModDriver::CRTModDriver()
{
    // The vptr store and the three container allocations (list sentinel, tree head) are the compiler-
    // emitted member construction; only the two source pointers are explicitly nulled.
    m_pModSource = NULL;
    m_pAniMixer = NULL;
}

// 0xC47110
CRTModDriver::~CRTModDriver()
{
    Clear();
    // m_namedValues, m_aniSets and m_activeSets tear themselves down here (compiler-generated reverse
    // member destruction), matching the original's inlined tree/vector/list teardown.
}

// 0xC437B0
BOOL CRTModDriver::SetModDriverSources(CFxModManager* pModSource, CAniMixer* pAniMixer)
{
    m_pModSource = pModSource;
    m_pAniMixer = pAniMixer;
    return TRUE;
}

// 0xC475E0
BOOL CRTModDriver::ActivateModSet(const LString& name, DWORD value)
{
    m_namedValues[name] = value;

    LMap<DWORD, CRTModPalette*>::Type& palettes = m_pModSource->m_palettes;
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
    {
        CRTModSet* pSet = it->second->FindModSet(name);
        if (!pSet)
            continue;

        pSet->SetNameAndType(&name, value);

        // If this set is already active the original returns here, so later palettes are not visited.
        bool bAlreadyActive = false;
        for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        {
            if (*active == pSet)
            {
                bAlreadyActive = true;
                break;
            }
        }
        if (bAlreadyActive)
            return TRUE;

        pSet->RefreshModifiers();
        pSet->SetModifierSetActive(1);
        if (pSet->IsHighPriority())
            m_activeSets.push_front(pSet);
        else
            m_activeSets.push_back(pSet);
    }
    return TRUE;
}

// 0xC47810
BOOL CRTModDriver::ActivateProgramModSet(DWORD id, DWORD_PTR param)
{
    m_pModSource->CreateProgramModifier(id, param);
    LString name(PROG_MODSET_NAME, 12);
    return ActivateModSet(name, 0);
}

// 0xC465D0
BOOL CRTModDriver::DeactivateProgramModSet(DWORD id, DWORD param)
{
    CRTModPalette* pPalette = m_pModSource->FindPalette(id);
    if (!pPalette)
        return FALSE;

    LString name(PROG_MODSET_NAME, 12);
    CRTModSet* pSet = pPalette->FindModSet(name);

    // If the FX manager owned it as a program modifier and removed it, we are done.
    if (m_pModSource->RemoveProgramModifier(id, param))
        return TRUE;

    // Otherwise unlink the set from m_activeSets and deactivate it by name.
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if (*active == pSet)
        {
            m_activeSets.erase(active);
            break;
        }
    }
    return DeactivateModSet(name);
}

// 0xC46130
BOOL CRTModDriver::DeactivateModSet(const LString& name)
{
    LMap<LString, DWORD>::Type::iterator found = m_namedValues.find(name);
    if (found == m_namedValues.end())
        return FALSE;
    m_namedValues.erase(found);

    LMap<DWORD, CRTModPalette*>::Type& palettes = m_pModSource->m_palettes;
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
    {
        CRTModSet* pSet = it->second->FindModSet(name);
        if (!pSet)
            continue;
        pSet->RefreshModifiers();
        for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        {
            if (*active == pSet)
            {
                m_activeSets.erase(active);
                break;
            }
        }
    }
    return TRUE;
}

// 0xC46580
void CRTModDriver::Clear()
{
    m_activeSets.clear();
    m_aniSets.clear();
    ClearNamedModSets();
}

// 0xC45FA0
void CRTModDriver::ClearNamedModSets()
{
    LMap<DWORD, CRTModPalette*>::Type& palettes = m_pModSource->m_palettes;
    for (LMap<LString, DWORD>::Type::iterator named = m_namedValues.begin(); named != m_namedValues.end(); ++named)
    {
        const LString& name = named->first;
        for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
        {
            CRTModSet* pSet = it->second->FindModSet(name);
            if (!pSet)
                continue;
            pSet->RefreshModifiers();
            for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
            {
                if (*active == pSet)
                {
                    m_activeSets.erase(active);
                    break;
                }
            }
        }
    }
    m_namedValues.clear();
}

// 0xC46AB0
void CRTModDriver::ReactivateAllModSets()
{
    m_activeSets.clear();

    LMap<DWORD, CRTModPalette*>::Type& palettes = m_pModSource->m_palettes;

    // 1. Re-add each palette's current active (program) set.
    for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
    {
        CRTModSet* pSet = m_pModSource->GetActiveSet(it->first);
        if (pSet)
        {
            pSet->RefreshModifiers();
            m_activeSets.push_back(pSet);
        }
    }

    // 2. Re-apply every named value across every palette.
    for (LMap<LString, DWORD>::Type::iterator named = m_namedValues.begin(); named != m_namedValues.end(); ++named)
    {
        const LString& name = named->first;
        DWORD value = named->second;
        for (LMap<DWORD, CRTModPalette*>::Type::iterator it = palettes.begin(); it != palettes.end(); ++it)
        {
            CRTModSet* pSet = it->second->FindModSet(name);
            if (!pSet)
                continue;
            pSet->SetNameAndType(&name, value);
            pSet->RefreshModifiers();
            if (pSet->IsHighPriority())
                m_activeSets.push_front(pSet);
            else
                m_activeSets.push_back(pSet);
        }
    }
}

// 0xC44F40
void CRTModDriver::SetNamedModsValue(DWORD id, DWORD value)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        CRTModSet* pSet = *active;
        if (pSet->m_dw04 == id)                 // CRTModSet+0x04 = the set id
            pSet->SetModifierSetValue56(value);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        CRTModSet* pSet = *ani;
        if (pSet->m_dw04 == id)
            pSet->SetModifierSetValue56(value);
    }
}

// 0xC47380
void CRTModDriver::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    RebuildAniSets();
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        (*active)->OnRegionShift(pOffset);
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
        (*ani)->OnRegionShift(pOffset);
}

// 0xC472E0
void CRTModDriver::RefreshActiveMods(DWORD mode)
{
    RebuildAniSets();
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        (*active)->BroadcastSlot2(mode);
}

// 0xC471E0
void CRTModDriver::RebuildAniSets()
{
    m_aniSets.clear();
    if (!m_pAniMixer)
        return;

    for (int nAniType = 0; nAniType < 2; ++nAniType)
    {
        CAniMixer::AnimationList& entries = *m_pAniMixer->GetAniTypeList(nAniType);   // 0xC52A30
        for (CAniMixer::AnimationList::iterator entry = entries.begin(); entry != entries.end(); ++entry)
        {
            // The animation's modifier set (CRTAnimation +0x44).
            CRTModSet* pSet = (*entry)->m_modSet;
            if (pSet)
                m_aniSets.push_back(pSet);
        }
    }
}

// ---- the render-pass hooks (CObjRendererVS) ------------------------------------------------------

// 0xC44FF0
void CRTModDriver::ResetModifiers()
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        (*active)->Reset();
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
        (*ani)->Reset();
}

// 0xC45080
void CRTModDriver::StopUnfinishedParticles()
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
        (*active)->StopUnfinishedParticles();
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
        (*ani)->StopUnfinishedParticles();
}

// 0xC45110
void CRTModDriver::SetModifierRange(DWORD dwSetId, SCompoundMaterial* pMaterial, DWORD* pModifierFlags)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if ((*active)->m_dw04 == dwSetId)
            (*active)->SetRange(pMaterial, pModifierFlags);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        if ((*ani)->m_dw04 == dwSetId)
            (*ani)->SetRange(pMaterial, pModifierFlags);
    }
}

// 0xC452B0
void CRTModDriver::SetModifierValue(DWORD dwSetId, DWORD* pModifierFlags)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if ((*active)->m_dw04 == dwSetId)
            (*active)->SetModValue(pModifierFlags);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        if ((*ani)->m_dw04 == dwSetId)
            (*ani)->SetModValue(pModifierFlags);
    }
}

// 0xC451E0
void CRTModDriver::SetModifierParameters(DWORD dwSetId, DWORD dwMaterialId, SCompoundMaterial* pMaterial,
                                         DWORD* pModifierFlags)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if ((*active)->m_dw04 == dwSetId)
            (*active)->SetParameters(dwMaterialId, pMaterial, pModifierFlags);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        if ((*ani)->m_dw04 == dwSetId)
            (*ani)->SetParameters(dwMaterialId, pMaterial, pModifierFlags);
    }
}

// 0xC45360
void CRTModDriver::SetModifierValues(DWORD dwSetId, DWORD dwMaterialId, DWORD* pModifierFlags)
{
    for (LList<CRTModSet*>::Type::iterator active = m_activeSets.begin(); active != m_activeSets.end(); ++active)
    {
        if ((*active)->m_dw04 == dwSetId)
            (*active)->SetModTrackValue(dwMaterialId, pModifierFlags);
    }
    for (LVector<CRTModSet*>::Type::iterator ani = m_aniSets.begin(); ani != m_aniSets.end(); ++ani)
    {
        if ((*ani)->m_dw04 == dwSetId)
            (*ani)->SetModTrackValue(dwMaterialId, pModifierFlags);
    }
}
