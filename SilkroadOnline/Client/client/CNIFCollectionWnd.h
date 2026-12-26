#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList
#include "CNIFMainFrame.h"

class CNIFEdit;
class CNIFScrollBar;
class CNIFCollectionMsgBox;
class CNIFCollectionItemStoryWnd;
class CNIFCollectionThemeSlot;
class CNIFCollectionItemSlot;
struct SCollectionBookTheme;
struct SCollectionBookItem;

// CNIFCollectionWnd (RTTI .?AVCNIFCollectionWnd@@, sriflib): the collection book window: a list of
// CNIFCollectionThemeSlot rows over every theme of collectionbook_theme.txt (theme scroll bar 145),
// the selected theme's description (read-only edit 53) and a grid of CNIFCollectionItemSlot cells
// over the theme's items, 4 a row (item scroll bar 983); the items the character has not collected
// show the empty picture. It owns the item-use confirmation box (CNIFCollectionMsgBox) and the item
// story window (CNIFCollectionItemStoryWnd, a child of the interface root). Own members
// +0x798..+0x827, sizeof 0x828 (factory CreateObject 0x58E2B0 allocates 2088 bytes). Runtime-class
// record 0xEE81D0 (registered at 0xD66A00), base CNIFMainFrame.
//
// Primary vtable 0xD8E344 (CNIFMainFrame's layout); overrides:
//   0 0x58B600 GetClassMetadataAddress   1 0x58B620 GetClassMetadataValue
//   2 0x58B670 ~CNIFCollectionWnd        3 0x5892E0 GetSharedDispatchMetadata
// Message map 0xD8DE70, stored by its dynamic initializer: OnKeyDown (0x589370),
// OnBindControls (0x58EAA0), OnThemeScrollChanged (0x58DC00), OnItemScrollChanged (0x58D410),
// OnCloseClicked (0x589340).
class CNIFCollectionWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x58B600): the CNIFCollectionWnd runtime-class record (0xEE81D0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x58B620): the record's +0x0C dword (0xEE81DC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x58B4C0 (scalar deleting 0x58B670 frees through MemCacheFree).
    virtual ~CNIFCollectionWnd();
    // slot 3 (0x5892E0): the message map 0xD8DE70.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x58DFA0
    CNIFCollectionWnd();

    // 0x58E2B0: factory create entry of the runtime-class record: MemCacheAlloc(0x828) + ctor; NULL
    // when the allocation fails.
    static CNIFCollectionWnd* CreateObject();
    // 0x589240: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCollectionWnd* pObject);

    // 0x5892F0 (inline in the index; CIFSlotWithHelp::ActivateInventoryItem)
    CNIFCollectionMsgBox* GetMsgBox() const { return m_pMsgBox; }

    // 0x589300 (CNIFCollectionItemSlot::DispatchInputTree): show the story window with pItem, on top.
    void ShowItemStory(const SCollectionBookItem* pItem);
    // 0x58D950 (CNIFCollectionThemeSlot::DispatchInputTree): every theme row gets the normal bar
    // picture; a non-NULL pSlot's theme becomes the selected one: its items listed, its description
    // shown, the item scroll range set for its item count, the item grid refreshed and the row
    // highlighted.
    void SelectThemeSlot(CNIFCollectionThemeSlot* pSlot);
    // 0x58DAC0 (packet handler 0x87A7B0): select the theme dwThemeId - the theme list is stepped
    // forward until its row is visible - scroll the grid to the item of index dwItemIndex and start
    // that cell's highlight.
    void ShowTheme(DWORD dwThemeId, DWORD dwItemIndex);
    // 0x58E470 (CNIFCollectionThemeSlot::OnBindControls): take pSlot as one of the theme rows (the row
    // vector is rebuilt from the row list).
    void RegisterThemeSlot(CNIFCollectionThemeSlot* pSlot);
    // 0x58E580 (CNIFCollectionItemSlot::OnBindControls): take pSlot as one of the item cells (the cell
    // vector is rebuilt from the cell list).
    void RegisterItemSlot(CNIFCollectionItemSlot* pSlot);

    // --- message-map handlers ---
    // 0x58EAA0: load the message box (child, hidden) and the story window (child of the interface
    // root, centred, hidden), bind the description edit (read-only multi-line, 12 pixels narrower than
    // its frame) and the two scroll bars, list the themes. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x58DC00 (also the theme parent's wheel): refresh the theme rows; the selected theme's row is
    // highlighted again, or nothing when it scrolled out of view.
    void OnThemeScrollChanged(int nArg1, int nArg2);
    // 0x58D410 (also the item parent's wheel): refresh the item grid.
    void OnItemScrollChanged(int nArg1, int nArg2);
    // 0x589340: hide the window; a visible message box is shown again.
    void OnCloseClicked();
    // 0x589370: Esc hides the window (handled); other keys are not handled.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);

private:
    enum
    {
        CONTROL_DESCRIPTION       = 53,
        CONTROL_THEME_SCROLL      = 145,
        CONTROL_ITEM_SCROLL       = 983,
        CONTROL_DESCRIPTION_FRAME = 1103,   // the parents of the controls above
        CONTROL_THEME_FRAME       = 1087,
        CONTROL_ITEM_FRAME        = 1112
    };
    enum { ITEMS_PER_ROW = 4, VISIBLE_ITEM_ROWS = 2 };
    enum { NIF_COLLECTION_ITEM_STORY = 212 };   // CGInterface::CenterNifWnd id of the story window

    // 0x58D0E0: fill the theme rows from the theme list at the theme scroll position.
    void RefreshThemeRows();
    // 0x58D1C0: fill the item cells from the selected theme's items at the item scroll position (4 a
    // row); an item the character has not collected and the cells past the end show the empty
    // picture.
    void RefreshItemRows();
    // 0x58E690: list every collection book theme, fill the rows, set the theme scroll range.
    void FillThemeList();

public:
    CNIFCollectionMsgBox*                       m_pMsgBox;          // +0x798 res_ui\nifcollectionmsgbox.2dt
    CNIFCollectionItemStoryWnd*                 m_pItemStoryWnd;    // +0x79C res_ui\nifcollectionitemstory.2dt
    const SCollectionBookTheme*                 m_pSelectedTheme;   // +0x7A0
    LList<CNIFCollectionThemeSlot*>::Type       m_listThemeSlots;   // +0x7A4 the registered theme rows
    LVector<CNIFCollectionThemeSlot*>::Type     m_vecThemeSlots;    // +0x7B0 ... last registered first
    LVector<const SCollectionBookTheme*>::Type  m_vecThemes;        // +0x7C0 every theme, by id
    LList<CNIFCollectionItemSlot*>::Type        m_listItemSlots;    // +0x7D0 the registered item cells
    LVector<CNIFCollectionItemSlot*>::Type      m_vecItemSlots;     // +0x7DC ... last registered first
    LVector<SCollectionBookItem*>::Type         m_vecItems;         // +0x7EC the selected theme's items
    DWORD                                       m_adwUnused7FC[8];  // +0x7FC never touched
    CNIFEdit*                                   m_pDescription;     // +0x81C control 53 (not set by the
                                                                    //        constructor)
    CNIFScrollBar*                              m_pThemeScroll;     // +0x820 control 145
    CNIFScrollBar*                              m_pItemScroll;      // +0x824 control 983

private:
    CNIFCollectionWnd(const CNIFCollectionWnd&);            // not defined
    CNIFCollectionWnd& operator=(const CNIFCollectionWnd&); // not defined
};

C_ASSERT(sizeof(CNIFCollectionWnd) == 0x828);
C_ASSERT(offsetof(CNIFCollectionWnd, m_pMsgBox)        == 0x798);
C_ASSERT(offsetof(CNIFCollectionWnd, m_pSelectedTheme) == 0x7A0);
C_ASSERT(offsetof(CNIFCollectionWnd, m_listThemeSlots) == 0x7A4);
C_ASSERT(offsetof(CNIFCollectionWnd, m_vecThemeSlots)  == 0x7B0);
C_ASSERT(offsetof(CNIFCollectionWnd, m_vecThemes)      == 0x7C0);
C_ASSERT(offsetof(CNIFCollectionWnd, m_listItemSlots)  == 0x7D0);
C_ASSERT(offsetof(CNIFCollectionWnd, m_vecItemSlots)   == 0x7DC);
C_ASSERT(offsetof(CNIFCollectionWnd, m_vecItems)       == 0x7EC);
C_ASSERT(offsetof(CNIFCollectionWnd, m_pDescription)   == 0x81C);
C_ASSERT(offsetof(CNIFCollectionWnd, m_pItemScroll)    == 0x824);

// 0x00EE81D0: the CNIFCollectionWnd runtime-class record (defined in CNIFCollectionWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFCollectionWndRuntimeClass;
