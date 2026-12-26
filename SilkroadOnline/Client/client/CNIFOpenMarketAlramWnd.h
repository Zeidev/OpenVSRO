#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFMainFrame.h"
#include "SMarketAlarm.h"

struct SGWndRuntimeClass;
class CNIFOpenMarketAlramSlot;
class CNIFVerticalScroll;

// CNIFOpenMarketAlramWnd (RTTI .?AVCNIFOpenMarketAlramWnd@@, sriflib, source NIFOpenMarketAlramWnd.cpp):
// the open market alarm window (NIF 197, res_ui\open_market_2.2dt, CGInterface::
// ToggleOpenMarketResources): ten lines (CNIFOpenMarketAlramSlot 30 .. 39) with three sections - the
// registrations on sale, the sold ones and the expired ones waiting for deletion - collected from the
// market's registration and settlement pages. Collapsed it shows the three section headers; an
// expanded section lists its items below its header (scroll bar 80 when more than 7). sizeof 0x808
// (the factory CreateObject 0x5D22A0 allocates 2056 bytes). Runtime-class record 0xEE8910
// (registered at 0xD688C0, deleter 0x5CCC50), base CNIFMainFrame.
//
// Primary vtable 0xD948EC (CNIFMainFrame's layout); overrides:
//   0 0x5CF090 GetClassMetadataAddress   1 0x5CF0B0 GetClassMetadataValue   2 0x5CF110 ~CNIFOpenMarketAlramWnd
//   3 0x5CCCC0 GetSharedDispatchMetadata 4 0x5CCCD0 ReturnMinusOneForArgument   43 0x5CCD30 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD94888 (entries stored by the dynamic initializer 0xD688F0): OnBindControls
// (0x5D3D80), an empty handler (0x5CCD00), OnScrolled (0x5D2310).
class CNIFOpenMarketAlramWnd : public CNIFMainFrame
{
public:
    enum
    {
        SLOT_COUNT          = 10,   // lines 30 .. 39
        VISIBLE_ITEMS       = 7,    // items shown below the headers before the list scrolls
    };

    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5CF090): the CNIFOpenMarketAlramWnd runtime-class record (0xEE8910).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5CF0B0): the record's +0x0C dword (0xEE891C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5CEF60 (scalar deleting 0x5CF110 frees through MemCacheFree).
    virtual ~CNIFOpenMarketAlramWnd();
    // slot 3 (0x5CCCC0): the message map 0xD94888.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x5CCCD0): the line ids (30 .. 39) share the message-map id 30; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 43 (0x5CCD30): while a market alarm waits, the market icon is shown again and the
    // interface closes the window (ToggleOpenMarketResources(0)). 1.
    virtual char CloseWindow();

public:
    // 0x5D16F0
    CNIFOpenMarketAlramWnd();

    // 0x5D22A0: factory create entry of the runtime-class record: MemCacheAlloc(0x808) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketAlramWnd* CreateObject();
    // 0x5CCC50: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketAlramWnd* pObject);

    // --- message-map handlers ---
    // 0x5D3D80: the scroll bar (80), every line's button (58) hidden; the lists are collected. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5CCD00: an empty handler.
    void OnIgnoredMessage()   {}
    // 0x5D2310: the scroll bar moved: an expanded section shows its items from the new position.
    void OnScrolled(const int* pInfo, const void* pArgument);

    // 0x5D1860: every line empty, the three section lists emptied.
    void ClearMarketLists();
    // 0x5D19C0: the lines: collapsed (bExpanded 0) the three headers; else the headers with the items
    // of section bySection from item byFirstItem on between them (at most ten lines).
    void FillRows(BYTE bExpanded, BYTE bySection, BYTE byFirstItem);
    // 0x5D2370 (CNIFOpenMarketAlramSlot::OnBindControls): a line registers; the line vector is rebuilt
    // from the registration list.
    void RegisterSlot(CNIFOpenMarketAlramSlot* pSlot);
    // 0x5D39F0: collect the sections from the market (sold: the settlement pages; on sale / expired:
    // the registration pages), set the scroll range of an expanded section and fill the lines.
    void RebuildMarketLists();

    // --- inlined setters (CNIFOpenMarketAlramSlot::OnToggleClicked) ---
    // 0x5CCD10
    BYTE SetExpanded(BYTE bExpanded)                { m_bExpanded = bExpanded; return bExpanded; }
    // 0x5CCD20
    BYTE SetExpandedSection(BYTE bySection)         { m_byExpandedSection = bySection; return bySection; }

private:
    enum
    {
        CONTROL_SCROLL      = 80,
        CONTROL_FIRST_LINE  = 30,
        CONTROL_TOGGLE      = 58,   // in every line
        NIF_OPEN_MARKET_WND = 190,
        STATE_ON_SALE       = 0,
        STATE_SOLD          = 1,
        STATE_EXPIRED       = 2,
    };

    // The section list of bySection (SECTION_*), NULL for another value.
    LVector<SMarketAlarm>::Type* GetSectionList(BYTE bySection);

    CNIFOpenMarketAlramWnd(const CNIFOpenMarketAlramWnd&);            // not defined
    CNIFOpenMarketAlramWnd& operator=(const CNIFOpenMarketAlramWnd&); // not defined

public:
    LVector<CNIFOpenMarketAlramSlot*>::Type     m_vecSlots;         // +0x798 the lines (rebuilt by RegisterSlot)
    LVector<SMarketAlarm>::Type                 m_vecOnSale;        // +0x7A8 section 0
    LVector<SMarketAlarm>::Type                 m_vecSold;          // +0x7B8 section 1
    LVector<SMarketAlarm>::Type                 m_vecExpired;       // +0x7C8 section 2
    LList<DWORD>::Type                          m_listUnused;       // +0x7D8 (no access but the ctor / dtor)
    LList<CNIFOpenMarketAlramSlot*>::Type       m_listSlots;        // +0x7E4 the lines last registered first
    DWORD                                       m_dwReserved7F0;    // +0x7F0
    CNIFVerticalScroll*                         m_pScroll;          // +0x7F4 control 80
    CNIFWnd*                                    m_pLastToggle;      // +0x7F8 the button 58 of the last line bound
    DWORD                                       m_adwReserved7FC[2];// +0x7FC
    BYTE                                        m_byScrollMax;      // +0x804 the scroll range (items - 7; ctor 0)
    BYTE                                        m_bExpanded;        // +0x805 (ctor 0)
    BYTE                                        m_byExpandedSection;// +0x806 (ctor 0xFE)
    BYTE                                        m_byPad807;
};

C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_vecSlots)          == 0x798);
C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_vecOnSale)         == 0x7A8);
C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_vecSold)           == 0x7B8);
C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_vecExpired)        == 0x7C8);
C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_listUnused)        == 0x7D8);
C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_listSlots)         == 0x7E4);
C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_pScroll)           == 0x7F4);
C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_byScrollMax)       == 0x804);
C_ASSERT(offsetof(CNIFOpenMarketAlramWnd, m_byExpandedSection) == 0x806);
C_ASSERT(sizeof(CNIFOpenMarketAlramWnd) == 0x808);

// 0x00EE8910: the CNIFOpenMarketAlramWnd runtime-class record (defined in CNIFOpenMarketAlramWnd.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketAlramWndRuntimeClass;
