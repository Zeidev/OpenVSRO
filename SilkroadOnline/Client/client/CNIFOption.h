#pragma once

#include <d3d9.h>             // D3DDISPLAYMODE
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList / LVector
#include "CNIFMainFrame.h"
#include "CNIFListCtrl.h"
#include "SAudioOptions.h"
#include "SDisplaySettings.h"
#include "SGameOptionEntry.h"
#include "SKeyOptionEntry.h"
#include "SVideoOptionEntry.h"

class CNIFCheckBox;
class CNIFComboBox;
class CNIFScrollBar;
class CNIFSliderCtrl;
class CNIFGameOptionSlot;
class CNIFKeyOptionSlot;
class CNIFVideoOptionSlot;
struct SGWndRuntimeClass;
struct SDisplayQuality;

// CNIFOption (RTTI .?AVCNIFOption@@, sriflib; source NIFOption.cpp): the option window
// (res_ui\optionwnd.2dt, opened from the system menu CIFSystemWnd). Four tab pages, each a list of rows
// that scroll two at a time:
//   - graphics (tab 10): the display configuration (two tabs 24 / 25), the resolution combo, the
//     brightness combo, fullscreen / windowed, the camera mode, and 16 quality settings shown by
//     CNIFVideoOptionSlot rows (entry 0 is the quality preset, entry 14 is never shown);
//   - sound (tab 14): mute check box and volume slider of the music, effect and environment channels;
//   - hotkeys (tab 15): the hotkey mode and 33 hotkeys shown by CNIFKeyOptionSlot rows (pick a row,
//     then press the key);
//   - game (tab 16): 27 switches shown by CNIFGameOptionSlot rows, in four categories (tabs 103 / 194 /
//     195 / 196).
// The pages work on copies (m_displaySettings, m_adwHotkey, the entries); Accept / Apply write them
// to the game (CGame's option sets, CGInterface's key bindings) and to Setting\SROptionSet.dat.
// sizeof 0x1BA0 (factory CreateObject 0x5FE2C0 allocates 7072 bytes). Runtime-class record 0xEE91B8
// (registered at 0xD69470), base CNIFMainFrame.
//
// Primary vtable 0xD96124 (CNIFMainFrame's layout); overrides:
//   0 0x5FB430 GetClassMetadataAddress   1 0x5FB450 GetClassMetadataValue
//   2 0x5FCD40 ~CNIFOption              3 0x5F6380 GetSharedDispatchMetadata
//  10 0x5F6390 OnCreate                12 0x5F6570 UpdateChildrenAndOrder
//  36 0x5F63F0 OnMouseWheel            43 0x5F63B0 CloseWindow
// Secondary (CNIFTextBoard): 0 0x5FB440 dtor thunk.
// Message map 0xD96094 (stored by its dynamic initializer 0xD69480..): OnBindControls (0x600850),
// OnKeyDown (0x5F6470), OnTabChanged (0x5F63A0, four tabs), ResetCurrentTab (0x5FDA90), OnAccept
// (0x5FE5A0), OnCancel (0x5F6490), OnApply (0x5FE670), OnDisplayConfig0 / 1 (0x5FDDB0 / 0x5FDDC0),
// OnGraphicsRadioClicked (0x5F64A0, five check boxes), OnGraphicsScroll (0x5FC490), OnMuteChanged
// (0x5F6800), OnHotkeyInput (0x5FB460), OnHotkeyMode0 / 1 (0x5F69D0 / 0x5F6A00), OnHotkeyScroll
// (0x5FC530), OnGameCategoryChanged (0x5FEEA0, four tabs) and an empty handler (0x5F6BE0).
class CNIFOption : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x5FB430): the CNIFOption runtime-class record (0xEE91B8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5FB450): the record's +0x0C dword (0xEE91C4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5FB120 (scalar deleting 0x5FCD40 frees through MemCacheFree).
    virtual ~CNIFOption();
    // slot 3 (0x5F6380): the message map 0xD96094.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5F6390): CNIFMainFrame::OnCreate; accept (1).
    virtual char OnCreate(int nParam);
    // slot 12 (0x5F6570): live volume preview: a volume slider that differs from the game's option
    // and is not muted sets the sound body's channel volume (no base call).
    virtual void UpdateChildrenAndOrder();
    // slot 36 (0x5F63F0): the wheel scrolls the graphics (tab 10) or the hotkey page (tab 15). 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);
    // slot 43 (0x5F63B0): hide; the system menu forgets the window (CIFSystemWnd::ToggleOptionWnd(0))
    // and the system menu panel (interface 98) is hidden too. 1.
    virtual char CloseWindow();

