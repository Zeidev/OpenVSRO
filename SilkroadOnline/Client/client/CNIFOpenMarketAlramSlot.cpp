#include "CNIFOpenMarketAlramSlot.h"
#include "CNIFOpenMarketAlramWnd.h"             // RegisterSlot, the section state
#include "SMarketAlarm.h"
#include "CNIFButton.h"
#include "CNIFStatic.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGame.h"                              // g_Game.GetCurrentServerTime
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset
#include <time.h>                               // _mktime32
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9198 (registered at 0xD693C0): "CNIFOpenMarketAlramSlot", sizeof 0x364, base CNIFSlot.
SGWndRuntimeClass g_CNIFOpenMarketAlramSlotRuntimeClass("CNIFOpenMarketAlramSlot",
                                                        CNIFOpenMarketAlramSlot::CreateObject,
                                                        CNIFOpenMarketAlramSlot::DestroyObject,
                                                        &g_CNIFSlotRuntimeClass,
                                                        sizeof(CNIFOpenMarketAlramSlot), 0);

// 0xD95820: the CNIFOpenMarketAlramSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketAlramSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketAlramSlot::OnBindControls)   // 0x5F3B70
    MSGMAP_ENTRY(0x1, 0x0, 58, 58, MSGSIG_V, CNIFOpenMarketAlramSlot::OnToggleClicked)                 // 0x5F6070
END_MSGMAP()

namespace
{
    const char* const s_szOpen       = "interface\\guild\\gil_friend_grop_open.ddj";
    const char* const s_szOpenFocus  = "interface\\guild\\gil_friend_grop_open_focus.ddj";
    const char* const s_szOpenPress  = "interface\\guild\\gil_friend_grop_open_press.ddj";
    const char* const s_szClose      = "interface\\guild\\gil_friend_grop_close.ddj";
    const char* const s_szCloseFocus = "interface\\guild\\gil_friend_grop_close_focus.ddj";
    const char* const s_szClosePress = "interface\\guild\\gil_friend_grop_close_press.ddj";

    const DWORD COLOR_TEXT    = 0xFFFFFFFF;
    const DWORD COLOR_EXPIRED = 0xFFFF4A4A;
    const int   SECONDS_PER_DAY  = 86400;
    const int   SECONDS_PER_HOUR = 3600;

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }

    // The three pictures of the header button (normal, focus, pressed).
    void SetToggleTextures(CNIFButton* pButton, const char* pszNormal, const char* pszFocus, const char* pszPress)
    {
        pButton->SetPrimaryTextureName(LString(pszNormal), 0, 0);
        pButton->SetAuxTextureByName(LString(pszFocus));
        pButton->SetPressedTexture(LString(pszPress));
    }
}

// 0x5F3AE0
CNIFOpenMarketAlramSlot::CNIFOpenMarketAlramSlot()   // : CNIFSlot() (0x47F770)
    : m_dwReserved348(0)
    , m_dwReserved34C(0)
    , m_byReserved350(0)
    , m_dwReserved354(0)
    , m_pAlarm(NULL)
    , m_bActive(0)
    , m_bExpanded(0)
    , m_bySection(SECTION_NONE)
{
}

// 0x5F3B40: ~CNIFSlot (0x47F7C0) - implicit.
CNIFOpenMarketAlramSlot::~CNIFOpenMarketAlramSlot()
{
}

// 0x5F3C80
CNIFOpenMarketAlramSlot* CNIFOpenMarketAlramSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketAlramSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketAlramSlot();
}

// 0x5F3720
void CNIFOpenMarketAlramSlot::DestroyObject(CNIFOpenMarketAlramSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketAlramSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5F3B30)
void* CNIFOpenMarketAlramSlot::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketAlramSlotRuntimeClass;
}

// slot 1 (0x5F3C70): the dword at record+0x0C (0xEE91A4).
INT_PTR CNIFOpenMarketAlramSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketAlramSlotRuntimeClass.pParent;
}

// slot 3 (0x5F3AD0)
void* CNIFOpenMarketAlramSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketAlramSlotMessageMap;
}

// slot 10 (0x5F3B60)
char CNIFOpenMarketAlramSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x5F3B70
int CNIFOpenMarketAlramSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static_cast<CNIFOpenMarketAlramWnd*>(GetParent())->RegisterSlot(this);
    return 0;
}

