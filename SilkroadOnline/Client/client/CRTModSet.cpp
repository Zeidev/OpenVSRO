#include "CRTModSet.h"

#include "IModData.h"       // the modifiers' source records (class id m_header, pass kind m_word1)
#include "CModDataSet.h"    // InitializeRuntimeModSet's descriptor
#include "CFxModManager.h"  // CreateRuntimeModifier / FreeRuntimeModifier (0xC797F0 / 0xC7AFE0)

// The modifier list is a real pooled LList<CRTMod*> member (see CRTModSet.h), so the original's
// intrusive-list sentinel-allocate (0xC7C0B0) / clear (0xC799F0) / node-allocate (0xC7C0D0) /
// size-bump (0xC7D3D0) thunks and the checked-iterator guards (_invalid_parameter_noinfo) are gone; the
// list manages its own nodes. The two names are pooled LString members whose construct/free/reset
// is re-inlined by the compiler, so the remaining callees are just the modifier create/release helpers (FxModManager.cpp).

namespace
{
    // The pass kinds of a modifier's source record (IModData::m_word1).
    enum
    {
        MOD_KIND_OBJECT   = 1,
        MOD_KIND_MATERIAL = 2,
    };

    // The source record a modifier was created from (CRTMod::m_field04, Initialize's param04).
    const IModData* SourceOf(const CRTMod* pModifier)
    {
        return reinterpret_cast<const IModData*>(pModifier->m_field04);
    }
}

// 0xC7C770
CRTModSet::CRTModSet()
{
    // The vftable store at +0x00 is the compiler-installed vptr. m_modifiers self-constructs empty (its
    // control block replaces the original's sentinel allocate + zero count). Both names default-construct
    // to the empty inline state (their proxy words at +0x1C/+0x38 are left untouched, as the original).
    // The original also leaves +0x14 untouched; it is not zero-filled here either.
    m_dw18 = 0;
    m_dw04 = 0;
    m_dw54 = 0;
}

// 0xC7BA00
CRTModSet::~CRTModSet()
{
    // The vftable reinstall at entry is the compiler-emitted vptr reset. EAX in the original is the
    // last sized-deallocator residue; a direct destructor call discards it (the scalar deleting thunk
    // sets EAX=this), so it is not reproduced.
    ClearModifiers();
    // Both names' heap buffers are freed by their implicit destructors (m_str1 before m_str0, reverse
    // member order), and the list's sentinel/node teardown runs in the implicit m_modifiers destructor,
    // after this body (the original's detach-all + sentinel free + per-string sized free).
}

// 0xC77DB0
void CRTModSet::SetHighPriority(int bHighPriority)
{
    if (bHighPriority)
        m_dw54 |= 1;
    else
        m_dw54 &= ~1u;
}

// 0xC7B0C0
void CRTModSet::ClearModifiers()
{
    // Release every modifier instance the list owns through the type dispatcher, then empty the list
    // (node teardown is std::list's). The original's detach-and-free second pass and its checked-iterator
    // guards collapse into clear().
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        FreeRuntimeModifier(*it);
    m_modifiers.clear();
}

// 0xC7B140
void CRTModSet::RefreshModifiers()
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        (*it)->Reserved07();
}

// 0xC7B1E0
int CRTModSet::RemoveModifierBySourceId(int nSourceId)
{
    // The nested source dereference is unchecked in the original; a null modifier/source record
    // crashes here. Preserved for fidelity.
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
    {
        if (SourceOf(*it)->m_header != (unsigned int)nSourceId)
            continue;
        FreeRuntimeModifier(*it);
        m_modifiers.erase(it);   // unlink + free the node, decrement the size
        return 1;
    }
    return 0;
}

// 0xC7B280
CRTMod* CRTModSet::FindModifier(DWORD dwClassId)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
    {
        if (SourceOf(*it)->m_header == dwClassId)
            return *it;
    }
    return NULL;
}

// 0xC7B300
void CRTModSet::SetModifierSetActive(int bActive)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        (*it)->Reserved06(bActive);
}

// 0xC7B350
void CRTModSet::BroadcastSlot2(DWORD dwMode)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        (*it)->Reserved02((int)dwMode);
}