public:
    // 0x5FD3F0
    CNIFOption();

    // 0x5FE2C0: factory create entry of the runtime-class record: MemCacheAlloc(0x1BA0) + ctor; NULL
    // when the allocation fails.
    static CNIFOption* CreateObject();
    // 0x5F6350: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFOption* pObject);

    // --- message-map handlers ---
    // 0x5F6BE0: the game page scroll bar (546), command 1: an empty handler.
    void OnGameScrollChanged(const int* pInfo, const void* pArgument);
    // 0x600850: the graphics tab active, then the four pages are built. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x5F6470: Escape closes the window. 1.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);
    // 0x5F63A0: a page tab was clicked: it is the current tab.
    void OnTabChanged();
    // 0x5FDA90: the reset button: the current page back to its defaults.
    void ResetCurrentTab();
    // 0x5FE5A0: apply every page, save, refresh the hotkey captions, close.
    void OnAccept();
    // 0x5F6490: the cancel button closes the window.
    void OnCancel();
    // 0x5FE670: apply the current page and save.
    void OnApply();
    // 0x5FDDB0 / 0x5FDDC0: the display configuration tabs 24 / 25.
    void OnDisplayConfig0() { SelectDisplayMode(0); }
    void OnDisplayConfig1() { SelectDisplayMode(1); }
    // 0x5F64A0: the fullscreen / windowed (203 / 204) and camera-mode (207 / 208 / 209) check boxes
    // act as radio groups.
    void OnGraphicsRadioClicked();
    // 0x5FC490: the graphics page scrolled: show its entries from the scroll position (two per step).
    void OnGraphicsScroll(int nArg1, int nArg2);
    // 0x5F6800: a mute check box changed: silence its channel or set the slider's volume.
    void OnMuteChanged();
    // 0x5FB460: a key while a hotkey row is picked (hotkey tab only): reserved keys are swallowed;
    // otherwise the picked hotkey takes the key (and any other hotkey on it loses it). 0 outside the
    // hotkey tab, else 1.
    int  OnHotkeyInput(int nKey, int nArg2, int nArg3);
    // 0x5F69D0 / 0x5F6A00: the two hotkey-mode check boxes act as a radio group.
    void OnHotkeyMode0();
    void OnHotkeyMode1();
    // 0x5FC530: the hotkey page scrolled: show its entries from the scroll position (two per step).
    void OnHotkeyScroll(int nArg1, int nArg2);
    // 0x5FEEA0: a game-option category tab (103 / 194 / 195 / 196) shows its switches.
    void OnGameCategoryChanged();

    // --- called by the option rows ---
    // 0x5FEB50 / 0x5FEC80 / 0x5FED90: a row registers itself (rows in creation order).
    void AddGraphicsOptionSlot(CNIFVideoOptionSlot* pSlot);
    void AddHotkeyOptionSlot(CNIFKeyOptionSlot* pSlot);
    void AddGameOptionSlot(CNIFGameOptionSlot* pSlot);
    // 0x5FB620: the preset combo chose byPreset: a custom set is kept first, then the preset's quality
    // levels are loaded into the entries.
    void SelectGraphicsPreset(BYTE byPreset);
    // 0x5FB820: a quality setting changed: the levels go to the custom set; the preset turns custom
    // when one differs from the active set.
    void UpdateCustomGraphicsPreset();
    // 0x5FC5F0: pSlot's hotkey is the one to rebind (the other rows lose the mark).
    void SelectHotkey(CNIFKeyOptionSlot* pSlot);
    // 0x5FCF40: switch dwOptionId changed: the caution sound needs a caution switch; the camera
    // rotation methods 14 / 15 exclude each other. The rows are shown again.
    void OnGameOptionChanged(DWORD dwOptionId);

    enum
    {
        TAB_GRAPHICS = 10,
        TAB_SOUND    = 14,
        TAB_HOTKEY   = 15,
        TAB_GAME     = 16,
    };
    enum
    {
        VIDEO_OPTION_COUNT = 16,
        HOTKEY_COUNT       = 33,
        VIEW_OPTION_COUNT  = 11,   // the switches of m_aViewOption
        GAME_OPTION_COUNT  = 16,   // the switches of m_aGameOption
        CAMERA_MODE_COUNT  = 3,
    };

