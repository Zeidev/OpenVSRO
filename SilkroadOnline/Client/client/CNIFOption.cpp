#include "CNIFOption.h"
#include "CIFCOSManager.h"
#include "CIFAction.h"
#include "ClientResolution.h"                   // ApplyClientResolution (0x835510)
#include "CIFCOSCommand.h"
#include "CIFSystemWnd.h"
#include "CIFMainPopup.h"
#include "CIFQuickPartyWnd.h"
#include "CNIFCheckBox.h"
#include "CNIFComboBox.h"
#include "CNIFGameOptionSlot.h"
#include "CNIFKeyOptionSlot.h"
#include "CNIFScrollBar.h"
#include "CNIFSliderCtrl.h"
#include "CNIFUnderMenuBar.h"
#include "CNIFTabButton.h"
#include "CNIFVideoOptionSlot.h"
#include "CCOSDataMgr.h"                        // CCOSDataMgr::m_dwCurrentCosId
#include "CGame.h"                              // g_Game, ConvertVolumeToAttenuation
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "ClientOptions.h"                      // SaveClientOptions
#include "SSilkCfgRecord.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "D3DAdapterInfo.h"                     // the adapters' display modes
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE91B8: "CNIFOption", sizeof 0x1BA0, base CNIFMainFrame (registered at 0xD69470).
SGWndRuntimeClass g_CNIFOptionRuntimeClass("CNIFOption", CNIFOption::CreateObject, CNIFOption::DestroyObject,
                                           &g_CNIFMainFrameRuntimeClass, sizeof(CNIFOption), 0);

// 0xD96094: the CNIFOption message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOption, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOption::OnBindControls)        // 0x600850
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFOption::OnKeyDown)       // 0x5F6470
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CNIFOption::OnTabChanged)                         // 0x5F63A0
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CNIFOption::OnTabChanged)                         // 0x5F63A0
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CNIFOption::OnTabChanged)                         // 0x5F63A0
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CNIFOption::OnTabChanged)                         // 0x5F63A0
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CNIFOption::ResetCurrentTab)                        // 0x5FDA90
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CNIFOption::OnAccept)                               // 0x5FE5A0
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CNIFOption::OnCancel)                               // 0x5F6490
    MSGMAP_ENTRY(0x1, 0x0, 9, 9, MSGSIG_V, CNIFOption::OnApply)                                // 0x5FE670
    MSGMAP_ENTRY(0x1, 0x0, 24, 24, MSGSIG_V, CNIFOption::OnDisplayConfig0)                     // 0x5FDDB0
    MSGMAP_ENTRY(0x1, 0x0, 25, 25, MSGSIG_V, CNIFOption::OnDisplayConfig1)                     // 0x5FDDC0
    MSGMAP_ENTRY(0x1, 0x0, 203, 203, MSGSIG_V, CNIFOption::OnGraphicsRadioClicked)             // 0x5F64A0
    MSGMAP_ENTRY(0x1, 0x0, 204, 204, MSGSIG_V, CNIFOption::OnGraphicsRadioClicked)             // 0x5F64A0
    MSGMAP_ENTRY(0x1, 0x0, 207, 207, MSGSIG_V, CNIFOption::OnGraphicsRadioClicked)             // 0x5F64A0
    MSGMAP_ENTRY(0x1, 0x0, 208, 208, MSGSIG_V, CNIFOption::OnGraphicsRadioClicked)             // 0x5F64A0
    MSGMAP_ENTRY(0x1, 0x0, 209, 209, MSGSIG_V, CNIFOption::OnGraphicsRadioClicked)             // 0x5F64A0
    MSGMAP_ENTRY(0x2, 0x1, 465, 465, MSGSIG_V_MESSAGE_HWND, CNIFOption::OnGraphicsScroll)      // 0x5FC490
    MSGMAP_ENTRY(0x1, 0x0, 254, 254, MSGSIG_V, CNIFOption::OnMuteChanged)                      // 0x5F6800
    MSGMAP_ENTRY(0x100, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFOption::OnHotkeyInput)   // 0x5FB460
    MSGMAP_ENTRY(0x1, 0x0, 110, 110, MSGSIG_V, CNIFOption::OnHotkeyMode0)                      // 0x5F69D0
    MSGMAP_ENTRY(0x1, 0x0, 111, 111, MSGSIG_V, CNIFOption::OnHotkeyMode1)                      // 0x5F6A00
    MSGMAP_ENTRY(0x2, 0x1, 20, 20, MSGSIG_V_MESSAGE_HWND, CNIFOption::OnHotkeyScroll)          // 0x5FC530
    MSGMAP_ENTRY(0x1, 0x0, 103, 103, MSGSIG_V, CNIFOption::OnGameCategoryChanged)              // 0x5FEEA0
    MSGMAP_ENTRY(0x1, 0x0, 194, 194, MSGSIG_V, CNIFOption::OnGameCategoryChanged)              // 0x5FEEA0
    MSGMAP_ENTRY(0x1, 0x0, 195, 195, MSGSIG_V, CNIFOption::OnGameCategoryChanged)              // 0x5FEEA0
    MSGMAP_ENTRY(0x1, 0x0, 196, 196, MSGSIG_V, CNIFOption::OnGameCategoryChanged)              // 0x5FEEA0
    MSGMAP_ENTRY(0x2, 0x1, 546, 546, MSGSIG_V_MESSAGE_HWND, CNIFOption::OnGameScrollChanged)   // 0x5F6BE0
END_MSGMAP()

// --- unported callees ---
class CIFAction;
class CIFMainPopup;

namespace
{
    const char kOptionSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFOption.cpp";

    const DWORD kDropDownColor = 0xB4000000;   // the combos' drop-down background
    const int   kDefaultBrightness = 2;        // UIIT_STT_NORMAL
    const int   kDefaultVolume = 50;
    const LONG  kMutedVolume = -10000;
    const int   kVolumeTrackLength = 452;

    // pRoot's child nId1, then that one's child nId2 (both CNIFWnd::FindChildById).
    template <class T>
    T* FindControl(CNIFWnd* pRoot, int nId1, int nId2)
    {
        CNIFWnd* pPage = static_cast<CNIFWnd*>(pRoot->FindChildById(nId1));
        return static_cast<T*>(pPage->FindChildById(nId2));
    }

    template <class T>
    T* FindControl(CNIFWnd* pRoot, int nId1, int nId2, int nId3)
    {
        return static_cast<T*>(FindControl<CNIFWnd>(pRoot, nId1, nId2)->FindChildById(nId3));
    }

    // Rows on a two-per-step page: the scroll range for nEntries entries and nRows rows.
    int GetScrollRange(int nEntries, int nRows)
    {
        if ( nRows >= nEntries )
            return 0;
        const int nHidden = nEntries - nRows;
        return nHidden / 2 + nHidden % 2;
    }

    void AssignText(LWString& strOut, const wchar_t* pszKey)
    {
        strOut = *g_TextStringManager.GetText(pszKey);
    }

    void AddChoiceText(SVideoOptionEntry& entry, const wchar_t* pszKey)
    {
        entry.vecChoices.push_back(*g_TextStringManager.GetText(pszKey));
    }

    void SetVideoOptionText(SVideoOptionEntry& entry, BYTE byIndex, const wchar_t* pszName,
                            const wchar_t* pszTooltip)
    {
        entry.byIndex = byIndex;
        AssignText(entry.strName, pszName);
        AssignText(entry.strTooltip, pszTooltip);
    }

    // The 33 hotkey names, in CGInterface's key-binding order.
    const wchar_t* const kHotkeyNameKeys[CNIFOption::HOTKEY_COUNT] =
    {
        L"UIIT_STT_CHARACTER", L"UIIT_STT_INVENTORY", L"UIIT_STT_SKILL", L"UIIT_STT_ACTION",
        L"UIIT_STT_PARTY", L"UIIT_STT_QUEST", L"UIIT_STT_COMMUNITY", L"UIIT_STT_WORLDMAP",
        L"UIIT_STT_HWANMODE", L"UIIT_STT_HELP", L"UIIT_STT_VIEW_DROPPED_ITEM",
        L"UIIT_STT_MOUSE_RIGHT_BUTTON", L"UIIT_STT_TOGGLE_CONTENTS_MENU_SITDOWNSTAND",
        L"UIIT_STT_TOGGLE_CONTENTS_MENU_AUTOGET", L"UIIT_STT_OPTION_COS_INFO", L"UIIT_STT_OPTION_COS_RIDE",
        L"UIIT_STT_OPTION_COS_SUMMONCANCEL", L"UIIT_STT_OPTION_COS_FOLLOW", L"UIIT_STT_OPTION_COS_ATTACK",
        L"UIIT_STT_OPTION_COS_AI", L"UIIT_CTL_REPLY_TT", L"UIIT_PAG_MACROPOTION_TITLE",
        L"UIIT_STT_OPTION_COS", L"UIIT_CTL_PARTYMATCH_MAINBUTTEN", L"UIIT_CTL_ALCHEMYBOX",
        L"UIIT_STT_ENEMYUSER_SELECT_KEY", L"UIIT_STT_LATEST_TARGET", L"UIIT_STT_ASSIST_TARGET",
        L"UIIT_STT_FACE_TARGET", L"UIIT_STT_USER_MOSTER_BLIND", L"UIIT_CTL_TC_TRAININGCAMP",
        L"UIIT_STT_BLIND_ALLY", L"UIIT_STT_BLIND_ENEMY",
    };

