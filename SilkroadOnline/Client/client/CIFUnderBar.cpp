#include "CIFUnderBar.h"
#include "CIFCOSManager.h"
#include "CIFMainPopup.h"
#include "CIFEquipment.h"
#include "CIFInventory.h"
#include "CIFSlotWithHelp.h"
#include "CIFStatic.h"
#include "CGame.h"                              // g_Game, BeginNetRequest / SendNetMessage
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CICPlayer.h"                          // g_dwLocalPlayerGID
#include "CMessageBoxManager.h"
#include "CSOItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CSkillData.h"                    // SSkillRecord / CSkillData
#include "MsgStreamBuffer.h"
#include "SGWndRuntimeClass.h"
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SPendingQuickSlot.h"                  // g_pPendingQuickSlots / g_nPendingQuickSlotCount
#include "TypeID.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "BSLib/PoolStl.h"                      // LDeque / LWString
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIFExtQuickSlot.h"
#include <new>                                  // placement new
#include <stdlib.h>                             // free

// --- runtime-class record ---
// 0x00EEA538 (registered at 0xD6BE40): "CIFUnderBar", sizeof 0x484, base CIFWnd.
SGWndRuntimeClass g_CIFUnderBarRuntimeClass("CIFUnderBar", CIFUnderBar::CreateObject, CIFUnderBar::DestroyObject,
                                            &g_CIFWndRuntimeClass, sizeof(CIFUnderBar), 0);

// 0xDA4D3C: the CIFUnderBar message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFUnderBar, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CIFUnderBar::OnMainMenuClicked)     // 0x68C4A0
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CIFUnderBar::OnGuildClicked)        // 0x68C4B0
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CIFUnderBar::OnSystemMenuClicked)   // 0x68C4C0
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CIFUnderBar::OnItemMallClicked)     // 0x68D580
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFUnderBar::PrevQuickSlotPage)   // 0x68CAF0
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFUnderBar::NextQuickSlotPage)   // 0x68CB00
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char  kUnderBarSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\IFUnderBar.cpp";
    const WORD  kQuickSlotSaveOpcode = 0x7158;
    const DWORD kActionInvalid = 0x3ED;
    const int   kEquipSlotCount = 13;
    const int   kAvatarSlotCount = 5;
    const int   kMagicSkillOptionCount = 3;
    const int   kMsgBoxItemMall = 30;

    CIFInventory* GetInventoryWnd()
    {
        return g_pCGInterface->GetMainPopup()->GetInventory();
    }

    CIFEquipment* GetEquipmentWnd()
    {
        return static_cast<CIFEquipment*>(g_pCGInterface->GetMainPopup()->GetEquipment());
    }
}

// 0x68C420
CIFUnderBar::CIFUnderBar()   // : CIFWnd() (0x654520)
    : m_nPage(0),
      m_byReserved3A8(0),
      m_dwReserved3AC(0),
      m_byReserved3B0(0),
      m_bClearOnDragEnd(1),
      m_pScratchSlot(NULL)
{
}

// 0x68C480 (scalar deleting 0x68CAD0): ~CIFWnd (0x653720).
CIFUnderBar::~CIFUnderBar()
{
}

// 0x68CA60
CIFUnderBar* CIFUnderBar::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFUnderBar));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFUnderBar();
}

// 0x68C3F0
void CIFUnderBar::DestroyObject(CIFUnderBar* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFUnderBar();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x68C470)
void* CIFUnderBar::GetClassMetadataAddress()
{
    return &g_CIFUnderBarRuntimeClass;
}

// slot 1 (0x68CA50): the dword at record+0x0C (0xEEA544).
INT_PTR CIFUnderBar::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFUnderBarRuntimeClass.pParent;
}

// slot 3 (0x68C410)
void* CIFUnderBar::GetSharedDispatchMetadata()
{
    return &g_CIFUnderBarMessageMap;
}

// slot 10 (0x68D540): AL is the deletion request's return value.
char CIFUnderBar::OnCreate(int /*nParam*/)
{
    return (char)CGWnd::ScheduleWindowDelete(this);
}

// slot 11 (0x68D570)
char CIFUnderBar::OnDestroy()
{
    return 1;
}

