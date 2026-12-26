#include "CIFAlchemyReinforce.h"
#include "CIFSlotWithHelp.h"
#include "CIFDecoratedStatic.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the magic options
#include "CSOItem.h"
#include "TypeID.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/MagicOptionData.h"               // SMagicOptionRecord, CMagicOptionData
#include "Data/SObjectDefinition.h"             // SplitToken
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEB654 (registered at 0xD6F8F0): "CIFAlchemyReinforce", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFAlchemyReinforceRuntimeClass("CIFAlchemyReinforce", CIFAlchemyReinforce::CreateObject,
                                                    CIFAlchemyReinforce::DestroyObject, &g_CIFWndRuntimeClass,
                                                    sizeof(CIFAlchemyReinforce), 0);

// 0xDB2EE4: the CIFAlchemyReinforce message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFAlchemyReinforce, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CIFAlchemyReinforce::BeginMagicStoneReinforcement)   // 0x72DE50
END_MSGMAP()

BYTE     CIFAlchemyReinforce::s_byReinforceKind = CIFAlchemyReinforce::REINFORCE_ELIXIR;   // 0xEEB650
CSOItem  CIFAlchemyReinforce::s_TargetSnapshot;                                           // 0xEEB678
LWString CIFAlchemyReinforce::s_strStoneOptionName;                                       // 0xEBC42C

namespace
{
    const char* const s_szLayout        = "resinfo\\ifnewalchemyreinforce.txt";
    const char* const s_szSlotClosed    = "interface\\alchemy\\alcm_slot_closed.ddj";
    const char* const s_szEffectPrepare = "interface\\alchemy\\alcm_effect_prepare.ddj";

    const DWORD SLOT_KIND_REINFORCE     = 112;  // CIFSlotWithHelp::SetSlotKind of the five slots
    const DWORD SLOT_KIND_INVENTORY     = 70;   // a slot of the inventory window
    const DWORD SLOT_KIND_44            = 44;   // given back emptied
    const DWORD REQUEST_TIMER_MS        = 50;

    // CGInterface::ShowSystemMessage (type 18, the alchemy channel) texts and colour.
    const int   SYSMSG_ALCHEMY          = 18;
    const DWORD kSystemMessageColor     = 0xFFDBC99B;
    const int   TEXT_NO_TARGET_ITEM     = 21510;    // no equipment piece in slot 0
    const int   TEXT_ELIXIR_MISMATCH    = 21513;    // the elixir does not fit the equipment kind
    const int   TEXT_POWDER_MISMATCH    = 21514;    // the powder's degree is not the piece's
    const int   TEXT_CANNOT_REINFORCE   = 21519;    // weapon TypeID4 16 cannot be reinforced
    const int   TEXT_NOT_EQUIPMENT      = 21525;    // the first item must be an equipment piece

    // The item groups of a stone (the option's AvailItemGroup values / the param 4 list).
    const wchar_t kGroupHonor[]         = L"honor";
    const wchar_t kGroupWeapon[]        = L"weapon";
    const wchar_t kGroupShield[]        = L"shield";
    const wchar_t kGroupArmor[]         = L"armor";
    const wchar_t kGroupAccessory[]     = L"accessory";
    const wchar_t kGroupAvatarArmlet[]  = L"avatar_special_armlet";
    // The armor parts by TypeID4 1 .. 6 and the accessories by TypeID4 1 .. 3.
    const wchar_t* const kArmorParts[6]     = { L"helm", L"shoulderguard", L"mail", L"pants", L"gauntlet", L"boots" };
    const wchar_t* const kAccessoryParts[3] = { L"earring", L"necklace", L"ring" };

    typedef LSet<LWString>::Type ItemGroupSet;

    CIFInventory* Inventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    // The inventory item of the inventory slot a pane slot shows.
    CSOItem* ShownInventoryItem(CIFSlotWithHelp* pSlot)
    {
        return Inventory()->GetItemAt(pSlot->GetSourceSlot());
    }

