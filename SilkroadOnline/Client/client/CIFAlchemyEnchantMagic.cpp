#include "CIFAlchemyEnchantMagic.h"
#include "CIFSlotWithHelp.h"
#include "CIFDecoratedStatic.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the magic options
#include "CSOItem.h"
#include "TypeID.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/MagicOptionData.h"               // CMagicOptionData
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB610 (registration call 0xD6F770): "CIFAlchemyEnchantMagic", sizeof 0x380, base CIFWnd.
SGWndRuntimeClass g_CIFAlchemyEnchantMagicRuntimeClass("CIFAlchemyEnchantMagic", CIFAlchemyEnchantMagic::CreateObject,
                                                       CIFAlchemyEnchantMagic::DestroyObject, &g_CIFWndRuntimeClass,
                                                       sizeof(CIFAlchemyEnchantMagic), 0);

// 0xDB2844: the CIFAlchemyEnchantMagic message map (OnEnchantClicked 0x723460), walked by the
// dispatcher.
BEGIN_MSGMAP(CIFAlchemyEnchantMagic, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CIFAlchemyEnchantMagic::OnEnchantClicked)   // 0x723460
END_MSGMAP()

namespace
{
    const char* const s_szSlotClosed    = "interface\\alchemy\\alcm_slot_closed.ddj";
    const char* const s_szEffectPrepare = "interface\\alchemy\\alcm_effect_prepare.ddj";
    const char* const s_szEffectSuccess = "interface\\alchemy\\alcm_effect_success.ddj";
    const char* const s_szEffectFail    = "interface\\alchemy\\alcm_effect_fail_1.ddj";

    const DWORD SLOT_KIND_INVENTORY     = 70;   // a slot of the inventory window
    const DWORD SLOT_KIND_44            = 44;   // given back emptied
    const DWORD EFFECT_TIMER_MS         = 50;
    const DWORD PROTECTED_OPTION_VALUE  = 6;    // the option value a protecting stone guards

    // CGInterface::ShowSystemMessage channels, texts and colour.
    const int   SYSMSG_ALCHEMY          = 18;
    const int   SYSMSG_ENCHANT          = 22;
    const DWORD kSystemMessageColor     = 0xFFDBC99B;
    const int   TEXT_LUCK_STONE         = 100;
    const int   TEXT_IMMORTAL_STONE     = 101;
    const int   TEXT_STEADY_STONE       = 102;
    const int   TEXT_SLOTS_EMPTY        = 103;
    const int   TEXT_NOT_A_STONE        = 104;
    const int   TEXT_NOT_EQUIPMENT      = 21525;
    const int   TEXT_STONE_DEGREE       = 21537;

    // A protecting stone and the option it guards.
    struct SProtectingStone
    {
        const wchar_t* pszOption;       // SMagicOptionRecord::strMOptName128
        const wchar_t* pszStone;        // the stone's CodeName128
        int            nTextId;
    };
    const SProtectingStone s_aProtectingStones[3] =
    {
        { L"MATTR_ATHANASIA", L"ITEM_ETC_ARCHEMY_MAGICSTONE_ATHANASIA", TEXT_IMMORTAL_STONE },   // 0xD8FECC
        { L"MATTR_LUCK",      L"ITEM_ETC_ARCHEMY_MAGICSTONE_LUCK",      TEXT_LUCK_STONE },       // 0xD8FE64
        { L"MATTR_SOLID",     L"ITEM_ETC_ARCHEMY_MAGICSTONE_SOLID",     TEXT_STEADY_STONE },     // 0xD8FE94
    };

    CIFInventory* Inventory()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    void ShowEnchantMessage(int nType, int nTextId)
    {
        g_pCGInterface->ShowSystemMessage(nType, nTextId, kSystemMessageColor, 0, 1);
    }

    // The degree of an equipment piece (ItemClass 1 .. 3 = degree 1, ...).
    WORD ItemDegree(const SItemRecord* pRecord)
    {
        return (BYTE)((pRecord->byExt1D0 - 1) / 3 + 1);
    }

    // (inlined in DefaultReject) pTarget shows a copy of the item of pSource.
    void MoveIntoSlot(CIFSlotWithHelp* pTarget, CIFSlotWithHelp* pSource)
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
}

// 0x722C20
CIFAlchemyEnchantMagic::CIFAlchemyEnchantMagic()   // : CIFWnd() (0x654520)
{
    m_bRequested = 0;
    m_byResult   = 0;
    m_ppSlots    = NULL;
}

