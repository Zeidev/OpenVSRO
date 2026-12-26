#include "NavMesh_new/RegionManagerBody.h"      // SNavCallBack (winsock2.h before windows.h)
#include "CIFCOSManager.h"
#include "CIFCOSStatus.h"
#include "CIFAction.h"
#include "CIFSlotWithHelp.h"
#include "CIFSlotWithHelpEx.h"                // g_CIFSlotWithHelpExRuntimeClass
#include "CIFDelayGaugeBoard.h"
#include "CIFCOSCommand.h"                      // the pet command icons and tooltips
#include "CSkillRunTimeManager.h"
#include "CIFSkill.h"                  // the skill window's learned masteries / skills
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CIFPopupWnd.h"                        // the magic-option skill popup (0x680B20)
#include "CICUser.h"                           // GetEquipSlotFromTypeId (0x9DB5E0)
#include "CIFInventory.h"
#include "CIFSlotWithHelpForPackage.h"           // g_CIFSlotWithHelpForPackageRuntimeClass
#include "SGWndRuntimeClass.h"
#include "BUF_CHARACTER_STATUS.h"          // the pet inventory buff stream
#include "CTextureCache.h"                      // Acquire / ReleaseCachedTextureByName
#include "CIFHelperBubbleWindow.h"              // SetTipText
#include "CNIFUnderMenuBar.h"
#include "CGInterface.h"                        // g_pCGInterface: the two tooltip bubbles, the delay managers, GetMainPopup
#include "ItemReuseDelayManager.h"              // CItemReuseDelayManager
#include "SkillCoolTimeManager.h"               // CSkillCoolTimeManager
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.FindSkillDataOnDemand
#include "CCObjCharacter.h"                     // the equipped set pieces of the set help
#include "Data/CSkillData.h"                    // CSkillData (record, 'lnks' parameter)
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/ActionWndData.h"                 // SActionWndRecord
#include "CICPlayer.h"                          // g_pLocalPlayer, GetCosDataMgr
#include "CCOSDataMgr.h"                        // m_dwCurrentCosId
#include "CGame.h"                              // g_Game.GetCurrentServerTimeT
#include "SRentItemRecord.h"
#include "TypeID.h"                             // STypeID
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwFrameTime (0x0110F800)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CTextStringManager.h"                // g_TextStringManager (the UIIT_ / PARAM_ texts)
#include "CNInterfaceResource.h"               // g_NInterfaceResource.GetInterface (window 168)
#include "CNIFEnchantWnd.h"                    // window 168
#include "CNIFAlchemyWnd.h"                    // s_byActivePage
#include "CPMLParser.h"                        // IsSml2Text
#include "CIFStatic.h"                         // g_CIFStaticRuntimeClass (the effect child)
#include "CObjChild.h"                         // g_CObjChildRuntimeClass
#include "Data/MasteryData.h"                   // CMasteryData / SMasteryRecord
#include "Data/SSkillTooltipInfo.h"             // SSkillTooltipInfo (CSkillData::BuildSkillTooltip)
#include "SMasterySlotTable.h"                  // SMasterySlotTable::ContainsSkill
#include "Data/LevelData.h"                     // SLevelRecord
#include "Data/MagicOptionData.h"               // SMagicOptionRecord (AvailItemGroup)
#include "Data/CCharacterData.h"                // CCharacterData::GetRecord (the monster of a special consumable)
#include "CGhachaItemSetData.h"                  // the gacha item sets (GetPreviewReinforcementLevel)
#include "SRefSetItemGroup.h"                    // the set of an item (AppendEquipmentSetHelp)
#include "SSetItemList.h"                       // the pieces of a set key
#include "SMagicOptGroupRecord.h"               // the bonus option groups of a set tier
#include "SSiegeItemForgeRecord.h"              // the fortress forge (AppendItemPriceInfo)
#include "SSiegeItemForgeEntry.h"
#include "CSOPackageItem.h"                      // the package object (AppendItemPriceInfo)
#include "Data/CRefPackageItemData.h"
#include "CIFStoreForPackage.h"                   // FindItemPrice (the market price of trade goods)
#include "CIFStall.h"                             // IsOwnStall
#include "Data/SPackagePaymentData.h"
#include "CCharacterDependentData.h"             // g_charDependentData (guild roles, party)
#include "SPartyInfo.h"
#include "SItemOptAbilityRecord.h"              // the option levels of a devil spirit
#include "SItemOptLevelRecord.h"
#include "IFDrawHelpers.h"                     // IFDraw::DrawQuadFan, g_RStateMgr (the number / mark quads)
#include "CIGIDObject.h"                        // CIGIDObject::GetGidObject (the summoned COS)
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer (the 0xB04C client error message)
#include "CProcess.h"                          // CProcess::DispatchToHandlers
#include "CGFXMainFrame.h"                     // g_pMainFrame->m_pProcess
#include "CMessageBoxManager.h"                // CreateMessageBox / HasMessageBox
#include "CIFMessageBox.h"                     // g_CIFMessageBoxRuntimeClass, SetParam, SwitchBoxType
#include "CInterfaceNetSender.h"           // g_InterfaceNetSender.RequestActionOnTarget
#include "SDisplayConfig.h"                    // GetCurrentDisplayConfig (screen size)
#include "BSLib/BSDebug.h"                     // BSAssertDialog
#include <intrin.h>                            // __debugbreak
#include <new>                                  // placement new
#include "CNIFCollectionWnd.h"
#include "CNIFCollectionMsgBox.h"
#include "CIF_NPCWindow.h"
#include "CIF_NPCTalk.h"
#include <stdio.h>                              // sprintf_s
#include <stdlib.h>                             // rand, _itoa_s
#include <string.h>                             // strlen
#include "WStringFormat.h"               // FormatWString (0x653A20)
#include "CImitationObj.h"                      // the fortress structure previews (UseItem)
#include "CEntityManager.h"                     // g_pEntityManager->CreateEntity
#include "CNIFWorldMap.h"                       // the world map's markers (UseItem)
#include "SEventZoneRecord.h"                   // the fortress zones (UseItem)
#include "CIFStore.h"                            // the old item store (OnSlotAction, kind 15)
#include "CIFExchange.h"                         // the exchange locks (OnSlotAction)
#include "CIFStorageRoom.h"                      // the (guild) storage (OnSlotAction)
#include "CIFCOS.h"                              // the pet window (OnSlotAction)
#include "CIFCOSInventory.h"
#include "CIFGhaCha.h"                           // IsDrawing
#include "CNIFSocketWnd.h"                       // the socket page (OnSlotAction)
#include "Data/SpecialItemSet.h"                  // GetSpecialItemSet (the quick sale)
#include "SMagicAttributeText.h"                // Find / FormatAvatarAttributeDescription
#include "SGuildMember.h"               // the guild roles of a fortress item
#include "SGuildInfo.h"                 // the guild level / fortress
#include "SSkillListEntry.h"            // the mastery levels
#include "CIFTargetWindow.h"             // the target window (16)

// --- the main popup panels ---

// --- the source windows of a quick-bar item (unported) ---
// --- free helpers not ported yet ---

namespace
{
    // The text of a UIIT_ / PARAM_ key (g_TextStringManager 0x8C9C30) as a C string.
    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
    // The text of a record key (0x8C9BB0) as a C string.
    const wchar_t* Text(const LWString& strKey)
    {
        return g_TextStringManager.GetText(strKey)->c_str();
    }

    const DWORD kColorWhite          = 0xFFFFFFFF;
    const DWORD kColorMagicCapacity  = 0xFFEFDAA4;
    const DWORD kColorSealRepair     = 0xFFFF75F2;    // a sealed item with a repair parameter
    const DWORD kColorSeal           = 0xFFFFD953;
    const DWORD kColorSetName        = 0xFF6CE675;
    const DWORD kColorUnusedSocket   = 0xFFC8C8C8;
    const DWORD kColorRequirement    = 0xFFEFDAA4;    // the next-level requirement lines
    const DWORD kColorUnmet          = 0xFFFF4A4A;    // a requirement the player does not meet
    const DWORD kColorEquipmentClass = 0xFFEFDAA4;    // matches kItemTypeLineColor (item type & mounting part)

    const DWORD kPetInventoryBuffCode = 0x42435331;   // passed to SItemExtraData::FindStream (unused there)
}

// --- runtime-class record ---
// 0x00EE9B18 (registered at 0xD6BD80): "CIFSlotWithHelp", sizeof 0x6C8, base CIFWnd.
SGWndRuntimeClass g_CIFSlotWithHelpRuntimeClass("CIFSlotWithHelp", CIFSlotWithHelp::CreateObject,
                                                CIFSlotWithHelp::DestroyObject,
                                                &g_CIFWndRuntimeClass,
                                                sizeof(CIFSlotWithHelp), 0);

int                 CIFSlotWithHelp::s_nInstanceCount = 0;      // 0x00EE9B0C
BYTE                CIFSlotWithHelp::s_bItemOperationLocked = 0;   // 0x00EE9B10
BOOL                CIFSlotWithHelp::s_bRefreshHoverTooltip = FALSE;   // 0x00EE9B14
LList<CIFSlotWithHelp*>::Type* CIFSlotWithHelp::s_pSharedList = NULL;   // 0x00EE9B08

namespace
{
    const DWORD FRONT_COLOR_UNUSABLE = 0x80004B7E;   // ApplySlotState 4

    // The shared overlay pictures in the order OnCreate acquires and the destructor releases them.
    struct SOverlayTexture
    {
        const char* pszName;
        int         nIndex;      // m_apOverlayTex index
    };
    const SOverlayTexture s_aOverlayTextures[CIFSlotWithHelp::OVERLAY_COUNT] =
    {
        { "interface\\ifcommon\\com_item_exchange.ddj", CIFSlotWithHelp::OVERLAY_EXCHANGE },
        { "interface\\skill\\skill_delay.ddj",          CIFSlotWithHelp::OVERLAY_SKILL_DELAY },
        { "interface\\skill\\skill_charge.ddj",         CIFSlotWithHelp::OVERLAY_SKILL_CHARGE },
        { "interface\\ifcommon\\com_item_select.ddj",   CIFSlotWithHelp::OVERLAY_SELECT },
        { "icon\\icon_item_broken.ddj",                 CIFSlotWithHelp::OVERLAY_ITEM_BROKEN },
        { "icon\\icon_disable.ddj",                     CIFSlotWithHelp::OVERLAY_DISABLE },
        { "icon\\icon_item_warning.ddj",                CIFSlotWithHelp::OVERLAY_ITEM_WARNING },
        { "icon\\icon_mall_repair.ddj",                 CIFSlotWithHelp::OVERLAY_MALL_REPAIR },
        { "icon\\icon_mall_transgender.ddj",            CIFSlotWithHelp::OVERLAY_MALL_TRANSGENDER },
        { "icon\\item\\etc\\icon_edge_rare.ddj",        CIFSlotWithHelp::OVERLAY_EDGE_RARE },
        { "interface\\pet\\pt_edge_effect.ddj",         CIFSlotWithHelp::OVERLAY_PET_EDGE },
        { "interface\\pet\\pt_life_effect.ddj",         CIFSlotWithHelp::OVERLAY_PET_LIFE },
        { "icon\\item\\etc\\icon_edge_nasrun.ddj",      CIFSlotWithHelp::OVERLAY_EDGE_NASRUN },
    };
    const char* const s_aszEffectTextures[CIFSlotWithHelp::EFFECT_COUNT] =
    {
        "effect\\icon\\int_effect.ddj",
        "effect\\icon\\int_effect_02.ddj",
        "effect\\icon\\icon_effect.ddj",
    };

    // The numbered picture names (sprintf_s into a 256-byte buffer as the original does).
    LString CoolTimeTextureName(int nIndex)
    {
        char szName[256];
        sprintf_s(szName, sizeof(szName), "effect\\icon\\cool_time_%d.ddj", nIndex);
        return LString(szName);
    }
    LString NumberTextureName(int nIndex)
    {
        char szName[256];
        sprintf_s(szName, sizeof(szName), "interface\\item_number\\item_number_%d.ddj", nIndex);
        return LString(szName);
    }
    LString AlchemyTextureName(int nIndex)   // nIndex 1 .. 20
    {
        char szName[256];
        sprintf_s(szName, sizeof(szName), "interface\\alchemy\\alcm_cha_%02d.ddj", nIndex);
        return LString(szName);
    }

    // The ms since the running timer last fired (the original's g_dwFrameTime - s_pCurrentTimer+8).
    int ElapsedSinceLastFire()
    {
        return (int)(g_dwFrameTime - CObjChild::s_pCurrentTimer->dwLastFireTime);
    }
}

// 0x673C80
CIFSlotWithHelp::CIFSlotWithHelp()   // : CIFWnd() (0x654520), m_slotItem (0x8BEF90), m_wstrHelpText
{
    m_pItem = NULL;
    m_pPackageObject = NULL;
    m_nSourceSlot = -1;
    m_nSourceIndex = -1;
    m_nIconWidth = 64;
    m_nIconHeight = 64;
    m_bSlotEnabled = 1;
    m_nHelpKind = -1;
    m_dwHelpTargetId = (DWORD)-1;
    SetFlag64(1);
    SetPrimaryTextureName(LString(""), 0, 0);
    m_dwSubKind = 0;
    m_dwSlotKind = 0;
    m_bTooltipShown = 0;
    m_bBroken = 0;
    m_bExchangeMarked = 0;
    m_bSlotState = 0;
    m_nTooltipContext = 0;
    m_nFlashTick1 = 0;
    m_nFlashTick2 = 0;
    m_nSparkleFrame = 0;
    m_nEffectFrame = 0;
    m_nTick5 = 0;
    m_n674 = 0;
    m_b678 = 0;
    m_b596 = 0;
    m_nShownNumber = -1;
    m_bShowOverlapCount = 1;

    ++s_nInstanceCount;
    if ( !s_pSharedList )
        s_pSharedList = new LList<CIFSlotWithHelp*>::Type;

    m_nSlotIndex = -1;
    m_fOverlayAlpha = 0.0f;
    m_dw6B0 = 0;
    m_bGachaAnimating = 0;
    m_byGachaFrame = 0;
    m_pEffectWnd = NULL;
    m_bShowDegree = 1;
    m_bRelatedTooltipShown = FALSE;
    m_dwSlotWindowKind = 0;
}

// 0x66ABC0
CIFSlotWithHelp::~CIFSlotWithHelp()
{
    // The shared pictures OnCreate acquired (the cache counts references).
    for ( int i = 0; i < OVERLAY_COUNT; ++i )
        ReleaseCachedTextureByName(LString(s_aOverlayTextures[i].pszName));
    for ( int i = 0; i < EFFECT_COUNT; ++i )
        ReleaseCachedTextureByName(LString(s_aszEffectTextures[i]));
    for ( int i = 0; i < COOLTIME_TEXTURE_COUNT; ++i )
        ReleaseCachedTextureByName(CoolTimeTextureName(i));

    --s_nInstanceCount;
    if ( s_pSharedList && s_nInstanceCount <= 0 )
    {
        s_pSharedList->clear();
        delete s_pSharedList;   // operator new(0xC) / free
        s_pSharedList = NULL;
    }

    for ( int i = 0; i < NUMBER_TEXTURE_COUNT; ++i )
        ReleaseCachedTextureByName(NumberTextureName(i));
    for ( int i = 1; i <= ALCHEMY_TEXTURE_COUNT; ++i )
        ReleaseCachedTextureByName(AlchemyTextureName(i));

    m_pItem = NULL;
    m_pPackageObject = NULL;
    if ( m_pEffectWnd )
    {
        CGWnd::ScheduleWindowDelete(m_pEffectWnd);
        m_pEffectWnd = NULL;
    }
    // m_wstrHelpText, m_slotItem (0x8BEDD0), then ~CIFWnd (0x653720) - implicit.
}

// 0x674A50
CIFSlotWithHelp* CIFSlotWithHelp::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSlotWithHelp));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSlotWithHelp();
}

// 0x666390
void CIFSlotWithHelp::DestroyObject(CIFSlotWithHelp* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSlotWithHelp();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x66B430)
void* CIFSlotWithHelp::GetClassMetadataAddress()
{
    return &g_CIFSlotWithHelpRuntimeClass;
}

// slot 1 (0x66B450): the dword at record+0x0C (0xEE9B24).
INT_PTR CIFSlotWithHelp::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSlotWithHelpRuntimeClass.pParent;
}

// slot 10 (0x66B460)
char CIFSlotWithHelp::OnCreate(int /*nParam*/)
{
    for ( int i = 0; i < OVERLAY_COUNT; ++i )
        m_apOverlayTex[s_aOverlayTextures[i].nIndex] =
            AcquireCachedTextureByName(LString(s_aOverlayTextures[i].pszName));
    for ( int i = 0; i < EFFECT_COUNT; ++i )
        m_apEffectTex[i] = AcquireCachedTextureByName(LString(s_aszEffectTextures[i]));
    for ( int i = 0; i < COOLTIME_TEXTURE_COUNT; ++i )
        m_apCoolTimeTex[i] = AcquireCachedTextureByName(CoolTimeTextureName(i));

    m_nFlashTick1 = 0;
    m_nFlashTick2 = 0;
    m_nSparkleFrame = 0;
    m_nEffectFrame = 0;
    m_nTick5 = 0;
    m_n674 = 0;
    m_b678 = 0;

    for ( int i = 0; i < NUMBER_TEXTURE_COUNT; ++i )
        m_apNumberTex[i] = AcquireCachedTextureByName(NumberTextureName(i));
    for ( int i = 0; i < ALCHEMY_TEXTURE_COUNT; ++i )
        m_apAlchemyTex[i] = AcquireCachedTextureByName(AlchemyTextureName(i + 1));

    const int aHitAdjust[4] = { -2, -2, 2, 2 };
    SetHitAdjust(aHitAdjust);
    return 1;
}

// slot 12 (0x666550)
void CIFSlotWithHelp::UpdateChildrenAndOrder()
{
}

// slot 5 (0x66BCF0)
void CIFSlotWithHelp::OnTimer(DWORD dwTimerId)
{
    switch ( dwTimerId )
    {
    case TIMER_FLASH_1:
        if ( --m_nFlashTick1 <= 0 )
        {
            m_nFlashTick1 = 0;
            KillTimer(dwTimerId);
        }
        return;

    case TIMER_FLASH_2:
        if ( --m_nFlashTick2 <= 0 )
        {
            m_nFlashTick2 = 0;
            KillTimer(dwTimerId);
        }
        return;

    case TIMER_SPARKLE:
        if ( --m_nSparkleFrame <= 0 )
            m_nSparkleFrame = 32;
        return;

    case TIMER_EFFECT:
    case TIMER_EFFECT_2:
        if ( --m_nEffectFrame <= 0 )
            m_nEffectFrame = 9;
        return;

    case TIMER_5:
        if ( --m_nTick5 <= 0 )
        {
            m_nTick5 = 0;
            KillTimer(dwTimerId);
        }
        return;

    case TIMER_REMAIN_TIME:
        if ( m_pItem )
        {
            if ( GetSlotKind() != SLOT_KIND_QUICKBAR && m_pItem->DecreaseRemainTime(ElapsedSinceLastFire()) == 0 )
                ApplySlotState(4);
            if ( CGWnd::s_pHoverWindow == this )
                ShowTooltip();
            if ( !m_pItem->IsRemainTimeRunning() )
                KillTimer(TIMER_REMAIN_TIME);
        }
        return;

    case TIMER_SKILL_LINK:
    {
        SSkillUsage* pRunning = g_pCGInterface->m_pSkillRunTime->FindSkill(GetHelpTargetId());
        // An unknown skill that is not running leaves the number (the original tests the skill's
        // parameter block, skill + 4, never NULL, and reads the 'lnks' pointer of the NULL skill).
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(GetHelpTargetId());
        if ( pRunning )
            SetShownNumber((int)(pRunning->nMaxCount - pRunning->nCount));
        else if ( pSkill && pSkill->m_params.pLnks )
            SetShownNumber((int)pSkill->m_params.pLnks[2]);
        return;
    }

    case TIMER_ACTION:
    {
        if ( GetSubKind() != SLOT_KIND_ACTION && GetSlotKind() != SLOT_KIND_ACTION )
        {
            KillTimer(TIMER_ACTION);
            return;
        }
        if ( CGWnd::s_pHoverWindow == this )
            ShowTooltip();
        else
            KillTimer(TIMER_ACTION);
        CIFAction* pAction = g_pCGInterface->GetMainPopup()->GetActionWnd();
        if ( pAction->GetCooldown() <= 0 )
        {
            KillTimer(TIMER_ACTION);
            ShowTooltip();
        }
        return;
    }

    case TIMER_REUSE_DELAY:
    {
        CSOItem* pItem = m_pItem;
        if ( !pItem )
            return;
        if ( GetSubKind() != SLOT_KIND_REUSE_ITEM && GetSlotKind() != SLOT_KIND_REUSE_ITEM )
        {
            KillTimer(TIMER_REUSE_DELAY);
            return;
        }
        if ( CGWnd::s_pHoverWindow == this )
            ShowTooltip();
        else
            KillTimer(TIMER_REUSE_DELAY);
        CItemReuseDelayManager* pDelays = g_pCGInterface->m_pItemReuseDelay;
        if ( pDelays->GetGroupRemainTime(pItem->GetRefObjData()->byCoolTime) <= 0
             && pDelays->GetItemRemainTime(pItem->GetRefItemId()) <= 0 )
        {
            KillTimer(TIMER_REUSE_DELAY);
            ShowTooltip();
        }
        return;
    }

    case TIMER_TIMED_EFFECT:
        if ( m_pItem )
        {
            m_pItem->UpdateTimedEffects(ElapsedSinceLastFire());
            if ( !m_pItem->IsRemainTimeRunning() )
                KillTimer(TIMER_TIMED_EFFECT);
        }
        return;

    case TIMER_SPARKLE_2:
        if ( --m_nSparkleFrame <= 0 )
            m_nSparkleFrame = 12;
        return;

    case TIMER_RENT_DURATION:
    {
        if ( !m_pItem )
            return;
        SRentItemRecord* pRent = m_pItem->GetRentInfo();
        if ( GetSlotKind() != SLOT_KIND_QUICKBAR && pRent->DecreaseDuration(ElapsedSinceLastFire()) == 0 )
            UpdateStateTimers(2);
        if ( !pRent->IsDurationRunning() )
            KillTimer(TIMER_RENT_DURATION);
        break;
    }

    case TIMER_GACHA:
        if ( m_bGachaAnimating == 1 )
        {
            if ( m_byGachaFrame == 6 )
                m_byGachaFrame = 0;
            char szName[256];
            sprintf_s(szName, sizeof(szName), "icon\\item\\etc\\gacha_question_%02d.ddj", m_byGachaFrame + 1);
            SetPrimaryTextureName(LString(szName), 0, 0);
            ++m_byGachaFrame;
        }
        else
        {
            KillTimer(TIMER_GACHA);
        }
        // the rental period check follows, as for timer 21
    case TIMER_RENT_PERIOD:
    {
        if ( !m_pItem )
            return;
        SRentItemRecord* pRent = m_pItem->GetRentInfo();
        __time32_t tNow = g_Game.GetCurrentServerTimeT();
        switch ( pRent->GetValue08() )
        {
        case 0:
            if ( tNow > *pRent->GetBeginTime() && (pRent->GetFlags() & 1) != 0 )
                UpdateStateTimers(1);
            break;
        case 1:
            if ( tNow > *pRent->GetEndTime() && (pRent->GetFlags() & 1) != 0 )
                UpdateStateTimers(2);
            break;
        case 2:
            KillTimer(TIMER_RENT_PERIOD);
            break;
        }
        break;
    }

    case TIMER_REMAIN_200:
    {
        CSOItem* pItem = m_pItem;
        if ( !pItem || !STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
        {
            KillTimer(TIMER_REMAIN_200);
            return;
        }
        if ( pItem->GetRemainTime() > 0 )
        {
            DWORD dwElapsed = g_dwFrameTime - pItem->m_dwRemainStamp;
            pItem->m_dwRemainStamp = g_dwFrameTime;
            __int64 n64Left = pItem->GetRemainTime() - dwElapsed;
            pItem->SetRemainTime(n64Left > 0 ? n64Left : 0);
        }
        else
        {
            KillTimer(TIMER_REMAIN_200);
            if ( GetSlotKind() == SLOT_KIND_RENT_ITEM )
                g_pCGInterface->GetMainPopup()->GetEquipment()->ShowEquipSkills(0);
        }
        break;
    }

    default:
        return;
    }

    // timers 21, 22, 50 and 200: refresh a shown tooltip
    if ( CGWnd::s_pHoverWindow == this )
        ShowTooltip();
}

// slot 19 (0x667820)
void CIFSlotWithHelp::OnWndMessage(const MSG* pMsg)
{
    if ( (GetSlotKind() == SLOT_KIND_HOVER_TEXTURE || GetSlotKind() == SLOT_KIND_HOVER_TEXTURE_2)
         && m_auxCachedTexture )
    {
        if ( pMsg->message == 0x4009 )   // hover enter: the highlight picture
            m_currentPrimaryTexture = m_auxCachedTexture;
        else if ( pMsg->message == 0x400A && !ContainsPoint(pMsg->pt.x, pMsg->pt.y) )
            m_currentPrimaryTexture = m_savedPrimaryTexture;
    }

    if ( pMsg->message == 0x4009 )
    {
        if ( !m_bRelatedTooltipShown )
            ShowTooltip();
    }
    else if ( pMsg->message == 0x400A )
    {
        g_pCGInterface->m_pHelperBubble->SetVisible(0);
        g_pCGInterface->m_pWnd103->SetVisible(0);      // the second bubble (control 103)
    }
    CIFWnd::OnWndMessage(pMsg);
}

// slot 25 (0x667FA0)
char CIFSlotWithHelp::OnDragBegin(INT_PTR /*nParam*/)
{
    if ( HasNoIcon() )
        return 0;
    return m_pParent->OnDragBegin((INT_PTR)this);
}

// slot 26 (0x666590)
void CIFSlotWithHelp::OnDragEnd(INT_PTR /*nParam*/)
{
    m_pParent->OnDragEnd((INT_PTR)this);
}

// slot 28 (0x666560)
char CIFSlotWithHelp::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int nDepth)
{
    return m_pParent->DefaultReject(pSource, (INT_PTR)this, nDepth + 1);
}

// slot 32 (0x6665B0)
int CIFSlotWithHelp::StubReturnZero32(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    SetCapture();
    return 1;
}

// secondary slot 13 (0x670CE0)
void CIFSlotWithHelp::SetPrimaryTextureName(LString nameByValue, int option1, int option2)
{
    CTextBoard::SetPrimaryTextureName(nameByValue, option1, option2);
    if ( !nameByValue.empty() && !m_currentPrimaryTexture )
        CTextBoard::SetPrimaryTextureName(LString("icon\\icon_default.ddj"), 0, 0);
}

// 0x6665D0
void CIFSlotWithHelp::StartFlash1()
{
    m_nFlashTick1 = 20;
    AddTimer(TIMER_FLASH_1, 50);
}

// 0x6665F0
void CIFSlotWithHelp::StartFlash2()
{
    m_nFlashTick2 = 16;
    AddTimer(TIMER_FLASH_2, 50);
}

// 0x666610
void CIFSlotWithHelp::StartSparkle()
{
    m_nSparkleFrame = rand() % 32;
    AddTimer(TIMER_SPARKLE, 40);
}

// 0x666640
void CIFSlotWithHelp::StartSparkle2()
{
    m_nSparkleFrame = rand() % 12;
    AddTimer(TIMER_SPARKLE_2, 80);
}

// 0x666680
void CIFSlotWithHelp::SetEffectAnimation(BYTE bOn)
{
    if ( bOn )
    {
        m_nEffectFrame = rand() % 9;
        AddTimer(TIMER_EFFECT, 50);
    }
    else
    {
        m_nEffectFrame = 0;
        KillTimer(TIMER_EFFECT);
    }
}

// 0x6666D0
void CIFSlotWithHelp::StartTimer5()
{
    m_nTick5 = 8;
    AddTimer(TIMER_5, 80);
}

// 0x666890
char CIFSlotWithHelp::AppendHelpText(CIFHelperBubbleWindow* pBubble)
{
    return pBubble->SetTipText(m_wstrHelpText, 0, 0xFFFFFFFF, 1);
}

// 0x666920
void CIFSlotWithHelp::HideHelpOverlay()
{
    static_cast<CIFEquipment*>(m_pParent)->GetHelpOverlay()->SetVisible(0);
    m_bRelatedTooltipShown = FALSE;
}

// 0x666A00
void CIFSlotWithHelp::UpdateStateTimers(DWORD dwState)
{
    if ( !m_pItem )
        return;
    SRentItemRecord* pRent = m_pItem->GetRentInfo();
    DWORD dwFlags = pRent->GetFlags();
    pRent->SetState(dwState);
    if ( HasTimer(TIMER_RENT_PERIOD) )
        KillTimer(TIMER_RENT_PERIOD);
    if ( HasTimer(TIMER_RENT_DURATION) )
        KillTimer(TIMER_RENT_DURATION);
    if ( (dwFlags & 1) != 0 )
        AddTimer(TIMER_RENT_PERIOD, 1000);
    if ( (dwFlags & 2) != 0 && pRent->IsDurationRunning() && !HasTimer(TIMER_RENT_DURATION) )
        AddTimer(TIMER_RENT_DURATION, 1000);
}

// 0x6678F0
void CIFSlotWithHelp::RefreshQuantityState()
{
    m_bTooltipShown = 1;
    m_bBroken = 0;

    bool bCheckDurability = false;
    switch ( GetSlotKind() )
    {
    case SLOT_KIND_QUICKBAR:
        bCheckDurability = GetSubKind() == SLOT_KIND_REUSE_ITEM || GetSubKind() == SLOT_KIND_REUSE_ITEM_2;
        break;
    case SLOT_KIND_ITEM_51:
    case SLOT_KIND_REUSE_ITEM:
    case SLOT_KIND_REUSE_ITEM_2:
    case SLOT_KIND_ITEM_167:
        bCheckDurability = true;
        break;
    case SLOT_KIND_HOVER_REFRESH:
        if ( CGWnd::s_pHoverWindow == this )
            ShowTooltip();
        return;
    default:
        return;
    }

    CSOItem* pItem = m_pItem;
    if ( !bCheckDurability || !pItem || HasNoIcon() )
        return;
    if ( (pItem->GetObjectFlags() & CSObject::OBJECT_FLAG_ITEM) == 0 || !pItem->m_bValid )
        return;
    STypeID type(pItem->GetRefObjData()->wTypeBits);
    if ( type.IsItem() && type.GetTID2() == 3 )   // consumables have no durability
        return;
    switch ( type.GetTID3() )
    {
    case 1:
    case 2:
    case 3:
    case 6:
        m_bBroken = pItem->GetDurability() <= 0;
        break;
    case 5:
        m_bBroken = 0;
        break;
    }
}

// 0x667AC0
void CIFSlotWithHelp::ApplySlotState(BYTE byState)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem )
    {
        SetFrontColor(0);
        return;
    }
    if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
        return;

    if ( pItem->GetState() == 2 )
        SetEffectAnimation(0);
    SetFrontColor(0);
    switch ( byState )
    {
    case 2:
        SetEffectAnimation(1);
        break;
    case 3:
        if ( pItem->GetState() == 4 )
            StartTimer5();
        break;
    case 4:
        SetFrontColor(FRONT_COLOR_UNUSABLE);
        break;
    }
    pItem->SetState(byState);
    if ( pItem->IsRemainTimeRunning() && !HasTimer(TIMER_REMAIN_TIME) )
        AddTimer(TIMER_REMAIN_TIME, 1000);
}

// 0x668F70
char CIFSlotWithHelp::LoadSlotIconAndTooltip()
{
    DWORD dwActionId = GetHelpTargetId();
    CIFAction* pAction = g_pCGInterface->GetMainPopup()->GetActionWnd();
    CIFWnd* pActionSlot = pAction->FindActionSlot(dwActionId);
    if ( !pActionSlot )
        return 0;
    SetPrimaryTextureName(pActionSlot->m_primaryTextureName, 0, 0);
    SetTooltipText(&pActionSlot->m_wstrTooltip);
    return 1;
}

// 0x66C3C0
void CIFSlotWithHelp::SetHelpTarget(DWORD dwTargetId)
{
    m_dwHelpTargetId = dwTargetId;
    DWORD dwKind = (GetSlotKind() == SLOT_KIND_QUICKBAR) ? GetSubKind() : GetSlotKind();
    SetShownNumber(-1);
    KillTimer(TIMER_SKILL_LINK);

    switch ( dwKind )
    {
    case SLOT_KIND_SKILL:
    case SLOT_KIND_SKILL_2:
    {
        // Only a quick-bar slot shows a linked skill's cool-down number.
        if ( !dwTargetId || GetSlotKind() != SLOT_KIND_QUICKBAR )
            return;
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwTargetId);
        if ( !pSkill )
            return;
        SetPrimaryTextureName(pSkill->GetRecord()->strUIIconFile, 0, 0);
        const DWORD* pLinks = pSkill->m_params.pLnks;
        if ( pLinks && pLinks[2] )
        {
            SSkillUsage* pRunning = g_pCGInterface->m_pSkillRunTime->FindSkill(dwTargetId);
            SetShownNumber(pRunning ? (int)pRunning->nCount : (int)pLinks[2]);
            AddTimer(TIMER_SKILL_LINK, 1000);
        }
        return;
    }

    case SLOT_KIND_COS_COMMAND:
    {
        DWORD dwCosId = g_pLocalPlayer->GetCosDataMgr()->m_dwCurrentCosId;   // inlined 0x99DE40
        if ( dwCosId )
            SetPrimaryTextureName(LString(CIFCOSCommand::GetCommandIconPath(dwCosId, dwTargetId)), 0, 0);
        return;
    }

    case SLOT_KIND_ACTION:
    {
        SActionWndRecord* pRecord = g_GlobalDataManager.GetActionWndRecord(dwTargetId);
        if ( pRecord )
            SetPrimaryTextureName(pRecord->strIconPath, 0, 0);
        return;
    }
    }
}

// 0x670BE0
void CIFSlotWithHelp::RefreshSlotIconFromPlayer()
{
    if ( !g_pLocalPlayer )
        return;
    DWORD dwCosId = g_pLocalPlayer->GetCosDataMgr()->m_dwCurrentCosId;   // inlined 0x99DE40
    DWORD dwCommandId = (BYTE)GetHelpTargetId();
    SetPrimaryTextureName(LString(CIFCOSCommand::GetCommandIconPath(dwCosId, dwCommandId)), 0, 0);
    LWString strTooltip = CIFCOSCommand::GetCommandTooltip(dwCosId, dwCommandId);
    SetTooltipText(&strTooltip);
}

// 0x6725E0
void CIFSlotWithHelp::RefreshItemOverlay()
{
    if ( m_pEffectWnd )
    {
        CGWnd::ScheduleWindowDelete(m_pEffectWnd);
        bool bNoItem = (m_pItem == NULL);
        m_pEffectWnd = NULL;
        if ( bNoItem )
            return;
    }
    if ( !m_pItem->IsExactKindOf(&g_CObjChildRuntimeClass) || m_pItem->IsRepairable() )
        return;

    SIZE size;
    RECT rc;
    rc.left = 0;
    rc.top = 0;
    GetSize(&size);
    rc.right = size.cx;
    GetSize(&size);
    rc.bottom = size.cy;
    CIFStatic* pFrame = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, 20, 0));
    m_pEffectWnd = pFrame;
    pFrame->SetPrimaryTextureName(LString("interface\\ifcommon\\window_all.ddj"), 0, 0);
    pFrame->SetUVRect(0.863281f, 0.324218f, 0.894531f, 0.324218f,
                      0.894531f, 0.386718f, 0.863281f, 0.386718f);
    m_pEffectWnd->SetVisible(1);
}

// 0x66E030
void CIFSlotWithHelp::AppendMagicOptionCapacity(CIFHelperBubbleWindow* pBubble)
{
    BYTE byMaxCount = m_pItem->GetRefObjData()->byExt534;   // the avatar's magic option capacity
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%s: %d%s", Text(L"UIIT_STT_AVATAR_MAGICOPTION_MAXCOUNT"), byMaxCount,
               Text(L"UIIT_STT_UNIT"));
    pBubble->AddTextLine(LWString(szLine), 0, kColorMagicCapacity, 0, 1);
}

