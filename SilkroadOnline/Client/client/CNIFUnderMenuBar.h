#pragma once

#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

class CIFSlotWithHelp;
class CNIFGauge;
class CNIFMenuButton;
class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFUnderMenuBar (RTTI .?AVCNIFUnderMenuBar@@, sriflib; source NIFUnderMenuBar.cpp): the bar at the
// bottom of the game screen (interface 175, CGInterface::GetUnderMenuBar): the experience display
// (percent, ten experience gauges, the skill-experience gauge, skill points, level), the toggle buttons
// of the character / inventory / skill windows and the item mall (controls 6 .. 9), the pop-up menu
// (control 59) of 14 CNIFMenuButtons, and the quick bar: 51 item slots (CIFSlotWithHelpEx hosts, slot
// 0 control 50, slots 1 .. 10 controls 40 .. 49, slots 11 .. 50 created at the positions of 1 .. 10)
// in four pages of ten (F1 .. F4; slots 1 + 10 * page .. 10 + 10 * page are shown). A change of a
// quick-bar slot is saved to the server (request 0x7158). sizeof 0x4A8 (factory CreateObject 0x60AED0
// allocates 1192 bytes). Runtime-class record 0xEE92D8 (registered at 0xD69D50), base CNIFWnd.
//
// Primary vtable 0xD983EC (CNIFWnd's layout); overrides:
//   0 0x60A5E0 GetClassMetadataAddress   1 0x60AEC0 GetClassMetadataValue
//   2 0x60AFC0 ~CNIFUnderMenuBar         3 0x60A590 GetSharedDispatchMetadata
//  11 0x60AA60 OnDestroy                12 0x60B440 UpdateChildrenAndOrder
//  26 0x60C1B0 OnDragEnd                28 0x60E950 DefaultReject (a slot dropped on a slot)
// Secondary (CNIFTextBoard, 0xD983A4): 0 dtor thunk.
// Message map 0xD98378 (stored by its dynamic initializer 0xD69D56..): OnBindControls (0x60DF30),
// ToggleMenuVisible (0x60A700), NextShortcutPage / PrevShortcutPage (0x60A7E0 / 0x60A800),
// OnMenuButtonClick (0x60CD10, the 14 menu buttons).
class CNIFUnderMenuBar : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x60A5E0): the CNIFUnderMenuBar runtime-class record (0xEE92D8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x60AEC0): the record's +0x0C dword (0xEE92E4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x60A5F0 (scalar deleting 0x60AFC0 frees through MemCacheFree).
    virtual ~CNIFUnderMenuBar();
    // slot 3 (0x60A590): the message map 0xD98378.
    virtual void* GetSharedDispatchMetadata();
    // slot 11 (0x60AA60): delete the scratch slot. 1.
    virtual char OnDestroy();
    // slot 12 (0x60B440): CNIFWnd's update, then (shown, with a local player) the experience display.
    virtual void UpdateChildrenAndOrder();
    // slot 26 (0x60C1B0): a quick-bar slot dragged off the bar (nParam: the slot) is cleared and saved,
    // unless a drop on the bar (DefaultReject) cleared the flag first.
    virtual void OnDragEnd(INT_PTR nParam);
    // slot 28 (0x60E950): pSource (a slot) dropped on the quick-bar slot nTarget (a CIFSlotWithHelp):
    // a quick-bar slot swaps places, a skill / item / command / action is copied. 1.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR nTarget, int nDepth);