    struct SGameOptionText
    {
        const wchar_t* pszKey;
        DWORD          dwOptionId;
    };

    // CNIFOption::m_aViewOption
    const SGameOptionText kViewOptionText[CNIFOption::VIEW_OPTION_COUNT] =
    {
        { L"UIIT_STT_ONESELF_SIGN", 0 },             { L"UIIT_STT_OTHER_CHAR_SIGN", 1 },
        { L"UIIT_STT_MONSTER_SIGN", 2 },             { L"UIIT_STT_NPC_SIGN", 3 },
        { L"UIIT_STT_GUILDVIEW_SIGN", 4 },           { L"UIIT_STT_FIRSTSTEP_MARK_SIGN", 5 },
        { L"UIIT_STT_FORT_USERMARK_NAME_SIGN", 6 },  { L"UIIT_STT_QUICKSTATE_OWNER", 7 },
        { L"UIIT_STT_QUICKSTATE_COS", 8 },           { L"UIIT_STT_QUICKSTATE_PARTY", 9 },
        { L"UIIT_STT_QUICKSTATE_MONSTER", 10 },
    };

    // CNIFOption::m_aGameOption. (The whisper switch has id 1 like the party invitation; only ids 14
    // and 15 are tested.)
    const SGameOptionText kGameOptionText[CNIFOption::GAME_OPTION_COUNT] =
    {
        { L"UIIT_STT_GUIDEVIEW_SIGN", 0 },           { L"UIIT_STT_INVITE_PARTY_SIGN", 1 },
        { L"UIIT_STT_REQUEST_EXCHANGE_SIGN", 2 },    { L"UIIT_STT_GET_WHISPER_SIGN", 1 },
        { L"UIIT_MSG_SYSTEM_WND_HIDEMSG", 4 },       { L"UIIT_MSG_QUICK_PARTY_CHARACTER_BUFF", 5 },
        { L"UIIT_STT_WINDOWMODE_CHANGE", 6 },        { L"UIIT_STT_INTRO_USER_MOSTER_BLIND", 7 },
        { L"UIIT_STT_BLIND_SILK_COS", 8 },           { L"UIIT_STT_CAUTION_HP", 9 },
        { L"UIIT_STT_CAUTION_MP", 10 },              { L"UIIT_STT_CAUTION_SOUND", 11 },
        { L"UIIT_STT_QUICKPARTY_OPEN_GUIDE", 12 },   { L"UIIT_CTL_ACTION_LIST_ACTIVE", 13 },
        { L"UIIT_CTL_CAMERA_ROTATE_METHOD1", 14 },   { L"UIIT_CTL_CAMERA_ROTATE_METHOD2", 15 },
    };

    // m_aViewOption / m_aGameOption indexes the code tests.
    enum
    {
        VIEW_BEGINNER_MARK = 5,
        GAME_CAUTION_HP = 9,
        GAME_CAUTION_MP = 10,
        GAME_CAUTION_SOUND = 11,
        GAME_CAMERA_METHOD1 = 14,
        GAME_CAMERA_METHOD2 = 15,
    };
}

// 0x5FD3F0
CNIFOption::CNIFOption()   // : CNIFMainFrame() (0x4799C0), then the members in order
    : m_nCurrentTab(0)
    , m_pGraphicsScroll(NULL)
    , m_pHotkeyScroll(NULL)
    , m_pSelectedHotkey(NULL)
    , m_pGameScroll(NULL)
    , m_pShownOptions(&m_vecShownOptions)
{
}

// 0x5FB120: the members in reverse order, then ~CNIFMainFrame (0x479A30).
CNIFOption::~CNIFOption()
{
}

// 0x5FE2C0
CNIFOption* CNIFOption::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOption));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOption();
}

// 0x5F6350
void CNIFOption::DestroyObject(CNIFOption* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOption();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5FB430)
void* CNIFOption::GetClassMetadataAddress()
{
    return &g_CNIFOptionRuntimeClass;
}

// slot 1 (0x5FB450): the dword at record+0x0C (0xEE91C4).
INT_PTR CNIFOption::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOptionRuntimeClass.pParent;
}

// slot 3 (0x5F6380)
void* CNIFOption::GetSharedDispatchMetadata()
{
    return &g_CNIFOptionMessageMap;
}

// slot 10 (0x5F6390)
char CNIFOption::OnCreate(int nParam)
{
    CNIFMainFrame::OnCreate(nParam);
    return 1;
}

// slot 12 (0x5F6570)
void CNIFOption::UpdateChildrenAndOrder()
{
    const SAudioOptions& options = g_Game.m_audioOptions;
    const int nMusic = m_apVolumeSlider[SAudioOptions::CHANNEL_MUSIC]->m_nPos;
    if ( options.anVolume[SAudioOptions::CHANNEL_MUSIC] != nMusic
      && !m_apMuteCheck[SAudioOptions::CHANNEL_MUSIC]->m_bChecked )
        g_pSoundBody->SetMusicVolume(ConvertVolumeToAttenuation(nMusic));
    const int nEffect = m_apVolumeSlider[SAudioOptions::CHANNEL_EFFECT]->m_nPos;
    if ( options.anVolume[SAudioOptions::CHANNEL_EFFECT] != nEffect
      && !m_apMuteCheck[SAudioOptions::CHANNEL_EFFECT]->m_bChecked )
        g_pSoundBody->SetMasterVolume(ConvertVolumeToAttenuation(nEffect));
    const int nEnvironment = m_apVolumeSlider[SAudioOptions::CHANNEL_ENVIRONMENT]->m_nPos;
    if ( options.anVolume[SAudioOptions::CHANNEL_ENVIRONMENT] != nEnvironment
      && !m_apMuteCheck[SAudioOptions::CHANNEL_ENVIRONMENT]->m_bChecked )
        g_pSoundBody->SetEnvironmentVolume(ConvertVolumeToAttenuation(nEnvironment));
}

// slot 36 (0x5F63F0)
int CNIFOption::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    CNIFScrollBar* pScroll;
    if ( m_nCurrentTab == TAB_GRAPHICS )
        pScroll = m_pGraphicsScroll;
    else if ( m_nCurrentTab == TAB_HOTKEY )
        pScroll = m_pHotkeyScroll;
    else
        return 1;
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        pScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        pScroll->ScrollForward(0);
    return 1;
}

// slot 43 (0x5F63B0)
char CNIFOption::CloseWindow()
{
    // Not in the original (fix): the volume sliders and mute boxes play their values at once
    // (UpdateChildrenAndOrder, OnMuteChanged) and the original never takes that preview back when the window closes
    // without applying (Cancel 0x5F6490, Escape 0x5F6470, the close button). The applied options are
    // played again and the controls show them; after OK / Apply they are the same values.
    g_Game.ApplyAudioOptions(&g_Game.m_audioOptions);
    LoadAudioSettings();
    SetVisible(0);
    static_cast<CIFSystemWnd*>(GetParent())->ToggleOptionWnd(0);
    g_pCGInterface->FindWindow98()->SetVisible(0);
    return 1;
}

// 0x600850
int CNIFOption::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static_cast<CNIFTabButton*>(FindChildById(TAB_GRAPHICS))->SetActive(1);
    static_cast<CNIFTabButton*>(FindChildById(TAB_SOUND))->SetActive(0);
    static_cast<CNIFTabButton*>(FindChildById(TAB_HOTKEY))->SetActive(0);
    static_cast<CNIFTabButton*>(FindChildById(TAB_GAME))->SetActive(0);
    m_nCurrentTab = TAB_GRAPHICS;
    InitializeGraphicsOptions();
    InitializeAudioOptions();
    InitializeHotkeyOptions();
    InitializeGameOptions();
    return 0;
}

// 0x5F6470
int CNIFOption::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey == VK_ESCAPE )
        CloseWindow();
    return 1;
}

// 0x5F63A0
void CNIFOption::OnTabChanged()
{
    m_nCurrentTab = CGWnd::GetMessageSenderControlId();
}

