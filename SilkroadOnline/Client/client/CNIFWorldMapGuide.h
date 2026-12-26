#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LMap
#include "CNIFFrame.h"

struct SGWndRuntimeClass;
class CNIFWorldMapGuideMainSlot;
class CNIFWorldMapGuideSubSlot;
class CIFSelectableArea;
class CIFScrollManager;
class CWorldMapGuideData;

// CNIFWorldMapGuide (RTTI .?AVCNIFWorldMapGuide@@, sriflib): the guide panel of the world map
// (CNIFWorldMap +0x229A4). One category button per "#section" row of worldmapguidedata.txt
// (CIFSelectableArea 100 * kind); the "local" category (kind 2) lists the AREA guides, the "hunting"
// category (kind 3) the MONSTER guides, as main slots (CNIFWorldMapGuideMainSlot) with their
// entries (CNIFWorldMapGuideSubSlot) in a scroll manager (control 22). The control id of a slot is
// its sort key (the guide's Chinese / European order column). Expanding a main slot shows its
// entries; selecting an entry focuses the world map on the place (or shows the monster area).
// sizeof 0xC08 (the factory CreateObject 0x629530 allocates 3080 bytes). Runtime-class record
// 0xEE935C (registered at 0xD6A240, deleter 0x625CA0), base CNIFFrame.
//
// Primary vtable 0xD99E5C (CNIFFrame's layout); overrides:
//   0 0x629390 GetClassMetadataAddress   1 0x6293B0 GetClassMetadataValue
//   2 0x629510 ~CNIFWorldMapGuide        3 0x625CD0 GetSharedDispatchMetadata
//   4 0x625CE0 ReturnMinusOneForArgument 10 0x625D20 OnCreate
// Secondary (CNIFTextBoard, 0xD99E14): only the destructor thunk.
// Message map 0xD99DDC (entries stored by the dynamic initializer 0xD6A250): OnBindControls
// (0x6290D0), OnCategorySelected (0x628E40, id 100), OnEntryExpand (0x628850), OnEntrySelected
// (0x628F10).
class CNIFWorldMapGuide : public CNIFFrame
{
public:
    // SelectCategory modes (the category button index + 2).
    enum
    {
        CATEGORY_LOCAL   = 2,   // the AREA guides
        CATEGORY_HUNTING = 3,   // the MONSTER guides
    };

    // --- CNIFFrame slot overrides ---
    // slot 0 (0x629390): the CNIFWorldMapGuide runtime-class record (0xEE935C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6293B0): the record's +0x0C dword (0xEE9368, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x629230 (scalar deleting 0x629510 frees through MemCacheFree).
    virtual ~CNIFWorldMapGuide();
    // slot 3 (0x625CD0): the message map 0xD99DDC.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x625CE0): the message-map id of a control: 100 .. 999 (the category buttons) share
    // 100, 1000 .. 29999 (the slots) share 80; others -1.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x625D20): CNIFFrame::OnCreate; 1.
    virtual char OnCreate(int nParam);

public:
    // 0x6293C0
    CNIFWorldMapGuide();

    // 0x629530: factory create entry of the runtime-class record: MemCacheAlloc(0xC08) + ctor; NULL
    // when the allocation fails.
    static CNIFWorldMapGuide* CreateObject();
    // 0x625CA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFWorldMapGuide* pObject);

    // --- message-map handlers ---
    // 0x6290D0: the scroll manager (control 22, 8 rows of 30), the guide indexes, the selected
    // category's slots, the category buttons. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x628E40: a category button was clicked: it becomes the selected one and its slots are shown.
    void OnCategorySelected();
    // 0x628850: a main slot was clicked: it collapses, or it expands (the previous one collapses).
    void OnEntryExpand(const int* pInfo, const void* pArgument);
    // 0x628F10: an entry was clicked: the world map shows it (a changed selection only).
    void OnEntrySelected(const int* pInfo, const void* pArgument);