// 0x5F6070
void CNIFOpenMarketAlramSlot::OnToggleClicked()
{
    CNIFOpenMarketAlramWnd* pAlarmWnd = static_cast<CNIFOpenMarketAlramWnd*>(g_NInterfaceResource.GetInterface(NIF_ALARM_WND));   // inlined 0x7999A0
    CNIFButton* pToggle = static_cast<CNIFButton*>(ChildWnd(this, CONTROL_TOGGLE));
    if ( !m_bExpanded )
    {
        SetToggleTextures(pToggle, s_szClose, s_szCloseFocus, s_szClosePress);
        m_bExpanded = 1;
        if ( m_bySection <= SECTION_EXPIRED )
        {
            pAlarmWnd->SetExpanded(1);
            pAlarmWnd->SetExpandedSection(m_bySection);
            pAlarmWnd->RebuildMarketLists();
        }
        return;
    }
    SetToggleTextures(pToggle, s_szOpen, s_szOpenFocus, s_szOpenPress);
    m_bExpanded = 0;
    pAlarmWnd->SetExpanded(0);
    pAlarmWnd->SetExpandedSection(0);
    pAlarmWnd->FillRows(0, 0, 0);
}

// 0x5F3BA0
void CNIFOpenMarketAlramSlot::ClearSlot()
{
    m_bActive = 0;
    ChildWnd(this, CONTROL_CAPTION)->SetText(L"");
    ChildWnd(this, CONTROL_MINUTES)->SetText(L"");
    ChildWnd(this, CONTROL_TOGGLE)->SetVisible(0);
}

// 0x5F3FB0
void CNIFOpenMarketAlramSlot::SetAlarmItem(const SMarketAlarm* pAlarm, BYTE bySection)
{
    wchar_t szText[128];
    ChildWnd(this, CONTROL_TOGGLE)->SetVisible(0);
    m_pAlarm = pAlarm;
    SItemRecord* pRecord = g_GlobalDataManager.GetItemData(pAlarm->dwRefItemId);
    swprintf_s(szText, 128, L"- %s", g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());
    ChildWnd(this, CONTROL_CAPTION)->SetText(szText);

    struct tm tmNow;
    memset(&tmNow, 0, sizeof(tmNow));
    tmNow.tm_isdst = 1;
    g_Game.GetCurrentServerTime(&tmNow);
    int nSecondsLeft = (int)(m_pAlarm->tExpire - _mktime32(&tmNow));
    int nMinutesLeft = nSecondsLeft % SECONDS_PER_DAY % SECONDS_PER_HOUR / 60
                     + 60 * (nSecondsLeft % SECONDS_PER_DAY / SECONDS_PER_HOUR + 24 * (nSecondsLeft / SECONDS_PER_DAY));
    if ( nMinutesLeft < 0 )
        nMinutesLeft = 0;
    swprintf_s(szText, 128, L"%d", nMinutesLeft);
    CNIFStatic* pMinutes = static_cast<CNIFStatic*>(ChildWnd(this, CONTROL_MINUTES));
    pMinutes->SetTextFormatted(L"%s %s", szText, g_TextStringManager.GetText(L"UIIT_STT_QUEST_MINUTE")->c_str());

    DWORD dwColor = (bySection == SECTION_EXPIRED) ? COLOR_EXPIRED : COLOR_TEXT;
    ChildWnd(this, CONTROL_MINUTES)->m_font.SetAllColorSlots(dwColor);
    ChildWnd(this, CONTROL_CAPTION)->m_font.SetAllColorSlots(dwColor);
}

// 0x5F41B0
void CNIFOpenMarketAlramSlot::SetSectionHeader(BYTE bySection, BYTE byCount, BYTE byMax)
{
    ChildWnd(this, CONTROL_TOGGLE)->SetVisible(1);
    CNIFStatic* pCaption = static_cast<CNIFStatic*>(ChildWnd(this, CONTROL_CAPTION));
    switch ( bySection )
    {
    case SECTION_ON_SALE:
        pCaption->SetTextFormatted(L"%s (%d/%d)", g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_ANNOUNCING_UI_TRADE_ENTER")->c_str(),
                                   byCount, byMax);
        m_bySection = SECTION_ON_SALE;
        break;
    case SECTION_SOLD:
        pCaption->SetTextFormatted(L"%s (%d/%d)", g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_ANNOUNCING_UI_TRADE_FINISH")->c_str(),
                                   byCount, byMax);
        m_bySection = SECTION_SOLD;
        break;
    case SECTION_EXPIRED:
        pCaption->SetTextFormatted(L"%s (%d/%d)", g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_ANNOUNCING_UI_DELETE_WAIT")->c_str(),
                                   byCount, byMax);
        m_bySection = SECTION_EXPIRED;
        break;
    }
    m_bActive = 1;
}

// 0x5F5F40
void CNIFOpenMarketAlramSlot::ShowCollapsedButton()
{
    SetToggleTextures(static_cast<CNIFButton*>(ChildWnd(this, CONTROL_TOGGLE)), s_szOpen, s_szOpenFocus, s_szOpenPress);
    ChildWnd(this, CONTROL_MINUTES)->m_font.SetAllColorSlots(COLOR_TEXT);
    ChildWnd(this, CONTROL_CAPTION)->m_font.SetAllColorSlots(COLOR_TEXT);
    m_bExpanded = 0;
}
