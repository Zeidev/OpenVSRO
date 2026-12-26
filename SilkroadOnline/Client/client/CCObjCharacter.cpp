#include "CCObjCharacter.h"
#include <stdlib.h>                       // free
#include <string.h>                       // memset
#include <new>                            // ::operator new
#include "BSLib/BSDebug.h"                // BS_ASSERT_DIALOG
#include "AnimationSetNames.h"            // g_aAnimationSetNames
#include "ICompoundObj.h"                 // the engine model
#include "IResourceMgr.h"                 // AcquireResourceObject / ReleaseResourceObject
#include "CGlobalObj.h"                   // g_GlobalObj (0x01112FB0): its resource manager
#include "CICharactor.h"                  // the owner (states, ride, override ref object)
#include "CDataManager.h"                 // CharacterVisualChange::CDataManager (the visual-change table)
#include "CDataManagerCore.h"
#include "CGame.h"                        // g_Game.m_settings
#include "CICUser.h"                      // GetEquipSlotFromTypeId (0x9DB5E0)
#include "StringConvert.h"                // WideToLString
#include "TypeID.h"                       // STypeID
#include "GlobalEffectManager.h"         // g_GlobalEffectManager: the item glow / palette effect tables
#include "SItemOptionVariantRecord.h"
#include "SItemTypeNumberRecord.h"
#include "Data/RefShopLookups.h"          // g_GlobalDataManager, SItemRecord
#include "Data/CCharacterData.h"          // CCharacterData / SCharacterRecord
#include "Data/SObjectDefinition.h"
#include "SRefSetItemGroup.h"              // CountEquipSlots (0x9733C0)

// --- foreign globals --------------------------------------------------------------------------------


// 0x00EC64B0
const float CCObjCharacter::s_afBodyScales[CCObjCharacter::BODY_SHAPE_COUNT] = { 0.94f, 0.97f, 1.0f, 1.03f, 1.06f };

namespace
{
    // A bone scaled by the height level: fMin at level 0, 1.0 at level 2, fMax at level 4.
    struct SBoneScaleRange
    {
        BYTE  byBone;        // +0x00 ICompoundObj::SetIndexedNodeWeight index; 38 ends the table
        BYTE  abPad01[3];    // +0x01
        float fMin;          // +0x04
        float fMax;          // +0x08
    };
    C_ASSERT(sizeof(SBoneScaleRange) == 0x0C);

    const BYTE kBoneTableEnd = 38;

    // 0x00EC64C8: the bones of a model whose ICompoundObj::GetResourceInfoFlags is 0.
    const SBoneScaleRange s_aBoneScales[] =
    {
        {  2, { 0 }, 0.88f, 1.10f }, {  3, { 0 }, 0.95f, 1.11f }, {  8, { 0 }, 0.92f, 1.20f },
        { 19, { 0 }, 0.92f, 1.20f }, { 29, { 0 }, 0.90f, 1.15f }, { 33, { 0 }, 0.90f, 1.15f },
        {  1, { 0 }, 0.90f, 1.00f }, { kBoneTableEnd, { 0 }, 0.0f, 0.0f }
    };
    // 0x00EC6528: the bones of the other models.
    const SBoneScaleRange s_aBoneScalesFlagged[] =
    {
        {  2, { 0 }, 0.95f, 1.10f }, {  3, { 0 }, 0.95f, 1.00f }, {  8, { 0 }, 0.95f, 1.15f },
        { 19, { 0 }, 0.95f, 1.15f }, { 29, { 0 }, 0.90f, 1.15f }, { 33, { 0 }, 0.90f, 1.15f },
        {  1, { 0 }, 0.90f, 1.08f }, { 37, { 0 }, 0.80f, 1.18f }, { kBoneTableEnd, { 0 }, 0.0f, 0.0f }
    };

    // The owner's stance states a new animation set must re-enter (one bit each in m_wActiveStates).
    const int s_aWeaponSetStates[] = { 9, 3, 6 };
    const int s_aVisualSetStates[] = { 9, 3, 6, 7, 15 };

    // Leave the active states of the list; the mask of those that were active.
    WORD LeaveStates(CICharactor* pOwner, const int* pStates, int nCount)
    {
        WORD wLeft = 0;
        for (int i = 0; i < nCount; ++i)
        {
            const WORD wBit = (WORD)(1 << pStates[i]);
            if (pOwner->m_wActiveStates & wBit)
            {
                pOwner->ClearState(pStates[i]);
                wLeft |= wBit;
            }
        }
        return wLeft;
    }

    // Enter again the states of the list that LeaveStates left.
    void ReenterStates(CICharactor* pOwner, const int* pStates, int nCount, WORD wLeft)
    {
        for (int i = 0; i < nCount; ++i)
        {
            if (wLeft & (1 << pStates[i]))
                pOwner->TryEnterState((BYTE)pStates[i], 0);
        }
    }
}

// 0x00EC6280: the animation-set names (static initialiser 0xD77650; entries 17..19 stay empty).
LString g_aAnimationSetNames[ANIMSET_COUNT] =
{
    "default", "sword", "spear", "bow", "cart", "onehand_staff", "onehand_sword", "twohand_sword",
    "dagger", "dual_axe", "harf", "twohand_staff", "onehand_staff", "avatar_wing", "avatar_nasrun1",
    "avatar_nasrun2", "avatar_nasrun3", "", "", ""
};

// 0xA5B300
const LString* FindAnimationSetByName(const LString* pstrName)
{
    for (int i = 0; i < ANIMSET_COUNT; ++i)
    {
        if (g_aAnimationSetNames[i] == *pstrName)
            return &g_aAnimationSetNames[i];
    }
    return NULL;
}

// 0xA5A7D0
const LString* GetWeaponAnimationSet(WORD wTypeBits, BYTE byCountry)
{
    switch (wTypeBits >> 11)   // TypeID4 of the weapon
    {
    case 2:
    case 3:
        return &g_aAnimationSetNames[ANIMSET_SWORD];
    case 4:
    case 5:
        return &g_aAnimationSetNames[ANIMSET_SPEAR];
    case 6:
    case 12:
        return &g_aAnimationSetNames[ANIMSET_BOW];
    case 7:
        return &g_aAnimationSetNames[ANIMSET_ONEHAND_SWORD];
    case 8:
        return &g_aAnimationSetNames[ANIMSET_TWOHAND_SWORD];
    case 9:
        return &g_aAnimationSetNames[ANIMSET_DUAL_AXE];
    case 10:
        return &g_aAnimationSetNames[ANIMSET_DARK_STAFF];
    case 11:
        return &g_aAnimationSetNames[ANIMSET_TWOHAND_STAFF];
    case 13:
        return &g_aAnimationSetNames[ANIMSET_DAGGER];
    case 14:
        return &g_aAnimationSetNames[ANIMSET_HARP];
    case 15:
        return &g_aAnimationSetNames[ANIMSET_ONEHAND_STAFF];
    case 16:
        return byCountry == 1 ? &g_aAnimationSetNames[ANIMSET_ONEHAND_SWORD] : &g_aAnimationSetNames[ANIMSET_SWORD];
    default:
        return NULL;
    }
}

// 0xA5B7E0
void ApplyBodyHeightScales(ICompoundObj* pModel, float fLevel, int bForce)
{
    if (!bForce && fLevel == 2.0f)
        return;
    if (fLevel < 0.0f)
        fLevel = 0.0f;
    else if (fLevel > 4.0f)
        fLevel = 4.0f;

    const SBoneScaleRange* pBone = pModel->GetResourceInfoFlags() ? s_aBoneScalesFlagged : s_aBoneScales;
    for (; pBone->byBone != kBoneTableEnd; ++pBone)
    {
        float fScale;
        if (fLevel >= 2.0f)
            fScale = (pBone->fMax - 1.0f) * ((fLevel - 2.0f) * 0.5f) + 1.0f;
        else
            fScale = (1.0f - pBone->fMin) * (fLevel * 0.5f) + pBone->fMin;
        pModel->SetIndexedNodeWeight(pBone->byBone, fScale);
    }
}

// 0xA61C90
CCObjCharacter::CCObjCharacter(CICharactor* pOwner)
    : m_nSelectedAttachment(-1),
      m_pVisualAnimationSet(NULL),
      m_pAnimationSetName(NULL),
      m_pAppliedVisualAnimationSet(NULL)
{
    m_pOwner = pOwner;
    memset(m_slots, 0, sizeof(m_slots));
    memset(m_slotsTransformed, 0, sizeof(m_slotsTransformed));
    m_dwUnknown12C = 0;
    m_dwUnknown130 = 0;
    ResetAnimationResource();
    ResetVisualMask();
    m_bSetComplete       = 0;
    m_bSetModelsApplied  = 0;
    m_bSetModelsRestored = 0;
}

// 0xA615F0 (scalar deleting destructor 0xA61EC0). The set trackers of m_mapEquipSets are not freed.
CCObjCharacter::~CCObjCharacter()
{
}

// 0xA5CF90
void CCObjCharacter::ResetAnimationResource()
{
    CCObjAnimation::ResetAnimationResource();
    m_byBodyShape = 0xFF;
    m_mapEquipVisuals.clear();
    for (int i = 0; i < DEFAULT_WEAR_NUM; ++i)
    {
        m_defaultWear[i].pResource = NULL;
        m_defaultWear[i].nResource = 0;
    }
    m_dwUnknown12C        = 0;
    m_dwUnknown130        = 0;
    m_bFortressAppearance = 0;
    m_nFortressResource   = 0;
    m_nFortressVisualId   = -1;
}

// 0xA5B900
// The original body is a jmp to the base slot (0xA5B520): resolve the record and load its model file.
void CCObjCharacter::LoadCharacterAnimationResource(DWORD dwRefObjId, int nFlags)
{
    CCObjAnimation::LoadCharacterAnimationResource(dwRefObjId, nFlags);
}

// 0xA5FAF0
void* CCObjCharacter::PlayDefaultAnimation(int nIndex, DWORD dwMode, DWORD dwParam5, DWORD dwFlags, float fBlend,
                                           float fRange)
{
    if (nIndex >= 0 && (nIndex <= 1 || nIndex == 7))
        UpdateEquipmentAnimations(nIndex);
    if (m_pAppliedVisualAnimationSet && m_pOwner && !m_pOwner->GetRideObject())
    {
        void* pHandle = PlayNamedAnimation(const_cast<LString*>(m_pAppliedVisualAnimationSet), nIndex, dwMode,
                                           dwParam5, dwFlags, fBlend, fRange);
        if (pHandle)
            return pHandle;
    }
    return PlayNamedAnimationWithFallback(const_cast<LString*>(GetAnimationSetName()), nIndex, dwMode, dwParam5,
                                          dwFlags, fBlend, fRange);
}

// 0xA5E190
int CCObjCharacter::FindDefaultAnimation(int nIndex, DWORD dwParam)
{
    UpdateEquipmentAnimations(0);
    if (m_pAppliedVisualAnimationSet && m_pOwner && !m_pOwner->GetRideObject())
    {
        int nResult = SetAnimationOnHandle(const_cast<LString*>(m_pAppliedVisualAnimationSet), nIndex, dwParam, 1);
        if (nResult)
            return nResult;
    }
    return SetAnimationOnHandle(const_cast<LString*>(GetAnimationSetName()), nIndex, dwParam, 0);
}

// 0xA5C9F0
void CCObjCharacter::SetDefaultAnimationSpeed(int nIndex, float fWeight)
{
    SetNamedAnimationSpeed(const_cast<LString*>(GetAnimationSetName()), nIndex, fWeight);
}

// 0xA5BCD0
void CCObjCharacter::OnAnimationPlay(LString* pName, int nIndex)
{
    if (m_pOwner)
        m_pOwner->ApplyActionFlagRule(2, 0, 0, pName, nIndex, 0, 0);
    CCObjAnimation::OnAnimationPlay(pName, nIndex);
}

// 0xA61C60
void CCObjCharacter::RefreshAnimation()
{
    UpdateWeaponAnimationSet();
    RebuildEquipmentVisuals();
    CCObjAnimation::RefreshAnimation();
    SetAnimationBlendTime(1, 0.0f);
}

// 0xA5B910
float CCObjCharacter::GetBodyScale() const
{
    if (m_byBodyShape == 0xFF)
        return 0.0f;
    int nPreset = m_byBodyShape & 0xF;
    if (nPreset >= 5)
        nPreset = 0;    // as SetBodyShape
    return s_afBodyScales[nPreset];
}

// 0xA5B960
void CCObjCharacter::SetBodyShape(BYTE byShape, int bForce)
{
    m_byBodyShape = byShape;
    if (byShape == 0xFF)
        return;
    BYTE byScale  = byShape & 0xF;
    BYTE byHeight = byShape >> 4;
    if (byScale >= 5)
        byScale = 0;
    if (byHeight >= 8)
        byHeight = 0;
    if (m_pAnim)
    {
        m_pAnim->SetAnimationSpeed(s_afBodyScales[byScale]);    // slot 9: the uniform model scale
        ApplyBodyHeightScales(m_pAnim, (float)byHeight, bForce);
    }
}

// 0xA5BA70
BOOL CCObjCharacter::IsTransformed() const
{
    return m_pOwner && m_pOwner->GetOverrideReferenceId() != 0;
}

// 0xA5BE70
BOOL CCObjCharacter::IsRiding() const
{
    return m_pOwner && m_pOwner->GetRideObject();
}

// 0xA5C630
BOOL CCObjCharacter::IsOwnerPlayerCharacter() const
{
    if (!m_pOwner)
        return FALSE;
    STypeID type = g_GlobalDataManager.GetTIDFromObjectID(m_pOwner->m_dwRefObjId);
    return type.Bionic() && type.GetTID1() == 1 && type.GetTID2() == 1;
}

// 0xA5BB50
DWORD CCObjCharacter::GetEquipItemId(UINT nSlot) const
{
    BS_ASSERT_DIALOG(nSlot < EQUIP_VISUAL_COUNT);
    return m_slots[nSlot].dwItemId;
}

// 0xA5BB90
BYTE CCObjCharacter::GetEquipPlus(UINT nSlot) const
{
    BS_ASSERT_DIALOG(nSlot < EQUIP_VISUAL_COUNT);
    return m_slots[nSlot].byPlus;
}

// 0xA5BBD0
SItemRecord* CCObjCharacter::GetEquippedItemData(UINT nSlot) const
{
    BS_ASSERT_DIALOG(nSlot < EQUIP_VISUAL_COUNT);
    if (!m_slots[nSlot].dwItemId)
        return NULL;
    return g_GlobalDataManager.GetItemData(m_slots[nSlot].dwItemId);
}

// 0xA5BFE0
int CCObjCharacter::FindEquipmentSlot(DWORD dwVisualId) const
{
    for (int i = 0; i < EQUIP_VISUAL_COUNT; ++i)
    {
        if (m_slots[i].dwVisualId == dwVisualId || m_slotsTransformed[i].dwVisualId == dwVisualId)
            return i;
    }
    return -1;
}

CCObjCharacter::SEquipSlot& CCObjCharacter::CurrentSlot(UINT nSlot, int bPrimaryOnly)
{
    if (bPrimaryOnly || !IsTransformed())
        return m_slots[nSlot];
    return m_slotsTransformed[nSlot];
}

// 0xA61010
int CCObjCharacter::SetEquipVisual(UINT nSlot, DWORD dwItemId, BYTE byPlus, int bPrimaryOnly)
{
    DWORD dwSetItemId = 0;
    m_bSetModelsApplied  = 0;
    m_bSetModelsRestored = 0;
    if (nSlot >= EQUIP_VISUAL_COUNT)
    {
        // The slots 9..12 carry no visual; they only count towards the item set.
        if (nSlot < 13 && dwItemId)
            AddEquipmentSetSlot((BYTE)nSlot, dwItemId);
        return 0;
    }

    DWORD dwVisualId = 0;
    if (!dwItemId)
    {
        // Take the worn item off.
        const DWORD dwWorn = CurrentSlot(nSlot, bPrimaryOnly).dwItemId;
        if (dwWorn)
        {
            dwSetItemId = dwWorn;
            if (IsEquipmentSetComplete(dwWorn))
                m_bSetComplete = 1;
            dwVisualId = g_charVisualChangeData.FindVisualForItem(dwWorn);
            if (dwVisualId)
            {
                RemoveAttachedVisual(dwVisualId, bPrimaryOnly);
                RemoveEquipmentSetItem(dwWorn);
            }
        }
    }
    else
    {
        if (CurrentSlot(nSlot, bPrimaryOnly).dwItemId)
            SetEquipVisual(nSlot, 0, byPlus, bPrimaryOnly);
        dwVisualId = g_charVisualChangeData.FindVisualForItem(dwItemId);
        if (dwVisualId)
        {
            AddAttachedVisual(dwVisualId, bPrimaryOnly);
            AddEquipmentSetItem(dwItemId);
        }
        dwSetItemId = dwItemId;
        if (IsEquipmentSetComplete(dwItemId))
            m_bSetComplete = 1;
    }

    SEquipSlot& slot = CurrentSlot(nSlot, bPrimaryOnly);
    slot.dwItemId   = dwItemId;
    slot.dwVisualId = dwVisualId;
    slot.byPlus     = byPlus;
    ApplyEquipmentSetModels(dwItemId != 0, dwSetItemId);
    return 1;
}

// 0xA5FA50
void CCObjCharacter::ResetEquipment()
{
    m_mapItemVisuals.clear();
    m_mapItemVisualsTransformed.clear();
    for (int i = 0; i < EQUIP_VISUAL_COUNT; ++i)
    {
        m_slots[i].dwItemId              = 0;
        m_slots[i].byPlus                = 0;
        m_slots[i].dwVisualId            = 0;
        m_slotsTransformed[i].dwItemId   = 0;
        m_slotsTransformed[i].byPlus     = 0;
        m_slotsTransformed[i].dwVisualId = 0;
    }
    ClearAttachmentMaps();
    RefreshDefaultWear();
    ClearEquipmentSets();
}

// 0xA605A0
void CCObjCharacter::SwapAppearanceEquipment(int bTransformed)
{
    if (bTransformed)
    {
        // The normal attached objects move to the transformed map; their visual changes come off.
        m_mapAttachTransformed.clear();
        for (AttachMap::iterator it = m_mapAttach.begin(); it != m_mapAttach.end(); ++it)
        {
            m_mapAttachTransformed.insert(*it);
            CharacterVisualChange::CObject* pObject = g_charVisualChangeData.GetObject(it->second);
            if (pObject)
                pObject->RestoreVisualChange(m_pOwner);
        }
        m_mapAttach.clear();
        m_mapItemVisualsTransformed.clear();
        for (ItemVisualMap::iterator it = m_mapItemVisuals.begin(); it != m_mapItemVisuals.end(); ++it)
            m_mapItemVisualsTransformed.insert(*it);
        m_mapItemVisuals.clear();
        for (int i = 0; i < EQUIP_VISUAL_COUNT; ++i)
        {
            m_slotsTransformed[i]    = m_slots[i];
            m_slots[i].dwItemId      = 0;
            m_slots[i].byPlus        = 0;
            m_slots[i].dwVisualId    = 0;
        }
    }
    else
    {
        m_mapAttach.clear();
        for (AttachMap::iterator it = m_mapAttachTransformed.begin(); it != m_mapAttachTransformed.end(); ++it)
            m_mapAttach.insert(*it);
        m_mapAttachTransformed.clear();
        m_mapItemVisuals.clear();
        for (ItemVisualMap::iterator it = m_mapItemVisualsTransformed.begin();
             it != m_mapItemVisualsTransformed.end(); ++it)
            m_mapItemVisuals.insert(*it);
        m_mapItemVisualsTransformed.clear();
        for (int i = 0; i < EQUIP_VISUAL_COUNT; ++i)
        {
            m_slots[i]                       = m_slotsTransformed[i];
            m_slotsTransformed[i].dwItemId   = 0;
            m_slotsTransformed[i].byPlus     = 0;
            m_slotsTransformed[i].dwVisualId = 0;
        }
    }
}

// 0xA60EF0
void CCObjCharacter::AddItemVisuals(DWORD dwItemId)
{
    if (!dwItemId)
        return;
    const DWORD dwVisualId = g_charVisualChangeData.FindVisualForItem(dwItemId);
    if (!dwVisualId)
        return;
    AddAttachedVisual(dwVisualId, 0);
    if (m_pOwner)
        AddAttachedVisual(g_charVisualChangeData.FindVisualForGameTime(dwItemId), 0);
    ItemVisualMap& items = IsTransformed() ? m_mapItemVisualsTransformed : m_mapItemVisuals;
    items.insert(ItemVisualMap::value_type(dwItemId, dwVisualId));
}

// 0xA60470
void CCObjCharacter::RemoveItemVisuals(DWORD dwItemId)
{
    if (!dwItemId)
        return;
    RemoveAttachedVisual(g_charVisualChangeData.FindVisualForItem(dwItemId), 0);
    if (m_pOwner)
        RemoveAttachedVisual(g_charVisualChangeData.FindVisualForGameTime(dwItemId), 0);
    ItemVisualMap& items = IsTransformed() ? m_mapItemVisualsTransformed : m_mapItemVisuals;
    items.erase(dwItemId);
}

// 0xA5E1F0
BOOL CCObjCharacter::HasItemVisual(DWORD dwItemId) const
{
    const ItemVisualMap& items = IsTransformed() ? m_mapItemVisualsTransformed : m_mapItemVisuals;
    return items.find(dwItemId) != items.end();
}

// 0xA5D950
int CCObjCharacter::FindItemByVisual(DWORD dwVisualId) const
{
    for (ItemVisualMap::const_iterator it = m_mapItemVisuals.begin(); it != m_mapItemVisuals.end(); ++it)
    {
        if (it->second == dwVisualId)
            return (int)it->first;
    }
    return -1;
}

// 0xA60F90
void CCObjCharacter::SetSelectedAttachment(int nAttachment)
{
    if (m_nSelectedAttachment == nAttachment)
        return;
    DWORD dwVisualId;
    if (nAttachment == -1)
    {
        dwVisualId = g_charVisualChangeData.FindOptimizeClothVisual(m_nSelectedAttachment);
        RemoveAttachedVisual(dwVisualId, 0);
    }
    else
    {
        if (m_nSelectedAttachment != -1)
            RemoveAttachedVisual(g_charVisualChangeData.FindOptimizeClothVisual(m_nSelectedAttachment), 0);
        dwVisualId = g_charVisualChangeData.FindOptimizeClothVisual(nAttachment);
        AddAttachedVisual(dwVisualId, 0);
    }
    if (dwVisualId)
        m_nSelectedAttachment = nAttachment;
}

// 0xA609F0
void CCObjCharacter::AddAttachedVisual(DWORD dwVisualId, int bPrimaryOnly)
{
    const CharacterVisualChange::VisualData* pVisual = g_charVisualChangeData.GetVisualData(dwVisualId);
    if (!pVisual || HasAttachedVisual(dwVisualId, bPrimaryOnly))
        return;
    AttachMap& attach = (bPrimaryOnly == 1 || !IsTransformed()) ? m_mapAttach : m_mapAttachTransformed;
    attach.insert(AttachMap::value_type(pVisual->byFlag, dwVisualId));
}

// 0xA5FB90
void CCObjCharacter::RemoveAttachedVisual(DWORD dwVisualId, int bPrimaryOnly)
{
    if (HasAttachedVisual(dwVisualId, bPrimaryOnly) != 1)
        return;
    AttachMap& attach = (bPrimaryOnly != 1 && IsTransformed()) ? m_mapAttachTransformed : m_mapAttach;
    for (AttachMap::iterator it = attach.begin(); it != attach.end(); ++it)
    {
        if (it->second == dwVisualId)
        {
            attach.erase(it);
            return;
        }
    }
}

// 0xA5E270
BOOL CCObjCharacter::HasAttachedVisual(DWORD dwVisualId, int bPrimaryOnly) const
{
    const AttachMap& attach = (bPrimaryOnly != 1 && IsTransformed()) ? m_mapAttachTransformed : m_mapAttach;
    for (AttachMap::const_iterator it = attach.begin(); it != attach.end(); ++it)
    {
        if (it->second == dwVisualId)
            return TRUE;
    }
    return FALSE;
}

// 0xA5D010
void CCObjCharacter::ClearAttachmentMaps()
{
    m_mapAttach.clear();
    m_mapAttachTransformed.clear();
}

// 0xA611E0
void CCObjCharacter::RebuildEquipmentVisuals()
{
    // Drop the visuals whose objects no longer accept this character.
    for (EquipVisualMap::iterator it = m_mapEquipVisuals.begin(); it != m_mapEquipVisuals.end(); )
    {
        CharacterVisualChange::CObject* pObject = g_charVisualChangeData.GetObject(it->second.dwVisualId);
        BS_ASSERT_DIALOG(pObject);
        if (pObject->RejectSecondaryRequest(this) != 1 && pObject->AcceptRequest(this)
            && HasAttachedVisual(pObject->m_dwID, 1))
        {
            ++it;
        }
        else
        {
            RemoveEquipVisual(pObject->m_dwID, 0);
            it = m_mapEquipVisuals.erase(it);
        }
    }

    // Load every attached object whose visual wins against the mask built so far.
    ResetVisualMask();
    CharacterVisualChange::VisualData mask;
    for (AttachMap::iterator it = m_mapAttach.begin(); it != m_mapAttach.end(); ++it)
    {
        const DWORD dwVisualId = it->second;
        const CharacterVisualChange::VisualData* pVisual = g_charVisualChangeData.GetVisualData(dwVisualId);
        BS_ASSERT_DIALOG(pVisual);
        BuildVisualMask(pVisual->nValue0C, &mask);
        // The original runs VisualOutput::CanOverride on the visual records: VisualData and VisualOutput
        // share the byFlag / mask / group prefix it reads.
        if (!reinterpret_cast<const CharacterVisualChange::VisualOutput*>(pVisual)->CanOverride(
                reinterpret_cast<const CharacterVisualChange::VisualOutput*>(&mask)))
        {
            RemoveEquipVisual(dwVisualId, 1);
            continue;
        }
        if (HasEquipVisual(dwVisualId) || AttachVisualObject(dwVisualId) == 1)
            AddVisualMask(dwVisualId);
    }

    RefreshDefaultWear();
    if (m_pOwner)
        m_pOwner->ApplyActionFlagRule(0, 0, 0, NULL, 0, 0, 0);
    UpdateVisualAnimationSet();
}

// 0xA60A90
int CCObjCharacter::AttachVisualObject(DWORD dwVisualId)
{
    BS_ASSERT_DIALOG(m_pAnim);   // "GetCompoundObj()"
    CharacterVisualChange::CObject* pObject = g_charVisualChangeData.GetObject(dwVisualId);
    BS_ASSERT_DIALOG(pObject);
    if (!pObject->AcceptRequest(this))
        return 0;
    BS_ASSERT_DIALOG(pObject->m_pVisualData);   // "pAttachData"

    CharacterVisualChange::VisualOutput output;
    output.byFlag   = 0;
    output.nField04 = 0;
    output.nField08 = -1;
    output.dwID     = 0;
    output.nField10 = 0;
    CharacterVisualChange::CObject* pBuilder = g_charVisualChangeData.GetObject(dwVisualId);
    if (!pBuilder || !pBuilder->BuildVisualOutput(this, &output))
        return 0;

    SEquipVisual visual = LoadVisualAttachment(&output);
    if (output.nField04 == 1)
    {
        // An item visual: its glow and palette effects on both resources.
        const SEquipSlot& slot = m_slots[output.nField08];
        ApplyItemVisualEffects(slot.dwItemId, visual.nResource, slot.byPlus);
        ApplyItemVisualEffects(slot.dwItemId, visual.nResource2, slot.byPlus);
    }
    return 1;
}

// 0xA604F0
CCObjCharacter::SEquipVisual CCObjCharacter::LoadVisualAttachment(const CharacterVisualChange::VisualOutput* pVisual)
{
    BS_ASSERT_DIALOG(pVisual);   // "pVisualData"
    // nField10 of an item visual carries the item record.
    SEquipVisual visual = LoadEquipmentVisual(&pVisual->strVisual, (DWORD)pVisual->nField08,
                                              reinterpret_cast<const SItemRecord*>(pVisual->nField10),
                                              pVisual->byFlag, (DWORD)pVisual->dwID);
    CharacterVisualChange::CObject* pObject = g_charVisualChangeData.GetObject(pVisual->dwID);
    if (pObject)
        pObject->ApplyVisualChange(m_pOwner);
    return visual;
}

