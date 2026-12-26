#include "CNIFOpenMarket.h"
#include "CNIFOpenMarketSearchWnd.h"
#include "CNIFOpenMarketRegistrationWnd.h"
#include "CNIFOpenMarketBalanceWnd.h"
#include "CNIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE88F0 (registered at 0xD687F0): "CNIFOpenMarket", sizeof 0x7AC, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFOpenMarketRuntimeClass("CNIFOpenMarket", CNIFOpenMarket::CreateObject,
                                               CNIFOpenMarket::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                               sizeof(CNIFOpenMarket), 0);

// 0xD944F0: the CNIFOpenMarket message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarket, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarket::OnBindControls)    // 0x5CCB10
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFOpenMarket::OnKeyDown)   // 0x5CC540
    MSGMAP_ENTRY(0x1, 0x0, 94, 94, MSGSIG_V, CNIFOpenMarket::ShowSearchPage)                   // 0x5CC6E0
    MSGMAP_ENTRY(0x1, 0x0, 95, 95, MSGSIG_V, CNIFOpenMarket::ShowRegistrationPage)             // 0x5CC770
    MSGMAP_ENTRY(0x1, 0x0, 96, 96, MSGSIG_V, CNIFOpenMarket::ShowBalancePage)                  // 0x5CC800
END_MSGMAP()

namespace
{
    const char s_szFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFOpenMarket.cpp";

    const wchar_t* const s_szTextSearchCaption       = L"UIIT_STT_OPEN_MARKET_ITEM_SEARCH";
    const wchar_t* const s_szTextRegistrationCaption = L"UIIT_STT_OPEN_MARKET_ITEM_ENTER";
    const wchar_t* const s_szTextBalanceCaption      = L"UIIT_STT_OPEN_MARKET_ITEM_CALCULATE";

    const int VK_ESCAPE_KEY = 27;

    // The original's control check: a missing control raises the assert dialog (break on refusal).
    void CheckControl(const void* pControl, int nLine, const char* pszText)
    {
        if ( !pControl && !BSAssertDialog(nLine, s_szFile, pszText) )
            __debugbreak();
    }

    // A tab button: its tooltip (the text of pszKey) shown on hover (style 0x80).
    void SetTabTooltip(CNIFWnd* pButton, const wchar_t* pszKey)
    {
        wchar_t szText[512];
        swprintf_s(szText, 512, L"%s", g_TextStringManager.GetText(pszKey)->c_str());
        LWString strTooltip(szText);
        pButton->SetTooltipText(&strTooltip);
        pButton->AddStyle(CNIFWnd::STYLE_TOOLTIP);
    }
}

// 0x5CC4C0
CNIFOpenMarket::CNIFOpenMarket()   // : CNIFMainFrame() (0x4799C0)
    : m_pCaption(NULL)
    , m_pSearchWnd(NULL)
    , m_pRegistrationWnd(NULL)
    , m_pBalanceWnd(NULL)
    , m_bAlarmPending(0)
    , m_bStopIconBlink(0)
    , m_bIconOn(0)
{
}

// 0x5CC520: ~CNIFMainFrame (0x479A30) - implicit.
CNIFOpenMarket::~CNIFOpenMarket()
{
}

// 0x5CC650
CNIFOpenMarket* CNIFOpenMarket::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarket));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarket();
}

// 0x5CC490
void CNIFOpenMarket::DestroyObject(CNIFOpenMarket* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarket();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5CC510)
void* CNIFOpenMarket::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketRuntimeClass;
}

// slot 1 (0x5CC640): the dword at record+0x0C (0xEE88FC).
INT_PTR CNIFOpenMarket::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketRuntimeClass.pParent;
}

// slot 3 (0x5CC4B0)
void* CNIFOpenMarket::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketMessageMap;
}

// slot 5 (0x5CC5E0)
void CNIFOpenMarket::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_ICON_BLINK )
        return;
    BYTE bWasOn = m_bIconOn;
    m_bIconOn = !bWasOn;
    g_pCGInterface->ShowOpenMarketIcon(bWasOn ? 0 : 1);
    if ( m_bStopIconBlink )
        StopIconBlink();
}

// slot 43 (0x5CC580)
char CNIFOpenMarket::CloseWindow()
{
    m_pRegistrationWnd->RefreshPage(0);
    g_pCGInterface->ShowOpenMarketWindow(0);
    return 1;
}

