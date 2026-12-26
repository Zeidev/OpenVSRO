#pragma once

#include <stddef.h>           // offsetof
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFSkill;
class CIFInventory;
class CIFEquipment;
class CIFAction;
class CIFParty;
class CIFApprenticeShip;

// CIFMainPopup (RTTI .?AVCIFMainPopup@@, IFMainPopup.cpp): the main popup of the game interface
// (control 25 of CGInterface, resinfo\ifmainpopup.txt). It hosts the character panels - the inventory
// with the equipment (70 + 71), the party (72), the skills (73), the actions (74), the player info
// (75), the quests (76) and the apprenticeship / training camp (77) - and shows one of them at a time
// with its title; the tab buttons 10 .. 16 switch the panel. sizeof 0x800 (the factory CreateObject
// 0x6A1EE0 allocates 2048 bytes). Runtime-class record 0xEEA6DC (registered at 0xD6C360, deleter
// 0x6A1B90), base CIFMainFrame.
//
// Primary vtable 0xDA6654 (CIFMainFrame's 50 slots); overrides:
//   0 0x6A1C20 GetClassMetadataAddress   1 0x6A1ED0 GetClassMetadataValue   2 0x6A1F50 ~CIFMainPopup
//   3 0x6A1BB0 GetSharedDispatchMetadata 10 0x6A2560 OnCreate             12 0x6A1C50 UpdateChildrenAndOrder
//  13 0x6A1C60 DispatchEnabledPhases    23 0x6A2390 SetVisible
// Secondary (CTextBoard, 0xDA660C): only slot 0 0x6A1EC0 (dtor thunk).
// Message map 0xDA6640 (entries 0xEB8050, handlers filled by the dynamic initializer 0xD6C370): the tab
// buttons (clicked) 10 -> OnPlayerInfoTab (0x6A24F0), 11 -> OnInventoryTab (0x6A2500), 12 ->
// OnSkillTab (0x6A2510), 13 -> OnActionTab (0x6A2520), 14 -> OnPartyTab (0x6A2530), 15 -> OnQuestTab
// (0x6A2540), 16 -> OnApprenticeShipTab (0x6A2550).
class CIFMainPopup : public CIFMainFrame
{
public:
    // The panels; their ids are the control ids and the SetPanel argument.
    enum
    {
        PANEL_INVENTORY      = 70,  // with the equipment (71)
        PANEL_EQUIPMENT      = 71,
        PANEL_PARTY          = 72,
        PANEL_SKILL          = 73,
        PANEL_ACTION         = 74,
        PANEL_PLAYER_INFO    = 75,
        PANEL_QUEST          = 76,
        PANEL_APPRENTICESHIP = 77,
    };
    // The panel shown (m_nShownPanel; SetVisible shows it again).
    enum
    {
        SHOWN_PLAYER_INFO    = 0,
        SHOWN_INVENTORY      = 1,
        SHOWN_SKILL          = 2,
        SHOWN_ACTION         = 3,
        SHOWN_PARTY          = 4,
        SHOWN_QUEST          = 5,
        SHOWN_APPRENTICESHIP = 6,
    };
    enum
    {
        CONTROL_4                = 4,
        CONTROL_SEPARATOR        = 3,   // the divider shown between two panels (inventory / actions)
        CONTROL_TAB_PLAYER_INFO  = 10,
        CONTROL_TAB_INVENTORY    = 11,
        CONTROL_TAB_SKILL        = 12,
        CONTROL_TAB_ACTION       = 13,
        CONTROL_TAB_PARTY        = 14,
        CONTROL_TAB_QUEST        = 15,
        CONTROL_TAB_SHORTKEY     = 16,
        SCREEN_MARGIN            = 80,  // the popup sits 80 pixels from the left / right screen edge
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x6A1C20): the CIFMainPopup runtime-class record (0xEEA6DC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6A1ED0): the record's +0x0C dword (0xEEA6E8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6A1C30 (scalar deleting 0x6A1F50 frees through MemCacheFree).
    virtual ~CIFMainPopup();
    // slot 3 (0x6A1BB0): the message map 0xDA6640.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6A2560): CIFMainFrame::OnCreate, the layout, the panels and tab buttons, the tab
    // tooltips; the tabs and control 4 hidden, the inventory panel to the front. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x6A1C50): CIFWnd's update (thunk).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x6A1C60): CIFFrame's draw (thunk).
    virtual int DispatchEnabledPhases();
    // slot 23 (0x6A2390): showing switches to the panel shown last; hiding hides every panel.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6A1BC0
    CIFMainPopup();

    // 0x6A1EE0: factory create entry of the runtime-class record: MemCacheAlloc(0x800) + ctor; NULL
    // when the allocation fails.
    static CIFMainPopup* CreateObject();
    // 0x6A1B90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMainPopup* pObject);

    // --- message-map handlers (SetPanel with the panel of the tab) ---
    void OnPlayerInfoTab();         // 0x6A24F0 (control 10)
    void OnInventoryTab();          // 0x6A2500 (control 11)
    void OnSkillTab();              // 0x6A2510 (control 12)
    void OnActionTab();             // 0x6A2520 (control 13)
    void OnPartyTab();              // 0x6A2530 (control 14)
    void OnQuestTab();              // 0x6A2540 (control 15)
    void OnApprenticeShipTab();     // 0x6A2550 (control 16)

    // 0x6A1F70: show panel nPanel (PANEL_*) alone with its title; the popup moves to its side of the
    // screen. Any other value only brings the popup to the front.
    void SetPanel(int nPanel);
    // 0x6A1C70: every panel hidden.
    void HideAllPanels();
    // 0x6A1CF0: the child nControlId is visible.
    bool IsPanelShown(int nControlId);

    // --- the panels (each asserts that the layout created it) ---
    CIFInventory*   GetInventory();         // 0x6A1D20 (70)
    CIFEquipment*   GetEquipment();         // 0x6A1D50 (71)
    CIFSkill*       GetSkillWnd();          // 0x6A1D80 (73)
    CIFAction*      GetActionWnd();         // 0x6A1DB0 (74)
    CIFParty*       GetPartyWnd();          // 0x6A1DE0 (72)
    CIFWnd*         GetPlayerInfoWnd();     // 0x6A1E10 (75)
    CIFWnd*         GetQuestWnd();          // 0x6A1E40 (76)
    CIFApprenticeShip* GetApprenticeShipWnd(); // 0x6A1E70 (77)

public:
    CIFInventory*   m_pInventory;           // +0x7BC control 70
    CIFEquipment*   m_pEquipment;           // +0x7C0 control 71
    CIFWnd*         m_pSkillWnd;            // +0x7C4 control 73 (CIFSkill)
    CIFWnd*         m_pActionWnd;           // +0x7C8 control 74 (CIFAction)
    CIFParty*       m_pPartyWnd;            // +0x7CC control 72
    CIFWnd*         m_pPlayerInfoWnd;       // +0x7D0 control 75
    CIFWnd*         m_pQuestWnd;            // +0x7D4 control 76
    CIFApprenticeShip* m_pApprenticeShipWnd; // +0x7D8 control 77
    CIFWnd*         m_pInventoryTab;        // +0x7DC control 11
    CIFWnd*         m_pSkillTab;            // +0x7E0 control 12
    CIFWnd*         m_pActionTab;           // +0x7E4 control 13
    CIFWnd*         m_pPartyTab;            // +0x7E8 control 14
    CIFWnd*         m_pPlayerInfoTab;       // +0x7EC control 10
    CIFWnd*         m_pQuestTab;            // +0x7F0 control 15
    CIFWnd*         m_pShortKeyTab;         // +0x7F4 control 16
    CIFWnd*         m_pSeparator;           // +0x7F8 control 3
    int             m_nShownPanel;          // +0x7FC SHOWN_*

private:
    CIFMainPopup(const CIFMainPopup&);            // not defined
    CIFMainPopup& operator=(const CIFMainPopup&); // not defined
};

C_ASSERT(sizeof(CIFMainPopup) == 0x800);
C_ASSERT(offsetof(CIFMainPopup, m_pInventory)         == 0x7BC);
C_ASSERT(offsetof(CIFMainPopup, m_pEquipment)         == 0x7C0);
C_ASSERT(offsetof(CIFMainPopup, m_pSkillWnd)          == 0x7C4);
C_ASSERT(offsetof(CIFMainPopup, m_pApprenticeShipWnd) == 0x7D8);
C_ASSERT(offsetof(CIFMainPopup, m_pInventoryTab)      == 0x7DC);
C_ASSERT(offsetof(CIFMainPopup, m_pSeparator)         == 0x7F8);
C_ASSERT(offsetof(CIFMainPopup, m_nShownPanel)        == 0x7FC);

// 0x00EEA6DC: the CIFMainPopup runtime-class record (defined in CIFMainPopup.cpp).
extern SGWndRuntimeClass g_CIFMainPopupRuntimeClass;