// 0xA5F4F0
CCObjCharacter::SEquipVisual CCObjCharacter::LoadEquipmentVisual(const LString* pstrVisual, DWORD dwSlot,
                                                                 const SItemRecord* pItem, BYTE byFlag,
                                                                 DWORD dwVisualId)
{
    IResourceMgr* pResourceManager = g_GlobalObj.m_pResourceMgr;   // 0xBBDA50
    SEquipVisual visual;
    memset(&visual, 0, sizeof(visual));

    if (!pItem && dwVisualId)
    {
        // A visual-change model.
        void* pResource = NULL;
        pResourceManager->AcquireResourceObject(const_cast<LString*>(pstrVisual), 0, &pResource);
        BS_ASSERT_DIALOG(pResource);   // "pIResItem"
        const CharacterVisualChange::VisualData* pVisual = g_charVisualChangeData.GetVisualData(dwVisualId);
        BS_ASSERT_DIALOG(pVisual);     // "pVisualData"
        const int nResource = pVisual->nValue10 ? m_pAnim->DispatchResourceOperation(pResource, pVisual->nValue10, 0)
                                                : AttachResource(pResource);
        visual.dwSlot     = dwSlot;
        visual.nResource  = nResource;
        visual.pAnimation = PlayEquipmentAnimation(nResource, 0, NULL);
        visual.dwVisualId = dwVisualId;
    }
    else
    {
        // An item model; the weapons with two hands load "_l.bsr" / "_r.bsr", the harp of a flagged
        // model "_f.bsr" (each falls back to the plain file).
        void* pResource = NULL;
        if (pItem->IsWeapon())
        {
            const BYTE byKind = pItem->GetTID4();
            if (byKind == 9 || byKind == 13)
            {
                const LString strBase = pstrVisual->substr(0, pstrVisual->size() - 4);
                LString strFile = strBase;
                strFile.append("_l.bsr", 6);
                void* pLeft = NULL;
                pResourceManager->AcquireResourceObject(&strFile, 0, &pLeft);
                BS_ASSERT_DIALOG(pLeft);   // "pLoadObjHand"
                const int nLeft = AttachResource(pLeft);
                visual.pAnimation2 = PlayEquipmentAnimation(nLeft, 0, NULL);
                visual.nResource2  = nLeft;
                strFile = strBase;
                strFile.append("_r.bsr", 6);
                pResourceManager->AcquireResourceObject(&strFile, 0, &pResource);
            }
            else if (byKind == 14 && m_pAnim->GetResourceInfoFlags())
            {
                LString strFile = pstrVisual->substr(0, pstrVisual->size() - 4);
                strFile += "_f.bsr";
                pResourceManager->AcquireResourceObject(&strFile, 0, &pResource);
            }
        }
        if (!pResource)
        {
            pResourceManager->AcquireResourceObject(const_cast<LString*>(pstrVisual), 0, &pResource);
            BS_ASSERT_DIALOG(pResource);   // "pIResItem"
        }

        const int nResource = AttachResource(pResource);
        visual.dwSlot     = dwSlot;
        visual.dwItemId   = pItem->dwID;
        visual.nResource  = nResource;
        visual.pAnimation = PlayEquipmentAnimation(nResource, 0, NULL);

        // The add-attach model of the item: the first of its two visual names that is set.
        const CharacterVisualChange::VisualData* pAddVisual =
            g_charVisualChangeData.GetVisualData(g_charVisualChangeData.FindAddAttachVisual(pItem->dwID));
        if (pAddVisual)
        {
            int nName = 0;
            while (nName < 2 && pAddVisual->strVisual[nName].empty())
                ++nName;
            if (nName < 2)
            {
                LString strFile = WideToLString(pAddVisual->strVisual[nName]);
                void* pAdd = NULL;
                pResourceManager->AcquireResourceObject(&strFile, 0, &pAdd);
                BS_ASSERT_DIALOG(pAdd);                       // "pLoadObjAdd"
                const int nAdd = AttachResource(pAdd);
                BS_ASSERT_DIALOG(visual.nResource2 == 0);    // "BSRData.dwResID2 == 0"
                visual.pAnimation2 = PlayEquipmentAnimation(nAdd, 0, NULL);
                visual.nResource2  = nAdd;
            }
        }
        visual.dwVisualId = dwVisualId;
    }

    visual.byFlag = byFlag;
    m_mapEquipVisuals.insert(EquipVisualMap::value_type(dwVisualId, visual));
    return visual;
}

// 0xA5F3E0
void CCObjCharacter::ApplyItemVisualEffects(DWORD dwItemId, int nResource, BYTE byPlus)
{
    if (!dwItemId || !nResource)
        return;
    if (byPlus)
    {
        const SItemTypeNumberRecord* pGlow = g_GlobalEffectManager.FindItemTypeNumberRecord(dwItemId, byPlus);
        if (pGlow)
        {
            // ICompoundObj slot 50: the glow's scroll, texture, colour ops, colour pulse and alpha test.
            m_pAnim->ConfigureGeometryEffect(nResource, pGlow->afColumn3, &pGlow->strColumn4, pGlow->byColumn5,
                                             pGlow->byColumn6, pGlow->afColumn7, pGlow->afColumn8,
                                             pGlow->dwColumn9, pGlow->bColumn10);
        }
    }
    BS_ASSERT_DIALOG(g_GlobalDataManager.GetItemData(dwItemId));   // "pItemData"
    LVector<SItemOptionVariantRecord>::Type* pEffects = g_GlobalEffectManager.FindItemOptionVariants(dwItemId);
    if (!pEffects)
        return;
    for (LVector<SItemOptionVariantRecord>::Type::iterator it = pEffects->begin(); it != pEffects->end(); ++it)
    {
        if (byPlus >= it->byMinPlus && byPlus <= it->byMaxPlus)
        {
            // ICompoundObj slot 51 takes its pointer arguments as words.
            m_pAnim->ConfigurePaletteModifier(nResource, reinterpret_cast<INT_PTR>(&it->strColumn2),
                                              reinterpret_cast<INT_PTR>(&it->strColumn4),
                                              reinterpret_cast<INT_PTR>(it->afColumn5), 1, it->fColumn3Percent, 0);
        }
    }
}

// 0xA5BB00
void CCObjCharacter::ReleaseEquipVisual(const SEquipVisual* pVisual)
{
    if (pVisual->nResource)
        DetachResource(pVisual->nResource);
    if (pVisual->nResource2)
        DetachResource(pVisual->nResource2);
    CharacterVisualChange::CObject* pObject = g_charVisualChangeData.GetObject(pVisual->dwVisualId);
    if (pObject)
        pObject->RestoreVisualChange(m_pOwner);
}

// 0xA5FCA0
int CCObjCharacter::RemoveEquipVisual(DWORD dwVisualId, int bErase)
{
    EquipVisualMap::iterator it = m_mapEquipVisuals.find(dwVisualId);
    if (it == m_mapEquipVisuals.end())
        return 0;
    ReleaseEquipVisual(&it->second);
    if (bErase == 1)
        m_mapEquipVisuals.erase(it);
    return 1;
}

// 0xA5FD30
BOOL CCObjCharacter::HasEquipVisual(DWORD dwVisualId) const
{
    return m_mapEquipVisuals.find(dwVisualId) != m_mapEquipVisuals.end();
}

// 0xA5FD70
BOOL CCObjCharacter::IsEquipVisualChanged(DWORD dwVisualId) const
{
    EquipVisualMap::const_iterator it = m_mapEquipVisuals.find(dwVisualId);
    if (it == m_mapEquipVisuals.end())
        return FALSE;
    const UINT nSlot = (UINT)FindEquipmentSlot(dwVisualId);
    return nSlot < EQUIP_VISUAL_COUNT
        && (it->second.dwItemId != m_slots[nSlot].dwItemId || it->second.byFlag != m_slots[nSlot].byPlus);
}

