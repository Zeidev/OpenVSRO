#include "CNIFOpenMarketRegistrationSlot.h"
#include "CNIFOpenMarketRegistrationWnd.h"      // RegisterSlot
#include "CNIFOpenMarketBalanceWnd.h"           // GetGoldAmountColor
#include "CNIFStatic.h"
#include "CIFSlotWithHelp.h"                    // the hosted item slot
#include "CControler.h"                         // g_pControler (the mouse position)
#include "CGame.h"                              // g_Game.GetCurrentServerTime, BeginNetRequest / SendNetMessage
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "client/MsgStreamBuffer.h"             // CMsgStreamBuffer
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset
#include <time.h>                               // _mktime32
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9158 (registered at 0xD692B0): "CNIFOpenMarketRegistrationSlot", sizeof 0x5E8, base CNIFSlot.
SGWndRuntimeClass g_CNIFOpenMarketRegistrationSlotRuntimeClass("CNIFOpenMarketRegistrationSlot",
                                                               CNIFOpenMarketRegistrationSlot::CreateObject,
                                                               CNIFOpenMarketRegistrationSlot::DestroyObject,
                                                               &g_CNIFSlotRuntimeClass,
                                                               sizeof(CNIFOpenMarketRegistrationSlot), 0);

// 0xD95810: the CNIFOpenMarketRegistrationSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketRegistrationSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketRegistrationSlot::OnBindControls)   // 0x5F37F0
    MSGMAP_ENTRY(0x1, 0x0, 21, 21, MSGSIG_V, CNIFOpenMarketRegistrationSlot::OnDetailsClicked)                // 0x5F4710
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const char* const s_szBar         = "interface\\ifcommon\\com_bar01_left.ddj";
    const char* const s_szBarSelected = "interface\\ifcommon\\com_bar01select_left.ddj";

    const DWORD SLOT_KIND_MARKET          = 15;
    const DWORD SUB_KIND_MARKET           = 190;
    const DWORD COLOR_NAME                = 0xFFFFFFFF;
    const DWORD COLOR_NAME_UNREPAIRABLE   = 0xFFFF4A4A;
    const BYTE  NO_SOURCE_SLOT            = 0xFF;
    const int   SECONDS_PER_DAY           = 86400;
    const int   SECONDS_PER_HOUR          = 3600;

    enum EEntryState
    {
        STATE_ON_SALE   = 0,
        STATE_SOLD      = 1,
        STATE_EXPIRED   = 2,
    };

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }
}

// 0x5F49D0
CNIFOpenMarketRegistrationSlot::CNIFOpenMarketRegistrationSlot()   // : CNIFSlot() (0x47F770)
    : m_pDetailsButton(NULL)
    , m_pEntry(NULL)
    , m_bHasWaitingItem(0)
    , m_bHasEntry(0)
    , m_bSelected(0)
    , m_n64Price(0)
    , m_dwQuantity(0)
{
}

// 0x5F4570: the embedded entry (0x5CE920), then ~CNIFSlot (0x47F7C0).
CNIFOpenMarketRegistrationSlot::~CNIFOpenMarketRegistrationSlot()
{
}

// 0x5F4BA0
CNIFOpenMarketRegistrationSlot* CNIFOpenMarketRegistrationSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketRegistrationSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketRegistrationSlot();
}

// 0x5F36E0
void CNIFOpenMarketRegistrationSlot::DestroyObject(CNIFOpenMarketRegistrationSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketRegistrationSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5F45E0)
void* CNIFOpenMarketRegistrationSlot::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketRegistrationSlotRuntimeClass;
}

// slot 1 (0x5F4600): the dword at record+0x0C (0xEE9164).
INT_PTR CNIFOpenMarketRegistrationSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketRegistrationSlotRuntimeClass.pParent;
}

// slot 3 (0x5F37D0)
void* CNIFOpenMarketRegistrationSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketRegistrationSlotMessageMap;
}

// slot 10 (0x5F37E0)
char CNIFOpenMarketRegistrationSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 19 (0x5F3F70)
void CNIFOpenMarketRegistrationSlot::OnWndMessage(const MSG* /*pMsg*/)
{
    if ( m_bHasEntry )
        m_pDetailsButton->SetVisible(IsMouseOverItem() ? 1 : 0);
}