// 0x722C60 (scalar deleting 0x722D90)
CIFAlchemyEnchantMagic::~CIFAlchemyEnchantMagic()
{
    if ( m_ppSlots )
    {
        free(m_ppSlots);   // an operator new table (malloc in this CRT)
        m_ppSlots = NULL;
    }
    // ~CIFWnd (0x653720) - implicit.
}

// 0x722D20
CIFAlchemyEnchantMagic* CIFAlchemyEnchantMagic::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFAlchemyEnchantMagic));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFAlchemyEnchantMagic();
}

// 0x722BF0
void CIFAlchemyEnchantMagic::DestroyObject(CIFAlchemyEnchantMagic* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFAlchemyEnchantMagic();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x722C50)
void* CIFAlchemyEnchantMagic::GetClassMetadataAddress()
{
    return &g_CIFAlchemyEnchantMagicRuntimeClass;
}

// slot 1 (0x722D10): the dword at record+0x0C (0xEEB61C).
INT_PTR CIFAlchemyEnchantMagic::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFAlchemyEnchantMagicRuntimeClass.pParent;
}

// slot 3 (0x722C10)
void* CIFAlchemyEnchantMagic::GetSharedDispatchMetadata()
{
    return &g_CIFAlchemyEnchantMagicMessageMap;
}

// slot 10 (0x722CA0)
char CIFAlchemyEnchantMagic::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 23 (0x7230E0)
int CIFAlchemyEnchantMagic::SetVisible(unsigned char bVisible)
{
    int nResult = CIFWnd::SetVisible(bVisible);
    if ( bVisible )
        ResetSlots();
    return nResult;
}

// slot 5 (0x722E40)
void CIFAlchemyEnchantMagic::OnTimer(DWORD /*dwTimerId*/)
{
    m_pEffect->AdvanceFrame();
    if ( m_pEffect->GetCurrentFrame() )
        return;

    if ( m_bStoneApplied )
    {
        m_bStoneApplied = 0;
        KillTimer(TIMER_EFFECT);
        m_pEffect->SetVisible(0);
        return;
    }
    if ( m_pEffect->GetDecorationTextureName()->compare(s_szEffectPrepare) != 0 )
    {
        KillTimer(TIMER_EFFECT);
        m_pEffect->SetVisible(0);
        return;
    }

    if ( m_byResult & RESULT_SUCCESS )
    {
        m_pEffect->SetDecorationTexture(LString(s_szEffectSuccess));
        g_pSoundBody->PlayUiSound(L"snd_elixir_success");
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_ENCHANT_SUCCEED")->c_str());
    }
    else if ( m_byResult & RESULT_FAILURE )
    {
        m_pEffect->SetBlendMode(CIFDecoratedStatic::BLEND_NORMAL);
        m_pEffect->SetDecorationTexture(LString(s_szEffectFail));
        g_pSoundBody->PlayUiSound(L"snd_elixir_failure");
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_MSG_ENCHANT_FAILED")->c_str());
    }
}

// 0x723060
void CIFAlchemyEnchantMagic::ResetSlots()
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

// 0x723460
void CIFAlchemyEnchantMagic::OnEnchantClicked()
{
    if ( !m_bRequested )
        BeginEnchant();
}

// 0x723120
void CIFAlchemyEnchantMagic::BeginEnchant()
{
    if ( m_ppSlots[SLOT_TARGET]->HasNoIcon() || m_ppSlots[SLOT_STONE]->HasNoIcon() )
    {
        ShowEnchantMessage(SYSMSG_ENCHANT, TEXT_SLOTS_EMPTY);
        return;
    }

    CSOItem* pTarget = m_ppSlots[SLOT_TARGET]->GetSlotObject();
    CSOItem* pStone  = m_ppSlots[SLOT_STONE]->GetSlotObject();
    if ( pTarget && pStone )
    {
        m_bStoneApplied = 0;
        CSOItem::MagicParamMap* pParams = pTarget->GetMagicParams();
        for ( CSOItem::MagicParamMap::iterator it = pParams->begin(); it != pParams->end(); ++it )
        {
            DWORD dwValue = it->second;
            CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(it->first);
            for ( int nStone = 0; nStone < 3; ++nStone )
            {
                const SProtectingStone& stone = s_aProtectingStones[nStone];
                if ( pOption->m_Data.strMOptName128.compare(stone.pszOption) == 0
                     && pStone->GetRefObjData()->strCodeName == stone.pszStone && dwValue == PROTECTED_OPTION_VALUE )
                {
                    ShowEnchantMessage(SYSMSG_ENCHANT, stone.nTextId);
                    m_bStoneApplied = 1;
                }
            }
            if ( m_bStoneApplied )
            {
                // The stone guards the option: the effect plays at once.
                m_pEffect->SetBlendMode(CIFDecoratedStatic::BLEND_ADDITIVE);
                g_pSoundBody->PlayUiSound(L"snd_elixir_use");
                AddTimer(TIMER_EFFECT, EFFECT_TIMER_MS);
                m_pEffect->SetDecorationTexture(LString(s_szEffectPrepare));
                m_pEffect->SetVisible(1);
                m_pEffect->SetDecorationProgress(0);
                return;
            }
        }
    }

    // The original reads the source slots of the loaded slots (and counts the open ones) without
    // sending anything; only the request mark remains.
    m_ppSlots[SLOT_TARGET]->GetSourceSlot();
    for ( int i = 1; i < SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = m_ppSlots[i];
        if ( !pSlot->HasNoIcon() && pSlot->m_primaryTextureName.compare(s_szSlotClosed) != 0 )
            pSlot->GetSourceSlot();
    }
    m_bRequested = 1;
}

// slot 28 (0x723470)
char CIFAlchemyEnchantMagic::DefaultReject(CGWnd* pSourceWnd, INT_PTR /*nArg2*/, int /*nDepth*/)
{
    CIFSlotWithHelp* pSource = static_cast<CIFSlotWithHelp*>(pSourceWnd);
    CIFInventory* pInventory = Inventory();
    if ( pSource->GetSlotKind() != SLOT_KIND_INVENTORY )
    {
        pSource->SetAlpha(255);
        if ( pSource->GetSlotKind() == SLOT_KIND_44 )
            pSource->ClearSlot();
        return 1;
    }

    SItemRecord* pRecord = pInventory->GetItemAt(pSource->GetSourceIndex())->GetRefObjData();
    const STypeID type(pRecord->wTypeBits);
    const bool bEquipment = pRecord->IsEquipment() && !type.IsTypeId_3_1_7() && !type.IsTypeId_3_1_13();
    CIFSlotWithHelp* pTarget = NULL;

    if ( m_ppSlots[SLOT_TARGET]->HasNoIcon() )
    {
        // Slot 0 empty: only an equipment piece goes in.
        if ( !bEquipment )
        {
            ShowEnchantMessage(SYSMSG_ALCHEMY, TEXT_NOT_EQUIPMENT);
            return 1;
        }
        pTarget = m_ppSlots[SLOT_TARGET];
        m_ppSlots[SLOT_STONE]->ClearSlot();
        m_ppSlots[SLOT_STONE]->SetFlag64(1);
    }
    else
    {
        CSOItem* pTargetItem = pInventory->GetItemAt(m_ppSlots[SLOT_TARGET]->GetSourceSlot());
        if ( bEquipment )
        {
            // Another equipment piece replaces the loaded one; the stone is dropped.
            m_ppSlots[SLOT_STONE]->ClearSlot();
            m_ppSlots[SLOT_STONE]->SetFlag64(1);
            pTarget = m_ppSlots[SLOT_TARGET];
        }
        else
        {
            if ( !type.IsTypeId_3_3_11_1() )
            {
                ShowEnchantMessage(SYSMSG_ENCHANT, TEXT_NOT_A_STONE);
                return 1;
            }
            if ( !pTargetItem )
                return 1;
            // The stone's degree range (param 2: low word the highest, high word the lowest degree).
            WORD wMaxDegree = LOWORD(pRecord->adwParamType[1]);
            WORD wMinDegree = HIWORD(pRecord->adwParamType[1]);
            WORD wDegree    = ItemDegree(pTargetItem->GetRefObjData());
            if ( wMinDegree > wDegree || wDegree > wMaxDegree )
            {
                ShowEnchantMessage(SYSMSG_ENCHANT, TEXT_STONE_DEGREE);
                return 1;
            }
            pTarget = m_ppSlots[SLOT_STONE];
        }
    }

    if ( pTarget )
        MoveIntoSlot(pTarget, pSource);
    return 1;
}