// 0xA5BC20
void* CCObjCharacter::PlayEquipmentAnimation(int nResource, int nIndex, void* pCurrent)
{
    const int nPlayIndex = IsRiding() ? 0 : nIndex;
    if (pCurrent)
    {
        void* pFound = FindAnimation(&g_aAnimationSetNames[ANIMSET_DEFAULT], nPlayIndex, nResource);
        if (pFound == pCurrent || !pFound)
            return pCurrent;
        // Stop the current animation of its kind before playing the new one.
        const int nKind = m_pAnim->GetAttachedOperationIndex(pCurrent);   // slot 28
        if (nKind == 0)
            m_pAnim->QueueGeometryCommandTypeTwo(pCurrent, 200);
        else if (nKind == 1)
            m_pAnim->QueueGeometryCommandTypeFive(pCurrent, 200);
    }
    return PlayAnimationOnChannel(nResource, nPlayIndex, 0, 0, 0, 1.0f, 1.0f);
}

// 0xA5E100
void CCObjCharacter::UpdateEquipmentAnimations(int nIndex)
{
    for (EquipVisualMap::iterator it = m_mapEquipVisuals.begin(); it != m_mapEquipVisuals.end(); ++it)
    {
        SEquipVisual& visual = it->second;
        if (visual.nResource)
            visual.pAnimation = PlayEquipmentAnimation(visual.nResource, nIndex, visual.pAnimation);
        if (visual.nResource2)
            visual.pAnimation2 = PlayEquipmentAnimation(visual.nResource2, nIndex, visual.pAnimation2);
    }
}

// 0xA5D080
void CCObjCharacter::ResetVisualMask()
{
    m_dwVisualMask     = 0;
    m_byVisualMaskFlag = 0;
    m_mapVisualMask.clear();
    m_pVisualAnimationSet = NULL;
}

// 0xA5FE00
int CCObjCharacter::AddVisualMask(DWORD dwVisualId)
{
    const CharacterVisualChange::VisualData* pVisual = g_charVisualChangeData.GetVisualData(dwVisualId);
    if (!pVisual)
        return 0;
    m_dwVisualMask    |= ~pVisual->nValue08 & pVisual->nValue04;
    m_byVisualMaskFlag = pVisual->byFlag;
    m_mapVisualMask.insert(VisualMaskMap::value_type(pVisual->nValue0C, pVisual->nValue08));
    if (!m_pVisualAnimationSet)
    {
        // The animation set of the visual itself, else of its item's add-attach visual.
        if (pVisual->pAnimationSet)
            m_pVisualAnimationSet = pVisual->pAnimationSet;
        EquipVisualMap::iterator it = m_mapEquipVisuals.find(dwVisualId);
        if (it != m_mapEquipVisuals.end())
        {
            const DWORD dwAddVisualId = g_charVisualChangeData.FindAddAttachVisual(it->second.dwItemId);
            if (dwAddVisualId)
            {
                const CharacterVisualChange::VisualData* pAddVisual = g_charVisualChangeData.GetVisualData(dwAddVisualId);
                if (pAddVisual && pAddVisual->pAnimationSet)
                    m_pVisualAnimationSet = pAddVisual->pAnimationSet;
            }
        }
    }
    return 1;
}

// 0xA5DA10
int CCObjCharacter::BuildVisualMask(DWORD dwKey, CharacterVisualChange::VisualData* pOut) const
{
    if (!pOut)
        return 0;
    pOut->nValue04 = m_dwVisualMask;
    pOut->byFlag   = m_byVisualMaskFlag;
    pOut->nValue08 = 0;
    pOut->nValue0C = 0;
    for (VisualMaskMap::const_iterator it = m_mapVisualMask.begin(); it != m_mapVisualMask.end(); ++it)
    {
        if (it->first == dwKey)
        {
            pOut->nValue08 = it->second;
            pOut->nValue0C = it->first;
        }
        else
        {
            pOut->nValue04 |= it->second;
        }
    }
    return 1;
}

// 0xA5E010
int CCObjCharacter::RefreshDefaultWear()
{
    if (g_Game.m_settings.byLoginOption129)
    {
        // The option hides the default clothes.
        for (UINT nWear = 0; nWear < DEFAULT_WEAR_NUM; ++nWear)
            RemoveDefaultWear(nWear);
        return 0;
    }

    // Per default cloth: its equipment slot and the mask bit of the body part it covers.
    const UINT  anEquipSlot[DEFAULT_WEAR_NUM] = { 1, 4 };
    const DWORD adwBodyBit[DEFAULT_WEAR_NUM]  = { 2, 16 };
    for (UINT nWear = 0; nWear < DEFAULT_WEAR_NUM; ++nWear)
    {
        bool bCovered = false;
        for (EquipVisualMap::iterator it = m_mapEquipVisuals.begin(); it != m_mapEquipVisuals.end(); ++it)
        {
            const CharacterVisualChange::VisualData* pVisual = g_charVisualChangeData.GetVisualData(it->first);
            if (pVisual && (adwBodyBit[nWear] & pVisual->nValue04))
            {
                bCovered = true;
                break;
            }
        }
        if (bCovered)
            RemoveDefaultWear(nWear);
        else
            LoadDefaultWear(nWear, anEquipSlot[nWear]);
    }
    return 1;
}

// 0xA5CCA0
void CCObjCharacter::LoadDefaultWear(UINT nWear, UINT nEquipSlot)
{
    // A transformed character wears its override object's clothes, unless it is a player character.
    if (IsTransformed() && !IsOwnerPlayerCharacter())
        return;
    BS_ASSERT_DIALOG(nEquipSlot < EQUIP_VISUAL_COUNT);
    BS_ASSERT_DIALOG(nWear < DEFAULT_WEAR_NUM);

    const SCharacterRecord* pRecord = static_cast<const SCharacterRecord*>(m_pResData);
    if (m_pOwner)
        pRecord = g_GlobalDataManager.FindCharacterDataOnDemand(m_pOwner->m_dwRefObjId)->GetRecord();
    if (!pRecord)
        return;

    const STypeID type = BuildDefaultWearType(pRecord->byCountry, nWear);
    const CharacterVisualChange::VisualData* pVisual =
        g_charVisualChangeData.GetVisualData(g_charVisualChangeData.FindDefaultClothVisual(type.wValue));
    BS_ASSERT_DIALOG(pVisual);   // "pVisualData"

    // The cloth of the gender (+0x1C4): 0 the second visual name, 1 the first.
    IResourceMgr* pResourceManager = g_GlobalObj.m_pResourceMgr;   // 0xBBDA50
    void* pResource = NULL;
    if (pRecord->dwExt1C4 == 0)
    {
        LString strFile = WideToLString(pVisual->strVisual[1]);
        pResourceManager->AcquireResourceObject(&strFile, 0, &pResource);
    }
    else if (pRecord->dwExt1C4 == 1)
    {
        LString strFile = WideToLString(pVisual->strVisual[0]);
        pResourceManager->AcquireResourceObject(&strFile, 0, &pResource);
    }

    if (m_defaultWear[nWear].pResource == pResource)
    {
        // Already worn: drop the reference just taken.
        pResourceManager->ReleaseResourceObject(pResource);
        return;
    }
    if (m_defaultWear[nWear].pResource)
        RemoveDefaultWear(nWear);
    BS_ASSERT_DIALOG(pResource);   // "pIResItem"
    const int nResource = AttachResource(pResource);
    PlayEquipmentAnimation(nResource, 0, NULL);
    m_defaultWear[nWear].pResource = pResource;
    m_defaultWear[nWear].nResource = nResource;
}