// slot 12 (0x68C5F0)
void CIFUnderBar::UpdateChildrenAndOrder()
{
}

// slot 13 (0x68D980): EAX is left as it was in the original.
int CIFUnderBar::DispatchEnabledPhases()
{
    return 0;
}

// slot 19 (0x68C860)
void CIFUnderBar::OnWndMessage(const MSG* pMsg)
{
    CIFWnd::OnWndMessage(pMsg);
}

// slot 23 (0x68C850): EAX is left as it was in the original.
int CIFUnderBar::SetVisible(unsigned char /*bVisible*/)
{
    return 0;
}

// 0x68C4D0
void CIFUnderBar::SetQuickSlotPage(int nPage)
{
    if ( nPage < 0 )
        m_nPage = PAGE_COUNT - 1;
    else if ( nPage > PAGE_COUNT - 1 )
        m_nPage = 0;
    else
        m_nPage = nPage;
    m_pPageLabel->SetTextFormatted(L"F%d", m_nPage + 1);
    // (Slots 1 .. 40 are hidden; slots 41 .. 50 are never shown.)
    for ( int nIndex = 1; nIndex <= 40; ++nIndex )
        m_apSlots[nIndex]->SetVisible(0);
    const int nFirst = SLOTS_PER_PAGE * m_nPage + 1;
    for ( int nIndex = nFirst; nIndex < nFirst + SLOTS_PER_PAGE; ++nIndex )
        m_apSlots[nIndex]->SetVisible(1);
}

// 0x68C600
int CIFUnderBar::SetQuickSlotData(BYTE byIndex, BYTE bySubKind, DWORD dwData)
{
    if ( byIndex >= QUICKSLOT_COUNT )
        return 0;
    CIFSlotWithHelp* pSlot = m_apSlots[byIndex];
    pSlot->SetSubKind(bySubKind);
    switch ( bySubKind )
    {
    case 0:
        break;
    case CIFSlotWithHelp::SLOT_KIND_COS_COMMAND:
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
    case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
        pSlot->SetKindAndTarget(bySubKind, dwData);
        break;
    case CIFSlotWithHelp::SLOT_KIND_SKILL_2:
        if ( g_GlobalDataManager.GetSkillData(dwData) )
            pSlot->SetKindAndTarget(bySubKind, dwData);
        break;
    case CIFSlotWithHelp::SLOT_KIND_ACTION:
    {
        // The high byte is the help kind, the rest the action.
        const DWORD dwActionId = dwData & 0xFFFFFF;
        if ( dwActionId != kActionInvalid )
        {
            pSlot->SetHelpKind(dwData >> 24);
            pSlot->SetKindAndTarget(bySubKind, dwActionId);
        }
        break;
    }
    default:
        return 0;
    }
    return 1;
}

// 0x68C740
void CIFUnderBar::ApplyPendingQuickSlots()
{
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        if ( m_apSlots[i] )
            m_apSlots[i]->ClearSlot();
    }
    if ( !g_pPendingQuickSlots || !g_nPendingQuickSlotCount )
        return;
    for ( int i = 0; i < g_nPendingQuickSlotCount; ++i )
    {
        const SPendingQuickSlot& entry = g_pPendingQuickSlots[i];
        SetQuickSlotData(entry.byIndex, entry.bySubKind, entry.dwData);
    }
    if ( g_pPendingQuickSlots )
    {
        free(g_pPendingQuickSlots);
        g_pPendingQuickSlots = NULL;
    }
    g_nPendingQuickSlotCount = 0;
    if ( g_pCGInterface->GetExtQuickSlotWnd() )
        static_cast<CIFExtQuickSlot*>(g_pCGInterface->GetExtQuickSlotWnd())->ApplyOptions();
}

// 0x68C870
void CIFUnderBar::ShowQuickSlotHighlight(int nPageSlot)
{
    POINT pt;
    m_apSlots[nPageSlot + 1]->GetPosition(&pt);
    pt.x -= 4;
    pt.y -= 3;
    m_pActivationEffect->SetVisible(1);
    m_pActivationEffect->MoveToAlias(pt.x, pt.y);
    m_pActivationEffect->SetFadeMode(255, 0, 4.0f, 0.0f, 0);
}