    void ShowText(const wchar_t* pszKey)
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(pszKey)->c_str());
    }

    void ShowAlchemyMessage(int nTextId)
    {
        g_pCGInterface->ShowSystemMessage(SYSMSG_ALCHEMY, nTextId, kSystemMessageColor, 0, 1);
    }

    // The degree of an equipment piece (ItemClass 1 .. 3 = degree 1, ...).
    DWORD ItemDegree(const SItemRecord* pRecord)
    {
        return (BYTE)((pRecord->byExt1D0 - 1) / 3 + 1);
    }

    bool HasGroup(const ItemGroupSet& groups, const wchar_t* pszGroup)
    {
        return groups.find(LWString(pszGroup)) != groups.end();
    }

    // The equipment kind of the piece is one of the stone's item groups (the armor parts / the
    // accessories by TypeID4 when the generic group is missing). eResult: 1 found, 0 no group fits,
    // -1 neither armor nor accessory (the caller decides).
    int MatchArmorOrAccessory(const STypeID& type, const ItemGroupSet& groups)
    {
        if ( type.IsArmor() )
        {
            if ( HasGroup(groups, kGroupArmor) )
                return 1;
            BYTE byPart = type.GetTID4();
            return (byPart >= 1 && byPart <= 6 && HasGroup(groups, kArmorParts[byPart - 1])) ? 1 : 0;
        }
        if ( type.IsAccessory() )
        {
            if ( HasGroup(groups, kGroupAccessory) )
                return 1;
            BYTE byPart = type.GetTID4();
            return (byPart >= 1 && byPart <= 3 && HasGroup(groups, kAccessoryParts[byPart - 1])) ? 1 : 0;
        }
        return -1;
    }
}

// 0x727570
CIFAlchemyReinforce::CIFAlchemyReinforce()   // : CIFWnd() (0x654520)
    : m_by36C(0)
    , m_dwSnapshotDurability(0)
    , m_dwSnapshotOptLevel(0)
    , m_bTimerRunning(0)
    , m_bProcessing(0)
    , m_bResultReceived(0)
    , m_ppSlots(NULL)
{
    // The slots, the effect and the button are set by OnCreate, as in the original.
}

// 0x7275D0 (scalar deleting 0x727720, secondary thunk 0x727690)
CIFAlchemyReinforce::~CIFAlchemyReinforce()
{
    if ( m_ppSlots )
    {
        free(m_ppSlots);   // operator new maps to malloc in this CRT
        m_ppSlots = NULL;
    }
    // ~CIFWnd (0x653720) - implicit.
}

// 0x7276B0
CIFAlchemyReinforce* CIFAlchemyReinforce::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFAlchemyReinforce));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFAlchemyReinforce();
}

// 0x727540
void CIFAlchemyReinforce::DestroyObject(CIFAlchemyReinforce* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFAlchemyReinforce();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7275C0)
void* CIFAlchemyReinforce::GetClassMetadataAddress()
{
    return &g_CIFAlchemyReinforceRuntimeClass;
}

// slot 1 (0x7276A0): the dword at record+0x0C (0xEEB660).
INT_PTR CIFAlchemyReinforce::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFAlchemyReinforceRuntimeClass.pParent;
}

// slot 3 (0x727560)
void* CIFAlchemyReinforce::GetSharedDispatchMetadata()
{
    return &g_CIFAlchemyReinforceMessageMap;
}

// 0x727610
void CIFAlchemyReinforce::ResetPending()
{
    m_bProcessing = 0;
}

// 0x727650
void CIFAlchemyReinforce::UnlockSlots(DWORD nTimerId)
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_ppSlots[i]->SetFlag64(1);
    m_bTimerRunning = 0;
    KillTimer(nTimerId);
}

// 0x727900
void CIFAlchemyReinforce::CancelReinforcement(bool bNotify)
{
    if ( bNotify )
    {
        if ( m_bProcessing == 1 && !m_bResultReceived )
        {
            m_pEffect->SetDecorationProgress(0);
            m_pEffect->SetVisible(0);
            UnlockSlots(TIMER_REQUEST);
            ShowText(L"UIIT_MSG_ALCHEMY_CANCELED_COMPOUND");
            ResetPending();
        }
    }
    else
    {
        m_pEffect->SetDecorationProgress(0);
        m_pEffect->SetVisible(0);
        ResetPending();
        UnlockSlots(TIMER_REQUEST);
    }
}