// 0xA5BA90
void CCObjCharacter::RemoveDefaultWear(UINT nWear)
{
    BS_ASSERT_DIALOG(nWear < DEFAULT_WEAR_NUM);
    if (!m_defaultWear[nWear].pResource)
        return;
    DetachResource(m_defaultWear[nWear].nResource);
    m_defaultWear[nWear].pResource = NULL;
    m_defaultWear[nWear].nResource = 0;
}

// 0xA5C670
int CCObjCharacter::GetArmorCategory() const
{
    for (UINT nSlot = 0; nSlot < EQUIP_VISUAL_COUNT; ++nSlot)
    {
        const SItemRecord* pItem = GetEquippedItemData(nSlot);
        if (!pItem || !pItem->IsEquipment())
            continue;
        switch (pItem->GetTID3())
        {
        case 1:
        case 9:
            return 1;
        case 2:
        case 10:
            return 2;
        case 3:
        case 11:
            return 3;
        }
    }
    return 0;
}

// 0xA5C760
STypeID CCObjCharacter::BuildDefaultWearType(BYTE byCountry, UINT nWear) const
{
    // Equipment (TypeID1 3, TypeID2 1); TypeID3 by race and armour category, TypeID4 by cloth.
    BYTE byTypeID3 = 0;
    const int nCategory = (byCountry == 0 || byCountry == 1) ? GetArmorCategory() : -1;
    if (byCountry == 0)
        byTypeID3 = (nCategory <= 1) ? 1 : 2;
    else if (byCountry == 1)
        byTypeID3 = (nCategory <= 1) ? 9 : 10;
    WORD wTypeID4 = 0;
    if (nWear == 0)
        wTypeID4 = 3;
    else if (nWear == 1)
        wTypeID4 = 4;
    return STypeID(0, 3, 1, byTypeID3, wTypeID4);
}

// 0xA5C740
const LString* CCObjCharacter::GetAnimationSetName()
{
    if (!m_pAnimationSetName)
        UpdateWeaponAnimationSet();
    return m_pAnimationSetName;
}

// 0xA5BD10
int CCObjCharacter::UpdateWeaponAnimationSet()
{
    const UINT kWeaponSlot = 6;
    const LString* pSet;
    if (m_slots[kWeaponSlot].dwItemId)
    {
        const SItemRecord* pWeapon = GetEquippedItemData(kWeaponSlot);
        const BYTE byCountry = m_pResData ? m_pResData->byCountry : 0;
        pSet = GetWeaponAnimationSet(pWeapon->wTypeBits, byCountry);
        BS_ASSERT_DIALOG(pSet);   // "pStrAniNew"
    }
    else
    {
        pSet = &g_aAnimationSetNames[ANIMSET_DEFAULT];
    }
    if (IsRiding())
        pSet = &g_aAnimationSetNames[ANIMSET_CART];

    if (!m_pAnimationSetName)
    {
        m_pAnimationSetName = pSet;
        return 0;
    }
    if (pSet == m_pAnimationSetName || !m_pAnim)
        return 0;

    if (m_pOwner)
    {
        // Leave the stance states and enter them again with the new set.
        const int nStates = sizeof(s_aWeaponSetStates) / sizeof(s_aWeaponSetStates[0]);
        const WORD wLeft = LeaveStates(m_pOwner, s_aWeaponSetStates, nStates);
        m_pAnimationSetName = pSet;
        ReenterStates(m_pOwner, s_aWeaponSetStates, nStates, wLeft);
    }
    else
    {
        m_pAnim->QueueFilteredStopCommand(1, 1);
        m_pAnimationSetName = pSet;
    }
    return 1;
}

// 0xA5BEB0
void CCObjCharacter::UpdateVisualAnimationSet()
{
    const LString* pSet = m_pVisualAnimationSet;
    if (m_pAppliedVisualAnimationSet == pSet)
        return;
    if (m_pOwner)
    {
        const int nStates = sizeof(s_aVisualSetStates) / sizeof(s_aVisualSetStates[0]);
        const WORD wLeft = LeaveStates(m_pOwner, s_aVisualSetStates, nStates);
        m_pAppliedVisualAnimationSet = pSet;
        ReenterStates(m_pOwner, s_aVisualSetStates, nStates, wLeft);
    }
    else
    {
        m_pAnim->QueueFilteredStopCommand(1, 1);
        m_pAppliedVisualAnimationSet = pSet;
    }
}

// 0xA5FF00
void CCObjCharacter::AddEquipmentSetSlot(BYTE nBit, DWORD dwItemId)
{
    const SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemId);
    g_GlobalDataManager.FindSetItemGroup(pItem->dwSetId);
    SEquipSetTrack* pTrack;
    EquipSetMap::iterator it = m_mapEquipSets.find(pItem->dwSetId);
    if (it == m_mapEquipSets.end())
    {
        // operator new maps to malloc in this CRT; ClearEquipmentSets frees the trackers with free.
        pTrack = static_cast<SEquipSetTrack*>(::operator new(sizeof(SEquipSetTrack)));
        if (pTrack)
        {
            pTrack->dwSlotMask = 0;
            pTrack->nCount     = 0;
        }
        m_mapEquipSets.insert(EquipSetMap::value_type(pItem->dwSetId, pTrack));
    }
    else
    {
        pTrack = it->second;
    }
    const DWORD dwBit = 1u << nBit;
    if (!(pTrack->dwSlotMask & dwBit))
    {
        pTrack->dwSlotMask |= dwBit;
        ++pTrack->nCount;
    }
}

// 0xA5FFD0
void CCObjCharacter::RemoveEquipmentSetSlot(BYTE nBit, DWORD dwItemId)
{
    g_GlobalDataManager.FindSetItemGroup(g_GlobalDataManager.GetItemData(dwItemId)->dwSetId);
    // A set that is not tracked is left alone; an emptied tracker is freed (as ClearEquipmentSets).
    EquipSetMap::iterator it = m_mapEquipSets.find(g_GlobalDataManager.GetItemData(dwItemId)->dwSetId);
    if (it == m_mapEquipSets.end())
        return;
    SEquipSetTrack* pTrack = it->second;
    const DWORD dwBit = 1u << nBit;
    if (pTrack->dwSlotMask & dwBit)
    {
        pTrack->dwSlotMask &= ~dwBit;
        --pTrack->nCount;
    }
    if (!pTrack->dwSlotMask)
    {
        free(pTrack);   // allocated with operator new (malloc in this CRT)
        m_mapEquipSets.erase(it);
    }
}

// 0xA60080
void CCObjCharacter::AddEquipmentSetItem(DWORD dwItemId)
{
    const SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemId);
    g_GlobalDataManager.FindSetItemGroup(pItem->dwSetId);
    SEquipSetTrack* pTrack;
    EquipSetMap::iterator it = m_mapEquipSets.find(pItem->dwSetId);
    if (it == m_mapEquipSets.end())
    {
        // operator new maps to malloc in this CRT; ClearEquipmentSets frees the trackers with free.
        pTrack = static_cast<SEquipSetTrack*>(::operator new(sizeof(SEquipSetTrack)));
        if (pTrack)
        {
            pTrack->dwSlotMask = 0;
            pTrack->nCount     = 0;
        }
        m_mapEquipSets.insert(EquipSetMap::value_type(pItem->dwSetId, pTrack));
    }
    else
    {
        pTrack = it->second;
    }
    const DWORD dwBit = 1u << GetEquipSlotFromTypeId(pItem->wTypeBits);
    if (!(pTrack->dwSlotMask & dwBit))
    {
        pTrack->dwSlotMask |= dwBit;
        ++pTrack->nCount;
    }
}

