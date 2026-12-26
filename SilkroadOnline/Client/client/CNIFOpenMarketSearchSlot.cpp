#include "CNIFOpenMarketSearchSlot.h"
#include "CNIFOpenMarketSearchWnd.h"            // RegisterSlot
#include "CNIFOpenMarketBalanceWnd.h"           // GetGoldAmountColor
#include "CIFSlotWithHelp.h"                    // the hosted item slot
#include "CIFSlotWithHelpEx.h"                // CIFSlotWithHelpEx host of the item slot
#include "CControler.h"                         // g_pControler (the mouse position)
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "StringConvert.h"                      // MultiToLWString / WideToLString
#include "client/MsgStreamBuffer.h"             // CMsgStreamBuffer
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9138 (registered at 0xD69220): "CNIFOpenMarketSearchSlot", sizeof 0x5B8, base CNIFSlot.
SGWndRuntimeClass g_CNIFOpenMarketSearchSlotRuntimeClass("CNIFOpenMarketSearchSlot",
                                                         CNIFOpenMarketSearchSlot::CreateObject,
                                                         CNIFOpenMarketSearchSlot::DestroyObject,
                                                         &g_CNIFSlotRuntimeClass,
                                                         sizeof(CNIFOpenMarketSearchSlot), 0);

// 0xD95808: the CNIFOpenMarketSearchSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketSearchSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketSearchSlot::OnBindControls)   // 0x5F3760
    MSGMAP_ENTRY(0x1, 0x0, 21, 21, MSGSIG_V, CNIFOpenMarketSearchSlot::OnDetailsClicked)                // 0x5F5870
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const char* const s_szBar         = "interface\\ifcommon\\com_bar01_left.ddj";
    const char* const s_szBarSelected = "interface\\ifcommon\\com_bar01select_left.ddj";

    const DWORD SLOT_KIND_MARKET = 15;
    const DWORD SUB_KIND_MARKET  = 190;

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }
}

// 0x5F4920
CNIFOpenMarketSearchSlot::CNIFOpenMarketSearchSlot()   // : CNIFSlot() (0x47F770)
    : m_pItemSlotHost(NULL)
    , m_pDetailsButton(NULL)
    , m_pEntry(NULL)
    , m_bHasEntry(0)
    , m_bSelected(0)
{
}

// 0x5F44D0: the embedded entry (0x5E9D40), then ~CNIFSlot (0x47F7C0).
CNIFOpenMarketSearchSlot::~CNIFOpenMarketSearchSlot()
{
}

// 0x5F4B30
CNIFOpenMarketSearchSlot* CNIFOpenMarketSearchSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketSearchSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketSearchSlot();
}

// 0x5F36C0
void CNIFOpenMarketSearchSlot::DestroyObject(CNIFOpenMarketSearchSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketSearchSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5F4540)
void* CNIFOpenMarketSearchSlot::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketSearchSlotRuntimeClass;
}

// slot 1 (0x5F4560): the dword at record+0x0C (0xEE9144).
INT_PTR CNIFOpenMarketSearchSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketSearchSlotRuntimeClass.pParent;
}

// slot 3 (0x5F3740)
void* CNIFOpenMarketSearchSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketSearchSlotMessageMap;
}

// slot 10 (0x5F3750)
char CNIFOpenMarketSearchSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 19 (0x5F3E10)
void CNIFOpenMarketSearchSlot::OnWndMessage(const MSG* /*pMsg*/)
{
    if ( m_bHasEntry )
        m_pDetailsButton->SetVisible(IsMouseOverItem() ? 1 : 0);
}

// 0x5F3760
int CNIFOpenMarketSearchSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pItemSlotHost = static_cast<CIFSlotWithHelpEx*>(FindChildById(CONTROL_ITEM_SLOT));
    m_pItemSlotHost->m_pSlot->SetFlag64(0);
    static_cast<CNIFOpenMarketSearchWnd*>(GetParent()->GetParent())->RegisterSlot(this);
    m_pDetailsButton = ChildWnd(this, CONTROL_DETAILS);
    m_pDetailsButton->SetVisible(0);
    return 0;
}

// 0x5F5870
void CNIFOpenMarketSearchSlot::OnDetailsClicked()
{
    if ( !m_bHasEntry )
    {
        m_pDetailsButton->SetVisible(0);
        return;
    }
    BYTE byKind = 1;
    LWString strSellerWide = MultiToLWString(m_pEntry->strSellerName);
    LString strSeller = WideToLString(strSellerWide);
    if ( BeginNetRequest(OPCODE_ITEM_DETAILS, FALSE) )
    {
        CMsgStreamBuffer msg((WORD)OPCODE_ITEM_DETAILS);
        msg.BeginWrite();
        msg.WriteBytes(&byKind, 1);
        msg.WriteString(strSeller.c_str());
        msg.WriteBytes(&m_pEntry->dwId, 4);
        msg.WriteBytes(&m_pEntry->dwRefItemId, 4);
        msg.BeginRead();
        SendNetMessage(&msg);
    }
}

// 0x5F3CF0
bool CNIFOpenMarketSearchSlot::IsMouseOverItem()
{
    if ( !m_bHasEntry )
        return false;
    RECT rcItem;
    RECT rcButton;
    reinterpret_cast<CNIFWnd*>(m_pItemSlotHost)->GetRect(&rcItem);   // the host is a CNIFWnd
    m_pDetailsButton->GetRect(&rcButton);
    POINT ptMouse = { g_pControler->m_nMouseX, g_pControler->m_nMouseY };
    return IsPointInRect(&ptMouse, &rcItem) || IsPointInRect(&ptMouse, &rcButton);
}

// 0x5F4C80
void CNIFOpenMarketSearchSlot::SetEntry(SMarketEntry* pEntry)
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

    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    pSlot->SetSlotObjectFromValue(&m_pEntry->item);
    pSlot->m_bSlotEnabled = 1;
    pSlot->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
    pSlot->AddStyle(0x80);
    pSlot->SetSlotKind(SLOT_KIND_MARKET);
    pSlot->SetSubKind(SUB_KIND_MARKET);
    m_bHasEntry = 1;
}

// 0x5F5690
bool CNIFOpenMarketSearchSlot::SetSelected(BYTE bSelected)
{
    if ( !m_bHasEntry )
        return false;
    m_bSelected = bSelected;
    ChildWnd(this, CONTROL_BAR)->SetPrimaryTextureName(LString(bSelected ? s_szBarSelected : s_szBar), 0, 0);
    return true;
}

// 0x5F5710
void CNIFOpenMarketSearchSlot::ClearEntry()
{
    m_bHasEntry = 0;
    m_bSelected = 0;
    ChildWnd(this, CONTROL_NUMBER)->SetText(L"");
    ChildWnd(this, CONTROL_LEVEL)->SetText(L"");
    ChildWnd(this, CONTROL_ITEM_NAME)->SetText(L"");
    ChildWnd(this, CONTROL_QUANTITY)->SetText(L"");
    ChildWnd(this, CONTROL_PRICE)->SetText(L"");
    ChildWnd(this, CONTROL_BAR)->SetPrimaryTextureName(LString(s_szBar), 0, 0);

    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    pSlot->SetSlotObject(NULL);
    pSlot->m_slotItem.SetRefItemId(0);
    pSlot->SetPrimaryTextureName(LString(""), 0, 0);
    m_pDetailsButton->SetVisible(0);
    m_pEntry = NULL;
}