// 0x5FDA90
void CNIFOption::ResetCurrentTab()
{
    switch ( m_nCurrentTab )
    {
    case TAB_GRAPHICS: ResetGraphicsOptions(); break;
    case TAB_SOUND:    ResetAudioOptions();    break;
    case TAB_HOTKEY:   ResetHotkeys();         break;
    case TAB_GAME:     ResetGameOptions();     break;
    }
}

// The common tail of OnAccept / OnApply: the hotkey captions of the quick bar, the action window and
// the summoned COS's command window follow the bindings.
static void RefreshHotkeyCaptions()
{
    g_pCGInterface->GetUnderMenuBar()->UpdateHotkeyLabels();
    g_pCGInterface->GetMainPopup()->GetActionWnd()->RefreshActionCaptions();
    // (The original looks the command window up twice.)
    const DWORD dwCosId = g_pLocalPlayer->GetCosDataMgr()->m_dwCurrentCosId;   // 0x99DE40 (inline)
    CGWnd* pCommand = static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->FindCOSControlWindow(dwCosId);
    if ( pCommand )
        static_cast<CIFCOSCommand*>(pCommand)->RefreshCommandTooltips();
}

// 0x5FE5A0
void CNIFOption::OnAccept()
{
    ApplyGraphicsSettings();
    ApplyAudioSettings();
    ApplyHotkeySettings();
    ApplyGameSettings();
    SaveOptions();
    RefreshHotkeyCaptions();
    CloseWindow();
}

// 0x5F6490
void CNIFOption::OnCancel()
{
    CloseWindow();
}

// 0x5FE670
void CNIFOption::OnApply()
{
    switch ( m_nCurrentTab )
    {
    case TAB_GRAPHICS:
        if ( m_aVideoOption[0].bySelection == SDisplayConfig::PRESET_CUSTOM )
            StoreQualityLevels(&GetCurrentConfig().custom);
        ApplyGraphicsSettings();
        LoadGraphicsSettings();
        break;
    case TAB_SOUND:
        ApplyAudioSettings();
        break;
    case TAB_HOTKEY:
        ApplyHotkeySettings();
        break;
    case TAB_GAME:
        ApplyGameSettings();
        break;
    }
    SaveOptions();
    RefreshHotkeyCaptions();
}

// 0x5F64A0
void CNIFOption::OnGraphicsRadioClicked()
{
    const int nControl = CGWnd::GetMessageSenderControlId();
    FindControl<CNIFCheckBox>(this, CONTROL_GRAPHICS_PAGE, nControl)->SetChecked(1);
    switch ( nControl )
    {
    case CONTROL_FULLSCREEN:
        m_pWindowedCheck->SetChecked(0);
        break;
    case CONTROL_WINDOWED:
        m_pFullscreenCheck->SetChecked(0);
        break;
    case CONTROL_CAMERA_MODE0:
        m_apCameraModeCheck[1]->SetChecked(0);
        m_apCameraModeCheck[2]->SetChecked(0);
        break;
    case CONTROL_CAMERA_MODE1:
        m_apCameraModeCheck[0]->SetChecked(0);
        m_apCameraModeCheck[2]->SetChecked(0);
        break;
    case CONTROL_CAMERA_MODE2:
        m_apCameraModeCheck[0]->SetChecked(0);
        m_apCameraModeCheck[1]->SetChecked(0);
        break;
    }
}

// 0x5FC490
void CNIFOption::OnGraphicsScroll(int /*nArg1*/, int /*nArg2*/)
{
    if ( !m_pGraphicsScroll )
        return;
    // Entry 14 is never shown: a page reaching it shows entry 15 in its place.
    int nEntry = m_pGraphicsScroll->m_nPos * 2;
    for ( size_t nRow = 0; nRow < m_vecVideoSlots.size(); ++nRow )
    {
        if ( nEntry == 14 || nEntry == 15 )
            ++nEntry;
        if ( nEntry < VIDEO_OPTION_COUNT )
        {
            m_vecVideoSlots[nRow]->SetOptionData(&m_aVideoOption[nEntry]);
            ++nEntry;
        }
        else
            m_vecVideoSlots[nRow]->SetOptionData(NULL);
    }
}

// 0x5F6800
void CNIFOption::OnMuteChanged()
{
    g_pSoundBody->SetMusicVolume(m_apMuteCheck[SAudioOptions::CHANNEL_MUSIC]->m_bChecked ? kMutedVolume
        : ConvertVolumeToAttenuation(m_apVolumeSlider[SAudioOptions::CHANNEL_MUSIC]->m_nPos));
    g_pSoundBody->SetMasterVolume(m_apMuteCheck[SAudioOptions::CHANNEL_EFFECT]->m_bChecked ? kMutedVolume
        : ConvertVolumeToAttenuation(m_apVolumeSlider[SAudioOptions::CHANNEL_EFFECT]->m_nPos));
    g_pSoundBody->SetEnvironmentVolume(m_apMuteCheck[SAudioOptions::CHANNEL_ENVIRONMENT]->m_bChecked ? kMutedVolume
        : ConvertVolumeToAttenuation(m_apVolumeSlider[SAudioOptions::CHANNEL_ENVIRONMENT]->m_nPos));
}

// 0x5FB460
int CNIFOption::OnHotkeyInput(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( m_nCurrentTab != TAB_HOTKEY )
        return 0;
    switch ( nKey )
    {
    // Keys that cannot be bound: Clear, Pause, the IME mode keys, Escape, the cursor keys, Print
    // Screen, the digits, Sleep, the numeric pad, F1 .. F12, Num Lock, Scroll Lock and the IME process
    // key.
    case VK_CLEAR: case VK_PAUSE: case VK_KANA: case VK_JUNJA: case VK_FINAL: case VK_KANJI:
    case VK_ESCAPE:
    case VK_LEFT: case VK_UP: case VK_RIGHT: case VK_DOWN: case VK_SNAPSHOT:
    case '0': case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
    case 0x5F:   // VK_SLEEP
    case VK_NUMPAD0: case VK_NUMPAD1: case VK_NUMPAD2: case VK_NUMPAD3: case VK_NUMPAD4:
    case VK_NUMPAD5: case VK_NUMPAD6: case VK_NUMPAD7: case VK_NUMPAD8: case VK_NUMPAD9:
    case VK_MULTIPLY: case VK_ADD: case VK_SEPARATOR: case VK_SUBTRACT: case VK_DECIMAL: case VK_DIVIDE:
    case VK_F1: case VK_F2: case VK_F3: case VK_F4: case VK_F5: case VK_F6: case VK_F7: case VK_F8:
    case VK_F9: case VK_F10: case VK_F11: case VK_F12:
    case VK_NUMLOCK: case VK_SCROLL:
    case VK_PROCESSKEY:
        return 1;
    }
    if ( m_pSelectedHotkey )
    {
        // The key leaves every other hotkey it was bound to.
        for ( int i = 0; i < HOTKEY_COUNT; ++i )
        {
            if ( !m_aHotkey[i].dwSelected && m_aHotkey[i].dwVirtualKey == (DWORD)nKey )
                m_aHotkey[i].dwVirtualKey = 0;
        }
        m_pSelectedHotkey->dwVirtualKey = nKey;
        for ( int i = 0; i < HOTKEY_COUNT; ++i )
            m_adwHotkey[i] = m_aHotkey[i].dwVirtualKey;
        for ( size_t nRow = 0; nRow < m_vecKeySlots.size(); ++nRow )
            m_vecKeySlots[nRow]->RefreshKeyBinding();
    }
    return 1;
}

// 0x5F69D0
void CNIFOption::OnHotkeyMode0()
{
    if ( m_apHotkeyModeCheck[1]->m_bChecked )
        m_apHotkeyModeCheck[1]->SetChecked(0);
    m_apHotkeyModeCheck[0]->SetChecked(1);
}

// 0x5F6A00
void CNIFOption::OnHotkeyMode1()
{
    if ( m_apHotkeyModeCheck[0]->m_bChecked )
        m_apHotkeyModeCheck[0]->SetChecked(0);
    m_apHotkeyModeCheck[1]->SetChecked(1);
}

// 0x5FC530
void CNIFOption::OnHotkeyScroll(int /*nArg1*/, int /*nArg2*/)
{
    if ( !m_pHotkeyScroll )
        return;
    int nEntry = m_pHotkeyScroll->m_nPos * 2;
    for ( size_t nRow = 0; nRow < m_vecKeySlots.size(); ++nRow )
    {
        CNIFKeyOptionSlot* pSlot = m_vecKeySlots[nRow];
        pSlot->SetVisible(0);
        if ( nEntry < HOTKEY_COUNT )
        {
            pSlot->SetBindingData(&m_aHotkey[nEntry]);
            ++nEntry;
        }
        pSlot->SetSelected(m_pSelectedHotkey == pSlot->m_pEntry);
    }
}

