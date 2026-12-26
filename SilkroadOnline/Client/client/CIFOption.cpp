#include "CIFOption.h"
#include "CIFOption_Audio.h"
#include "CIFOption_Camera.h"
#include "CIFOption_Input.h"
#include "CIFOption_Video.h"
#include "CIFOption_Game.h"
#include "CIFVideoOptionSlot.h"
#include "CIFComboBox.h"
#include "CIFSelectableArea.h"
#include "CIFSystemWnd.h"                       // ToggleOptionWnd
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // g_Game, GetCurrentDisplayConfig
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "ClientOptions.h"                      // SaveClientOptions
#include "SSilkCfgRecord.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdlib.h>                             // free
#include <strsafe.h>                            // StringCchPrintfA (last: it deprecates the unsafe CRT names)

// --- runtime-class record ---
// 0x00EEB038 (registered at 0xD6DD10): "CIFOption", sizeof 0x7C4, base CIFMainFrame.
SGWndRuntimeClass g_CIFOptionRuntimeClass("CIFOption",
                                          CIFOption::CreateObject,
                                          CIFOption::DestroyObject,
                                          &g_CIFMainFrameRuntimeClass,
                                          sizeof(CIFOption), 0);

// 0xDAB65C: the CIFOption message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFOption, CIFMainFrame)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFOption::OnKeyDown)   // 0x6EE450
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFOption::OnTabClick)                     // 0x6EE490
    MSGMAP_ENTRY(0x1, 0x0, 50, 50, MSGSIG_V, CIFOption::OnButton50Clicked)                // 0x6EEAA0
    MSGMAP_ENTRY(0x1, 0x0, 51, 51, MSGSIG_V, CIFOption::OnApply)                          // 0x6EEE40
    MSGMAP_ENTRY(0x1, 0x0, 52, 52, MSGSIG_V, CIFOption::OnCloseButton)                    // 0x6EEB30
    MSGMAP_ENTRY(0x1, 0x0, 53, 53, MSGSIG_V, CIFOption::OnVideoPresetChanged)             // 0x6EEB50
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFOption::OnCancel)                           // 0x6EE470
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifoption.txt";
    const char* const s_szTabOff = "interface\\ifcommon\\com_tab_off.ddj";
    const char* const s_szTabOn  = "interface\\ifcommon\\com_tab_on.ddj";

    // The tab captions, in tab order.
    const wchar_t* const s_apszTabCaptions[CIFOption::TAB_COUNT] =
    {
        L"UIIT_CTL_MENU_VIDEOSET", L"UIIT_CTL_MENU_AUDIOSET", L"UIIT_CTL_MENU_CAMERASET",
        L"UIIT_CTL_MENU_INPUTSET", L"UIIT_CTL_MENU_GAMESET",
    };

    // OnTabClick's layout of each page (offsets from the window's x / y).
    struct STabLayout
    {
        int  nWindowHeight;     // the window is 386 wide
        int  nPanelY;           // the page frame (control 5) at x 27, 332 wide
        int  nPanelHeight;
        BYTE bShowVideoExtra;   // control 53
        int  anButtonX[3];      // OK, Cancel, Apply
        int  nButtonY;
    };
    const STabLayout s_aTabLayouts[CIFOption::TAB_COUNT] =
    {
        { 413, 130, 230, 1, { 29, 113, 197 }, 379 },
        { 319, 100, 165, 0, { 52, 155, 258 }, 285 },
        { 312,  78, 180, 0, { 52, 155, 258 }, 278 },
        { 413, 103, 256, 0, { 52, 155, 258 }, 379 },
        { 415,  78, 281, 0, { 52, 155, 258 }, 380 },
    };
    const int WINDOW_WIDTH = 386;
    const int PANEL_X      = 27;
    const int PANEL_WIDTH  = 332;
}

// 0x6EE2B0
CIFOption::CIFOption()   // : CIFMainFrame() (0x816F20)
    : m_ppTabs(NULL)
{
    // m_nSelectedTab is set by OnCreate.
}

// 0x6EE2F0 (scalar deleting 0x6EEC00, CTextBoard thunk 0x6EEB70)
CIFOption::~CIFOption()
{
    if ( m_ppTabs )
    {
        free(m_ppTabs);   // allocated with operator new (malloc in this CRT)
        m_ppTabs = NULL;
    }
    // ~CIFMainFrame (0x816F60) - implicit.
}

// 0x6EEB90
CIFOption* CIFOption::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOption));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOption();
}

// 0x6EE250
void CIFOption::DestroyObject(CIFOption* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOption();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6EE2E0)
void* CIFOption::GetClassMetadataAddress()
{
    return &g_CIFOptionRuntimeClass;
}

