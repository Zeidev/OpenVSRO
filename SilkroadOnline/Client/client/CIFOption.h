#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

class CIFSelectableArea;
struct SGWndRuntimeClass;

// CIFOption (RTTI .?AVCIFOption@@): the option window ("resinfo\ifoption.txt"): five tabs (controls
// 100..104: video, audio, camera, input, game) over the five pages (controls 10..14: CIFOption_Video,
// CIFOption_Audio, CIFOption_Camera, CIFOption_Input, CIFOption_Game). Showing the window loads every
// page from the game's settings; OK applies every page and saves the option file, Cancel / Esc / close
// puts the pages back. sizeof 0x7C4 (the factory CreateObject 0x6EEB90 allocates 1988 bytes).
// Runtime-class record 0xEEB038 (registered at 0xD6DD10, deleter 0x6EE250), base CIFMainFrame.
//
// Primary vtable 0xDAB6B4 (CIFMainFrame's 50 slots); overrides:
//   0 0x6EE2E0 GetClassMetadataAddress   1 0x6EEB80 GetClassMetadataValue   2 0x6EEC00 ~CIFOption
//   3 0x6EE270 GetSharedDispatchMetadata  4 0x6EE280 ReturnMinusOneForArgument (tab ids)
//  10 0x6EEE60 OnCreate   23 0x6EE330 SetVisible   43 0x6EE3B0 CloseWindow
// Secondary (CTextBoard): only slot 0 0x6EEB70 (dtor thunk).
// Message map 0xDAB65C (by control id): WM_KEYDOWN OnKeyDown 0x6EE450, 100 OnTabClick 0x6EE490,
// 50 OnButton50Clicked 0x6EEAA0, 51 OnApply 0x6EEE40, 52 OnCloseButton 0x6EEB30, 53 OnVideoPresetChanged
// 0x6EEB50, 2 OnCancel 0x6EE470. (So 51 / 52 act as OK / cancel; the CONTROL_BUTTON_* names below
// follow the layout positions.)
class CIFOption : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_PANEL       = 5,     // the page frame, sized per page
        CONTROL_PAGE_VIDEO  = 10,
        CONTROL_PAGE_AUDIO  = 11,
        CONTROL_PAGE_CAMERA = 12,
        CONTROL_PAGE_INPUT  = 13,
        CONTROL_PAGE_GAME   = 14,
        CONTROL_BUTTON_OK     = 50,
        CONTROL_BUTTON_CANCEL = 51,
        CONTROL_BUTTON_APPLY  = 52,
        CONTROL_VIDEO_EXTRA   = 53,  // shown on the video page only
        CONTROL_TAB_FIRST   = 100,
        TAB_COUNT           = 5,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6EE2E0): the CIFOption runtime-class record (0xEEB038).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6EEB80): the record's +0x0C dword (0xEEB044, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6EE2F0 (scalar deleting 0x6EEC00 frees through MemCacheFree): the tab
    // array.
    virtual ~CIFOption();
    // slot 3 (0x6EE270): the message map 0xDAB65C.
    virtual void* GetSharedDispatchMetadata();
    // slot 4 (0x6EE280): the tab ids 100..104 share the message-map entry of 100; -1 else.
    virtual int ReturnMinusOneForArgument(void* pId);
    // slot 10 (0x6EEE60): the layout, only the video page shown, the five tabs (tab 0 selected). AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x6EE330): CIFWnd's; shown: raised and every page loaded from the settings.
    virtual int SetVisible(unsigned char bVisible);
    // slot 43 (0x6EE3B0): the system window's option toggle is turned off. 1.
    virtual char CloseWindow();

public:
    // 0x6EE2B0
    CIFOption();

    // 0x6EEB90: factory create entry of the runtime-class record: MemCacheAlloc(0x7C4) + ctor; NULL
    // when the allocation fails.
    static CIFOption* CreateObject();
    // 0x6EE250: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOption* pObject);

    // --- message-map handlers ---
    // 0x6EEAA0: button 50 (defaults): the selected page (m_nSelectedTab) shows its default settings (ResetDefaults).
    void OnButton50Clicked();
    // 0x6EE450: Esc closes the window. 1 for Esc, else 0.
    int  OnKeyDown(UINT nChar, UINT nRepeat, UINT nFlags);
    // 0x6EE470 / 0x6EEB30 (Cancel / the close button): the pages put back, the window closed.
    void OnCancel();
    void OnCloseButton();
    // 0x6EE490: the clicked tab's page shown, the window and the page frame sized for it, the buttons
    // placed.
    void OnTabClick();
    // 0x6EEB50: the video preset changed: a custom preset keeps the rows' choices; the page applied
    // and reloaded.
    void OnVideoPresetChanged();
    // 0x6EEE40 (OK): every page applied, the window closed.
    void OnApply();

private:
    // 0x6EE3D0: every page back to the settings; the window hidden.
    void CancelChanges();
    // 0x6EEDC0: every page applied, the options saved; the window hidden.
    void ApplyChanges();
    // 0x6EEC20 (twin of CNIFOption::SaveOptions 0x5F7CE0): the option file Setting\SROptionSet.dat and
    // the SilkCfg registry value "Option".
    void SaveOptions();

public:
    CIFSelectableArea** m_ppTabs;           // +0x7BC operator new array of TAB_COUNT (controls 100..104)
    int                 m_nSelectedTab;     // +0x7C0

private:
    CIFOption(const CIFOption&);            // not defined
    CIFOption& operator=(const CIFOption&); // not defined
};

C_ASSERT(sizeof(CIFOption) == 0x7C4);
C_ASSERT(offsetof(CIFOption, m_ppTabs)       == 0x7BC);
C_ASSERT(offsetof(CIFOption, m_nSelectedTab) == 0x7C0);

// 0x00EEB038: the CIFOption runtime-class record (defined in CIFOption.cpp).
extern SGWndRuntimeClass g_CIFOptionRuntimeClass;