// slot 10 (0x7279B0)
char CIFAlchemyReinforce::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_ppSlots = static_cast<CIFSlotWithHelp**>(::operator new(SLOT_COUNT * sizeof(CIFSlotWithHelp*)));
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_FIRST_SLOT + i, true));
        m_ppSlots[i] = pSlot;
        pSlot->SetSlotKind(SLOT_KIND_REINFORCE);
        pSlot->m_bSlotEnabled = 1;
        pSlot->m_nSourceIndex = i;
        pSlot->SetSlotObject(NULL);
        pSlot->SetSlotState(1);
        pSlot->SetFlag64(1);
    }
    m_pEffect = static_cast<CIFDecoratedStatic*>(m_resource.FindValueByKey(CONTROL_EFFECT, true));
    m_pEffect->SetDecorationTexture(LString(s_szEffectPrepare));
    m_pEffect->SetBlendMode(1);
    m_pEffect->SetCellGrid(100);
    m_pEffect->SetFlag39D(1);
    m_pEffect->SetDecorationCellSize(64, 64);
    m_pEffect->SetFrameCount(16);
    m_pEffect->SetDecorationProgress(0);
    m_pEffect->SetFollowGeometry(1);
    m_pEffect->SetVisible(0);
    m_pButton30 = m_resource.FindValueByKey(CONTROL_BUTTON_30, true);
    return 1;
}

// (inlined) the slot emptied, closed and disabled.
void CIFAlchemyReinforce::CloseSlot(CIFSlotWithHelp* pSlot)
{
    pSlot->ClearSlot();
    pSlot->SetPrimaryTextureName(LString(s_szSlotClosed), 0, 0);
    pSlot->SetFlag64(0);
}

// 0x727B50
void CIFAlchemyReinforce::ResetSlots()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_ppSlots[i]->ClearSlot();
        if ( i > 0 )
        {
            m_ppSlots[i]->SetPrimaryTextureName(LString(s_szSlotClosed), 0, 0);
            m_ppSlots[i]->SetFlag64(0);
        }
    }
}

// slot 23 (0x727CE0)
int CIFAlchemyReinforce::SetVisible(unsigned char bVisible)
{
    int nResult = CIFWnd::SetVisible(bVisible);
    if ( bVisible )
        ResetSlots();
    return nResult;
}

// 0x72DCB0
BOOL CIFAlchemyReinforce::CanApplyMagicStone()
{
    CSOItem* pStone = m_ppSlots[SLOT_INGREDIENT]->GetSlotObject();
    const STypeID stoneType(pStone->GetRefObjData()->wTypeBits);
    if ( !stoneType.IsTypeId_3_3_11_7() && !stoneType.IsTypeId_3_3_11_1() )
        return TRUE;

    CSOItem* pTarget = m_ppSlots[SLOT_TARGET]->GetSlotObject();
    if ( pTarget->GetPositiveParamNum() < pTarget->GetRefObjData()->byExt534 )
        return TRUE;        // a free magic option place

    // All places taken: only an option the piece already carries can be raised.
    const LWString& strStoneOption = pStone->GetRefObjData()->astrParam[0];
    CSOItem::MagicParamMap* pParams = pTarget->GetMagicParams();
    for ( CSOItem::MagicParamMap::iterator it = pParams->begin(); it != pParams->end(); ++it )
    {
        CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(it->first);
        if ( pOption->m_Data.strMOptName128.compare(strStoneOption) == 0 )
            return TRUE;
    }
    return FALSE;
}

// 0x72DE50 (message map)
void CIFAlchemyReinforce::BeginMagicStoneReinforcement()
{
    if ( m_bProcessing )
        return;
    if ( m_ppSlots[SLOT_TARGET]->HasNoIcon() )
    {
        ShowAlchemyMessage(TEXT_NO_TARGET_ITEM);
        return;
    }
    if ( m_ppSlots[SLOT_INGREDIENT]->HasNoIcon() )
    {
        ShowText(L"UIIT_MSG_ENCHANT_NOT_ENOUGH_ITEM");
        return;
    }
    if ( !CanApplyMagicStone() )
    {
        ShowText(L"UIIT_MSG_AVATAR_MAGICOPTION_ADD_ERORR");
        return;
    }

    m_pEffect->SetBlendMode(1);
    m_pEffect->SetDecorationTexture(LString(s_szEffectPrepare));
    m_pEffect->SetVisible(1);
    m_bProcessing = 1;
    m_bResultReceived = 0;
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_ppSlots[i]->SetFlag64(0);
    m_bTimerRunning = 1;
    AddTimer(TIMER_REQUEST, REQUEST_TIMER_MS);
}

// 0x72E3F0
void CIFAlchemyReinforce::SnapshotTargetItem()
{
    CSOItem* pTarget = m_ppSlots[SLOT_TARGET]->GetSlotObject();
    if ( !pTarget )
        return;
    s_TargetSnapshot = *pTarget;
    s_TargetSnapshot.SetRefItemId(pTarget->GetRefItemId());
    s_TargetSnapshot.SetVariance(pTarget->GetVariance());
    s_TargetSnapshot.ApplyAllStatRolls(pTarget->GetRefObjData()->wTypeBits);
    m_dwSnapshotOptLevel = s_TargetSnapshot.GetOptLevel();
    m_dwSnapshotDurability = s_TargetSnapshot.GetDurability();
    s_strStoneOptionName.assign(m_ppSlots[SLOT_INGREDIENT]->GetSlotObject()->GetRefObjData()->astrParam[0], 0, LWString::npos);
}