// slot 1 (0x6EEB80): the dword at record+0x0C (0xEEB044).
INT_PTR CIFOption::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOptionRuntimeClass.pParent;
}

// slot 3 (0x6EE270)
void* CIFOption::GetSharedDispatchMetadata()
{
    return &g_CIFOptionMessageMap;
}

// slot 4 (0x6EE280)
int CIFOption::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int nTab = 0; nTab < TAB_COUNT; ++nTab )
    {
        if ( nId == CONTROL_TAB_FIRST + nTab )
            return CONTROL_TAB_FIRST;
    }
    return -1;
}

// slot 23 (0x6EE330)
int CIFOption::SetVisible(unsigned char bVisible)
{
    const int nResult = CIFWnd::SetVisible(bVisible);
    if ( !bVisible )
        return nResult;
    RequestTailReorder();
    static_cast<CIFOption_Video*>(m_resource.FindValueByKey(CONTROL_PAGE_VIDEO, true))->LoadSettings();
    static_cast<CIFOption_Audio*>(m_resource.FindValueByKey(CONTROL_PAGE_AUDIO, true))->LoadSettings();
    static_cast<CIFOption_Camera*>(m_resource.FindValueByKey(CONTROL_PAGE_CAMERA, true))->LoadSettings();
    static_cast<CIFOption_Input*>(m_resource.FindValueByKey(CONTROL_PAGE_INPUT, true))->LoadSettings();
    static_cast<CIFOption_Game*>(m_resource.FindValueByKey(CONTROL_PAGE_GAME, true))->LoadSettings();
    return nResult;
}

// slot 43 (0x6EE3B0)
char CIFOption::CloseWindow()
{
    CIFSystemWnd* pSystemWnd = static_cast<CIFSystemWnd*>(g_pCGInterface->FindWindow98());
    if ( pSystemWnd )
        pSystemWnd->ToggleOptionWnd(0);
    return 1;
}

// 0x6EE3D0
void CIFOption::CancelChanges()
{
    // The video and camera pages have nothing to put back (nullsubs 0x6F2CD0 / 0x6EFB00).
    static_cast<CIFOption_Audio*>(m_resource.FindValueByKey(CONTROL_PAGE_AUDIO, true))->RestoreSettings();
    static_cast<CIFOption_Input*>(m_resource.FindValueByKey(CONTROL_PAGE_INPUT, true))->LoadSettings();   // via 0x6F1FE0
    static_cast<CIFOption_Game*>(m_resource.FindValueByKey(CONTROL_PAGE_GAME, true))->LoadSettings();     // via 0x6F04D0
    SetVisible(0);
}

// 0x6EE450
int CIFOption::OnKeyDown(UINT nChar, UINT /*nRepeat*/, UINT /*nFlags*/)
{
    if ( nChar != VK_ESCAPE )
        return 0;
    CloseWindow();
    return 1;
}

// 0x6EE470
void CIFOption::OnCancel()
{
    CancelChanges();
    CloseWindow();
}

// 0x6EE490
void CIFOption::OnTabClick()
{
    const int nSenderId = CGWnd::GetMessageSenderId();
    int nTab = 0;
    while ( nSenderId != (int)m_ppTabs[nTab]->GetWindowId() )
    {
        if ( ++nTab >= TAB_COUNT )
            return;
    }
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_ppTabs[i]->SetSelected(i == nTab ? 1 : 0);
    for ( int nPage = CONTROL_PAGE_VIDEO; nPage <= CONTROL_PAGE_GAME; ++nPage )
        m_resource.FindValueByKey(nPage, true)->SetVisible(0);

    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    m_nSelectedTab = nTab;

    const STabLayout& layout = s_aTabLayouts[nTab];
    SetExtentAlias(WINDOW_WIDTH, layout.nWindowHeight);
    m_resource.FindValueByKey(CONTROL_PAGE_VIDEO + nTab, true)->SetVisible(1);
    m_resource.FindValueByKey(CONTROL_PANEL, true)->MoveTo(rc.left + PANEL_X, rc.top + layout.nPanelY);
    m_resource.FindValueByKey(CONTROL_PANEL, true)->SetExtentAlias(PANEL_WIDTH, layout.nPanelHeight);
    m_resource.FindValueByKey(CONTROL_VIDEO_EXTRA, true)->SetVisible(layout.bShowVideoExtra);
    m_resource.FindValueByKey(CONTROL_BUTTON_OK, true)
        ->MoveTo(rc.left + layout.anButtonX[0], rc.top + layout.nButtonY);
    m_resource.FindValueByKey(CONTROL_BUTTON_CANCEL, true)
        ->MoveTo(rc.left + layout.anButtonX[1], rc.top + layout.nButtonY);
    m_resource.FindValueByKey(CONTROL_BUTTON_APPLY, true)
        ->MoveTo(rc.left + layout.anButtonX[2], rc.top + layout.nButtonY);
}