// 0x66EC40
void CIFSlotWithHelp::AppendAlchemyRondoYield(CIFHelperBubbleWindow* pBubble)
{
    if ( GetSlotKind() != 168 )
        return;
    CNIFEnchantWnd* pAlchemyWnd = static_cast<CNIFEnchantWnd*>(g_NInterfaceResource.GetInterface(168));   // inlined 0x799580
    if ( pAlchemyWnd->m_by7A0 )
        return;
    // (the original also reads the window's +0x798 here, 0x5914E0, and drops the value)
    if ( CNIFAlchemyWnd::s_byActivePage > 1 )      // only the disjoint / dismantle tabs
        return;
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return;

    SItemRecord* pRecord = pItem->GetRefObjData();
    __int64 nRondo;
    const wchar_t* pszRondo;
    // 0x56FA00 (index IsTypeId3_1_7): equipment with TypeID3 7.
    if ( !pRecord->IsEquipment() || pRecord->GetTID3() == 7 )
    {
        if ( !STypeID(pRecord->wTypeBits).IsTypeId_3_3_11_4() )
            return;
        nRondo = (__int64)pRecord->qwPrice / 1000 + 1;
        pszRondo = Text(L"SN_ITEM_ETC_ARCHEMY_RONDO_01");
    }
    else
    {
        nRondo = (__int64)pRecord->qwPrice / 20000 + 1;
        pszRondo = Text(L"SN_ITEM_ETC_ARCHEMY_RONDO_02");
    }
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%s %s: %d%s", pszRondo, Text(L"PARAM_CONSUME_AMOUNT"),
               (int)nRondo * (int)pItem->m_dwQuantity, Text(L"UIIT_STT_UNIT"));
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
}

// 0x66EEA0
void CIFSlotWithHelp::AppendFortressPortalCooldown(CIFHelperBubbleWindow* pBubble)
{
    if ( m_nHelpKind != 100 || m_dwHelpTargetId != 1015 )
        return;
    CIFAction* pAction = g_pCGInterface->GetMainPopup()->GetActionWnd();
    int nCooldown = pAction->GetCooldown();
    SActionWndRecord* pRecord = g_GlobalDataManager.GetActionWndRecord(1015);
    LWString strName(pRecord->strUIITStrID);
    pBubble->AddTextLine(*g_TextStringManager.GetText(strName), 0, kColorWhite, 0, 1);
    if ( nCooldown )
    {
        wchar_t szRemain[256];
        wchar_t szLine[256];
        swprintf_s(szRemain, 256, Text(L"UIIT_STT_FORT_PORTALACTION_REMAINTIME"), nCooldown / 60, nCooldown % 60);
        swprintf_s(szLine, 256, L"%s: %s", Text(L"UIIT_STT_ITEM_FORMAT_COOLTIME"), szRemain);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        AddTimer(TIMER_ACTION, 1000);
    }
    pBubble->SetMarksVisible(0, 0, 0);
}

// 0x66F0C0
void CIFSlotWithHelp::AppendEquipmentClass(CIFHelperBubbleWindow* pBubble)
{
    BYTE byDegree = m_pItem->GetRefObjData()->byExt1D0;   // the degree
    if ( !byDegree )
        return;
    BYTE byClass = (BYTE)((byDegree - 1) / 3 + 1);
    wchar_t szLine[256];
    swprintf_s(szLine, 256, Text(L"UIIT_TOOLTIP_EQUIPMENT_CLASS"), byClass);
    pBubble->AddTextLine(LWString(szLine), 0, kColorEquipmentClass, 0, 1);
}

// 0x66F210
void CIFSlotWithHelp::AppendItemCooldown(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    int nRemainMs;
    BYTE byGroup = pItem->GetRefObjData()->byCoolTime;
    if ( byGroup )
        nRemainMs = g_pCGInterface->m_pItemReuseDelay->GetGroupRemainTime(byGroup);   // 0x778BC0 inlined
    else
        nRemainMs = g_pCGInterface->m_pItemReuseDelay->GetItemRemainTime(pItem->GetRefItemId());
    if ( nRemainMs )
    {
        AddTimer(TIMER_REUSE_DELAY, 1000);
    }
    else
    {
        nRemainMs = (int)pItem->GetRefObjData()->dwCoolTimeParamId;   // the record's cool-down (ms)
        if ( !nRemainMs )
            return;
    }
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%s %d%s", Text(L"UIIT_STT_ITEM_FORMAT_COOLTIME"), nRemainMs / 1000,
               Text(L"PARAM_SECOND"));
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
}

// 0x66F400
void CIFSlotWithHelp::AppendGodItemProperties(CIFHelperBubbleWindow* pBubble)
{
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    wchar_t szValue[32];
    wchar_t szLine[256];

    // Param3 .. Param4: the level range.
    swprintf_s(szValue, 32, L"%d - %d", pRecord->adwParamType[2], pRecord->adwParamType[3]);
    swprintf_s(szLine, 256, Text(L"UIIT_STT_GOD_LV_EXTENT"), szValue);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);

    // Param1: the class (any other value keeps the level range text, as the original does).
    switch ( pRecord->adwParamType[0] )
    {
    case 1: swprintf_s(szValue, 32, L"%s", Text(L"UIIT_STT_GOD_CLASS_1")); break;
    case 2: swprintf_s(szValue, 32, L"%s", Text(L"UIIT_STT_GOD_CLASS_2")); break;
    case 3: swprintf_s(szValue, 32, L"%s", Text(L"UIIT_STT_GOD_CLASS_3")); break;
    case 4: swprintf_s(szValue, 32, L"%s", Text(L"UIIT_STT_GOD_CLASS_4")); break;
    default: break;
    }
    swprintf_s(szLine, 256, Text(L"UIIT_STT_GOD_CLASS"), szValue);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);

    // Param5: the party summon count.
    swprintf_s(szLine, 256, Text(L"UIIT_STT_PARTY_SUMMON"), pRecord->adwParamType[4]);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);

    // The cool-down (the same code as 0x66F210, inlined by the original).
    AppendItemCooldown(pBubble);
}

// 0x66F850
char CIFSlotWithHelp::AppendItemDescription(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return 0;
    LWString strKey(pItem->GetRefObjData()->strDescStrID);
    if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
    {
        // The description of the highest plus level that has its own "<desc>_<n>" text.
        wchar_t szKey[260];
        memset(szKey, 0, sizeof(szKey));
        for ( int nLevel = pItem->GetOptLevel(); nLevel >= 0; --nLevel )
        {
            swprintf_s(szKey, 260, L"%s_%d", strKey.c_str(), nLevel);
            if ( !g_TextStringManager.GetText(szKey)->empty() )
            {
                strKey.assign(szKey, wcslen(szKey));
                break;
            }
        }
    }
    LWString strText(*g_TextStringManager.GetText(strKey));
    if ( strText.empty() )
        return 0;
    if ( CPMLParser::IsSml2Text(strText) )
        pBubble->SetPmlText(strText);
    else
        pBubble->AddTextLine(strText, 0, kColorWhite, 0, 1);
    return 1;
}

// 0x66FA60
char CIFSlotWithHelp::AppendItemRarity(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return 0;
    LWString strBlank(L" ");
    char bAdded = 0;
    SItemRecord* pRecord = pItem->GetRefObjData();
    if ( CSOItem::IsRarity2Or6(pRecord) )
    {
        const wchar_t* pszGrade;
        switch ( CSOItem::GetDegreeStep(pRecord) )
        {
        case 0:
            pszGrade = Text(pRecord->byExt1D0 >= 31 ? L"PARAM_RARE_FIRST2" : L"PARAM_RARE_FIRST");
            break;
        case 1:
            pszGrade = Text(L"PARAM_RARE_SECOND");
            break;
        case 2:
            pszGrade = Text(L"PARAM_RARE_THIRD");
            break;
        default:
            return 0;
        }
        wchar_t szLine[256];
        swprintf_s(szLine, 255, L"%s", pszGrade);
        bAdded = 1;
        DWORD dwColor = pItem->HasRepairParam() ? kColorSealRepair : kColorSeal;
        pBubble->AddTextLine(LWString(szLine), 0, dwColor, 0, 3);
    }
    if ( pItem->GetRarity() >= 3 )
    {
        if ( !bAdded )
            pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
        LWString strSetName = pItem->GetSetItemName();
        pBubble->AddTextLine(*g_TextStringManager.GetText(strSetName), 0, kColorSetName, 0, 3);
        bAdded = 1;
    }
    return bAdded;
}

// 0x66FD60
char CIFSlotWithHelp::AppendSocketReinforcementStatus(CIFHelperBubbleWindow* pBubble)
{
    BYTE byLevel = m_pItem->m_byAdvancedLevel;
    if ( byLevel )
    {
        wchar_t szLine[128];
        swprintf_s(szLine, 128, Text(L"UIIT_STT_SOCKET_TIP_UPPER_REINFOREC_USED"), byLevel);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 3);
    }
    else
    {
        pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_SOCKET_TIP_UPPER_REINFOREC_UNUSE"), 0,
                             kColorUnusedSocket, 0, 3);
    }
    return 1;
}

// 0x66FEB0
char CIFSlotWithHelp::AppendItemQuantity(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    wchar_t szLine[256];
    if ( pItem->GetRefObjData()->dwMaxContain != (DWORD)-1 )
    {
        swprintf_s(szLine, 256, L"%s %u", Text(L"PARAM_MAX_CONTAIN"), pItem->GetRefObjData()->dwMaxContain);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }

    SItemRecord* pRecord = pItem->GetRefObjData();
    STypeID type(pRecord->wTypeBits);
    // A pet summon scroll with Param6 bit 1 shows no amount.
    if ( pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) )
        return 0;

    DWORD dwKind = GetSlotKind();
    int nAmount;
    if ( dwKind == 70 || dwKind == 19 || dwKind == 82 || dwKind == 122 || dwKind == 51 || dwKind == 33
      || dwKind == 145 || dwKind == 26 || (dwKind == 15 && GetSubKind() == 150)
      || (dwKind == SLOT_KIND_QUICKBAR && GetSubKind() == 70) )
    {
        // Gold-like 3/2/3/1 items count their dword amount (-1: none), the others their stack.
        if ( type.IsTypeId_3_2_3_1() )
            nAmount = pItem->m_dwGoldAmount != (DWORD)-1 ? (int)pItem->m_dwGoldAmount : 0;
        else
            nAmount = (int)pItem->m_dwQuantity;
    }
    else if ( dwKind == 69 )
    {
        nAmount = m_wOverlapCount;
    }
    else if ( dwKind == 71 && type.IsExpendable() )
    {
        nAmount = (int)pItem->m_dwQuantity;
    }
    else
    {
        return 0;
    }
    swprintf_s(szLine, 256, L"%s %d", Text(L"UIIT_STT_AMOUNT"), nAmount);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    return 1;
}

// 0x672740
void CIFSlotWithHelp::AppendSocketHelp(CIFHelperBubbleWindow* pBubble)
{
    LWString strBlank(L" ");
    pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
    for ( int i = 0; i < 3; ++i )
    {
        CSOItem::SMagicOptionSlot* pSocket = m_pItem->GetMagicOptionSlot(i);   // 0x6667C0 inlined
        if ( pSocket->dwId == (DWORD)-1 )
            continue;
        if ( pSocket->dwId )
        {
            SItemRecord* pStone = g_GlobalDataManager.GetItemData(pSocket->dwId);
            CSkillData* pSkillData = g_GlobalDataManager.FindSkillDataOnDemand(pSocket->dwValue);
            SSkillRecord* pSkill = pSkillData ? pSkillData->GetRecord() : NULL;
            // Not in the original (fix): a stone or skill missing from the client data is skipped.
            if ( !pStone || !pSkill )
                continue;
            wchar_t szLine[128];
            swprintf_s(szLine, 128, L"%s %s%d", Text(pStone->strNameStrID), Text(L"UIIT_STT_LEVEL_LV"),
                       pSkill->byBasicLevel);
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 3);
        }
        else
        {
            pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_SOCKET_EMPTY_SLOT"), 0, kColorWhite, 0, 3);
        }
    }
    pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
    pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_SOCKET_HELP_TIP"), 0, kColorWhite, 0, 1);
}

// 0x673E80
void CIFSlotWithHelp::AppendPetInventoryHelp(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    SItemRecord* pRecord = pItem->GetRefObjData();
    CItemData* pItemData = g_GlobalDataManager.FindItemDataOnDemand(pItem->GetRefItemId());
    wchar_t szLine[512];

    // Param6 bit 1: the scroll extends the pet inventory for a while.
    if ( pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2) )
    {
        BUF_CHARACTER_STATUS* pBuff = static_cast<BUF_CHARACTER_STATUS*>(
            pItemData->GetExtra()->FindStream(kPetInventoryBuffCode, s_strBufStatusIncInventorySize));
        if ( !pBuff )
            return;
        int nBonus = pBuff->m_vecStatus[0];
        swprintf_s(szLine, 511, L"%s %d%s", Text(L"UIIT_STT_COS_INVENTORY"), nBonus, Text(L"PARAM_INCREASE"));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);

        // The stack count is the duration in minutes.
        int nTotal   = (int)pItem->m_dwQuantity;
        int nDays    = nTotal / 1440;
        int nHours   = (nTotal - 1440 * nDays) / 60;
        int nMinutes = nTotal - 60 * nHours - 1440 * nDays;
        const wchar_t* pszMinute = Text(L"PARAM_MINUTE");
        if ( nDays )
            swprintf_s(szLine, 511, L"%d%s %d%s %d%s", nDays, Text(L"PARAM_DAY"), nHours, Text(L"PARAM_HOUR"),
                       nMinutes, pszMinute);
        else if ( nHours )
            swprintf_s(szLine, 511, L"%d%s %d%s", nHours, Text(L"PARAM_HOUR"), nMinutes, pszMinute);
        else
            swprintf_s(szLine, 511, L"%d%s", nMinutes, pszMinute);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }

    // Param6 bit 0: Param1 is the summon duration in seconds.
    if ( pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 1) )
    {
        int nSeconds = (int)pRecord->adwParamType[0];
        if ( nSeconds > 0 )
        {
            swprintf_s(szLine, 511, L"%d%s", nSeconds, Text(L"PARAM_SECOND"));
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        }
    }
}

// 0x66E220
void CIFSlotWithHelp::AppendConsumableEffects(CIFHelperBubbleWindow* pBubble)
{
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    const DWORD* adwParam = pRecord->adwParamType;   // Param1 .. Param6
    STypeID type(pRecord->wTypeBits);
    wchar_t szLine[512];

    if ( type.IsTypeId_3_3_1() )
    {
        // A potion (consumable TypeID3 1), by TypeID4.
        BYTE byTid4 = pRecord->GetTID4();
        if ( byTid4 == 9 )
        {
            if ( (int)adwParam[0] > 0 )
            {
                LWString strLine(*g_TextStringManager.GetText(L"PARAM_HEAL_HGP"));
                swprintf_s(szLine, 512, L"[%d%%]", adwParam[0]);
                strLine.append(szLine, wcslen(szLine));
                pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
            }
        }
        else if ( byTid4 == 10 )
        {
            // The cool-down of its group, or the record's cool-down when none runs.
            int nRemainMs = g_pCGInterface->m_pItemReuseDelay->GetGroupRemainTime(pRecord->byCoolTime);
            if ( nRemainMs )
            {
                AddTimer(TIMER_REUSE_DELAY, 1000);
            }
            else
            {
                nRemainMs = (int)pRecord->dwCoolTimeParamId;
                if ( !nRemainMs )
                    return;
            }
            swprintf_s(szLine, 512, L"%s %d%s", Text(L"UIIT_STT_ITEM_FORMAT_COOLTIME"), nRemainMs / 1000,
                       Text(L"PARAM_SECOND"));
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        }
        else if ( byTid4 != 6 && byTid4 != 8 )
        {
            // Param1 / Param2: HP amount / percent, Param3 / Param4: MP amount / percent.
            static const wchar_t* const s_apszHealKey[4] = { L"PARAM_HEAL_HP", L"PARAM_HEAL_HP",
                                                             L"PARAM_HEAL_MP", L"PARAM_HEAL_MP" };
            static const wchar_t* const s_apszHealFormat[4] = { L"[%d]", L"[%d]%%", L"[%d]", L"[%d]%%" };
            for ( int i = 0; i < 4; ++i )
            {
                if ( (int)adwParam[i] <= 0 )
                    continue;
                LWString strLine(*g_TextStringManager.GetText(s_apszHealKey[i]));
                swprintf_s(szLine, 512, s_apszHealFormat[i], adwParam[i]);
                strLine.append(szLine);
                pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
            }
        }
        return;
    }

    if ( type.IsExpendable() && type.GetTID3() == 2 )
    {
        // A cure pill (consumable TypeID3 2): TypeID4 1 lists the cured state groups of the Param1
        // mask at grade Param2.
        if ( pRecord->GetTID4() != 1 )
            return;
        static const DWORD          s_adwCureMask[3] = { 0x1E2800, 0x1C0, 0x1E18600 };
        static const wchar_t* const s_apszCureKey[3] = { L"PARAM_WEAKLY", L"PARAM_RESTRICTION", L"PARAM_CURSING" };
        for ( int i = 0; i < 3; ++i )
        {
            if ( !(adwParam[0] & s_adwCureMask[i]) )
                continue;
            swprintf_s(szLine, 512, L"%s%s %d%s", Text(s_apszCureKey[i]), Text(L"PARAM_CURE"), adwParam[1],
                       Text(L"UIIT_STT_GRADE"));
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        }
        return;
    }

    // The other items: the cure levels of the abnormal states (Param1 .. Param6); all six set reads
    // as one "cure all states" line.
    if ( (int)adwParam[0] > 0 )
    {
        if ( (int)adwParam[1] > 0 && (int)adwParam[2] > 0 && (int)adwParam[3] > 0 && (int)adwParam[4] > 0
          && (int)adwParam[5] > 0 )
        {
            swprintf_s(szLine, 512, L"%s %d", Text(L"PARAM_CURE_STATE"), adwParam[0]);
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
            return;
        }
    }
    static const wchar_t* const s_apszCureLevelKey[6] = { L"PARAM_CURE_FROZEN_LV", L"PARAM_CURE_FROSTBITE_LV",
                                                          L"PARAM_CURE_BURN_LV", L"PARAM_CURE_ESHOCK_LV",
                                                          L"PARAM_CURE_POISON_LV", L"PARAM_CURE_ZOMBIE_LV" };
    for ( int i = 0; i < 6; ++i )
    {
        if ( (int)adwParam[i] <= 0 )
            continue;
        swprintf_s(szLine, 512, L"%s %d", Text(s_apszCureLevelKey[i]), adwParam[i]);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }
}

// 0x6703A0
void CIFSlotWithHelp::AppendMasteryHelp(CIFHelperBubbleWindow* pBubble)
{
    DWORD dwMasteryId = GetHelpTargetId();
    if ( g_GlobalDataManager.FindItemOptAbility(dwMasteryId) )
        return;

    // The mastery level the skill window keeps (the original reads through a NULL entry when the
    // mastery is missing).
    SSkillListEntry* pProgress = g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.FindMastery(dwMasteryId);
    BYTE byLevel = pProgress->byLevel;
    SMasteryRecord* pMastery = g_GlobalDataManager.FindMasteryData(dwMasteryId)->GetData();

    LWString strLine(L"");
    LWString strBonus;
    wchar_t szText[2048];

    swprintf_s(szText, 2048, L"%s %s %s %d\n ", Text(pMastery->strNameCode), Text(L"PARAM_MASTERY"),
               Text(L"UIIT_STT_LEVEL_LV"), byLevel);
    strLine.assign(szText, wcslen(szText));
    pBubble->SetTipText(strLine, 0, kColorWhite, 3);

    swprintf_s(szText, 2048, L"%s", Text(pMastery->strDescriptionID));
    strLine.assign(szText, wcslen(szText));
    pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);

    if ( pMastery->bySkillToolTipType == 0 )
    {
        // The weapons the mastery strengthens (up to three).
        wchar_t aszWeapon[3][128];
        for ( int i = 0; i < 3; ++i )
        {
            const wchar_t* pszKey = NULL;
            switch ( pMastery->byWeaponType[i] )
            {
            case 2: pszKey = L"PARAM_WEAPON_SWORD";  break;
            case 3: pszKey = L"PARAM_WEAPON_BLADE";  break;
            case 4: pszKey = L"PARAM_WEAPON_SPEAR";  break;
            case 5: pszKey = L"PARAM_WEAPON_TBLADE"; break;
            case 6: pszKey = L"PARAM_WEAPON_BOW";    break;
            }
            if ( pszKey )
                swprintf_s(aszWeapon[i], 128, L"%s", Text(pszKey));
            else
                aszWeapon[i][0] = L'\0';
        }
        if ( wcslen(aszWeapon[0]) )
        {
            wchar_t szWeapons[128];
            if ( !wcslen(aszWeapon[1]) )
                swprintf_s(szWeapons, 128, L"%s ", aszWeapon[0]);
            else if ( !wcslen(aszWeapon[2]) )
                swprintf_s(szWeapons, 128, L"%s/%s ", aszWeapon[0], aszWeapon[1]);
            else
                swprintf_s(szWeapons, 128, L"%s/%s/%s ", aszWeapon[0], aszWeapon[1], aszWeapon[2]);
            strBonus.append(szWeapons, wcslen(szWeapons));
            swprintf_s(szText, 2048, Text(L"PARAM_MASTERY_WEAPON_ATT_INCREASE"), byLevel);
            strBonus.append(szText, wcslen(szText));
        }
    }
    else if ( pMastery->bySkillToolTipType == 1 )
    {
        swprintf_s(szText, 2048, L"%s ", Text(pMastery->strNameCode));
        strBonus.append(szText, wcslen(szText));
        swprintf_s(szText, 2048, Text(L"PARAM_MASTERY_ATT_INCREASE"), byLevel);
        strBonus.append(szText, wcslen(szText));
    }
    if ( !strBonus.empty() )
        pBubble->AddTextLine(strBonus, 0, kColorRequirement, 0, 1);
    strBonus.assign(L"", (size_t)0);

    if ( byLevel < 120 )
    {
        // The next level's requirements.
        strBonus.assign(1, L'\n');
        pBubble->AddTextLine(strBonus, 0, kColorWhite, 0, 1);
        swprintf_s(szText, 2048, Text(L"PARAM_CONDITION_OF_NEXT_LEVEL"));
        strBonus.assign(szText, wcslen(szText));
        pBubble->AddDiamondTextLine(strBonus, 0, kColorRequirement, 1, 1);

        DWORD dwColor = g_pLocalPlayer->m_byLevel < byLevel + 1 ? kColorUnmet : kColorRequirement;
        swprintf_s(szText, 2048, L"%s: %d", Text(L"PARAM_CHARACTER_LEVEL"), byLevel + 1);
        strBonus.assign(szText, wcslen(szText));
        pBubble->AddTextLine(strBonus, 0, dwColor, 0, 1);

        int nRequiredSp = 0;
        if ( byLevel )
            nRequiredSp = g_GlobalDataManager.GetLevelData(byLevel)->nExp_M;
        dwColor = g_pLocalPlayer->m_dwSkillPoints < (DWORD)nRequiredSp ? kColorUnmet : kColorRequirement;
        swprintf_s(szText, 2048, L"%s : %d", Text(L"PARAM_REQ_SP"), nRequiredSp);
        strBonus.assign(szText, wcslen(szText));
        pBubble->AddTextLine(strBonus, 0, dwColor, 0, 1);
    }
}

// 0x672990
void CIFSlotWithHelp::AppendRentalInfo(CIFHelperBubbleWindow* pBubble)
{
    LWString strBlank(L" ");
    LWString strLine;
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    SRentItemRecord* pRent = m_pItem->GetRentInfo();
    DWORD dwState = pRent->GetState();
    DWORD dwFlags = pRent->GetFlags();
    WORD  wDeleteWhenOver = pRent->GetValue08();
    WORD  wRenewable = pRent->GetValue0A();
    // 0x666F80 (index IsTypeId_3_3_12_7): consumable TypeID3 12, TypeID4 7.
    STypeID type(pRecord->wTypeBits);
    bool bTimedItem = type.IsItem() && type.GetTID2() == 3 && type.GetTID3() == 12 && type.GetTID4() == 7;
    wchar_t szLine[256];

    if ( !dwFlags )
        return;
    pBubble->AddTextLine(strBlank, 0, 0, 0, 1);

    if ( dwState == SRentItemRecord::RENT_STATE_NOT_YET )
    {
        if ( dwFlags & SRentItemRecord::RENT_FLAG_PERIOD )
        {
            struct tm tmBegin = *pRent->GetBeginTm();
            struct tm tmEnd = *pRent->GetEndTm();
            swprintf_s(szLine, 255, L"%s", Text(L"UIIT_STT_RENT_USED_TIME"));
            strLine.assign(szLine, wcslen(szLine));
            pBubble->AddTextLine(strLine, 0, kColorRequirement, 0, 2);
            swprintf_s(szLine, 256, L"%d%s %d%s %d%s ~ %d%s %d%s %d%s",
                       tmBegin.tm_year + 1900, Text(L"PARAM_YEAR"), tmBegin.tm_mon + 1, Text(L"PARAM_MONTH"),
                       tmBegin.tm_mday, Text(L"PARAM_DAY"),
                       tmEnd.tm_year + 1900, Text(L"PARAM_YEAR"), tmEnd.tm_mon + 1, Text(L"PARAM_MONTH"),
                       tmEnd.tm_mday, Text(L"PARAM_DAY"));
            strLine.assign(szLine, wcslen(szLine));
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        }
    }
    else if ( dwState == SRentItemRecord::RENT_STATE_ACTIVE )
    {
        if ( dwFlags & SRentItemRecord::RENT_FLAG_DURATION )
        {
            swprintf_s(szLine, 255, L"%s", Text(bTimedItem ? L"UIIT_STT_REMAIN_TIME" : L"UIIT_STT_RENT_USED_TIME"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorRequirement, 0, 2);
            __int64 n64Left = pRent->GetDuration();
            int nDays = (int)(n64Left / 86400000);
            DWORD dwRest = (DWORD)(n64Left % 86400000);
            swprintf_s(szLine, 255, L"%d%s %d%s %d%s", nDays, Text(L"PARAM_DAY"), dwRest / 3600000,
                       Text(L"PARAM_HOUR"), dwRest % 3600000 / 60000, Text(L"PARAM_MINUTE"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        }
        if ( dwFlags & SRentItemRecord::RENT_FLAG_PERIOD )
        {
            struct tm tmEnd = *pRent->GetEndTm();
            swprintf_s(szLine, 256, L"%s ", Text(L"UIIT_STT_RENT_USED_TIME"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorRequirement, 0, 2);
            LWString strEnd;
            FormatWString(&strEnd, Text(L"UIIT_STT_RENT_END_TIME"), tmEnd.tm_year + 1900, tmEnd.tm_mon + 1,
                          tmEnd.tm_mday);
            strLine = strEnd;
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        }
    }
    else if ( dwState == SRentItemRecord::RENT_STATE_EXPIRED )
    {
        swprintf_s(szLine, 256, L"%s", Text(L"UIIT_STT_RENT_USED_TIME_OVER"));
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
    }

    if ( wDeleteWhenOver == 1 )
    {
        if ( bTimedItem )
            return;
        swprintf_s(szLine, 256, L"%s", Text(L"UIIT_STT_RENT_TIME_OVER_DEL"));
        strLine.assign(szLine, wcslen(szLine));
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
    }
    if ( wRenewable == 1 )
    {
        swprintf_s(szLine, 256, L"%s", Text(L"UIIT_STT_RENT_RENEW_POSSIBLE"));
        strLine.assign(szLine, wcslen(szLine));
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
    }
}

// ================================================================================================
// The slot object
// ================================================================================================

namespace
{
    // The front colour of a time-limited (3/1/14) equipment piece whose time ran out.
    const DWORD kColorExpired = 0x80004B7E;
    // An AvailItemGroup of the magic option named by the item's first parameter: an armlet avatar
    // item does not draw its plus value.
    const wchar_t kAvatarArmletGroup[] = L"avatar_special_armlet";
    // adwParamType[5] bit 1 of a pet summon scroll (3/3/13/15): the slot shows the used charge, not
    // the stack count.
    const DWORD kPetScrollChargeFlag = 2;
}

// 0x6871D0
void CIFSlotWithHelp::SetSlotObject(CSOItem* pItem)
{
    m_pItem = pItem;
    if ( pItem )
    {
        m_slotItem = *pItem;
        if ( !pItem->GetRefObjData() )
            return;
        m_fOverlayAlpha = 0.0f;

        // An inventory item with timed effects (a pet item) counts them down.
        if ( GetSlotKind() == SLOT_KIND_REUSE_ITEM && !pItem->GetTimedEffects()->empty() )
            AddTimer(TIMER_TIMED_EFFECT, 1000);

        // The summoned COS of a pet item with running cool-downs refreshes them every second.
        SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(pItem->GetCosUniqueId());
        if ( pCos && GetSlotKind() == SLOT_KIND_REUSE_ITEM
             && (!pCos->m_mapCooldown.empty() || !pCos->m_mapSkillCooldown.empty()) )
        {
            CIGIDObject* pCosObject = CIGIDObject::GetGidObject(pItem->GetCosUniqueId());
            if ( pCosObject )
                pCosObject->AddTimer(1001, 1000);
        }

        // A pet summon scroll with the charge flag: the used fraction of its charge (minutes).
        SItemRecord* pRecord = pItem->GetRefObjData();
        if ( pRecord && pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & kPetScrollChargeFlag) != 0 )
        {
            unsigned int nTotal = 60000 * pItem->GetRefObjData()->dwExt1C0;
            unsigned int nUsed = 60000 * (pItem->GetRefObjData()->dwExt1C0 - pItem->GetOverlapCount());
            double dUsed = (double)nUsed / (double)nTotal;
            if ( dUsed <= 0.0 )
                dUsed = 0.0;
            m_fOverlayAlpha = (float)dUsed;
        }

        // A time-limited equipment piece: red when expired; its clock catches up with the frame time.
        if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() && GetSlotKind() != SLOT_KIND_ITEM_167 )
        {
            SetFrontColor(pItem->GetState() == 1 && pItem->GetRemainTime() <= 0 ? kColorExpired : 0);
            if ( pItem->GetRemainTime() > 0 )
            {
                DWORD dwElapsed = g_dwFrameTime - pItem->m_dwRemainStamp;
                pItem->m_dwRemainStamp = g_dwFrameTime;
                pItem->SetRemainTime(pItem->GetRemainTime() - dwElapsed);
            }
            AddTimer(TIMER_REMAIN_200, 1000);
            StartSparkle2();
        }

        // The armlet avatar group hides the plus value.
        LWString strOptionName(pRecord->astrParam[0]);
        SMagicOptionRecord* pOption = g_GlobalDataManager.FindMagicOptionByName(strOptionName);
        LSet<LWString>::Type setGroups;
        for ( int i = 0; i < 10; ++i )
        {
            if ( pOption )
                setGroups.insert(pOption->astrAvailItemGroup[i]);
        }
        if ( setGroups.find(LWString(kAvatarArmletGroup)) != setGroups.end() )
            m_bShowDegree = 0;

        if ( m_pItem->GetObjectFlags() == CSObject::OBJECT_FLAG_ITEM && pItem->GetRefObjData() )
            SetPrimaryTextureName(LString(pItem->GetRefObjData()->strAssocFileIcon), 0, 0);

        if ( pItem->m_bValid || GetSlotKind() == 69 )
        {
            if ( CSOItem::IsRarity2Or6(pItem->GetRefObjData()) )
                StartSparkle();
        }
        m_bShowOverlapCount = pItem->GetRefObjData()->dwExt1C0 > 1;
        ApplySlotState(pItem->GetState());
        UpdateStateTimers(pItem->GetRentInfo()->GetState());
    }
    else
    {
        ApplySlotState(0);
    }

    RefreshItemOverlay();
    RefreshQuantityState();
    if ( CGWnd::s_pDragWindow == this )
        CGWnd::SetDragWindow(NULL);
    if ( CGWnd::GetHoverWindow() == this )
        ShowTooltip();
    // A package slot under the cursor (the item mall) shows this slot's tooltip.
    if ( m_pItem && CGWnd::GetHoverWindow()
         && CGWnd::GetHoverWindow()->GetClassMetadataAddress() == &g_CIFSlotWithHelpForPackageRuntimeClass
         && GetSlotKind() != SLOT_KIND_REUSE_ITEM )
        ShowTooltip();
}

// 0x687710
void CIFSlotWithHelp::SetSlotObjectFromValue(const CSOItem* pSource)
{
    CSOItem copy;
    copy = *pSource;
    copy.SetQuantity(pSource->GetOverlapCount());
    copy.SetRefItemId(pSource->GetRefItemId());
    m_slotItem = copy;
    SetSlotObject(&m_slotItem);
    m_slotItem.SetRefItemId(copy.GetRefItemId());
}

// 0x687800
void CIFSlotWithHelp::RefreshFromSourceWindow()
{
    CIFSlotWithHelp* pSource;
    switch ( GetSubKind() )
    {
    case SLOT_KIND_REUSE_ITEM:      // an inventory item
        pSource = g_pCGInterface->GetMainPopup()->GetInventory()->GetSlotWnd((int)GetHelpTargetId());
        break;
    case SLOT_KIND_REUSE_ITEM_2:    // an equipped item
        pSource = g_pCGInterface->GetMainPopup()->GetEquipment()->GetEquipSlotWnd((int)GetHelpTargetId());
        break;
    case SLOT_KIND_RENT_ITEM:       // an avatar item
        pSource = g_pCGInterface->GetMainPopup()->GetEquipment()->GetAvatarSlotWnd((int)GetHelpTargetId());
        break;
    default:
        // assert FALSE (IFSlotWithHelp.cpp line 8571)
        SetSubKind(0);
        return;
    }
    if ( !pSource )
    {
        SetSubKind(0);
        return;
    }
    if ( !pSource->GetSlotObject() )
        return;

    SetPrimaryTextureName(LString(pSource->GetSlotObject()->GetRefObjData()->strAssocFileIcon), 0, 0);
    SetTooltipText(&pSource->m_wstrTooltip);
    CSOItem copy;
    copy = *pSource->GetSlotObject();
    copy.SetQuantity(pSource->GetSlotObject()->GetOverlapCount());
    copy.SetRefItemId(pSource->GetSlotObject()->GetRefItemId());
    SetSlotObject(pSource->GetSlotObject());
    m_slotItem = copy;
    SetSourceSlot(pSource->GetSourceIndex());
}

// 0x687A10
void CIFSlotWithHelp::CopyFromSlot(CIFSlotWithHelp* pSource)
{
    if ( !pSource )
        return;
    if ( pSource->GetSlotObject() )
    {
        CSOItem copy;
        copy = *pSource->GetSlotObject();
        copy.SetQuantity(pSource->GetSlotObject()->GetOverlapCount());
        copy.SetRefItemId(pSource->GetSlotObject()->GetRefItemId());
        SetSlotObject(pSource->GetSlotObject());
        m_slotItem = copy;
        m_slotItem.SetRefItemId(copy.GetRefItemId());
        SetTooltipText(&pSource->m_wstrTooltip);
    }
    else
    {
        SetSlotObject(NULL);
    }

    if ( pSource->GetSlotKind() == SLOT_KIND_QUICKBAR )
    {
        SetSubKind(pSource->GetSubKind());
        SetSourceSlot(pSource->GetSourceSlot());
    }
    else
    {
        SetSubKind(pSource->GetSlotKind());
        SetSourceSlot(pSource->GetSourceIndex());
    }
    SetHelpTarget(pSource->GetHelpTargetId());
    SetHelpKind(pSource->GetHelpKind());
    SetTooltipText(&pSource->m_wstrTooltip);
}

// 0x687BC0
void CIFSlotWithHelp::SetKindAndTarget(BYTE bySubKind, DWORD dwTargetId)
{
    SetSubKind(bySubKind);
    SetHelpTarget(dwTargetId);
    switch ( bySubKind )
    {
    case SLOT_KIND_SKILL:
    case SLOT_KIND_SKILL_2:
        RefreshSlotTexture();
        break;
    case SLOT_KIND_COS_COMMAND:
        RefreshSlotIconFromPlayer();
        break;
    case SLOT_KIND_REUSE_ITEM:
    case SLOT_KIND_REUSE_ITEM_2:
    case SLOT_KIND_RENT_ITEM:
        RefreshFromSourceWindow();
        break;
    case SLOT_KIND_ACTION:
        LoadSlotIconAndTooltip();
        break;
    default:
        break;
    }
}

// 0x687C70
void CIFSlotWithHelp::SetUnderbarSlotItem(CIFSlotWithHelp* pSource)
{
    // assert GetParentWndKind() == GDR_UNDERBAR (IFSlotWithHelp.cpp line 8827)
    CopyFromSlot(pSource);
}

// 0x67ECE0
void CIFSlotWithHelp::ClearSlot()
{
    DWORD dwKind = GetSlotKind();
    if ( dwKind == SLOT_KIND_QUICKBAR || dwKind == 168 || dwKind == 156 || dwKind == 190 || dwKind == 192 )
        m_pItem = NULL;
    if ( GetSlotKind() == SLOT_KIND_QUICKBAR )
        g_pCGInterface->GetUnderMenuBar();   // 0x777F10: the lookup, then an empty call on it
    SetShownNumber(-1);
    KillTimer(TIMER_SKILL_LINK);
    m_dwSubKind = 0;
    m_nSourceSlot = -1;
    if ( m_pEffectWnd )
    {
        CGWnd::ScheduleWindowDelete(m_pEffectWnd);
        m_pEffectWnd = NULL;
    }
    RenderCooldown(0);
    SetPrimaryTextureName(LString(""), 0, 0);
    if ( GetSlotKind() == 168 )
        return;
    LWString strEmpty;
    SetTooltipText(&strEmpty);
    RefreshQuantityState();
}

// 0x6809A0
void CIFSlotWithHelp::RefreshSlotTexture()
{
    if ( !GetHelpTargetId() )
        return;
    CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(GetHelpTargetId());
    if ( pSkill )
    {
        if ( g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.IsSkillOrHigherKnown(pSkill->GetRecord()->dwID) )
        {
            // The learned level of the skill's line, when it is higher.
            DWORD dwLearned = g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.FindSkillByGroup(
                pSkill->GetRecord()->dwGroupID);
            CSkillData* pLearned = g_GlobalDataManager.FindSkillDataOnDemand(dwLearned);
            CSkillData* pShown = pSkill;
            if ( pLearned && pSkill->GetRecord()->byBasicLevel < pLearned->GetRecord()->byBasicLevel )
            {
                SetHelpTarget(dwLearned);
                pShown = pLearned;
            }
            SetPrimaryTextureName(LString(pShown->GetRecord()->strUIIconFile), 0, 0);
            return;
        }
    }
    if ( g_GlobalDataManager.IsItemOptSkill(GetHelpTargetId()) )
    {
        // A missing skill leaves the icon unchanged (the original reads the icon of the NULL skill).
        if ( pSkill )
            SetPrimaryTextureName(LString(pSkill->GetRecord()->strUIIconFile), 0, 0);
        return;
    }
    if ( pSkill )
        SetPrimaryTextureName(LString(pSkill->GetRecord()->strUIIconFile), 0, 0);
    else
        ClearSlot();
}

// ================================================================================================
// Render helpers
// ================================================================================================

namespace
{
    // The four corners {left, top} .. {right, bottom} of a quad over the whole texture.
    void SetQuad(SIFVertex* pQuad, float fLeft, float fTop, float fRight, float fBottom)
    {
        for ( int i = 0; i < 4; ++i )
        {
            pQuad[i].z = 1.0f;
            pQuad[i].rhw = 0.1f;
        }
        pQuad[0].x = fLeft;   pQuad[0].y = fTop;     pQuad[0].u = 0.0f; pQuad[0].v = 0.0f;
        pQuad[1].x = fRight;  pQuad[1].y = fTop;     pQuad[1].u = 1.0f; pQuad[1].v = 0.0f;
        pQuad[2].x = fRight;  pQuad[2].y = fBottom;  pQuad[2].u = 1.0f; pQuad[2].v = 1.0f;
        pQuad[3].x = fLeft;   pQuad[3].y = fBottom;  pQuad[3].u = 0.0f; pQuad[3].v = 1.0f;
    }

    // One textured quad through the interface FVF.
    void DrawTexturedQuad(const SIFVertex* pQuad, IDirect3DTexture9* pTexture)
    {
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        g_RStateMgr.SetTexture(0, pTexture);
        IFDraw::DrawQuadFan(pQuad);
    }

    // The colours of the cool-down number: hours, minutes, seconds.
    const DWORD kCooldownHourColor   = 0xFF000CA9;
    const DWORD kCooldownMinuteColor = 0xFFE1E700;
    const DWORD kCooldownSecondColor = 0xFFFFFFFF;
    // flt_E1B7FC: the u of the cool-down quad's fourth corner.
    const float kCooldownCornerU = 0.1f;
}

// 0x00EB7940: the entry class of the magic-option skill popup (a static local of 0x680B20; its guard
// 0x00EEA4C8 also zeroes the two dwords after it, 0xEB7948 / 0xEB794C, never read).
static SGWndRuntimeClass* const s_pRelatedEntryClass = &g_CIFSlotWithHelpRuntimeClass;

// 0x680B20
BOOL CIFSlotWithHelp::BuildRelatedItemTooltip()
{
    // The equipment window's popup lists the skills the item's magic option slots carry.
    CIFPopupWnd* pPopup = static_cast<CIFPopupWnd*>(static_cast<CIFEquipment*>(GetParent())->GetHelpOverlay());
    pPopup->ClearPopupEntries();
    pPopup->m_ppEntryClass = &s_pRelatedEntryClass;

    RECT rcEntry = { 0, 0, 32, 32 };
    for ( int i = 0; i < CSOItem::MAGIC_OPTION_SLOT_COUNT; ++i )
    {
        CSOItem::SMagicOptionSlot* pOption = m_slotItem.GetMagicOptionSlot(i);
        if ( !pOption->dwId || pOption->dwId == 0xFFFFFFFF )
            continue;
        CIFSlotWithHelp* pEntry = static_cast<CIFSlotWithHelp*>(pPopup->CreatePopupEntry(&rcEntry));
        if ( !pEntry )
            continue;

        DWORD dwKind;
        DWORD dwSkillId = m_slotItem.GetMagicOptionSlot(i)->dwValue;
        CSkillData* pSkillData = dwSkillId ? g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId) : NULL;
        SSkillRecord* pSkill = pSkillData ? pSkillData->GetRecord() : NULL;
        // Not in the original (fix): a skill missing from the client data is handled as no skill.
        if ( dwSkillId && pSkill )
        {
            pEntry->m_nSourceIndex = GetEquipSlotFromTypeId(m_slotItem.GetRefObjData()->wTypeBits);   // inline 0x6667D0
            pEntry->SetHelpTarget(dwSkillId);
            pEntry->SetSlotWindowKind(pOption->dwId);
            pEntry->SetPrimaryTextureName(pSkill->strUIIconFile, 0, 0);
            pEntry->SetFlag64(pSkill->byBasicActivity != 0);
            pEntry->SetSubKind(SLOT_KIND_SKILL);
            dwKind = SLOT_KIND_SKILL;
        }
        else
        {
            pEntry->ClearSlot();
            pEntry->SetFlag64(0);
            dwKind = SLOT_KIND_SKILL_2;
        }
        pEntry->SetSlotKind(dwKind);
    }

    if ( pPopup->m_vecEntries.empty() )
        return FALSE;
    pPopup->SetPopupAnchor(this);
    return TRUE;
}

// 0x680CF0
void CIFSlotWithHelp::ToggleRelatedItemTooltip()
{
    CGWnd* pPopup = static_cast<CIFEquipment*>(GetParent())->GetHelpOverlay();
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->GetHelperBubble();
    CIFHelperBubbleWindow* pBubble2 = static_cast<CIFHelperBubbleWindow*>(g_pCGInterface->GetWindow103());
    if ( m_bRelatedTooltipShown )
    {
        HideHelpOverlay();
        ShowTooltip();
    }
    else
    {
        m_bRelatedTooltipShown = BuildRelatedItemTooltip();
    }

    // The bubbles that hold a text step aside while the popup is open.
    if ( pBubble->m_nTextWidth )
        pBubble->SetVisible(m_bRelatedTooltipShown == 0);
    if ( pBubble2->m_nTextWidth )
        pBubble2->SetVisible(m_bRelatedTooltipShown == 0);
    pPopup->SetVisible(m_bRelatedTooltipShown != 0);
}

// 0x680DA0
bool CIFSlotWithHelp::CanRenderOverlapCount()
{
    if ( !m_pItem || HasNoIcon() )
        return false;
    switch ( GetSlotKind() )
    {
    case SLOT_KIND_QUICKBAR:
        if ( GetSubKind() != SLOT_KIND_REUSE_ITEM )
            return false;
        if ( !STypeID(m_slotItem.GetRefObjData()->wTypeBits).IsExpendable() )
            return false;
        if ( m_pItem->GetOverlapCount() )
            return true;
        ClearSlot();
        return false;
    case 19: case 26: case 33: case 51: case 69: case 70: case 71: case 82:
    case 122: case 145: case 188: case 190: case 192:
        if ( !STypeID(m_pItem->GetRefObjData()->wTypeBits).IsExpendable() )
            return false;
        // assert ((CSOItem*)m_pObject)->GetOverlapCount() (IFSlotWithHelp.cpp line 1303)
        return true;
    case 140:
        if ( GetSubKind() != SLOT_KIND_REUSE_ITEM )
            return false;
        return STypeID(m_pItem->GetRefObjData()->wTypeBits).IsExpendable();
    case 168:
        if ( static_cast<CNIFEnchantWnd*>(g_NInterfaceResource.GetInterface(168))->m_by7A0 )
            return false;
        return STypeID(m_pItem->GetRefObjData()->wTypeBits).IsExpendable();
    default:
        return false;
    }
}

// 0x67BD70
void CIFSlotWithHelp::RenderOverlapCount(int nCount)
{
    if ( !m_bShowOverlapCount )
        return;
    SItemRecord* pRecord = g_GlobalDataManager.GetItemData(m_pItem->GetRefItemId());
    if ( pRecord && pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & kPetScrollChargeFlag) != 0 )
        return;

    RECT rc;
    GetRect(&rc);
    char szDigits[20];
    _itoa_s(nCount, szDigits, sizeof(szDigits), 10);
    size_t nDigits = strlen(szDigits);
    int nX = rc.left + 4 * (int)nDigits - 2;
    const float fTop = (float)(rc.top + 2) - 0.5f;
    const float fBottom = (float)(rc.top + 2) + 7.5f;
    SIFVertex quad[4];
    while ( nDigits )
    {
        int nDigit = szDigits[--nDigits] - '0';
        SetQuad(quad, (float)nX - 0.5f, fTop, (float)nX + 7.5f, fBottom);
        DrawTexturedQuad(quad, m_apNumberTex[nDigit]);
        nX -= 5;
    }
}