private:
    // 0x5FEF70: the graphics page: its controls, the brightness choices, the resolutions of the
    // adapters' modes (24 / 32 bit, at least 800 x 600; m_listCtrl keeps one row per text), the 16
    // quality entries; the rows show the first entries; the configuration tab; then the settings.
    void InitializeGraphicsOptions();
    // 0x5F7680: the sound page: the channels' controls and slider ranges, then the settings.
    void InitializeAudioOptions();
    // 0x5FB9E0: the hotkey page: its controls, the 33 hotkey names, the scroll range, the bindings.
    void InitializeHotkeyOptions();
    // 0x600140: the game page: the 27 switches, their categories, the settings, category 103 shown.
    void InitializeGameOptions();

    // 0x5FE330: the graphics page from the game's display settings.
    void LoadGraphicsSettings();
    // 0x5FDAE0: the graphics page to the game: resolution, quality, brightness, preset, window mode,
    // camera mode; the windows are rearranged.
    void ApplyGraphicsSettings();
    // 0x5FC340: the graphics page to its defaults (middle preset, the 1280 x 1024 row, fullscreen,
    // camera mode 0).
    void ResetGraphicsOptions();
    // 0x5FD5F0: switch the page to display configuration byConfig: the current one keeps the page
    // (custom set, resolution, quality, brightness, preset), then the page shows the new one.
    void SelectDisplayMode(BYTE byConfig);

    // 0x5F66C0: the sound page from the game's audio options.
    void LoadAudioSettings();
    // 0x5F6750: the sound page to the game (CGame::ApplyAudioOptions).
    void ApplyAudioSettings();
    // 0x5F6660 (ResetCurrentTab's sound case): nothing muted, every volume 50.
    void ResetAudioOptions();

    // 0x5F68E0: the hotkey page from the interface's bindings and hotkey mode.
    void LoadHotkeySettings();
    // 0x5F6970: the hotkey page to the interface.
    void ApplyHotkeySettings();
    // 0x5FCDA0: the default bindings and hotkey mode 0.
    void ResetHotkeys();

    // 0x5FDDD0: the switches from the game's options (and the local player's name flag).
    void LoadGameSettings();
    // 0x5F6A30: the switches to the game's options.
    void ApplyGameSettings();
    // 0x5FCE10: the switches to their defaults (the beginner mark only up to level 19).
    void ResetGameOptions();
    // 0x5FC690: the game rows show pEntries (rows past its end are hidden).
    void RefreshGameOptionRows(LVector<SGameOptionEntry*>::Type* pEntries);

    // 0x5F7CE0 (index SaveClientOptions): write the option sets to Setting\SROptionSet.dat and the
    // SilkCfg values (resolution, preset, brightness, sound on) to the registry value "Option".
    void SaveOptions();

    // The quality entries 1..13 <-> the quality levels of a set (entries 0, 14 and 15 are not levels:
    // 0 is the preset, 14 / 15 are not stored). Inlined in every graphics function of the original.
    void StoreQualityLevels(SDisplayQuality* pQuality) const;
    void LoadQualityLevels(const SDisplayQuality& quality);
    // Every graphics row shows its entry's choice again (CNIFVideoOptionSlot::RefreshSelection).
    void RefreshGraphicsRows();
    // The resolution combo selects the row of the current configuration's resolution; that row, or -1.
    int  SelectConfigResolution();

    SDisplayConfig& GetCurrentConfig() { return m_displaySettings.GetSelectedConfig(); }

    enum
    {
        CONTROL_GRAPHICS_PAGE   = 78,
        CONTROL_RESOLUTION_PANEL = 14,
        CONTROL_COMBO           = 15,
        CONTROL_BRIGHTNESS_PANEL = 462,
        CONTROL_GRAPHICS_SCROLL = 465,
        CONTROL_FULLSCREEN      = 203,
        CONTROL_WINDOWED        = 204,
        CONTROL_CAMERA_MODE0    = 207,
        CONTROL_CAMERA_MODE1    = 208,
        CONTROL_CAMERA_MODE2    = 209,
        CONTROL_CONFIG0_TAB     = 24,
        CONTROL_CONFIG1_TAB     = 25,
        CONTROL_SOUND_PAGE      = 269,
        CONTROL_MUSIC_PANEL     = 250,
        CONTROL_EFFECT_PANEL    = 259,
        CONTROL_ENVIRONMENT_PANEL = 264,
        CONTROL_MUTE            = 254,
        CONTROL_VOLUME          = 258,
        CONTROL_HOTKEY_PAGE     = 109,
        CONTROL_HOTKEY_MODE0    = 110,
        CONTROL_HOTKEY_MODE1    = 111,
        CONTROL_HOTKEY_SCROLL   = 20,
        CONTROL_GAME_PAGE       = 149,
        CONTROL_GAME_SCROLL     = 546,
        CONTROL_CATEGORY_GAME   = 103,
        CONTROL_CATEGORY_COMMUNITY = 194,
        CONTROL_CATEGORY_VIEW   = 195,
        CONTROL_CATEGORY_SYSTEM = 196,
    };