// 0x68CAF0
void CIFUnderBar::PrevQuickSlotPage()
{
    SetQuickSlotPage(m_nPage - 1);
}

// 0x68CB00
void CIFUnderBar::NextQuickSlotPage()
{
    SetQuickSlotPage(m_nPage + 1);
}

// 0x68CB10
bool CIFUnderBar::CanUseQuickSlotItem(int nIndex)
{
    CIFInventory* pInventory = GetInventoryWnd();
    CIFSlotWithHelp* pSlot = m_apSlots[nIndex];
    if ( pSlot->m_primaryTextureName.empty() || pSlot->GetSubKind() != CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM
      || !pSlot->GetSlotObject() )
        return false;
    CSOItem* pItem = pInventory->GetItemAt(pSlot->GetSourceSlot());
    return STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_3_1or2();
}

// 0x68CB90
void CIFUnderBar::ActivateQuickSlot(int nIndex)
{
    CIFInventory* pInventory = GetInventoryWnd();
    CIFEquipment* pEquipment = GetEquipmentWnd();
    CIFSlotWithHelp* pSlot = m_apSlots[nIndex];
    if ( pSlot->m_primaryTextureName.empty() )
        return;

    switch ( pSlot->GetSubKind() )
    {
    case CIFSlotWithHelp::SLOT_KIND_SKILL:
    {
        // A skill of an equipment magic option: use it when the equipped item of the slot carries it.
        // (The item record of the slot-window kind is looked up and not used.)
        g_GlobalDataManager.GetItemData(pSlot->GetSlotWindowKind());
        CSOItem* pEquipItem = pEquipment->GetEquipSlotObject(pSlot->GetSourceSlot());
        for ( int nOption = 0; nOption < kMagicSkillOptionCount; ++nOption )
        {
            CSOItem::SMagicOptionSlot* pOption = pEquipItem->GetMagicOptionSlot(nOption);
            if ( pOption->dwId && pOption->dwId != (DWORD)-1 && pOption->dwValue == pSlot->GetHelpTargetId() )
            {
                g_InterfaceNetSender.RequestActionOnTarget(pOption->dwValue, 0);
                return;
            }
        }
        break;
    }

    case CIFSlotWithHelp::SLOT_KIND_COS_COMMAND:
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl((BYTE)pSlot->GetHelpTargetId(), 0xFF);
        break;

    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
    {
        if ( !pSlot->GetSlotObject() )
            break;
        CSOItem* pItem = pInventory->GetItemAt(pSlot->GetSourceSlot());
        if ( !pItem->IsValid() || !pItem->IsSameItem(&pSlot->m_slotItem) || CGWnd::s_pDragWindow )
            break;
        const STypeID type(pItem->GetRefObjData()->wTypeBits);
        if ( (type.IsExpendable() && !type.IsTypeId_3_3_4()) || type.IsCosItem() )
        {
            pInventory->GetSlotWnd(pSlot->GetSourceSlot())->ActivateInventoryItem();
        }
        else
        {
            // Equipment: dropped on the equipment window (unless a pending action blocks it).
            CIFSlotWithHelp* pInventorySlot = pInventory->GetSlotWnd(pSlot->GetSourceSlot());
            if ( g_pCGInterface->m_set4FC.empty() )
            {
                CGWnd::SetDragWindow(pInventorySlot);
                pEquipment->DefaultReject(pInventorySlot, 0, 0);
                CGWnd::SetDragWindow(NULL);
            }
        }
        break;
    }

    case CIFSlotWithHelp::SLOT_KIND_SKILL_2:
        // (not in the start-up mission)
        if ( !g_Game.m_settings.bForceWindowed )   // 0x4F9C50 (inline)
            g_InterfaceNetSender.RequestActionOnTarget(pSlot->GetHelpTargetId(), 1);
        break;

    case CIFSlotWithHelp::SLOT_KIND_ACTION:
        g_pCGInterface->OnHotkeyCommand(pSlot->GetHelpKind(), pSlot->GetHelpTargetId());
        break;
    }
}