// 0x6EEB30
void CIFOption::OnCloseButton()
{
    CancelChanges();
    CloseWindow();
}

// 0x6EEB50
void CIFOption::OnVideoPresetChanged()
{
    CIFOption_Video* pVideo = static_cast<CIFOption_Video*>(m_resource.FindValueByKey(CONTROL_PAGE_VIDEO, true));
    // Row 0 is the preset; a custom preset takes the other rows' choices (row 14 has no slot).
    if ( pVideo->m_apOptionSlot[0]->m_pCombo->GetSelection() == SDisplayConfig::PRESET_CUSTOM )
    {
        for ( int i = 0; i < CIFOption_Video::OPTION_ROW_COUNT; ++i )
        {
            if ( i == 14 || i == 0 )
                continue;
            pVideo->m_settings.GetSelectedConfig().custom.abEntry[i] =
                (BYTE)pVideo->m_apOptionSlot[i]->m_pCombo->GetSelection();
        }
    }
    pVideo->ApplySettings();
    pVideo->LoadSettings();
}

// 0x6EEC20
void CIFOption::SaveOptions()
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
    HKEY hKey;
    DWORD dwDisposition;
    RegCreateKeyExA(HKEY_LOCAL_MACHINE, g_Game.m_settings.strRegistryKey.c_str(), 0, const_cast<char*>(""), 0, KEY_ALL_ACCESS, NULL,
                    &hKey, &dwDisposition);
    RegSetValueExA(hKey, "Option", 0, REG_BINARY, reinterpret_cast<const BYTE*>(&record), sizeof(record));
    RegCloseKey(hKey);
}

// 0x6EEDC0
void CIFOption::ApplyChanges()
{
    static_cast<CIFOption_Video*>(m_resource.FindValueByKey(CONTROL_PAGE_VIDEO, true))->ApplySettings();
    static_cast<CIFOption_Audio*>(m_resource.FindValueByKey(CONTROL_PAGE_AUDIO, true))->ApplySettings();
    static_cast<CIFOption_Camera*>(m_resource.FindValueByKey(CONTROL_PAGE_CAMERA, true))->ApplySettings();
    static_cast<CIFOption_Input*>(m_resource.FindValueByKey(CONTROL_PAGE_INPUT, true))->ApplySettings();
    static_cast<CIFOption_Game*>(m_resource.FindValueByKey(CONTROL_PAGE_GAME, true))->ApplySettings();
    SaveOptions();
    SetVisible(0);
}

// 0x6EEE40
void CIFOption::OnApply()
{
    ApplyChanges();
    CloseWindow();
}

// slot 10 (0x6EEE60)
char CIFOption::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.FindValueByKey(CONTROL_PAGE_VIDEO, true)->SetVisible(1);
    for ( int nPage = CONTROL_PAGE_AUDIO; nPage <= CONTROL_PAGE_GAME; ++nPage )
        m_resource.FindValueByKey(nPage, true)->SetVisible(0);

    m_ppTabs = static_cast<CIFSelectableArea**>(::operator new(sizeof(CIFSelectableArea*) * TAB_COUNT));
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        const RECT rc      = { 62 * i + 40, 40, 60, 24 };
        const RECT margins = { 0, 9, 0, 6 };
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rc, CONTROL_TAB_FIRST + i, 0));
        m_ppTabs[i] = pTab;
        pTab->SetClientMargins(&margins);
        pTab->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pTab->SetFontOption(0);
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(""));
        pTab->SetSelected(i == 0 ? 1 : 0);
    }
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_ppTabs[i]->SetText(g_TextStringManager.GetText(s_apszTabCaptions[i])->c_str());
    m_nSelectedTab = 0;
    return 1;
}

// 0x6EEAA0
void CIFOption::OnButton50Clicked()
{
    switch ( m_nSelectedTab )
    {
    case 0: static_cast<CIFOption_Video*>(m_resource.FindValueByKey(CONTROL_PAGE_VIDEO, true))->ResetDefaults();   break;
    case 1: static_cast<CIFOption_Audio*>(m_resource.FindValueByKey(CONTROL_PAGE_AUDIO, true))->ResetDefaults();   break;
    case 2: static_cast<CIFOption_Camera*>(m_resource.FindValueByKey(CONTROL_PAGE_CAMERA, true))->ResetDefaults(); break;
    case 3: static_cast<CIFOption_Input*>(m_resource.FindValueByKey(CONTROL_PAGE_INPUT, true))->ResetDefaults();   break;
    case 4: static_cast<CIFOption_Game*>(m_resource.FindValueByKey(CONTROL_PAGE_GAME, true))->ResetDefaults();     break;   // via the jump 0x6F1680
    }
}
