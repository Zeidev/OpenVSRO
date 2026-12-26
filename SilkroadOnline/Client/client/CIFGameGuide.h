#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFMainFrame.h"

class CIFGGMenu;
class CIFVerticalScroll;
struct SGWndRuntimeClass;

// CIFGameGuide (RTTI .?AVCIFGameGuide@@): the game guide window ("resinfo\ifgameguide.txt"). The menu
// of guide entries (CIFGGMenu, control 13) is a side panel left of the window, opened / closed by the
// side button (12); the entry's text is shown as markup (CIFPML, 18) with a scroll bar (19); a start
// page (controls 20..22) is shown until an entry is picked; the quest guide adds a description line
// (24) above the text.
// sizeof 0x7D0 (the factory CreateObject 0x7657F0 allocates 2000 bytes). Runtime-class record
// 0xEEBEA0 (registered at 0xD70C70, deleter 0x7654F0), base CIFMainFrame.
//
// Primary vtable 0xDB7AAC (CIFMainFrame's 50 slots); overrides:
//   0 0x765540 GetClassMetadataAddress   1 0x7657E0 GetClassMetadataValue   2 0x765860 ~CIFGameGuide
//   3 0x765510 GetSharedDispatchMetadata 10 0x765920 OnCreate              41 0x765660 RebuildGeometry
//  43 0x765680 CloseWindow
// Message map 0xDB7A54 (base CIFMainFrame's, entries 0xEBDCA0, handler stored by the dynamic
// initializer 0xD70C80): message 1 (click) of control 12 MSGSIG 0xC -> ToggleSidePanel (0x765C70).
class CIFGameGuide : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_SIDE_PANEL  = 11,   // the panel frame behind the menu
        CONTROL_SIDE_BUTTON = 12,
        CONTROL_MENU        = 13,
        CONTROL_CONTENT     = 18,
        CONTROL_SCROLL      = 19,
        CONTROL_START_ICON  = 20,   // the start page
        CONTROL_START_TEXT1 = 21,
        CONTROL_START_TEXT2 = 22,
        CONTROL_DESCRIPTION = 24,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x765540): the CIFGameGuide runtime-class record (0xEEBEA0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7657E0): the record's +0x0C dword (0xEEBEAC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x765550 (scalar deleting 0x765860 frees through MemCacheFree).
    virtual ~CIFGameGuide();
    // slot 3 (0x765510): the CIFGameGuide message map (0xDB7A54).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x765920): CIFMainFrame's, the "Create" controls of "resinfo\ifgameguide.txt", the
    // content's markup / scroll bar set up, the two start texts; the start page shown. AL=1.
    virtual char OnCreate(int nParam);
    // slot 41 (0x765660): CIFTileWnd's, then the menu's.
    virtual void RebuildGeometry();
    // slot 43 (0x765680): the interface closes the game guide window. 0.
    virtual char CloseWindow();

public:
    // 0x765520
    CIFGameGuide();

    // 0x7657F0: factory create entry of the runtime-class record: MemCacheAlloc(0x7D0) + ctor; NULL
    // when the allocation fails.
    static CIFGameGuide* CreateObject();
    // 0x7654F0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGameGuide* pObject);

    // --- message-map handler ---
    // 0x765C70: the side button: the menu panel shown / hidden.
    void ToggleSidePanel();

    // 0x765B40: the menu panel shown or hidden; the panel frame (11) and the side button (12) moved
    // next to it, the button's picture by the state.
    void SetSidePanelVisible(BYTE bShow);
    // 0x765C90 (CGInterface::ShowGameGuideTopic): event guide dwEvent of the event category opened in the
    // menu (with the panel hidden when the window is not shown; an open event category without bShow
    // only gets the event's slot); the window then moves to (30, 80).
    void SetSidePanelState(DWORD dwEvent, BYTE bShow);
    // 0x765570: the content emptied and its scroll bar reset; the start page shown (bShow) or hidden.
    // With bShow in the event category the start page stays hidden and the menu opens event 1.
    void ShowStartPage(BYTE bShow);
    // 0x765690: the content text (markup) with its scroll bar at the top.
    void SetGuideContent(const wchar_t* pszText);
    // 0x7656E0: the window shown; with nEventId the menu opens that event's entry.
    void ShowEventGuide(DWORD nEventId);
    // 0x765710: the content's place and size for the quest guide (below the description line) or
    // the other categories (the description hidden); the description emptied.
    void SetQuestLayout(BYTE bQuest);
    // 0x765880: the description line (bold).
    void SetGuideDescription(LWString strDescription);

public:
    CIFGGMenu*          m_pMenu;          // +0x7BC control 13
    DWORD               m_dw7C0;          // +0x7C0 (not written or read)
    CIFVerticalScroll*  m_pScroll;        // +0x7C4 control 19
    CIFWnd*             m_pContent;       // +0x7C8 control 18 (a CIFPML, unported)
    CIFWnd*             m_pSideButton;    // +0x7CC control 12

private:
    CIFGameGuide(const CIFGameGuide&);            // not defined
    CIFGameGuide& operator=(const CIFGameGuide&); // not defined
};

C_ASSERT(offsetof(CIFGameGuide, m_pMenu)       == 0x7BC);
C_ASSERT(offsetof(CIFGameGuide, m_pScroll)     == 0x7C4);
C_ASSERT(offsetof(CIFGameGuide, m_pContent)    == 0x7C8);
C_ASSERT(offsetof(CIFGameGuide, m_pSideButton) == 0x7CC);
C_ASSERT(sizeof(CIFGameGuide) == 0x7D0);

// 0x00EEBEA0: the CIFGameGuide runtime-class record (defined in CIFGameGuide.cpp).
extern SGWndRuntimeClass g_CIFGameGuideRuntimeClass;