// 0xC7B3A0
void CRTModSet::SetModifierSetValue56(DWORD dwValue)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        (*it)->Reserved14((int)dwValue);
}

// 0xC7B3F0
void CRTModSet::Reset()
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        (*it)->Reserved03();
}

// 0xC7B440
void CRTModSet::StopUnfinishedParticles()
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        (*it)->Reserved12();
}

// 0xC7B490
void CRTModSet::OnRegionShift(const D3DXVECTOR3* pOffset)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
        (*it)->Reserved13(reinterpret_cast<INT_PTR>(pOffset));
}

// 0xC7B4E0
void CRTModSet::SetRange(SCompoundMaterial* pMaterial, DWORD* pModifierFlags)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
    {
        if (SourceOf(*it)->m_word1 == MOD_KIND_OBJECT)
            (*it)->Reserved04(-1, reinterpret_cast<INT_PTR>(pMaterial), reinterpret_cast<int*>(pModifierFlags));
    }
}

// 0xC7B540
void CRTModSet::SetParameters(DWORD dwMaterialId, SCompoundMaterial* pMaterial, DWORD* pModifierFlags)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
    {
        if (SourceOf(*it)->m_word1 == MOD_KIND_MATERIAL)
            (*it)->Reserved04((int)dwMaterialId, reinterpret_cast<INT_PTR>(pMaterial), reinterpret_cast<int*>(pModifierFlags));
    }
}

// 0xC7B5A0
void CRTModSet::SetModValue(DWORD* pModifierFlags)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
    {
        if (SourceOf(*it)->m_word1 == MOD_KIND_OBJECT)
            (*it)->Reserved05(-1, reinterpret_cast<int*>(pModifierFlags));
    }
}

// 0xC7B600
void CRTModSet::SetModTrackValue(DWORD dwMaterialId, DWORD* pModifierFlags)
{
    for (LList<CRTMod*>::Type::iterator it = m_modifiers.begin(); it != m_modifiers.end(); ++it)
    {
        if (SourceOf(*it)->m_word1 == MOD_KIND_MATERIAL)
            (*it)->Reserved05((int)dwMaterialId, reinterpret_cast<int*>(pModifierFlags));
    }
}

// 0xC7CB00
void CRTModSet::SetNameAndType(const LString* pName, DWORD dwValue)
{
    m_str0.assign(*pName, 0, LString::npos);
    m_dw18 = dwValue;
}

// 0xC7E760
CRTMod* CRTModSet::CreateAndAttachModifier(INT_PTR nInitArg0, int nInitArg1, INT_PTR pDescriptor)
{
    const IModData* pSource = reinterpret_cast<const IModData*>(pDescriptor);
    CRTMod* pModifier = CreateRuntimeModifier(pSource->m_header, pSource);
    if (!pModifier)
        return NULL;

    // Slot 1: (the set, nInitArg0, nInitArg1, the descriptor, the context).
    if (!pModifier->Initialize(reinterpret_cast<INT_PTR>(this), nInitArg0, nInitArg1, pDescriptor, (int)m_dw14Context))
    {
        FreeRuntimeModifier(pModifier);
        return NULL;
    }

    // push_back links the node at the tail, exactly where the original inserted it before the sentinel.
    // A failed node allocation releases the modifier.
    try
    {
        m_modifiers.push_back(pModifier);
    }
    catch (...)
    {
        FreeRuntimeModifier(pModifier);
        throw;
    }
    return pModifier;
}

// 0xC7EB90
int CRTModSet::InitializeRuntimeModSet(CCompoundObj* pOwner, DWORD dwKey, const CModDataSet* pDesc)
{
    m_dw04 = dwKey;
    m_dw14Context = (pDesc->m_flags & 2) >> 1;   // 0xC02D70
    for (CModDataSet::ModMap::const_iterator it = pDesc->m_mods.begin(); it != pDesc->m_mods.end(); ++it)
        CreateAndAttachModifier(reinterpret_cast<INT_PTR>(pOwner), (int)dwKey, reinterpret_cast<INT_PTR>(it->second));
    return 1;
}
