#pragma once

#include <stddef.h>           // offsetof
#include "CNIFSlot.h"

struct SGWndRuntimeClass;
struct SMarketAlarm;

// CNIFOpenMarketAlramSlot (RTTI .?AVCNIFOpenMarketAlramSlot@@, sriflib): one line of the open market
// alarm window (CNIFOpenMarketAlramWnd, rows 30 .. 39): either a section header ("on sale" /
// "sold" / "waiting for deletion" with its count, and an open / close button 58 that expands the
// section) or an item of the expanded section (its name and the minutes left). Texts: 21 (the
// caption / item name), 41 (the minutes). The line registers with the alarm window when it binds.
// sizeof 0x364 (the factory CreateObject 0x5F3C80 allocates 868 bytes). Runtime-class record
// 0xEE9198 (registered at 0xD693C0, deleter 0x5F3720), base CNIFSlot.
//
// Primary vtable 0xD95884 (CNIFSlot's layout); overrides:
//   0 0x5F3B30 GetClassMetadataAddress   1 0x5F3C70 GetClassMetadataValue   2 0x5F3DF0 ~CNIFOpenMarketAlramSlot
//   3 0x5F3AD0 GetSharedDispatchMetadata 10 0x5F3B60 OnCreate
// Secondary (CNIFTextBoard) 0xD9583C: only the destructor thunk.
// Message map 0xD95820 (entries stored by the dynamic initializer at 0xD693F1): OnBindControls
// (0x5F3B70), OnToggleClicked (0x5F6070).
class CNIFOpenMarketAlramSlot : public CNIFSlot
{
public:
    // The sections of the alarm window (SetSectionHeader, m_bySection).
    enum
    {
        SECTION_ON_SALE     = 0,    // "UIIT_STT_OPEN_MARKET_ANNOUNCING_UI_TRADE_ENTER"
        SECTION_SOLD        = 1,    // "UIIT_STT_OPEN_MARKET_ANNOUNCING_UI_TRADE_FINISH"
        SECTION_EXPIRED     = 2,    // "UIIT_STT_OPEN_MARKET_ANNOUNCING_UI_DELETE_WAIT"
        SECTION_NONE        = 0xFE, // (ctor)
    };

    // --- CNIFSlot slot overrides ---
    // slot 0 (0x5F3B30): the CNIFOpenMarketAlramSlot runtime-class record (0xEE9198).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5F3C70): the record's +0x0C dword (0xEE91A4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5F3B40 (scalar deleting 0x5F3DF0 frees through MemCacheFree).
    virtual ~CNIFOpenMarketAlramSlot();
    // slot 3 (0x5F3AD0): the message map 0xD95820.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5F3B60): accept (1) without the base's creation.
    virtual char OnCreate(int nParam);

public:
    // 0x5F3AE0
    CNIFOpenMarketAlramSlot();

    // 0x5F3C80: factory create entry of the runtime-class record: MemCacheAlloc(0x364) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketAlramSlot* CreateObject();
    // 0x5F3720: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketAlramSlot* pObject);

    // --- message-map handlers ---
    // 0x5F3B70: register with the alarm window (the parent). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5F6070: the header's button: a closed header expands its section (close pictures, the window
    // rebuilds its lists expanded); an open one collapses the window to its three headers.
    void OnToggleClicked();

    // 0x5F3BA0: an empty line (texts empty, the button hidden).
    void ClearSlot();
    // 0x5F3FB0: an item line: "- <name>" and the minutes left of pAlarm (red in the expired section).
    void SetAlarmItem(const SMarketAlarm* pAlarm, BYTE bySection);
    // 0x5F41B0: a header line of bySection: "<caption> (byCount/byMax)" with the button shown.
    void SetSectionHeader(BYTE bySection, BYTE byCount, BYTE byMax);
    // 0x5F5F40: the header's button shows "open" (the section is collapsed); white texts.
    void ShowCollapsedButton();

private:
    enum
    {
        CONTROL_CAPTION     = 21,
        CONTROL_MINUTES     = 41,
        CONTROL_TOGGLE      = 58,
        NIF_ALARM_WND       = 197,
    };

    CNIFOpenMarketAlramSlot(const CNIFOpenMarketAlramSlot&);            // not defined
    CNIFOpenMarketAlramSlot& operator=(const CNIFOpenMarketAlramSlot&); // not defined

public:
    DWORD                   m_dwReserved348;    // +0x348 (ctor 0; no other access)
    DWORD                   m_dwReserved34C;    // +0x34C (ctor 0)
    BYTE                    m_byReserved350;    // +0x350 (ctor 0)
    BYTE                    m_abyPad351[3];
    DWORD                   m_dwReserved354;    // +0x354 (ctor 0)
    DWORD                   m_dwReserved358;    // +0x358
    const SMarketAlarm*     m_pAlarm;           // +0x35C the shown item (ctor 0; the caller's temporary
                                                //        copy - only read inside SetAlarmItem)
    BYTE                    m_bActive;          // +0x360 the line shows something (ctor 0)
    BYTE                    m_bExpanded;        // +0x361 the header's section is open (ctor 0)
    BYTE                    m_bySection;        // +0x362 SECTION_* of a header (ctor SECTION_NONE)
    BYTE                    m_byPad363;
};

C_ASSERT(offsetof(CNIFOpenMarketAlramSlot, m_dwReserved348) == 0x348);
C_ASSERT(offsetof(CNIFOpenMarketAlramSlot, m_pAlarm)        == 0x35C);
C_ASSERT(offsetof(CNIFOpenMarketAlramSlot, m_bActive)       == 0x360);
C_ASSERT(offsetof(CNIFOpenMarketAlramSlot, m_bExpanded)     == 0x361);
C_ASSERT(offsetof(CNIFOpenMarketAlramSlot, m_bySection)     == 0x362);
C_ASSERT(sizeof(CNIFOpenMarketAlramSlot) == 0x364);

// 0x00EE9198: the CNIFOpenMarketAlramSlot runtime-class record (defined in CNIFOpenMarketAlramSlot.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketAlramSlotRuntimeClass;
