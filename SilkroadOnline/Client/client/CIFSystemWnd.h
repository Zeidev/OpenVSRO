#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;

// CIFSystemWnd (RTTI .?AVCIFSystemWnd@@, IFSystemWnd.cpp): the system menu (resinfo\ifsystemwnd.txt):
// the option window (10), the help (11), an unused button (12, deleted at creation), the restart
// (13) and the exit (14) buttons, stacked from the top in the order of their menu rows. ESC closes
// it. sizeof 0x7DC (the factory CreateObject 0x6F6B20 allocates 2012 bytes). Runtime-class record
// 0xEEB138 (registered at 0xD6E3A0, deleter 0x6F50D0), base CIFMainFrame.
//
// Primary vtable 0xDAC4FC (CIFMainFrame's 50 slots); overrides:
//   0 0x6F6A40 GetClassMetadataAddress   1 0x6F6A60 GetClassMetadataValue   2 0x6F6B00 ~CIFSystemWnd
//   3 0x6F50F0 GetSharedDispatchMetadata 10 0x6F6610 OnCreate
// Secondary (CTextBoard, 0xDAC4B4): only slot 0 0x6F6A50 (dtor thunk).
// Message map 0xDAC468 (entries 0xEBA910, handlers filled by the dynamic initializer 0xD6E3B0):
//   message 0x102 (WM_CHAR) -> OnChar (0x6F5160), control 10 -> OnOptionButton (0x6F5190), 11 ->
//   OnHelpButton (0x6F51C0), 12 -> an empty stub (0x6F51E0), 13 -> OnRestartButton (0x6F51F0), 14 ->
//   OnExitButton (0x6F5260).
class CIFSystemWnd : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_SHADOW_FRAME = 5,   // the frames stretched to the menu height
        CONTROL_FRAME        = 6,
        CONTROL_OPTION       = 10,
        CONTROL_HELP         = 11,
        CONTROL_UNUSED       = 12,
        CONTROL_RESTART      = 13,
        CONTROL_EXIT         = 14,
        MENU_ROW_COUNT       = 5,
        NIF_OPTION           = 98,  // the option window (res_ui\optionwnd.2dt)
        RESTART_TO_SELECT    = 2,   // SendRestartRequest types
        RESTART_TO_EXIT      = 1,
    };
    typedef LMap<BYTE, BYTE>::Type RowMap;   // menu row -> control id

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6F6A40): the CIFSystemWnd runtime-class record (0xEEB138).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6F6A60): the record's +0x0C dword (0xEEB144, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6F69A0 (scalar deleting 0x6F6B00 frees through MemCacheFree).
    virtual ~CIFSystemWnd();
    // slot 3 (0x6F50F0): the message map 0xDAC468.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6F6610): CIFMainFrame::OnCreate, the layout; the buttons of the menu rows placed one
    // under the other and the window / frames sized to them. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x6F6A70
    CIFSystemWnd();

    // 0x6F6B20: factory create entry of the runtime-class record: MemCacheAlloc(0x7DC) + ctor; NULL
    // when the allocation fails.
    static CIFSystemWnd* CreateObject();
    // 0x6F50D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSystemWnd* pObject);

    // --- message-map handlers ---
    // 0x6F51E0: control 12: an empty handler.
    void OnUnusedClicked();
    // 0x6F5160 (WM_CHAR): ESC hides the menu; any other key is passed on (CGWndBase::s_nInputSkipOnce).
    int  OnChar(int nChar, int nRepeat, int nFlags);
    // 0x6F5190 (control 10): the option window toggled.
    void OnOptionButton();
    // 0x6F51C0 (control 11): the menu hides and the help window toggles.
    void OnHelpButton();
    // 0x6F51F0 (control 13): back to the character selection (restart type 2); a running enchant
    // stops first.
    void OnRestartButton();
    // 0x6F5260 (control 14): leave the game (restart type 1); a running enchant stops first.
    void OnExitButton();

    // 0x6F5100: bShow: the option window (NIF 98) is loaded, centred and brought up, the menu hides;
    // else it is removed.
    void ToggleOptionWnd(char bShow);

public:
    CIFWnd*     m_pOptionButton;        // +0x7BC control 10
    CIFWnd*     m_pHelpButton;          // +0x7C0 control 11
    CIFWnd*     m_pUnusedButton;        // +0x7C4 control 12 (deleted by OnCreate)
    CIFWnd*     m_pRestartButton;       // +0x7C8 control 13
    CIFWnd*     m_pExitButton;          // +0x7CC control 14
    RowMap      m_mapRows;              // +0x7D0 the menu rows (0, 1, 3, 4)

private:
    CIFSystemWnd(const CIFSystemWnd&);            // not defined
    CIFSystemWnd& operator=(const CIFSystemWnd&); // not defined
};

C_ASSERT(sizeof(CIFSystemWnd) == 0x7DC);
C_ASSERT(offsetof(CIFSystemWnd, m_pOptionButton) == 0x7BC);
C_ASSERT(offsetof(CIFSystemWnd, m_pExitButton)   == 0x7CC);
C_ASSERT(offsetof(CIFSystemWnd, m_mapRows)       == 0x7D0);

// 0x00EEB138: the CIFSystemWnd runtime-class record (defined in CIFSystemWnd.cpp).
extern SGWndRuntimeClass g_CIFSystemWndRuntimeClass;