// 0xA60160
void CCObjCharacter::RemoveEquipmentSetItem(DWORD dwItemId)
{
    const SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemId);
    g_GlobalDataManager.FindSetItemGroup(pItem->dwSetId);
    // As RemoveEquipmentSetSlot: an untracked set is left alone, an emptied tracker is freed.
    EquipSetMap::iterator it = m_mapEquipSets.find(g_GlobalDataManager.GetItemData(dwItemId)->dwSetId);
    if (it == m_mapEquipSets.end())
        return;
    SEquipSetTrack* pTrack = it->second;
    const DWORD dwBit = 1u << GetEquipSlotFromTypeId(pItem->wTypeBits);
    if (pTrack->dwSlotMask & dwBit)
    {
        --pTrack->nCount;
        pTrack->dwSlotMask &= ~dwBit;
    }
    if (!pTrack->dwSlotMask)
    {
        free(pTrack);   // allocated with operator new (malloc in this CRT)
        m_mapEquipSets.erase(it);
    }
}

// 0xA60220
BOOL CCObjCharacter::IsEquipmentSetComplete(DWORD dwItemId) const
{
    const SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemId);
    if (!pItem)
        return FALSE;
    const SRefSetItemGroup* pGroup = g_GlobalDataManager.FindSetItemGroup(pItem->dwSetId);
    EquipSetMap::const_iterator it = m_mapEquipSets.find(pItem->dwSetId);
    if (it == m_mapEquipSets.end() || !pGroup)
        return FALSE;
    return pGroup->CountEquipSlots() == (int)it->second->nCount;
}

// 0x6763E0
int CCObjCharacter::GetEquippedSetCount(DWORD dwSetId)
{
    EquipSetMap::iterator it = m_mapEquipSets.find(dwSetId);
    if (it == m_mapEquipSets.end())
        return 0;
    return (int)it->second->nCount;
}

// 0x676440
DWORD CCObjCharacter::GetEquippedSetMask(DWORD dwSetId)
{
    EquipSetMap::iterator it = m_mapEquipSets.find(dwSetId);
    if (it == m_mapEquipSets.end())
        return 0;
    return it->second->dwSlotMask;
}

// 0xA5F330
void CCObjCharacter::ClearEquipmentSets()
{
    for (EquipSetMap::iterator it = m_mapEquipSets.begin(); it != m_mapEquipSets.end(); ++it)
        free(it->second);   // allocated with operator new (malloc in this CRT)
    m_mapEquipSets.clear();
}

// 0xA60C60
void CCObjCharacter::ApplyEquipmentSetModels(BOOL bEquip, DWORD dwItemId)
{
    if (!dwItemId)
        return;
    SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwItemId);
    if (!pItem || !pItem->dwSetId)
        return;
    // The set pieces keep two model files: [0] the normal one, [1] the complete-set one.
    pItem->strModelFile = *pItem->m_vecAssocFileObj.at(0);

    const UINT kArmorSlots = 6;
    if (bEquip == 1)
    {
        if (m_bSetComplete == 1)
        {
            for (UINT nSlot = 0; nSlot < kArmorSlots; ++nSlot)
            {
                if (!m_slots[nSlot].dwItemId)
                    continue;
                SItemRecord* pPiece = g_GlobalDataManager.GetItemData(m_slots[nSlot].dwItemId);
                // A piece with two or more model files takes file [1] (the original lets a piece
                // without model files in too and reads its file [1]).
                if (pPiece && pPiece->m_vecAssocFileObj.size() > 1)
                {
                    pPiece->strModelFile = *pPiece->m_vecAssocFileObj.at(1);
                    RemoveEquipVisual(m_slots[nSlot].dwVisualId, 1);
                }
            }
            m_bSetModelsApplied = 1;
        }
    }
    else
    {
        for (UINT nSlot = 0; nSlot < kArmorSlots; ++nSlot)
        {
            if (!m_slots[nSlot].dwItemId)
                continue;
            SItemRecord* pPiece = g_GlobalDataManager.GetItemData(m_slots[nSlot].dwItemId);
            if (pPiece)
            {
                pPiece->strModelFile = *pPiece->m_vecAssocFileObj.at(0);
                RemoveEquipVisual(m_slots[nSlot].dwVisualId, 1);
            }
        }
        if (m_bSetComplete == 1)
        {
            m_bSetModelsRestored = 1;
            m_bSetComplete       = 0;
        }
    }
}

// 0xA617D0
void CCObjCharacter::CopyCharacterAppearance(const CCObjCharacter* pSource, int bTransformed)
{
    ResetEquipment();
    m_mapAttach.clear();
    m_mapAttachTransformed.clear();
    m_mapItemVisuals.clear();
    m_mapItemVisualsTransformed.clear();
    memset(m_slots, 0, sizeof(m_slots));
    memset(m_slotsTransformed, 0, sizeof(m_slotsTransformed));

    const ItemVisualMap& items = bTransformed ? pSource->m_mapItemVisualsTransformed : pSource->m_mapItemVisuals;
    const SEquipSlot*   pSlots = bTransformed ? pSource->m_slotsTransformed : pSource->m_slots;
    for (ItemVisualMap::const_iterator it = items.begin(); it != items.end(); ++it)
        AddItemVisuals(it->first);
    for (int nSlot = EQUIP_VISUAL_COUNT - 1; nSlot >= 0; --nSlot)
        SetEquipVisual(nSlot, pSlots[nSlot].dwItemId, pSlots[nSlot].byPlus, 0);

    SetBodyShape(pSource->m_byBodyShape, 0);
    RefreshAnimation();
}

// 0xA619E0
void CCObjCharacter::LoadCopiedCharacterAppearance(LString* pstrModel, const CCObjCharacter* pSource,
                                                   SObjectDefinition* pRefData, int bTransformed)
{
    m_mapAttach.clear();
    m_mapAttachTransformed.clear();
    m_mapItemVisuals.clear();
    m_mapItemVisualsTransformed.clear();
    memset(m_slots, 0, sizeof(m_slots));
    memset(m_slotsTransformed, 0, sizeof(m_slotsTransformed));

    if (bTransformed == 1 && pSource->m_pOwner && pSource->m_pOwner->GetEffectiveReferenceData())
        m_pResData = pSource->m_pOwner->GetEffectiveReferenceData();
    else
        m_pResData = pRefData;
    LoadAnimationByName(pstrModel, 0);

    const ItemVisualMap& items = bTransformed ? pSource->m_mapItemVisualsTransformed : pSource->m_mapItemVisuals;
    const SEquipSlot*   pSlots = bTransformed ? pSource->m_slotsTransformed : pSource->m_slots;
    for (ItemVisualMap::const_iterator it = items.begin(); it != items.end(); ++it)
        AddItemVisuals(it->first);
    for (int nSlot = EQUIP_VISUAL_COUNT - 1; nSlot >= 0; --nSlot)
        SetEquipVisual(nSlot, pSlots[nSlot].dwItemId, pSlots[nSlot].byPlus, 0);

    SetBodyShape(pSource->m_byBodyShape, 0);
    RefreshAnimation();
}
