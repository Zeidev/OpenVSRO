#pragma once

#include <stddef.h>           // offsetof
#include <d3d9.h>             // D3DDISPLAYMODE
#include "BSLib/PoolStl.h"    // LList
#include "CIFFrame.h"
#include "CIFListCtrl.h"
#include "SDisplaySettings.h"

struct SGWndRuntimeClass;
class CIFComboBox;
class CIFScrollManager;
class CIFVideoOptionSlot;

// CIFOption_Video (RTTI .?AVCIFOption_Video@@, IFOption_Video.cpp): the video page of the option
// window (CIFOption control 10, resinfo\ifoption_video.txt): the resolution combo (11, one row per
// "W x H" of the adapters' 24 / 32-bit modes of at least 800 x 600), the brightness combo (13), the two
// profile tabs (25 / 26: the two display configurations) and a scroll list (20) of 15 setting rows
// (CIFVideoOptionSlot 100..115 without 114: the quality preset, then the single settings). The page
// edits a copy of the game's display settings; ApplySettings hands it back. sizeof 0xC40 (the factory
// CreateObject 0x6F3120 allocates 3136 bytes). Runtime-class record 0xEEB0F8 (registered at 0xD6E220,
// deleter 0x6F2C90), base CIFFrame.
//
// Primary vtable 0xDAC0BC (CIFFrame's 50 slots); overrides:
//   0 0x6F3040 GetClassMetadataAddress   1 0x6F3060 GetClassMetadataValue   2 0x6F3070 ~CIFOption_Video
//   3 0x6F2CB0 GetSharedDispatchMetadata 10 0x6F3190 OnCreate               11 0x6F2FA0 OnDestroy
//  23 0x6F2CC0 SetVisible (a jump to CIFWnd's)
// Secondary (CTextBoard): only slot 0 0x6F3050 (dtor thunk).
// Message map 0xDAC064 (entries 0xEBA750.., filled by the dynamic initializer 0xD6E250): WM_KEYUP
// OnKeyUp (0x6F2CE0), click on 13 (nothing, 0x6F2D30), click on 25 / 26 OnProfileTab0 / 1 (0x6F4850 /
// 0x6F4860).
class CIFOption_Video : public CIFFrame
{
public:
    enum
    {
        CONTROL_RESOLUTION      = 11,
        CONTROL_BRIGHTNESS      = 13,
        CONTROL_SCROLL          = 20,
        CONTROL_PROFILE_TAB     = 25,   // 25, 26
        CONTROL_OPTION_SLOT     = 100,  // 100 + row
    };
    enum
    {
        PROFILE_COUNT           = SDisplaySettings::CONFIG_COUNT,
        OPTION_ROW_COUNT        = 16,   // rows 1..15 are SDisplayQuality entries 1..15; row 14 is never made
        OPTION_ROW_PRESET       = 0,    // the quality preset (SDisplayConfig::byPreset)
        OPTION_ROW_UNUSED       = 14,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x6F3040): the CIFOption_Video runtime-class record (0xEEB0F8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6F3060): the record's +0x0C dword (0xEEB104, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6F2FB0 (scalar deleting 0x6F3070 frees through MemCacheFree).
    virtual ~CIFOption_Video();
    // slot 3 (0x6F2CB0): the message map 0xDAC064.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6F3190): CIFFrame's, the layout, the combos, the resolutions and the setting rows.
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x6F2FA0): the looked-up display modes are forgotten. AL=1.
    virtual char OnDestroy();
    // slot 23 (0x6F2CC0): CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6F3090
    CIFOption_Video();

    // 0x6F3120: factory create entry of the runtime-class record: MemCacheAlloc(0xC40) + ctor; NULL
    // when the allocation fails.
    static CIFOption_Video* CreateObject();
    // 0x6F2C90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOption_Video* pObject);

    // 0x6F2D40 (CIFVideoOptionSlot::OnSelectionChanged): the preset row chose byPreset: a custom
    // preset first keeps the rows as the custom set; the rows show the preset's set.
    void SelectQualityPreset(BYTE byPreset);
    // 0x6F2E00 (CIFVideoOptionSlot::OnSelectionChanged): a single row changed: the rows that differ
    // from the active set go to the custom set and the preset row shows custom.
    void DetectCustomQuality();
    // 0x6F2ED0 (CIFOption button 50 on this page): the default settings are shown: brightness 2, the
    // default resolution row, the middle quality preset and its quality set.
    void ResetDefaults();
    // 0x6F4210 (CIFOption 0x6EEB50 / 0x6EEDC0): the page into the game's display settings (a new
    // resolution is applied), then the interface windows are arranged anew.
    void ApplySettings();
    // 0x6F43C0 (also OnProfileTab0 / 1): show the profile byProfile: the rows go into the shown
    // profile first, then the rows, the brightness and the resolution show byProfile's.
    void SelectVideoProfile(BYTE byProfile);
    // 0x6F46B0 (CIFOption 0x6EE330 / 0x6EEB50): the page from the game's display settings.
    void LoadSettings();

    // --- message-map handlers ---
    // 0x6F2D30: the brightness control (13): an empty handler.
    void OnBrightnessClicked();
    // 0x6F2CE0 (WM_KEYUP): Esc closes the option window (the parent, when it is a CIFOption). 1 for
    // Esc, else 0.
    int  OnKeyUp(int nKey, int nParam2, int nParam3);
    // 0x6F4850 / 0x6F4860 (click on 25 / 26): show profile 0 / 1.
    void OnProfileTab0() { SelectVideoProfile(0); }
    void OnProfileTab1() { SelectVideoProfile(1); }

