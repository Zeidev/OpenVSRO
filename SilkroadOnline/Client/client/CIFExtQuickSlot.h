#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CNIFUnderMenuBar;

// CIFExtQuickSlot (RTTI .?AVCIFExtQuickSlot@@): the extended quick-slot bar (interface window 133,
// resinfo\ifextquickslot.txt). Its ten cells (CIFExtQuickSlotSlot, controls 100..109) stand in for the
// under menu bar's quick slots 41..50. Four layouts (sections "Type1".."Type4": horizontal one row,
// horizontal two rows, vertical one row, vertical two rows), the expand button (14), the option panel
// (CIFExtQuickSlotOption, control 5, section "Option") and its options are kept in
// <program dir>\Setting\SRExtQSOption.dat. sizeof 0x378 (the factory CreateObject 0x65E940 allocates
// 888 bytes). Runtime-class record 0xEE9A28 (registered at 0xD6B950, deleter 0x65E840), base CIFWnd.
//
// Primary vtable 0xDA0464 (CIFWnd's 49 slots); overrides:
//   0 0x65E8C0 GetClassMetadataAddress   1 0x65E930 GetClassMetadataValue   2 0x65EAF0 ~CIFExtQuickSlot
//   3 0x65E860 GetSharedDispatchMetadata (message map 0xDA0410)   10 0x65F720 OnCreate
// Secondary (CTextBoard): only the dtor thunk 0x65E920.
class CIFExtQuickSlot : public CIFWnd
{
public:
    // The cell layouts (m_byLayout; LAYOUT_NONE before the first build).
    enum
    {
        LAYOUT_HORIZONTAL          = 0,   // "Type1"
        LAYOUT_HORIZONTAL_TWO_ROWS = 1,   // "Type2"
        LAYOUT_VERTICAL            = 2,   // "Type3"
        LAYOUT_VERTICAL_TWO_ROWS   = 3,   // "Type4"
        LAYOUT_NONE                = 0xFF,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x65E8C0): the CIFExtQuickSlot runtime-class record (0xEE9A28).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65E930): the record's +0x0C dword (0xEE9A34, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65EAD0 (saves the options; scalar deleting 0x65EAF0 frees through
    // MemCacheFree).
    virtual ~CIFExtQuickSlot();
    // slot 3 (0x65E860): the message map 0xDA0410.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x65F720): the layout file, the under menu bar, the saved options. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x65E870
    CIFExtQuickSlot();

    // 0x65E940: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFExtQuickSlot* CreateObject();
    // 0x65E840: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFExtQuickSlot* pObject);

    // 0x65E8D0 / 0x65E8E0 / 0x65E8F0 / 0x65E900 / 0x65E910: the option setters (applied by
    // ApplyOptions).
    void SetVerticalLayout(BYTE bVertical)              { m_bVertical = bVertical; }
    void SetTransparentBackground(BYTE bTransparent)    { m_bTransparent = bTransparent; }
    void SetSlotInteractionLocked(BYTE bLocked)         { m_bSlotsLocked = bLocked; }
    void SetWindowMovementLocked(BYTE bLocked)          { m_bWindowLocked = bLocked; }
    void SetTwoRowLayout(BYTE bTwoRows)                 { m_bTwoRows = bTwoRows; }

    // 0x65E9B0: write the options to <program dir>\Setting\SRExtQSOption.dat (version 1).
    void SaveOptions();
    // 0x65EB10: show the option panel next to the bar (created from section "Option"), or destroy it.
    void ShowOptions(BYTE bShow);
    // 0x65ECD0: expand or collapse the bar (the cells beyond the first and the expand button picture).
    void SetExpanded(BYTE bExpanded);
    // 0x65EEF0: unbind the items of the linked quick slots (the slots keep no icon).
    void ClearLinkedSlotTextures();
    // 0x65EF70: rebuild the cell layout from the options (only re-link the cells when it is unchanged)
    // and place the cells.
    void RebuildSlotLayout();
    // 0x65F390: RebuildSlotLayout, then the background alpha, the slot drag lock and the window lock.
    void ApplyOptions();
    // 0x65F580: read the saved options (defaults without the file), then ApplyOptions.
    void LoadOptions();

    // --- message-map handlers ---
    // 0x65EEA0: open or close the option panel.
    void ToggleOptions();
    // 0x65EED0: expand or collapse the bar.
    void ToggleExpanded();
    // 0x65F700 / 0x65F710: the horizontal / vertical layout chosen and the options applied.
    void SelectHorizontalLayout();
    void SelectVerticalLayout();

public:
    BYTE                m_bExpanded;        // +0x36C the bar shows all its cells (ctor 1)
    BYTE                m_bVertical;        // +0x36D vertical layout
    BYTE                m_bTwoRows;         // +0x36E two rows of five
    BYTE                m_bTransparent;     // +0x36F translucent background (alpha 110)
    BYTE                m_bSlotsLocked;     // +0x370 the cells cannot be dragged
    BYTE                m_bWindowLocked;    // +0x371 the bar cannot be moved
    BYTE                m_byLayout;         // +0x372 the built layout (LAYOUT_*, ctor LAYOUT_NONE)
    BYTE                m_pad373;           // +0x373
    CNIFUnderMenuBar*   m_pUnderMenuBar;    // +0x374 the bar owning the linked quick slots (OnCreate)

private:
    CIFExtQuickSlot(const CIFExtQuickSlot&);            // not defined
    CIFExtQuickSlot& operator=(const CIFExtQuickSlot&); // not defined
};

C_ASSERT(sizeof(CIFExtQuickSlot) == 0x378);
C_ASSERT(offsetof(CIFExtQuickSlot, m_bExpanded) == 0x36C);
C_ASSERT(offsetof(CIFExtQuickSlot, m_bTwoRows) == 0x36E);
C_ASSERT(offsetof(CIFExtQuickSlot, m_bWindowLocked) == 0x371);
C_ASSERT(offsetof(CIFExtQuickSlot, m_byLayout) == 0x372);
C_ASSERT(offsetof(CIFExtQuickSlot, m_pUnderMenuBar) == 0x374);

// 0x00EE9A28: the CIFExtQuickSlot runtime-class record (defined in CIFExtQuickSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFExtQuickSlotRuntimeClass;
