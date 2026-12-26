#pragma once

#include <stddef.h>           // offsetof
#include "CNIFMainFrame.h"

struct SGWndRuntimeClass;
class CNIFStatic;
class CNIFOpenMarketSearchWnd;
class CNIFOpenMarketRegistrationWnd;
class CNIFOpenMarketBalanceWnd;

// CNIFOpenMarket (RTTI .?AVCNIFOpenMarket@@, sriflib, source NIFOpenMarket.cpp): the open market
// window (NIF 190): a caption (control 10), three tab buttons (94 search, 95 registration, 96
// settlement) and the three pages they switch between (191 CNIFOpenMarketSearchWnd, 192
// CNIFOpenMarketRegistrationWnd, 193 CNIFOpenMarketBalanceWnd). It also blinks the market icon of
// the interface (timer 1) while a market alarm waits. sizeof 0x7AC (the factory CreateObject 0x5CC650
// allocates 1964 bytes). Runtime-class record 0xEE88F0 (registered at 0xD687F0, deleter 0x5CC490),
// base CNIFMainFrame.
//
// Primary vtable 0xD94544 (CNIFMainFrame's 51-slot layout); overrides:
//   0 0x5CC510 GetClassMetadataAddress   1 0x5CC640 GetClassMetadataValue   2 0x5CC6C0 ~CNIFOpenMarket
//   3 0x5CC4B0 GetSharedDispatchMetadata 5 0x5CC5E0 OnTimer   43 0x5CC580 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD944F0 (entries stored by the dynamic initializer 0xD68800): OnBindControls
// (0x5CCB10), OnKeyDown (0x5CC540), ShowSearchPage (0x5CC6E0), ShowRegistrationPage (0x5CC770),
// ShowBalancePage (0x5CC800).
class CNIFOpenMarket : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5CC510): the CNIFOpenMarket runtime-class record (0xEE88F0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5CC640): the record's +0x0C dword (0xEE88FC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5CC520 (scalar deleting 0x5CC6C0 frees through MemCacheFree).
    virtual ~CNIFOpenMarket();
    // slot 3 (0x5CC4B0): the message map 0xD944F0.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x5CC5E0): timer 1 toggles the interface's market icon; a pending stop ends the
    // blinking (StopIconBlink).
    virtual void OnTimer(DWORD dwTimerId);
    // slot 43 (0x5CC580): the registration page drops its waiting items (RefreshPage(0)) and the
    // interface closes the window (ShowOpenMarketWindow(0)). 1.
    virtual char CloseWindow();

public:
    // 0x5CC4C0
    CNIFOpenMarket();

    // 0x5CC650: factory create entry of the runtime-class record: MemCacheAlloc(0x7AC) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarket* CreateObject();
    // 0x5CC490: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarket* pObject);

    // --- message-map handlers ---
    // 0x5CCB10: the caption (10, "UIIT_STT_OPEN_MARKET_ITEM_SEARCH"), the three pages (search shown,
    // the others hidden), the tab tooltips; the window starts hidden. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5CC540: Escape closes the window (slot 43); 1 when handled, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5CC6E0 (also CGInterface::ShowOpenMarketWindow): the search page: caption, the page shown
    // from its first page with the gold; the registration page hidden (its waiting items dropped)
    // and the settlement page hidden.
    void ShowSearchPage();
    // 0x5CC770: the registration page: caption, the page shown with its gold and total price.
    void ShowRegistrationPage();
    // 0x5CC800: the settlement page: caption, the page shown with its totals.
    void ShowBalancePage();

    // 0x5CC5A0 (inlined; the market packet handler 0x8A38A0): start blinking the market icon (timer 1,
    // every 500 ms).
    void StartIconBlink()                            { AddTimer(TIMER_ICON_BLINK, ICON_BLINK_MS); }
    // 0x5CC5B0: stop the blinking; the icon stays off.
    void StopIconBlink();
    // 0x5CC560 (inlined)
    BYTE SetAlarmPending(BYTE bPending)              { m_bAlarmPending = bPending; return bPending; }
    // 0x5CC570 (inlined; CIFOpenMarketAlramGuide): the next timer tick ends the blinking.
    BYTE SetStopIconBlink(BYTE bStop)                { m_bStopIconBlink = bStop; return bStop; }

private:
    // 0x5CC890: the tooltips of the three tab buttons (94 search, 95 registration, 96 settlement).
    void InitializeTabTooltips();

    enum
    {
        CONTROL_CAPTION         = 10,
        CONTROL_SEARCH_TAB      = 94,
        CONTROL_REGISTER_TAB    = 95,
        CONTROL_SETTLE_TAB      = 96,
        CONTROL_SEARCH_WND      = 191,
        CONTROL_REGISTER_WND    = 192,
        CONTROL_BALANCE_WND     = 193,
        TIMER_ICON_BLINK        = 1,
        ICON_BLINK_MS           = 500,
    };

    CNIFOpenMarket(const CNIFOpenMarket&);            // not defined
    CNIFOpenMarket& operator=(const CNIFOpenMarket&); // not defined

public:
    CNIFStatic*                     m_pCaption;         // +0x798 control 10
    CNIFOpenMarketSearchWnd*        m_pSearchWnd;       // +0x79C control 191
    CNIFOpenMarketRegistrationWnd*  m_pRegistrationWnd; // +0x7A0 control 192
    CNIFOpenMarketBalanceWnd*       m_pBalanceWnd;      // +0x7A4 control 193
    BYTE                            m_bAlarmPending;    // +0x7A8 (ctor 0) closing the alarm window
                                                        //        restarts the icon; the registration
                                                        //        page compacts its pages
    BYTE                            m_bStopIconBlink;   // +0x7A9 (ctor 0)
    BYTE                            m_bIconOn;          // +0x7AA (ctor 0) the blink phase
    BYTE                            m_byPad7AB;
};

C_ASSERT(offsetof(CNIFOpenMarket, m_pCaption)         == 0x798);
C_ASSERT(offsetof(CNIFOpenMarket, m_pSearchWnd)       == 0x79C);
C_ASSERT(offsetof(CNIFOpenMarket, m_pRegistrationWnd) == 0x7A0);
C_ASSERT(offsetof(CNIFOpenMarket, m_pBalanceWnd)      == 0x7A4);
C_ASSERT(offsetof(CNIFOpenMarket, m_bAlarmPending)    == 0x7A8);
C_ASSERT(offsetof(CNIFOpenMarket, m_bStopIconBlink)   == 0x7A9);
C_ASSERT(offsetof(CNIFOpenMarket, m_bIconOn)          == 0x7AA);
C_ASSERT(sizeof(CNIFOpenMarket) == 0x7AC);

// 0x00EE88F0: the CNIFOpenMarket runtime-class record (defined in CNIFOpenMarket.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketRuntimeClass;
