#include "CIFStallSlot.h"
#include "CIFSlotWithHelp.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CSOItem.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAD50 (registered at 0xD6CEA0): "CIFStallSlot", sizeof 0x3A0, base CIFWnd.
SGWndRuntimeClass g_CIFStallSlotRuntimeClass("CIFStallSlot", CIFStallSlot::CreateObject,
                                             CIFStallSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFStallSlot), 0);

// 0xDA87B4: the CIFStallSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFStallSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CIFStallSlot::OnPriceButtonClicked)   // 0x6CB820
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
// 0x5D3DF0 (CNIFOpenMarketBalanceWnd.cpp): the colour of a gold amount (by its size).
extern DWORD GetGoldAmountColor(__int64 n64Gold);

namespace
{
    const char* const s_szLayout      = "resinfo\\ifstallslot.txt";
    const char* const s_szFilledSlot  = "interface\\stall\\stl_slot_02.ddj";
    const char* const s_szEmptySlot   = "interface\\stall\\stl_slot_05.ddj";

    const DWORD SLOT_KIND_STALL       = 33;
    const DWORD COLOR_NAME            = 0xFFFFFFFF;
    const DWORD COLOR_NAME_BROKEN     = 0xFFFF4A4A;   // an item that cannot be repaired

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x6CB550: the controls and the row number are left as they are.
CIFStallSlot::CIFStallSlot()   // : CIFWnd() (0x654520)
    : m_nSlotIndex(0),
      m_bHasItem(0),
      m_pItemSlot(NULL),
      m_pName(NULL),
      m_pQuantityText(NULL),
      m_pPriceText(NULL),
      m_pPriceButton(NULL),
      m_byInventorySlot(0),
      m_n64Price(0),
      m_dwQuantity(0)
{
}

// 0x6CB5A0 (scalar deleting 0x6CB800)
CIFStallSlot::~CIFStallSlot()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x6CB790
CIFStallSlot* CIFStallSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStallSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStallSlot();
}

// 0x6CB520
void CIFStallSlot::DestroyObject(CIFStallSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStallSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6CB590)
void* CIFStallSlot::GetClassMetadataAddress()
{
    return &g_CIFStallSlotRuntimeClass;
}

// slot 1 (0x6CB780): the dword at record+0x0C (0xEEAD5C).
INT_PTR CIFStallSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStallSlotRuntimeClass.pParent;
}

// slot 3 (0x6CB540)
void* CIFStallSlot::GetSharedDispatchMetadata()
{
    return &g_CIFStallSlotMessageMap;
}

// slot 28 (0x6CB5C0)
char CIFStallSlot::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int nDepth)
{
    return GetParent()->DefaultReject(pSource, (INT_PTR)this, nDepth + 1);
}

// slot 10 (0x6CB9C0)
char CIFStallSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPriceButton  = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_BUTTON, true));
    m_pItemSlot     = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ITEM, true));
    m_pName         = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pQuantityText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_QUANTITY, true));
    m_pPriceText    = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PRICE, true));
    m_pItemSlot->SetSlotKind(SLOT_KIND_STALL);
    m_pItemSlot->SetSlotState(1);
    const LWString strTooltip(Text(L"UIIT_STT_TOGGLE_STORE_PRICE_CHANGE"));
    m_pPriceButton->SetTooltipText(&strTooltip);
    return 1;
}

// 0x6CB610
void CIFStallSlot::TakeItemFromSlot(CIFSlotWithHelp* pSource)
{
    m_byInventorySlot = (BYTE)pSource->GetSourceIndex();
    m_pItemSlot->CopyFromSlot(pSource);
}

// 0x6CB690
DWORD CIFStallSlot::GetItemRefId() const
{
    if ( CSOItem* pItem = m_pItemSlot->GetSlotObject() )
        return pItem->GetRefItemId();
    return 0;
}

// 0x6CB6C0
void CIFStallSlot::SetSlotIndex(int nIndex)
{
    m_nSlotIndex = nIndex;
    m_pItemSlot->m_nSourceIndex = nIndex;   // 0x6667D0
}

// 0x6CB6E0
void CIFStallSlot::SetButtonState(BYTE byState)
{
    switch ( byState )
    {
    case BUTTON_DISABLED:
        m_pPriceButton->SetVisible(1);
        m_pPriceButton->SetEnabled(false);
        m_pPriceButton->RemoveStyle(STYLE_TOOLTIP);
        break;
    case BUTTON_ENABLED:
        m_pPriceButton->SetVisible(1);
        m_pPriceButton->SetEnabled(true);
        m_pPriceButton->AddStyle(STYLE_TOOLTIP);
        break;
    case BUTTON_HIDDEN:
        m_pPriceButton->SetVisible(0);
        break;
    }
}