// 0x68CE70
void CIFUnderBar::ActivatePageQuickSlot(int nIndex)
{
    bool bOnPage = false;
    if ( nIndex <= SLOTS_PER_PAGE )
    {
        if ( !nIndex )
        {
            ActivateQuickSlot(0);
            return;
        }
        nIndex += SLOTS_PER_PAGE * m_nPage;
        bOnPage = true;
    }
    if ( nIndex && bOnPage )
        ShowQuickSlotHighlight((nIndex - 1) % SLOTS_PER_PAGE);
    ActivateQuickSlot(nIndex);
}

// 0x68CEC0: a skill slot of kind 25 is not handled (the save error assert).
void CIFUnderBar::SaveQuickSlot(BYTE byIndex)
{
    if ( byIndex >= QUICKSLOT_COUNT
      && !BSAssertDialog(1004, kUnderBarSourceFile, "byIndexSot < MAX_QUICKSLOT") )
        __debugbreak();
    CIFSlotWithHelp* pSlot = m_apSlots[byIndex];
    const BYTE bySubKind = (BYTE)pSlot->GetSubKind();
    DWORD dwData = 0;
    switch ( bySubKind )
    {
    case 0:
        break;
    case CIFSlotWithHelp::SLOT_KIND_COS_COMMAND:
    case CIFSlotWithHelp::SLOT_KIND_SKILL_2:
        dwData = pSlot->GetHelpTargetId();
        break;
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
        if ( pSlot->GetSourceSlot() >= 0 && pSlot->GetSourceSlot() < GetInventoryWnd()->GetItemListSize() )
            dwData = pSlot->GetSourceSlot();
        break;
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
        if ( pSlot->GetSourceSlot() >= 0 && pSlot->GetSourceSlot() < kEquipSlotCount )
            dwData = pSlot->GetSourceSlot();
        break;
    case CIFSlotWithHelp::SLOT_KIND_ACTION:
        dwData = ((DWORD)pSlot->GetHelpKind() << 24) | pSlot->GetHelpTargetId();
        break;
    case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
        if ( pSlot->GetSourceSlot() >= 0 && pSlot->GetSourceSlot() < kAvatarSlotCount )
            dwData = pSlot->GetSourceSlot();
        break;
    default:
        if ( !BSAssertDialog(1049, kUnderBarSourceFile, "QuickSlotData Save Error") )
            __debugbreak();
        return;
    }
    if ( !BeginNetRequest(kQuickSlotSaveOpcode, FALSE) )
        return;
    // {1, slot, kind, data}
    CMsgStreamBuffer msg(kQuickSlotSaveOpcode);
    const BYTE byOne = 1;
    msg.WriteBytes(&byOne, 1);
    msg.WriteBytes(&byIndex, 1);
    msg.WriteBytes(&bySubKind, 1);
    msg.WriteBytes(&dwData, 4);
    SendNetMessage(&msg);
}

// slot 26 (0x68D140)
void CIFUnderBar::OnDragEnd(INT_PTR nParam)
{
    if ( !m_bClearOnDragEnd )
    {
        m_bClearOnDragEnd = 1;
        return;
    }
    CIFSlotWithHelp* pSlot = reinterpret_cast<CIFSlotWithHelp*>(nParam);
    if ( pSlot )
    {
        pSlot->ClearSlot();
        SaveQuickSlot((BYTE)pSlot->m_nSourceIndex);
    }
    g_pCGInterface->GetUnderMenuBar();   // 0x777F10: the lookup, then an empty call on it
}