// 0x5FEEA0
void CNIFOption::OnGameCategoryChanged()
{
    switch ( CGWnd::GetMessageSenderControlId() )
    {
    case CONTROL_CATEGORY_GAME:      *m_pShownOptions = m_vecGameOptions;      break;
    case CONTROL_CATEGORY_COMMUNITY: *m_pShownOptions = m_vecCommunityOptions; break;
    case CONTROL_CATEGORY_VIEW:      *m_pShownOptions = m_vecViewOptions;      break;
    case CONTROL_CATEGORY_SYSTEM:    *m_pShownOptions = m_vecSystemOptions;    break;
    }
    RefreshGameOptionRows(m_pShownOptions);
}

// 0x5FEB50
void CNIFOption::AddGraphicsOptionSlot(CNIFVideoOptionSlot* pSlot)
{
    m_listVideoSlots.push_front(pSlot);
    m_vecVideoSlots.clear();
    for ( LList<CNIFVideoOptionSlot*>::Type::iterator it = m_listVideoSlots.begin(); it != m_listVideoSlots.end(); ++it )
        m_vecVideoSlots.push_back(*it);
}

// 0x5FEC80
void CNIFOption::AddHotkeyOptionSlot(CNIFKeyOptionSlot* pSlot)
{
    m_listKeySlots.push_front(pSlot);
    m_vecKeySlots.clear();
    for ( LList<CNIFKeyOptionSlot*>::Type::iterator it = m_listKeySlots.begin(); it != m_listKeySlots.end(); ++it )
        m_vecKeySlots.push_back(*it);
}

// 0x5FED90
void CNIFOption::AddGameOptionSlot(CNIFGameOptionSlot* pSlot)
{
    m_listGameSlots.push_front(pSlot);
    m_vecGameSlots.clear();
    for ( LList<CNIFGameOptionSlot*>::Type::iterator it = m_listGameSlots.begin(); it != m_listGameSlots.end(); ++it )
        m_vecGameSlots.push_back(*it);
}

// --- quality levels <-> entries ---

void CNIFOption::StoreQualityLevels(SDisplayQuality* pQuality) const
{
    // Not in the original (fix): 0x005FD5F0 omits the visible graphics option at index 15.
    for ( int i = 1; i <= 15; ++i )
    {
        if ( i != 14 )
            pQuality->abEntry[i] = m_aVideoOption[i].bySelection;
    }
}

void CNIFOption::LoadQualityLevels(const SDisplayQuality& quality)
{
    // Not in the original (fix): 0x005FE330 omits the visible graphics option at index 15.
    for ( int i = 1; i <= 15; ++i )
    {
        if ( i != 14 )
            m_aVideoOption[i].bySelection = quality.abEntry[i];
    }
}

void CNIFOption::RefreshGraphicsRows()
{
    for ( size_t nRow = 0; nRow < m_vecVideoSlots.size(); ++nRow )
        m_vecVideoSlots[nRow]->RefreshSelection();
}

// The resolution combo selects the row whose display mode has the current configuration's resolution;
// the row, or -1 when none matches (LoadGraphicsSettings 0x5FE330 also takes it as the applied row).
// The walk ends with the rows (the original walks m_listDisplayModes, every looked-up mode with
// duplicates, and reads the row's item data without testing GetItemData: past the last row it
// compares the previous row's, or an uninitialised, pointer).
int CNIFOption::SelectConfigResolution()
{
    const SDisplayConfig& config = GetCurrentConfig();
    DWORD_PTR dwModeData = 0;
    int nRow = 0;
    for ( LList<D3DDISPLAYMODE*>::Type::iterator it = m_listDisplayModes.begin(); it != m_listDisplayModes.end();
          ++it, ++nRow )
    {
        if ( !m_listCtrl.GetItemData(nRow, &dwModeData) )
            break;
        const D3DDISPLAYMODE* pMode = reinterpret_cast<const D3DDISPLAYMODE*>(dwModeData);
        if ( !pMode )
            continue;
        if ( config.nScreenWidth == (int)pMode->Width && config.nScreenHeight == (int)pMode->Height )
        {
            m_pResolutionCombo->SetSelection(nRow);
            return nRow;
        }
    }
    return -1;
}

// --- graphics page ---

// 0x5FEF70
void CNIFOption::InitializeGraphicsOptions()
{
    m_pResolutionCombo = FindControl<CNIFComboBox>(this, CONTROL_GRAPHICS_PAGE, CONTROL_RESOLUTION_PANEL, CONTROL_COMBO);
    m_pBrightnessCombo = FindControl<CNIFComboBox>(this, CONTROL_GRAPHICS_PAGE, CONTROL_BRIGHTNESS_PANEL, CONTROL_COMBO);
    m_pGraphicsScroll = FindControl<CNIFScrollBar>(this, CONTROL_GRAPHICS_PAGE, CONTROL_GRAPHICS_SCROLL);
    m_pWindowedCheck = FindControl<CNIFCheckBox>(this, CONTROL_GRAPHICS_PAGE, CONTROL_WINDOWED);
    m_pFullscreenCheck = FindControl<CNIFCheckBox>(this, CONTROL_GRAPHICS_PAGE, CONTROL_FULLSCREEN);
    m_apCameraModeCheck[0] = FindControl<CNIFCheckBox>(this, CONTROL_GRAPHICS_PAGE, CONTROL_CAMERA_MODE0);
    m_apCameraModeCheck[1] = FindControl<CNIFCheckBox>(this, CONTROL_GRAPHICS_PAGE, CONTROL_CAMERA_MODE1);
    m_apCameraModeCheck[2] = FindControl<CNIFCheckBox>(this, CONTROL_GRAPHICS_PAGE, CONTROL_CAMERA_MODE2);
    m_pGraphicsScroll->SetRange(0, GetScrollRange(VIDEO_OPTION_COUNT, (int)m_vecVideoSlots.size()), 1);

    // Brightness.
    m_pBrightnessCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_STT_VERY_DARK")->c_str());
    m_pBrightnessCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_STT_DARK")->c_str());
    m_pBrightnessCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_STT_NORMAL")->c_str());
    m_pBrightnessCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_STT_LIGHT")->c_str());
    m_pBrightnessCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_STT_VERY_LIGHT")->c_str());
    m_pBrightnessCombo->SetMaxVisibleItems(m_pBrightnessCombo->GetItemCount());
    m_pBrightnessCombo->SetLayoutValue1(1);
    m_pBrightnessCombo->SetDropDownColor(kDropDownColor);
    m_pBrightnessCombo->SetSelection(kDefaultBrightness);

    // Resolutions: one row per "W x H" of the adapters' 24 / 32-bit modes of at least 800 x 600.
    m_nDefaultModeIndex = 0;
    int nModeRows = 0;
    CArrayList* pAdapterList = g_pCamera->m_d3dEnumeration.m_pAdapterInfoList;
    const int nAdapterCount = (int)pAdapterList->Count();
    for ( int nAdapter = 0; nAdapter < nAdapterCount; ++nAdapter )
    {
        // (The original also walks the adapter's device list without using it.)
        D3DAdapterInfo* pAdapter = static_cast<D3DAdapterInfo*>(pAdapterList->GetPtr(nAdapter));
        for ( UINT nMode = 0; nMode < pAdapter->pDisplayModeList->Count(); ++nMode )
        {
            D3DDISPLAYMODE* pMode = static_cast<D3DDISPLAYMODE*>(pAdapter->pDisplayModeList->GetPtr(nMode));
            if ( pMode->Format != D3DFMT_X8R8G8B8 && pMode->Format != D3DFMT_R8G8B8
              && pMode->Format != D3DFMT_A8R8G8B8 )
                continue;
            if ( pMode->Width < 800 || pMode->Height < 600 )
                continue;
            wchar_t szText[512];
            swprintf_s(szText, 512, L"%d x %d", pMode->Width, pMode->Height);
            m_listDisplayModes.push_back(pMode);

            bool bListed = false;
            LWString strRow;
            for ( int nRow = 0; m_listCtrl.GetItemText(nRow, &strRow); ++nRow )
            {
                if ( strRow == szText )
                    bListed = true;
            }
            if ( bListed )
                continue;
            ++nModeRows;
            m_pResolutionCombo->AppendItem(szText);
            m_listCtrl.AddItem(-1, LWString(szText), reinterpret_cast<DWORD_PTR>(pMode), 0);
            if ( pMode->Width == 1280 && pMode->Height == 1024 )
                m_nDefaultModeIndex = m_listCtrl.GetContentExtent() - 1;
        }
    }
    m_pResolutionCombo->SetMaxVisibleItems(nModeRows);
    m_pResolutionCombo->SetLayoutValue1(1);
    m_pResolutionCombo->SetDropDownColor(kDropDownColor);
    m_pResolutionCombo->SetSelection(nModeRows - 1);

    // The quality settings (entry 0 the preset, 14 unused).
    SVideoOptionEntry* aEntry = m_aVideoOption;
    SetVideoOptionText(aEntry[0], 0, L"UILM_TEXT_GRAPHIC_QUALITY", L"UIIT_STT_VIDIO_TTDESC_03");
    aEntry[0].dwKind = CNIFVideoOptionSlot::KIND_PRESET;
    AddChoiceText(aEntry[0], L"UIIT_STT_LOW");
    AddChoiceText(aEntry[0], L"UIIT_STT_MIDDLE");
    AddChoiceText(aEntry[0], L"UIIT_STT_HIGH");
    AddChoiceText(aEntry[0], L"UIIT_STT_GRAPHIC_QUALITY_CONTROL_WAR");
    AddChoiceText(aEntry[0], L"UIIT_STT_GRAPHIC_QUALITY_CONTROL_USER");

    SetVideoOptionText(aEntry[1], 1, L"UIIT_STT_SHADOW_DETAIL", L"UIIT_STT_VIDIO_TTDESC_04");
    AddChoiceText(aEntry[1], L"UIIT_STT_NONE");
    AddChoiceText(aEntry[1], L"UIIT_STT_CIRCLE");
    AddChoiceText(aEntry[1], L"UIIT_STT_DETAIL");

    static const wchar_t* const kRangeChoices[] = { L"1", L"2", L"3", L"4", L"5" };
    SetVideoOptionText(aEntry[2], 2, L"UIIT_STT_SCENERY_SIGHT_RANGE", L"UIIT_STT_VIDIO_TTDESC_05");
    for ( int i = 0; i < 5; ++i )
        aEntry[2].vecChoices.push_back(LWString(kRangeChoices[i]));
    SetVideoOptionText(aEntry[3], 3, L"UIIT_STT_CHAR_SIGHT_RANGE", L"UIIT_STT_VIDIO_TTDESC_06");
    for ( int i = 0; i < 5; ++i )
        aEntry[3].vecChoices.push_back(LWString(kRangeChoices[i]));

    SetVideoOptionText(aEntry[4], 4, L"UIIT_STT_WATER_REFLECTION", L"UIIT_STT_VIDIO_TTDESC_07");
    AddChoiceText(aEntry[4], L"UIIT_STT_OFF");
    AddChoiceText(aEntry[4], L"UIIT_STT_ON");
    SetVideoOptionText(aEntry[5], 5, L"UIIT_STT_WATER_DETAIL", L"UIIT_STT_VIDIO_TTDESC_08");
    AddChoiceText(aEntry[5], L"UIIT_STT_LOW");
    AddChoiceText(aEntry[5], L"UIIT_STT_MIDDLE");
    AddChoiceText(aEntry[5], L"UIIT_STT_HIGH");
    SetVideoOptionText(aEntry[6], 6, L"UIIT_STT_METAL_DETAIL", L"UIIT_STT_VIDIO_TTDESC_09");
    AddChoiceText(aEntry[6], L"UIIT_STT_OFF");
    AddChoiceText(aEntry[6], L"UIIT_STT_ON");
    SetVideoOptionText(aEntry[7], 7, L"UIIT_STT_LIGHT_EFFECT", L"UIIT_STT_VIDIO_TTDESC_10");
    AddChoiceText(aEntry[7], L"UIIT_STT_OFF");
    AddChoiceText(aEntry[7], L"UIIT_STT_ON");
    SetVideoOptionText(aEntry[8], 8, L"UIIT_STT_FILTERING", L"UIIT_STT_VIDIO_TTDESC_15");
    AddChoiceText(aEntry[8], L"UIIT_STT_OFF");
    AddChoiceText(aEntry[8], L"UIIT_STT_ON");
    SetVideoOptionText(aEntry[9], 9, L"UIIT_STT_TEXTER_DETAIL", L"UIIT_STT_VIDIO_TTDESC_11");
    AddChoiceText(aEntry[9], L"UIIT_STT_LOW");
    AddChoiceText(aEntry[9], L"UIIT_STT_MIDDLE");
    AddChoiceText(aEntry[9], L"UIIT_STT_HIGH");
    SetVideoOptionText(aEntry[10], 10, L"UIIT_STT_LENS_FLAIR", L"UIIT_STT_VIDIO_TTDESC_12");
    AddChoiceText(aEntry[10], L"UIIT_STT_OFF");
    AddChoiceText(aEntry[10], L"UIIT_STT_ON");
    SetVideoOptionText(aEntry[11], 11, L"UIIT_STT_BLOOM_EFFECT", L"UIIT_STT_VIDIO_TTDESC_13");
    AddChoiceText(aEntry[11], L"UIIT_STT_OFF");
    AddChoiceText(aEntry[11], L"UIIT_STT_ON");
    SetVideoOptionText(aEntry[12], 12, L"UIIT_STT_DYNAMIC_ANIMATION", L"UIIT_STT_VIDIO_TTDESC_14");
    AddChoiceText(aEntry[12], L"UIIT_STT_OFF");
    AddChoiceText(aEntry[12], L"UIIT_STT_ON");
    SetVideoOptionText(aEntry[13], 13, L"UIIT_STT_EFFECT_QUALITY", L"UIIT_STT_VIDIO_TTDESC_16");
    AddChoiceText(aEntry[13], L"UIIT_STT_EFFECT_ALL_OFF");
    AddChoiceText(aEntry[13], L"UIIT_STT_EFFECT_DAMEGE_ON");
    AddChoiceText(aEntry[13], L"UIIT_STT_EFFECT_ALL_ON");
    SetVideoOptionText(aEntry[15], 15, L"UIIT_STT_OPTIMIZE_A_E_EXPRESSION", L"UIIT_STT_VIDIO_TTDESC_17");
    AddChoiceText(aEntry[15], L"UIIT_STT_OPTIMIZE_A_E_CLOTHES");
    AddChoiceText(aEntry[15], L"UIIT_CTL_WARENETWORK_DETAIL_NORMAL");

    // The rows show the first entries (skipping entry 14 as OnGraphicsScroll does).
    int nEntry = 0;
    for ( size_t nRow = 0; nRow < m_vecVideoSlots.size(); ++nRow )
    {
        if ( nEntry == 14 || nEntry == 15 )
            ++nEntry;
        if ( nEntry < VIDEO_OPTION_COUNT )
        {
            m_vecVideoSlots[nRow]->SetOptionData(&m_aVideoOption[nEntry]);
            ++nEntry;
        }
    }

    m_nAppliedModeIndex = m_pResolutionCombo->GetSelection();
    const SDisplaySettings& gameSettings = g_Game.m_displaySettings;   // 0x4F9CC0 (inline)
    CNIFTabButton* pConfig0Tab = FindControl<CNIFTabButton>(this, CONTROL_GRAPHICS_PAGE, CONTROL_CONFIG0_TAB);
    CNIFTabButton* pConfig1Tab = FindControl<CNIFTabButton>(this, CONTROL_GRAPHICS_PAGE, CONTROL_CONFIG1_TAB);
    pConfig0Tab->SetActive(0);
    pConfig1Tab->SetActive(0);
    if ( gameSettings.nSelected == 0 )
        pConfig0Tab->SetActive(1);
    else if ( gameSettings.nSelected == 1 )
        pConfig1Tab->SetActive(1);
    LoadGraphicsSettings();
}

// 0x5FE330
void CNIFOption::LoadGraphicsSettings()
{
    m_displaySettings = g_Game.m_displaySettings;
    const SDisplayConfig& config = GetCurrentConfig();
    LoadQualityLevels(config.current);
    m_pBrightnessCombo->SetSelection(config.byOption21);
    m_aVideoOption[0].bySelection = config.byPreset;
    RefreshGraphicsRows();

    const int nModeRow = SelectConfigResolution();
    if ( nModeRow >= 0 )
        m_nAppliedModeIndex = nModeRow;

    if ( g_Game.m_gameOptions.bWindowed )
    {
        m_pWindowedCheck->SetChecked(1);
        m_pFullscreenCheck->SetChecked(0);
    }
    else
    {
        m_pFullscreenCheck->SetChecked(1);
        m_pWindowedCheck->SetChecked(0);
    }
    m_apCameraModeCheck[0]->SetChecked(0);
    m_apCameraModeCheck[1]->SetChecked(0);
    m_apCameraModeCheck[2]->SetChecked(0);
    const int nCameraMode = g_pCGInterface->GetCameraMode();
    if ( nCameraMode >= 0 && nCameraMode < CAMERA_MODE_COUNT )
        m_apCameraModeCheck[nCameraMode]->SetChecked(1);
    SelectDisplayMode(m_displaySettings.nSelected);
}

