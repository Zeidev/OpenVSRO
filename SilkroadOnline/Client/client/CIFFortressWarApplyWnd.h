#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString, LMap, LList
#include "CIFMainFrame.h"
#include "SUIEventInfo.h"

class CIFScrollManager;
class CIFFortressWarApplyWndSlot;
struct SGWndRuntimeClass;

// CIFFortressWarApplyWnd (RTTI .?AVCIFFortressWarApplyWnd@@): the siege-war application window (the
// interface's panel 303, "resinfo\iffortresswarapplywnd.txt", sections "Create" and "FortressInfoSolt"):
// the two application periods (texts 505 / 504) and one CIFFortressWarApplyWndSlot row per fortress of
// the selected NPC (list 515, 8 rows, empty rows fill it up), sortable by fortress (header 511) or owner
// guild (header 512). Filled from the fortress answer 0xB05E (kinds 6..8, OnApplicationInfoReceived).
// sizeof 0x8D8 (the factory CreateObject 0x7628C0 allocates 2264 bytes). Runtime-class record 0xEEBE00
// (registered at 0xD70A20, deleter 0x75EA70), base CIFMainFrame.
//
// Primary vtable 0xDB6F4C (CIFMainFrame's 50 slots); overrides:
//   0 0x762690 GetClassMetadataAddress   1 0x7626B0 GetClassMetadataValue   2 0x762830 ~CIFFortressWarApplyWnd
//   3 0x75EA90 GetSharedDispatchMetadata 10 0x760480 OnCreate              43 0x75EAA0 CloseWindow
// Message map 0xDB6CC4: click on the headers 511 / 512 OnSortClicked.
class CIFFortressWarApplyWnd : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_INFO_HEADER     = 502,
        CONTROL_PERIOD_2        = 504,
        CONTROL_PERIOD_1        = 505,
        CONTROL_HEADER_FORTRESS = 511,
        CONTROL_HEADER_GUILD    = 512,
        CONTROL_HEADER_APPLY    = 513,
        CONTROL_LIST            = 515,
        ROW_ID_BASE             = 200,   // a row's control id is its fortress / row id + 200
        VISIBLE_ROWS            = 8,
        HEADER_COUNT            = 3,
        SORT_COLUMN_COUNT       = 2,     // SORT_BY_FORTRESS / SORT_BY_GUILD
    };
    enum { SORT_BY_FORTRESS = 0, SORT_BY_GUILD = 1 };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x762690): the CIFFortressWarApplyWnd runtime-class record (0xEEBE00).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7626B0): the record's +0x0C dword (0xEEBE0C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x762560 (scalar deleting 0x762830 frees through MemCacheFree).
    virtual ~CIFFortressWarApplyWnd();
    // slot 3 (0x75EA90): the message map 0xDB6CC4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x760480): the layout, the headers (tooltips), the list (8 rows of 32). AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x75EAA0): CIFWnd's, then the interface closes the panel. 1.
    virtual char CloseWindow();

public:
    // 0x762730
    CIFFortressWarApplyWnd();

    // 0x7628C0: factory create entry of the runtime-class record: MemCacheAlloc(0x8D8) + ctor; NULL
    // when the allocation fails.
    static CIFFortressWarApplyWnd* CreateObject();
    // 0x75EA70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFFortressWarApplyWnd* pObject);

    // 0x762350 (fortress answer 0xB05E): kind 6 (the periods, the guild's application) rebuilds the
    // rows; kinds 7 / 8 (an application made / cancelled) update them.
    void OnApplicationInfoReceived(const SUIEventInfo* pInfo);
    // 0x761FD0 (also from CNetProcessSecond): the rows rebuilt (kind 6) or updated (kinds 7 / 8) from
    // m_info.
    void RefreshApplications();

    // --- message-map handlers ---
    // 0x762F30 (click on 511 / 512): the rows sorted by the clicked column.
    void OnSortClicked();

private:
    // 0x75FB30: "<label> : <period>" of application period byPeriod (0: aSchedule[1..2], 1: [3..4]).
    LWString FormatApplicationTime(BYTE byPeriod);
    // 0x761A90: rows of m_spareSlots dropped while the list holds more than 8 rows.
    void TrimApplicationSlots();
    // 0x761B80: the first gap in the row ids (the id after the last one; 0 when there is none).
    int  FindUnusedSlotId();
    // 0x761D40: a row for fortress dwFortressId appended to the list.
    void AddApplicationSlot(DWORD dwFortressId);
    // 0x761E50: empty rows until the list holds 8.
    void FillEmptyApplicationSlots();
    // 0x762930: the rows re-listed by column bySort, alternating ascending / descending.
    void SortApplications(BYTE bySort);

public:
    LMap<int, CIFFortressWarApplyWndSlot*>::Type    m_mapSlotsById;         // +0x7BC row id -> row
    LMap<DWORD, CIFFortressWarApplyWndSlot*>::Type  m_mapSlotsByFortress;   // +0x7C8 fortress -> row
    LList<CIFFortressWarApplyWndSlot*>::Type        m_spareSlots;           // +0x7D4 (never filled)
    CIFScrollManager*   m_pList;                // +0x7E0 control 515
    CIFWnd*             m_pInfoHeader;          // +0x7E4 control 502
    CIFWnd**            m_ppHeaders;            // +0x7E8 operator new array of HEADER_COUNT (511..513)
    BYTE*               m_pbSortAscending;      // +0x7EC operator new array of SORT_COLUMN_COUNT
    SUIEventInfo        m_info;                 // +0x7F0 the application information

private:
    CIFFortressWarApplyWnd(const CIFFortressWarApplyWnd&);            // not defined
    CIFFortressWarApplyWnd& operator=(const CIFFortressWarApplyWnd&); // not defined
};

C_ASSERT(sizeof(CIFFortressWarApplyWnd) == 0x8D8);
C_ASSERT(offsetof(CIFFortressWarApplyWnd, m_mapSlotsById)       == 0x7BC);
C_ASSERT(offsetof(CIFFortressWarApplyWnd, m_mapSlotsByFortress) == 0x7C8);
C_ASSERT(offsetof(CIFFortressWarApplyWnd, m_spareSlots)         == 0x7D4);
C_ASSERT(offsetof(CIFFortressWarApplyWnd, m_pList)              == 0x7E0);
C_ASSERT(offsetof(CIFFortressWarApplyWnd, m_ppHeaders)          == 0x7E8);
C_ASSERT(offsetof(CIFFortressWarApplyWnd, m_pbSortAscending)    == 0x7EC);
C_ASSERT(offsetof(CIFFortressWarApplyWnd, m_info)               == 0x7F0);

// 0x00EEBE00: the CIFFortressWarApplyWnd runtime-class record (defined in CIFFortressWarApplyWnd.cpp).
extern SGWndRuntimeClass g_CIFFortressWarApplyWndRuntimeClass;