// 0x67C010
void CIFSlotWithHelp::RenderEquipmentDegree()
{
    STypeID type(m_pItem->GetRefObjData()->wTypeBits);
    if ( !type.IsTypeId_3_3_11_2() && !type.IsTypeId_3_3_11_1() && !type.IsTypeId_3_3_11_7()
         && !type.IsTypeId_3_3_11_5() && !type.IsTypeId_3_3_11_3() && !type.IsTypeId_3_3_10_2() )
        return;
    BYTE byDegree = m_pItem->GetRefObjData()->byExt1D0;   // the degree (1 .. 20)
    RECT rc;
    GetRect(&rc);
    SIFVertex quad[4];
    SetQuad(quad, (float)(rc.left + 2) - 0.5f, (float)(rc.top + 20) - 0.5f,
            (float)(rc.left + 2) + 23.5f, (float)(rc.top + 20) + 8.5f);
    DrawTexturedQuad(quad, m_apAlchemyTex[byDegree - 1]);
}

// 0x67C2D0
void CIFSlotWithHelp::RenderSlotNumber(int nNumber)
{
    RECT rc;
    GetRect(&rc);
    char szDigits[20];
    _itoa_s(nNumber, szDigits, sizeof(szDigits), 10);
    size_t nDigits = strlen(szDigits);
    int nX = rc.right + rc.left - 6;
    const float fTop = (float)(rc.top + 2) - 0.5f;
    const float fBottom = (float)(rc.top + 2) + 7.5f;
    SIFVertex quad[4];
    while ( nDigits )
    {
        int nDigit = szDigits[--nDigits] - '0';
        SetQuad(quad, (float)nX - 0.5f, fTop, (float)nX + 7.5f, fBottom);
        DrawTexturedQuad(quad, m_apNumberTex[nDigit]);
        nX -= 5;
    }
}

// 0x67C540
void CIFSlotWithHelp::RenderCenteredNumber(int nValue, DWORD dwColor)
{
    RECT rc;
    GetRect(&rc);
    char szDigits[20];
    _itoa_s(nValue, szDigits, sizeof(szDigits), 10);
    size_t nDigits = strlen(szDigits);
    int nX = rc.left + rc.right / 2 + 4 * (int)nDigits - 8;
    const float fTop = (float)(rc.bottom / 2 + rc.top - 6) - 0.5f;
    const float fBottom = (float)(rc.bottom / 2 + rc.top - 6) + 12.0f;
    SIFVertex quad[4];
    while ( nDigits )
    {
        int nDigit = szDigits[--nDigits] - '0';
        SetQuad(quad, (float)nX - 0.5f, fTop, (float)nX + 8.0f, fBottom);
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        g_RStateMgr.SetTexture(0, m_apCoolTimeTex[nDigit]);
        // The digit picture tinted with dwColor.
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TFACTOR);
        g_RStateMgr.SetRenderState(D3DRS_TEXTUREFACTOR, dwColor);
        IFDraw::DrawQuadFan(quad);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        nX -= 8;
    }
}

// 0x67C920
void CIFSlotWithHelp::RenderCooldown(int nRemainMs)
{
    SIFVertex quad[4];
    for ( int i = 0; i < 4; ++i )
        quad[i] = m_aVertices[i];
    if ( !nRemainMs )
        return;

    // The darkening picture over the icon, then the time left in hours / minutes / seconds.
    const int nSeconds = nRemainMs / 1000;
    IDirect3DTexture9* pTexture = nSeconds > 3600 ? m_apEffectTex[EFFECT_INT] : m_apEffectTex[EFFECT_ICON];
    quad[0].u = 0.0f;              quad[0].v = 0.0f;
    quad[1].u = 1.0f;              quad[1].v = 0.0f;
    quad[2].u = 1.0f;              quad[2].v = 1.0f;
    quad[3].u = kCooldownCornerU;  quad[3].v = 1.0f;
    DrawTexturedQuad(quad, pTexture);

    int nShown;
    DWORD dwColor;
    if ( nSeconds > 3600 )
    {
        nShown = nSeconds / 3600;
        dwColor = kCooldownHourColor;
    }
    else if ( nSeconds > 60 )
    {
        nShown = nSeconds / 60;
        dwColor = kCooldownMinuteColor;
    }
    else
    {
        nShown = nSeconds;
        dwColor = kCooldownSecondColor;
    }
    if ( nShown >= 0 )
        RenderCenteredNumber(nShown, dwColor);
}

// 0x67CBF0
void CIFSlotWithHelp::UpdateItemCooldown(CSOItem* pItem)
{
    if ( !pItem )
    {
        RenderCooldown(0);
        return;
    }

    CItemReuseDelayManager* pDelays = g_pCGInterface->m_pItemReuseDelay;   // 0x778BC0
    SItemRecord* pRecord = pItem->GetRefObjData();
    STypeID type(pRecord->wTypeBits);
    const BYTE byTid4 = type.GetTID4();
    DWORD dwKind = 0;      // the reuse-delay kind of the item kind

    if ( type.IsTypeId_3_3_1() )             // the potions
    {
        switch ( byTid4 )
        {
        case 1: dwKind = 1; break;
        case 2: dwKind = 2; break;
        case 3:
            if ( pRecord->dwCoolTimeParamId )
            {
                if ( pRecord->byCoolTime )
                    RenderCooldown(pDelays->GetGroupRemainTime(pRecord->byCoolTime));
                else
                    RenderCooldown(pDelays->GetItemRemainTime(pItem->GetRefItemId()));
                return;
            }
            dwKind = 3;
            break;
        case 4: dwKind = 4; break;
        case 5: dwKind = 5; break;
        case 7: dwKind = 6; break;
        case 9: dwKind = 7; break;
        case 10:
            // A group potion: its cool-down group, else the low byte of its id.
            if ( pRecord->byCoolTime )
                RenderCooldown(pDelays->GetGroupRemainTime(pRecord->byCoolTime));
            else
                RenderCooldown(pDelays->GetGroupRemainTime((BYTE)pItem->GetRefItemId()));
            return;
        default:
            RenderCooldown(0);
            return;
        }
        RenderCooldown(pDelays->GetRemainTime(dwKind));
        return;
    }
    if ( type.IsTypeId_3_3_2() )             // the cure pills
    {
        switch ( byTid4 )
        {
        case 1: dwKind = 13; break;
        case 6: dwKind = 14; break;
        case 7: dwKind = 15; break;
        default:
            RenderCooldown(0);
            return;
        }
        RenderCooldown(pDelays->GetRemainTime(dwKind));
        return;
    }
    if ( type.IsJobSuit() )
    {
        RenderCooldown(pDelays->GetRemainTime(16));
        return;
    }
    if ( type.IsTypeId_3_3_3(2) )
    {
        RenderCooldown(pItem->GetRefItemId() == g_dwAutoMobItemRefObjId ? pDelays->GetRemainTime(17) : 0);
        return;
    }
    if ( type.IsTypeId_3_3_13() && !pRecord->dwCoolTimeParamId )
    {
        switch ( byTid4 )
        {
        case 1:  dwKind = 19; break;
        case 2:  dwKind = 20; break;
        case 3:  dwKind = 21; break;
        case 6:  dwKind = 22; break;
        case 7:  dwKind = 23; break;
        case 8:  dwKind = 24; break;
        case 9:  dwKind = 25; break;
        case 10: dwKind = 26; break;
        case 11: dwKind = 27; break;
        default:
            RenderCooldown(0);
            return;
        }
        RenderCooldown(pDelays->GetRemainTime(dwKind));
        return;
    }
    if ( type.IsTypeId_3_3_12_3() )
    {
        RenderCooldown(pDelays->GetRemainTime(29));
        return;
    }
    if ( type.IsTypeId_3_3_12_123() )
    {
        RenderCooldown(byTid4 == 1 ? pDelays->GetRemainTime(30) : 0);
        return;
    }
    if ( type.IsTypeId_3_3_6() && !type.IsTypeId_3_3_6_2() )
    {
        RenderCooldown(pDelays->GetRemainTime(31));
        return;
    }
    // The rest: the item's cool-down group, else its own delay.
    if ( pRecord->byCoolTime )
        RenderCooldown(pDelays->GetGroupRemainTime(pRecord->byCoolTime));
    else
        RenderCooldown(pDelays->GetItemRemainTime(pItem->GetRefItemId()));
}

// --- the overlay pass (RenderItemOverlays) ------------------------------------------------------

namespace
{
    // The u / v of a quad's four corners: {u0, v0} {u1, v0} {u1, v1} {u0, v1}.
    void SetQuadUV(SIFVertex* pQuad, float fU0, float fV0, float fU1, float fV1)
    {
        pQuad[0].u = fU0; pQuad[0].v = fV0;
        pQuad[1].u = fU1; pQuad[1].v = fV0;
        pQuad[2].u = fU1; pQuad[2].v = fV1;
        pQuad[3].u = fU0; pQuad[3].v = fV1;
    }

    // Frame nFrame of a picture sheet with nColumns cells of fCell pixels to a row, fWidth x fHeight.
    void SetSheetFrame(SIFVertex* pQuad, int nFrame, int nColumns, float fCell, float fWidth, float fHeight)
    {
        const int nColumn = nFrame % nColumns;
        const int nRow = nFrame / nColumns;
        SetQuadUV(pQuad, (float)nColumn * fCell / fWidth, (float)nRow * fCell / fHeight,
                  (float)(nColumn + 1) * fCell / fWidth, (float)(nRow + 1) * fCell / fHeight);
    }

    // Frame nFrame of a one-row strip of fCell-pixel frames, fWidth pixels wide.
    void SetStripFrame(SIFVertex* pQuad, int nFrame, float fCell, float fWidth)
    {
        SetQuadUV(pQuad, (float)nFrame * fCell / fWidth, 0.0f, (float)(nFrame + 1) * fCell / fWidth, 1.0f);
    }

    // The cool-down sweep (skill_delay.ddj: 240 frames of 32 pixels, 16 to a row of the 512 x 512
    // picture) for fRatio (1 .. 0) of the time still to run.
    void SetDelaySweepFrame(SIFVertex* pQuad, float fRatio)
    {
        SetSheetFrame(pQuad, (int)(239.0f - fRatio * 239.0f), 16, 32.0f, 512.0f, 512.0f);
    }

    // Move the quad's top left corner up and left by fGrow and make the quad fSize pixels square.
    void GrowQuad(SIFVertex* pQuad, float fGrow, float fSize)
    {
        pQuad[0].x -= fGrow;
        pQuad[0].y -= fGrow;
        pQuad[1].x = pQuad[0].x + fSize; pQuad[1].y = pQuad[0].y;
        pQuad[2].x = pQuad[0].x + fSize; pQuad[2].y = pQuad[0].y + fSize;
        pQuad[3].x = pQuad[0].x;         pQuad[3].y = pQuad[0].y + fSize;
    }

    // DrawFlatBuffered colour of a disabled slot / an expired rental; front colour of a used-up
    // time-limited item.
    const DWORD kDisabledShade = 0x80000000;
    const DWORD kExpiredShade  = 0x80004B7E;
    // CSOItem::CheckRequirements masks: every check, all but bit 2, all but bit 11.
    const WORD  kAllRequirements     = 0xFFFF;
    const WORD  kRequirementsNoBit2  = 0xFFFB;
    const WORD  kRequirementsNoBit11 = 0xF7FF;
    // The help kind / target of the fortress portal action (as AppendFortressPortalCooldown).
    const int   kFortressPortalHelpKind = 100;
    const DWORD kFortressPortalActionId = 1015;
}

// 0x67CFB0: the pictures over the icon. One working quad (a copy of the fill quad) serves all of
// them; the flash passes enlarge it and the later passes draw at that size, as in the original.
void CIFSlotWithHelp::RenderItemOverlays()
{
    if ( !m_bSlotEnabled )
        DrawFlatBuffered(kDisabledShade);

    SIFVertex quad[4];
    for ( int i = 0; i < 4; ++i )
        quad[i] = m_aVertices[i];

    if ( m_bExchangeMarked )
        DrawTexturedQuad(m_aVertices, m_apOverlayTex[OVERLAY_EXCHANGE]);

    CSOItem* pItem = m_pItem;
    if ( pItem )
    {
        if ( pItem->IsValid() )
        {
            SRentItemRecord* pRent = pItem->GetRentInfo();
            if ( pRent->GetFlags() )
            {
                DWORD dwRentState = pRent->GetState();
                if ( dwRentState == 0 || dwRentState == 2 )
                    DrawFlatBuffered(kDisabledShade);
            }
            // An item in state 2: the pet edge (9 frames of 32 pixels in a 288-pixel strip).
            if ( pItem->GetState() == 2 && m_nEffectFrame > 0 )
            {
                SetStripFrame(quad, 9 - m_nEffectFrame, 32.0f, 288.0f);
                DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_PET_EDGE]);
            }
            // A rare item: the sparkle edge (32 frames, 8 x 4 of 32 pixels in 256 x 128).
            if ( CSOItem::IsRarity2Or6(pItem->GetRefObjData()) && m_nSparkleFrame > 0 )
            {
                SetSheetFrame(quad, 32 - m_nSparkleFrame, 8, 32.0f, 256.0f, 128.0f);
                DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_EDGE_RARE]);
            }
            // Time-limited equipment (3/1/14) outside the kind-167 window: the Nasrun edge while time
            // remains (12 frames of 32 pixels in a 512-pixel strip), a shade when it ran out.
            if ( STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() && GetSlotKind() != 167 )
            {
                if ( pItem->GetState() == 1 && pItem->GetRemainTime() > 0 )
                {
                    SetFrontColor(0);
                    if ( m_nSparkleFrame > 0 )
                    {
                        SetStripFrame(quad, (12 - m_nSparkleFrame) % 16, 32.0f, 512.0f);
                        DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_EDGE_NASRUN]);
                    }
                }
                else if ( pItem->GetState() == 1 && pItem->GetRemainTime() <= 0 )
                {
                    SetFrontColor(kExpiredShade);
                }
                else if ( pItem->GetState() == 0 )
                {
                    SetFrontColor(0);
                }
            }
        }
        if ( GetSlotKind() == 69 && CSOItem::IsRarity2Or6(pItem->GetRefObjData()) && m_nSparkleFrame > 0 )
        {
            SetSheetFrame(quad, 32 - m_nSparkleFrame, 8, 32.0f, 256.0f, 128.0f);
            DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_EDGE_RARE]);
        }
    }

    // A skill slot: the cool-down sweep (on the quick bar also its time), else the charge sweep.
    if ( GetSlotKind() == SLOT_KIND_SKILL_2
         || (GetSlotKind() == SLOT_KIND_QUICKBAR && GetSubKind() == SLOT_KIND_SKILL_2)
         || GetSubKind() == SLOT_KIND_SKILL )
    {
        SPlayerSkillLists& skillLists = g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists;
        const DWORD dwSkillId = GetHelpTargetId();
        if ( !dwSkillId )
            return;
        const SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
        CSkillCoolTimeManager* pCoolTime = g_pCGInterface->m_pSkillCoolTime;   // 0x778BB0
        float fRatio = 0.0f;
        if ( (skillLists.IsSkillOrHigherKnown(dwSkillId)
              || g_GlobalDataManager.IsItemOptSkill(dwSkillId) || pSkill)
             && (fRatio = pCoolTime->GetSkillCooldownRatio(dwSkillId)) != 0.0f )
        {
            SetDelaySweepFrame(quad, fRatio);
            DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_SKILL_DELAY]);
            if ( GetSlotKind() == SLOT_KIND_QUICKBAR
                 && (GetSubKind() == SLOT_KIND_SKILL_2 || GetSubKind() == SLOT_KIND_SKILL) )
                RenderCooldown(pCoolTime->GetSkillRemainingTime(dwSkillId));
        }
        else if ( skillLists.IsSkillOrHigherKnown(dwSkillId) )
        {
            // skill_charge.ddj: 16 frames of 16 pixels, 4 x 4 in 64 x 64.
            float fCharge = pCoolTime->GetSkillCooldownTailRatio(dwSkillId);
            if ( fCharge != 0.0f )
            {
                SetSheetFrame(quad, (int)(15.0f - fCharge * 15.0f), 4, 16.0f, 64.0f, 64.0f);
                DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_SKILL_CHARGE]);
            }
        }
    }

    const DWORD dwKind = GetSlotKind();
    const DWORD dwSubKind = GetSubKind();

    // An item slot with a reuse delay: the cool-down sweep of the item's delay kind / group.
    if ( (dwKind == SLOT_KIND_REUSE_ITEM || dwKind == SLOT_KIND_REUSE_ITEM_2 || dwKind == SLOT_KIND_ITEM_51
          || (dwKind == SLOT_KIND_QUICKBAR && (dwSubKind == SLOT_KIND_REUSE_ITEM || dwSubKind == SLOT_KIND_REUSE_ITEM_2))
          || (dwKind == 140 && dwSubKind == SLOT_KIND_REUSE_ITEM)
          || dwKind == 69 || dwKind == 19 || dwKind == 145 || dwKind == 33 || dwKind == 26)
         && pItem && pItem->IsValid() )
    {
        float fRatio = 0.0f;
        if ( GetReuseDelayRatio(pItem, &fRatio) && fRatio != 0.0f )
        {
            SetDelaySweepFrame(quad, fRatio);
            DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_SKILL_DELAY]);
            if ( dwKind == SLOT_KIND_QUICKBAR && dwSubKind == SLOT_KIND_REUSE_ITEM )
                UpdateItemCooldown(pItem);
        }
    }

    // An inventory / quick-bar item: the durability warning of a nearly worn-out piece, the
    // requirement / disabled marks of an item the character cannot use.
    if ( (dwKind == SLOT_KIND_REUSE_ITEM_2 || dwKind == SLOT_KIND_REUSE_ITEM || dwKind == SLOT_KIND_ITEM_51
          || (dwKind == SLOT_KIND_QUICKBAR && (dwSubKind == SLOT_KIND_REUSE_ITEM || dwSubKind == SLOT_KIND_REUSE_ITEM_2))
          || (dwKind == 140 && dwSubKind == SLOT_KIND_REUSE_ITEM))
         && pItem && pItem->IsValid() )
    {
        SItemRecord* pRecord = pItem->GetRefObjData();
        if ( pItem->CheckRequirements(kAllRequirements) || !pRecord->IsEquipment() )
        {
            // Equipment (not an accessory) with a max durability and 6 or less left: the warning
            // frame m_nTooltipContext / 17 (16-pixel frames, 8 x 4 in 128 x 64).
            if ( pRecord->IsEquipment() && !STypeID(pRecord->wTypeBits).IsAccessory()
                 && pItem->GetStats()->nDurability && pItem->GetDurability() <= 6 )
            {
                SetSheetFrame(quad, (int)((float)m_nTooltipContext / 17.0f * 16.0f), 8, 16.0f, 128.0f, 64.0f);
                DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_ITEM_WARNING]);
            }
        }
        else
        {
            const bool bBroken = pItem->CheckRequirements(kRequirementsNoBit2)
                                 || pItem->CheckRequirements(kRequirementsNoBit11);
            DrawTexturedQuad(m_aVertices, m_apOverlayTex[bBroken ? OVERLAY_ITEM_BROKEN : OVERLAY_DISABLE]);
        }
        if ( !pItem->CanUseFortressItem(0xFF) )
            DrawTexturedQuad(m_aVertices, m_apOverlayTex[OVERLAY_DISABLE]);
    }

    // The two flashes of a newly placed inventory item, drawn larger than the slot.
    if ( (dwKind == SLOT_KIND_REUSE_ITEM || dwKind == SLOT_KIND_REUSE_ITEM_2 || dwKind == 140)
         && pItem && pItem->IsValid() )
    {
        if ( m_nFlashTick1 > 0 )
        {
            // 72 pixels square from 20 pixels up and left; 20 frames, 8 x 4 of 32 in 256 x 128.
            GrowQuad(quad, 20.0f, 72.0f);
            SetSheetFrame(quad, 20 - m_nFlashTick1, 8, 32.0f, 256.0f, 128.0f);
            DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_MALL_REPAIR]);
        }
        if ( m_nFlashTick2 > 0 )
        {
            // 48 pixels square from 8 pixels further up and left; 16 frames, 4 x 4 of 32 in 128 x 128.
            GrowQuad(quad, 8.0f, 48.0f);
            SetSheetFrame(quad, 16 - m_nFlashTick2, 4, 32.0f, 128.0f, 128.0f);
            DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_MALL_TRANSGENDER]);
        }
    }

    // Timer 5 of an inventory item: 8 frames of 32 pixels in a 256-pixel strip.
    if ( (dwKind == SLOT_KIND_REUSE_ITEM || (dwKind == SLOT_KIND_QUICKBAR && dwSubKind == SLOT_KIND_REUSE_ITEM))
         && pItem && pItem->IsValid() && m_nTick5 > 0 )
    {
        SetStripFrame(quad, 8 - m_nTick5, 32.0f, 256.0f);
        DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_PET_LIFE]);
    }

    // The fortress portal action on the quick bar: the action window's cool-down sweep and time.
    if ( dwKind == SLOT_KIND_QUICKBAR && dwSubKind == SLOT_KIND_ACTION
         && m_nHelpKind == kFortressPortalHelpKind && m_dwHelpTargetId == kFortressPortalActionId )
    {
        float fRatio = g_pCGInterface->GetMainPopup()->GetActionWnd()->GetCooldownRatio();
        int nSeconds = g_pCGInterface->GetMainPopup()->GetActionWnd()->GetCooldown();
        if ( fRatio != 0.0f )
        {
            SetDelaySweepFrame(quad, fRatio);
            DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_SKILL_DELAY]);
            RenderCooldown(1000 * nSeconds);
        }
    }

    // The pet edge of the kind-188 window, and of a slot with m_b596 set.
    if ( dwKind == 188 && m_nEffectFrame > 0 )
    {
        SetStripFrame(quad, 9 - m_nEffectFrame, 32.0f, 288.0f);
        DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_PET_EDGE]);
    }
    if ( m_b596 && m_nEffectFrame > 0 )
    {
        SetStripFrame(quad, 9 - m_nEffectFrame, 32.0f, 288.0f);
        DrawTexturedQuad(quad, m_apOverlayTex[OVERLAY_PET_EDGE]);
    }

    // m_dw6B0: the darkening picture over the icon (the corners of the cool-down quad).
    if ( m_dw6B0 )
    {
        SetQuadUV(quad, 0.0f, 0.0f, 1.0f, 1.0f);
        quad[3].u = kCooldownCornerU;
        DrawTexturedQuad(quad, m_apEffectTex[EFFECT_INT]);
    }
}

// The reuse-delay part of 0x67CFB0: *pfRatio = the part still to run of pItem's delay kind, group or
// own delay (the same item kinds as UpdateItemCooldown); false when the item kind draws no sweep.
bool CIFSlotWithHelp::GetReuseDelayRatio(CSOItem* pItem, float* pfRatio)
{
    CItemReuseDelayManager* pDelays = g_pCGInterface->m_pItemReuseDelay;   // 0x778BC0
    SItemRecord* pRecord = pItem->GetRefObjData();
    STypeID type(pRecord->wTypeBits);
    const BYTE byTid4 = type.GetTID4();
    DWORD dwDelayKind = 0;

    if ( type.IsTypeId_3_3_1or2() )
    {
        if ( type.IsTypeId_3_3_1() )               // the potions
        {
            switch ( byTid4 )
            {
            case 1: dwDelayKind = 1; break;
            case 2: dwDelayKind = 2; break;
            case 3:
                if ( pRecord->dwCoolTimeParamId )
                {
                    *pfRatio = GetGroupOrItemRatio(pDelays, pItem);
                    return true;
                }
                dwDelayKind = 3;
                break;
            case 4: dwDelayKind = 4; break;
            case 5: dwDelayKind = 5; break;
            case 7: dwDelayKind = 6; break;
            case 9: dwDelayKind = 7; break;
            case 10:
                *pfRatio = GetGroupOrItemRatio(pDelays, pItem);
                return true;
            default:
                return false;
            }
        }
        else if ( type.IsTypeId_3_3_2() )          // the cure pills
        {
            switch ( byTid4 )
            {
            case 1: dwDelayKind = 13; break;
            case 6: dwDelayKind = 14; break;
            case 7: dwDelayKind = 15; break;
            default:
                return false;
            }
        }
        else
        {
            return false;
        }
        *pfRatio = pDelays->GetRemainRate(dwDelayKind);
        return true;
    }

    if ( type.IsJobSuit() )
    {
        *pfRatio = pDelays->GetRemainRate(16);
        return true;
    }
    if ( pRecord->IsTypeId_3_3_3_2() )
    {
        if ( pItem->GetRefItemId() != g_dwAutoMobItemRefObjId )
            return false;
        *pfRatio = pDelays->GetRemainRate(17);
        return true;
    }
    if ( type.IsTypeId_3_3_13() && !pRecord->dwCoolTimeParamId )
    {
        float fRatio = 0.0f;
        switch ( byTid4 )
        {
        case 1:  fRatio = pDelays->GetRemainRate(19); break;
        case 2:  fRatio = pDelays->GetRemainRate(20); break;
        case 3:  fRatio = pDelays->GetRemainRate(21); break;
        case 6:  fRatio = pDelays->GetRemainRate(22); break;
        case 7:  fRatio = pDelays->GetRemainRate(23); break;
        case 8:  fRatio = pDelays->GetRemainRate(24); break;
        case 9:  fRatio = pDelays->GetRemainRate(25); break;
        case 10: fRatio = pDelays->GetRemainRate(26); break;
        case 11: fRatio = pDelays->GetRemainRate(27); break;
        default: break;
        }
        // A charged pet summon scroll shows its charge fraction instead.
        SItemRecord* pRefRecord = g_GlobalDataManager.GetItemData(pItem->GetRefItemId());
        if ( pRefRecord->IsTypeId_3_3_13_15() && (pRefRecord->adwParamType[5] & kPetScrollChargeFlag) != 0 )
            fRatio = m_fOverlayAlpha;
        *pfRatio = fRatio;
        return true;
    }
    if ( type.IsTypeId_3_3_12_3() )
    {
        *pfRatio = pDelays->GetRemainRate(29);
        return true;
    }
    if ( type.IsTypeId_3_3_12_123() )
    {
        if ( byTid4 != 1 )
            return false;
        *pfRatio = pDelays->GetRemainRate(30);
        return true;
    }
    if ( type.IsTypeId_3_3_6() && !type.IsTypeId_3_3_6_2() )
    {
        *pfRatio = pDelays->GetRemainRate(31);
        return true;
    }
    *pfRatio = GetGroupOrItemRatio(pDelays, pItem);
    return true;
}

// The item's cool-down group, else its own delay (part of 0x67CFB0).
float CIFSlotWithHelp::GetGroupOrItemRatio(CItemReuseDelayManager* pDelays, CSOItem* pItem)
{
    SItemRecord* pRecord = pItem->GetRefObjData();
    if ( pRecord->byCoolTime )
        return pDelays->GetGroupRemainRate(pRecord->byCoolTime);
    return pDelays->GetItemRemainRate(pItem->GetRefItemId());
}

