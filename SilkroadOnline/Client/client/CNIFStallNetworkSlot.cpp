#include "CNIFStallNetworkSlot.h"
#include "CNIFStallNetwork.h"                   // RegisterSlot
#include "CIFSlotWithHelp.h"                    // the hosted item slot
#include "CIFSlotWithHelpEx.h"                // CIFSlotWithHelpEx host of the item slot
#include "Data/CItemData.h"                     // SItemRecord::strAssocFileIcon
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAD10 (registered at 0xD6CDF0): "CNIFStallNetworkSlot", sizeof 0x598, base CNIFSlot.
SGWndRuntimeClass g_CNIFStallNetworkSlotRuntimeClass("CNIFStallNetworkSlot", CNIFStallNetworkSlot::CreateObject,
                                                     CNIFStallNetworkSlot::DestroyObject, &g_CNIFSlotRuntimeClass,
                                                     sizeof(CNIFStallNetworkSlot), 0);

// 0xDA8538: the CNIFStallNetworkSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFStallNetworkSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFStallNetworkSlot::OnBindControls)   // 0x6CA5C0
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase
// 0x5D3DF0 (CNIFOpenMarketBalanceWnd.cpp): the colour of a gold amount (by its size).
extern DWORD GetGoldAmountColor(__int64 n64Gold);

namespace
{
    const char* const s_szBar         = "interface\\ifcommon\\com_bar01_left.ddj";
    const char* const s_szBarSelected = "interface\\ifcommon\\com_bar01select_left.ddj";

    const DWORD SLOT_KIND_STALL_NETWORK = 15;
    const DWORD SUB_KIND_STALL_NETWORK  = 150;
    const DWORD COLOR_NAME              = 0xFFFFFFFF;
    const DWORD COLOR_NAME_UNREPAIRABLE = 0xFFFF4A4A;

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }
}

// 0x6CA910
CNIFStallNetworkSlot::CNIFStallNetworkSlot()   // : CNIFSlot() (0x47F770)
    : m_pEntry(NULL)
    , m_bHasEntry(0)
    , m_bSelected(0)
{
}

// 0x6CA6E0: the embedded entry (0x6BEB50), then ~CNIFSlot (0x47F7C0).
CNIFStallNetworkSlot::~CNIFStallNetworkSlot()
{
}

// 0x6CA9D0
CNIFStallNetworkSlot* CNIFStallNetworkSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFStallNetworkSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFStallNetworkSlot();
}

// 0x6CA560
void CNIFStallNetworkSlot::DestroyObject(CNIFStallNetworkSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFStallNetworkSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6CA750)
void* CNIFStallNetworkSlot::GetClassMetadataAddress()
{
    return &g_CNIFStallNetworkSlotRuntimeClass;
}

// slot 1 (0x6CA770): the dword at record+0x0C (0xEEAD1C).
INT_PTR CNIFStallNetworkSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFStallNetworkSlotRuntimeClass.pParent;
}

// slot 3 (0x6CA5A0)
void* CNIFStallNetworkSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFStallNetworkSlotMessageMap;
}

// slot 10 (0x6CA5B0)
char CNIFStallNetworkSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x6CA5C0
int CNIFStallNetworkSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pItemSlotHost = static_cast<CIFSlotWithHelpEx*>(FindChildById(CONTROL_ITEM_SLOT));
    m_pItemSlotHost->m_pSlot->SetFlag64(0);
    static_cast<CNIFStallNetwork*>(GetParent())->RegisterSlot(this);
    return 0;
}

// 0x6CAA40
void CNIFStallNetworkSlot::SetEntry(SStallNetworkEntry* pEntry)
{
    wchar_t szText[128];
    m_pEntry = pEntry;

    swprintf_s(szText, 128, L"%d", m_pEntry->dwRowNumber);
    ChildWnd(this, CONTROL_NUMBER)->SetText(szText);
    ChildWnd(this, CONTROL_ITEM_NAME)->SetText(m_pEntry->strItemName.c_str());
    swprintf_s(szText, 128, L"%d", m_pEntry->wQuantity);
    ChildWnd(this, CONTROL_QUANTITY)->SetText(szText);
    swprintf_s(szText, 128, L"%d", m_pEntry->byExtraValue);
    ChildWnd(this, CONTROL_EXTRA)->SetText(szText);
    {
        LWString strPrice;
        FormatInt64Grouped(&strPrice, m_pEntry->n64Price, 3, NULL);
        ChildWnd(this, CONTROL_PRICE)->SetText(strPrice.c_str());
    }
    ChildWnd(this, CONTROL_PRICE)->m_font.SetAllColorSlots(GetGoldAmountColor(m_pEntry->n64Price));

    // (The original builds a tooltip item copy here - the quantity and the item id - and drops it.)
    CSOItem previewItem;
    previewItem.SetQuantity(m_pEntry->dwPreviewQuantity);
    previewItem.SetRefItemId(m_pEntry->item.GetRefItemId());

    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    pSlot->m_slotItem.SetRefItemId(m_pEntry->item.GetRefItemId());
    pSlot->SetSlotObject(&pEntry->item);
    pSlot->SetPrimaryTextureName(m_pEntry->item.GetRefObjData()->strAssocFileIcon, 0, 0);
    pSlot->SetSlotKind(SLOT_KIND_STALL_NETWORK);
    pSlot->SetSubKind(SUB_KIND_STALL_NETWORK);

    DWORD dwNameColor = m_pEntry->item.IsRepairable() ? COLOR_NAME : COLOR_NAME_UNREPAIRABLE;
    ChildWnd(this, CONTROL_ITEM_NAME)->m_font.SetAllColorSlots(dwNameColor);
    m_bHasEntry = 1;
}

// 0x6CB110
bool CNIFStallNetworkSlot::SetSelected(BYTE bSelected)
{
    if ( !m_bHasEntry )
        return false;
    m_bSelected = bSelected;
    ChildWnd(this, CONTROL_BAR)->SetPrimaryTextureName(LString(bSelected ? s_szBarSelected : s_szBar), 0, 0);
    return true;
}

// 0x6CB190
void CNIFStallNetworkSlot::ClearEntry()
{
    m_bHasEntry = 0;
    m_bSelected = 0;
    ChildWnd(this, CONTROL_NUMBER)->SetText(L"");
    ChildWnd(this, CONTROL_ITEM_NAME)->SetText(L"");
    ChildWnd(this, CONTROL_QUANTITY)->SetText(L"");
    ChildWnd(this, CONTROL_EXTRA)->SetText(L"");
    ChildWnd(this, CONTROL_PRICE)->SetText(L"");
    ChildWnd(this, CONTROL_BAR)->SetPrimaryTextureName(LString(s_szBar), 0, 0);

    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    pSlot->SetSlotObject(NULL);
    pSlot->m_slotItem.SetRefItemId(0);
    pSlot->SetPrimaryTextureName(LString(""), 0, 0);
}