public:
    // 0x60A5A0
    CNIFUnderMenuBar();

    // 0x60AED0: factory create entry of the runtime-class record: MemCacheAlloc(0x4A8) + ctor; NULL
    // when the allocation fails.
    static CNIFUnderMenuBar* CreateObject();
    // 0x60A530: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFUnderMenuBar* pObject);

    // --- message-map handlers ---
    // 0x60DF30: bind the controls, create quick-bar slots 11 .. 50 and the scratch slot, page 0, the
    // tooltips and hotkey captions, the menu width. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x60A700: to the front; show / hide the menu.
    void ToggleMenuVisible();
    // 0x60A7E0 / 0x60A800: the next / previous quick-bar page.
    void NextShortcutPage();
    void PrevShortcutPage();
    // 0x60CD10: a menu button: open its window (party, party match, guild, training camp, mentor,
    // action, community, quest list, enchant, interface 210, hotkey command 1009, stall network, auto
    // potion, system menu); the menu closes.
    void OnMenuButtonClick();

    // --- called from elsewhere ---
    // 0x60A610: show / hide the menu.
    int  SetMenuVisible(unsigned char bVisible);
    // 0x60A730: show quick-bar page nPage (below 0: page 3, above 3: page 0).
    void SetShortcutPage(int nPage);
    // 0x60A900: every slot's tooltip context.
    void SetShortcutState(int nContext);
    // 0x60A940: the item of inventory slot nInventorySlot changed state: the slots showing it follow.
    void RefreshShortcutsForSkill(int nInventorySlot);
    // 0x60A9D0 / 0x60AA20: the COS-command slots (of command dwCommandId) refresh their icon.
    void RefreshMatchingSkillShortcuts(DWORD dwCommandId);
    void RefreshSkillShortcuts();
    // 0x60AA90: quick-bar slot byIndex takes kind bySubKind and target dwData (the server's quick-bar
    // list); 0 for a bad index or kind.
    int  SetQuickSlotData(BYTE byIndex, BYTE bySubKind, DWORD dwData);
    // 0x60AFE0: widen the menu, its frame parts and buttons by the widest caption overflow (+10), then
    // right-align the menu with the bar.
    void ResizeMenuToFitText();
    // 0x60B1D0: quick-bar slot nIndex holds a potion / cure pill of the inventory.
    bool CanUseItemShortcut(int nIndex);
    // 0x60B260: clear the slots, then apply the quick-bar list received before the bar existed.
    void ApplyPendingQuickSlots();
    // 0x60BB80: the hotkey of quick-bar entry nIndex (1 .. 10 on the current page; other values
    // direct): flash the slot, then use it.
    void ActivateShortcut(int nIndex);
    // 0x60C230: skill dwSkillId was learned (bLevelUp: its previous level is replaced) or removed: the
    // skill slots follow.
    void UpdateSkillShortcuts(DWORD dwSkillId, char bLevelUp);
    // 0x60C430: the item of inventory slot nInventorySlot (record dwRefItemId) moved (bSearch: find it
    // anywhere in the inventory): its slots follow it or are cleared.
    void RefreshItemShortcuts(int nInventorySlot, DWORD dwRefItemId, char bSearch);
    // 0x60C600: the action slots of sit / stand, walk / run and free PvP show the new state.
    void UpdateActionShortcutIcons(BYTE byEvent);
    // 0x60CAB0: the item slots' state and the action slots' tooltips again.
    void RefreshShortcutTooltips();
    // 0x60CC00: the mode icon's (control 104) tooltip for nMode 0 / 1 / 2 (empty otherwise).
    void UpdateModeTooltip(int nMode);
    // 0x60D5F0: the hotkey of each menu button and toggle button in its caption / tooltip.
    void UpdateHotkeyLabels();
    // 0x60E540: inventory / equipment slots changed: the quick-bar slots on (byOldKind, byOldSlot) move
    // to (byNewKind, byNewSlot) (or are cleared when byNewKind is 0) and the ones on the new place
    // move to the old one (bUseNewSlot: their source is the new slot).
    void RemapShortcutReferences(BYTE byOldKind, BYTE byOldSlot, BYTE byNewKind, BYTE byNewSlot, char bUseNewSlot);

    enum
    {
        QUICKSLOT_COUNT  = 51,   // N_MAX_QUICKSLOT
        SLOTS_PER_PAGE   = 10,
        PAGE_COUNT       = 4,
        EXP_GAUGE_COUNT  = 10,
        MENU_BUTTON_COUNT = 14,
    };

private:
    // 0x60A620: the toggle buttons 6 .. 9 get their tooltips.
    void InitializeButtonTooltips();
    // 0x60A820: flash the activation effect over the shown slot nPageSlot (0 .. 9).
    void ShowShortcutActivation(int nPageSlot);
    // 0x60B850: use quick-bar slot nIndex by its kind (equipment skill, item, skill, action, COS
    // command).
public:   // CAutoPotion uses a slot
    void UseShortcutSlot(int nIndex);
public:   // CGInterface saves the default quick slots
    // 0x60BEA0: send quick-bar slot byIndex to the server (request 0x7158).
    void SendQuickSlotSave(BYTE byIndex);
private:

public:
    // The item slot hosted by quick-bar slot nIndex (CIFExtQuickSlot links its cells to them).
    CIFSlotWithHelp* GetSlot(int nIndex) const;
private:

    enum
    {
        CONTROL_EXP_CAPTION     = 14,
        CONTROL_SKILL_EXP_GAUGE = 5,
        CONTROL_SKILL_POINT     = 12,
        CONTROL_EXP_TENS        = 10,
        CONTROL_EXP_PERCENT     = 15,
        CONTROL_EXP_GAUGE_FIRST = 20,
        CONTROL_EXP_DECIMAL     = 17,
        CONTROL_LEVEL           = 13,
        CONTROL_MENU            = 59,
        CONTROL_PAGE_LABEL      = 57,
        CONTROL_SLOT0           = 50,
        CONTROL_SLOT1           = 40,
        CONTROL_ACTIVATION      = 103,
        CONTROL_MODE_ICON       = 104,
        CONTROL_HIDDEN_16       = 16,
        CONTROL_TOGGLE_CHARACTER = 6,
        CONTROL_TOGGLE_INVENTORY = 7,
        CONTROL_TOGGLE_SKILL    = 8,
        CONTROL_TOGGLE_MALL     = 9,
        // children of the menu
        CONTROL_MENU_FRAME      = 62,
        CONTROL_MENU_PART70     = 70,
        CONTROL_MENU_PART79     = 79,
        CONTROL_MENU_PART98     = 98,
    };

public:
    int                 m_nPage;                // +0x348 the quick-bar page (ctor 1)
    BYTE                m_bClearOnDragEnd;      // +0x34C OnDragEnd clears the dragged slot (ctor 1)
    BYTE                m_abyPad34D[3];
    CNIFGauge*          m_pSkillExpGauge;       // +0x350 control 5
    CNIFStatic*         m_pExpPercentText;      // +0x354 control 15 "%.2f %"
    CNIFStatic*         m_pSkillPointText;      // +0x358 control 12
    CNIFStatic*         m_pExpTensText;         // +0x35C control 10
    CNIFStatic*         m_pExpDecimalText;      // +0x360 control 17
    CNIFWnd*            m_pModeIcon;            // +0x364 control 104
    CNIFStatic*         m_pLevelText;           // +0x368 control 13
    CNIFGauge*          m_apExpGauge[EXP_GAUGE_COUNT];        // +0x36C controls 20 .. 29
    CNIFMenuButton*     m_apMenuButton[MENU_BUTTON_COUNT];    // +0x394 the menu's buttons
    CNIFWnd*            m_pMenu;                // +0x3CC control 59
    CNIFStatic*         m_pPageLabel;           // +0x3D0 control 57 "F%d"
    CNIFWnd*            m_apSlotHost[QUICKSLOT_COUNT];        // +0x3D4 CIFSlotWithHelpEx hosts
    CIFSlotWithHelp*    m_pScratchSlot;         // +0x4A0 the swap buffer of DefaultReject (owned)
    CNIFWnd*            m_pActivationEffect;    // +0x4A4 control 103

private:
    CNIFUnderMenuBar(const CNIFUnderMenuBar&);            // not defined
    CNIFUnderMenuBar& operator=(const CNIFUnderMenuBar&); // not defined
};

C_ASSERT(sizeof(CNIFUnderMenuBar) == 0x4A8);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_nPage)             == 0x348);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_bClearOnDragEnd)   == 0x34C);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_pSkillExpGauge)    == 0x350);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_pLevelText)        == 0x368);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_apExpGauge)        == 0x36C);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_apMenuButton)      == 0x394);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_pMenu)             == 0x3CC);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_apSlotHost)        == 0x3D4);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_pScratchSlot)      == 0x4A0);
C_ASSERT(offsetof(CNIFUnderMenuBar, m_pActivationEffect) == 0x4A4);

// 0x00EE92D8: the CNIFUnderMenuBar runtime-class record (defined in CNIFUnderMenuBar.cpp).
extern SGWndRuntimeClass g_CNIFUnderMenuBarRuntimeClass;

// 0x60D020 (index VirtualKeyToText; defined in CNIFUnderMenuBar.cpp): the caption of a virtual key
// ("Tab", "F1", an arrow, ...); other keys are their character.
LWString VirtualKeyToText(DWORD dwVirtualKey);