// 0x5FDAE0
void CNIFOption::ApplyGraphicsSettings()
{
    SDisplayConfig& config = GetCurrentConfig();
    config.nScreenWidth = GetCurrentDisplayConfig()->nScreenWidth;
    config.nScreenHeight = GetCurrentDisplayConfig()->nScreenHeight;

    const int nModeRow = m_pResolutionCombo->GetSelection();
    if ( nModeRow != m_nAppliedModeIndex )
    {
        // (The original first walks m_listDisplayModes to the row, only for the iterator check.)
        m_nAppliedModeIndex = nModeRow;
        DWORD_PTR dwModeData = 0;
        m_listCtrl.GetItemData(nModeRow, &dwModeData);
        D3DDISPLAYMODE* pMode = reinterpret_cast<D3DDISPLAYMODE*>(dwModeData);
        pMode->RefreshRate = 0;
        config.nScreenWidth = pMode->Width;
        config.nScreenHeight = pMode->Height;
        ApplyClientResolution(pMode);
    }

    StoreQualityLevels(&config.current);
    config.byOption21 = (BYTE)m_pBrightnessCombo->GetSelection();
    config.byPreset = m_aVideoOption[0].bySelection;
    g_Game.m_abSilkCfgOption[CGame::SILKCFG_QUALITY_PRESET] = config.byPreset;
    g_Game.ApplyVideoOptions(&m_displaySettings);   // 0x4F9D30 (inline)
    m_displaySettings = g_Game.m_displaySettings;

    g_Game.m_gameOptions.bWindowed = m_pFullscreenCheck->m_bChecked ? 0 : 1;
    if ( (g_Game.m_gameOptions.bWindowed == 1) != g_pCamera->m_bWindowed )
        g_pMainFrame->ReapplyDisplayOptions(0);

    int nCameraMode = 0;
    if ( m_apCameraModeCheck[1]->m_bChecked )
        nCameraMode = 1;
    else if ( m_apCameraModeCheck[2]->m_bChecked )
        nCameraMode = 2;
    if ( g_pCGInterface->GetCameraMode() != nCameraMode )
        g_pCGInterface->SetCameraMode(nCameraMode);

    g_pCGInterface->SaveCommonWndPositions();
    g_pCGInterface->ArrangeWindows();
}

// 0x5FC340
void CNIFOption::ResetGraphicsOptions()
{
    m_pBrightnessCombo->SetSelection(kDefaultBrightness);
    m_pResolutionCombo->SetSelection(m_nDefaultModeIndex);
    m_aVideoOption[0].bySelection = SDisplayConfig::PRESET_MIDDLE;

    // The middle preset's levels (a scratch configuration; its other bytes are not used).
    SDisplayConfig defaults;
    memset(&defaults, 0, sizeof(defaults));
    defaults.byPreset = SDisplayConfig::PRESET_MIDDLE;
    defaults.byOption21 = 2;
    defaults.nScreenWidth = 1024;
    defaults.nScreenHeight = 768;
    defaults.ApplyPreset(SDisplayConfig::PRESET_MIDDLE);
    defaults.custom = defaults.current;
    LoadQualityLevels(defaults.current);

    m_pFullscreenCheck->SetChecked(1);
    m_pWindowedCheck->SetChecked(0);
    g_Game.m_gameOptions.bWindowed = 0;
    RefreshGraphicsRows();
    m_apCameraModeCheck[0]->SetChecked(1);
    m_apCameraModeCheck[1]->SetChecked(0);
    m_apCameraModeCheck[2]->SetChecked(0);
    g_pCGInterface->CycleCameraMode(0);
}

// 0x5FD5F0
void CNIFOption::SelectDisplayMode(BYTE byConfig)
{
    SDisplayConfig& config = GetCurrentConfig();
    if ( m_vecVideoSlots[0]->m_pCombo->GetSelection() == SDisplayConfig::PRESET_CUSTOM )
        StoreQualityLevels(&config.custom);

    // Both configurations take the chosen resolution and brightness.
    DWORD_PTR dwModeData = 0;
    if ( !m_listCtrl.GetItemData(m_pResolutionCombo->GetSelection(), &dwModeData) )
        BSAssertDialog(0x3DF, kOptionSourceFile, "NULL");
    D3DDISPLAYMODE* pMode = reinterpret_cast<D3DDISPLAYMODE*>(dwModeData);
    // Not in the original (fix): 0x5FD5F0 writes through the mode data even when its lookup failed
    // (a NULL pointer); the selection is left unchanged then.
    if ( !pMode )
        return;
    pMode->RefreshRate = 0;
    for ( int i = 0; i < SDisplaySettings::CONFIG_COUNT; ++i )
    {
        m_displaySettings.aConfig[i].nScreenWidth = pMode->Width;
        m_displaySettings.aConfig[i].nScreenHeight = pMode->Height;
    }
    StoreQualityLevels(&config.current);
    for ( int i = 0; i < SDisplaySettings::CONFIG_COUNT; ++i )
        m_displaySettings.aConfig[i].byOption21 = (BYTE)m_pBrightnessCombo->GetSelection();
    config.byPreset = m_aVideoOption[0].bySelection;
    g_Game.m_abSilkCfgOption[CGame::SILKCFG_QUALITY_PRESET] = config.byPreset;

    // The page shows the new configuration.
    m_displaySettings.nSelected = byConfig;
    const SDisplayConfig& newConfig = GetCurrentConfig();
    m_aVideoOption[0].bySelection = newConfig.byPreset;
    LoadQualityLevels(newConfig.current);
    RefreshGraphicsRows();
    m_pBrightnessCombo->SetSelection(newConfig.byOption21);
    SelectConfigResolution();
}

// 0x5FB620
void CNIFOption::SelectGraphicsPreset(BYTE byPreset)
{
    SDisplayConfig& config = GetCurrentConfig();
    if ( config.byPreset == SDisplayConfig::PRESET_CUSTOM )
        StoreQualityLevels(&config.custom);
    config.ApplyPreset(byPreset);
    LoadQualityLevels(config.current);
    RefreshGraphicsRows();
}

// 0x5FB820
void CNIFOption::UpdateCustomGraphicsPreset()
{
    SDisplayConfig& config = GetCurrentConfig();
    bool bChanged = false;
    // Not in the original (fix): 0x5FB820 compares entries 1..13 only, so a change of the visible
    // option 15 never switches the preset to custom; 15 is compared too (14 is not a row).
    for ( int i = 1; i <= 15; ++i )
    {
        if ( i == 14 )
            continue;
        if ( config.current.abEntry[i] != m_aVideoOption[i].bySelection )
        {
            bChanged = true;
            config.custom.abEntry[i] = m_aVideoOption[i].bySelection;
        }
    }
    if ( bChanged )
        m_aVideoOption[0].bySelection = SDisplayConfig::PRESET_CUSTOM;
    // The preset row shows the preset again.
    for ( size_t nRow = 0; nRow < m_vecVideoSlots.size(); ++nRow )
    {
        CNIFVideoOptionSlot* pSlot = m_vecVideoSlots[nRow];
        if ( pSlot->m_pEntry && pSlot->m_pEntry->byIndex == 0 )
            pSlot->RefreshSelection();
    }
}

// --- sound page ---

// 0x5F7680
void CNIFOption::InitializeAudioOptions()
{
    static const int kChannelPanel[SAudioOptions::CHANNEL_COUNT] =
    {
        CONTROL_MUSIC_PANEL, CONTROL_EFFECT_PANEL, CONTROL_ENVIRONMENT_PANEL
    };
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
        m_apMuteCheck[i] = FindControl<CNIFCheckBox>(this, CONTROL_SOUND_PAGE, kChannelPanel[i], CONTROL_MUTE);
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
        m_apMuteCheck[i]->SetChecked(0);
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
        m_apVolumeSlider[i] = FindControl<CNIFSliderCtrl>(this, CONTROL_SOUND_PAGE, kChannelPanel[i], CONTROL_VOLUME);
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
    {
        m_apVolumeSlider[i]->SetRange(0, 100, 1, 1);
        m_apVolumeSlider[i]->SetTrackLength(kVolumeTrackLength);
    }
    LoadAudioSettings();
}

// 0x5F66C0
void CNIFOption::LoadAudioSettings()
{
    const SAudioOptions& options = g_Game.m_audioOptions;   // 0x4F9CF0 (inline)
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
        m_apVolumeSlider[i]->SetPos(options.anVolume[i], 1);
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
        m_apMuteCheck[i]->SetChecked(options.abMute[i]);
}

