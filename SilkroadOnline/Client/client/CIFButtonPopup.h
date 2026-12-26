#pragma once

#include <windows.h>          // RECT
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LMap, LWString
#include "CIFStatic.h"

class CGWnd;

// CIFButtonPopup (RTTI .?AVCIFButtonPopup@@): a popup column of text buttons (the world map's
// "return to ..." destination list). A CIFStatic that creates one CIFButton per AddPopupButton,
// stacked top to bottom, and sizes itself to the widest button and the summed heights. Every button
// gets the control id 100, 101, ...; slot 4 folds those ids onto the one message-map id 100, whose
// handler sends the chosen button's user value to the parent as command 0x807A. sizeof 0x3B4 (the
// factory CreateObject 0x6320C0 allocates 948 bytes). Runtime-class record 0xEE94B8 (registered
// under CIFStatic's 0xEE9720).
//
// Primary vtable 0xD9A964 (52 slots = CIFStatic's); overrides:
//   0 0x631FC0 GetClassMetadataAddress   1 0x631FE0 GetClassMetadataValue   2 0x6320A0 ~CIFButtonPopup
//   3 0x630D70 GetSharedDispatchMetadata 4 0x630F30 ReturnMinusOneForArgument (button ids -> 100)
//  10 0x630D80 OnCreate
// Secondary (CTextBoard): only slot 0 0x631FD0 (dtor thunk).
class CIFButtonPopup : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x631FC0): the CIFButtonPopup runtime-class record (0xEE94B8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x631FE0): the record's +0x0C dword (0xEE94C4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x631EE0 (scalar deleting 0x6320A0 frees through MemCacheFree): the
    // buttons are scheduled for deletion (ResetPopupButtons).
    virtual ~CIFButtonPopup();
    // slot 3 (0x630D70): the CIFButtonPopup message map (0xD9A8E4).
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x630F30): a button id (100 .. 99 + buttons) becomes the selection and maps to the
    // message-map id 100; any other id gives 0.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x630D80): creation hook, accept (AL=1).
    virtual char OnCreate(int nParam);

public:
    // 0x631FF0
    CIFButtonPopup();

    // 0x6320C0: factory create entry of the runtime-class record: MemCacheAlloc(0x3B4) + ctor; NULL
    // when the allocation fails.
    static CIFButtonPopup* CreateObject();
    // 0x630D50 (one body with CIFBubbleWindow::DestroyObject): deleting destructor (slot 2, flags 1)
    // on a non-null object.
    static void DestroyObject(CIFButtonPopup* pObject);

    // 0x631BC0: delete every button (CGWnd::ScheduleWindowDelete), forget their values, restart the
    // ids at 100 and shrink the popup to the empty content extent.
    void ResetPopupButtons();
    // 0x631D60: append a button of nWidth x nHeight below the others, with the picture
    // "map_return.ddj" and the text of the text key strTextKey; dwValue is sent to the parent when it
    // is clicked. The popup grows to the widest button and the summed heights.
    void AddPopupButton(unsigned short nWidth, unsigned short nHeight, LWString strTextKey, DWORD dwValue);

    // --- message-map handlers ---
    // 0x6319A0 (id 100): the selected button's value goes to the parent as command 0x807A.
    int  OnPopupItemSelected();

    enum
    {
        BUTTON_ID_FIRST     = 100,      // the first button's control id and the message-map id
        CMD_ITEM_SELECTED   = 0x807A    // command sent to the parent (wParam = the button's value)
    };

public:
    int                         m_nNextButtonId;    // +0x380 the next button's control id (100)
    RECT                        m_rcContent;        // +0x384 {0, 0, widest button, summed heights}
    int                         m_nSelectedId;      // +0x394 control id of the last button clicked (0)
    LVector<CGWnd*>::Type       m_vecButtons;       // +0x398 the buttons, top to bottom
    LMap<int, DWORD>::Type      m_mapButtonValues;  // +0x3A8 control id -> value sent on a click

private:
    CIFButtonPopup(const CIFButtonPopup&);              // not defined
    CIFButtonPopup& operator=(const CIFButtonPopup&);   // not defined
};

C_ASSERT(offsetof(CIFButtonPopup, m_nNextButtonId)   == 0x380);
C_ASSERT(offsetof(CIFButtonPopup, m_rcContent)       == 0x384);
C_ASSERT(offsetof(CIFButtonPopup, m_nSelectedId)     == 0x394);
C_ASSERT(offsetof(CIFButtonPopup, m_vecButtons)      == 0x398);
C_ASSERT(offsetof(CIFButtonPopup, m_mapButtonValues) == 0x3A8);
C_ASSERT(sizeof(CIFButtonPopup) == 0x3B4);

// 0x00EE94B8: the CIFButtonPopup runtime-class record (defined in CIFButtonPopup.cpp).
extern SGWndRuntimeClass g_CIFButtonPopupRuntimeClass;