// 0x5CC5B0
void CNIFOpenMarket::StopIconBlink()
{
    KillTimer(TIMER_ICON_BLINK);
    g_pCGInterface->ShowOpenMarketIcon(0);
    m_bStopIconBlink = 0;
    m_bIconOn = 0;
}

// 0x5CC540
int CNIFOpenMarket::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE_KEY )
        return 0;
    CloseWindow();
    return 1;
}

// 0x5CCB10
int CNIFOpenMarket::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pCaption = static_cast<CNIFStatic*>(FindChildById(CONTROL_CAPTION));
    CheckControl(m_pCaption, 59, "OpenMarket - m_pTitle == NULL");
    m_pCaption->SetText(g_TextStringManager.GetText(s_szTextSearchCaption)->c_str());

    m_pSearchWnd = static_cast<CNIFOpenMarketSearchWnd*>(FindChildById(CONTROL_SEARCH_WND));
    CheckControl(m_pSearchWnd, 65, "OpenMarket - m_pSearchWnd == NULL");
    m_pSearchWnd->SetVisible(1);

    m_pRegistrationWnd = static_cast<CNIFOpenMarketRegistrationWnd*>(FindChildById(CONTROL_REGISTER_WND));
    CheckControl(m_pRegistrationWnd, 71, "OpenMarket - pRegistrationWnd == NULL");
    m_pRegistrationWnd->SetVisible(0);

    m_pBalanceWnd = static_cast<CNIFOpenMarketBalanceWnd*>(FindChildById(CONTROL_BALANCE_WND));
    CheckControl(m_pBalanceWnd, 77, "OpenMarket - pBalanceWnd == NULL");
    m_pBalanceWnd->SetVisible(0);

    InitializeTabTooltips();
    SetVisible(0);
    return 0;
}

// 0x5CC890
void CNIFOpenMarket::InitializeTabTooltips()
{
    // (The original's three checks all report "pSearchButton".)
    CNIFWnd* pSearchTab = static_cast<CNIFWnd*>(FindChildById(CONTROL_SEARCH_TAB));
    CheckControl(pSearchTab, 196, "OpenMarket - pSearchButton == NULL");
    CNIFWnd* pRegisterTab = static_cast<CNIFWnd*>(FindChildById(CONTROL_REGISTER_TAB));
    CheckControl(pRegisterTab, 200, "OpenMarket - pSearchButton == NULL");
    CNIFWnd* pSettleTab = static_cast<CNIFWnd*>(FindChildById(CONTROL_SETTLE_TAB));
    CheckControl(pSettleTab, 204, "OpenMarket - pSearchButton == NULL");

    SetTabTooltip(pSearchTab, L"UIIT_STT_OPEN_MARKET_SEARCH");
    SetTabTooltip(pRegisterTab, L"UIIT_STT_OPEN_MARKET_ENTER");
    SetTabTooltip(pSettleTab, L"UIIT_STT_OPEN_MARKET_CALCULATE");
}

// 0x5CC6E0
void CNIFOpenMarket::ShowSearchPage()
{
    m_pCaption->SetText(g_TextStringManager.GetText(s_szTextSearchCaption)->c_str());
    m_pSearchWnd->SetVisible(1);
    m_pSearchWnd->RefreshPage(0);
    m_pSearchWnd->UpdateGold();
    m_pRegistrationWnd->SetVisible(0);
    m_pRegistrationWnd->RefreshPage(0);
    m_pBalanceWnd->SetVisible(0);
}

// 0x5CC770
void CNIFOpenMarket::ShowRegistrationPage()
{
    m_pCaption->SetText(g_TextStringManager.GetText(s_szTextRegistrationCaption)->c_str());
    m_pSearchWnd->SetVisible(0);
    m_pRegistrationWnd->SetVisible(1);
    m_pRegistrationWnd->RefreshPage(0);
    m_pRegistrationWnd->UpdateGold();
    m_pRegistrationWnd->UpdateTotalDepositText();
    m_pBalanceWnd->SetVisible(0);
}

// 0x5CC800
void CNIFOpenMarket::ShowBalancePage()
{
    m_pCaption->SetText(g_TextStringManager.GetText(s_szTextBalanceCaption)->c_str());
    m_pSearchWnd->SetVisible(0);
    m_pRegistrationWnd->SetVisible(0);
    m_pRegistrationWnd->RefreshPage(0);
    m_pBalanceWnd->SetVisible(1);
    m_pBalanceWnd->RefreshPage(0);
    m_pBalanceWnd->UpdateTotalsTexts();
}
