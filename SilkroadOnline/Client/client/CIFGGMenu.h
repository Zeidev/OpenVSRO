#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LList
#include "CIFFrame.h"

class CIFGameGuide;
class CIFScrollManager;
class CIFSelectableArea;
struct SGWndRuntimeClass;

// CIFGGMenu (RTTI .?AVCIFGGMenu@@): the entry menu of the game guide window (CIFGameGuide's control 13,
// "resinfo\ifggmenu.txt"). Three tabs (game guide / event guide / quest guide, controls 100..102) pick
// the category; its gameguidedata.txt rows become heading rows (CIFGGMainSlot) and entry rows
// (CIFGGSubSlot) in a scroll manager (13). A heading lists / hides its entries; an entry shows its text
// in the window. Event entries are those the player's event mask allows; quest guide entries are
// those of the quests the player can take (available up to level + 10, or running), coloured by level.
// sizeof 0x7E4 (the factory CreateObject 0x768C20 allocates 2020 bytes). Runtime-class record
// 0xEEBEE0 (registered at 0xD70D70, deleter 0x7660D0), base CIFFrame.
//
// Primary vtable 0xDB81FC (CIFFrame's 50 slots); overrides:
//   0 0x768B00 GetClassMetadataAddress   1 0x768B20 GetClassMetadataValue   2 0x768C00 ~CIFGGMenu
//   3 0x7660F0 GetSharedDispatchMetadata 4 0x766100 ReturnMinusOneForArgument (control id resolver)
//  10 0x7685A0 OnCreate
// Message map 0xDB7D74 (base CIFFrame's, entries 0xEBDDC0, handlers stored by the dynamic initializer
// 0xD70D80): message 1 (click) of control 100 (a tab) MSGSIG 0xC -> OnCategoryClicked (0x7688B0);
// command 0x806C of control 1 (a heading) MSGSIG 0x26 -> OnMainSlotClicked (0x766FB0); command 0x806D
// of control 1 (an entry) MSGSIG 0x26 -> OnSubSlotClicked (0x767340); command 1 of control 13 (the
// scroll manager) MSGSIG 0x26 -> OnScrollCommand (0x766130, empty).
class CIFGGMenu : public CIFFrame
{
public:
    enum
    {
        CONTROL_SCROLL    = 13,
        CONTROL_TAB_FIRST = 100,   // 100 .. 102
        CONTROL_ROW       = 1,     // every heading / entry row (their own ids resolve to 1)
        TAB_COUNT         = 3,
    };
    enum
    {
        CATEGORY_GAME  = 0,
        CATEGORY_EVENT = 1,
        CATEGORY_QUEST = 2,
    };
    enum
    {
        EVENT_ID_BASE    = 50000,    // event entry ids are 50000 + the event number
        QUEST_GUIDE_BASE = 100000,   // quest guide rows start here
    };

    typedef LMap<DWORD, CIFWnd*>::Type  SlotMap;    // row id -> heading / entry window
    typedef LList<CIFWnd*>::Type        SlotList;

    // --- CIFFrame slot overrides ---
    // slot 0 (0x768B00): the CIFGGMenu runtime-class record (0xEEBEE0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x768B20): the record's +0x0C dword (0xEEBEEC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x768A10 (scalar deleting 0x768C00 frees through MemCacheFree).
    virtual ~CIFGGMenu();
    // slot 3 (0x7660F0): the CIFGGMenu message map (0xDB7D74).
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x766100): the control id the message map is searched with: the scroll manager (13)
    // -1, the tabs (100..102) 100, every other child (the rows) 1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x7685A0): CIFFrame's, the "Create" controls of "resinfo\ifggmenu.txt", the scroll
    // manager's grid (rows of 30 px, 11 visible), the three tabs; the current category listed. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x768B30
    CIFGGMenu();

    // 0x768C20: factory create entry of the runtime-class record: MemCacheAlloc(0x7E4) + ctor; NULL
    // when the allocation fails.
    static CIFGGMenu* CreateObject();
    // 0x7660D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGGMenu* pObject);

    // --- message-map handlers ---
    // 0x7688B0: a tab: its category listed (when it changes) and the window's title / layout set.
    void OnCategoryClicked();
    // 0x766FB0: a heading: its entries listed under it (the other headings closed) or hidden again.
    void OnMainSlotClicked(const int* pInfo, const void* pArgument);
    // 0x767340: an entry: selected (the others not), its text shown (the quest guide also shows the
    // full title as the description).
    void OnSubSlotClicked(const int* pInfo, const void* pArgument);
    // 0x766130: nothing.
    void OnScrollCommand(const int* pInfo, const void* pArgument);

    // 0x766140
    int  GetSelectedCategory() const { return m_nCategory; }
    // 0x7682D0: tab nCategory selected, its rows listed, the start page shown (m_nCategory is not
    // changed).
    void SelectCategory(int nCategory);
    // 0x768290: the rows of nCategory (CATEGORY_*) built.
    void PopulateCategory(int nCategory);
    // 0x768330: the event category with event nEvent's entry opened and shown. An unknown event only
    // logs the event entries that exist.
    void SelectEventGuide(DWORD nEvent);
    // 0x768100: the entry of event nEvent added (unless listed) from gameguidedata.txt.
    void AddEventGuideSlot(DWORD nEvent);

private:
    // 0x766D90: every row scheduled for deletion and forgotten.
    void ClearGuideSlots();
    // 0x7675A0: the game guide rows (ids below 50000).
    void BuildGameGuideSlots();
    // 0x767730: the event entries the player's event mask allows (ids above 50000).
    void BuildEventGuideSlots();
    // 0x7678D0: the quest guide rows (ids from 100000) of the quests the player can take.
    void BuildQuestGuideSlots();
    // 0x766340 (stdcall free function of the original): the event rows' text keys swapped for the
    // player's country (Europe / China).
    static void ApplyCountryGuideText(DWORD dwGuideId);

    // The window this menu belongs to.
    CIFGameGuide* GetGuideWnd() const;

public:
    int                     m_nCategory;     // +0x7B0 CATEGORY_* (the selected tab)
    DWORD                   m_dw7B4;         // +0x7B4 (ctor 0; not read)
    SlotMap                 m_mapSlots;      // +0x7B8 every row by its id
    SlotList                m_lstSlots;      // +0x7C4 every row in creation order (owned: deleted in ClearGuideSlots)
    SlotList                m_lstShownEntries; // +0x7D0 the entries listed under the open heading
    CIFSelectableArea**     m_ppTabs;        // +0x7DC the three tabs (operator new(12))
    CIFScrollManager*       m_pScroll;       // +0x7E0 control 13

private:
    CIFGGMenu(const CIFGGMenu&);            // not defined
    CIFGGMenu& operator=(const CIFGGMenu&); // not defined
};

C_ASSERT(offsetof(CIFGGMenu, m_nCategory)       == 0x7B0);
C_ASSERT(offsetof(CIFGGMenu, m_mapSlots)        == 0x7B8);
C_ASSERT(offsetof(CIFGGMenu, m_lstSlots)        == 0x7C4);
C_ASSERT(offsetof(CIFGGMenu, m_lstShownEntries) == 0x7D0);
C_ASSERT(offsetof(CIFGGMenu, m_ppTabs)          == 0x7DC);
C_ASSERT(offsetof(CIFGGMenu, m_pScroll)         == 0x7E0);
C_ASSERT(sizeof(CIFGGMenu) == 0x7E4);

// 0x00EEBEE0: the CIFGGMenu runtime-class record (defined in CIFGGMenu.cpp).
extern SGWndRuntimeClass g_CIFGGMenuRuntimeClass;
