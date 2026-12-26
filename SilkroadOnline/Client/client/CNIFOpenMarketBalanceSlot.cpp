#include "CNIFOpenMarketBalanceSlot.h"
#include "CNIFOpenMarketBalanceWnd.h"           // RegisterSlot, GetGoldAmountColor
#include "CIFSlotWithHelp.h"                    // the hosted item slot
#include "CIFSlotWithHelpEx.h"                // CIFSlotWithHelpEx host of the item slot
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9178 (registered at 0xD69360): "CNIFOpenMarketBalanceSlot", sizeof 0x5B8, base CNIFSlot.
SGWndRuntimeClass g_CNIFOpenMarketBalanceSlotRuntimeClass("CNIFOpenMarketBalanceSlot",
                                                          CNIFOpenMarketBalanceSlot::CreateObject,
                                                          CNIFOpenMarketBalanceSlot::DestroyObject,
                                                          &g_CNIFSlotRuntimeClass,
                                                          sizeof(CNIFOpenMarketBalanceSlot), 0);

// 0xD95818: the CNIFOpenMarketBalanceSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketBalanceSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketBalanceSlot::OnBindControls)   // 0x5F3A70
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const char* const s_szBar = "interface\\ifcommon\\com_bar01_left.ddj";

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }
}

// 0x5F4A90
CNIFOpenMarketBalanceSlot::CNIFOpenMarketBalanceSlot()   // : CNIFSlot() (0x47F770)
    : m_pEntry(NULL)
    , m_bHasEntry(0)
    , m_bSelected(0)
{
}

// 0x5F4880: the embedded entry (0x5CE870), then ~CNIFSlot (0x47F7C0).
CNIFOpenMarketBalanceSlot::~CNIFOpenMarketBalanceSlot()
{
}

// 0x5F4C10
CNIFOpenMarketBalanceSlot* CNIFOpenMarketBalanceSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketBalanceSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketBalanceSlot();
}

// 0x5F3700
void CNIFOpenMarketBalanceSlot::DestroyObject(CNIFOpenMarketBalanceSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketBalanceSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5F48F0)
void* CNIFOpenMarketBalanceSlot::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketBalanceSlotRuntimeClass;
}

// slot 1 (0x5F4910): the dword at record+0x0C (0xEE9184).
INT_PTR CNIFOpenMarketBalanceSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketBalanceSlotRuntimeClass.pParent;
}

// slot 3 (0x5F3A50)
void* CNIFOpenMarketBalanceSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketBalanceSlotMessageMap;
}

// slot 10 (0x5F3A60)
char CNIFOpenMarketBalanceSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x5F3A70
int CNIFOpenMarketBalanceSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pItemSlotHost = static_cast<CIFSlotWithHelpEx*>(FindChildById(CONTROL_ITEM_SLOT));
    m_pItemSlotHost->m_pSlot->SetFlag64(0);
    static_cast<CNIFOpenMarketBalanceWnd*>(GetParent()->GetParent())->RegisterSlot(this);
    return 0;
}

// 0x5F53D0
void CNIFOpenMarketBalanceSlot::SetEntry(SMarketEntry* pEntry)
{
    wchar_t szText[128];
    m_pEntry = pEntry;
    SItemRecord* pRecord = g_GlobalDataManager.GetItemData(pEntry->dwRefItemId);

    swprintf_s(szText, 128, L"%d", m_pEntry->dwRowNumber);
    ChildWnd(this, CONTROL_NUMBER)->SetText(szText);
    swprintf_s(szText, 128, L"%s", g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());
    ChildWnd(this, CONTROL_ITEM_NAME)->SetText(szText);
    swprintf_s(szText, 128, L"%d", m_pEntry->dwQuantity);
    ChildWnd(this, CONTROL_QUANTITY)->SetText(szText);
    swprintf_s(szText, 128, L"%d", pRecord->adwReqLevel[0]);
    ChildWnd(this, CONTROL_LEVEL)->SetText(szText);
    {
        LWString strPrice;
        FormatInt64Grouped(&strPrice, m_pEntry->n64Price, 3, NULL);
        ChildWnd(this, CONTROL_PRICE)->SetText(strPrice.c_str());
    }
    ChildWnd(this, CONTROL_PRICE)->m_font.SetAllColorSlots(GetGoldAmountColor(m_pEntry->n64Price));
    ChildWnd(this, CONTROL_STATE)->SetText(g_TextStringManager.GetText(L"UIIT_STT_FORT_SMITH_COMPLETE")->c_str());

    m_pItemSlotHost->m_pSlot->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
    m_bHasEntry = 1;
}

// 0x5F5DE0
void CNIFOpenMarketBalanceSlot::ClearEntry()
{
    m_bHasEntry = 0;
    m_bSelected = 0;
    ChildWnd(this, CONTROL_NUMBER)->SetText(L"");
    ChildWnd(this, CONTROL_LEVEL)->SetText(L"");
    ChildWnd(this, CONTROL_ITEM_NAME)->SetText(L"");
    ChildWnd(this, CONTROL_QUANTITY)->SetText(L"");
    ChildWnd(this, CONTROL_PRICE)->SetText(L"");
    ChildWnd(this, CONTROL_STATE)->SetText(L"");
    ChildWnd(this, CONTROL_BAR)->SetPrimaryTextureName(LString(s_szBar), 0, 0);

    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    pSlot->SetSlotObject(NULL);
    pSlot->m_slotItem.SetRefItemId(0);
    pSlot->SetPrimaryTextureName(LString(""), 0, 0);
}