// 0x68D200
void CIFUnderBar::UpdateSkillQuickSlots(DWORD dwSkillId, char bLevelUp)
{
    SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
    if ( bLevelUp )
    {
        // The slots of the previous level take the new one.
        if ( pSkill->byBasicLevel != 1 )
        {
            CSkillData* pPrevious = g_GlobalDataManager.FindSkillInGroupByLevel(pSkill->dwGroupID,
                                                                               (BYTE)(pSkill->byBasicLevel - 1));
            const DWORD dwPreviousId = pPrevious->GetRecord()->dwID;
            for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
            {
                CIFSlotWithHelp* pSlot = m_apSlots[i];
                if ( pSlot->GetSubKind() == CIFSlotWithHelp::SLOT_KIND_SKILL_2 && pSlot->GetHelpTargetId() == dwPreviousId )
                {
                    pSlot->SetHelpTarget(dwSkillId);
                    pSlot->SetPrimaryTextureName(pSkill->strUIIconFile, 0, 0);
                    SaveQuickSlot((BYTE)i);
                }
            }
        }
    }
    else
    {
        // The skill itself is cleared; another level of its line takes this one.
        for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
        {
            CIFSlotWithHelp* pSlot = m_apSlots[i];
            if ( pSlot->GetSubKind() != CIFSlotWithHelp::SLOT_KIND_SKILL_2 )
                continue;
            const SSkillRecord* pShown = g_GlobalDataManager.GetSkillData(pSlot->GetHelpTargetId());
            if ( pSkill->dwID == pShown->dwID )
            {
                pSlot->ClearSlot();
                SaveQuickSlot((BYTE)i);
            }
            else if ( pSkill->dwGroupID == pShown->dwGroupID )
            {
                pSlot->SetHelpTarget(dwSkillId);
                pSlot->SetPrimaryTextureName(pSkill->strUIIconFile, 0, 0);
                SaveQuickSlot((BYTE)i);
            }
        }
    }
    g_pCGInterface->GetUnderMenuBar();   // 0x777F10
}

// 0x68D3A0
void CIFUnderBar::UpdateItemQuickSlots(int nInventorySlot, DWORD dwRefItemId, char bSearch)
{
    CIFInventory* pInventory = GetInventoryWnd();
    int nFound = -1;
    CSOItem* pFound = NULL;
    if ( !bSearch )
    {
        CSOItem* pItem = pInventory->GetItemAt(nInventorySlot);
        if ( pItem->IsValid() && pItem->GetRefItemId() == dwRefItemId && pItem->IsValid() )
        {
            nFound = nInventorySlot;
            pFound = pItem;
        }
    }
    else
    {
        for ( int nSlot = 0; nSlot < pInventory->GetItemListSize(); ++nSlot )
        {
            CSOItem* pItem = pInventory->GetItemAt(nSlot);
            if ( pItem->IsValid() && pItem->GetRefItemId() == dwRefItemId && pItem->IsValid() )
            {
                nFound = nSlot;
                pFound = pItem;
                break;
            }
        }
    }

    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = m_apSlots[i];
        if ( pSlot->GetSubKind() != CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM || pSlot->GetSourceSlot() != nInventorySlot
          || !pSlot->GetSlotObject() )
            continue;
        if ( nFound == -1 )
        {
            pSlot->ClearSlot();
        }
        else
        {
            pSlot->SetSlotObject(pFound);
            pSlot->SetSourceSlot(nFound);
            pSlot->SetPrimaryTextureName(pFound->GetRefObjData()->strAssocFileIcon, 0, 0);
            pSlot->m_slotItem.SetRefItemId(pFound->GetRefItemId());
            g_pCGInterface->GetUnderMenuBar();   // 0x777F10
        }
        SaveQuickSlot((BYTE)i);
    }
}

// 0x68D580
void CIFUnderBar::OnItemMallClicked()
{
    if ( !g_pCGInterface->GetNewItemMallWnd()
      && !g_pCGInterface->GetMessageBoxManager()->HasMessageBox(kMsgBoxItemMall) )
        g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, kMsgBoxItemMall, 0,
                                                                 g_dwLocalPlayerGID, LWString(L""));
}

// 0x68D870
void CIFUnderBar::SetStatusText(int nMode)
{
    LWString strTooltip(L"");
    if ( nMode == 0 )
        strTooltip = *g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_100");
    else if ( nMode == 1 )
        strTooltip = *g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_50");
    else if ( nMode == 2 )
        strTooltip = *g_TextStringManager.GetText(L"UIIT_MSG_VIETNAM_MRSYSTEM_TOOLTIP_0");
    m_resource.FindValueByKey(CONTROL_MODE_ICON, true)->SetTooltipText(&strTooltip);
    m_resource.FindValueByKey(CONTROL_MODE_ICON, true)->AddStyle(CIFWnd::STYLE_TOOLTIP);
}

