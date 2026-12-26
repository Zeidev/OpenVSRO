#pragma once

#include <stddef.h>           // offsetof
#include "CNIFFrame.h"

struct SGWndRuntimeClass;
class CNIFStatic;
class CNIFEdit;
struct SMarketEntry;

// CNIFOpenMarketSearchPriceMsgBox (RTTI .?AVCNIFOpenMarketSearchPriceMsgBox@@, sriflib): the
// purchase box of the open market search page (NIF 199, res_ui\open_market_1_4.2dt): the selected
// search result shows here (icon 7/10, name 11/15, quantity edit 11/17, price edit 11/16); OK (or
// Enter) asks the server to buy it (CNIFOpenMarketSearchWnd::SendBuyRequest). The same layout as
// CNIFOpenMarketRegistrationPriceMsgBox. A drag area (control 20, the top 30 pixels) moves the box.
// sizeof 0x7A8 (the factory CreateObject 0x5E8900 allocates 1960 bytes). Runtime-class record
// 0xEE9118 (registered at 0xD69150, deleter 0x5E7840), base CNIFFrame.
//
// Primary vtable 0xD9549C (CNIFFrame's layout); overrides:
//   0 0x5E79F0 GetClassMetadataAddress   1 0x5E88F0 GetClassMetadataValue
//   2 0x5E8970 ~CNIFOpenMarketSearchPriceMsgBox   3 0x5E79A0 GetSharedDispatchMetadata
//   43 0x5E7AE0 CloseWindow
// Secondary (CNIFTextBoard) 0xD95454: only the destructor thunk.
// Message map 0xD95434 (entries stored by the dynamic initializer 0xD69180): OnBindControls
// (0x5E7A20), OnKeyDown (0x5F17F0), OnConfirmClicked (0x5F15C0), OnCancelClicked (0x5E7AF0).
class CNIFOpenMarketSearchPriceMsgBox : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5E79F0): the CNIFOpenMarketSearchPriceMsgBox runtime-class record (0xEE9118).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5E88F0): the record's +0x0C dword (0xEE9124, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5E7A00 (scalar deleting 0x5E8970 frees through MemCacheFree).
    virtual ~CNIFOpenMarketSearchPriceMsgBox();
    // slot 3 (0x5E79A0): the message map 0xD95434.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x5E7AE0): hide. 1.
    virtual char CloseWindow();

public:
    // 0x5E79B0
    CNIFOpenMarketSearchPriceMsgBox();

    // 0x5E8900: factory create entry of the runtime-class record: MemCacheAlloc(0x7A8) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketSearchPriceMsgBox* CreateObject();
    // 0x5E7840: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketSearchPriceMsgBox* pObject);

    // --- message-map handlers ---
    // 0x5E7A20: bind the icon, the name, the two edits and create the drag area. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5F17F0: Enter confirms; 1 when handled, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5F15C0: OK: the search page asks to buy its selected entry; the box is removed.
    void OnConfirmClicked();
    // 0x5E7AF0: Cancel: close (slot 43).
    void OnCancelClicked();

    // 0x5EA440 (CNIFOpenMarketSearchWnd::OnBuyClicked): show pEntry: icon, name, the quantity (1 ..
    // its count) and its price in the price edit (1 .. 9 999 999 999) with the focus.
    void SetItem(const SMarketEntry* pEntry);

private:
    enum
    {
        CONTROL_ICON_GROUP  = 7,
        CONTROL_ICON        = 10,   // in group 7
        CONTROL_EDIT_GROUP  = 11,
        CONTROL_NAME        = 15,   // in group 11
        CONTROL_QUANTITY    = 17,   // in group 11
        CONTROL_PRICE       = 16,   // in group 11
        CONTROL_DRAG_AREA   = 20,
        DRAG_AREA_HEIGHT    = 30,
        NIF_PURCHASE_BOX    = 199,
    };

    CNIFOpenMarketSearchPriceMsgBox(const CNIFOpenMarketSearchPriceMsgBox&);            // not defined
    CNIFOpenMarketSearchPriceMsgBox& operator=(const CNIFOpenMarketSearchPriceMsgBox&); // not defined

public:
    DWORD               m_dwReserved78C;    // +0x78C (ctor 0; no other access)
    DWORD               m_dwReserved790;    // +0x790
    CNIFWnd*            m_pDragArea;        // +0x794 control 20 (a CNIFDragableArea)
    CNIFWnd*            m_pIcon;            // +0x798 control 7/10 (ctor NULL)
    CNIFStatic*         m_pName;            // +0x79C control 11/15 (ctor NULL)
    CNIFEdit*           m_pQuantityEdit;    // +0x7A0 control 11/17 (ctor NULL)
    CNIFEdit*           m_pPriceEdit;       // +0x7A4 control 11/16 (ctor NULL)
};

C_ASSERT(offsetof(CNIFOpenMarketSearchPriceMsgBox, m_pDragArea)     == 0x794);
C_ASSERT(offsetof(CNIFOpenMarketSearchPriceMsgBox, m_pIcon)         == 0x798);
C_ASSERT(offsetof(CNIFOpenMarketSearchPriceMsgBox, m_pPriceEdit)    == 0x7A4);
C_ASSERT(sizeof(CNIFOpenMarketSearchPriceMsgBox) == 0x7A8);

// 0x00EE8E30: the CNIFOpenMarketSearchPriceMsgBox runtime-class record (defined in
// CNIFOpenMarketSearchPriceMsgBox.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketSearchPriceMsgBoxRuntimeClass;