// 0x72E4D0
void CIFAlchemyReinforce::SendReinforcementRequest()
{
    BYTE abySlots[SLOT_COUNT] = { 0 };
    abySlots[0] = (BYTE)m_ppSlots[SLOT_TARGET]->GetSourceSlot();
    BYTE byCount = 1;
    for ( int i = 1; i < SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = m_ppSlots[i];
        if ( !pSlot->HasNoIcon() && pSlot->m_primaryTextureName.compare(s_szSlotClosed) != 0 )
            abySlots[byCount++] = (BYTE)pSlot->GetSourceSlot();
    }
    SnapshotTargetItem();
    if ( s_byReinforceKind )
        g_InterfaceNetSender.SendAdvancedReinforcementSlots(byCount, abySlots, s_byReinforceKind);
    else
        g_InterfaceNetSender.SendReinforcementSlots(byCount, abySlots);
}

// slot 5 (0x72FE30)
void CIFAlchemyReinforce::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_EFFECT )
    {
        m_pEffect->AdvanceFrame();
        if ( !m_pEffect->GetCurrentFrame() )
        {
            KillTimer(TIMER_EFFECT);
            m_pEffect->SetVisible(0);
            ResetPending();
        }
    }
    else if ( dwTimerId == TIMER_REQUEST && m_bProcessing )
    {
        m_pEffect->AdvanceFrame();
        if ( !m_pEffect->GetCurrentFrame() )
        {
            SendReinforcementRequest();
            UnlockSlots(TIMER_REQUEST);
        }
    }
}

// (inlined in DefaultReject)
void CIFAlchemyReinforce::MoveIntoSlot(CIFSlotWithHelp* pTarget, CIFSlotWithHelp* pSource)
{
    CSOItem item;
    item = *pSource->GetSlotObject();
    item.SetQuantity(pSource->GetSlotObject()->GetOverlapCount());
    item.SetRefItemId(pSource->GetSlotObject()->GetRefItemId());
    pTarget->SetSlotObject(pSource->GetSlotObject());
    pTarget->m_slotItem = item;
    pTarget->m_slotItem.SetRefItemId(item.GetRefItemId());
    pTarget->SetSourceSlot(pSource->GetSourceIndex());
    pTarget->SetTooltipText(&pSource->m_wstrTooltip);
    pTarget->SetPrimaryTextureName(LString(pSource->m_primaryTextureName, 0, LString::npos), 0, 0);
    pTarget->SetSubKind(pSource->GetSlotKind());
    pTarget->SetHelpTarget(pSource->GetHelpTargetId());
    pTarget->SetHelpKind(pSource->GetHelpKind());
    pSource->SetAlpha(255);
}