// slot 28 (0x5F39A0)
char CNIFOpenMarketRegistrationSlot::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int nDepth)
{
    CGWnd* pRegistrationWnd = GetParent()->GetParent();
    return pRegistrationWnd->DefaultReject(pSource, (INT_PTR)this, nDepth + 1);
}

// 0x5F37F0
int CNIFOpenMarketRegistrationSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pItemSlotHost = static_cast<CIFSlotWithHelpEx*>(FindChildById(CONTROL_ITEM_SLOT));
    m_pItemSlotHost->m_pSlot->SetFlag64(0);
    m_pNumberLabel   = static_cast<CNIFStatic*>(FindChildById(CONTROL_NUMBER));
    m_pLevelLabel    = static_cast<CNIFStatic*>(FindChildById(CONTROL_LEVEL));
    m_pNameLabel     = static_cast<CNIFStatic*>(FindChildById(CONTROL_ITEM_NAME));
    m_pQuantityLabel = static_cast<CNIFStatic*>(FindChildById(CONTROL_QUANTITY));
    m_pPriceLabel    = static_cast<CNIFStatic*>(FindChildById(CONTROL_PRICE));
    m_pStateLabel    = static_cast<CNIFStatic*>(FindChildById(CONTROL_STATE));
    static_cast<CNIFOpenMarketRegistrationWnd*>(GetParent()->GetParent())->RegisterSlot(this);
    m_pDetailsButton = ChildWnd(this, CONTROL_DETAILS);
    m_pDetailsButton->SetVisible(0);
    return 0;
}

// 0x5F4710
void CNIFOpenMarketRegistrationSlot::OnDetailsClicked()
{
    if ( !m_bHasEntry )
    {
        m_pDetailsButton->SetVisible(0);
        return;
    }
    BYTE byKind = 1;
    LString strSeller;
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

// 0x5F38A0
void CNIFOpenMarketRegistrationSlot::SetSlotIndex(int nIndex)
{
    m_nSlotIndex = nIndex;
    m_pItemSlotHost->m_pSlot->m_nSourceIndex = nIndex;
}

// 0x5F3970
DWORD CNIFOpenMarketRegistrationSlot::GetWaitingItemRefId()
{
    CSOItem* pItem = m_pItemSlotHost->m_pSlot->m_pItem;
    return pItem ? pItem->GetRefItemId() : 0;
}

// 0x5F3A00
void CNIFOpenMarketRegistrationSlot::SetQuantity(DWORD dwQuantity)
{
    m_dwQuantity = dwQuantity;
    m_pQuantityLabel->SetTextFormatted(L"%d", dwQuantity);
}

// 0x5F3A30
void CNIFOpenMarketRegistrationSlot::SetItem(const CSOItem* pItem)
{
    m_pItemSlotHost->m_pSlot->SetSlotObjectFromValue(pItem);
}

// 0x5F3D70
bool CNIFOpenMarketRegistrationSlot::IsMouseOverItem()
{
    if ( !m_bHasEntry )
        return false;
    RECT rcItem;
    RECT rcButton;
    m_pItemSlotHost->GetRect(&rcItem);
    m_pDetailsButton->GetRect(&rcButton);
    POINT ptMouse = { g_pControler->m_nMouseX, g_pControler->m_nMouseY };
    return IsPointInRect(&ptMouse, &rcItem) || IsPointInRect(&ptMouse, &rcButton);
}

// 0x5F3E50
void CNIFOpenMarketRegistrationSlot::ShowWaitingText()
{
    m_pStateLabel->SetText(g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_WAITING")->c_str());
}

// 0x5F3EA0
void CNIFOpenMarketRegistrationSlot::RefreshItemName()
{
    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    if ( !pSlot->m_pItem )
    {
        SetHasWaitingItem(0);
        return;
    }
    SItemRecord* pRecord = pSlot->m_pItem->GetRefObjData();
    m_pNameLabel->SetTextFormatted(L"%s", g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());
    pSlot->m_bSlotEnabled = 0;
    m_pNameLabel->m_font.SetAllColorSlots(pSlot->m_pItem->IsRepairable() ? COLOR_NAME : COLOR_NAME_UNREPAIRABLE);
    SetHasWaitingItem(1);
}

// 0x5F4610
void CNIFOpenMarketRegistrationSlot::SetPrice(__int64 n64Price)
{
    m_n64Price = n64Price;
    LWString strPrice;
    FormatInt64Grouped(&strPrice, GetPrice(), 3, NULL);
    m_pPriceLabel->SetTextFormatted(L"%s", strPrice.c_str());
    m_pPriceLabel->m_font.SetAllColorSlots(GetGoldAmountColor(m_n64Price));
}

// 0x5F4F70
void CNIFOpenMarketRegistrationSlot::SetEntry(SMarketEntry* pEntry)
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

    // The state: the minutes left of a registration on sale, else sold / expired.
    struct tm tmNow;
    memset(&tmNow, 0, sizeof(tmNow));
    tmNow.tm_isdst = 1;
    g_Game.GetCurrentServerTime(&tmNow);
    int nSecondsLeft = (int)(m_pEntry->tExpire - _mktime32(&tmNow));
    int nMinutesLeft = nSecondsLeft % SECONDS_PER_DAY % SECONDS_PER_HOUR / 60
                     + 60 * (nSecondsLeft % SECONDS_PER_DAY / SECONDS_PER_HOUR + 24 * (nSecondsLeft / SECONDS_PER_DAY));
    if ( nMinutesLeft < 0 )
        nMinutesLeft = 0;
    switch ( m_pEntry->byState )
    {
    case STATE_ON_SALE:
        swprintf_s(szText, 128, L"%d", nMinutesLeft);
        m_pStateLabel->SetTextFormatted(L"%s %s", szText, g_TextStringManager.GetText(L"UIIT_STT_QUEST_MINUTE")->c_str());
        break;
    case STATE_SOLD:
        m_pStateLabel->SetText(g_TextStringManager.GetText(L"UIIT_STT_FORT_SMITH_COMPLETE")->c_str());
        break;
    case STATE_EXPIRED:
        m_pStateLabel->SetText(g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_TIME_OVER")->c_str());
        break;
    }

    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    pSlot->SetSlotObjectFromValue(&m_pEntry->item);
    pSlot->m_bSlotEnabled = 1;
    pSlot->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
    pSlot->AddStyle(0x80);
    pSlot->SetSlotKind(SLOT_KIND_MARKET);
    pSlot->SetSubKind(SUB_KIND_MARKET);
    m_bHasEntry = 1;
}

// 0x5F5AF0
bool CNIFOpenMarketRegistrationSlot::SetSelected(BYTE bSelected)
{
    if ( !m_bHasEntry && !m_pItemSlotHost->m_pSlot->m_pItem )
        return false;
    m_bSelected = bSelected;
    ChildWnd(this, CONTROL_BAR)->SetPrimaryTextureName(LString(bSelected ? s_szBarSelected : s_szBar), 0, 0);
    return true;
}

// 0x5F5B90
void CNIFOpenMarketRegistrationSlot::ClearEntry()
{
    m_bHasEntry = 0;
    m_bSelected = 0;
    m_bHasWaitingItem = 0;
    ChildWnd(this, CONTROL_NUMBER)->SetText(L"");
    ChildWnd(this, CONTROL_LEVEL)->SetText(L"");
    ChildWnd(this, CONTROL_ITEM_NAME)->SetText(L"");
    ChildWnd(this, CONTROL_QUANTITY)->SetText(L"");
    ChildWnd(this, CONTROL_PRICE)->SetText(L"");
    ChildWnd(this, CONTROL_STATE)->SetText(L"");
    ChildWnd(this, CONTROL_BAR)->SetPrimaryTextureName(LString(s_szBar), 0, 0);

    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    pSlot->SetSlotObject(NULL);
    pSlot->m_slotItem.SetQuantity(1);
    pSlot->m_slotItem.SetRefItemId(0);
    pSlot->SetPrimaryTextureName(LString(""), 0, 0);
    m_pDetailsButton->SetVisible(0);
    m_pEntry = NULL;
}

// 0x5F5D20
void CNIFOpenMarketRegistrationSlot::ResetWaitingItem()
{
    m_bySourceSlot = NO_SOURCE_SLOT;
    SetHasWaitingItem(0);
    m_pNameLabel->SetText(L"");
    CIFSlotWithHelp* pSlot = m_pItemSlotHost->m_pSlot;
    pSlot->SetPrimaryTextureName(LString(""), 0, 0);
    pSlot->SetSlotObject(NULL);
    m_pQuantityLabel->SetText(L"");
    m_pPriceLabel->SetText(L"");
    m_n64Price = 0;
    m_dwQuantity = 0;
}