    // --- members ---
    // 0x627540: every slot is deleted; the slot lists and maps are emptied.
    void ClearGuideEntries();
    // 0x627670: the entries of the expanded main slot leave the scroll manager (hidden); the selected
    // entry is unselected.
    void CollapseExpandedEntries();
    // 0x6279A0: one category button per guide section ("<code>.ddj" selected, "<code minus 6>off.ddj"
    // otherwise, the section text as the tooltip); the first one selected.
    void CreateCategoryButtons();
    // 0x627EC0: the location / hunting maps of the AREA / MONSTER guides, keyed by the order column
    // of the local player's country (Chinese / European).
    void BuildGuideIndexes();
    // 0x628070: the slots of the local category (main slots and their hidden entries).
    void CreateLocationEntries();
    // 0x628360: the slots of the hunting category; an entry shows "Lv.<level> <monster>" in the
    // colour of the level difference to the local player.
    void CreateHuntingEntries();
    // 0x628A20: the world map shows the place of the AREA guide dwEntryId (its map, or the local-info
    // position scrolled into view).
    void FocusLocationOnMap(DWORD dwEntryId);
    // 0x628D30: the world map shows the monster area of the MONSTER guide dwEntryId.
    void FocusHuntingAreaOnMap(DWORD dwEntryId);
    // 0x628E10: the slots of category nMode (CATEGORY_*) replace the current ones.
    void SelectCategory(int nMode);
    // 0x628EC0 (CNIFWorldMap): back to the first category.
    void ResetCategory();

private:
    enum
    {
        CONTROL_SCROLL_MANAGER = 22,
        MAP_ID_CATEGORY        = 100,
        MAP_ID_SLOT            = 80,
    };

    typedef LList<CNIFWnd*>::Type                       WndList;
    typedef LMap<DWORD, CNIFWnd*>::Type                 WndById;
    typedef LList<CNIFWorldMapGuideSubSlot*>::Type      SubSlotList;
public:   // CNIFWorldMap walks the guides
    typedef LMap<DWORD, CWorldMapGuideData*>::Type      GuideByKey;
private:

public:
    CNIFWorldMapGuideMainSlot*  m_pCurrentMainSlot;     // +0x78C the main slot being filled (Create*Entries)
    CNIFWorldMapGuideSubSlot*   m_pCurrentSubSlot;      // +0x790 the entry being filled
    WndList                     m_listEntries;          // +0x794 every slot (deleted by ClearGuideEntries)
    WndById                     m_mapEntriesById;       // +0x7A0 the slots by control id
    SubSlotList                 m_listExpanded;         // +0x7AC the shown entries of the expanded main slot
    GuideByKey                  m_mapHunting;           // +0x7B8 the MONSTER guides by order key
    GuideByKey                  m_mapLocations;         // +0x7C4 the AREA guides by order key
    CNIFWorldMapGuideMainSlot*  m_pExpandedSlot;        // +0x7D0 (ctor NULL)
    CNIFWorldMapGuideSubSlot*   m_pSelectedEntry;       // +0x7D4 (ctor NULL)
    CIFSelectableArea**         m_apCategoryButtons;    // +0x7D8 m_nCategoryCount buttons (malloc'ed; ctor NULL)
    CIFScrollManager*           m_pScrollManager;       // +0x7DC control 22
    int                         m_nCategoryCount;       // +0x7E0
    RECT                        m_rcSlot;               // +0x7E4 the rectangle of a new slot {0, 0, 248, 28}
    int                         m_nSelectedCategory;    // +0x7F4 the button index (ctor 0)
    BYTE                        m_abyUnused7F8[0x410];  // +0x7F8 .. +0xC07 never touched by the class

private:
    CNIFWorldMapGuide(const CNIFWorldMapGuide&);            // not defined
    CNIFWorldMapGuide& operator=(const CNIFWorldMapGuide&); // not defined
};

C_ASSERT(sizeof(CNIFWorldMapGuide) == 0xC08);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_pCurrentMainSlot)  == 0x78C);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_listEntries)       == 0x794);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_mapEntriesById)    == 0x7A0);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_listExpanded)      == 0x7AC);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_mapHunting)        == 0x7B8);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_mapLocations)      == 0x7C4);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_pExpandedSlot)     == 0x7D0);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_apCategoryButtons) == 0x7D8);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_rcSlot)            == 0x7E4);
C_ASSERT(offsetof(CNIFWorldMapGuide, m_nSelectedCategory) == 0x7F4);

// 0x00EE935C: the CNIFWorldMapGuide runtime-class record (defined in CNIFWorldMapGuide.cpp).
extern SGWndRuntimeClass g_CNIFWorldMapGuideRuntimeClass;