// 0x685E50 (vslot 13)
int CIFSlotWithHelp::DispatchEnabledPhases()
{
    int nResult = CIFWnd::DispatchEnabledPhases();
    if ( !m_bGachaAnimating )
        RenderItemOverlays();
    if ( CanRenderOverlapCount() )
    {
        // kinds 69 / 188 show their own count, the others the item's stack count
        if ( GetSlotKind() == 69 || GetSlotKind() == 188 )
            RenderOverlapCount(m_wOverlapCount);
        else
            RenderOverlapCount(m_pItem->GetOverlapCount());
        if ( m_bShowDegree )
            RenderEquipmentDegree();
    }
    if ( m_nShownNumber >= 0 )
        RenderSlotNumber(m_nShownNumber);
    return nResult;
}

// 0x685EE0 (vslot 33, the right button press): give up the capture; a kind-39 slot ignores the
// click, a slot with an icon acts on it (OnRightClick).
int CIFSlotWithHelp::StubReturnZero33(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    ReleaseCapture();
    if ( GetSlotKind() == 39 )
        return 0;
    if ( !HasNoIcon() )
        OnRightClick();
    return 1;
}

// --- the right click / item use (OnRightClick, ActivateInventoryItem) ----------------------------
namespace
{
    // The control ids of the CGInterface panels ActivateInventoryItem tests (FindValueByKey(id, 1)).
    const int CONTROL_WINDOW_26          = 26;    // 0x798D30
    const int CONTROL_WINDOW_33          = 33;    // 0x778A30
    const int CONTROL_COS_MANAGER        = 39;    // 0x799360
    const int CONTROL_DELAY_GAUGE_BOARD  = 40;    // 0x7994D0
    const int CONTROL_WINDOW_167         = 167;   // 0x7995E0
    const int CONTROL_COLLECTION         = 210;   // g_NInterfaceResource window
    // The message boxes ActivateInventoryItem opens (CMessageBoxManager::CreateMessageBox types).
    const int MSGBOX_CREST_GUILD_USER    = 21;
    const int MSGBOX_CREST_GUILD_DELETE  = 22;
    const int MSGBOX_CREST_UNION_USER    = 24;
    const int MSGBOX_CREST_UNION_DELETE  = 25;
    const int MSGBOX_3_3_12_3            = 28;
    const int MSGBOX_PET_ITEM            = 31;
    const int MSGBOX_3_3_3_3             = 33;
    const int MSGBOX_INVENTORY_ADDITION  = 43;
    const int MSGBOX_TIME_LIMITED        = 45;
    const int MSGBOX_3_3_12_7            = 46;
    // The client-side error message: 0xB04C {byte 2, WORD text id}.
    const WORD  MSG_CLIENT_ERROR         = 0xB04C;
    const WORD  ERROR_ITEM_IN_WINDOW     = 0x1835;   // 6197: an item window is open
    const WORD  ERROR_ITEM_STATE         = 0x1889;   // 6281: the character state forbids it
    // The system messages ActivateInventoryItem shows (CGInterface::ShowSystemMessage text ids).
    const int   SYSMSG_SCROLL_IN_USE     = 0x18EA;   // 6378
    const int   SYSMSG_COS_ACTIVE        = 0x18C9;   // 6345
    const DWORD kSystemMessageColor      = 0xFFDBC99B;
    // The cursor of the inventory slot selection (CGInterface::SetCursor).
    const int   CURSOR_SELECT_SLOT       = 166;

    // Post the client error message wTextId (0xB04C) to the current process's handlers.
    void PostClientError(WORD wTextId)
    {
        CMsgStreamBuffer msg(MSG_CLIENT_ERROR);
        BYTE byType = 2;
        msg.WriteBytes(&byType, 1);
        msg.WriteBytes(&wTextId, 2);
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    }
}

// 0x682040: the right click of the slot (OnRightButtonDown): a pending cursor action is cancelled;
// else by slot kind: run the quick-bar entry, cast the skill, give the COS command, use the
// inventory item, open the related-item tooltip, run the action.
char CIFSlotWithHelp::OnRightClick()
{
    if ( !g_pLocalPlayer )
        return 0;
    if ( g_pCGInterface->m_nCursorOverride >= 0 )
    {
        g_pCGInterface->SetCursor(-1);
        return 0;
    }
    switch ( GetSlotKind() )
    {
    case SLOT_KIND_QUICKBAR:
        g_pCGInterface->GetUnderMenuBar()->ActivateShortcut(GetSourceIndex());
        return 0;
    case SLOT_KIND_SKILL:
        if ( HasNoIcon() )
            return 0;
        g_InterfaceNetSender.RequestActionOnTarget(m_dwHelpTargetId, 0);
        return 0;
    case SLOT_KIND_COS_COMMAND:
        static_cast<CIFCOSManager*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_COS_MANAGER, true))->RelayToActiveCOSControl((BYTE)m_dwHelpTargetId, 0xFF);
        return 0;
    case SLOT_KIND_REUSE_ITEM:
        if ( CGWnd::s_pDragWindow || HasNoIcon() )
            return 0;
        return ActivateInventoryItem();
    case SLOT_KIND_REUSE_ITEM_2:
        ToggleRelatedItemTooltip();
        return 0;
    case SLOT_KIND_SKILL_2:
        // not in the start-up mission (SClientSettings::bForceWindowed, 0x4F9C50), on an enabled slot
        if ( g_Game.m_settings.bForceWindowed || !ReadSlotState() || HasNoIcon() )
            return 0;
        g_InterfaceNetSender.RequestActionOnTarget(m_dwHelpTargetId, 1);
        return 0;
    case SLOT_KIND_ACTION:
        if ( g_Game.m_settings.bForceWindowed || !ReadSlotState() || HasNoIcon() )
            return 0;
        g_pCGInterface->OnHotkeyCommand(m_nHelpKind, m_dwHelpTargetId);
        return 0;
    default:
        return 0;
    }
}

// --- the fortress items (UseItem) -------------------------------------------------------------------
namespace
{
    // The text ids of the 0xB04C client errors UseItem posts.
    const WORD  ERROR_FORT_NO_PLACE          = 0x18D8;   // 6360: no free fortress zone near the player
    const WORD  ERROR_FORT_RESTRICTED        = 0x18E0;   // 6368: the guild role may not use the item
    const WORD  ERROR_FORT_NO_FORTRESS       = 0x18E1;   // 6369: the player is in no fortress area
    const WORD  ERROR_FORT_NOT_IN_WAR        = 0x18E2;   // 6370: the fortress war is not on
    const WORD  ERROR_FORT_SIEGE_GUILD       = 0x18E3;   // 6371: the guild already besieges (battle camp)
    const WORD  ERROR_FORT_BARRICADE_OWNER   = 0x18E4;   // 6372: only the owner guild builds barricades
    const WORD  ERROR_FORT_NOT_OWNER         = 0x18E5;   // 6373: only the owner guild uses the item
    const WORD  ERROR_FORT_IN_WAR            = 0x18EE;   // 6382: not during the fortress war
    // The 0xB070 skill action result (CNetProcessIn::OnSkillActionResult) UseItem posts: {byte 2 = failed,
    // WORD error}; 0x3011 = no target selected.
    const WORD  MSG_SKILL_ACTION_RESULT      = 0xB070;
    const WORD  SKILL_ERROR_NO_TARGET        = 0x3011;
    // The message boxes of the fortress manuals (CMessageBoxManager::CreateMessageBox types).
    const int   MSGBOX_FORT_MANUAL_OWNER     = 37;
    const int   MSGBOX_FORT_MANUAL_WAR       = 38;
    // The targeting modes the manuals start (CGInterface::SetTargetingMode).
    const int   TARGETING_FORT_ITEM          = 1;
    const int   TARGETING_FORT_STRUCTURE     = 2;
    const int   TARGETING_FORT_WAR_ITEM      = 4;
    // The TypeID4 of the fortress items: 3/3/3 (scrolls) 6 .. 9, 3/3/6/2, 3/3/1-2/10.
    const BYTE  FORT_SCROLL_WAR              = 6;
    const BYTE  FORT_SCROLL_OWNER            = 7;
    const BYTE  FORT_SCROLL_MANUAL           = 8;
    const BYTE  FORT_SCROLL_FLAG             = 9;
    const BYTE  FORT_TARGET_ITEM             = 2;
    const BYTE  FORT_TARGET_POTION           = 10;
    // The pulse of a placed structure preview (CImitationObj::SetPulseTimer).
    const DWORD kPreviewPulseTimer           = 20;
    const DWORD kPreviewPulseIntervalMs      = 20;
    const BYTE  kPreviewPulseStep            = 2;
    // The interface window that shows the selected target (CIFTargetWindow, unported).
    const int   CONTROL_TARGET_WINDOW        = 16;

    // The selected target of window 16 (CIFTargetWindow; inline 0x778140).
    DWORD GetSelectedTargetId()
    {
        return static_cast<CIFTargetWindow*>(
            g_pCGInterface->m_windows.FindValueByKey(CONTROL_TARGET_WINDOW, true))->m_dwTargetId;
    }

    // Post the skill action failure wError (0xB070 {byte 2, WORD error}) to the current process's handlers.
    void PostSkillActionFailure(WORD wError)
    {
        CMsgStreamBuffer msg(MSG_SKILL_ACTION_RESULT);
        BYTE byResult = 2;
        msg.WriteBytes(&byResult, 1);
        msg.WriteBytes(&wError, 2);
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    }

    // 0x668AA0 (stdcall): whether the guild member strName holds one of the roles in the low six bits of
    // the item's restriction parameter (adwParamType[4]: 1, 2, 4, 8, 16, 32 -> the guild role tests).
    // FALSE for a NULL record.
    char MatchesItemRestriction(const SItemRecord* pRecord, LWString strName)
    {
        if ( !pRecord )
            return 0;
        const BYTE byRoles = (BYTE)pRecord->adwParamType[4];
        if ( ((byRoles & 0x01) && g_charDependentData.IsGuildMemberWithRole1(strName))
             || ((byRoles & 0x02) && g_charDependentData.IsGuildMemberWithRole2(strName))
             || ((byRoles & 0x04) && g_charDependentData.IsGuildMemberWithRole4(strName))
             || ((byRoles & 0x08) && g_charDependentData.IsGuildMemberWithRole8(strName))
             || ((byRoles & 0x10) && g_charDependentData.IsGuildMemberWithRole16(strName))
             || ((byRoles & 0x20) && g_charDependentData.IsGuildMemberWithRole32(strName)) )
            return 1;
        return 0;
    }

    // Part of 0x674B90: a pulsing preview of the fortress structure of pZone (the model file of pRecord)
    // for the manual in inventory slot nSlot; its id goes into the interface's highlight list.
    void PlaceStructurePreview(SEventZoneRecord* pZone, const SCharacterRecord* pRecord, int nSlot)
    {
        LString strModel(pRecord->strModelFile);
        CImitationObj* pPreview = static_cast<CImitationObj*>(
            g_pEntityManager->CreateEntity(&g_CImitationObjRuntimeClass, NULL));
        const SNavCallBack* pZoneObject = pZone->pZoneObject;
        pPreview->InitializeModelAndPosition(&strModel, pZoneObject->m_fRadius, pZoneObject->m_wRegionID,
                                             reinterpret_cast<const D3DXVECTOR3*>(&pZoneObject->m_fX));
        pPreview->m_pEventZone = pZone;
        pPreview->m_nItemSlot  = nSlot;
        pPreview->SetPulseTimer(kPreviewPulseTimer, kPreviewPulseIntervalMs, kPreviewPulseStep);
        g_pCGInterface->m_listTargetHighlights.push_back(pPreview->m_dwEntityId);   // 0x783D60
    }
}

// 0x674B90: use one of the fortress items of the slot's inventory item (only during the player's
// fortress conditions): the war scrolls / owner scrolls open their confirmation box, the battle camp /
// barricade manuals preview the free zones around the player and start the structure targeting, the
// targeted items need a selected target. Every refusal posts its client error. 1 when the item was used
// (or its targeting started).
char CIFSlotWithHelp::UseItem()
{
    CIFInventory* pInventoryWnd = g_pCGInterface->GetMainPopup()->GetInventory();
    CSOItem* pItem = pInventoryWnd->GetItemAt(GetSourceIndex());
    SItemRecord* pRecord = pItem->GetRefObjData();
    if ( !pRecord )
        return 0;
    const STypeID type(pRecord->wTypeBits);
    const DWORD dwFortress = g_pLocalPlayer->QuerySiegeFortress();
    SGuildRecord* pGuild = g_pLocalPlayer->GetGuild();
    if ( !pGuild )
        return 0;
    if ( !dwFortress )
    {
        PostClientError(ERROR_FORT_NO_FORTRESS);
        return 0;
    }

    // not while the item (or its cool-down group) still waits
    int nRemainMs;
    if ( pRecord->byCoolTime )
        nRemainMs = g_pCGInterface->m_pItemReuseDelay->GetGroupRemainTime(pRecord->byCoolTime);
    else
        nRemainMs = g_pCGInterface->m_pItemReuseDelay->GetItemRemainTime(pItem->GetRefItemId());
    if ( nRemainMs )
        return 0;

    const BYTE byTid4 = type.GetTID4();
    if ( !type.IsTypeId_3_3_3() )
    {
        if ( type.IsTypeId_3_3_6() )
        {
            // 3/3/6/2: used on the selected target during the war, not while riding
            if ( byTid4 != FORT_TARGET_ITEM )
                return 0;
            if ( g_pLocalPlayer->m_bMovementFrozen == 1 )
            {
                g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_SKILL_USE_FAIL_CANT_USEITEM_IN_RIDESTATE"));
                return 0;
            }
            if ( !g_GlobalDataManager.IsFortressWarActive(dwFortress) )
            {
                PostClientError(ERROR_FORT_NOT_IN_WAR);
                return 0;
            }
            if ( !GetSelectedTargetId() )
            {
                PostSkillActionFailure(SKILL_ERROR_NO_TARGET);
                return 0;
            }
            g_pCGInterface->SendUseItemPacket(GetSourceIndex(), -1, -1);
            return 1;
        }
        // 3/3/1-2/10: the same with a targeting object
        if ( !type.IsTypeId_3_3_1or2() || byTid4 != FORT_TARGET_POTION )
            return 0;
        if ( !g_GlobalDataManager.IsFortressWarActive(dwFortress) )
        {
            PostClientError(ERROR_FORT_NOT_IN_WAR);
            return 0;
        }
        if ( !GetSelectedTargetId() )
        {
            PostSkillActionFailure(SKILL_ERROR_NO_TARGET);
            return 0;
        }
        if ( !g_pCGInterface->GetTargetingObject() )
            return 0;
        g_pCGInterface->SendUseItemPacket(GetSourceIndex(), -1, -1);
        return 1;
    }

    switch ( byTid4 )
    {
    case FORT_SCROLL_WAR:
        if ( !g_GlobalDataManager.IsFortressWarActive(dwFortress) )
        {
            PostClientError(ERROR_FORT_NOT_IN_WAR);
            return 0;
        }
        if ( !MatchesItemRestriction(pRecord, g_pLocalPlayer->GetCharName()) )
        {
            PostClientError(ERROR_FORT_RESTRICTED);
            return 0;
        }
        g_pCGInterface->m_nTargetingContext = GetSourceIndex();      // inline 0x7792B0
        g_pCGInterface->SetTargetingMode(TARGETING_FORT_WAR_ITEM);
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, MSGBOX_FORT_MANUAL_WAR,
                                                                 GetSourceIndex(), g_dwLocalPlayerGID, LWString(L""));
        return 1;

    case FORT_SCROLL_OWNER:
        // only out of the war, and only for the guild that holds the fortress
        if ( g_GlobalDataManager.IsFortressWarActive(dwFortress) )
        {
            PostClientError(ERROR_FORT_IN_WAR);
            return 0;
        }
        if ( !(g_GlobalDataManager.GetFortressGuildName(g_pLocalPlayer->QuerySiegeFortress()) == pGuild->strName) )
        {
            PostClientError(ERROR_FORT_NOT_OWNER);
            return 0;
        }
        if ( !MatchesItemRestriction(pRecord, g_pLocalPlayer->GetCharName()) )
        {
            PostClientError(ERROR_FORT_RESTRICTED);
            return 0;
        }
        g_pCGInterface->m_nTargetingContext = GetSourceIndex();
        g_pCGInterface->SetTargetingMode(TARGETING_FORT_ITEM);
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, MSGBOX_FORT_MANUAL_OWNER,
                                                                 GetSourceIndex(), g_dwLocalPlayerGID, LWString(L""));
        return 1;

    case FORT_SCROLL_MANUAL:
    {
        if ( !g_GlobalDataManager.IsFortressWarActive(dwFortress) )
        {
            PostClientError(ERROR_FORT_NOT_IN_WAR);
            return 0;
        }
        CNIFWorldMap* pWorldMap = static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd());
        const float fRadius = (float)(int)pRecord->adwExt234[8];      // the manual's build radius
        LList<SEventZoneRecord*>::Type listZones;
        if ( pRecord->strCodeName == L"ITEM_FORT_MANUAL_BATTLECAMP" )
        {
            // the battle camp: a besieging guild only, on a free headquarters zone
            if ( g_charDependentData.IsSiegeGuild(pGuild->dwGuildId) )
            {
                PostClientError(ERROR_FORT_SIEGE_GUILD);
                return 0;
            }
            if ( !MatchesItemRestriction(pRecord, g_pLocalPlayer->GetCharName()) )
            {
                PostClientError(ERROR_FORT_RESTRICTED);
                return 0;
            }
            if ( !g_GlobalDataManager.CollectNearbyHeadquarters(&listZones, &pWorldMap->m_listAnimatedMarkers, fRadius) )
            {
                PostClientError(ERROR_FORT_NO_PLACE);
                return 0;
            }
            // each zone shows the structure the manual builds there (its first upgrade step down)
            for ( LList<SEventZoneRecord*>::Type::iterator it = listZones.begin(); it != listZones.end(); ++it )
            {
                SEventZoneRecord* pZone = *it;
                g_GlobalDataManager.FindCharacterDataByCodeName(pZone->astrText50[0]);   // result unused
                const SCharacterRecord* pZoneRecord =
                    g_GlobalDataManager.FindCharacterDataByCodeName(pZone->astrText50[0])->GetRecord();
                const DWORD dwStructId = g_GlobalDataManager.ResolveStructUpgrade(pZoneRecord->dwID, -1);
                PlaceStructurePreview(pZone, g_GlobalDataManager.FindCharacterDataOnDemand(dwStructId)->GetRecord(),
                                      GetSourceIndex());
            }
        }
        else if ( pRecord->strCodeName == L"ITEM_FORT_MANUAL_BARRICADE" )
        {
            // the barricade: the owner guild only, on a free barricade zone
            if ( !(g_GlobalDataManager.GetFortressGuildName(g_pLocalPlayer->QuerySiegeFortress()) == pGuild->strName) )
            {
                PostClientError(ERROR_FORT_BARRICADE_OWNER);
                return 0;
            }
            if ( !MatchesItemRestriction(pRecord, g_pLocalPlayer->GetCharName()) )
            {
                PostClientError(ERROR_FORT_RESTRICTED);
                return 0;
            }
            if ( !g_GlobalDataManager.CollectNearbyBarricades(&listZones, &pWorldMap->m_listAnimatedMarkers, fRadius) )
            {
                PostClientError(ERROR_FORT_NO_PLACE);
                return 0;
            }
            for ( LList<SEventZoneRecord*>::Type::iterator it = listZones.begin(); it != listZones.end(); ++it )
            {
                SEventZoneRecord* pZone = *it;
                PlaceStructurePreview(pZone,
                                      g_GlobalDataManager.FindCharacterDataByCodeName(pZone->astrText50[0])->GetRecord(),
                                      GetSourceIndex());
            }
        }
        else
        {
            return 0;
        }
        g_pCGInterface->m_nTargetingContext = GetSourceIndex();
        g_pCGInterface->SetTargetingMode(TARGETING_FORT_STRUCTURE);
        return 1;
    }

    case FORT_SCROLL_FLAG:
        if ( !g_GlobalDataManager.IsFortressWarActive(dwFortress) )
        {
            PostClientError(ERROR_FORT_NOT_IN_WAR);
            return 0;
        }
        if ( !MatchesItemRestriction(pRecord, g_pLocalPlayer->GetCharName()) )
        {
            PostClientError(ERROR_FORT_RESTRICTED);
            return 0;
        }
        g_pCGInterface->m_nTargetingContext = GetSourceIndex();
        g_pCGInterface->SetTargetingMode(TARGETING_FORT_ITEM);
        return 1;

    default:
        return 0;
    }
}

// 0x676570: use the inventory item of the slot (GetSourceIndex): the item kinds with a confirmation
// open their message box, the fortress items go to UseItem, the rest send the use packet.
char CIFSlotWithHelp::ActivateInventoryItem()
{
    CIFInventory* pInventoryWnd = g_pCGInterface->GetMainPopup()->GetInventory();
    CSOItem* pItem = pInventoryWnd->GetItemAt(GetSourceIndex());
    if ( !pItem->IsValid() )
        return 0;
    STypeID type(pItem->GetRefObjData()->wTypeBits);
    const BYTE byTid4 = type.GetTID4();

    // not while the character waits out a team-event equipment delay
    if ( g_pLocalPlayer && g_pLocalPlayer->m_byEventTeam != 0xFF && g_pLocalPlayer->GetEquipCooldownSeconds() )
        return 0;

    // a pending targeting mode ends (1 .. 4, 10; 2 and 3 also drop their delay gauges)
    switch ( g_pCGInterface->m_nTargetingMode )
    {
    case 2:
        if ( CIFDelayGaugeBoard* pBoard = static_cast<CIFDelayGaugeBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true)) )
        {
            g_pCGInterface->ClearTargetHighlights();
            pBoard->RemoveDelay(3);
        }
        g_pCGInterface->SetTargetingMode(0);
        break;
    case 3:
        if ( CIFDelayGaugeBoard* pBoard = static_cast<CIFDelayGaugeBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_DELAY_GAUGE_BOARD, true)) )
            pBoard->RemoveDelay(4);
        g_pCGInterface->SetTargetingMode(0);
        break;
    case 1: case 4: case 10:
        g_pCGInterface->SetTargetingMode(0);
        break;
    default:
        break;
    }

    // not while one of the item windows is open (or the 0x7B4 lock is set)
    CIFWnd* pWnd33 = g_pCGInterface->m_windows.FindValueByKey(CONTROL_WINDOW_33, true);
    if ( (pWnd33 && pWnd33->IsVisible())
         || g_pCGInterface->m_windows.FindValueByKey(CONTROL_WINDOW_26, true)->IsVisible()
         || g_pCGInterface->m_by7B4
         || g_pCGInterface->m_windows.FindValueByKey(CONTROL_WINDOW_167, true) )
    {
        PostClientError(ERROR_ITEM_IN_WINDOW);
        return 0;
    }

    CMessageBoxManager* pBoxes = g_pCGInterface->GetMessageBoxManager();
    const int nSlot = GetSourceIndex();

    // a 3/2/3/1 item without an amount: the pet item box
    if ( type.IsTypeId_3_2_3_1() && pItem->m_dwGoldAmount == (DWORD)-1 )
    {
        if ( CIFMessageBox* pBox = pBoxes->CreateMessageBox(g_pCGInterface, MSGBOX_PET_ITEM, 1,
                                                            g_dwLocalPlayerGID, LWString()) )
            pBox->SetParam("1", nSlot);
        return 1;
    }
    SItemRecord* pRecord = pItem->GetRefObjData();
    if ( !pRecord->byCanUse )
        return 0;
    if ( type.IsTypeId_3_3_12_123() && byTid4 == 1 )
    {
        g_pCGInterface->ShowSystemMessage(1, SYSMSG_SCROLL_IN_USE, kSystemMessageColor, 0, 1);
        return 0;
    }
    // a character state forbids items (bit 0 of the active states), except the 3/3/13/6 items
    if ( (g_pLocalPlayer->m_wActiveStates & 1) == 0 && !(type.IsTypeId_3_3_13() && byTid4 == 6) )
    {
        PostClientError(ERROR_ITEM_STATE);
        return 0;
    }
    if ( (pRecord->byCanUse & 0x81) == 0x81 && type.IsTypeId_3_3_13() )
    {
        switch ( byTid4 )
        {
        case 8: case 12: case 15: case 16:
            break;      // the slot selection below
        default:
            if ( CIFMessageBox* pBox = pBoxes->CreateMessageBox(g_pCGInterface, MSGBOX_PET_ITEM, 1,
                                                                g_dwLocalPlayerGID, LWString()) )
                pBox->SetParam("1", nSlot);
            return 1;
        }
        return SelectInventorySlot(pInventoryWnd, nSlot);
    }
    if ( type.IsTypeId_3_3_3() )
    {
        switch ( byTid4 )
        {
        case 3:
            pBoxes->CreateMessageBox(g_pCGInterface, MSGBOX_3_3_3_3, nSlot, g_dwLocalPlayerGID, LWString());
            return 1;
        case 5:
            g_pCGInterface->ShowWholeChat(1, nSlot);
            return 1;
        case 6: case 7: case 8: case 9:
            return UseItem();
        default:
            g_pCGInterface->SendUseItemPacket(nSlot, -1, -1);
            return 1;
        }
    }
    if ( type.IsTypeId_3_3_6() )
    {
        if ( byTid4 == 2 )
            return UseItem();
        g_pCGInterface->SendUseItemPacket(nSlot, -1, -1);
        return 1;
    }
    if ( type.IsTypeId_3_3_1() )             // the potions
    {
        if ( byTid4 == 6 )
            return SelectInventorySlot(pInventoryWnd, nSlot);
        if ( byTid4 == 10 )
            return UseItem();
        g_pCGInterface->SendUseItemPacket(nSlot, -1, -1);
        return 1;
    }
    if ( type.IsTypeId_3_3_13() )
    {
        switch ( byTid4 )
        {
        case 9:
            g_pCGInterface->ShowPlayerModelChange(1, nSlot);
            return 1;
        case 11:
            return SelectInventorySlot(pInventoryWnd, nSlot);
        case 17:
            return OpenStorageExpansionBox(pRecord, nSlot);
        default:
            if ( pRecord->strCodeName == L"ITEM_MALL_SKILL_RESTORATION_POTION"
                 || pRecord->strCodeName == L"ITEM_QNO_RM_OLDWOMAN_2_02" )
            {
                g_pCGInterface->SetPendingResource(pRecord);
                g_pCGInterface->ToggleSkillWithdrawalWnd(1, 3);
                return 1;
            }
            g_pCGInterface->SendUseItemPacket(nSlot, -1, -1);
            return 1;
        }
    }

    // the other consumables
    int nBoxType = 0;
    if ( type.IsTypeId_3_3_9() )
    {
        g_pCGInterface->SendUseItemPacket(nSlot, -1, -1);
        return 1;
    }
    if ( type.IsTypeId_3_3_12_2() )
    {
        // the guild / union crests
        if ( pRecord->strCodeName == L"ITEM_ETC_GUILD_CREST_USER" )
            nBoxType = MSGBOX_CREST_GUILD_USER;
        else if ( pRecord->strCodeName == L"ITEM_ETC_GUILD_CREST_DELETE" )
            nBoxType = MSGBOX_CREST_GUILD_DELETE;
        else if ( pRecord->strCodeName == L"ITEM_ETC_UNION_CREST_USER" )
            nBoxType = MSGBOX_CREST_UNION_USER;
        else if ( pRecord->strCodeName == L"ITEM_ETC_UNION_CREST_DELETE" )
            nBoxType = MSGBOX_CREST_UNION_DELETE;
        else
            return 1;
    }
    else if ( type.IsTypeId_3_3_12_3() )
    {
        nBoxType = MSGBOX_3_3_12_3;
    }
    else if ( type.IsTypeId_3_3_12_123() )
    {
        // a 3/3/12/1 scroll cannot be used while a COS of kind 4 is out
        if ( byTid4 == 1 && g_pLocalPlayer->GetCosDataMgr()->HasCosOfType(4) )
        {
            g_pCGInterface->ShowSystemMessage(1, SYSMSG_COS_ACTIVE, kSystemMessageColor, 0, 1);
            return 0;
        }
        g_pCGInterface->SendUseItemPacket(nSlot, -1, -1);
        return 1;
    }
    else if ( type.IsTypeId_3_1_14() )
    {
        if ( pItem->GetState() )
            return 0;
        nBoxType = MSGBOX_TIME_LIMITED;
    }
    else if ( type.IsTypeId_3_3_12_7() )
    {
        nBoxType = MSGBOX_3_3_12_7;
    }
    else if ( type.IsTypeId_3_3_12_5() )
    {
        CNIFCollectionMsgBox* pMsgBox =
            static_cast<CNIFCollectionWnd*>(g_NInterfaceResource.GetInterface(CONTROL_COLLECTION))->GetMsgBox();
        pMsgBox->ShowCollectionItem(pItem->GetRefItemId(), nSlot);
        return 1;
    }
    else
    {
        g_pCGInterface->SendUseItemPacket(nSlot, -1, -1);
        return 1;
    }
    pBoxes->CreateMessageBox(g_pCGInterface, nBoxType, nSlot, g_dwLocalPlayerGID, LWString());
    return 1;
}

// The slot-selection part of 0x676570 (LABEL_47): select the inventory slot nSlot and switch to the
// slot-selection cursor. 1.
char CIFSlotWithHelp::SelectInventorySlot(CGWnd* pInventoryWnd, int nSlot)
{
    static_cast<CIFInventory*>(pInventoryWnd)->SetSelectedSlot(nSlot);   // 0x6AEF80 (inlined)
    g_pCGInterface->SetCursor(CURSOR_SELECT_SLOT);
    return 1;
}

// The 3/3/13/17 part of 0x676570: the storage expansion confirmation (message box 43, simple box
// type 11) of the inventory / warehouse addition item pRecord in slot nSlot. 1.
char CIFSlotWithHelp::OpenStorageExpansionBox(SItemRecord* pRecord, int nSlot)
{
    if ( g_pCGInterface->GetMessageBoxManager()->HasMessageBox(MSGBOX_INVENTORY_ADDITION) )
        return 1;
    SDisplayConfig* pDisplay = GetCurrentDisplayConfig();
    const int nX = (pDisplay->nScreenWidth - 308) >> 1;
    const int nY = (pDisplay->nScreenHeight - 144) >> 1;
    RECT rc = { 0, 0, 400, 144 };
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(g_pCGInterface, &g_CIFMessageBoxRuntimeClass, &rc, 102, 0));
    pBox->MoveToAlias(nX, nY);
    pBox->SetText(g_TextStringManager.GetText(L"UIIT_STT_CONFIRM_BOX")->c_str());
    pBox->SwitchBoxType(1);
    pBox->SetupMessageBox(MSGBOX_INVENTORY_ADDITION, 0);
    pBox->m_apLabel[0]->SetVisible(1);
    if ( pRecord->strCodeName == L"ITEM_MALL_INVENTORY_ADDITION" )
        pBox->m_apLabel[0]->SetText(
            g_TextStringManager.GetText(L"UIIT_STT_STORAGE_EXPANSION_INVENTORY_ADDITION_ITEM_USE")->c_str());
    else if ( pRecord->strCodeName == L"ITEM_MALL_WAREHOUSE_ADDITION" )
        pBox->m_apLabel[0]->SetText(
            g_TextStringManager.GetText(L"UIIT_STT_STORAGE_EXPANSION_WAREHOUSE_ADDITION_ITEM_USE")->c_str());
    else
    {
        if ( !BSAssertDialog(3059, "D:\\vss-od\\Silkroad\\Client\\client\\IFSlotWithHelp.cpp",
                             "Invalid Tid(%x) ItemCheck MsgBox") )
            __debugbreak();
    }
    pBox->SetParam("SLOT", nSlot);
    pBox->SetParam("simple_msgbox_type", 11);
    pBox->LayoutButtons();
    return 1;
}

// --- the tooltip assembly (ShowTooltip, AppendItemHelp, AppendEquipmentHelp) ---------------------
namespace
{
    // The slot kinds whose tooltip is the item help (ShowTooltip).
    bool IsItemHelpKind(DWORD dwKind)
    {
        switch ( dwKind )
        {
        case 15: case 19: case 26: case 33: case 51: case 53: case 69: case 70: case 71: case 78:
        case 82: case 122: case 140: case 145: case 156: case 167: case 168: case 188: case 190:
        case 192: case 304:
            return true;
        default:
            return false;
        }
    }

    // The second helper bubble (control 103) next to the first one: the set / socket lines.
    CIFHelperBubbleWindow* GetSecondBubble()
    {
        return static_cast<CIFHelperBubbleWindow*>(g_pCGInterface->GetWindow103());   // 0x798DC0
    }

    // The hovered window is a package slot (CIFSlotWithHelpForPackage).
    bool IsHoverPackageSlot()
    {
        return CGWnd::s_pHoverWindow->GetClassMetadataAddress() == &g_CIFSlotWithHelpForPackageRuntimeClass;
    }
}

// --- the alchemy stones (AppendAlchemyItemHelp) -----------------------------------------------------
namespace
{
    // The item groups an alchemy stone applies to and the text of each in the "target item" line, in
    // the line's order (the stone's targets come from its option's AvailItemGroup columns or from its
    // fourth parameter).
    struct SAlchemyTargetGroup
    {
        const wchar_t* pszGroup;     // the AvailItemGroup name
        const wchar_t* pszTextKey;   // its text
    };
    const SAlchemyTargetGroup s_aAlchemyTargetGroups[] =
    {
        { L"weapon",                L"UIIT_STT_WEAPON_TYPE" },
        { L"armor",                 L"UIIT_STT_ARMOR_TYPE" },
        { L"shield",                L"UIIT_STT_SHIELD" },
        { L"accessory",             L"UIIT_STT_ACCESSARY_TYPE" },
        { L"helm",                  L"UIIT_STT_ARMOR_POSITION_HEAD" },
        { L"shoulderguard",         L"UIIT_STT_ARMOR_POSITION_SHOULDER" },
        { L"mail",                  L"UIIT_STT_ARMOR_POSITION_BREAST" },
        { L"pants",                 L"UIIT_STT_ARMOR_POSITION_LEG" },
        { L"gauntlet",              L"UIIT_STT_ARMOR_POSITION_HAND" },
        { L"boots",                 L"UIIT_STT_ARMOR_POSITION_FOOT" },
        { L"earring",               L"UIIT_STT_ACCESSARY_EARRING" },
        { L"necklace",              L"UIIT_STT_ACCESSARY_NECKLACE" },
        { L"ring",                  L"UIIT_STT_ACCESSARY_RING" },
        { L"honor",                 L"UIIT_STT_HONOR_TYPE" },
        { L"avatar_special_armlet", L"PARAM_NASRUN" },
    };
    // kAvatarArmletGroup (above): the group of the avatar armlet stones, they have no degree line.
    // The magic stone option whose targets are its fourth parameter (as for the attribute stones).
    const wchar_t kRepairOptionName[]  = L"MATTR_REPAIR";
}

// 0x683290: the help of an alchemy stone (expendable 3/3/11: the attribute stone /2, the magic stones /1
// and /7): its kind, the item kinds it applies to, the degree it needs (not for the avatar armlet stones)
// and its assimilation probability.
void CIFSlotWithHelp::AppendAlchemyItemHelp(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return;
    const LWString strBlank(L" ");
    LWString strLine;
    LWString strDelimiters;     // between the target groups of the stone (none for other items)
    LWString strTargets;        // the target groups
    wchar_t szLine[512];

    const SItemRecord* pRecord = pItem->GetRefObjData();
    const STypeID type(pRecord->wTypeBits);
    if ( type.IsTypeId_3_3_11_2() )
    {
        // the attribute stone: its targets are its fourth parameter, comma separated
        strDelimiters = L",";
        swprintf_s(szLine, 512, L"%s: %s", Text(L"UIIT_STT_ITEM_TYPE"), Text(L"UIIT_STT_ITEM_TYPE_ALCHEMY_ATTRSTONE"));
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        strTargets = pItem->GetRefObjData()->astrParam[3];
    }
    else if ( type.IsTypeId_3_3_11_1() || type.IsTypeId_3_3_11_7() )
    {
        // the magic stones: the item groups of the option they carry, space separated
        strDelimiters = L" ";
        swprintf_s(szLine, 512, L"%s: %s", Text(L"UIIT_STT_ITEM_TYPE"), Text(L"UIIT_STT_ITEM_TYPE_ALCHEMY_MAGICSTONE"));
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        const LWString strOptionName(pItem->GetRefObjData()->astrParam[0]);
        LWString strGroups;
        const SMagicOptionRecord* pOption = g_GlobalDataManager.FindMagicOptionByName(strOptionName);
        for ( int i = 0; i < 10; ++i )
        {
            if ( pOption )
            {
                strGroups.append(pOption->astrAvailItemGroup[i]);
                strGroups.append(L" ");
            }
        }
        strTargets = strGroups;
        if ( strOptionName == kRepairOptionName )
            strTargets = pItem->GetRefObjData()->astrParam[3];
    }

    LSet<LWString>::Type setTargets;
    size_t nPos = 0;
    LWString strToken;
    while ( SplitToken(strTargets, &strToken, strDelimiters.c_str(), &nPos) )
        setTargets.insert(strToken);

    // "<target item>: " followed by the text of every group the stone applies to
    swprintf_s(szLine, 512, L"%s: ", Text(L"UIIT_STT_TARGET_ITEM"));
    strLine = szLine;
    for ( int i = 0; i < _countof(s_aAlchemyTargetGroups); ++i )
    {
        if ( setTargets.find(LWString(s_aAlchemyTargetGroups[i].pszGroup)) != setTargets.end() )
        {
            strLine.append(Text(s_aAlchemyTargetGroups[i].pszTextKey));
            strLine.append(L" ");
        }
    }
    pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);

    if ( setTargets.find(LWString(kAvatarArmletGroup)) == setTargets.end() )
    {
        // "<target item degree>: <n><degree>"
        swprintf_s(szLine, 512, L"%s: %d%s", Text(L"UIIT_STT_TARGET_ITEM_CLASS"),
                   (BYTE)pItem->GetRefObjData()->adwParamType[0], Text(L"UIIT_STT_CLASS"));
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
    }

    // "<assimilation><probability>: <n>%" (the stone's option level)
    const BYTE byProbability = pItem->GetOptLevel();
    swprintf_s(szLine, 512, L"%s%s: %d%%", Text(L"PARAM_ATTR_ASSIMILATION"), Text(L"UIIT_STT_PROBABILITY"),
               byProbability);
    strLine = szLine;
    pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
}