// slot 28 (0x72E5C0)
char CIFAlchemyReinforce::DefaultReject(CGWnd* pSourceWnd, INT_PTR /*arg2*/, int /*nDepth*/)
{
    if ( m_bProcessing || m_pEffect->GetCurrentFrame() )
        return 1;
    CIFSlotWithHelp* pSource = static_cast<CIFSlotWithHelp*>(pSourceWnd);
    CIFInventory* pInventory = Inventory();
    if ( pSource->GetSlotKind() != SLOT_KIND_INVENTORY )
    {
        pSource->SetAlpha(255);
        if ( pSource->GetSlotKind() == SLOT_KIND_44 )
            pSource->ClearSlot();
        return 1;
    }
    CSOItem* pDropped = pInventory->GetItemAt(pSource->GetSourceIndex());
    SItemRecord* pRecord = pDropped->GetRefObjData();
    const STypeID type(pRecord->wTypeBits);
    CIFSlotWithHelp* pTarget = NULL;

    if ( m_ppSlots[SLOT_TARGET]->HasNoIcon() )
    {
        // Slot 0 empty: only an equipment piece goes in.
        if ( (!pRecord->IsEquipment() && !type.IsTypeId_3_1_14()) || type.IsTypeId_3_1_7() || type.IsTypeId_3_1_13() )
        {
            ShowAlchemyMessage(TEXT_NOT_EQUIPMENT);
            return 1;
        }
        if ( type.IsTypeId_3_1_6_16() )
        {
            ShowAlchemyMessage(TEXT_CANNOT_REINFORCE);
            return 1;
        }
        if ( type.IsTypeId_3_1_14() && !pRecord->adwParamType[1] )
        {
            ShowText(L"UIIT_STT_NASRUN_EVENTNASRUN_NOT_UPGRADE");
            return 1;
        }
        pTarget = m_ppSlots[SLOT_TARGET];
        m_ppSlots[SLOT_INGREDIENT]->ClearSlot();
        m_ppSlots[SLOT_INGREDIENT]->SetFlag64(1);
        m_ppSlots[SLOT_INGREDIENT]->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_STRENGTHENING_ITEM_SLOT"));
        MoveIntoSlot(pTarget, pSource);
        return 1;
    }

    CSOItem* pTargetItem = ShownInventoryItem(m_ppSlots[SLOT_TARGET]);
    if ( (pRecord->IsEquipment() || type.IsTypeId_3_1_14()) && !type.IsTypeId_3_1_7() && !type.IsTypeId_3_1_13() )
    {
        // Another equipment piece replaces the loaded one; the ingredients are dropped.
        if ( type.IsTypeId_3_1_6_16() )
        {
            ShowAlchemyMessage(TEXT_CANNOT_REINFORCE);
            return 1;
        }
        if ( type.IsTypeId_3_1_14() && !pRecord->adwParamType[1] )
        {
            ShowText(L"UIIT_STT_NASRUN_EVENTNASRUN_NOT_UPGRADE");
            return 1;
        }
        m_ppSlots[SLOT_INGREDIENT]->ClearSlot();
        m_ppSlots[SLOT_INGREDIENT]->SetFlag64(1);
        m_ppSlots[SLOT_INGREDIENT]->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_ALCHEMYBOX_TIP_STRENGTHENING_ITEM_SLOT"));
        if ( !m_ppSlots[SLOT_POWDER]->HasNoIcon() )
            CloseSlot(m_ppSlots[SLOT_POWDER]);
        MoveIntoSlot(m_ppSlots[SLOT_TARGET], pSource);
        return 1;
    }

    if ( type.IsTypeId_3_3_10_1() || type.IsTypeId_3_2_3_1() )
    {
        // An elixir: its params list the equipment kinds (TypeID3) it reinforces.
        if ( type.IsTypeId_3_2_3_1() && (pDropped->m_dwGoldAmount == (DWORD)-1 || !pDropped->m_dwGoldAmount) )
            return 1;
        const BYTE byTargetKind = STypeID(pTargetItem->GetRefObjData()->wTypeBits).GetTID3();
        const DWORD dwKindsA = pRecord->adwParamType[0];
        const DWORD dwKindsB = pRecord->adwParamType[4];
        bool bFits = false;
        for ( int nByte = 0; nByte < 4; ++nByte )
        {
            if ( byTargetKind == (BYTE)(dwKindsA >> (8 * nByte)) || byTargetKind == (BYTE)(dwKindsB >> (8 * nByte)) )
                bFits = true;
        }
        if ( !bFits )
        {
            ShowAlchemyMessage(TEXT_ELIXIR_MISMATCH);
            return 1;
        }
        pTarget = m_ppSlots[SLOT_INGREDIENT];
        s_byReinforceKind = REINFORCE_ELIXIR;
        m_ppSlots[SLOT_POWDER]->ClearSlot();
        m_ppSlots[SLOT_POWDER]->SetFlag64(1);
        if ( STypeID(pTargetItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
        {
            m_ppSlots[SLOT_POWDER]->SetPrimaryTextureName(LString(s_szSlotClosed), 0, 0);
            m_ppSlots[SLOT_POWDER]->SetFlag64(0);
        }
        MoveIntoSlot(pTarget, pSource);
        return 1;
    }

    if ( type.IsTypeId_3_3_10_2() )
    {
        // A lucky powder: an elixir must be loaded, the powder's degree is the piece's.
        if ( !pTargetItem )
            return 1;
        CSOItem* pElixir = ShownInventoryItem(m_ppSlots[SLOT_INGREDIENT]);
        if ( !pElixir || !STypeID(pElixir->GetRefObjData()->wTypeBits).IsTypeId_3_3_10_1() )
        {
            ShowText(L"UIIT_MSG_REINFORCE_NOT_LOAD_INGREDIENT");
            return 1;
        }
        if ( pRecord->adwParamType[0] != ItemDegree(pTargetItem->GetRefObjData()) )
        {
            ShowAlchemyMessage(TEXT_POWDER_MISMATCH);
            return 1;
        }
        s_byReinforceKind = REINFORCE_ELIXIR;
        MoveIntoSlot(m_ppSlots[SLOT_POWDER], pSource);
        return 1;
    }

    const bool bMagicStone = type.IsTypeId_3_3_11_2();
    if ( !bMagicStone && !type.IsTypeId_3_3_11_1() && !type.IsTypeId_3_3_11_7() )
        return 1;
    if ( !pTargetItem )
        return 1;
    const SItemRecord* pTargetRecord = pTargetItem->GetRefObjData();
    if ( pRecord->adwParamType[0] != ItemDegree(pTargetRecord) )
    {
        ShowText(L"UIIT_MSG_ENCHANT_EQUIPCLASS_MISMATCH");
        return 1;
    }
    const STypeID targetType(pTargetRecord->wTypeBits);
    ItemGroupSet groups;
    CIFSlotWithHelp* pIngredientTarget = NULL;

    if ( !bMagicStone )
    {
        // An attribute stone (3/3/11/1, 3/3/11/7): the item groups of its option (param 1).
        SMagicOptionRecord* pOption = g_GlobalDataManager.FindMagicOptionByName(LWString(pRecord->astrParam[0]));
        for ( int i = 0; i < 10; ++i )
        {
            if ( pOption )
                groups.insert(pOption->astrAvailItemGroup[i]);
        }
        if ( pOption->strMOptName128 == L"MATTR_REPAIR" )
        {
            groups.clear();
            groups.insert(LWString(kGroupHonor));
        }

        int nMatch;
        if ( (pTargetItem->HasRepairParam() && HasGroup(groups, kGroupHonor))
             || (pTargetRecord->IsWeapon() && HasGroup(groups, kGroupWeapon))
             || (targetType.IsShield() && HasGroup(groups, kGroupShield)) )
        {
            nMatch = 1;
        }
        else
        {
            nMatch = MatchArmorOrAccessory(targetType, groups);
            if ( nMatch < 0 )
            {
                if ( !targetType.IsTypeId_3_1_14() )
                {
                    ShowText(L"UIIT_STRGERR_CANNOT_BE_USED_TO_TARGET");
                    return 1;
                }
                // An avatar piece: without the armlet group the stone is not loaded, and (unlike the
                // other kinds) no message tells why.
                nMatch = HasGroup(groups, kGroupAvatarArmlet) ? 1 : 2;
            }
        }
        if ( nMatch == 1 )
            pIngredientTarget = m_ppSlots[SLOT_INGREDIENT];
        else if ( nMatch == 0 )
            ShowText(L"UIIT_STRGERR_CANNOT_BE_USED_TO_TARGET");
        s_byReinforceKind = REINFORCE_ATTRIBUTE_STONE;
    }
    else
    {
        // A magic stone (3/3/11/2): the item groups are the comma list of param 4.
        LWString strList(pRecord->astrParam[3]);
        size_t nPos = 0;
        LWString strToken;
        while ( SplitToken(strList, &strToken, L",", &nPos) )
            groups.insert(strToken);

        int nMatch;
        // Not in the original (fix): a repairable piece matches the "honor" group, as with the attribute
        // stones above; the original takes "weapon".
        if ( (pTargetItem->HasRepairParam() && HasGroup(groups, kGroupHonor))
             || (pTargetRecord->IsWeapon() && HasGroup(groups, kGroupWeapon))
             || (targetType.IsShield() && HasGroup(groups, kGroupShield)) )
        {
            nMatch = 1;
        }
        else
        {
            nMatch = MatchArmorOrAccessory(targetType, groups);
            if ( nMatch < 0 )
            {
                ShowText(L"UIIT_STRGERR_CANNOT_BE_USED_TO_TARGET");
                return 1;
            }
        }
        if ( nMatch == 1 )
            pIngredientTarget = m_ppSlots[SLOT_INGREDIENT];
        else
            ShowText(L"UIIT_STRGERR_CANNOT_BE_USED_TO_TARGET");
        s_byReinforceKind = REINFORCE_MAGIC_STONE;
    }

    // A stone takes no powder: the powder slot is closed even when the stone does not fit.
    CloseSlot(m_ppSlots[SLOT_POWDER]);
    if ( pIngredientTarget )
        MoveIntoSlot(pIngredientTarget, pSource);
    return 1;
}