// 0x68D990
void CIFUnderBar::RemapQuickSlots(BYTE byOldKind, BYTE byOldSlot, BYTE byNewKind, BYTE byNewSlot, char bUseNewSlot)
{
    CIFEquipment* pEquipment = GetEquipmentWnd();
    const BYTE byNewSlotArg = byNewSlot;
    // An avatar slot (kind 78) is looked up by its equipped slot.
    if ( byOldKind == CIFSlotWithHelp::SLOT_KIND_RENT_ITEM )
    {
        CIFSlotWithHelp* pEquipped = pEquipment->FindMatchingEquippedSlot(byOldSlot);
        if ( pEquipped )
            byOldSlot = (BYTE)pEquipped->GetSourceIndex();
    }

    // The slots on the new place, remembered before the old ones move there.
    LDeque<BYTE>::Type dqOnNewPlace;
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = m_apSlots[i];
        if ( (BYTE)pSlot->GetSubKind() != byNewKind )
            continue;
        if ( byNewKind == CIFSlotWithHelp::SLOT_KIND_RENT_ITEM )
        {
            CIFSlotWithHelp* pEquipped = pEquipment->FindMatchingEquippedSlot(byNewSlotArg);
            if ( pEquipped )
                byNewSlot = (BYTE)pEquipped->GetSourceIndex();
        }
        if ( (BYTE)pSlot->GetSourceSlot() == byNewSlot )
            dqOnNewPlace.push_back((BYTE)i);
    }
    if ( byNewKind == CIFSlotWithHelp::SLOT_KIND_RENT_ITEM )
        byNewSlot = byNewSlotArg;

    // The slots on the old place move to the new one (or are cleared).
    for ( int i = 0; i < QUICKSLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = m_apSlots[i];
        if ( (BYTE)pSlot->GetSubKind() != byOldKind || (BYTE)pSlot->GetSourceSlot() != byOldSlot )
            continue;
        if ( byNewKind )
        {
            pSlot->SetSubKind(byNewKind);
            pSlot->SetSourceSlot(byNewSlot);
            CIFSlotWithHelp* pSource;
            switch ( byNewKind )
            {
            case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
                pSource = GetInventoryWnd()->GetSlotWnd(byNewSlot);
                break;
            case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
                pSource = GetEquipmentWnd()->GetEquipSlotWnd(byNewSlot);
                break;
            case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
                pSource = GetEquipmentWnd()->FindMatchingEquippedSlot(byNewSlot);
                break;
            default:
                continue;   // (not saved)
            }
            pSlot->CopyFromSlot(pSource);
        }
        else
        {
            pSlot->ClearSlot();
        }
        SaveQuickSlot((BYTE)i);
    }

    // The slots that were on the new place take the old one.
    while ( !dqOnNewPlace.empty() )
    {
        const BYTE byIndex = dqOnNewPlace.front();
        dqOnNewPlace.pop_front();
        CIFSlotWithHelp* pSlot = m_apSlots[byIndex];
        pSlot->SetSubKind(byOldKind);
        pSlot->SetSourceSlot(byOldSlot);
        const BYTE bySourceSlot = bUseNewSlot ? byNewSlot : byOldSlot;
        switch ( byOldKind )
        {
        case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
            pSlot->CopyFromSlot(GetInventoryWnd()->GetSlotWnd(bySourceSlot));
            SaveQuickSlot(byIndex);
            break;
        case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
            pSlot->CopyFromSlot(GetEquipmentWnd()->GetEquipSlotWnd(bySourceSlot));
            SaveQuickSlot(byIndex);
            break;
        case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
            pSlot->CopyFromSlot(GetEquipmentWnd()->FindMatchingEquippedSlot(bySourceSlot));
            SaveQuickSlot(byIndex);
            break;
        }
    }
}