// 0x5F6750
void CNIFOption::ApplyAudioSettings()
{
    SAudioOptions options;
    options.byReserved0F = 0;   // (left uninitialised by the original)
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
    {
        options.abMute[i] = m_apMuteCheck[i]->m_bChecked;
        options.anVolume[i] = m_apVolumeSlider[i]->m_nPos;
    }
    g_Game.ApplyAudioOptions(&options);   // 0x4F9D10 (inline)
}

// 0x5F6660
void CNIFOption::ResetAudioOptions()
{
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
        m_apMuteCheck[i]->SetChecked(0);
    for ( int i = 0; i < SAudioOptions::CHANNEL_COUNT; ++i )
        m_apVolumeSlider[i]->SetPos(kDefaultVolume, 1);
}

// --- hotkey page ---

// 0x5FB9E0
void CNIFOption::InitializeHotkeyOptions()
{
    m_apHotkeyModeCheck[0] = FindControl<CNIFCheckBox>(this, CONTROL_HOTKEY_PAGE, CONTROL_HOTKEY_MODE0);
    m_apHotkeyModeCheck[1] = FindControl<CNIFCheckBox>(this, CONTROL_HOTKEY_PAGE, CONTROL_HOTKEY_MODE1);
    m_pHotkeyScroll = FindControl<CNIFScrollBar>(this, CONTROL_HOTKEY_PAGE, CONTROL_HOTKEY_SCROLL);
    for ( int i = 0; i < HOTKEY_COUNT; ++i )
        m_aHotkey[i].strName = g_TextStringManager.GetText(kHotkeyNameKeys[i])->c_str();
    m_pHotkeyScroll->SetRange(0, GetScrollRange(HOTKEY_COUNT, (int)m_vecKeySlots.size()), 1);
    LoadHotkeySettings();
    for ( size_t nRow = 0; nRow < m_vecKeySlots.size() && nRow < HOTKEY_COUNT; ++nRow )
        m_vecKeySlots[nRow]->SetBindingData(&m_aHotkey[nRow]);
}

// 0x5F68E0
void CNIFOption::LoadHotkeySettings()
{
    m_apHotkeyModeCheck[0]->SetChecked(0);
    m_apHotkeyModeCheck[1]->SetChecked(0);
    m_apHotkeyModeCheck[g_pCGInterface->ReadInterfaceOptionByte() ? 1 : 0]->SetChecked(1);
    memcpy(m_adwHotkey, g_pCGInterface->GetPrimaryKeyBindings(), sizeof(m_adwHotkey));
    for ( int i = 0; i < HOTKEY_COUNT; ++i )
        m_aHotkey[i].dwVirtualKey = m_adwHotkey[i];
}

// 0x5F6970
void CNIFOption::ApplyHotkeySettings()
{
    if ( m_apHotkeyModeCheck[0]->m_bChecked )
        g_pCGInterface->WriteInterfaceOptionByte(0);
    else if ( m_apHotkeyModeCheck[1]->m_bChecked )
        g_pCGInterface->WriteInterfaceOptionByte(1);
    memcpy(g_pCGInterface->GetPrimaryKeyBindings(), m_adwHotkey, sizeof(m_adwHotkey));
}

// 0x5FCDA0
void CNIFOption::ResetHotkeys()
{
    g_pCGInterface->WriteInterfaceOptionByte(0);
    m_apHotkeyModeCheck[0]->SetChecked(1);
    m_apHotkeyModeCheck[1]->SetChecked(0);
    memcpy(m_adwHotkey, g_pCGInterface->GetSecondaryKeyBindings(), sizeof(m_adwHotkey));
    for ( int i = 0; i < HOTKEY_COUNT; ++i )
        m_aHotkey[i].dwVirtualKey = m_adwHotkey[i];
    OnHotkeyScroll(0, 0);
}

// 0x5FC5F0
void CNIFOption::SelectHotkey(CNIFKeyOptionSlot* pSlot)
{
    for ( size_t nRow = 0; nRow < m_vecKeySlots.size(); ++nRow )
    {
        m_vecKeySlots[nRow]->SetSelected(0);
        if ( m_vecKeySlots[nRow] == pSlot )
            m_vecKeySlots[nRow]->SetSelected(1);
    }
    m_pSelectedHotkey = pSlot->m_pEntry;
}

// --- game page ---

// 0x600140
void CNIFOption::InitializeGameOptions()
{
    m_pGameScroll = FindControl<CNIFScrollBar>(this, CONTROL_GAME_PAGE, CONTROL_GAME_SCROLL);
    m_pGameScroll->SetRange(0, 0, 1);
    for ( int i = 0; i < VIEW_OPTION_COUNT; ++i )
    {
        AssignText(m_aViewOption[i].strName, kViewOptionText[i].pszKey);
        m_aViewOption[i].dwOptionId = kViewOptionText[i].dwOptionId;
    }
    for ( int i = 0; i < GAME_OPTION_COUNT; ++i )
    {
        AssignText(m_aGameOption[i].strName, kGameOptionText[i].pszKey);
        m_aGameOption[i].dwOptionId = kGameOptionText[i].dwOptionId;
    }

    // Category 195: the names.
    for ( int i = 0; i <= 4; ++i )
        m_vecViewOptions.push_back(&m_aViewOption[i]);
    // Category 196: camera, intro, cautions.
    m_vecSystemOptions.push_back(&m_aGameOption[GAME_CAMERA_METHOD1]);
    m_vecSystemOptions.push_back(&m_aGameOption[GAME_CAMERA_METHOD2]);
    m_vecSystemOptions.push_back(&m_aGameOption[7]);
    m_vecSystemOptions.push_back(&m_aGameOption[GAME_CAUTION_HP]);
    m_vecSystemOptions.push_back(&m_aGameOption[GAME_CAUTION_MP]);
    m_vecSystemOptions.push_back(&m_aGameOption[GAME_CAUTION_SOUND]);
    // Category 103: marks, quick-state bars, messages.
    m_vecGameOptions.push_back(&m_aViewOption[VIEW_BEGINNER_MARK]);
    m_vecGameOptions.push_back(&m_aViewOption[8]);
    m_vecGameOptions.push_back(&m_aViewOption[9]);
    m_vecGameOptions.push_back(&m_aViewOption[10]);
    m_vecGameOptions.push_back(&m_aGameOption[4]);
    m_vecGameOptions.push_back(&m_aViewOption[7]);
    m_vecGameOptions.push_back(&m_aGameOption[8]);
    m_vecGameOptions.push_back(&m_aGameOption[5]);
    m_vecGameOptions.push_back(&m_aViewOption[6]);
    m_vecGameOptions.push_back(&m_aGameOption[12]);
    m_vecGameOptions.push_back(&m_aGameOption[13]);
    // Category 194: guide and requests.
    for ( int i = 0; i <= 3; ++i )
        m_vecCommunityOptions.push_back(&m_aGameOption[i]);

    LoadGameSettings();
    FindControl<CNIFTabButton>(this, CONTROL_GAME_PAGE, CONTROL_CATEGORY_GAME)->SetActive(1);
    RefreshGameOptionRows(&m_vecGameOptions);
    *m_pShownOptions = m_vecGameOptions;
}

// 0x5FDDD0
void CNIFOption::LoadGameSettings()
{
    const SGameOptions& options = g_Game.m_gameOptions;   // 0x4F9D00 (inline)
    m_aViewOption[0].bChecked = options.bShowOwnName;
    m_aViewOption[1].bChecked = options.bShowPlayerNames;
    m_aViewOption[2].bChecked = options.bShowMonsterNames;
    m_aViewOption[3].bChecked = options.bShowNpcNames;
    m_aViewOption[4].bChecked = options.bShowGuildNames;
    m_aViewOption[VIEW_BEGINNER_MARK].bChecked = g_pLocalPlayer && g_pLocalPlayer->HasNameFlag();
    m_aViewOption[VIEW_BEGINNER_MARK].bEnabled = SGameOptions::CanEnableBeginnerMark();
    m_aViewOption[6].bChecked = options.bShowSiegeIcons;
    m_aViewOption[7].bChecked = options.bShowOwnBars;
    m_aViewOption[8].bChecked = options.bShowCosBars;
    m_aViewOption[9].bChecked = options.bShowPartyBars;
    m_aViewOption[10].bChecked = options.bShowTargetBars;
    m_aGameOption[8].bChecked = options.bHidePickPets;
    m_aGameOption[9].bChecked = options.byOption12;
    m_aGameOption[10].bChecked = options.byOption13;
    m_aGameOption[11].bChecked = options.byOption14;
    m_aGameOption[12].bChecked = options.byOption19;
    m_aGameOption[13].bChecked = options.byOption1A;
    m_aGameOption[14].bChecked = options.byOption1B;
    m_aGameOption[15].bChecked = options.byOption1C;
    m_aGameOption[0].bChecked = options.abOption00[0];
    m_aGameOption[1].bChecked = options.abOption00[1];
    m_aGameOption[2].bChecked = options.abOption00[2];
    m_aGameOption[3].bChecked = options.abOption00[4];
    m_aGameOption[4].bChecked = options.abOption00[7];
    m_aGameOption[5].bChecked = options.abOption00[8];
    m_aGameOption[6].bChecked = options.bWindowed;
    m_aGameOption[7].bChecked = options.byOption0A;
    OnGameOptionChanged(0);
}