public:
    DWORD                 m_nCurrentTab;          // +0x798 the page tab last clicked (TAB_*)
    CNIFComboBox*         m_pResolutionCombo;     // +0x79C 78 / 14 / 15
    CNIFComboBox*         m_pBrightnessCombo;     // +0x7A0 78 / 462 / 15
    CNIFScrollBar*        m_pGraphicsScroll;      // +0x7A4 78 / 465
    CNIFCheckBox*         m_pWindowedCheck;       // +0x7A8 78 / 204
    CNIFCheckBox*         m_pFullscreenCheck;     // +0x7AC 78 / 203
    CNIFCheckBox*         m_apCameraModeCheck[CAMERA_MODE_COUNT];   // +0x7B0 78 / 207, 208, 209
    LList<D3DDISPLAYMODE*>::Type m_listDisplayModes;  // +0x7BC every mode a row was looked up for
    CNIFListCtrl          m_listCtrl;             // +0x7C8 hidden: one row per resolution text, item
                                                  //        data the D3DDISPLAYMODE (combo index = row)
    int                   m_nDefaultModeIndex;    // +0xB6C the 1280 x 1024 row (ResetGraphicsOptions)
    int                   m_nAppliedModeIndex;    // +0xB70 the resolution row last applied
    SDisplaySettings      m_displaySettings;      // +0xB74 the page's copy of CGame's display settings
    SVideoOptionEntry     m_aVideoOption[VIDEO_OPTION_COUNT];        // +0xBD0
    LVector<CNIFVideoOptionSlot*>::Type m_vecVideoSlots;            // +0x10D0 the graphics rows
    LList<CNIFVideoOptionSlot*>::Type   m_listVideoSlots;           // +0x10E0 registration order
    CNIFCheckBox*         m_apMuteCheck[SAudioOptions::CHANNEL_COUNT];      // +0x10EC 269 / channel / 254
    CNIFSliderCtrl*       m_apVolumeSlider[SAudioOptions::CHANNEL_COUNT];   // +0x10F8 269 / channel / 258
    CNIFCheckBox*         m_apHotkeyModeCheck[2]; // +0x1104 109 / 110, 111: CGInterface's option byte
    CNIFScrollBar*        m_pHotkeyScroll;        // +0x110C 109 / 20
    BYTE                  m_abyReserved1110[0x104];   // +0x1110 (no reader)
    SKeyOptionEntry*      m_pSelectedHotkey;      // +0x1214 the hotkey being rebound (NULL: none)
    DWORD                 m_adwHotkey[HOTKEY_COUNT];  // +0x1218 the page's bindings
    DWORD                 m_dwReserved129C;       // +0x129C
    SKeyOptionEntry       m_aHotkey[HOTKEY_COUNT];    // +0x12A0
    LVector<CNIFKeyOptionSlot*>::Type m_vecKeySlots;      // +0x1744 the hotkey rows
    LList<CNIFKeyOptionSlot*>::Type   m_listKeySlots;     // +0x1754 registration order
    SGameOptionEntry      m_aViewOption[VIEW_OPTION_COUNT];   // +0x1760 names, marks, quick-state bars
    SGameOptionEntry      m_aGameOption[GAME_OPTION_COUNT];   // +0x18EC the other switches
    CNIFScrollBar*        m_pGameScroll;          // +0x1B2C 149 / 546
    LVector<CNIFGameOptionSlot*>::Type m_vecGameSlots;    // +0x1B30 the game rows
    LList<CNIFGameOptionSlot*>::Type   m_listGameSlots;   // +0x1B40 registration order
    LVector<SGameOptionEntry*>::Type   m_vecCommunityOptions;  // +0x1B4C category 194
    LVector<SGameOptionEntry*>::Type   m_vecGameOptions;       // +0x1B5C category 103
    LVector<SGameOptionEntry*>::Type   m_vecSystemOptions;     // +0x1B6C category 196
    LVector<SGameOptionEntry*>::Type   m_vecViewOptions;       // +0x1B7C category 195
    LVector<SGameOptionEntry*>::Type*  m_pShownOptions;        // +0x1B8C always &m_vecShownOptions
    LVector<SGameOptionEntry*>::Type   m_vecShownOptions;      // +0x1B90 the category shown

private:
    CNIFOption(const CNIFOption&);            // not defined
    CNIFOption& operator=(const CNIFOption&); // not defined
};

C_ASSERT(sizeof(CNIFOption) == 0x1BA0);
C_ASSERT(offsetof(CNIFOption, m_nCurrentTab)         == 0x798);
C_ASSERT(offsetof(CNIFOption, m_apCameraModeCheck)   == 0x7B0);
C_ASSERT(offsetof(CNIFOption, m_listDisplayModes)    == 0x7BC);
C_ASSERT(offsetof(CNIFOption, m_listCtrl)            == 0x7C8);
C_ASSERT(offsetof(CNIFOption, m_nDefaultModeIndex)   == 0xB6C);
C_ASSERT(offsetof(CNIFOption, m_displaySettings)     == 0xB74);
C_ASSERT(offsetof(CNIFOption, m_aVideoOption)        == 0xBD0);
C_ASSERT(offsetof(CNIFOption, m_vecVideoSlots)       == 0x10D0);
C_ASSERT(offsetof(CNIFOption, m_listVideoSlots)      == 0x10E0);
C_ASSERT(offsetof(CNIFOption, m_apMuteCheck)         == 0x10EC);
C_ASSERT(offsetof(CNIFOption, m_apVolumeSlider)      == 0x10F8);
C_ASSERT(offsetof(CNIFOption, m_apHotkeyModeCheck)   == 0x1104);
C_ASSERT(offsetof(CNIFOption, m_pHotkeyScroll)       == 0x110C);
C_ASSERT(offsetof(CNIFOption, m_pSelectedHotkey)     == 0x1214);
C_ASSERT(offsetof(CNIFOption, m_adwHotkey)           == 0x1218);
C_ASSERT(offsetof(CNIFOption, m_aHotkey)             == 0x12A0);
C_ASSERT(offsetof(CNIFOption, m_vecKeySlots)         == 0x1744);
C_ASSERT(offsetof(CNIFOption, m_listKeySlots)        == 0x1754);
C_ASSERT(offsetof(CNIFOption, m_aViewOption)         == 0x1760);
C_ASSERT(offsetof(CNIFOption, m_aGameOption)         == 0x18EC);
C_ASSERT(offsetof(CNIFOption, m_pGameScroll)         == 0x1B2C);
C_ASSERT(offsetof(CNIFOption, m_vecGameSlots)        == 0x1B30);
C_ASSERT(offsetof(CNIFOption, m_listGameSlots)       == 0x1B40);
C_ASSERT(offsetof(CNIFOption, m_vecCommunityOptions) == 0x1B4C);
C_ASSERT(offsetof(CNIFOption, m_vecViewOptions)      == 0x1B7C);
C_ASSERT(offsetof(CNIFOption, m_pShownOptions)       == 0x1B8C);
C_ASSERT(offsetof(CNIFOption, m_vecShownOptions)     == 0x1B90);

// 0x00EE91B8: the CNIFOption runtime-class record (defined in CNIFOption.cpp).
extern SGWndRuntimeClass g_CNIFOptionRuntimeClass;