// --- the COS items (AppendCosItemHelp) ------------------------------------------------------------
namespace
{
    // The colour of the type line and of the headings of the COS item help.
    const DWORD kCosHeadingColor = 0xFFEFDAA4;
    // The slot byte of the COS timed entry that is the pet inventory (SCOSInfo::m_mapCooldown).
    const BYTE  kCosInventoryEntrySlot = 1;
    // STimedEffect kinds of a pet item: 0 a skill cool-down, 5 (value 1) the pet inventory.
    const BYTE  kTimedEffectSkill     = 0;
    const BYTE  kTimedEffectCosEntry  = 5;

    // szLine (128) becomes "<d><day> <h><hour> <m><minute>", "<h><hour> <m><minute>", "<m><minute>"
    // or "<s><second>" of nSeconds (the first unit that is not zero decides the form); it is left as
    // it is when all are zero.
    void FormatCosTimeLeft(wchar_t* szLine, int nSeconds)
    {
        const int nDays    = nSeconds / 86400;
        const int nRest    = nSeconds % 86400;
        const int nHours   = nRest / 3600;
        const int nMinutes = nRest % 3600 / 60;
        const int nSecs    = nRest % 3600 % 60;
        if ( nDays )
            swprintf_s(szLine, 128, L"%d%s %d%s %d%s", nDays, Text(L"PARAM_DAY"), nHours, Text(L"PARAM_HOUR"),
                       nMinutes, Text(L"PARAM_MINUTE"));
        else if ( nHours )
            swprintf_s(szLine, 128, L"%d%s %d%s", nHours, Text(L"PARAM_HOUR"), nMinutes, Text(L"PARAM_MINUTE"));
        else if ( nMinutes )
            swprintf_s(szLine, 128, L"%d%s", nMinutes, Text(L"PARAM_MINUTE"));
        else if ( nSecs )
            swprintf_s(szLine, 128, L"%d%s", nSecs, Text(L"PARAM_SECOND"));
    }

    // A running timer of a rented COS: the heading pszHeadingKey, then the time left (nSeconds) in
    // white; szLine is cleared afterwards.
    void AddCosTimerLines(CIFHelperBubbleWindow* pBubble, LWString& strLine, wchar_t* szLine,
                          const wchar_t* pszHeadingKey, int nSeconds)
    {
        swprintf_s(szLine, 127, L"%s", Text(pszHeadingKey));
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, kCosHeadingColor, 0, 2);
        szLine[0] = 0;   // no time left: no line (the original shows the heading again)
        FormatCosTimeLeft(szLine, nSeconds);
        strLine = szLine;
        if ( !strLine.empty() )
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        memset(szLine, 0, 128 * sizeof(wchar_t));
    }
}

// 0x684740: the help of a COS item (3/2/1): the type line and the description, then by the pet the
// item summons: an ability pet (COS 1/2/3/4) with a rental period shows its state (not summoned yet,
// expired, or rented: the rental time left and the pet's running timers, the pet inventory and the
// skill cool-downs); a guard pet (COS 1/2/3/3) its name, level (red above the player's) and state; an
// item without a pet record its rental days before the first summon. Then the requirements and the
// price lines.
void CIFSlotWithHelp::AppendCosItemHelp(CIFHelperBubbleWindow* pBubble)
{
    const LWString strBlank(L" ");
    LWString strLine;
    wchar_t szLine[128];
    szLine[0] = 0;

    if ( AppendItemName(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    CSOItem* pItem = m_pItem;
    SItemRecord* pRecord = pItem->GetRefObjData();
    g_GlobalDataManager.GetItemGroupingText(&strLine, pRecord->wTypeBits, &pRecord->strCodeName);
    swprintf_s(szLine, 128, L"%s: %s", Text(L"UIIT_STT_ITEM_TYPE"), Text(strLine.c_str()));
    strLine = szLine;
    pBubble->AddTextLine(strLine, 0, kCosHeadingColor, 0, 1);
    pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    if ( AppendItemDescription(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);

    CCharacterData* pPetData = g_GlobalDataManager.FindCharacterDataOnDemand(pItem->GetCosRefObjId());
    if ( pPetData )
    {
        SCharacterRecord* pPet = pPetData->GetRecord();
        const STypeID petType(pPet->wTypeBits);
        if ( petType.IsTypeId_1_2_3_4() )
        {
            // an ability pet: its rental state (Param1 -1: the item is not rented)
            if ( pRecord->adwParamType[0] != (DWORD)-1 )
            {
                switch ( pItem->GetState() )
                {
                case 1:
                    swprintf_s(szLine, 127, L"%s", Text(L"UIIT_STT_COSNEWUI_ITEM_BEFORESUM"));
                    break;
                case 4:
                    swprintf_s(szLine, 127, L"%s", Text(L"UIIT_STT_COSNEWUI_ITEM_EXPIRERENT"));
                    break;
                case 2:
                case 3:
                {
                    swprintf_s(szLine, 127, L"%s", Text(L"UIIT_STT_COSNEWUI_RENTTIME"));
                    strLine = szLine;
                    pBubble->AddTextLine(strLine, 0, kCosHeadingColor, 0, 2);
                    const __int64 n64Remain = pItem->GetRemainTime();
                    const int nDays = (int)(n64Remain / 86400000);
                    const DWORD dwRest = (DWORD)(n64Remain % 86400000);
                    swprintf_s(szLine, 127, L"%d%s %d%s %d%s", nDays, Text(L"PARAM_DAY"), dwRest / 3600000,
                               Text(L"PARAM_HOUR"), dwRest % 3600000 / 60000, Text(L"PARAM_MINUTE"));
                    // The rental time line is shown here, once (the original leaves it in szLine: shown a
                    // second time when no timer line follows, dropped when only the skill cool-down does).
                    strLine = szLine;
                    pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
                    szLine[0] = 0;
                    CSOItem::TimedEffectVec* pEffects = pItem->GetTimedEffects();
                    if ( pEffects->empty() )
                    {
                        // the summoned pet's own timers
                        SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(pItem->GetCosUniqueId());
                        if ( !pCos )
                            break;
                        if ( !pCos->m_mapCooldown.empty() )
                        {
                            strLine = szLine;
                            if ( !strLine.empty() )
                                pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
                            for ( LMap<BYTE, SCosCooldown*>::Type::iterator it = pCos->m_mapCooldown.begin();
                                  it != pCos->m_mapCooldown.end(); ++it )
                            {
                                if ( it->second->byField4 == kCosInventoryEntrySlot )
                                    AddCosTimerLines(pBubble, strLine, szLine, L"UIIT_STT_COS_INVENTORY",
                                                     it->second->nRemaining);
                            }
                        }
                        if ( !pCos->m_mapSkillCooldown.empty() )
                            AddCosTimerLines(pBubble, strLine, szLine, L"UIIT_PAG_SKILL", pCos->GetCooldown(0, 0));
                    }
                    else
                    {
                        // the item's own timed effects (the pet is not summoned)
                        strLine = szLine;
                        if ( !strLine.empty() )
                            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
                        for ( CSOItem::TimedEffectVec::iterator it = pEffects->begin(); it != pEffects->end(); ++it )
                        {
                            const CSOItem::STimedEffect* pEffect = *it;
                            if ( pEffect->byKind == kTimedEffectSkill )
                                AddCosTimerLines(pBubble, strLine, szLine, L"UIIT_PAG_SKILL",
                                                 (int)(pEffect->dwRemainMs / 1000));
                            else if ( pEffect->byKind == kTimedEffectCosEntry && pEffect->dwValue == 1 )
                                AddCosTimerLines(pBubble, strLine, szLine, L"UIIT_STT_COS_INVENTORY",
                                                 (int)(pEffect->dwRemainMs / 1000));
                        }
                    }
                    break;
                }
                default:
                    memset(szLine, 0, sizeof(szLine));
                    break;
                }
                strLine = szLine;
                if ( !strLine.empty() )
                    pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
            }
        }
        else if ( petType.IsTypeId_1_2_3_3() )
        {
            // a guard pet: "<info>", "<name> : <the item's pet name or the default title>",
            // "<level> : <n>" and "<state> : <dead / normal>"
            swprintf_s(szLine, 127, L"%s", Text(L"UIIT_STT_COSNEWUI_TOOLTIP_PETINFO"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kCosHeadingColor, 0, 2);
            const LWString strName = pItem->GetName();
            const wchar_t* pszName = strName.empty() ? Text(L"UIIT_STT_COSNEWUI_TITLE") : strName.c_str();
            swprintf_s(szLine, 127, L"%s : %s", Text(L"UIIT_STT_COSNEWUI_TOOLTIP_PETNAME"), pszName);
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
            swprintf_s(szLine, 127, L"%s : %d", Text(L"UIIT_STT_COSNEWUI_TOOLTIP_PETLEVEL"), pPet->dwExt1C0);
            strLine = szLine;
            const bool bAboveLevel = g_pLocalPlayer && (int)g_pLocalPlayer->m_byLevel < (int)pPet->dwExt1C0;
            pBubble->AddTextLine(strLine, 0, bAboveLevel ? kColorUnmet : kColorWhite, 0, 1);
            if ( pItem->GetState() == 4 )
            {
                swprintf_s(szLine, 127, L"%s : %s", Text(L"UIIT_STT_COSNEWUI_TOOLTIP_PETSTATE"),
                           Text(L"UIIT_STT_COSNEWUI_TOOLTIP_PETSTATE_DEAD"));
                strLine = szLine;
                pBubble->AddTextLine(strLine, 0, kColorUnmet, 0, 1);
            }
            else
            {
                swprintf_s(szLine, 127, L"%s : %s", Text(L"UIIT_STT_COSNEWUI_TOOLTIP_PETSTATE"),
                           Text(L"UIIT_STT_COSNEWUI_TOOLTIP_PETSTATE_NORMAL"));
                strLine = szLine;
                pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
            }
        }
    }
    else if ( STypeID(pRecord->wTypeBits).IsTypeId_3_2_1() && pRecord->adwParamType[0] != (DWORD)-1 )
    {
        // no pet record: before the first summon the rental days (Param1 is the period in minutes)
        if ( pItem->GetState() == 1 )
        {
            swprintf_s(szLine, 127, L"%s", Text(L"UIIT_STT_COSNEWUI_ITEM_BEFORESUM"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 2);
            swprintf_s(szLine, 127, L"%s", Text(L"UIIT_STT_COSNEWUI_RENTTIME"));
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kCosHeadingColor, 0, 2);
            swprintf_s(szLine, 127, L"%d%s", pRecord->adwParamType[0] / 60 / 24, Text(L"PARAM_DAY"));
            // (The original prints the buffer for every state, the type line again for the others.)
            strLine = szLine;
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        }
    }

    AppendItemRequirements(pBubble);
    AppendItemPriceInfo(pBubble);
}

// 0x686DB0 (vslot 48): fill the helper bubble for the slot (the tooltip text, the skill / mastery /
// action / item help) and place it next to the slot; the second bubble (set and socket lines) goes
// to its right.
void CIFSlotWithHelp::ShowTooltip()
{
    CIFHelperBubbleWindow* pBubble = g_pCGInterface->m_pHelperBubble;   // 0x798DB0
    CIFHelperBubbleWindow* pBubble2 = GetSecondBubble();
    pBubble->SetVisible(1);
    pBubble->m_pTextBox->SetExtentAlias(200, 1);
    // a package slot under the cursor places the bubble at its own rectangle
    RECT rcSlot;
    if ( IsHoverPackageSlot() )
        CGWnd::s_pHoverWindow->GetRect(&rcSlot);
    else
        GetRect(&rcSlot);
    m_bTooltipShown = 0;
    pBubble->m_pTargetWnd = this;
    pBubble->ResetBubble();
    pBubble2->ResetBubble();

    const DWORD dwKind = GetSlotKind();
    if ( dwKind != SLOT_KIND_QUICKBAR )
    {
        if ( m_wstrTooltip.empty() || dwKind == 168 )
        {
            if ( dwKind == SLOT_KIND_SKILL_2 || dwKind == SLOT_KIND_SKILL )
            {
                AppendSkillDetails(pBubble);
            }
            else if ( dwKind == SLOT_KIND_HOVER_TEXTURE )
            {
                if ( GetHelpTargetId() )
                    AppendMasteryHelp(pBubble);
            }
            else if ( dwKind == SLOT_KIND_HOVER_TEXTURE_2 )
            {
                AppendHelpText(pBubble);
            }
            else if ( dwKind == SLOT_KIND_ACTION )
            {
                AppendFortressPortalCooldown(pBubble);
            }
            else if ( IsItemHelpKind(dwKind) || IsHoverPackageSlot() )
            {
                if ( dwKind != 168 || m_pItem )
                    AppendItemHelp(pBubble);
                else if ( m_wstrTooltip.empty() )
                    pBubble->SetVisible(0);
                else
                    pBubble->SetTipText(m_wstrTooltip, 0, 0xFFFFFFFF, 1);
            }
        }
        else
        {
            pBubble->SetTipText(m_wstrTooltip, 0, 0xFFFFFFFF, 1);
        }
        pBubble->ResizeToText();
        pBubble->PositionNear(&rcSlot, 0);
        pBubble->SetVisible(1);
    }
    else
    {
        const DWORD dwSubKind = GetSubKind();
        if ( !m_wstrTooltip.empty() )
        {
            pBubble->SetTipText(m_wstrTooltip, 0, 0xFFFFFFFF, 1);
        }
        else if ( dwSubKind == SLOT_KIND_SKILL_2 || dwSubKind == SLOT_KIND_SKILL )
        {
            if ( GetHelpTargetId() )
                AppendSkillDetails(pBubble);
        }
        else if ( dwSubKind == SLOT_KIND_ACTION )
        {
            AppendFortressPortalCooldown(pBubble);
        }
        else if ( dwSubKind == SLOT_KIND_REUSE_ITEM || dwSubKind == SLOT_KIND_REUSE_ITEM_2 || dwSubKind == 15
                  || dwSubKind == 19 || dwSubKind == 145 || dwSubKind == SLOT_KIND_RENT_ITEM )
        {
            AppendItemHelp(pBubble);
        }
        pBubble->ResizeToText();
        pBubble->PositionNear(&rcSlot, 0);
    }

    pBubble->RequestTailReorder();
    if ( !pBubble->m_nTextWidth )
        pBubble->SetVisible(0);
    pBubble2->ResizeToText();
    if ( !pBubble2->m_nTextWidth )
    {
        pBubble2->SetVisible(0);
        return;
    }
    // the second bubble: right of the first one (the slot's width and 16 pixels further), not
    // further left or up than the slot
    RECT rcSecond;
    pBubble->GetRect(&rcSecond);
    rcSecond.right += rcSlot.right + 16;
    if ( rcSecond.left >= rcSlot.left )
        rcSecond.left = rcSlot.left;
    if ( rcSecond.top >= rcSlot.top )
        rcSecond.top = rcSlot.top;
    pBubble2->PositionNear(&rcSecond, 0);
    pBubble2->SetVisible(1);
    pBubble2->RequestTailReorder();
}

// 0x686C50: the item help of m_pItem: equipment, expendables and COS items each with their
// builders, then the alchemy yield and the rental terms.
void CIFSlotWithHelp::AppendItemHelp(CIFHelperBubbleWindow* pBubble)
{
    if ( !m_pItem || (m_pItem->GetObjectFlags() & 1) == 0 || !m_pItem->GetRefObjData() )
        return;
    STypeID type(m_pItem->GetRefObjData()->wTypeBits);
    // the related-item tooltip shows the set bonus of the equipped pieces
    const bool bRelated = GetSlotKind() == SLOT_KIND_REUSE_ITEM_2
                          || (GetSlotKind() == SLOT_KIND_QUICKBAR && GetSubKind() == SLOT_KIND_REUSE_ITEM_2);
    m_pItem->UpdateSetBonus(bRelated);
    if ( !type.Bionic() && type.GetTID1() == 3 && type.GetTID2() == 1 )   // equipment
    {
        AppendEquipmentHelp(pBubble);
        AppendAlchemyRondoYield(pBubble);
        AppendRentalInfo(pBubble);
        return;
    }
    if ( type.IsExpendable() )
    {
        AppendMiscItemHelp(pBubble);
        AppendAlchemyRondoYield(pBubble);
        AppendRentalInfo(pBubble);
        return;
    }
    if ( type.IsCosItem() )
    {
        if ( type.IsTypeId_3_2_1() )
        {
            AppendCosItemHelp(pBubble);
            AppendRentalInfo(pBubble);
            return;
        }
        if ( type.IsTypeId_3_2_2() )
        {
            AppendSpecialConsumableHelp(pBubble);
            AppendRentalInfo(pBubble);
            return;
        }
        if ( type.IsTypeId_3_2_3_1() )
            AppendMiscItemHelp(pBubble);
    }
    AppendRentalInfo(pBubble);
}

// 0x685F20: the equipment help by TypeID3 (armor, shield, accessory, weapon, job suit, avatar,
// time-limited); the second bubble gets the set lines of a high-rarity item and the sockets.
void CIFSlotWithHelp::AppendEquipmentHelp(CIFHelperBubbleWindow* pBubble)
{
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    const WORD wTypeBits = pRecord->wTypeBits;
    if ( pRecord->dwSetId )
        m_pItem->ApplyAllStatRolls(wTypeBits);
    if ( GetSlotKind() == 188 )
        m_pItem->ApplyAllStatRolls(wTypeBits);
    STypeID type(wTypeBits);
    switch ( type.GetTID3() )
    {
    case 1: case 2: case 3: case 9: case 10: case 11:
        AppendArmorHelp(pBubble);
        break;
    case 4:
        if ( type.GetTID4() == 1 || type.GetTID4() == 2 )
            AppendShieldHelp(pBubble);
        break;
    case 5: case 12:
        AppendAccessoryHelp(pBubble);
        break;
    case 6:
        AppendWeaponHelp(pBubble);
        break;
    case 7:
        AppendJobSuitHelp(pBubble);
        break;
    case 13:
        AppendAvatarItemHelp(pBubble);
        break;
    case 14:
        AppendSpecialEquipmentHelp(pBubble);
        break;
    default:
        break;
    }
    CIFHelperBubbleWindow* pBubble2 = GetSecondBubble();
    pBubble2->ResetBubble();
    pBubble2->m_pTextBox->SetExtentAlias(200, 1);
    if ( CSOItem::IsHighRarity(pRecord) )
        AppendEquipmentSetHelp(pBubble2);
    if ( GetSlotObject()->HasMagicOptions() )
        AppendSocketHelp(pBubble2);
}

// --- the equipment builders (armor, shield, accessory, weapon, job suit) --------------------------

namespace
{
    // The colour of the type / position lines of the equipment help.
    const DWORD kItemTypeLineColor = 0xFFEFDAA4;
    // The blank separator line.
    const wchar_t kBlankLine[] = L" ";
    // UIIT_STT_ARMOR_POSITION_* by armor TypeID4 (1 .. 6).
    const wchar_t* const kArmorPositionKeys[] =
    {
        L"UIIT_STT_ARMOR_POSITION_HEAD", L"UIIT_STT_ARMOR_POSITION_SHOULDER", L"UIIT_STT_ARMOR_POSITION_BREAST",
        L"UIIT_STT_ARMOR_POSITION_LEG",  L"UIIT_STT_ARMOR_POSITION_HAND",     L"UIIT_STT_ARMOR_POSITION_FOOT",
    };
}

// Part of the equipment builders: "<UIIT_STT_ITEM_TYPE>: <type name>" of m_pItem into szLine (256)
// and as a line of the bubble.
void CIFSlotWithHelp::AppendItemTypeLine(CIFHelperBubbleWindow* pBubble, wchar_t* szLine)
{
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    LWString strTypeKey;
    g_GlobalDataManager.GetItemGroupingText(&strTypeKey, pRecord->wTypeBits, &pRecord->strCodeName);
    swprintf_s(szLine, 256, L"%s: %s", Text(L"UIIT_STT_ITEM_TYPE"),
               Text(strTypeKey.c_str()));
    pBubble->AddTextLine(LWString(szLine), 0, kItemTypeLineColor, 0, 1);
}

// The common body of the shield / accessory / weapon builders (0x683040 / 0x682BA0 / 0x682DF0) and
// the armor builder 0x6827C0 (bArmor: the position line after the type line).
void CIFSlotWithHelp::AppendGearHelp(CIFHelperBubbleWindow* pBubble, bool bArmor)
{
    const LWString strBlank(kBlankLine);
    if ( AppendItemName(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    AppendItemRarity(pBubble);
    wchar_t szLine[256];
    AppendItemTypeLine(pBubble, szLine);
    if ( bArmor )
    {
        // "<UIIT_STT_ARMOR_POSITION>: <part>"; another TypeID4 adds the type line once more
        const BYTE byTid4 = STypeID(m_pItem->GetRefObjData()->wTypeBits).GetTID4();
        if ( byTid4 >= 1 && byTid4 <= 6 )
            swprintf_s(szLine, 256, L"%s: %s", Text(L"UIIT_STT_ARMOR_POSITION"),
                       Text(kArmorPositionKeys[byTid4 - 1]));
        pBubble->AddTextLine(LWString(szLine), 0, kItemTypeLineColor, 0, 1);
    }
    AppendEquipmentClass(pBubble);
    pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    if ( AppendItemDescription(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    AppendEquipmentStats(pBubble);
    AppendItemRequirements(pBubble);
    AppendMagicOptionCapacity(pBubble);
    AppendMagicOptions(pBubble);
    AppendSocketReinforcementStatus(pBubble);
    AppendItemPriceInfo(pBubble);
}

// 0x6827C0: an armor piece (TypeID3 1 .. 3, 9 .. 11).
void CIFSlotWithHelp::AppendArmorHelp(CIFHelperBubbleWindow* pBubble)
{
    AppendGearHelp(pBubble, true);
}

// 0x682BA0 (index AppendWeaponHelp): an accessory (TypeID3 5 / 12).
void CIFSlotWithHelp::AppendAccessoryHelp(CIFHelperBubbleWindow* pBubble)
{
    AppendGearHelp(pBubble, false);
}

// 0x682DF0 (index AppendAccessoryHelp): a weapon (TypeID3 6).
void CIFSlotWithHelp::AppendWeaponHelp(CIFHelperBubbleWindow* pBubble)
{
    AppendGearHelp(pBubble, false);
}

// 0x683040: a shield (TypeID3 4, TypeID4 1 / 2).
void CIFSlotWithHelp::AppendShieldHelp(CIFHelperBubbleWindow* pBubble)
{
    AppendGearHelp(pBubble, false);
}

// 0x6821F0 (index BuildEquipmentTooltip): a job suit (TypeID3 7): no rarity, class, stats or sockets.
void CIFSlotWithHelp::AppendJobSuitHelp(CIFHelperBubbleWindow* pBubble)
{
    const LWString strBlank(kBlankLine);
    if ( AppendItemName(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    wchar_t szLine[256];
    AppendItemTypeLine(pBubble, szLine);
    if ( AppendItemDescription(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    AppendMagicOptionCapacity(pBubble);
    AppendItemRequirements(pBubble);
    AppendMagicOptions(pBubble);
    AppendItemPriceInfo(pBubble);
}

// --- the stat lines (AppendEquipmentStats) ----------------------------------------------------------
namespace
{
    // Where a rolled value lies in its record range [fLow, fHigh] (1.0 for an empty range); the
    // ranged stats show the mean of their two ratios.
    double RangeRatio(double fValue, double fLow, double fHigh)
    {
        if ( fHigh - fLow == 0.0 )
            return 1.0;
        return (fValue - fLow) / (fHigh - fLow);
    }
    // The same as a percentage of a single stat (100 for an empty range).
    int RangePercent(double fValue, double fLow, double fHigh)
    {
        if ( fHigh - fLow == 0.0 )
            return 100;
        return (int)((fValue - fLow) / (fHigh - fLow) * 100.0);
    }
    // The mean of two ratios as a percentage.
    int MeanPercent(double fRatio1, double fRatio2)
    {
        return (int)((fRatio2 + fRatio1) * 0.5 * 100.0);
    }
}

// 0x66C5B0: the stat lines of a piece of equipment, each with the quality of its roll (the place of
// the value in the record's range, the reinforcement bonus taken off first): attack, defence,
// absorption, durability, range, hit / parry / critical / block rates and the reinforcement
// specialisations. Nothing for a gacha preview slot (sub kind 140).
void CIFSlotWithHelp::AppendEquipmentStats(CIFHelperBubbleWindow* pBubble)
{
    if ( GetSubKind() == 140 )
        return;
    CSOItem* pItem = m_pItem;
    SItemRecord* pRecord = pItem->GetRefObjData();
    const CSOItem::SStats& stats = *pItem->GetStats();
    // the reinforcement and set bonus levels the plus bonus of the record was added for
    const int nPlus = pItem->GetOptLevel() + pItem->GetSetBonusLevel();
    wchar_t szLine[258];

    if ( stats.nPhyAtkMax )
    {
        int nMin = stats.nPhyAtkMin;
        int nMax = stats.nPhyAtkMax;
        if ( nPlus )
        {
            nMin -= (int)(__int64)(pRecord->fExt268 * (double)nPlus);
            nMax -= (int)(__int64)(pRecord->fExt268 * (double)nPlus);
        }
        const double fRatioMin = RangeRatio((float)nMin, (int)pRecord->adwExt258[0], (int)pRecord->adwExt258[1]);
        const double fRatioMax = RangeRatio((float)nMax, (int)pRecord->adwExt258[2], (int)pRecord->adwExt258[3]);
        // the fortress weapons (TypeID3 6, TypeID4 16) name it the attack power of the structure
        const STypeID type(pRecord->wTypeBits);
        const bool bFortWeapon = !type.Bionic() && type.GetTID1() == 3 && type.GetTID2() == 1 && type.GetTID3() == 6
                                 && type.GetTID4() == 16;
        swprintf_s(szLine, 256, L"%s %d ~ %d (+%d%%)",
                   Text(bFortWeapon ? L"UIIT_STT_ITEM_FORMAT_FORT_ATTACKP" : L"PARAM_PA"),
                   stats.nPhyAtkMin, stats.nPhyAtkMax, MeanPercent(fRatioMin, fRatioMax));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }
    if ( stats.nMagAtkMax )
    {
        int nMin = stats.nMagAtkMin;
        int nMax = stats.nMagAtkMax;
        if ( nPlus )
        {
            nMin -= (int)(__int64)(pRecord->fExt27C * (double)nPlus);
            nMax -= (int)(__int64)(pRecord->fExt27C * (double)nPlus);
        }
        const double fRatioMin = RangeRatio((float)nMin, (int)pRecord->adwExt26C[0], (int)pRecord->adwExt26C[1]);
        const double fRatioMax = RangeRatio((float)nMax, (int)pRecord->adwExt26C[2], (int)pRecord->adwExt26C[3]);
        swprintf_s(szLine, 256, L"%s %d ~ %d (+%d%%)", Text(L"PARAM_MA"), stats.nMagAtkMin, stats.nMagAtkMax,
                   MeanPercent(fRatioMin, fRatioMax));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }

    // the defence / absorption floats: "<name> <value> (+<quality>%)"
    struct SFloatStat
    {
        const wchar_t* pszKey;
        float          fValue;
        float          fLow, fHigh, fPerPlus;
    };
    const SFloatStat aFloatStats[] =
    {
        { L"PARAM_PD", stats.fPhyDef,    pRecord->fExt1E0,     pRecord->fExt1E4,     pRecord->fExt1E8 },
        { L"PARAM_MD", stats.fMagDef,    pRecord->afExt20C[0], pRecord->afExt20C[1], pRecord->afExt20C[2] },
        { L"PARAM_PR", stats.fPhyAbsorb, pRecord->fExt1F8,     pRecord->fExt1FC,     pRecord->fExt200 },
        { L"PARAM_MR", stats.fMagAbsorb, pRecord->afExt20C[3], pRecord->afExt20C[4], pRecord->afExt20C[5] },
    };
    for ( int i = 0; i < _countof(aFloatStats); ++i )
    {
        const SFloatStat& stat = aFloatStats[i];
        // (the original tests the physical defence with "> 0", the others with "!= 0")
        if ( i == 0 ? !(stat.fValue > 0.0f) : stat.fValue == 0.0f )
            continue;
        float fBase = stat.fValue;
        if ( nPlus )
            fBase = (float)(fBase - stat.fPerPlus * (double)nPlus);
        swprintf_s(szLine, 256, L"%s %.1f (+%d%%)", Text(stat.pszKey), (double)stat.fValue,
                   RangePercent(fBase, stat.fLow, stat.fHigh));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }

    if ( stats.nDurability )
    {
        const int nQuality = (int)((double)stats.byRollDurability / 0.3100000023841858);
        // the shop / preview slots show the full durability
        const bool bShowMax = (GetSlotKind() == 15 && GetSubKind() != 190) || GetSlotKind() == 188;
        swprintf_s(szLine, 256, L"%s %d/%d (+%d%%)", Text(L"PARAM_DUR"),
                   bShowMax ? stats.nDurability : (int)pItem->GetDurability(), stats.nDurability, nQuality);
        const bool bWhite = pItem->GetDurability() || GetSlotKind() == 15 || GetSlotKind() == 188;
        pBubble->AddTextLine(LWString(szLine), 0, bWhite ? kColorWhite : kColorUnmet, 0, 1);
    }
    if ( pRecord->adwExt234[8] )   // +0x254 the attack range in decimetres
    {
        swprintf_s(szLine, 256, L"%s %.1f m", Text(L"PARAM_RANGE"), (double)(int)pRecord->adwExt234[8] / 10.0);
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }

    // the rates: "<name> <total> (+<quality>%)"
    struct SIntStat
    {
        const wchar_t* pszKey;
        int            nRolled;    // the rolled value the quality is taken of
        int            nShown;     // the value shown (with the options)
        DWORD          dwLow, dwHigh;
    };
    const SIntStat aIntStats[] =
    {
        { L"PARAM_HR",       stats.nHitRate,   stats.nHitRateTotal, pRecord->dwExt2A0, pRecord->dwExt2A4 },
        { L"PARAM_ER",       stats.nParry,     stats.nParryTotal,   pRecord->dwExt1EC, pRecord->dwExt1F0 },
        { L"PARAM_CRITICAL", stats.nCritical,  stats.nCritical,     pRecord->dwExt2AC, pRecord->dwExt2B0 },
        { L"PARAM_BLOCKING", stats.nBlockRate, stats.nBlockRate,    pRecord->dwExt204, pRecord->dwExt208 },
    };
    for ( int i = 0; i < _countof(aIntStats); ++i )
    {
        const SIntStat& stat = aIntStats[i];
        if ( !stat.nRolled )
            continue;
        swprintf_s(szLine, 256, L"%s %d (+%d%%)", Text(stat.pszKey), stat.nShown,
                   RangePercent((float)stat.nRolled, (int)stat.dwLow, (int)stat.dwHigh));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }

    // the reinforcement specialisations: a weapon's range, else a shield / armor's single value
    if ( stats.fPhyReinforceMin != 0.0f || stats.fPhyReinforceMax != 0.0f )
    {
        const double fRatioMin = RangeRatio(stats.fPhyReinforceMin, pRecord->afExt280[0], pRecord->afExt280[1]);
        const double fRatioMax = RangeRatio(stats.fPhyReinforceMax, pRecord->afExt280[2], pRecord->afExt280[3]);
        swprintf_s(szLine, 256, L"%s %.1f %% ~ %.1f %% (+%d%%)", Text(L"PARAM_PHYSICAL_SPECIALIZE"),
                   stats.fPhyReinforceMin * 100.0, stats.fPhyReinforceMax * 100.0, MeanPercent(fRatioMin, fRatioMax));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }
    else if ( stats.fPhyReinforce != 0.0f )
    {
        swprintf_s(szLine, 256, L"%s %.1f %% (+%d%%)", Text(L"PARAM_PHYSICAL_SPECIALIZE"), stats.fPhyReinforce * 100.0,
                   RangePercent(stats.fPhyReinforce, pRecord->afExt224[0], pRecord->afExt224[1]));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }
    if ( stats.fMagReinforceMin != 0.0f || stats.fMagReinforceMax != 0.0f )
    {
        const double fRatioMin = RangeRatio(stats.fMagReinforceMin, pRecord->afExt280[4], pRecord->afExt280[5]);
        const double fRatioMax = RangeRatio(stats.fMagReinforceMax, pRecord->afExt280[6], pRecord->afExt280[7]);
        swprintf_s(szLine, 256, L"%s %.1f %% ~ %.1f %% (+%d%%)", Text(L"PARAM_MAGICAL_SPECIALIZE"),
                   stats.fMagReinforceMin * 100.0, stats.fMagReinforceMax * 100.0, MeanPercent(fRatioMin, fRatioMax));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }
    else if ( stats.fMagReinforce != 0.0f )
    {
        swprintf_s(szLine, 256, L"%s %.1f %% (+%d%%)", Text(L"PARAM_MAGICAL_SPECIALIZE"), stats.fMagReinforce * 100.0,
                   RangePercent(stats.fMagReinforce, pRecord->afExt224[2], pRecord->afExt224[3]));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }
}

// --- the item name and the avatar / special consumable builders -----------------------------------
namespace
{
    // The name colours of AppendItemName.
    const DWORD kColorMagicItemName = 0xFF00EEFF;   // an item with magic parameters

    // The text of a key built with a format (the "%s_0" / "%s_%d" grade names of AppendItemName).
    const wchar_t* GradeText(wchar_t* szKey, const wchar_t* pszFormat, const wchar_t* pszBase, int nGrade)
    {
        swprintf_s(szKey, 128, pszFormat, pszBase, nGrade);
        return Text(szKey);
    }

    // The +0x04 block of a free-gacha expression object (CGachaFreeParam, 0x14 bytes, unported):
    // its parsed terms.
    struct SGachaFreeParamTerm
    {
        BYTE  byKind;       // +0x00 1: a reinforcement / option term
        BYTE  byCode;       // +0x01 'O' (the reinforcement level) / 'M' (a magic option)
        BYTE  abyPad02[2];  // +0x02
        DWORD dwOptionId;   // +0x04 the magic option id ('M')
        DWORD dwValue;      // +0x08 the level / value
    };
    struct SGachaFreeParamView
    {
        DWORD                                     dwVftable;   // +0x00
        LVector<SGachaFreeParamTerm*>::Type       vecTerms;    // +0x04
    };
    C_ASSERT(sizeof(SGachaFreeParamView) == 0x14);
    C_ASSERT(offsetof(SGachaFreeParamTerm, dwValue) == 0x08);
}

// 0x679E40: the reinforcement level the free gacha shows for the item of a preview slot (kind 140):
// the 'O' term of the gacha item set that gives m_pItem; 0 when there is none.
int CIFSlotWithHelp::GetPreviewReinforcementLevel()
{
    if ( !m_pItem )
        return 0;
    LMultiMap<BYTE, CGhachaItemSetData*>::Type& sets = g_GlobalDataManager.m_mapGhachaItemSet;   // 0x8CB950
    for ( LMultiMap<BYTE, CGhachaItemSetData*>::Type::iterator it = sets.begin(); it != sets.end(); ++it )
    {
        CGhachaItemSetData* pSet = it->second;
        if ( m_pItem->GetRefItemId() != pSet->m_token08 )   // 0x7422B0
            continue;
        const SGachaFreeParamView* pParam = reinterpret_cast<const SGachaFreeParamView*>(pSet->m_pFreeParam);   // 0x742300
        for ( size_t i = 0; i < pParam->vecTerms.size(); ++i )
        {
            const SGachaFreeParamTerm* pTerm = pParam->vecTerms[i];
            if ( pTerm->byKind == 1 && pTerm->byCode == 'O' )
                return (int)pTerm->dwValue;   // (the original also looks up the option name 0x926C50 and drops it)
        }
    }
    return 0;
}

// 0x67A480: the effect lines of the skill an item casts (the first entry of its special-item
// references, SItemRecord +0x548). The original dereferences begin() through the checked iterator
// (FUN_00572180 on empty): an empty list throws std::out_of_range; at(0) reproduces that.
void CIFSlotWithHelp::AppendItemSkillHelp(CIFHelperBubbleWindow* pBubble)
{
    const SItemRecord* pRecord   = g_GlobalDataManager.GetItemData(m_pItem->GetRefItemId());
    const DWORD        dwSkillId = pRecord->pSpecialItemRefs->at(0).dwLinkedId;
    CSkillData*        pSkill    = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);

    SSkillTooltipInfo info;
    pSkill->BuildSkillTooltip(2, &info, 0);
    pBubble->AddTextLine(info.strEffect, 0, kColorRequirement, 0, 1);
}

namespace
{
    // The colour of a requirement row of a skill tooltip: white for the informational rows, the
    // requirement colour when the local player meets it, red otherwise. A row of an unknown kind
    // keeps dwPrevious (the original's colour variable is not reset per row).
    DWORD RequirementRowColor(const SSkillTooltipRow& row, const SSkillRecord* pSkill,
                              SPlayerSkillLists* pSkillTree, DWORD dwPrevious)
    {
        switch (row.dwKind)
        {
        case 0:
        case 6:
            return kColorWhite;
        case SSkillTooltipRow::KIND_MASTERY:
        {
            const SSkillListEntry* pProgress = pSkillTree->FindMastery(pSkill->adwReqCommonMastery[0]);
            return (pProgress->byLevel < row.dwValue) ? kColorUnmet : kColorRequirement;
        }
        case SSkillTooltipRow::KIND_STR:
            return (g_pLocalPlayer->m_wStrength < row.dwValue) ? kColorUnmet : kColorRequirement;
        case SSkillTooltipRow::KIND_INT:
            return (g_pLocalPlayer->m_wIntellect < row.dwValue) ? kColorUnmet : kColorRequirement;
        case SSkillTooltipRow::KIND_SP:
            return (g_pLocalPlayer->m_dwSkillPoints < row.dwValue) ? kColorUnmet : kColorRequirement;
        case SSkillTooltipRow::KIND_PREVIOUS:
            return pSkillTree->IsSkillOrHigherKnown(row.dwValue) ? kColorRequirement : kColorUnmet;
        }
        return dwPrevious;
    }
}

// 0x67A970: the help of the skill GetHelpTargetId: name and level, active / passive, consumption,
// required items (red when none is equipped, or not all of the essential ones), description and
// effect lines; then the learn conditions (an unlearned first level) or the next level's
// conditions, each row coloured by whether the local player meets it.
void CIFSlotWithHelp::AppendSkillDetails(CIFHelperBubbleWindow* pBubble)
{
    if (!g_pLocalPlayer)
        return;
    const DWORD    dwSkillId = GetHelpTargetId();
    const LWString strBlank(L" ");
    if (!dwSkillId)
        return;

    wchar_t           szLine[128];
    LWString          strLine;
    SSkillTooltipInfo info;
    CSkillData*       pSkill = g_GlobalDataManager.FindSkillDataOnDemand(dwSkillId);
    pSkill->BuildSkillTooltip(7, &info, 0);
    pBubble->ResetBubble();

    const SSkillRecord* pRecord = pSkill->GetRecord();
    LWString strName(*g_TextStringManager.GetText(pRecord->strUISkillName));
    if (strName.empty())
        strName = pRecord->strBasicName;
    swprintf_s(szLine, 128, L"%s %s %d\n ", strName.c_str(), Text(L"UIIT_STT_LEVEL_LV"),
               pRecord->byBasicLevel);
    strLine.assign(szLine);
    pBubble->AddTextLine(strLine, 0, kColorWhite, 1, 3);

    swprintf_s(szLine, 128, L"%s",
               Text(pRecord->byBasicActivity ? L"PARAM_ACTIVE_SKILL" : L"PARAM_PASSIVE_SKILL"));
    strLine.assign(szLine);
    pBubble->AddTextLine(strLine, 0, kColorRequirement, 0, 1);

    if (!info.strRequirements.empty())
        pBubble->AddTextLine(info.strRequirements, 0, kColorRequirement, 0, 1);

    if (!info.strItemRequirements.empty())
    {
        // The required items: one equipped is enough, unless they are essential (all of them).
        bool bAnyEquipped = false;
        bool bMissing     = false;
        for (size_t i = 0; i < info.vecRequiredItems.size(); ++i)
        {
            const WORD wItem      = info.vecRequiredItems[i];
            CGWnd*     pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
            if (static_cast<CIFEquipment*>(pEquipment)->HasEquipmentType(HIBYTE(wItem), (BYTE)wItem))
            {
                if (info.bEssentialItem != 1)
                {
                    bAnyEquipped = true;
                    break;
                }
            }
            else if (info.bEssentialItem == 1)
            {
                bMissing = true;
                break;
            }
        }
        const bool bMet = !bMissing && (info.bEssentialItem == 1 || bAnyEquipped);
        pBubble->AddTextLine(info.strItemRequirements, 0, bMet ? kColorRequirement : kColorUnmet, 0, 1);
    }

    if (!pRecord->strUISkillToolTipDesc.empty())
        pBubble->AddTextLine(*g_TextStringManager.GetText(pRecord->strUISkillToolTipDesc), 0, kColorWhite, 0, 1);
    pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
    if (!info.strEffect.empty())
        pBubble->AddTextLine(info.strEffect, 0, kColorRequirement, 0, 1);

    // A quick-bar (kind 25) slot shows no conditions.
    if (GetSlotKind() == 25 || GetSubKind() == 25)
        return;

    SMasterySlotTable* pSlotTable  = g_GlobalDataManager.FindMasterySlotTable(pRecord->adwReqCommonMastery[0]);
    SPlayerSkillLists* pSkillTree = &g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists;
    DWORD dwColor = kColorWhite;   // the original's colour variable starts at -1

    if (pRecord->byBasicLevel != 1 || pSkillTree->IsSkillOrHigherKnown(dwSkillId))
    {
        // The last skill of its window line has no next level.
        if (pSlotTable->ContainsSkill(dwSkillId))
            return;

        CSkillData* pNext = g_GlobalDataManager.FindSkillInGroupByLevel(pRecord->dwGroupID,
                                                                          (BYTE)(pRecord->byBasicLevel + 1));
        SSkillTooltipInfo nextInfo;
        pNext->BuildSkillTooltip(7, &nextInfo, 0);
        swprintf_s(szLine, 128, L"\n%s", L" ");
        strLine.assign(szLine);
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        swprintf_s(szLine, 128, L"%s", Text(L"PARAM_CONDITION_OF_NEXT_LEVEL"));
        strLine.assign(szLine);
        pBubble->AddDiamondTextLine(strLine, 0, kColorWhite, 1, 1);
        for (LList<SSkillTooltipRow>::Type::iterator it = nextInfo.listRows.begin();
             it != nextInfo.listRows.end(); ++it)
        {
            dwColor = RequirementRowColor(*it, pNext->GetRecord(), pSkillTree, dwColor);
            pBubble->AddTextLine(it->strText, 0, dwColor, 0, 1);
        }
        return;
    }

    // An unlearned first level: the learn conditions, when its mastery is in the skill window.
    if (!pSkillTree->FindMastery(pRecord->adwReqCommonMastery[0]))
        return;
    swprintf_s(szLine, 128, L"%s", Text(L"PARAM_CONDITION_OF_LEARN"));
    strLine.assign(szLine);
    pBubble->AddDiamondTextLine(strLine, 0, kColorWhite, 1, 1);
    for (LList<SSkillTooltipRow>::Type::iterator it = info.listRows.begin(); it != info.listRows.end(); ++it)
    {
        dwColor = RequirementRowColor(*it, pRecord, pSkillTree, dwColor);
        pBubble->AddTextLine(it->strText, 0, dwColor, 0, 1);
    }
}

// 0x67A570: the name line of m_pItem with its reinforcement (+n), coloured by rarity / magic
// parameters; 1 when a line was added.
char CIFSlotWithHelp::AppendItemName(CIFHelperBubbleWindow* pBubble)
{
    if ( !m_pItem )
        return 0;
    wchar_t szName[128];
    memset(szName, 0, sizeof(szName));
    const int nPlus = (GetSubKind() == 140) ? GetPreviewReinforcementLevel() : m_pItem->GetOptLevel();
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    const STypeID type(pRecord->wTypeBits);
    const wchar_t* pszKey = pRecord->strNameStrID.c_str();
    wchar_t szKey[128];
    if ( !nPlus )
    {
        // the time-limited equipment keeps its names per grade: grade 0 is "<key>_0"
        if ( type.IsTypeId_3_1_14() )
            swprintf_s(szName, 128, L"%s", GradeText(szKey, L"%s_0", pszKey, 0));
        else
            swprintf_s(szName, 128, L"%s", Text(pRecord->strNameStrID));
    }
    else if ( type.IsTypeId_3_3_11_2() || type.IsTypeId_3_3_11_1() )
    {
        swprintf_s(szName, 128, L"%s", Text(pRecord->strNameStrID));
    }
    else if ( type.IsTypeId_3_1_14() )
    {
        // the highest grade name "<key>_<n>" (n <= the reinforcement) that has a text
        for ( int nGrade = nPlus; nGrade >= 0; --nGrade )
        {
            const LWString strGrade(GradeText(szKey, L"%s_%d", pszKey, nGrade));
            if ( !strGrade.empty() )
            {
                swprintf_s(szName, 128, L"%s (+%d)", strGrade.c_str(), nPlus);
                break;
            }
        }
    }
    else
    {
        swprintf_s(szName, 128, L"%s (+%d)", Text(pRecord->strNameStrID), nPlus);
    }

    DWORD dwColor = kColorWhite;
    if ( CSOItem::IsRarity2Or6(m_pItem->GetRefObjData()) )
        dwColor = m_pItem->HasRepairParam() ? kColorSealRepair : kColorSeal;
    else if ( m_pItem->GetMagicParamNum() )
        dwColor = kColorMagicItemName;
    pBubble->AddTextLine(LWString(szName), 0, dwColor, 1, 3);
    return 1;
}

// 0x682410: an avatar item (TypeID3 13): name, rarity, type, description, the attach line of an
// avatar attachment (TypeID4 2), the magic option capacity, stats, requirements, options and price.
void CIFSlotWithHelp::AppendAvatarItemHelp(CIFHelperBubbleWindow* pBubble)
{
    const LWString strBlank(kBlankLine);
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    if ( AppendItemName(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    AppendItemRarity(pBubble);
    wchar_t szLine[256];
    AppendItemTypeLine(pBubble, szLine);
    pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    if ( AppendItemDescription(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    const STypeID type(m_pItem->GetRefObjData()->wTypeBits);
    if ( type.IsTypeId_3_1_13() && type.GetTID4() == 2 )
    {
        // "<UIIT_STT_SILKMALL_ATTACH>: <wear / not wear>" (record +0x535)
        swprintf_s(szLine, 256, L"%s: %s", Text(L"UIIT_STT_SILKMALL_ATTACH"),
                   Text(pRecord->byExt535 ? L"UIIT_STT_AVATAR_WEAR" : L"UIIT_STT_AVATAR_NOT_WEAR"));
        pBubble->AddTextLine(LWString(szLine), 0, kItemTypeLineColor, 0, 1);
    }
    AppendMagicOptionCapacity(pBubble);
    AppendEquipmentStats(pBubble);
    AppendItemRequirements(pBubble);
    AppendMagicOptions(pBubble);
    AppendItemPriceInfo(pBubble);
}

// 0x685B80: a COS item TypeID3 2 (the special consumables): name, type, description, the monster
// it belongs to, requirements and price.
void CIFSlotWithHelp::AppendSpecialConsumableHelp(CIFHelperBubbleWindow* pBubble)
{
    const LWString strBlank(kBlankLine);
    if ( AppendItemName(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    wchar_t szLine[256];
    AppendItemTypeLine(pBubble, szLine);   // (a 128-character buffer in the original)
    pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    if ( AppendItemDescription(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    CCharacterData* pMonster = g_GlobalDataManager.FindCharacterDataOnDemand(m_pItem->GetCosRefObjId());
    if ( pMonster )
    {
        swprintf_s(szLine, 127, L"%s : %s", Text(L"UIIT_STT_MONSTER"),
                   Text(pMonster->GetRecord()->strNameStrID));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    }
    AppendItemRequirements(pBubble);
    AppendItemPriceInfo(pBubble);
}

// --- the set help (AppendEquipmentSetHelp and its parts) -------------------------------------------
// The equipped set pieces come from the local player's model (a CCObjCharacter).


namespace
{
    const DWORD kColorSetTierOther = 0xFF808080;   // the set bonus tiers around the active one
    const DWORD kColorSetBonus     = 0xFF00EEFF;   // the option lines of the active tier
    const DWORD kColorSetPiece     = 0xFF888888;   // a set piece that is not equipped

    // 0x679FC0 (stdcall): "<set name> (<equipped>/<pieces>)".
    void AppendSetSummary(CIFHelperBubbleWindow* pBubble, const SRefSetItemGroup* pSet, CCObjAnimation* pModel)
    {
        wchar_t szLine[64];
        swprintf_s(szLine, 64, L"%s (%d/%d)", Text(pSet->strSetName),
                   static_cast<CCObjCharacter*>(pModel)->GetEquippedSetCount(pSet->dwID), pSet->CountEquipSlots());
        pBubble->AddTextLine(LWString(szLine), 0, kColorSetName, 1, 3);
    }

    // 0x67A0F0 (stdcall): the names of the set's pieces for the item record pRecord (the armor kind
    // of its own country, degree and rarity group), the equipped ones highlighted; at most 10.
    void AppendSetEquipmentList(CIFHelperBubbleWindow* pBubble, const SRefSetItemGroup* pSet, CCObjAnimation* pModel,
                                const SItemRecord* pRecord)
    {
        const STypeID type(pRecord->wTypeBits);
        const DWORD dwGroup = pRecord->byCountry + 3 * (pRecord->byExt1D0 + 37 * (BYTE)pRecord->dwRarity);
        DWORD dwKey;
        if ( type.IsArmor() )
            dwKey = pSet->PackArmorSetKey(type.GetTID3(), pRecord->byCountry, (BYTE)pRecord->dwExt1C4,
                                          pRecord->byExt1D0, (BYTE)pRecord->dwRarity);
        else
            dwKey = (pSet->dwID << 16) | (9 * dwGroup + 5);
        const SSetItemList* pList = g_GlobalDataManager.GetOrCreateSetItemList(dwKey);
        const DWORD dwEquippedMask = static_cast<CCObjCharacter*>(pModel)->GetEquippedSetMask(pSet->dwID);
        int nNextRingSlot = 11;   // the two rings share slot 11: the second one counts as 12
        for ( int i = 0; i < SSetItemList::ITEM_COUNT && pList->adwItem[i]; ++i )
        {
            const SItemRecord* pPiece = g_GlobalDataManager.GetItemData(pList->adwItem[i]);
            int nSlot = GetEquipSlotFromTypeId(pPiece->wTypeBits);
            if ( nSlot == 11 )
                nSlot = nNextRingSlot++;
            const bool bEquipped = ((1u << nSlot) & dwEquippedMask) != 0;
            pBubble->AddTextLine(LWString(Text(pPiece->strNameStrID)), 0, bEquipped ? kColorWhite : kColorSetPiece,
                                 0, bEquipped ? 3 : 0);
        }
    }

    // 0x675B60 (cdecl): the bonus of the set for nPieces equipped pieces: "<set name>(<n>)" in
    // dwColor, then one line per magic option of its group (in the active tier's colour only when
    // dwColor is the set colour).
    void AppendSetBonusTier(CIFHelperBubbleWindow* pBubble, const SRefSetItemGroup* pSet, int nPieces, DWORD dwColor)
    {
        DWORD dwOptionColor = kColorSetBonus;
        int nStyle = 3;
        LList<SMagicOptGroupRecord*>::Type options;
        g_GlobalDataManager.CollectMagicOptGroups(pSet->adwBonusGroupId[nPieces - 1], &options);
        if ( !options.empty() )
            pBubble->AddTextLine(LWString(kBlankLine), 0, kColorWhite, 0, 1);
        if ( dwColor != kColorSetName )
        {
            dwOptionColor = kColorSetTierOther;
            nStyle = 1;
        }
        wchar_t szLine[256];
        swprintf_s(szLine, 256, L"%s(%d)", Text(pSet->strSetName), nPieces);
        pBubble->AddTextLine(LWString(szLine), 0, dwColor, 0, nStyle);
        for ( LList<SMagicOptGroupRecord*>::Type::iterator it = options.begin(); it != options.end(); ++it )
        {
            const SMagicOptGroupRecord* pGroup = *it;   // (0x97AF60 returns the node value itself)
            SMagicOptionRecord* pOption = g_GlobalDataManager.GetMagicOptionRecord(pGroup->dwValue24);
            if ( !pOption )
                continue;                       // an unknown magic option
            SMagicOptionRecord* pLevelled = g_GlobalDataManager.FindMagicOptionByNameAndLevel(
                pOption->strMOptName128, pGroup->dwValue28);
            const SMagicAttributeText* pText = FindAvatarAttributeDescription(pLevelled->strMOptName128);
            if ( pText->strAttrName.empty() )
                continue;
            swprintf_s(szLine, 256, L"%s : %d %s", Text(pText->strNameKey), pGroup->dwValue2C,
                       Text(pText->strUnitKey));
            pBubble->AddTextLine(LWString(szLine), 0, dwOptionColor, 0, nStyle);
        }
    }

    // The highest tier at or below nFrom that has a bonus group (0: none; tiers below 2 never count).
    int FindTierDown(const SRefSetItemGroup* pSet, int nFrom)
    {
        if ( nFrom < 2 )
            return 0;
        for ( int nTier = nFrom; nTier > 0; --nTier )
            if ( pSet->adwBonusGroupId[nTier - 1] )
                return nTier;
        return 0;
    }

    // 0x67A250 (stdcall): the active bonus tier of the equipped count in the set colour, with the
    // tiers below and above it in grey.
    void AppendSetBonusTiers(CIFHelperBubbleWindow* pBubble, const SRefSetItemGroup* pSet, CCObjAnimation* pModel)
    {
        const int nActive = FindTierDown(pSet, static_cast<CCObjCharacter*>(pModel)->GetEquippedSetCount(pSet->dwID));
        const int nBelow = (nActive - 1 > 0) ? FindTierDown(pSet, nActive - 1) : 0;
        int nAbove = 0;
        for ( int nTier = (nActive < 2 ? 1 : nActive) + 1; nTier < SRefSetItemGroup::BONUS_COUNT + 1; ++nTier )
        {
            if ( pSet->adwBonusGroupId[nTier - 1] )
            {
                nAbove = nTier;
                break;
            }
        }
        if ( nBelow )
            AppendSetBonusTier(pBubble, pSet, nBelow, kColorSetTierOther);
        if ( nActive )
            AppendSetBonusTier(pBubble, pSet, nActive, kColorSetName);
        if ( nAbove )
            AppendSetBonusTier(pBubble, pSet, nAbove, kColorSetTierOther);
    }
}

// 0x67A330: the set lines of m_pItem in the second bubble: the set name and count, its pieces and
// its bonus tiers (only for a set of two or more pieces).
void CIFSlotWithHelp::AppendEquipmentSetHelp(CIFHelperBubbleWindow* pBubble)
{
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    const SRefSetItemGroup* pSet = g_GlobalDataManager.FindSetItemGroup(pRecord->dwSetId);
    if ( pSet->CountEquipSlots() < 2 )
        return;
    CCObjAnimation* pModel = g_pLocalPlayer->m_pAnimation;
    AppendSetSummary(pBubble, pSet, pModel);
    AppendSetEquipmentList(pBubble, pSet, pModel, pRecord);
    AppendSetBonusTiers(pBubble, pSet, pModel);
}

// --- the quest and gacha item builders ---------------------------------------------------------------
// 0x677980: the help of a quest item (expendable TypeID3 11): for a recipe (TypeID4 3) the items it
// makes with their description, then the ingredients (TypeID4 5) the references ask for, with the
// counts of the item's parameters. A TypeID4 5 item itself shows nothing.
void CIFSlotWithHelp::AppendQuestItemHelp(CIFHelperBubbleWindow* pBubble)
{
    if ( !m_pItem )
        return;
    SItemRecord* pData = g_GlobalDataManager.GetItemData(m_pItem->GetRefItemId());
    if ( !pData )
        return;
    const LWString strBlank(kBlankLine);
    wchar_t szLine[2048];
    // (the original reads the reference vector without a NULL test; quest items always have one)
    LVector<SItemReferenceEntry>::Type* pRefs = pData->pSpecialItemRefs;
    const STypeID own(m_pItem->GetRefObjData()->wTypeBits);
    if ( !own.IsTypeId_3_3_11_4() )
    {
        if ( own.IsTypeId_3_3_11_5() )
            return;
        if ( own.IsTypeId_3_3_11_3() && pRefs )
        {
            for ( size_t i = 0; i < pRefs->size(); ++i )
            {
                SItemRecord* pMade = g_GlobalDataManager.GetItemData((*pRefs)[i].adwRefObjIds[4]);
                const STypeID made(pMade->wTypeBits);
                if ( !made.IsTypeId_3_3_11_2() && !made.IsTypeId_3_3_11_1() && !made.IsTypeId_3_3_11_7() )
                    continue;
                swprintf_s(szLine, 2048, L"%s: %s", Text(L"UIIT_STT_MAKE_ITEM"), Text(pMade->strNameStrID));
                pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
                pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
                swprintf_s(szLine, 2048, L"%s", Text(pMade->strDescStrID));
                pBubble->SetPmlText(LWString(szLine));
            }
        }
    }
    pBubble->AddTextLine(strBlank, 0, kColorWhite, 0, 1);
    if ( !pRefs )
        return;
    const SItemRecord* pOwnRecord = m_pItem->GetRefObjData();
    for ( size_t i = 0; i < pRefs->size(); ++i )
    {
        const SItemReferenceEntry& entry = (*pRefs)[i];
        for ( int k = 0; k < 5; ++k )
        {
            if ( !entry.adwRefObjIds[k] )
                continue;
            SItemRecord* pIngredient = g_GlobalDataManager.GetItemData(entry.adwRefObjIds[k]);
            const STypeID type(pIngredient->wTypeBits);
            if ( !type.IsTypeId_3_3_11_5() )
                continue;
            // "<ingredient> <count> <unit>": the count is the item's parameter of the same column
            swprintf_s(szLine, 2048, L"%s %d %s", Text(pIngredient->strNameStrID), (int)pOwnRecord->adwParamType[k],
                       Text(L"UIIT_STT_UNIT"));
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        }
    }
}

// 0x6771C0 (index AppendPetHelp): the help of a summon scroll (expendable TypeID3 3, TypeID4 2): the
// COS it summons (the reference of the player's level) with its kind, HP, speed and slots; for the
// other scrolls their cool-down. 1 when lines were added.
char CIFSlotWithHelp::AppendPetHelp(CIFHelperBubbleWindow* pBubble)
{
    const SItemRecord* pRecord = m_pItem->GetRefObjData();
    const STypeID type(pRecord->wTypeBits);
    wchar_t szLine[256];
    if ( type.IsTypeId_3_3_3(2) )
    {
        CItemData* pData = g_GlobalDataManager.FindItemDataOnDemand(m_pItem->GetRefItemId());
        if ( !pData )
            return 0;
        const SItemRecord* pDataRecord = pData->GetRecord();
        const LVector<SItemReferenceEntry>::Type& refs = *pDataRecord->pSpecialItemRefs;
        DWORD dwCosId = 0;
        if ( pDataRecord->astrParam[1].empty() )
        {
            dwCosId = refs.at(0).dwRefObjId;
        }
        else
        {
            // the last reference the player's level reaches (the first one at least)
            for ( size_t i = 0; i < refs.size(); ++i )
                if ( refs[i].byReqLevel <= g_pLocalPlayer->m_byLevel || i == 0 )
                    dwCosId = refs[i].dwRefObjId;
        }
        const SCharacterRecord* pCos = g_GlobalDataManager.GetCharacterData(dwCosId);
        const STypeID cos(pCos->wTypeBits);
        if ( cos.IsCos() )
        {
            if ( cos.GetTID4() == 1 )
                swprintf_s(szLine, 256, L"%s: %s", Text(L"UIIT_STT_ITEM_SUMMON"), Text(L"SN_TAB_VEHICLE"));
            else if ( cos.IsTypeId_1_2_3_2() )
                swprintf_s(szLine, 256, L"%s: %s", Text(L"UIIT_STT_ITEM_SUMMON"), Text(L"SN_TAB_CART"));
            else
                szLine[0] = L'\0';
            pBubble->AddTextLine(LWString(szLine), 0, kItemTypeLineColor, 0, 1);
            swprintf_s(szLine, 256, L"%s %d", Text(L"PARAM_HP"), (int)pCos->dwExt1C8);
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
            // the speed in decimetres: "<n.n> m", a whole number with the distance unit
            if ( (int)pCos->dwSpeed2 % 10 )
                swprintf_s(szLine, 256, L"%s %0.1f m", Text(L"PARAM_HSTE"), (double)(int)pCos->dwSpeed2 / 10.0);
            else
                swprintf_s(szLine, 256, L"%s %d %s", Text(L"PARAM_HSTE"), (int)pCos->dwSpeed2 / 10,
                           Text(L"UIIT_STT_DISTANCE_UNIT"));
            pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
            if ( cos.GetTID4() == 2 )
            {
                swprintf_s(szLine, 256, L"%s %d", Text(L"UIIT_STT_SLOT_AMOUNT"), pCos->byExt1D0);
                pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
            }
            return 1;
        }
    }

    switch ( type.GetTID4() )
    {
    case 1:
        // Not in the original (fix): the recall time line of parameter 0 is added (the original formatted it with the
        // cool-down line's format, 0xDA1E34, and left without adding it).
        swprintf_s(szLine, 256, L"%s %d%s", Text(L"PARAM_RECALL_TIME"), (int)pRecord->adwParamType[0] / 1000,
                   Text(L"PARAM_SECOND"));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        return 1;
    case 6: case 7: case 8: case 9: case 11:
    {
        // the cool-down: the remaining time of the group / item delay (re-shown every second), else
        // the full cool-down of the record
        CItemReuseDelayManager* pDelays = g_pCGInterface->m_pItemReuseDelay;   // 0x778BC0
        int nRemainMs = pRecord->byCoolTime ? pDelays->GetGroupRemainTime(pRecord->byCoolTime)
                                            : pDelays->GetItemRemainTime(m_pItem->GetRefItemId());
        if ( nRemainMs )
            AddTimer(15, 1000);
        else if ( !(nRemainMs = (int)pRecord->dwCoolTimeParamId) )
            return 0;
        swprintf_s(szLine, 256, L"%s %d%s", Text(L"UIIT_STT_ITEM_FORMAT_COOLTIME"), nRemainMs / 1000,
                   Text(L"PARAM_SECOND"));
        pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
        return 1;
    }
    default:
        return 0;
    }
}

// 0x677E70: the prize of a gacha ticket (expendable TypeID3 14, TypeID4 2) with two magic
// parameters: parameter 0 the prize item, parameter 1 its count.
void CIFSlotWithHelp::AppendGachaRewardHelp(CIFHelperBubbleWindow* pBubble)
{
    if ( !m_pItem )
        return;
    CSOItem::MagicParamMap* pParams = m_pItem->GetMagicParams();
    if ( pParams->size() != 2 )
        return;
    // (the original's checked iterators assert when a key is missing)
    const DWORD dwPrizeId = pParams->find(0)->second;
    const DWORD dwCount = pParams->find(1)->second;
    CItemData* pPrize = g_GlobalDataManager.FindItemDataOnDemand(dwPrizeId);
    wchar_t szLine[512];
    swprintf_s(szLine, 512, Text(L"UIIT_STT_GACHA_WIN_ITEM"), Text(pPrize->GetRecord()->strNameStrID), dwCount);
    pBubble->AddTextLine(LWString(szLine), 0, kColorWhite, 0, 1);
    pBubble->AddTextLine(LWString(kBlankLine), 0, kColorWhite, 0, 1);
}

// --- the magic option lines (AppendMagicOptionHelp, AppendMagicOptions) -----------------------------

namespace
{
    const DWORD kColorMagicOption = 0xFF00EEFF;   // the magic option lines of an item

    // The value range of a magic option (inlined in 0x670DD0 / 0x6780C0): Param2..Param4 hold word
    // pairs (high word first); the maximum is the last non-zero word of the run, the minimum the
    // high word of Param2.
    void GetMagicOptionRange(const SMagicOptionRecord* pOption, int* pnMax, int* pnMin)
    {
        int nMax = 0;
        for ( int i = 1; i < 4; ++i )
        {
            const DWORD dwParam = (DWORD)pOption->anParam[i];
            if ( !HIWORD(dwParam) )
                break;
            nMax = HIWORD(dwParam);
            if ( !LOWORD(dwParam) )
                break;
            nMax = LOWORD(dwParam);
        }
        *pnMax = nMax;
        *pnMin = HIWORD((DWORD)pOption->anParam[1]);
    }
}

// 0x670DD0: the line of the magic option pOption with the value dwValue on an item of TypeID
// wTypeBits and degree byDegree, in dwColor. nMax / nMin is the option's value range (the "+n%"
// shown is the value's place in it); an option of another level than the item's class
// ((degree - 1) / 3 + 1) is measured against the range of the option of that class. A bonus
// option ('+' in AttrType) is formatted by its name (MATTR_*); job suit / avatar / devil spirit
// items drop the "(+n%)" part, and avatar items get the attribute description line as well. A
// penalty option ('-') is shown in red.
void CIFSlotWithHelp::AppendMagicOptionHelp(CIFHelperBubbleWindow* pBubble, WORD wTypeBits, BYTE byDegree,
                                            SMagicOptionRecord* pOption, int nMax, int nMin, DWORD dwValue,
                                            DWORD dwColor)
{
    wchar_t szLine[128];
    memset(szLine, 0, sizeof(szLine));
    LWString strLine(L"");
    if ( !pOption )
        return;
    const LWString& strName = pOption->strMOptName128;

    if ( pOption->strAttrType.find(L'+') != LWString::npos )
    {
        const BYTE byClass = (BYTE)(((int)byDegree - 1) / 3 + 1);
        if ( pOption->nMLevel != byClass )
        {
            SMagicOptionRecord* pClassOption = g_GlobalDataManager.FindMagicOptionByNameAndLevel(strName, byClass);
            if ( !pClassOption )
                return;
            GetMagicOptionRange(pClassOption, &nMax, &nMin);
        }
        const double dMin   = (double)(WORD)nMin;
        const double dRange = (double)(WORD)nMax - dMin;
        int nPercent = (int)(((double)dwValue - dMin) / dRange * 100.0);
        if ( nPercent < 0 )
            nPercent = 0;
        const int  nBaseStat     = HIWORD((DWORD)pOption->anParam[1]);   // the 3JOB options' fixed value
        bool       bStripPercent = true;   // job suit / avatar / devil spirit items show no "(+n%)"

        if ( strName == L"MATTR_STR" || strName == L"MATTR_STR_SET" )
        {
            if ( dwValue )
                swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_STR"), dwValue, Text(L"PARAM_INCREASE"),
                           nPercent);
            else
                swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_STR"), pOption->nMLevel,
                           Text(L"PARAM_INCREASE"), (int)(((double)(DWORD)pOption->nMLevel - dMin) / dRange * 100.0));
        }
        else if ( strName == L"MATTR_INT" || strName == L"MATTR_INT_SET" )
        {
            if ( dwValue )
                swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_INT"), dwValue, Text(L"PARAM_INCREASE"),
                           nPercent);
            else
                swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_INT"), pOption->nMLevel,
                           Text(L"PARAM_INCREASE"), (int)(((double)(DWORD)pOption->nMLevel - dMin) / dRange * 100.0));
        }
        else if ( strName == L"MATTR_APE" )
            swprintf_s(szLine, 128, L"%s: %d %s", Text(L"PARAM_ATTR_ASSIMILATION"), dwValue, Text(L"UIIT_STT_COUNT"));
        else if ( strName == L"MATTR_RESIST_FROSTBITE" )
            swprintf_s(szLine, 128, L"%s,%s%s %d%% %s (+%d%%)", Text(L"PARAM_FZ"), Text(L"PARAM_FB"),
                       Text(L"PARAM_HOUR"), dwValue, Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_RESIST_ESHOCK" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_ES"), Text(L"PARAM_HOUR"), dwValue,
                       Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_RESIST_BURN" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_BU"), Text(L"PARAM_HOUR"), dwValue,
                       Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_RESIST_POISON" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_PS"), Text(L"PARAM_HOUR"), dwValue,
                       Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_RESIST_ZOMBIE" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_ZB"), Text(L"PARAM_HOUR"), dwValue,
                       Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_ATHANASIA" )
            swprintf_s(szLine, 128, L"%s(%d%s)", Text(L"PARAM_ATHANASIA"), dwValue, Text(L"UIIT_STT_COUNT"));
        else if ( strName == L"MATTR_SOLID" )
            swprintf_s(szLine, 128, L"%s(%d%s)", Text(L"PARAM_SOLID"), dwValue, Text(L"UIIT_STT_COUNT"));
        else if ( strName == L"MATTR_LUCK" || strName == L"MATTR_LUCK_SET" )
            swprintf_s(szLine, 128, L"%s(%d%s)", Text(L"PARAM_LUCK"), dwValue, Text(L"UIIT_STT_COUNT"));
        else if ( strName == L"MATTR_DUR" || strName == L"MATTR_DUR_SET" )
            swprintf_s(szLine, 128, L"%s %d%% %s (+%d%%)", Text(L"PARAM_DUR"), dwValue, Text(L"PARAM_INCREASE"),
                       nPercent);
        else if ( strName == L"MATTR_HR" )
            swprintf_s(szLine, 128, L"%s %d%% %s (+%d%%)", Text(L"PARAM_HR"), dwValue, Text(L"PARAM_INCREASE"),
                       nPercent);
        else if ( strName == L"MATTR_EVADE_BLOCK" )
            swprintf_s(szLine, 128, L"%s %d (+%d%%)", Text(L"PARAM_IGNORE_BLOCKING"), dwValue, nPercent);
        else if ( strName == L"MATTR_EVADE_CRITICAL" )
            swprintf_s(szLine, 128, L"%s %d (+%d%%)", Text(L"PARAM_EVADE_CRITICAL"), dwValue, nPercent);
        else if ( strName == L"MATTR_ER" || strName == L"MATTR_ER_SET" )
            swprintf_s(szLine, 128, L"%s %d%% %s (+%d%%)", Text(L"PARAM_ER"), dwValue, Text(L"PARAM_INCREASE"),
                       nPercent);
        else if ( strName == L"MATTR_HP" || strName == L"MATTR_HP_SET" )
            swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_HP"), dwValue, Text(L"PARAM_INCREASE"),
                       nPercent);
        else if ( strName == L"MATTR_MP" || strName == L"MATTR_MP_SET" )
            swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_MP"), dwValue, Text(L"PARAM_INCREASE"),
                       nPercent);
        else if ( strName == L"MATTR_ASTRAL" )
            swprintf_s(szLine, 128, L"%s %d %s", Text(L"PARAM_ASTRAL"), dwValue, Text(L"UIIT_STT_COUNT"));
        else if ( strName == L"MATTR_REINFORCE_ITEM" )
        {
            // the reinforcement (+Param3) for a time in ms
            if ( dwValue < 60000 )
                swprintf_s(szLine, 128, L"+%d %s(%d%s)", pOption->anParam[2], Text(L"PARAM_REINFORCE"),
                           dwValue / 1000, Text(L"PARAM_SECOND"));
            else
                swprintf_s(szLine, 128, L"+%d %s(%d%s %d%s)", pOption->anParam[2], Text(L"PARAM_REINFORCE"),
                           dwValue / 60000, Text(L"PARAM_MINUTE"), dwValue % 60000 / 1000, Text(L"PARAM_SECOND"));
        }
        else if ( strName == L"MATTR_STR_3JOB" )
            swprintf_s(szLine, 128, L"%s %d %s", Text(L"PARAM_STR"), nBaseStat, Text(L"PARAM_INCREASE"));
        else if ( strName == L"MATTR_INT_3JOB" )
            swprintf_s(szLine, 128, L"%s %d %s", Text(L"PARAM_INT"), nBaseStat, Text(L"PARAM_INCREASE"));
        else if ( strName == L"MATTR_STR_AVATAR" )
            swprintf_s(szLine, 128, L"%s %d %s", Text(L"PARAM_STR"), dwValue ? dwValue : (DWORD)pOption->nMLevel,
                       Text(L"PARAM_INCREASE"));
        else if ( strName == L"MATTR_INT_AVATAR" )
            swprintf_s(szLine, 128, L"%s %d %s", Text(L"PARAM_INT"), dwValue ? dwValue : (DWORD)pOption->nMLevel,
                       Text(L"PARAM_INCREASE"));
        else if ( strName == L"MATTR_REPAIR" )
        {
            // the repair count shown is one less (the lowered value also reaches the avatar line below)
            dwValue = dwValue > 1 ? dwValue - 1 : 0;
            swprintf_s(szLine, 128, L"%s (%d%s)", Text(L"PARAM_REPAIR"), dwValue, Text(L"UIIT_STT_COUNT"));
        }
        else if ( strName == L"MATTR_CRITICAL" )
            swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_CRITICAL"), dwValue, Text(L"PARAM_INCREASE"),
                       nPercent);
        else if ( strName == L"MATTR_BLOCKRATE" )
            swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_BLOCKING"), dwValue, Text(L"PARAM_INCREASE"),
                       nPercent);
        else if ( strName == L"MATTR_RESIST_STUN" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_STUN"), Text(L"UIIT_STT_PROBABILITY"),
                       dwValue, Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_REGENHPMP" )
            swprintf_s(szLine, 128, L"%s/%s %d%% %s (+%d%%)", Text(L"PARAM_HEAL_HP"), Text(L"PARAM_HEAL_MP"),
                       dwValue, Text(L"PARAM_INCREASE"), nPercent);
        else if ( strName == L"MATTR_RESIST_CSMP" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_CURSIE_MP"), Text(L"UIIT_STT_PROBABILITY"),
                       dwValue, Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_RESIST_DISEASE" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_DISEASE"), Text(L"UIIT_STT_PROBABILITY"),
                       dwValue, Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_RESIST_SLEEP" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_SLEEP"), Text(L"UIIT_STT_PROBABILITY"),
                       dwValue, Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_RESIST_FEAR" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s (+%d%%)", Text(L"PARAM_FEAR"), Text(L"UIIT_STT_PROBABILITY"),
                       dwValue, Text(L"PARAM_DECREASE"), nPercent);
        else if ( strName == L"MATTR_NASRUN_HPNA" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s", Text(L"PARAM_MAX"), Text(L"PARAM_HP"), dwValue,
                       Text(L"PARAM_INCREASE"));
        else if ( strName == L"MATTR_NASRUN_MPNA" )
            swprintf_s(szLine, 128, L"%s%s %d%% %s", Text(L"PARAM_MAX"), Text(L"PARAM_MP"), dwValue,
                       Text(L"PARAM_INCREASE"));
        else if ( strName == L"MATTR_NASRUN_UMDU" )
        {
            bStripPercent = false;
            swprintf_s(szLine, 128, L"%d%% %s (+%d%%)", dwValue, Text(L"PARAM_NASRUN_UMDU"), nPercent);
        }
        else if ( strName == L"MATTR_NASRUN_BLOCKRATE" )
            swprintf_s(szLine, 128, L"%s %d %s (+%d%%)", Text(L"PARAM_BLOCKING"), dwValue, Text(L"PARAM_INCREASE"),
                       nPercent);

        strLine.assign(szLine);
        const int nPercentPos = (int)strLine.find(L"+") - 1;   // the blank before "(+n%)"
        const STypeID type(wTypeBits);
        if ( type.IsItem() && type.GetTID2() == 1
             && (type.GetTID3() == 7 || type.GetTID3() == 13 || type.GetTID3() == 14)
             && bStripPercent && nPercentPos > 0 )
            strLine.resize(nPercentPos);
        if ( !strLine.empty() )
            pBubble->AddTextLine(strLine, 0, dwColor, 0, dwColor == kColorWhite ? 1 : 3);
        if ( STypeID(m_pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_13() )
        {
            strLine = FormatAvatarAttributeDescription(strName, (WORD)nMax, (WORD)nMin, dwValue, false);
            if ( !strLine.empty() )
                pBubble->AddTextLine(strLine, 0, dwColor, 0, 3);
        }
        return;
    }

    if ( pOption->strAttrType.find(L'-') == LWString::npos )
        return;
    if ( strName == L"MATTR_DEC_MAXDUR" )
    {
        // (an accessory gets an empty line)
        if ( !STypeID(wTypeBits).IsAccessory() )
            swprintf_s(szLine, 128, L"%s %d%% %s", Text(L"PARAM_MAX_DURABILITY"), dwValue, Text(L"PARAM_DECREASE"));
    }
    else if ( strName == L"MATTR_NOT_REPARABLE" )
        swprintf_s(szLine, 128, L"%s (%s %d%% %s)", Text(L"PARAM_NOT_REPAIRABLE"), Text(L"PARAM_MAX_DURABILITY"),
                   pOption->anParam[2], Text(L"PARAM_INCREASE"));
    strLine.assign(szLine);
    pBubble->AddTextLine(strLine, 0, kColorUnmet, 0, 3);
}

// 0x6780C0: the magic option lines of m_pItem (after a blank line, except on a devil spirit): its
// magic parameters, or, for a free-gacha preview slot (kind 140), the 'M' terms of the gacha item
// set that gives the item.
void CIFSlotWithHelp::AppendMagicOptions(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return;
    LWString strBlank(L" ");
    if ( !pItem->GetMagicParamNum() && GetSubKind() != 140 )
        return;
    if ( !STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_14() )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);

    if ( GetSubKind() == 140 )
    {
        LMultiMap<BYTE, CGhachaItemSetData*>::Type& sets = g_GlobalDataManager.m_mapGhachaItemSet;   // 0x8CB950
        for ( LMultiMap<BYTE, CGhachaItemSetData*>::Type::iterator it = sets.begin(); it != sets.end(); ++it )
        {
            CGhachaItemSetData* pSet = it->second;
            if ( pItem->GetRefItemId() != pSet->m_token08 )   // 0x7422B0
                continue;
            const SGachaFreeParamView* pParam = reinterpret_cast<const SGachaFreeParamView*>(pSet->m_pFreeParam);
            for ( size_t i = 0; i < pParam->vecTerms.size(); ++i )
            {
                const SGachaFreeParamTerm* pTerm = pParam->vecTerms[i];
                if ( pTerm->byKind != 1 || pTerm->byCode != 'M' )
                    continue;
                // an 'M' term names its option by the option's first parameter (0x926C50)
                SMagicOptionRecord* pOption = g_GlobalDataManager.FindMagicOptionByParam1(pTerm->dwOptionId);
                int nMax, nMin;
                GetMagicOptionRange(pOption, &nMax, &nMin);
                AppendMagicOptionHelp(pBubble, pItem->GetRefObjData()->wTypeBits, pItem->GetRefObjData()->byExt1D0,
                                      pOption, nMax, nMin, pTerm->dwValue, kColorMagicOption);
            }
            break;
        }
        return;
    }

    CSOItem::MagicParamMap* pParams = pItem->GetMagicParams();
    for ( CSOItem::MagicParamMap::iterator it = pParams->begin(); it != pParams->end(); ++it )
    {
        SMagicOptionRecord* pOption = g_GlobalDataManager.FindMagicOption(it->first)->GetData();
        int nMax, nMin;
        GetMagicOptionRange(pOption, &nMax, &nMin);
        AppendMagicOptionHelp(pBubble, pItem->GetRefObjData()->wTypeBits, pItem->GetRefObjData()->byExt1D0,
                              pOption, nMax, nMin, it->second, kColorMagicOption);
    }
}

// --- the price lines (AppendItemPriceInfo) ----------------------------------------------------------
// The NPC talk panel of window 30 (CIF_NPCWindow::GetTalk, inlined 0x703FC0) prices with the fortress
// tax (CIF_NPCTalk::GetDiscountedPrice).

namespace
{
    const int CONTROL_WINDOW_15 = 15;   // the store of the market prices (0x7994B0)
    const int CONTROL_WINDOW_30 = 30;   // the NPC window holding the talk (0x798D40)

    // The interface input locks (CGInterface::m_set4FC; the test is 0x676390) the store prices read.
    const BYTE INPUT_LOCK_12 = 12;
    const BYTE INPUT_LOCK_13 = 13;

    bool HasInputLock(BYTE byLock)
    {
        return g_pCGInterface->m_set4FC.find(byLock) != g_pCGInterface->m_set4FC.end();   // 0x676390
    }

    // The store price of the item (the parts of 0x6784A0 the input-lock branches share): an
    // expendable sells by its stack (the window kind 69 by the slot's own count, the discount only
    // raising it); other items by one sell price (discounted; the window kind 69 again only
    // raising it when bRaiseOnly69), 1 when the item cannot be repaired.
    __int64 GetStorePrice(CSOItem* pItem, const SItemRecord* pRecord, CIF_NPCTalk* pTalk, int nKind,
                          short wOverlapCount, bool bRaiseOnly69)
    {
        __int64 n64Price;
        if ( STypeID(pRecord->wTypeBits).IsExpendable() )
        {
            if ( nKind == 69 )
            {
                n64Price = wOverlapCount * (__int64)pRecord->qwSellPrice;
                if ( pTalk )
                {
                    const __int64 n64Discounted = pTalk->GetDiscountedPrice(n64Price, false);
                    if ( n64Price <= n64Discounted )
                        n64Price = n64Discounted;
                }
                return n64Price;
            }
            n64Price = (int)pItem->GetOverlapCount() * (__int64)pRecord->qwSellPrice;
            if ( pTalk )
                n64Price = pTalk->GetDiscountedPrice(n64Price, false);
            return n64Price;
        }
        n64Price = (__int64)pRecord->qwSellPrice;
        if ( pTalk )
        {
            const __int64 n64Discounted = pTalk->GetDiscountedPrice(n64Price, false);
            if ( !(bRaiseOnly69 && nKind == 69) || n64Price <= n64Discounted )
                n64Price = n64Discounted;
        }
        if ( !pItem->IsRepairable() )
            n64Price = 1;
        return n64Price;
    }

    // The payment lines of a package (one per payment device of SPackagePaymentData).
    struct SPaymentLine
    {
        const wchar_t* pszFormat;
        const wchar_t* pszNameKey;
        const wchar_t* pszUnitKey;
    };
    const SPaymentLine kPaymentLines[PAYMENT_DEVICE_COUNT] =
    {
        { L"%s : %I64d%s",  L"UIIT_STT_PRICE",                 L"UIIT_STT_GOLD"             },
        { L"%s : %I64d %s", L"UIIT_STT_SILKMALL_SILK",         L"UIIT_STT_ROLL_OF_CLOTH"    },
        { L"%s : %I64d%s",  L"UIIT_CTL_SILK_INQUIRY_GET_SILK", L"UIIT_STT_ROLL_OF_CLOTH"    },
        { L"%s : %I64d%s",  L"UIIT_STT_GUILD_POINT",           L"UIIT_STT_GUILD_POINT_GP"   },
        { L"%s : %I64d%s",  L"UIIT_MSG_GUILDWAR_POINTBAR",     L"UIIT_STT_SILKMALL_P_POINT" },
        { L"%s : %I64d%s",  L"UIIT_STT_TC_HONOR_POINT",        L"UIIT_STT_SILKMALL_P_POINT" },
        { L"%s : %I64d%s",  L"SN_ITEM_ETC_SD_TOKEN_01",        L"UIIT_STT_UNIT"             },
        { L"%s : %I64d%s",  L"SN_ITEM_ETC_SD_TOKEN_02",        L"UIIT_STT_UNIT"             },
        { L"%s : %I64d%s",  L"SN_ITEM_ETC_SD_TOKEN_03",        L"UIIT_STT_UNIT"             },
        { L"%s : %I64d%s",  L"SN_ITEM_ETC_SD_TOKEN_04",        L"UIIT_STT_UNIT"             },
        { L"%s : %I64d%s",  L"SN_ITEM_ETC_ARENA_COIN",         L"UIIT_STT_UNIT"             },
    };
}

// 0x6784A0: the price lines of m_pItem. Without a store (CGInterface m_by7B5 clear): the purchase
// price in the local player's own visible stall, and in the fortress forge (slot kind 304) the
// forge's gold / guild point / time cost (15% off with a guild member of the forge role). With a
// store: the repair charge while the repair cursor is up, else the store price by the input
// locks (13: sell, 12: the market price and condition of 3/3/8 items); then, in a package slot
// (kind 15 or under the package slot), the package's price per payment device.
void CIFSlotWithHelp::AppendItemPriceInfo(CIFHelperBubbleWindow* pBubble)
{
    LWString strLine;
    LWString strBlank(L" ");
    wchar_t szLine[256];
    memset(szLine, 0, sizeof(szLine));
    CSOItem*           pItem   = m_pItem;
    const STypeID      type(pItem->GetRefObjData()->wTypeBits);
    const SItemRecord* pRecord = pItem->GetRefObjData();
    CIF_NPCTalk*       pTalk   = static_cast<CIF_NPCWindow*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_WINDOW_30, true))->GetTalk();

    if ( !g_pCGInterface->m_by7B5 )
    {
        CIFStall* pStall = static_cast<CIFStall*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_WINDOW_33, true));
        if ( pStall && pStall->IsOwnStall() && pStall->IsVisible()
             && (GetSlotKind() == 70 || GetSlotKind() == 71 || GetSlotKind() == 33) )
        {
            const __int64 n64Unit = pItem->IsRepairable() ? (__int64)pRecord->qwSellPrice : 1;
            swprintf_s(szLine, 256, L"%s %d", Text(L"PARAM_STORE_PURCHASE_PRICE"),
                       (int)((int)pItem->GetOverlapCount() * n64Unit));
            strLine = szLine;
            pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
            pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        }
        if ( GetSlotKind() != 304 )
            return;

        // the fortress forge
        double dFactor = 1.0;
        const DWORD dwRoleMember = pRecord->IsTypeId_3_3_3_2() ? g_charDependentData.FindGuildMemberWithRole16()
                                                                : g_charDependentData.FindGuildMemberWithRole8();
        if ( dwRoleMember )
            dFactor = 0.85f;
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
        // (the original does not test the forge record for NULL either)
        SSiegeItemForgeRecord* pForge = g_GlobalDataManager.FindSiegeItemForge(g_pLocalPlayer->QuerySiegeFortress());
        const SSiegeItemForgeEntry* pEntry = pForge->FindEntry(pItem->GetRefItemId());
        if ( !pEntry )
            return;
        swprintf_s(szLine, 256, L"%s: %I64d %s", Text(L"UIIT_STT_ITEM_FORMAT_MAKEPRICE"),
                   (unsigned __int64)((double)pEntry->n64MakePrice * dFactor), Text(L"UIIT_STT_GOLD"));
        strLine.assign(szLine);
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        swprintf_s(szLine, 256, L"%s: %d %s", Text(L"UIIT_STT_ITEM_FORMAT_MAKEGP"),
                   (DWORD)(__int64)((double)pEntry->dwMakeGP * dFactor), Text(L"UIIT_STT_GUILD_POINT_GP"));
        strLine.assign(szLine);
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        const __int64 n64Seconds = (__int64)((double)(DWORD)(60 * pEntry->dwMakeMinutes) * dFactor);
        const __int64 n64RestSeconds = n64Seconds % 60;
        const DWORD   dwMinutes = (DWORD)(n64Seconds / 60);
        const DWORD   dwHours   = dwMinutes / 60;
        const DWORD   dwDays    = dwHours / 24;
        if ( dwDays )
            // The rest of the hour (the original shows the whole time in minutes).
            swprintf_s(szLine, 256, L"%s: %d%s %d%s %d%s", Text(L"UIIT_STT_ITEM_FORMAT_MAKEPERIOD"), dwDays,
                       Text(L"PARAM_DAY"), dwHours % 24, Text(L"PARAM_HOUR"), dwMinutes % 60,
                       Text(L"PARAM_MINUTE"));
        else if ( dwHours )
            swprintf_s(szLine, 256, L"%s: %d%s %d%s", Text(L"UIIT_STT_ITEM_FORMAT_MAKEPERIOD"), dwHours,
                       Text(L"PARAM_HOUR"), dwMinutes - 60 * dwHours, Text(L"PARAM_MINUTE"));
        else if ( dwMinutes )
            swprintf_s(szLine, 256, L"%s: %d%s %I64d%s", Text(L"UIIT_STT_ITEM_FORMAT_MAKEPERIOD"), dwMinutes,
                       Text(L"PARAM_MINUTE"), n64RestSeconds, Text(L"PARAM_SECOND"));
        else
            swprintf_s(szLine, 256, L"%s: %I64d %s", Text(L"UIIT_STT_ITEM_FORMAT_MAKEPERIOD"), n64RestSeconds,
                       Text(L"PARAM_SECOND"));
        strLine.assign(szLine);
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        return;
    }

    const int nKind = GetSlotKind();
    if ( nKind == 12 )
    {
        if ( GetSubKind() != 70 && GetSubKind() != 71 )
            return;
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
        swprintf_s(szLine, 256, L"%s %d", Text(L"UIIT_STT_PRICE"),
                   (int)((int)pItem->GetOverlapCount() * (__int64)pRecord->qwSellPrice));
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
        return;
    }

    if ( nKind == 71 || nKind == 70 || nKind == 122 || nKind == 69 )
    {
        const wchar_t* pszKey = L"UIIT_STT_PRICE";
        __int64 n64Price;
        if ( g_pCGInterface->m_nCursorOverride >= 0 && !type.IsExpendable() && !type.IsAccessory()
             && pItem->IsRepairable() )
        {
            pszKey   = L"PARAM_REPAIRING_CHARGES";
            n64Price = pItem->GetRepairCost();
        }
        else if ( HasInputLock(INPUT_LOCK_13) )
        {
            if ( nKind == 122 )
            {
                // a quarter off the price; split over the party (5% per further member)
                const int nCount = (int)pItem->GetOverlapCount();
                n64Price = (__int64)((double)nCount * ((double)(__int64)pRecord->qwPrice * 0.75));
                if ( g_charDependentData.IsPartyActive() )
                {
                    const int nMembers = g_charDependentData.GetParty()->nMemberCount;
                    n64Price = (__int64)(((double)(nMembers - 1) * 0.05f + 1.0) * (double)n64Price / (double)nMembers);
                }
            }
            else
                n64Price = GetStorePrice(pItem, pRecord, pTalk, nKind, m_wOverlapCount, false);
        }
        else if ( HasInputLock(INPUT_LOCK_12) )
        {
            if ( !pRecord->IsTypeId_3_3_8() )
                n64Price = GetStorePrice(pItem, pRecord, pTalk, nKind, m_wOverlapCount, false);
            else
            {
                // the market price and condition
                CIFWnd* pStore = g_pCGInterface->m_windows.FindValueByKey(CONTROL_WINDOW_15, true);
                __int64 n64Unit = static_cast<CIFStoreForPackage*>(pStore)->FindItemPrice(pRecord->dwID);
                if ( pTalk )
                    n64Unit = (DWORD)pTalk->GetDiscountedPrice(n64Unit, false);
                if ( n64Unit == -1 )
                    return;
                swprintf_s(szLine, 256, L"%s %d", Text(L"UIIT_STT_PRICE"), (int)((int)pItem->GetOverlapCount() * n64Unit));
                strLine = szLine;
                pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
                swprintf_s(szLine, 256, L"%s %d%%", Text(L"PARAM_MARKET_CONDITION"),
                           (int)(100 * n64Unit / (__int64)pRecord->qwPrice));
                strLine = szLine;
                pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
                return;
            }
        }
        else
        {
            if ( pRecord->IsTypeId_3_3_8() )
                return;
            n64Price = GetStorePrice(pItem, pRecord, pTalk, nKind, m_wOverlapCount, true);
        }
        swprintf_s(szLine, 256, L"%s %d", Text(pszKey), (int)n64Price);
        strLine.assign(szLine);
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
    }

    // the package prices
    if ( nKind != 15 && CGWnd::GetHoverWindow()->GetClassMetadataAddress() != &g_CIFSlotWithHelpForPackageRuntimeClass )
        return;
    if ( !m_pPackageObject )
        return;
    const SPackagePaymentData payment = m_pPackageObject->GetPackage()->GetPaymentData();
    wchar_t szPayment[128];
    for ( int nDevice = 0; nDevice < PAYMENT_DEVICE_COUNT; ++nDevice )
    {
        if ( !(payment.dwDeviceMask & (1 << nDevice)) )
            continue;
        __int64 n64Amount = payment.allPrice[nDevice];
        if ( nDevice == 0 && pTalk )
            n64Amount = pTalk->GetDiscountedPrice(n64Amount, true);
        const SPaymentLine& line = kPaymentLines[nDevice];
        swprintf_s(szPayment, 128, line.pszFormat, Text(line.pszNameKey), n64Amount, Text(line.pszUnitKey));
        strLine = szPayment;
        pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
    }
}

// --- the devil spirit builder (AppendSpecialEquipmentHelp) -------------------------------------------
namespace
{
    const DWORD kColorNasrunHeader = 0xFFEFDAA4;   // the section headers and the awake time title
    const DWORD kColorNasrunAdd    = 0xFF6CE675;   // the additional option lines

    // The section headers of the option tiers of a devil spirit (tier 0 basic, 1 additional,
    // 2 magic) and the colour of their lines.
    const wchar_t* const kNasrunTierKey[3] =
    {
        L"UIIT_STT_NASRUN_BASIC_OPTION", L"UIIT_STT_NASRUN_ADD_OPTION", L"UIIT_STT_NASRUN_MAGIC_OPTION"
    };
    const DWORD kNasrunTierColor[3] = { kColorWhite, kColorNasrunAdd, kColorMagicOption };
}

// 0x67B460: the help of a devil spirit (equipment TypeID3 14): name, type, description; the option
// lines of its option level by tier (basic / additional / magic: a magic option when the entry's
// text is "xxx", else the entry's text); its own magic options; the awake time (the record's
// period when it is not awake or shown in the shop / alchemy slot, else the remaining time).
void CIFSlotWithHelp::AppendSpecialEquipmentHelp(CIFHelperBubbleWindow* pBubble)
{
    LWString strLine;
    LWString strBlank(L" ");
    wchar_t szLine[256];   // (AppendItemTypeLine leaves the type line in it; see the awake time)
    CSOItem* pItem = m_pItem;
    if ( !pItem )
        return;
    const DWORD dwRefItemId = pItem->GetRefItemId();
    if ( AppendItemName(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    AppendItemTypeLine(pBubble, szLine);
    pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    if ( AppendItemDescription(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);

    // the options of the item's option level, by tier (the original does not test the ability
    // record for NULL)
    SItemOptAbilityRecord* pAbility = g_GlobalDataManager.FindItemOptAbility(dwRefItemId);
    SItemOptLevelRecord* pLevel =
        g_GlobalDataManager.FindItemOptLevel(pAbility->FindSlotAtOrBelow(pItem->GetOptLevel())->dwValue);
    if ( pLevel )
    {
        for ( BYTE byTier = 0; byTier < 3; ++byTier )
        {
            bool bFirst = true;
            DWORD dwColor = 0;
            for ( size_t i = 0; i < pLevel->vecEntries.size(); ++i )
            {
                const SItemOptMagicEntry entry = pLevel->vecEntries[i];   // (copied by the original)
                CMagicOptionData* pOption = g_GlobalDataManager.FindMagicOption(entry.wValue00);
                if ( entry.byValue04 != byTier )
                    continue;
                if ( bFirst )
                {
                    pBubble->AddTextLine(*g_TextStringManager.GetText(kNasrunTierKey[byTier]), 0, kColorNasrunHeader,
                                         0, 1);
                    dwColor = kNasrunTierColor[byTier];
                    bFirst = false;
                }
                if ( entry.strText08 == L"xxx" )
                    AppendMagicOptionHelp(pBubble, pItem->GetRefObjData()->wTypeBits, 1, pOption->GetData(), 0, 0,
                                          entry.wValue02, dwColor);
                else
                {
                    strLine = *g_TextStringManager.GetText(entry.strText08);
                    pBubble->AddTextLine(strLine, 0, dwColor, 0, 1);
                }
            }
            if ( !bFirst )
                pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
        }
    }

    if ( pItem->GetMagicParamNum() )
    {
        pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_NASRUN_MAGIC_OPTION"), 0, kColorNasrunHeader, 0, 1);
        AppendMagicOptions(pBubble);
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    }

    // the awake time
    if ( !pItem->GetState() || GetSlotKind() == 167 || GetSlotKind() == 52 )
    {
        swprintf_s(szLine, 255, L"%s", Text(L"UIIT_STT_NASRUN_AWAKE_TIME"));
        strLine.assign(szLine);
        pBubble->AddTextLine(strLine, 0, kColorNasrunHeader, 0, 2);
        const int nPeriod = (int)pItem->GetRefObjData()->adwParamType[0];   // Param1: the period in seconds, -1: none
        if ( nPeriod != -1 )
            swprintf_s(szLine, 255, L"%d%s", nPeriod / 86400, Text(L"PARAM_DAY"));
        else
            swprintf_s(szLine, 255, L"%s", Text(L"UIIT_STT_NASRUN_NOT_AWAKE"));
    }
    else if ( pItem->GetState() == 1 )
    {
        swprintf_s(szLine, 255, L"%s", Text(L"UIIT_STT_NASRUN_AWAKE_TIME"));
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, kColorNasrunHeader, 0, 2);
        const __int64 n64Seconds = pItem->GetRemainTime() / 1000;
        if ( n64Seconds )
        {
            const DWORD dwRest = (DWORD)(n64Seconds % 86400);
            swprintf_s(szLine, 255, L"%d%s %d%s %d%s", (DWORD)(n64Seconds / 86400), Text(L"PARAM_DAY"),
                       dwRest / 3600, Text(L"PARAM_HOUR"), dwRest % 3600 / 60, Text(L"PARAM_MINUTE"));
        }
        else
            swprintf_s(szLine, 255, L"%s", Text(L"UIIT_STT_NASRUN_AWAKE_TIMEOVER"));
    }
    // (any other state shows the item type line again: it is still in the buffer)
    strLine.assign(szLine);
    pBubble->AddTextLine(strLine, 0, kColorWhite, 0, 1);
}

// --- the expendable builder (AppendMiscItemHelp) -----------------------------------------------------
namespace
{
    // 0x66E180 (stdcall, index GetEquipmentTypeText): the tab name of the first equipment kind byte of
    // dwKinds (most significant byte first, from byte nFirst) that names one; *pOut is left alone when
    // none does. (The original's fifth step shifts by -8, which reads the top byte again.)
    void GetEquipmentTypeText(DWORD dwKinds, LWString* pOut, int nFirst)
    {
        for ( int nByte = nFirst; ; ++nByte )
        {
            switch ( (BYTE)(dwKinds >> ((8 * (3 - nByte)) & 31)) )
            {
            case 1: case 2: case 3: case 10: case 11: case 12:
                pOut->assign(*g_TextStringManager.GetText(L"UIO_NEWCHAR_STT_PROTECTOR"));
                return;
            case 4:
                pOut->assign(*g_TextStringManager.GetText(L"SN_TAB_SHIELD"));
                return;
            case 5:
                pOut->assign(*g_TextStringManager.GetText(L"SN_TAB_ACCESSORY_1"));
                return;
            case 6:
                pOut->assign(*g_TextStringManager.GetText(L"SN_TAB_WEAPON"));
                return;
            default:
                if ( nByte >= 4 )
                    return;
            }
        }
    }
}

// 0x6860A0: the help of an expendable (TypeID 3/3): name and type; a socket stone's position and the
// skills it carries ("Lv<n> : <name>", the name up to its ':' plus the record's Desc8 text of the
// skill's Param<Param8>); a pick-up pet item's equipment kind; the description; the builder of the
// kind (consumable effects, pet, item skill, quest, alchemy, gacha, cool-down, socket level, god
// item); the requirements, quantity, pet inventory and price lines.
void CIFSlotWithHelp::AppendMiscItemHelp(CIFHelperBubbleWindow* pBubble)
{
    LWString strBlank(L" ");
    const SItemRecord* pRecord = m_pItem->GetRefObjData();
    if ( AppendItemName(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    wchar_t szLine[256];
    AppendItemTypeLine(pBubble, szLine);
    const STypeID type(pRecord->wTypeBits);

    if ( type.IsTypeId_3_3_11_8() )
    {
        // the socket stone: its position (Param2) and its skills
        LWString strPosition;
        if ( pRecord->adwParamType[1] == 1 )
        {
            swprintf_s(szLine, 256, L"%s : %s", Text(L"UIIT_STT_ARMOR_POSITION"), Text(L"SN_TAB_WEAPON"));
            strPosition.assign(szLine);
        }
        else if ( pRecord->adwParamType[1] == 2 )
        {
            swprintf_s(szLine, 256, L"%s : %s", Text(L"UIIT_STT_ARMOR_POSITION"),
                       Text(L"UIIT_STT_ARMOR_POSITION_BREAST"));
            strPosition.assign(szLine);
        }
        if ( !strPosition.empty() )
            pBubble->AddTextLine(strPosition, 0, kItemTypeLineColor, 0, 1);
        const LVector<SItemReferenceEntry>::Type* pRefs = pRecord->pSpecialItemRefs;
        if ( !pRefs->empty() )
        {
            pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
            SSkillTooltipInfo info;   // (one for all the skills: the builder adds to it)
            for ( LVector<SItemReferenceEntry>::Type::const_iterator it = pRefs->begin(); it != pRefs->end(); ++it )
            {
                CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(it->dwLinkedId);
                pSkill->BuildSkillTooltip(2, &info, 0);
                const LWString::size_type nColon = info.strEffect.find(L':');
                LWString strName;
                if ( nColon == LWString::npos )
                    strName.assign(info.strEffect);
                else
                    strName.assign(info.strEffect.substr(0, nColon));
                const int nParam = (int)pRecord->adwParamType[7];   // Param8: the skill parameter shown
                if ( nParam != -1 && nParam != 0 && !pRecord->astrParam[7].empty() )
                {
                    wchar_t szValue[256];
                    swprintf_s(szValue, 256, g_TextStringManager.GetText(pRecord->astrParam[7])->c_str(),
                               pSkill->GetRecord()->anParam[nParam - 1]);
                    if ( wcslen(szValue) )
                        strName.append(szValue);
                }
                if ( !strName.empty() )
                {
                    wchar_t szSkill[256];
                    swprintf_s(szSkill, 256, L"Lv%d : %s", pSkill->GetRecord()->byBasicLevel, strName.c_str());
                    pBubble->AddTextLine(LWString(szSkill), 0, kColorWhite, 0, 1);
                }
            }
        }
    }
    else if ( type.IsTypeId_3_3_10_4() )
    {
        // a pick-up pet item: the equipment kind it picks up (Param1, else Param5)
        LWString strKind;
        GetEquipmentTypeText(pRecord->adwParamType[0], &strKind, 0);
        if ( strKind.empty() )
            GetEquipmentTypeText(pRecord->adwParamType[4], &strKind, 0);
        if ( !strKind.empty() )
        {
            swprintf_s(szLine, 256, L"%s: %s", Text(L"UIIT_STT_COSNEWUI_PICKUPITEM_ASSORTMENT"), strKind.c_str());
            pBubble->AddTextLine(LWString(szLine), 0, kItemTypeLineColor, 0, 1);
        }
    }

    pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    if ( AppendItemDescription(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);

    if ( type.IsTypeId_3_3_1or2() )
    {
        AppendConsumableEffects(pBubble);
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    }
    else if ( type.IsTypeId_3_3_3() )
    {
        if ( AppendPetHelp(pBubble) )
            pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    }
    else if ( (pRecord->IsTypeId_3_3_13_15() && (pRecord->adwParamType[5] & 2))
              || (type.IsTypeId_3_3_13() && type.GetTID4() >= 1 && type.GetTID4() <= 3) )
    {
        AppendItemSkillHelp(pBubble);
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    }
    else if ( type.IsTypeId_3_3_11_4() || type.IsTypeId_3_3_11_3() || type.IsTypeId_3_3_11_5() )
    {
        AppendQuestItemHelp(pBubble);
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    }
    else if ( type.IsTypeId_3_3_11_2() || type.IsTypeId_3_3_11_1() || type.IsTypeId_3_3_11_7() )
    {
        AppendAlchemyItemHelp(pBubble);
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    }
    else if ( type.IsTypeId_3_3_14_2() )
    {
        AppendGachaRewardHelp(pBubble);
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    }
    else if ( type.IsTypeId_3_3_6_2() )
        AppendItemCooldown(pBubble);
    else if ( type.IsTypeId_3_3_11_8() )
        pBubble->AddTextLine(*g_TextStringManager.GetText(L"UIIT_STT_SOCKET_SELECT_LEVEL"), 0, kColorWhite, 0, 1);
    else if ( type.IsTypeId_3_3_12_7() )
        AppendGodItemProperties(pBubble);

    if ( AppendItemRequirements(pBubble) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    if ( AppendItemQuantity(pBubble) && (HasInputLock(1) || HasInputLock(INPUT_LOCK_12)) )
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    AppendPetInventoryHelp(pBubble);
    AppendItemPriceInfo(pBubble);
}

// --- the dimmed slots (AddToDimmedList, ResetAllSlotAlpha) ----------------------------------------

// 0x674AC0
void CIFSlotWithHelp::AddToDimmedList(CIFSlotWithHelp* pSlot)
{
    s_pSharedList->push_back(pSlot);
}

// 0x674B00
void CIFSlotWithHelp::ResetAllSlotAlpha()
{
    for ( LList<CIFSlotWithHelp*>::Type::iterator it = s_pSharedList->begin(); it != s_pSharedList->end(); ++it )
        (*it)->SetAlpha(255);
    s_pSharedList->clear();
}

// 0x666850
void CIFSlotWithHelp::SetRemainTimer(int nOn)
{
    if ( nOn == 1 )
        AddTimer(TIMER_REMAIN_200, 1000);
    else
        KillTimer(TIMER_REMAIN_200);
}

// --- the click actions (OnSlotAction) ---------------------------------------------------------------
namespace
{
    // The cursor modes (CGInterface::m_nCursorOverride) a slot click answers besides CURSOR_SELECT_SLOT.
    const int   CURSOR_REPAIR            = 150;   // repair the clicked item
    const int   CURSOR_SOCKET_1          = 174;   // the socket operations: a click cancels them
    const int   CURSOR_SOCKET_2          = 175;
    // The message box of the inventory slot selection (CMessageBoxManager type, setup parameter).
    const int   MSGBOX_SELECT_SLOT       = 31;
    const DWORD MSGBOX_SELECT_SLOT_PARAM = 3;
    // The item repair result the client posts itself (0xB03E {2 failed, the error}).
    const WORD  MSG_REPAIR_RESULT        = 0xB03E;
    const WORD  REPAIR_ERROR_CANNOT      = 0x1C11;
    // The simple message box of a quick sale without buy-back.
    const int   SIMPLE_MSGBOX_SELL_NO_BUYBACK = 7;

    // The windows (CGInterface::m_windows control ids) and the item areas of SendItemMovePacket.
    const int   WND_STORE                = 15;    // the NPC store
    const int   WND_STORAGE              = 19;    // the storage (CIFStorageRoom)
    const int   WND_MAIN_POPUP           = 25;    // the character / inventory popup
    const int   WND_EXCHANGE             = 26;    // the exchange (CIFExchange)
    const int   WND_COS_MANAGER          = 39;    // CIFCOSManager
    const int   WND_COS                  = 120;   // the pet window (CIFCOS)
    const int   WND_GACHA                = 140;   // CIFGhaCha
    const int   WND_GUILD_STORAGE        = 145;   // the guild storage (CIFStorageRoom)
    const int   WND_ENCHANT              = 168;   // g_NInterfaceResource: CNIFEnchantWnd
    const int   PANEL_INVENTORY          = 70;    // the inventory panel of the main popup
    const int   AREA_STORE               = 15;
    const int   AREA_STORAGE             = 19;
    const int   AREA_EXCHANGE            = 26;
    const int   AREA_INVENTORY           = 70;
    const int   AREA_COS                 = 122;
    const int   AREA_GUILD_STORAGE       = 145;
    // The pages of the old item store (CIFStore: 8 pages of 30 per shop tab) and of the pet inventory.
    const int   STORE_PAGES_PER_TAB      = 8;
    const int   STORE_SLOTS_PER_PAGE     = 30;
    const int   STORAGE_SLOTS_PER_PAGE   = 30;
    const int   COS_SLOTS_PER_PAGE       = 28;
    // CGWnd::SendCommandMessage code the gacha window answers (the slot was clicked).
    const int   CMD_GACHA_SLOT_CLICKED   = 200;
    // The interface state (CGInterface::m_set4FC) the pet command of the COS manager slot needs.
    const BYTE  STATE_COS_COMMAND        = 11;
    // The COS kind that buys the store's specialty goods.
    const BYTE  COS_TYPE_TRADE           = 1;

    // The system messages (CGInterface::ShowSystemMessage channel / text id).
    const int   SYSMSG_CHANNEL_ITEM      = 1;
    const int   SYSMSG_CHANNEL_PET       = 12;
    const int   SYSMSG_CANNOT_STORE      = 0x1843;
    const int   SYSMSG_COS_COMMAND_OFF   = 0x1845;
    const int   SYSMSG_PET_RIDING        = 0x4409;
    const int   SYSMSG_PET_CANNOT_SELL   = 0x440A;
    const int   SYSMSG_PET_NOT_EMPTY     = 0x440B;

    void ShowSlotMessage(int nChannel, int nTextId)
    {
        g_pCGInterface->ShowSystemMessage(nChannel, nTextId, kSystemMessageColor, 0, 1);
    }

    // Post the item repair failure wError to the current process's handlers.
    void PostRepairError(WORD wError)
    {
        CMsgStreamBuffer msg(MSG_REPAIR_RESULT);
        BYTE byResult = 2;
        msg.WriteBytes(&byResult, 1);
        msg.WriteBytes(&wError, 2);
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    }

    CIFWnd* FindInterfaceWnd(int nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    CNIFEnchantWnd* GetEnchantWnd()
    {
        return static_cast<CNIFEnchantWnd*>(g_NInterfaceResource.GetInterface(WND_ENCHANT));   // inlined 0x799580
    }
}


// 0x680FA0 (vslot 29, the left button released).
int CIFSlotWithHelp::StubReturnZero29(int nFlags, int x, int y)
{
    // --- a cursor mode is on ---
    if ( g_pCGInterface->m_nCursorOverride >= 0 )
    {
        // a socket slot (25) of the socket window (also inside a CIFSlotWithHelpEx) selects it
        CGWnd* pParent = GetParent();
        if ( pParent->IsExactKindOf(&g_CIFSlotWithHelpExRuntimeClass) )
            pParent = pParent->GetParent();
        if ( GetSlotKind() == 25 && pParent->IsExactKindOf(&g_CNIFSocketWndRuntimeClass) )
        {
            if ( GetEnchantWnd()->m_by7A0 == 1 )
                static_cast<CNIFSocketWnd*>(GetEnchantWnd()->m_pSocketWnd)->OnSocketSlotSelected(this);
            return 1;
        }

        // the item clicked: an equipment, inventory or avatar slot
        CSOItem* pTarget;
        if ( GetSlotKind() == SLOT_KIND_REUSE_ITEM_2 )
            pTarget = g_pCGInterface->GetMainPopup()->GetEquipment()->GetEquipSlotObject(GetSourceIndex());
        else if ( GetSlotKind() == SLOT_KIND_REUSE_ITEM )
            pTarget = g_pCGInterface->GetMainPopup()->GetInventory()->GetItemAt(GetSourceIndex());
        else if ( GetSlotKind() == SLOT_KIND_RENT_ITEM )
            pTarget = g_pCGInterface->GetMainPopup()->GetEquipment()->GetAvatarSlotItem(GetSourceIndex());
        else
            return 1;
        const int nSelected = g_pCGInterface->GetMainPopup()->GetInventory()->GetSelectedSlot();
        if ( !pTarget || !pTarget->m_bValid )
            return 1;

        const int nCursor = g_pCGInterface->m_nCursorOverride;
        if ( nCursor == CURSOR_SELECT_SLOT )
        {
            // the slot selection of a scroll: confirm the use on this slot
            if ( nSelected == -1 )
                return 0;
            CIFMessageBox* pBox = g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(
                g_pCGInterface, MSGBOX_SELECT_SLOT, MSGBOX_SELECT_SLOT_PARAM, g_dwLocalPlayerGID, LWString(L""));
            if ( pBox )
            {
                pBox->SetParam("1", nSelected);
                pBox->SetParam("2", GetSourceIndex());
                pBox->SetParam("3", GetSlotKind());
            }
            g_pCGInterface->SetCursor(-1);
            return 0;
        }
        if ( nCursor == CURSOR_REPAIR )
        {
            if ( !pTarget->GetRefObjData()->byCanRepair )
                return 1;
            if ( !pTarget->IsRepairable() )
            {
                PostRepairError(REPAIR_ERROR_CANNOT);
                return 1;
            }
            if ( (int)pTarget->GetDurability() >= pTarget->GetStats()->nDurability )
                return 1;
            g_pCGInterface->SendPetItemAction(1, GetSlotKind(), (BYTE)GetSourceIndex());
            return 0;
        }
        if ( nCursor == CURSOR_SOCKET_1 || nCursor == CURSOR_SOCKET_2 )
        {
            if ( CNIFEnchantWnd* pEnchant = GetEnchantWnd() )
                static_cast<CNIFSocketWnd*>(pEnchant->m_pSocketWnd)->CancelOperation();
            g_pCGInterface->SetCursor(-1);
            return 0;
        }
        if ( !BSAssertDialog(1507, "D:\\vss-od\\Silkroad\\Client\\client\\IFSlotWithHelp.cpp",
                             "What kind mode? I don't understand!") )
            __debugbreak();
        return 0;
    }

    // a gacha preview slot starts the draw (not while one runs)
    if ( GetSlotKind() == 140 )
    {
        if ( CIFGhaCha::IsDrawing() )
            return 0;
        m_b596 = 1;
        FindInterfaceWnd(WND_GACHA)->SendCommandMessage(CMD_GACHA_SLOT_CLICKED, (INT_PTR)this, 0);
    }

    if ( g_pCGInterface->GetMessageBoxManager()->HasMessageBoxes() || m_primaryTextureName.empty()
         || !m_bSlotEnabled )
        return 0;

    // --- Ctrl with the store open: the quick sale / purchase ---
    if ( GetKeyState(VK_CONTROL) < 0 && g_pCGInterface->m_by7B5 )
    {
        if ( GetSlotKind() == SLOT_KIND_REUSE_ITEM )
        {
            CSOItem* pItem = m_pItem;
            SItemRecord* pRecord = pItem->GetRefObjData();
            if ( pRecord->IsCashTypeId1_3() || CSOItem::IsRarity2Or6(pItem->GetRefObjData()) )
            {
                g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_STRGERR_CANT_QUICKSELL_CASHITEM"));
                return 1;
            }
            // a special item cannot be bought back: ask first
            SpecialItemIdSet& setSpecial = GetSpecialItemSet();
            if ( setSpecial.find(pItem->GetRefItemId()) != setSpecial.end() )
            {
                CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
                    g_pCGInterface, LWString(L""), LWString(L"UIIT_STT_CONFIRM_BOX"), 1, NULL);
                if ( pBox )
                {
                    wchar_t szText[256];
                    swprintf_s(szText, 256, Text(L"UIIT_MSG_CANNOT_BUYBACK_ITEM_SELL"),
                               Text(pItem->GetRefObjData()->strNameStrID));
                    const LWString strText(szText);
                    pBox->SetMessageText(strText, (DWORD)-1, 1);
                    pBox->SetParam("simple_msgbox_type", SIMPLE_MSGBOX_SELL_NO_BUYBACK);
                    pBox->SetParam("is_quick_sell", 1);
                    static_cast<CIFStoreForPackage*>(FindInterfaceWnd(WND_STORE))->SetPendingSellSlot(this);
                    pBox->AddToTopLevelList();
                    return 1;
                }
            }
            // sell the whole stack of an expendable, one piece else
            const int nQuantity = STypeID(pRecord->wTypeBits).IsExpendable() ? pItem->GetOverlapCount() : 1;
            g_pCGInterface->SendItemMovePacket(AREA_INVENTORY, GetSourceIndex(), AREA_STORE, -1, nQuantity, 0);
            return 1;
        }
        if ( GetSlotKind() == 15 )
        {
            // a slot of the old item store (CIFStore; window 15 is the package store in this client):
            // buy a full stack, the specialty goods into the trade pet
            CIFStore* pStore = static_cast<CIFStore*>(FindInterfaceWnd(WND_STORE));
            SItemRecord* pRecord = m_pItem->GetRefObjData();
            const int nStoreSlot = GetSourceIndex() + STORE_SLOTS_PER_PAGE
                * (pStore->m_nCurPage + STORE_PAGES_PER_TAB * pStore->m_anTabIds[pStore->m_nCurTab]);
            if ( m_pItem->GetRefObjData()->IsTypeId_3_3_8() )
            {
                if ( !g_pLocalPlayer->GetCosDataMgr()->IsCurrentCosType(COS_TYPE_TRADE) )
                {
                    g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_COS_CANNOT_BUY_SPECIALTY_TO_INVENTORY"));
                    return 1;
                }
                g_pCGInterface->SendItemMovePacket(AREA_STORE, nStoreSlot, AREA_COS, -1, pRecord->dwExt1C0, 0);
            }
            else
            {
                g_pCGInterface->SendItemMovePacket(AREA_STORE, nStoreSlot, AREA_INVENTORY, -1, pRecord->dwExt1C0, 0);
            }
            return 1;
        }
        if ( GetSlotKind() == AREA_COS )
        {
            // sell from the pet inventory
            CSOItem* pItem = m_pItem;
            CIFCOS* pCosWnd = static_cast<CIFCOS*>(FindInterfaceWnd(WND_COS));
            if ( !pCosWnd || !pCosWnd->IsInventoryWindowVisible() )
                return 1;
            CIFCOSInventory* pCosInventory = pCosWnd->GetInventoryWnd();
            g_pCGInterface->SendItemMovePacket(AREA_COS,
                GetSourceIndex() + COS_SLOTS_PER_PAGE * pCosInventory->GetCurrentPage(), AREA_STORE, -1,
                pItem->GetOverlapCount(), 0);
            return 1;
        }
        if ( GetSlotKind() == 39 )
        {
            // the pet of the COS manager: show its details for the sale
            if ( g_pCGInterface->m_set4FC.find(STATE_COS_COMMAND) == g_pCGInterface->m_set4FC.end() )
            {
                ShowSlotMessage(SYSMSG_CHANNEL_ITEM, SYSMSG_COS_COMMAND_OFF);
                SetAlpha(255);
                return 1;
            }
            const DWORD dwCosId = g_pLocalPlayer->GetCosDataMgr()->m_dwCurrentCosId;   // inlined 0x99DE40
            SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
            if ( g_pLocalPlayer->m_bMovementFrozen == 1 )
            {
                ShowSlotMessage(SYSMSG_CHANNEL_PET, SYSMSG_PET_RIDING);
                SetAlpha(255);
                return 1;
            }
            if ( !pCos )
                return 1;
            if ( !pCos->IsInventoryEmpty() )
            {
                ShowSlotMessage(SYSMSG_CHANNEL_PET, SYSMSG_PET_NOT_EMPTY);
                SetAlpha(255);
                return 1;
            }
            CIFWnd* pStatus = static_cast<CIFCOSManager*>(FindInterfaceWnd(WND_COS_MANAGER))->FindCOSWindowByCOSId(pCos->dwCosId);
            if ( pStatus )
            {
                SCharacterRecord* pChar = g_GlobalDataManager.GetCharacterData(pCos->dwRefId);
                if ( pChar && pChar->byCanSell )
                {
                    static_cast<CIFCOSStatus*>(pStatus)->ShowPetDetails();
                    return 1;
                }
            }
            ShowSlotMessage(SYSMSG_CHANNEL_PET, SYSMSG_PET_CANNOT_SELL);
            SetAlpha(255);
            return 1;
        }
    }

    // --- Shift on an inventory slot: split the stack ---
    if ( GetKeyState(VK_SHIFT) < 0 && GetSlotKind() == SLOT_KIND_REUSE_ITEM )
    {
        g_pCGInterface->GetMainPopup()->GetInventory()->OpenSplitStackDialog(GetSourceIndex());
        return 1;
    }

    // --- Alt: move the item to the open window ---
    if ( GetKeyState(VK_MENU) < 0 )
    {
        CSOItem* pItem = m_pItem;
        CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
        if ( !pItem || !pInventory )
            return 0;
        switch ( GetSlotKind() )
        {
        case SLOT_KIND_REUSE_ITEM:
        {
            // from the inventory: to the alchemy / socket page, the pet, the storage, the guild
            // storage or the exchange
            if ( CNIFEnchantWnd* pEnchant = GetEnchantWnd() )
            {
                CGWnd* pPage;
                if ( !pEnchant->m_by7A0 )
                    pPage = pEnchant->m_pTabWnd;
                else if ( pEnchant->m_by7A0 == 1 )
                    pPage = pEnchant->m_pSocketWnd;
                else
                    return 1;
                if ( pPage )
                    pPage->DefaultReject(this, 0, 0);
                return 1;
            }
            if ( g_pCGInterface->IsWndVisible(WND_COS) )
            {
                CIFCOS* pCosWnd = static_cast<CIFCOS*>(FindInterfaceWnd(WND_COS));
                if ( !pCosWnd || !pCosWnd->IsInventoryWindowVisible() )
                    return 1;
                DWORD dwCosId;
                SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(*pCosWnd->GetCosId(&dwCosId));
                CIFCOSInventory* pCosInventory = pCosWnd->GetInventoryWnd();
                if ( !pCos || !pCosInventory )
                    return 1;
                int nEmpty = pCos->FindEmptySlotInPage(pCosInventory->GetCurrentPage());
                if ( nEmpty == -1 )
                    nEmpty = 0;
                if ( pCosInventory->CanStoreItem(GetSlotObject()) != 1 )
                {
                    ShowSlotMessage(SYSMSG_CHANNEL_ITEM, SYSMSG_CANNOT_STORE);
                    return 1;
                }
                g_pCGInterface->SendItemMovePacket(AREA_INVENTORY, GetSourceIndex(), AREA_COS, nEmpty,
                                                   pItem->GetOverlapCount(), 0);
                return 1;
            }
            if ( g_pCGInterface->IsWndVisible(WND_STORAGE) )
            {
                CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(FindInterfaceWnd(WND_STORAGE));
                if ( !pStorage )
                    return 1;
                int nEmpty = pStorage->FindEmptySlot(pStorage->m_nCurTab);
                if ( nEmpty == -1 )
                    nEmpty = 0;
                if ( pStorage->CanStoreItem(GetSlotObject()) != 1 )
                {
                    ShowSlotMessage(SYSMSG_CHANNEL_ITEM, SYSMSG_CANNOT_STORE);
                    return 1;
                }
                g_pCGInterface->SendItemMovePacket(AREA_INVENTORY, GetSourceIndex(), AREA_STORAGE, nEmpty,
                                                   pItem->GetOverlapCount(), 0);
                return 1;
            }
            if ( g_pCGInterface->IsWndVisible(WND_GUILD_STORAGE) )
            {
                CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(FindInterfaceWnd(WND_GUILD_STORAGE));
                if ( !pStorage )
                    return 1;
                int nEmpty = pStorage->FindEmptySlot(pStorage->m_nCurTab);
                if ( nEmpty == -1 )
                    nEmpty = 0;
                g_pCGInterface->SendItemMovePacket(AREA_INVENTORY, GetSourceIndex(), AREA_GUILD_STORAGE, nEmpty,
                                                   pItem->GetOverlapCount(), 0);
                return 1;
            }
            if ( g_pCGInterface->IsWndVisible(WND_EXCHANGE) )
            {
                if ( CIFWnd* pExchange = FindInterfaceWnd(WND_EXCHANGE) )
                    pExchange->DefaultReject(this, 0, 0);
            }
            return 1;
        }
        case AREA_COS:
        {
            // from the pet inventory to the inventory
            if ( !g_pCGInterface->IsWndVisible(WND_MAIN_POPUP)
                 || !g_pCGInterface->GetMainPopup()->IsPanelShown(PANEL_INVENTORY) )
                return 1;
            CIFCOS* pCosWnd = static_cast<CIFCOS*>(FindInterfaceWnd(WND_COS));
            if ( !pCosWnd || !pCosWnd->IsInventoryWindowVisible() )
                return 1;
            CIFCOSInventory* pCosInventory = pCosWnd->GetInventoryWnd();
            int nEmpty = pInventory->FindFirstEmptySlotIndex();
            if ( pCosInventory && nEmpty == -1 )
                nEmpty = 0;
            g_pCGInterface->SendItemMovePacket(AREA_COS,
                GetSourceIndex() + COS_SLOTS_PER_PAGE * pCosInventory->GetCurrentPage(), AREA_INVENTORY, nEmpty,
                pItem->GetOverlapCount(), 0);
            return 1;
        }
        case AREA_STORAGE:
        case AREA_GUILD_STORAGE:
        {
            // from the (guild) storage to the inventory
            const int nWnd = GetSlotKind() == AREA_STORAGE ? WND_STORAGE : WND_GUILD_STORAGE;
            if ( !g_pCGInterface->IsWndVisible(WND_MAIN_POPUP)
                 || !g_pCGInterface->GetMainPopup()->IsPanelShown(PANEL_INVENTORY) )
                return 1;
            CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(FindInterfaceWnd(nWnd));
            if ( !pStorage || !g_pCGInterface->IsWndVisible(nWnd) )
                return 1;
            int nEmpty = pInventory->FindFirstEmptySlotIndex();
            if ( nEmpty == -1 )
                nEmpty = 0;
            g_pCGInterface->SendItemMovePacket(GetSlotKind(),
                GetSourceIndex() + STORAGE_SLOTS_PER_PAGE * pStorage->m_nCurTab, AREA_INVENTORY, nEmpty,
                pItem->GetOverlapCount(), 0);
            return 1;
        }
        case WND_ENCHANT:
        {
            // the item of the alchemy page back to the inventory
            CNIFEnchantWnd* pEnchant = GetEnchantWnd();
            if ( !pEnchant || pEnchant->m_by7A0 )
                return 1;
            CNIFAlchemyWnd* pAlchemy = pEnchant->m_pTabWnd;
            pInventory->FindFirstEmptySlotIndex();      // the result is not used
            if ( pAlchemy->m_bBusy == 1 )
                return 1;
            pAlchemy->OnItemUpdated(this);
            ClearSlot();
            SetAlpha(255);
            return 1;
        }
        case AREA_EXCHANGE:
        {
            // the own exchange offer back to the inventory (not when an offer is locked)
            if ( !g_pCGInterface->IsWndVisible(WND_EXCHANGE) )
                return 1;
            CIFExchange* pExchange = static_cast<CIFExchange*>(FindInterfaceWnd(WND_EXCHANGE));
            if ( pExchange->IsPartnerLocked() || pExchange->IsSelfLocked() )
                return 1;
            g_pCGInterface->SendItemMovePacket(AREA_EXCHANGE, GetSourceIndex(), AREA_INVENTORY, -1, 1, 0);
            return 1;
        }
        default:
            return 1;
        }
    }

    // --- a plain click (the slot kinds are the item area numbers) ---
    const DWORD dwKind = GetSlotKind();
    if ( dwKind == AREA_EXCHANGE || (dwKind == SLOT_KIND_REUSE_ITEM && g_pCGInterface->m_by508) )
    {
        // an inventory item with the exchange open is marked (dimmed) for the offer
        if ( dwKind == SLOT_KIND_REUSE_ITEM )
            AddToDimmedList(this);
        return 1;
    }
    if ( dwKind == WND_ENCHANT )
    {
        // the socket page marks the item while no socket operation runs
        CNIFEnchantWnd* pEnchant = GetEnchantWnd();
        if ( pEnchant->m_by7A0 == 1 )
        {
            CNIFSocketWnd* pSocket = static_cast<CNIFSocketWnd*>(pEnchant->m_pSocketWnd);
            if ( pSocket && !pSocket->m_bBusy )
                AddToDimmedList(this);
        }
        return 1;
    }
    if ( dwKind == SLOT_KIND_SKILL_2 )
    {
        // the skill is loaded (on demand) and its record looked up; nothing else happens
        g_GlobalDataManager.FindSkillDataOnDemand(GetHelpTargetId())->GetRecord();
        return 1;
    }
    if ( dwKind == 15 || dwKind == AREA_STORAGE || dwKind == SLOT_KIND_ITEM_167 )
        return 1;
    if ( dwKind == 39 )
        return 0;
    if ( dwKind == 188 )
        BubbleMessage(GetParent()->GetControlId(), 0, NULL, NULL);
    return 1;
}

// --- the requirement lines (AppendItemRequirements) ------------------------------------------------
namespace
{
    // SObjectDefinition::adwReqLevelType values: the character level, the job grades, the guild level
    // and the masteries (their mastery ids).
    const DWORD REQ_NONE           = (DWORD)-1;
    const DWORD REQ_LEVEL          = 1;
    const DWORD REQ_JOB_MERCHANT   = 2;
    const DWORD REQ_JOB_THIEF      = 3;
    const DWORD REQ_JOB_HUNTER     = 4;
    const DWORD REQ_GUILD_LEVEL    = 10;
    // The "any" values of the gender (dwExt1C4) and country requirements.
    const DWORD GENDER_ANY         = 2;
    const BYTE  COUNTRY_ANY        = 3;

    // The mastery requirements and their names.
    struct SMasteryReqKey
    {
        DWORD          dwMasteryId;
        const wchar_t* pszNameKey;
    };
    const SMasteryReqKey s_aMasteryReqKeys[] =
    {
        { 0x101, L"UIIT_STT_MASTERY_VI" },   { 0x102, L"UIIT_STT_MASTERY_HEUK" }, { 0x103, L"UIIT_STT_MASTERY_PA" },
        { 0x111, L"UIIT_STT_MASTERY_HAN" },  { 0x112, L"UIIT_STT_MASTERY_PUNG" }, { 0x113, L"UIIT_STT_MASTERY_HWA" },
        { 0x114, L"UIIT_STT_MASTERY_GI" },   { 0x201, L"UIIT_STT_WARRIOR" },      { 0x202, L"UIIT_STT_WIZARD" },
        { 0x203, L"UIIT_STT_ROG" },          { 0x204, L"UIIT_STT_WARLOCK" },      { 0x205, L"UIIT_STT_BARD" },
        { 0x206, L"UIIT_STT_CLERIC" },
    };

    // The job grade text keys (a %d for the grade) of the Chinese / European items.
    const wchar_t* JobGradeKeyFormat(DWORD dwReqType, BYTE byCountry)
    {
        const bool bEuropean = byCountry == 1;
        switch ( dwReqType )
        {
        case REQ_JOB_MERCHANT: return bEuropean ? L"UIIT_STT_CLASS_EU_MERCHANT_%d" : L"UIIT_STT_CLASS_MERCHANT_%d";
        case REQ_JOB_THIEF:    return bEuropean ? L"UIIT_STT_CLASS_EU_THIEF_%d"    : L"UIIT_STT_CLASS_THIEF_%d";
        default:               return bEuropean ? L"UIIT_STT_CLASS_EU_HUNTER_%d"   : L"UIIT_STT_CLASS_HUNTER_%d";
        }
    }

    // The fortress items whose use is limited to guild roles / places / times (3/3/3/6..9 and 11,
    // 3/3/1..2/10, 3/3/6/2, and 3/1/6/16 with the role line only).
    bool IsFortressUseItem(const STypeID& type)
    {
        if ( type.Bionic() || type.GetTID1() != 3 )
            return false;
        const BYTE byTid3 = type.GetTID3();
        const BYTE byTid4 = type.GetTID4();
        if ( type.GetTID2() == 3 )
            return (byTid3 == 3 && ((byTid4 >= 6 && byTid4 <= 9) || byTid4 == 11))
                || ((byTid3 == 1 || byTid3 == 2) && byTid4 == 10)
                || (byTid3 == 6 && byTid4 == 2);
        return type.GetTID2() == 1 && byTid3 == 6 && byTid4 == 16;
    }
    bool IsFortressGradeOnlyItem(const STypeID& type)
    {
        return !type.Bionic() && type.GetTID1() == 3 && type.GetTID2() == 1 && type.GetTID3() == 6
               && type.GetTID4() == 16;
    }

    // The guild role bits of a fortress item (Param5) and their names, in the line's order.
    const wchar_t* const s_apszFortressRoleKeys[] =
    {
        L"UIIT_STT_FORT_GUILD_COMMANDER",      L"UIIT_STT_FORT_GUILD_SUBCOMMANDER",
        L"UIIT_STT_FORT_GUILD_BATTLEMANAGER",  L"UIIT_STT_FORT_GUILD_PRODUCTMANAGER",
        L"UIIT_STT_FORT_GUILD_TRAINERMANAGER", L"UIIT_STT_FORT_GUILD_ENGINEER",
    };
    // The place (Param2) and time (Param3) bits of a fortress item.
    const DWORD FORT_PLACE_INSIDE   = 1;
    const DWORD FORT_PLACE_OUTSIDE  = 2;
    const DWORD FORT_TIME_WAR       = 1;
    const DWORD FORT_TIME_NOT_WAR   = 2;
}

// 0x67EEC0: the requirements of m_pItem: the level / job grade / guild level / mastery lines (red
// unless met), strength, intellect, gender and country (red when the player does not match), and the
// guild roles, places and times a fortress item may be used at. 1 when one of the strength /
// intellect / gender / country lines was added.
char CIFSlotWithHelp::AppendItemRequirements(CIFHelperBubbleWindow* pBubble)
{
    CSOItem* pItem = m_pItem;
    if ( !pItem || !g_pLocalPlayer )
        return 0;
    SCharacterRecord* pPlayerRecord = g_GlobalDataManager.GetCharacterData(g_pLocalPlayer->GetRefObjId());
    LWString strLine;
    wchar_t szLine[512];
    memset(szLine, 0, sizeof(szLine));
    const LWString strBlank(L" ");
    char bLineAdded = 0;
    if ( m_pItem->GetObjectFlags() != 1
         && !BSAssertDialog(6647, "D:\\vss-od\\Silkroad\\Client\\client\\IFSlotWithHelp.cpp",
                            "m_pObject->GetAttr() == AX_ATTR_SOBJECT_ITEM") )
        __debugbreak();

    SItemRecord* pRecord = pItem->GetRefObjData();
    // a blank line first when there is a requirement (not for an expendable)
    if ( pRecord->adwReqLevelType[0] != REQ_NONE || (int)pRecord->dwExt1C8 > 0 || (int)pRecord->dwExt1CC > 0
         || pRecord->dwExt1C4 != GENDER_ANY || pRecord->byCountry != COUNTRY_ANY )
    {
        const STypeID type(pRecord->wTypeBits);
        if ( type.Bionic() || type.GetTID1() != 3 || type.GetTID2() != 3 )
            pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
    }

    // the level / job / guild / mastery requirements: collected, then shown, each in the colour of its
    // own test (the original keeps one flag for all, so one met requirement turns every line white)
    LVector<LWString>::Type vecLines;
    LVector<BYTE>::Type vecMet;
    for ( int i = 0; i < 4; ++i )
    {
        const DWORD dwType = pRecord->adwReqLevelType[i];
        if ( dwType == REQ_NONE )
            continue;
        bool bMet = false;
        const int nLevel = (int)pRecord->adwReqLevel[i];
        if ( dwType == REQ_LEVEL )
        {
            swprintf_s(szLine, 512, L"%s %d", Text(L"PARAM_REQ_LV"), nLevel);
            if ( (int)g_pLocalPlayer->m_byLevel >= nLevel )
                bMet = true;
        }
        else if ( dwType == REQ_JOB_MERCHANT || dwType == REQ_JOB_THIEF || dwType == REQ_JOB_HUNTER )
        {
            if ( pRecord->byCountry == 0 || pRecord->byCountry == 1 )
            {
                wchar_t szKey[128];
                swprintf_s(szKey, 128, JobGradeKeyFormat(dwType, pRecord->byCountry), nLevel);
                swprintf_s(szLine, 512, L"%s: %s", Text(L"UIIT_STT_CHAR_JOBGRADE"), Text(szKey));
            }
            if ( (int)g_pLocalPlayer->GetJobLevel() >= nLevel )
                bMet = true;
        }
        else if ( dwType == REQ_GUILD_LEVEL )
        {
            swprintf_s(szLine, 512, L"%s %d", Text(L"UIIT_STT_GUILD_REQUIRE_LEVEL"), nLevel);
            if ( (int)g_charDependentData.GetGuild()->byLevel >= nLevel )
                bMet = true;
        }
        else
        {
            for ( int k = 0; k < _countof(s_aMasteryReqKeys); ++k )
            {
                if ( s_aMasteryReqKeys[k].dwMasteryId != dwType )
                    continue;
                swprintf_s(szLine, 512, L"%s: %s %s %d", Text(L"PARAM_MASTERY_LEVEL"),
                           Text(s_aMasteryReqKeys[k].pszNameKey), Text(L"PARAM_MASTERY"), nLevel);
                const SSkillListEntry* pMastery =
                    g_pCGInterface->GetMainPopup()->GetSkillWnd()->m_skillLists.FindMastery(dwType);
                if ( pMastery && (int)pMastery->byLevel >= nLevel )
                    bMet = true;
                break;
            }
        }
        strLine = szLine;
        if ( !strLine.empty() )
        {
            vecLines.push_back(strLine);
            vecMet.push_back(bMet ? 1 : 0);
            memset(szLine, 0, sizeof(szLine));
        }
    }
    for ( size_t nLine = 0; nLine < vecLines.size(); ++nLine )
        pBubble->AddTextLine(LWString(vecLines[nLine]), 0, vecMet[nLine] ? kColorWhite : kColorUnmet, 0, 1);
    vecLines.clear();

    // strength / intellect
    if ( pRecord->dwExt1C8 )
    {
        swprintf_s(szLine, 512, L"%s %d", Text(L"PARAM_STR"), pRecord->dwExt1C8);
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, (int)g_pLocalPlayer->m_wStrength < (int)pRecord->dwExt1C8 ? kColorUnmet
                                                                                                    : kColorWhite, 0, 1);
        bLineAdded = 1;
    }
    if ( pRecord->dwExt1CC )
    {
        // The intellect requirement (the original shows the strength one, dwExt1C8).
        swprintf_s(szLine, 512, L"%s %d", Text(L"PARAM_INT"), pRecord->dwExt1CC);
        strLine = szLine;
        pBubble->AddTextLine(strLine, 0, (int)g_pLocalPlayer->m_wIntellect < (int)pRecord->dwExt1CC ? kColorUnmet
                                                                                                     : kColorWhite, 0, 1);
        bLineAdded = 1;
    }

    // gender / country (a value the text does not know keeps the previous line's text)
    if ( pRecord->dwExt1C4 != GENDER_ANY )
    {
        const BYTE byPlayerGender = (BYTE)pPlayerRecord->dwExt1C4;
        if ( pRecord->dwExt1C4 == 0 )
            strLine.assign(*g_TextStringManager.GetText(L"UIO_NEWCHAR_CTL_FEMALE"), 0, LWString::npos);
        else if ( pRecord->dwExt1C4 == 1 )
            strLine.assign(*g_TextStringManager.GetText(L"UIO_NEWCHAR_CTL_MALE"), 0, LWString::npos);
        pBubble->AddTextLine(strLine, 0, byPlayerGender != pRecord->dwExt1C4 ? kColorUnmet : kColorWhite, 0, 1);
        bLineAdded = 1;
    }
    if ( pRecord->byCountry != COUNTRY_ANY )
    {
        const BYTE byPlayerCountry = pPlayerRecord->byCountry;
        if ( pRecord->byCountry == 0 )
            strLine.assign(*g_TextStringManager.GetText(L"UIO_NEWCHAR_CTL_CHINESE"), 0, LWString::npos);
        else if ( pRecord->byCountry == 1 )
            strLine.assign(*g_TextStringManager.GetText(L"UIO_NEWCHAR_CTL_EUROPEAN"), 0, LWString::npos);
        else if ( pRecord->byCountry == 2 )
            strLine.assign(*g_TextStringManager.GetText(L"UIO_NEWCHAR_CTL_ARABIAN"), 0, LWString::npos);
        pBubble->AddTextLine(strLine, 0, byPlayerCountry != pRecord->byCountry ? kColorUnmet : kColorWhite, 0, 1);
        bLineAdded = 1;
    }

    // a fortress item: the guild roles (Param5), places (Param2) and times (Param3) of its use
    const STypeID type(pRecord->wTypeBits);
    if ( IsFortressUseItem(type) )
    {
        pBubble->AddTextLine(strBlank, 0, 0, 0, 1);
        const DWORD dwRoles = pRecord->adwParamType[4];
        strLine.assign(*g_TextStringManager.GetText(L"UIIT_STT_ITEM_FORMAT_FORT_USEGRADE"), 0, LWString::npos);
        strLine.append(L": ", 2);
        if ( !dwRoles )
            strLine.append(*g_TextStringManager.GetText(L"UIIT_CTL_PARTYMATCH_PSEARCH_OBJECTALL"), 0, LWString::npos);
        for ( int nBit = 0; nBit < _countof(s_apszFortressRoleKeys); ++nBit )
        {
            if ( !(dwRoles & (1 << nBit)) )
                continue;
            if ( nBit )
                strLine.append(L", ", 2);
            strLine.append(*g_TextStringManager.GetText(s_apszFortressRoleKeys[nBit]), 0, LWString::npos);
        }
        const SGuildMember* pMember = g_charDependentData.FindGuildMemberByName(g_pLocalPlayer->GetCharName());
        DWORD dwColor = pMember && ((pMember->byAuthority & (BYTE)dwRoles) || !dwRoles) ? kColorWhite : kColorUnmet;
        pBubble->AddTextLine(strLine, 0, dwColor, 0, 1);

        if ( !IsFortressGradeOnlyItem(type) )
        {
            // the places; the colour of the role line stays for a place value without a known bit
            const DWORD dwPlaces = pRecord->adwParamType[1];
            strLine.assign(*g_TextStringManager.GetText(L"UIIT_STT_ITEM_FORMAT_FORT_USESPOT"), 0, LWString::npos);
            strLine.append(L": ", 2);
            if ( !dwPlaces )
            {
                strLine.append(*g_TextStringManager.GetText(L"UIIT_STT_QUEST_UNLIMITED"), 0, LWString::npos);
                dwColor = kColorWhite;
            }
            if ( dwPlaces & FORT_PLACE_INSIDE )
            {
                strLine.append(*g_TextStringManager.GetText(L"UIIT_STT_FORT_ITEMUSE_CONDITION_PLACE_FORTIN"), 0,
                               LWString::npos);
                dwColor = g_pLocalPlayer->QuerySiegeFortress() ? kColorWhite : kColorUnmet;
            }
            if ( dwPlaces & FORT_PLACE_OUTSIDE )
            {
                strLine.append(*g_TextStringManager.GetText(L"UIIT_STT_FORT_ITEMUSE_CONDITION_PLACE_FORTOUT"), 0,
                               LWString::npos);
                dwColor = g_pLocalPlayer->QuerySiegeFortress() ? kColorUnmet : kColorWhite;
            }
            pBubble->AddTextLine(strLine, 0, dwColor, 0, 1);

            // the times: during the guild's fortress war or outside it
            SGuildInfo* pGuild = g_charDependentData.GetGuild();
            const DWORD dwTimes = pRecord->adwParamType[2];
            strLine.assign(*g_TextStringManager.GetText(L"UIIT_STT_ITEM_FORMAT_FORT_USETIME"), 0, LWString::npos);
            strLine.append(L": ", 2);
            dwColor = kColorWhite;
            if ( !dwTimes )
                strLine.append(*g_TextStringManager.GetText(L"UIIT_STT_QUEST_UNLIMITED"), 0, LWString::npos);
            if ( dwTimes & FORT_TIME_WAR )
            {
                strLine.append(*g_TextStringManager.GetText(L"UIIT_STT_FORT_ITEMUSE_CONDITION_TIME_FORTPERIOD"), 0,
                               LWString::npos);
                if ( pGuild && !g_GlobalDataManager.IsFortressWarActive(pGuild->dwFortressId) )
                    dwColor = kColorUnmet;
            }
            if ( dwTimes & FORT_TIME_NOT_WAR )
            {
                strLine.append(*g_TextStringManager.GetText(L"UIIT_STT_FORT_ITEMUSE_CONDITION_TIME_NOTFORTPERIOD"), 0,
                               LWString::npos);
                if ( pGuild && g_GlobalDataManager.IsFortressWarActive(pGuild->dwFortressId) )
                    dwColor = kColorUnmet;
            }
            pBubble->AddTextLine(strLine, 0, dwColor, 0, 1);
        }
    }
    return bLineAdded;
}