// 0x5F6A30
void CNIFOption::ApplyGameSettings()
{
    SGameOptions& options = g_Game.m_gameOptions;   // 0x4F9D00 (inline)
    options.bShowOwnName = m_aViewOption[0].bChecked;
    options.bShowPlayerNames = m_aViewOption[1].bChecked;
    options.bShowMonsterNames = m_aViewOption[2].bChecked;
    options.bShowNpcNames = m_aViewOption[3].bChecked;
    options.bShowGuildNames = m_aViewOption[4].bChecked;
    options.abOption00[0] = m_aGameOption[0].bChecked;
    options.abOption00[1] = m_aGameOption[1].bChecked;
    options.abOption00[2] = m_aGameOption[2].bChecked;
    options.abOption00[4] = m_aGameOption[3].bChecked;
    options.abOption00[7] = m_aGameOption[4].bChecked;
    options.abOption00[8] = m_aGameOption[5].bChecked;
    options.SetBeginnerMark(m_aViewOption[VIEW_BEGINNER_MARK].bChecked);
    options.bShowSiegeIcons = m_aViewOption[6].bChecked;
    options.bHidePickPets = m_aGameOption[8].bChecked;
    options.byOption12 = m_aGameOption[9].bChecked;
    options.byOption13 = m_aGameOption[10].bChecked;
    options.byOption14 = m_aGameOption[11].bChecked;
    options.bShowOwnBars = m_aViewOption[7].bChecked;
    options.bShowCosBars = m_aViewOption[8].bChecked;
    options.bShowPartyBars = m_aViewOption[9].bChecked;
    options.bShowTargetBars = m_aViewOption[10].bChecked;
    options.byOption19 = m_aGameOption[12].bChecked;
    options.byOption1A = m_aGameOption[13].bChecked;
    options.byOption1B = m_aGameOption[14].bChecked;
    options.byOption1C = m_aGameOption[15].bChecked;
    // (The window-mode switch m_aGameOption[6] is not written back.)
    if ( g_pCGInterface->GetQuickPartyWnd() )
        g_pCGInterface->GetQuickPartyWnd()->RefreshQuickPartySlots();
    options.byOption0A = m_aGameOption[7].bChecked;
}

// 0x5FCE10
void CNIFOption::ResetGameOptions()
{
    for ( int i = 0; i <= 4; ++i )
        m_aViewOption[i].bChecked = 1;
    const BYTE bBeginner = SGameOptions::CanEnableBeginnerMark();
    m_aViewOption[VIEW_BEGINNER_MARK].bChecked = bBeginner;
    m_aViewOption[VIEW_BEGINNER_MARK].bEnabled = bBeginner;
    m_aGameOption[6].bChecked = 0;
    m_aGameOption[8].bChecked = 0;
    m_aGameOption[13].bChecked = 0;
    m_aGameOption[GAME_CAMERA_METHOD2].bChecked = 0;
    m_aViewOption[6].bChecked = 1;
    m_aViewOption[6].bEnabled = 1;
    for ( int i = 0; i <= 5; ++i )
        m_aGameOption[i].bChecked = 1;
    m_aGameOption[7].bChecked = 1;
    m_aGameOption[8].bEnabled = 1;
    for ( int i = GAME_CAUTION_HP; i <= GAME_CAUTION_SOUND; ++i )
    {
        m_aGameOption[i].bChecked = 1;
        m_aGameOption[i].bEnabled = 1;
    }
    for ( int i = 7; i <= 10; ++i )
    {
        m_aViewOption[i].bChecked = 1;
        m_aViewOption[i].bEnabled = 1;
    }
    m_aGameOption[12].bChecked = 1;
    m_aGameOption[12].bEnabled = 1;
    m_aGameOption[13].bEnabled = 1;
    m_aGameOption[GAME_CAMERA_METHOD1].bChecked = 1;
    m_aGameOption[GAME_CAMERA_METHOD1].bEnabled = 1;
    m_aGameOption[GAME_CAMERA_METHOD2].bEnabled = 1;
    RefreshGameOptionRows(m_pShownOptions);
}

// 0x5FCF40
void CNIFOption::OnGameOptionChanged(DWORD dwOptionId)
{
    m_aGameOption[GAME_CAUTION_SOUND].bEnabled =
        (m_aGameOption[GAME_CAUTION_HP].bChecked || m_aGameOption[GAME_CAUTION_MP].bChecked) ? 1 : 0;
    if ( dwOptionId == GAME_CAMERA_METHOD1 )
    {
        m_aGameOption[GAME_CAMERA_METHOD1].bChecked = 1;
        m_aGameOption[GAME_CAMERA_METHOD2].bChecked = 0;
    }
    else if ( dwOptionId == GAME_CAMERA_METHOD2 )
    {
        m_aGameOption[GAME_CAMERA_METHOD2].bChecked = 1;
        m_aGameOption[GAME_CAMERA_METHOD1].bChecked = 0;
    }
    RefreshGameOptionRows(m_pShownOptions);
}

// 0x5FC690
void CNIFOption::RefreshGameOptionRows(LVector<SGameOptionEntry*>::Type* pEntries)
{
    for ( size_t nRow = 0; nRow < m_vecGameSlots.size(); ++nRow )
        m_vecGameSlots[nRow]->SetOption(nRow < pEntries->size() ? (*pEntries)[nRow] : NULL);
}

// 0x5F7CE0
void CNIFOption::SaveOptions()
{
    char szOptionPath[512];
    StringCchPrintfA(szOptionPath, sizeof(szOptionPath), "%s\\Setting\\%s", g_pMainFrame->m_szProgramDir,
                     "SROptionSet.dat");
    SaveClientOptions(szOptionPath, &g_Game.m_displaySettings, &g_Game.m_audioOptions, &g_Game.m_gameOptions,
                      g_pCGInterface->GetPrimaryKeyBindings(), g_pCGInterface->ReadInterfaceOptionByte());

    // The SilkCfg values the launcher reads from the registry.
    const SAudioOptions& audio = g_Game.m_audioOptions;
    g_Game.m_abSilkCfgOption[CGame::SILKCFG_SOUND_ON] =
        (audio.abMute[SAudioOptions::CHANNEL_MUSIC] && audio.abMute[SAudioOptions::CHANNEL_EFFECT]) ? 0 : 1;
    const SDisplayConfig* pConfig = GetCurrentDisplayConfig();
    g_Game.m_nRequestedWidth = pConfig->nScreenWidth;
    g_Game.m_nRequestedHeight = pConfig->nScreenHeight;
    g_Game.m_abSilkCfgOption[CGame::SILKCFG_OPTION21] = pConfig->byOption21;
    g_Game.m_abSilkCfgOption[CGame::SILKCFG_QUALITY_PRESET] = pConfig->byPreset;
    g_Game.m_abSilkCfgOption[CGame::SILKCFG_APPLY_TO_OPTIONS] = 0;

    SSilkCfgRecord record;
    record.dw530 = g_Game.m_dw530;
    record.nRequestedWidth = g_Game.m_nRequestedWidth;
    record.nRequestedHeight = g_Game.m_nRequestedHeight;
    memcpy(record.abOption, g_Game.m_abSilkCfgOption, sizeof(record.abOption));
    // Not in the original (fix): 0x5F7CE0 writes and closes the registry key even when RegCreateKeyExA fails.
    HKEY hKey = NULL;
    DWORD dwDisposition = 0;
    if ( RegCreateKeyExA(HKEY_LOCAL_MACHINE, g_Game.m_settings.strRegistryKey.c_str(), 0, const_cast<char*>(""), 0, KEY_ALL_ACCESS, NULL,
                         &hKey, &dwDisposition) == ERROR_SUCCESS && hKey )
    {
        RegSetValueExA(hKey, "Option", 0, REG_BINARY, reinterpret_cast<const BYTE*>(&record), sizeof(record));
        RegCloseKey(hKey);
    }
}

// 0x5F6BE0
void CNIFOption::OnGameScrollChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
}