private:
    // The display configuration shown (m_settings.nSelected).
    SDisplayConfig& ShownConfig() { return m_settings.aConfig[m_settings.nSelected]; }
    // The selection of the row nRow's combo.
    BYTE GetRowSelection(int nRow) const;
    // The rows 1..15 (without 14) into the quality set *pQuality.
    void StoreRows(SDisplayQuality* pQuality) const;
    // The rows 1..15 (without 14) show the quality set quality.
    void ShowRows(const SDisplayQuality& quality);

public:
    CIFComboBox*            m_pResolutionCombo;         // +0x7B0 control 11
    CIFComboBox*            m_pBrightnessCombo;         // +0x7B4 control 13
    CIFWnd*                 m_apProfileTab[PROFILE_COUNT];  // +0x7B8 controls 25, 26
    int                     m_nDefaultResolution;       // +0x7C0 the 1280 x 1024 row (0: none)
    int                     m_nAppliedResolution;       // +0x7C4 the resolution row last applied
    CIFScrollManager*       m_pScroll;                  // +0x7C8 control 20
    CIFVideoOptionSlot*     m_apOptionSlot[OPTION_ROW_COUNT];   // +0x7CC (row 14 stays unset)
    SDisplaySettings        m_settings;                 // +0x80C the edited copy of g_Game.m_displaySettings
    LList<D3DDISPLAYMODE*>::Type m_listDisplayModes;    // +0x868 every mode a row was looked up for
    CIFListCtrl             m_resolutionList;           // +0x874 the resolution rows (text, item data: the
                                                        //        D3DDISPLAYMODE; combo index = row)

private:
    CIFOption_Video(const CIFOption_Video&);            // not defined
    CIFOption_Video& operator=(const CIFOption_Video&); // not defined
};

C_ASSERT(sizeof(CIFOption_Video) == 0xC40);
C_ASSERT(offsetof(CIFOption_Video, m_pResolutionCombo)   == 0x7B0);
C_ASSERT(offsetof(CIFOption_Video, m_apProfileTab)       == 0x7B8);
C_ASSERT(offsetof(CIFOption_Video, m_nDefaultResolution) == 0x7C0);
C_ASSERT(offsetof(CIFOption_Video, m_pScroll)            == 0x7C8);
C_ASSERT(offsetof(CIFOption_Video, m_apOptionSlot)       == 0x7CC);
C_ASSERT(offsetof(CIFOption_Video, m_settings)           == 0x80C);
C_ASSERT(offsetof(CIFOption_Video, m_listDisplayModes)   == 0x868);
C_ASSERT(offsetof(CIFOption_Video, m_resolutionList)     == 0x874);

// 0x00EEB0F8: the CIFOption_Video runtime-class record (defined in CIFOption_Video.cpp).
extern SGWndRuntimeClass g_CIFOption_VideoRuntimeClass;
