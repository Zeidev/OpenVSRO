#pragma once

#include <stddef.h>           // offsetof
#include "CNIFFrame.h"

struct SGWndRuntimeClass;
class CNIFStatic;
class CNIFEdit;
class CIFSlotWithHelp;

// CNIFOpenMarketRegistrationPriceMsgBox (RTTI .?AVCNIFOpenMarketRegistrationPriceMsgBox@@, sriflib):
// the asking-price box of the open market's registration page (NIF 194, res_ui\open_market_1_1.2dt):
// an inventory item dropped on a registration row shows here (icon 7/10, name 11/15, quantity edit
// 11/17); OK (or Enter) registers it at the price typed into edit 11/16 as a waiting item of the
// row. A drag area (control 20, the top 30 pixels) moves the box. sizeof 0x7A8 (the factory
// CreateObject 0x5DDA60 allocates 1960 bytes). Runtime-class record 0xEE8E30 (registered at
// 0xD68CA0, deleter 0x5DC940), base CNIFFrame.
//
// Primary vtable 0xD94C34 (CNIFFrame's layout); overrides:
//   0 0x5DCB50 GetClassMetadataAddress   1 0x5DDA50 GetClassMetadataValue
//   2 0x5DDC20 ~CNIFOpenMarketRegistrationPriceMsgBox   3 0x5DCB00 GetSharedDispatchMetadata
//   43 0x5DCC40 CloseWindow
// Secondary (CNIFTextBoard) 0xD94BEC: only the destructor thunk.
// Message map 0xD94BC0 (entries stored by the dynamic initializer 0xD68CD0): OnBindControls
// (0x5DCB80), OnKeyDown (0x5E4140), OnConfirmClicked (0x5E3D50), OnCancelClicked (0x5DCC50).
class CNIFOpenMarketRegistrationPriceMsgBox : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5DCB50): the CNIFOpenMarketRegistrationPriceMsgBox runtime-class record (0xEE8E30).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5DDA50): the record's +0x0C dword (0xEE8E3C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5DCB60 (scalar deleting 0x5DDC20 frees through MemCacheFree).
    virtual ~CNIFOpenMarketRegistrationPriceMsgBox();
    // slot 3 (0x5DCB00): the message map 0xD94BC0.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x5DCC40): hide. 1.
    virtual char CloseWindow();

public:
    // 0x5DCB10
    CNIFOpenMarketRegistrationPriceMsgBox();

    // 0x5DDA60: factory create entry of the runtime-class record: MemCacheAlloc(0x7A8) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketRegistrationPriceMsgBox* CreateObject();
    // 0x5DC940: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketRegistrationPriceMsgBox* pObject);

    // --- message-map handlers ---
    // 0x5DCB80: bind the icon, the name, the two edits and create the drag area. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5E4140: Enter confirms; 1 when handled, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5E3D50: OK: the registration page registers the dropped item at the typed price; the box is
    // removed.
    void OnConfirmClicked();
    // 0x5DCC50: Cancel: close (slot 43).
    void OnCancelClicked();

    // 0x5DF790 (CNIFOpenMarketRegistrationWnd::OpenRegistrationDialog): show the item of pSource (the
    // inventory slot dropped on row nRow): icon, name, the quantity (1 .. its count) and a price edit
    // (1 .. 9 999 999 999) with the focus.
    void SetItem(CIFSlotWithHelp* pSource, int nRow);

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
        NIF_PRICE_BOX       = 194,
    };

    CNIFOpenMarketRegistrationPriceMsgBox(const CNIFOpenMarketRegistrationPriceMsgBox&);            // not defined
    CNIFOpenMarketRegistrationPriceMsgBox& operator=(const CNIFOpenMarketRegistrationPriceMsgBox&); // not defined

public:
    CIFSlotWithHelp*    m_pSource;          // +0x78C the inventory slot dropped (ctor NULL)
    DWORD               m_dwReserved790;    // +0x790
    CNIFWnd*            m_pDragArea;        // +0x794 control 20 (a CNIFDragableArea)
    CNIFWnd*            m_pIcon;            // +0x798 control 7/10 (ctor NULL)
    CNIFStatic*         m_pName;            // +0x79C control 11/15 (ctor NULL)
    CNIFEdit*           m_pQuantityEdit;    // +0x7A0 control 11/17 (ctor NULL)
    CNIFEdit*           m_pPriceEdit;       // +0x7A4 control 11/16 (ctor NULL)
};

C_ASSERT(offsetof(CNIFOpenMarketRegistrationPriceMsgBox, m_pSource)       == 0x78C);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationPriceMsgBox, m_pDragArea)     == 0x794);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationPriceMsgBox, m_pIcon)         == 0x798);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationPriceMsgBox, m_pPriceEdit)    == 0x7A4);
C_ASSERT(sizeof(CNIFOpenMarketRegistrationPriceMsgBox) == 0x7A8);

// 0x00EE8E30: the CNIFOpenMarketRegistrationPriceMsgBox runtime-class record (defined in
// CNIFOpenMarketRegistrationPriceMsgBox.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketRegistrationPriceMsgBoxRuntimeClass;
