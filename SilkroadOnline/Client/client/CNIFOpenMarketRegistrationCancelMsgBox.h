#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CNIFFrame.h"

struct SGWndRuntimeClass;
class CNIFStatic;

// CNIFOpenMarketRegistrationCancelMsgBox (RTTI .?AVCNIFOpenMarketRegistrationCancelMsgBox@@, sriflib):
// the "cancel registration" question of the open market's registration page (NIF 195,
// res_ui\open_market_1_2.2dt): the question text (control 25) of one of four modes; OK (or Enter)
// carries it out through the registration page (CNIFOpenMarketRegistrationWnd::
// ExecuteEnterCancelAction). A drag area (control 20, the top 30 pixels) moves the box. sizeof 0x7AC
// (the factory CreateObject 0x5DDAE0 allocates 1964 bytes). Runtime-class record 0xEE8E50
// (registered at 0xD68D70, deleter 0x5DC960), base CNIFFrame.
//
// Primary vtable 0xD94D4C (CNIFFrame's layout); overrides:
//   0 0x5DCCB0 GetClassMetadataAddress   1 0x5DDAD0 GetClassMetadataValue
//   2 0x5DDC40 ~CNIFOpenMarketRegistrationCancelMsgBox   3 0x5DCC60 GetSharedDispatchMetadata
//   43 0x5DCD50 CloseWindow
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD94BC8 (entries stored by the dynamic initializer 0xD68DA0): OnBindControls
// (0x5DCCE0), OnKeyDown (0x5DF640), OnConfirmClicked (0x5DF510), OnCancelClicked (0x5DCD60).
class CNIFOpenMarketRegistrationCancelMsgBox : public CNIFFrame
{
public:
    // The questions (SetMode); the registration page acts on the same values.
    enum
    {
        MODE_CANCEL_ALL_WAITING     = 1,    // drop every waiting item
        MODE_CANCEL_ALL_ENTERED     = 2,    // withdraw every registration (request 0x7509, 0)
        MODE_CANCEL_ENTERED         = 3,    // withdraw the selected registration (request 0x7509, 1)
        MODE_CANCEL_WAITING         = 4,    // drop the selected waiting item
    };

    // --- CNIFFrame slot overrides ---
    // slot 0 (0x5DCCB0): the CNIFOpenMarketRegistrationCancelMsgBox runtime-class record (0xEE8E50).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5DDAD0): the record's +0x0C dword (0xEE8E5C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5DCCC0 (scalar deleting 0x5DDC40 frees through MemCacheFree).
    virtual ~CNIFOpenMarketRegistrationCancelMsgBox();
    // slot 3 (0x5DCC60): the message map 0xD94BC8.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x5DCD50): hide. 1.
    virtual char CloseWindow();

public:
    // 0x5DCC70
    CNIFOpenMarketRegistrationCancelMsgBox();

    // 0x5DDAE0: factory create entry of the runtime-class record: MemCacheAlloc(0x7AC) + ctor; NULL
    // when the allocation fails.
    static CNIFOpenMarketRegistrationCancelMsgBox* CreateObject();
    // 0x5DC960: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOpenMarketRegistrationCancelMsgBox* pObject);

    // --- message-map handlers ---
    // 0x5DCCE0: bind the question text and create the drag area. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5DF640: Enter confirms; 1 when handled, else 0.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5DF510: OK: the registration page carries out m_byMode; the box is removed.
    void OnConfirmClicked();
    // 0x5DCD60: Cancel: close (slot 43).
    void OnCancelClicked();

    // 0x5DED80 (CNIFOpenMarketRegistrationWnd::ShowEnterCancelBox): the question of byMode (MODE_*;
    // modes 3 and 4 name the item strItemName).
    void SetMode(BYTE byMode, LWString strItemName);

private:
    enum
    {
        CONTROL_MESSAGE     = 25,
        CONTROL_DRAG_AREA   = 20,
        DRAG_AREA_HEIGHT    = 30,
        NIF_CANCEL_BOX      = 195,
    };

    CNIFOpenMarketRegistrationCancelMsgBox(const CNIFOpenMarketRegistrationCancelMsgBox&);            // not defined
    CNIFOpenMarketRegistrationCancelMsgBox& operator=(const CNIFOpenMarketRegistrationCancelMsgBox&); // not defined

public:
    BYTE                m_byMode;           // +0x78C MODE_* (SetMode)
    BYTE                m_abyPad78D[3];
    CNIFWnd*            m_pDragArea;        // +0x790 control 20 (a CNIFDragableArea)
    CNIFStatic*         m_pMessage;         // +0x794 control 25
    DWORD               m_dwReserved798;    // +0x798
    DWORD               m_adwReserved79C[4];// +0x79C (ctor 0; no other access)
};

C_ASSERT(offsetof(CNIFOpenMarketRegistrationCancelMsgBox, m_byMode)    == 0x78C);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationCancelMsgBox, m_pDragArea) == 0x790);
C_ASSERT(offsetof(CNIFOpenMarketRegistrationCancelMsgBox, m_pMessage)  == 0x794);
C_ASSERT(sizeof(CNIFOpenMarketRegistrationCancelMsgBox) == 0x7AC);

// 0x00EE8E50: the CNIFOpenMarketRegistrationCancelMsgBox runtime-class record (defined in
// CNIFOpenMarketRegistrationCancelMsgBox.cpp).
extern SGWndRuntimeClass g_CNIFOpenMarketRegistrationCancelMsgBoxRuntimeClass;