// slot 28 (0x68DD10)
char CIFUnderBar::DefaultReject(CGWnd* pSource, INT_PTR nTarget, int /*nDepth*/)
{
    CIFSlotWithHelp* pFrom = static_cast<CIFSlotWithHelp*>(pSource);
    CIFSlotWithHelp* pTo = reinterpret_cast<CIFSlotWithHelp*>(nTarget);
    m_bClearOnDragEnd = 0;
    if ( !pTo || pFrom == pTo )
        return 1;
    m_bClearOnDragEnd = 1;

    switch ( pFrom->GetSlotKind() )
    {
    case CIFSlotWithHelp::SLOT_KIND_QUICKBAR:
        // Two quick-bar slots swap through the scratch slot.
        m_bClearOnDragEnd = 0;
        m_pScratchSlot->SetUnderbarSlotItem(pTo);
        pTo->SetUnderbarSlotItem(pFrom);
        pFrom->ClearSlot();
        CGWnd::SetDragWindow(NULL);
        pFrom->SetUnderbarSlotItem(m_pScratchSlot);
        pTo->ShowTooltip();
        g_pCGInterface->GetUnderMenuBar();   // 0x777F10
        SaveQuickSlot((BYTE)pFrom->m_nSourceIndex);
        SaveQuickSlot((BYTE)pTo->m_nSourceIndex);
        break;

    case CIFSlotWithHelp::SLOT_KIND_SKILL:
        // A skill of the skill window (not saved).
        pTo->SetSlotObject(pFrom->GetSlotObject());
        pTo->SetPrimaryTextureName(pFrom->m_primaryTextureName, 0, 0);
        pTo->SetHelpTarget(pFrom->GetHelpTargetId());
        pTo->SetSlotWindowKind(pFrom->GetSlotWindowKind());
        pTo->SetSubKind(CIFSlotWithHelp::SLOT_KIND_SKILL);
        pTo->SetSourceSlot(pFrom->GetSourceIndex());
        break;

    case CIFSlotWithHelp::SLOT_KIND_COS_COMMAND:
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM:
    case CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2:
    case CIFSlotWithHelp::SLOT_KIND_SKILL_2:
    case CIFSlotWithHelp::SLOT_KIND_ACTION:
    case CIFSlotWithHelp::SLOT_KIND_RENT_ITEM:
    {
        const DWORD dwKind = pFrom->GetSlotKind();
        if ( dwKind == CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM || dwKind == CIFSlotWithHelp::SLOT_KIND_REUSE_ITEM_2
          || dwKind == CIFSlotWithHelp::SLOT_KIND_RENT_ITEM )
        {
            // An item: the slot shows it and keeps a copy of it.
            CSOItem item;
            item = *pFrom->GetSlotObject();
            item.SetQuantity(pFrom->GetSlotObject()->GetOverlapCount());
            item.SetRefItemId(pFrom->GetSlotObject()->GetRefItemId());
            pTo->SetSlotObject(pFrom->GetSlotObject());
            pTo->m_slotItem = item;
            pTo->m_slotItem.SetRefItemId(item.GetRefItemId());
            pTo->SetSourceSlot(pFrom->GetSourceIndex());
        }
        pTo->SetPrimaryTextureName(pFrom->m_primaryTextureName, 0, 0);
        {
            LWString strEmpty(L"");
            pTo->SetTooltipText(&strEmpty);
            if ( dwKind == CIFSlotWithHelp::SLOT_KIND_COS_COMMAND || dwKind == CIFSlotWithHelp::SLOT_KIND_ACTION )
            {
                pTo->SetSlotObject(NULL);
                pTo->SetTooltipText(&pFrom->m_wstrTooltip);   // 0x652DC0 (inline)
            }
            else if ( dwKind == CIFSlotWithHelp::SLOT_KIND_SKILL_2 )
            {
                pTo->SetSlotObject(NULL);
            }
            pTo->SetSubKind(pFrom->GetSlotKind());
            pTo->SetHelpTarget(pFrom->GetHelpTargetId());
            pTo->SetHelpKind(pFrom->GetHelpKind());
            pTo->ShowTooltip();
        }
        SaveQuickSlot((BYTE)pTo->m_nSourceIndex);
        g_pCGInterface->GetUnderMenuBar();   // 0x777F10
        break;
    }
    }
    return 1;
}

// 0x68C4A0
void CIFUnderBar::OnMainMenuClicked()
{
    g_pCGInterface->ToggleMainPopupWnd();
}

// 0x68C4B0
void CIFUnderBar::OnGuildClicked()
{
    g_pCGInterface->ToggleGuildWindow();
}

// 0x68C4C0
void CIFUnderBar::OnSystemMenuClicked()
{
    g_pCGInterface->ToggleSystemMenu();
}
