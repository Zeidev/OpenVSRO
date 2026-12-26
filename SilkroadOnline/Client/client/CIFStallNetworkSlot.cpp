#include "CIFStallNetworkSlot.h"
#include "CIFSlotWithHelp.h"                    // the item slot
#include "Data/CItemData.h"                     // SItemRecord::strAssocFileIcon
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAD30 (registered at 0xD6CE70): "CIFStallNetworkSlot", sizeof 0x5C0, base CIFSlot.
SGWndRuntimeClass g_CIFStallNetworkSlotRuntimeClass("CIFStallNetworkSlot", CIFStallNetworkSlot::CreateObject,
                                                    CIFStallNetworkSlot::DestroyObject, &g_CIFSlotRuntimeClass,
                                                    sizeof(CIFStallNetworkSlot), 0);

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
// 0x5D3DF0 (CNIFOpenMarketBalanceWnd.cpp): the colour of a gold amount (by its size).
extern DWORD GetGoldAmountColor(__int64 n64Gold);

namespace
{
    const char* const s_szLayout      = "resinfo\\ifstallnetworkslot.txt";
    const char* const s_szBar         = "interface\\ifcommon\\com_bar01_";
    const char* const s_szBarSelected = "interface\\ifcommon\\com_bar01select_";

    const DWORD SLOT_KIND_STALL_NETWORK = 15;
    const DWORD SUB_KIND_STALL_NETWORK  = 150;
    const DWORD COLOR_NAME              = 0xFFFFFFFF;
    const DWORD COLOR_NAME_UNREPAIRABLE = 0xFFFF4A4A;
}

// 0x6CA780
CIFStallNetworkSlot::CIFStallNetworkSlot()   // : CIFSlot() (0x64D490)
    : m_pEntry(NULL)
    , m_bHasEntry(0)
    , m_bSelected(0)
{
}

// 0x6CA830: the embedded entry (0x6BEB50), then ~CIFSlot (0x64D4C0).
CIFStallNetworkSlot::~CIFStallNetworkSlot()
{
}

// 0x6CA8A0
CIFStallNetworkSlot* CIFStallNetworkSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFStallNetworkSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFStallNetworkSlot();
}

// 0x6CA580
void CIFStallNetworkSlot::DestroyObject(CIFStallNetworkSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFStallNetworkSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6CA800)
void* CIFStallNetworkSlot::GetClassMetadataAddress()
{
    return &g_CIFStallNetworkSlotRuntimeClass;
}

// slot 1 (0x6CA820): the dword at record+0x0C (0xEEAD3C).
INT_PTR CIFStallNetworkSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFStallNetworkSlotRuntimeClass.pParent;
}

// slot 10 (0x6CB2D0)
char CIFStallNetworkSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pItemSlot = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ITEM_SLOT, true));
    m_pItemSlot->SetFlag64(0);
    return 1;
}

// 0x6CADA0
void CIFStallNetworkSlot::SetEntry(SStallNetworkEntry* pEntry)
{
    wchar_t szText[128];
    m_pEntry = pEntry;

    swprintf_s(szText, 128, L"%d", m_pEntry->dwRowNumber);
    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetText(szText);
    m_resource.FindValueByKey(CONTROL_ITEM_NAME, true)->SetText(m_pEntry->strItemName.c_str());
    swprintf_s(szText, 128, L"%d", m_pEntry->wQuantity);
    m_resource.FindValueByKey(CONTROL_QUANTITY, true)->SetText(szText);
    swprintf_s(szText, 128, L"%d", m_pEntry->byExtraValue);
    m_resource.FindValueByKey(CONTROL_EXTRA, true)->SetText(szText);
    {
        LWString strPrice;
        FormatInt64Grouped(&strPrice, m_pEntry->n64Price, 3, NULL);
        m_resource.FindValueByKey(CONTROL_PRICE, true)->SetText(strPrice.c_str());
    }
    m_resource.FindValueByKey(CONTROL_PRICE, true)->FontTexture().SetAllColorSlots(GetGoldAmountColor(m_pEntry->n64Price));

    // (The original builds a tooltip item copy here - the quantity and the item id - and drops it.)
    CSOItem previewItem;
    previewItem.SetQuantity(m_pEntry->dwPreviewQuantity);
    previewItem.SetRefItemId(m_pEntry->item.GetRefItemId());

    m_pItemSlot->m_slotItem.SetRefItemId(m_pEntry->item.GetRefItemId());
    m_pItemSlot->SetSlotObject(&pEntry->item);
    m_pItemSlot->SetPrimaryTextureName(m_pEntry->item.GetRefObjData()->strAssocFileIcon, 0, 0);
    m_pItemSlot->SetSlotKind(SLOT_KIND_STALL_NETWORK);
    m_pItemSlot->SetSubKind(SUB_KIND_STALL_NETWORK);

    DWORD dwNameColor = m_pEntry->item.IsRepairable() ? COLOR_NAME : COLOR_NAME_UNREPAIRABLE;
    m_resource.FindValueByKey(CONTROL_ITEM_NAME, true)->FontTexture().SetAllColorSlots(dwNameColor);
    m_bHasEntry = 1;
}

// 0x6CB340
bool CIFStallNetworkSlot::SetSelected(BYTE bSelected)
{
    if ( !m_bHasEntry )
        return false;
    m_bSelected = bSelected;
    m_resource.FindValueByKey(CONTROL_BAR, true)->SetPrimaryTextureName(LString(bSelected ? s_szBarSelected : s_szBar),
                                                                         0, 0);
    return true;
}

// 0x6CB3D0
void CIFStallNetworkSlot::ClearEntry()
{
    m_bHasEntry = 0;
    m_bSelected = 0;
    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_ITEM_NAME, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_QUANTITY, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_EXTRA, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_PRICE, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_BAR, true)->SetPrimaryTextureName(LString(s_szBar), 0, 0);

    m_pItemSlot->SetSlotObject(NULL);
    m_pItemSlot->m_slotItem.SetRefItemId(0);
    m_pItemSlot->SetPrimaryTextureName(LString(""), 0, 0);
}