// 0x6CB820
void CIFStallSlot::OnPriceButtonClicked()
{
    CGWnd::s_pMessageSender = NULL;
    BubbleMessage(GetControlId(), 0, NULL, NULL);
}

// 0x6CB850
void CIFStallSlot::SetQuantity(DWORD dwQuantity)
{
    m_dwQuantity = dwQuantity;
    m_pQuantityText->SetTextFormatted(L"%d %s", dwQuantity, Text(L"UIIT_STT_UNIT"));
}

// 0x6CB8A0
void CIFStallSlot::SetPrice(__int64 n64Price)
{
    m_n64Price = n64Price;
    LWString strGold;
    FormatInt64Grouped(&strGold, GetPrice(), 3, NULL);
    m_pPriceText->SetTextFormatted(L"%s %s", strGold.c_str(), Text(L"UIIT_STT_GOLD"));
    m_pPriceText->FontTexture().SetAllColorSlots(GetGoldAmountColor(m_n64Price));
}

// 0x6CBB20
void CIFStallSlot::RefreshDisplay()
{
    CSOItem* pItem = m_pItemSlot->GetSlotObject();
    if ( pItem )
    {
        m_pItemSlot->SetVisible(1);
        m_pName->SetVisible(1);
        m_pQuantityText->SetVisible(1);
        m_pPriceText->SetVisible(1);
        m_pQuantityText->SetTextFormatted(L"%d %s", GetQuantity(), Text(L"UIIT_STT_UNIT"));
        SetPrice(GetPrice());
        m_pName->SetTextFormatted(L"%s", g_TextStringManager.GetText(pItem->GetRefObjData()->strNameStrID)->c_str());
        m_pName->FontTexture().SetAllColorSlots(pItem->IsRepairable() ? COLOR_NAME : COLOR_NAME_BROKEN);
        if ( !m_pPriceButton->IsEnabled() )
        {
            SetPrimaryTextureName(LString(s_szFilledSlot), 0, 0);
            m_pPriceButton->SetEnabled(true);
            m_pPriceButton->AddStyle(STYLE_TOOLTIP);
        }
        m_bHasItem = 1;
    }
    else
    {
        m_pItemSlot->SetVisible(0);
        m_pName->SetVisible(0);
        m_pQuantityText->SetVisible(0);
        m_pPriceText->SetVisible(0);
        if ( m_pPriceButton->IsEnabled() )
        {
            SetPrimaryTextureName(LString(s_szEmptySlot), 0, 0);
            m_pPriceButton->SetEnabled(false);
            m_pPriceButton->RemoveStyle(STYLE_TOOLTIP);
        }
        m_bHasItem = 0;
    }
}

// 0x6CBD40
void CIFStallSlot::Clear()
{
    m_byInventorySlot = 0xFF;
    SetHasItem(0);
    m_pName->SetText(L"");
    m_pItemSlot->SetPrimaryTextureName(LString(), 0, 0);
    m_pItemSlot->SetSlotObject(NULL);
    m_pQuantityText->SetText(L"");
    m_pPriceText->SetText(L"");
    m_pName->SetVisible(0);
    m_pItemSlot->SetVisible(0);
    m_pQuantityText->SetVisible(0);
    m_pPriceText->SetVisible(0);
    m_n64Price   = 0;
    m_dwQuantity = 0;
    SetButtonState(BUTTON_HIDDEN);
    if ( !m_pPriceButton->IsVisible() )
        SetPrimaryTextureName(LString(s_szEmptySlot), 0, 0);
}

// 0x6CBE70
void CIFStallSlot::CopyFrom(CIFStallSlot* pOther)
{
    m_pItemSlot->CopyFromSlot(pOther->GetItemSlot());
    m_byInventorySlot = pOther->GetInventorySlot();
    m_n64Price        = pOther->GetPrice();
    m_dwQuantity      = pOther->GetQuantity();
    RefreshDisplay();
}

// 0x6CBEC0
void CIFStallSlot::SetItem(const CSOItem* pItem)
{
    m_pItemSlot->SetSlotObjectFromValue(pItem);
    if ( pItem->IsValid() )
    {
        if ( !m_pPriceButton->IsVisible() )
        {
            SetPrimaryTextureName(LString(s_szFilledSlot), 0, 0);
            m_pPriceButton->SetEnabled(true);
            m_pPriceButton->AddStyle(STYLE_TOOLTIP);
        }
    }
    else if ( m_pPriceButton->IsVisible() )
    {
        SetPrimaryTextureName(LString(s_szEmptySlot), 0, 0);
        m_pPriceButton->SetEnabled(false);
        m_pPriceButton->RemoveStyle(STYLE_TOOLTIP);
    }
}
