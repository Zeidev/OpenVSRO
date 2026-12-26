#include "CIFOption_Video.h"
#include "ClientResolution.h"                   // ApplyClientResolution (0x835510)
#include "CIFOption.h"                          // g_CIFOptionRuntimeClass (the parent window)
#include "CIFVideoOptionSlot.h"
#include "CIFComboBox.h"
#include "CIFScrollManager.h"
#include "CIFVerticalScroll.h"
#include "CGame.h"                              // g_Game: the display settings, GetCurrentDisplayConfig
#include "CGFXVideo3d.h"                        // g_pCamera: the adapters' display modes
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "D3DAdapterInfo.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _countof
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB0F8 (registered at 0xD6E220): "CIFOption_Video", sizeof 0xC40, base CIFFrame.
SGWndRuntimeClass g_CIFOption_VideoRuntimeClass("CIFOption_Video", CIFOption_Video::CreateObject,
                                                CIFOption_Video::DestroyObject, &g_CIFFrameRuntimeClass,
                                                sizeof(CIFOption_Video), 0);

// 0xDAC064: the CIFOption_Video message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFOption_Video, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFOption_Video::OnKeyUp)   // 0x6F2CE0
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFOption_Video::OnBrightnessClicked)            // 0x6F2D30
    MSGMAP_ENTRY(0x1, 0x0, 25, 25, MSGSIG_V, CIFOption_Video::OnProfileTab0)                  // 0x6F4850
    MSGMAP_ENTRY(0x1, 0x0, 26, 26, MSGSIG_V, CIFOption_Video::OnProfileTab1)                  // 0x6F4860
END_MSGMAP()


// --- unported callees ---

namespace
{
    const char* const s_szLayout          = "resinfo\\ifoption_video.txt";
    const char* const s_szSectionCreate   = "Create";
    const char* const s_szSourceFile      = "D:\\vss-od\\Silkroad\\Client\\client\\IFOption_Video.cpp";
    const int         ASSERT_LINE_MODE    = 1027;
    const char* const s_szRowFrame        = "interface\\option\\opt_video_control_02.ddj";
    const char* const s_szTabPressed      = "interface\\option\\opt_video_tab_back_press.ddj";
    const char* const s_szTab             = "interface\\option\\opt_video_tab_back.ddj";

    const DWORD kDropDownColor      = 0xB4000000;   // the combos' drop-down background
    const int   kDefaultBrightness  = 2;            // UIIT_STT_NORMAL
    const int   COMBO_TEXT_LAYOUT   = 1;
    const int   KEY_ESCAPE          = 27;
    const int   MODE_WIDTH_MIN      = 800;
    const int   MODE_HEIGHT_MIN     = 600;
    const UINT  DEFAULT_MODE_WIDTH  = 1280;
    const UINT  DEFAULT_MODE_HEIGHT = 1024;
    const int   SCROLL_MARGIN       = 7;
    const int   SCROLL_ROW_HEIGHT   = 30;
    const int   SCROLL_VISIBLE_ROWS = 6;
    const int   SCROLL_INSERT_APPEND = 1;
    const int   SCROLLBAR_OFFSET_X  = 3;
    const RECT  kRowRect            = { 0, 0, 308, 28 };

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The row labels (rows 1..15; row 14 is never made).
    struct SRowSetup
    {
        int             nRow;
        const wchar_t*  pszLabel;
    };
    const SRowSetup s_aRowLabels[] =
    {
        { 1,  L"UIIT_STT_SHADOW_DETAIL" },       { 4,  L"UIIT_STT_WATER_REFLECTION" },
        { 5,  L"UIIT_STT_WATER_DETAIL" },        { 6,  L"UIIT_STT_METAL_DETAIL" },
        { 7,  L"UIIT_STT_LIGHT_EFFECT" },        { 2,  L"UIIT_STT_SCENERY_SIGHT_RANGE" },
        { 3,  L"UIIT_STT_CHAR_SIGHT_RANGE" },    { 8,  L"UIIT_STT_FILTERING" },
        { 10, L"UIIT_STT_LENS_FLAIR" },          { 9,  L"UIIT_STT_TEXTER_DETAIL" },
        { 11, L"UIIT_STT_BLOOM_EFFECT" },        { 12, L"UIIT_STT_DYNAMIC_ANIMATION" },
        { 13, L"UIIT_STT_EFFECT_QUALITY" },      { 15, L"UIIT_STT_OPTIMIZE_A_E_EXPRESSION" },
    };

    // The choices of the rows, in the order the original appends them (NULL ends a row; a text key
    // unless it is one of the plain digits).
    struct SRowChoices
    {
        int             nRow;
        const wchar_t*  apszChoice[6];
    };
    const wchar_t s_szOff[]    = L"UIIT_STT_OFF";
    const wchar_t s_szOn[]     = L"UIIT_STT_ON";
    const wchar_t s_szLow[]    = L"UIIT_STT_LOW";
    const wchar_t s_szMiddle[] = L"UIIT_STT_MIDDLE";
    const wchar_t s_szHigh[]   = L"UIIT_STT_HIGH";
    const SRowChoices s_aRowChoices[] =
    {
        { 0,  { s_szLow, s_szMiddle, s_szHigh, L"UIIT_STT_GRAPHIC_QUALITY_CONTROL_WAR",
                L"UIIT_STT_GRAPHIC_QUALITY_CONTROL_USER", NULL } },
        { 1,  { L"UIIT_STT_NONE", L"UIIT_STT_CIRCLE", L"UIIT_STT_DETAIL", NULL } },
        { 4,  { s_szOff, s_szOn, NULL } },
        { 5,  { s_szLow, s_szMiddle, s_szHigh, NULL } },
        { 6,  { s_szOff, s_szOn, NULL } },
        { 7,  { s_szOff, s_szOn, NULL } },
        { 2,  { NULL } },   // the digits 1..5
        { 3,  { NULL } },   // the digits 1..5
        { 8,  { s_szOff, s_szOn, NULL } },
        { 10, { s_szOff, s_szOn, NULL } },
        { 9,  { s_szLow, s_szMiddle, s_szHigh, NULL } },
        { 11, { s_szOff, s_szOn, NULL } },
        { 12, { s_szOff, s_szOn, NULL } },
        { 13, { L"UIIT_STT_EFFECT_ALL_OFF", L"UIIT_STT_EFFECT_DAMEGE_ON", L"UIIT_STT_EFFECT_ALL_ON", NULL } },
        { 15, { L"UIIT_STT_OPTIMIZE_A_E_CLOTHES", L"UIIT_CTL_WARENETWORK_DETAIL_NORMAL", NULL } },
    };
    const wchar_t* const s_apszDigits[] = { L"1", L"2", L"3", L"4", L"5" };

    // The row nRow is a setting row (not the preset row, not the unused row 14).
    bool IsSettingRow(int nRow)
    {
        return nRow != CIFOption_Video::OPTION_ROW_PRESET && nRow != CIFOption_Video::OPTION_ROW_UNUSED;
    }
}

// 0x6F3090
CIFOption_Video::CIFOption_Video()   // : CIFFrame() (0x8151E0); m_settings (0x5F7620), m_resolutionList (0x639680)
{
    // The control pointers and resolution rows are set by OnCreate.
}

// 0x6F2FB0 (scalar deleting 0x6F3070, CTextBoard thunk 0x6F3050): the resolution list, the mode list;
// then ~CIFFrame (0x815210).
CIFOption_Video::~CIFOption_Video()
{
}

// 0x6F3120
CIFOption_Video* CIFOption_Video::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOption_Video));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOption_Video();
}

// 0x6F2C90
void CIFOption_Video::DestroyObject(CIFOption_Video* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOption_Video();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6F3040)
void* CIFOption_Video::GetClassMetadataAddress()
{
    return &g_CIFOption_VideoRuntimeClass;
}

// slot 1 (0x6F3060): the dword at record+0x0C (0xEEB104).
INT_PTR CIFOption_Video::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOption_VideoRuntimeClass.pParent;
}

// slot 3 (0x6F2CB0)
void* CIFOption_Video::GetSharedDispatchMetadata()
{
    return &g_CIFOption_VideoMessageMap;
}

// slot 11 (0x6F2FA0)
char CIFOption_Video::OnDestroy()
{
    m_listDisplayModes.clear();
    return 1;
}

// slot 23 (0x6F2CC0)
int CIFOption_Video::SetVisible(unsigned char bVisible)
{
    return CIFWnd::SetVisible(bVisible);
}

// slot 10 (0x6F3190)
char CIFOption_Video::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_pResolutionCombo = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_RESOLUTION, true));
    m_pBrightnessCombo = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_BRIGHTNESS, true));

    // Brightness.
    m_pBrightnessCombo->AppendItem(Text(L"UIIT_STT_VERY_DARK"));
    m_pBrightnessCombo->AppendItem(Text(L"UIIT_STT_DARK"));
    m_pBrightnessCombo->AppendItem(Text(L"UIIT_STT_NORMAL"));
    m_pBrightnessCombo->AppendItem(Text(L"UIIT_STT_LIGHT"));
    m_pBrightnessCombo->AppendItem(Text(L"UIIT_STT_VERY_LIGHT"));
    m_pBrightnessCombo->SetMaxVisibleItems(m_pBrightnessCombo->GetItemCount());
    m_pBrightnessCombo->SetLayoutValue1(COMBO_TEXT_LAYOUT);
    m_pBrightnessCombo->SetDropDownColor(kDropDownColor);
    m_pBrightnessCombo->SetSelection(kDefaultBrightness);

    for ( int i = 0; i < PROFILE_COUNT; ++i )
        m_apProfileTab[i] = m_resource.FindValueByKey(CONTROL_PROFILE_TAB + i, true);

    // Resolutions: one row per "W x H" of the adapters' 24 / 32-bit modes of at least 800 x 600.
    m_nDefaultResolution = 0;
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
            if ( pMode->Width < (UINT)MODE_WIDTH_MIN || pMode->Height < (UINT)MODE_HEIGHT_MIN )
                continue;
            wchar_t szText[512];
            swprintf_s(szText, 512, L"%d x %d", pMode->Width, pMode->Height);
            m_listDisplayModes.push_back(pMode);

            bool bListed = false;
            LWString strRow;
            for ( int nRow = 0; m_resolutionList.GetItemText(nRow, &strRow); ++nRow )
            {
                if ( strRow == szText )
                    bListed = true;
            }
            if ( bListed )
                continue;
            ++nModeRows;
            m_pResolutionCombo->AppendItem(szText);
            m_resolutionList.AddItem(-1, LWString(szText), reinterpret_cast<DWORD_PTR>(pMode), 0);
            if ( pMode->Width == DEFAULT_MODE_WIDTH && pMode->Height == DEFAULT_MODE_HEIGHT )
                m_nDefaultResolution = m_resolutionList.GetContentExtent() - 1;
        }
    }
    m_pResolutionCombo->SetMaxVisibleItems(nModeRows);
    m_pResolutionCombo->SetLayoutValue1(COMBO_TEXT_LAYOUT);
    m_pResolutionCombo->SetDropDownColor(kDropDownColor);
    m_pResolutionCombo->SetSelection(nModeRows - 1);

    // The setting rows in the scroll list.
    m_pScroll = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScroll->ConfigureMargins(SCROLL_MARGIN, SCROLL_MARGIN);
    m_pScroll->SetRowHeight(SCROLL_ROW_HEIGHT);
    m_pScroll->SetVisibleItemCount(SCROLL_VISIBLE_ROWS);
    for ( int nRow = 0; nRow < OPTION_ROW_COUNT; ++nRow )
    {
        if ( nRow == OPTION_ROW_UNUSED )
            continue;
        m_apOptionSlot[nRow] = static_cast<CIFVideoOptionSlot*>(CGWnd::CreateWnd(
            this, &g_CIFVideoOptionSlotRuntimeClass, &kRowRect, CONTROL_OPTION_SLOT + nRow, 0));
        m_apOptionSlot[nRow]->SetPrimaryTextureName(LString(s_szRowFrame), 0, 0);
        m_pScroll->InsertItem(m_apOptionSlot[nRow], SCROLL_INSERT_APPEND, 0);
    }
    CIFVerticalScroll* pScrollBar = m_pScroll->GetScrollBar();
    POINT ptBar;
    pScrollBar->GetPosition(&ptBar);
    pScrollBar->MoveTo(ptBar.x + SCROLLBAR_OFFSET_X, ptBar.y);

    // The labels: the preset row first.
    m_apOptionSlot[OPTION_ROW_PRESET]->m_pLabel->SetText(Text(L"UILM_TEXT_GRAPHIC_QUALITY"));
    m_apOptionSlot[OPTION_ROW_PRESET]->SetKind(CIFVideoOptionSlot::KIND_PRESET);
    for ( int i = 0; i < _countof(s_aRowLabels); ++i )
        m_apOptionSlot[s_aRowLabels[i].nRow]->m_pLabel->SetText(Text(s_aRowLabels[i].pszLabel));

    // The choices.
    for ( int i = 0; i < _countof(s_aRowChoices); ++i )
    {
        CIFComboBox* pCombo = m_apOptionSlot[s_aRowChoices[i].nRow]->m_pCombo;
        if ( !s_aRowChoices[i].apszChoice[0] )
        {
            for ( int nDigit = 0; nDigit < _countof(s_apszDigits); ++nDigit )
                pCombo->AppendItem(s_apszDigits[nDigit]);
            continue;
        }
        for ( int nChoice = 0; s_aRowChoices[i].apszChoice[nChoice]; ++nChoice )
            pCombo->AppendItem(Text(s_aRowChoices[i].apszChoice[nChoice]));
    }
    for ( int nRow = 0; nRow < OPTION_ROW_COUNT; ++nRow )
    {
        if ( nRow == OPTION_ROW_UNUSED )
            continue;
        CIFComboBox* pCombo = m_apOptionSlot[nRow]->m_pCombo;
        pCombo->SetMaxVisibleItems(pCombo->GetItemCount());
        pCombo->SetDropDownColor(kDropDownColor);
        pCombo->SetSelection(0);
    }
    m_nAppliedResolution = m_pResolutionCombo->GetSelection();
    return 1;
}

// --- the rows ---

BYTE CIFOption_Video::GetRowSelection(int nRow) const
{
    return (BYTE)m_apOptionSlot[nRow]->m_pCombo->GetSelection();
}

void CIFOption_Video::StoreRows(SDisplayQuality* pQuality) const
{
    for ( int nRow = 0; nRow < OPTION_ROW_COUNT; ++nRow )
    {
        if ( IsSettingRow(nRow) )
            pQuality->abEntry[nRow] = GetRowSelection(nRow);
    }
}

void CIFOption_Video::ShowRows(const SDisplayQuality& quality)
{
    for ( int nRow = 0; nRow < OPTION_ROW_COUNT; ++nRow )
    {
        if ( IsSettingRow(nRow) )
            m_apOptionSlot[nRow]->m_pCombo->SetSelection(quality.abEntry[nRow]);
    }
}

// 0x6F2D40
void CIFOption_Video::SelectQualityPreset(BYTE byPreset)
{
    SDisplayConfig& config = ShownConfig();
    if ( config.byPreset == SDisplayConfig::PRESET_CUSTOM )
        StoreRows(&config.custom);
    config.ApplyPreset(byPreset);
    ShowRows(config.current);
}

// 0x6F2E00
void CIFOption_Video::DetectCustomQuality()
{
    bool bChanged = false;
    for ( int nRow = 0; nRow < OPTION_ROW_COUNT; ++nRow )
    {
        if ( !IsSettingRow(nRow) )
            continue;
        SDisplayConfig& config = ShownConfig();
        if ( config.current.abEntry[nRow] != GetRowSelection(nRow) )
        {
            bChanged = true;
            config.custom.abEntry[nRow] = GetRowSelection(nRow);
        }
    }
    if ( bChanged )
        m_apOptionSlot[OPTION_ROW_PRESET]->m_pCombo->SetSelection(SDisplayConfig::PRESET_CUSTOM);
}

// 0x6F2ED0
void CIFOption_Video::ResetDefaults()
{
    m_pBrightnessCombo->SetSelection(kDefaultBrightness);
    m_pResolutionCombo->SetSelection(m_nDefaultResolution);
    m_apOptionSlot[OPTION_ROW_PRESET]->m_pCombo->SetSelection(SDisplayConfig::PRESET_MIDDLE);

    // A default configuration (1024 x 768, the middle preset); only its quality set is shown.
    SDisplayConfig defaults;
    defaults.byPreset      = SDisplayConfig::PRESET_MIDDLE;
    defaults.byOption21    = 2;
    defaults.nScreenWidth  = 1024;
    defaults.nScreenHeight = 768;
    defaults.ApplyPreset(SDisplayConfig::PRESET_MIDDLE);
    defaults.custom = defaults.current;
    ShowRows(defaults.current);
}

// 0x6F4210
void CIFOption_Video::ApplySettings()
{
    SDisplayConfig& config = ShownConfig();
    config.nScreenWidth  = GetCurrentDisplayConfig()->nScreenWidth;
    config.nScreenHeight = GetCurrentDisplayConfig()->nScreenHeight;

    const int nModeRow = m_pResolutionCombo->GetSelection();
    if ( nModeRow != m_nAppliedResolution && nModeRow >= 0 && nModeRow < (int)m_listDisplayModes.size() )
    {
        // (The original walks m_listDisplayModes to the row first; a row past the list applies nothing.)
        m_nAppliedResolution = nModeRow;
        DWORD_PTR dwModeData = 0;
        m_resolutionList.GetItemData(nModeRow, &dwModeData);
        D3DDISPLAYMODE* pMode = reinterpret_cast<D3DDISPLAYMODE*>(dwModeData);
        pMode->RefreshRate = 0;
        config.nScreenWidth  = pMode->Width;
        config.nScreenHeight = pMode->Height;
        ApplyClientResolution(pMode);
    }

    StoreRows(&config.current);
    config.byOption21 = (BYTE)m_pBrightnessCombo->GetSelection();
    config.byPreset   = GetRowSelection(OPTION_ROW_PRESET);
    g_Game.m_abSilkCfgOption[CGame::SILKCFG_QUALITY_PRESET] = config.byPreset;   // 0x4F9CB0 (inline)
    g_Game.ApplyVideoOptions(&m_settings);   // 0x4F9D30 (inline)
    m_settings = g_Game.m_displaySettings;   // 0x4F9CC0 (inline)
    g_pCGInterface->SaveCommonWndPositions();
    g_pCGInterface->ArrangeWindows();
}

// 0x6F43C0
void CIFOption_Video::SelectVideoProfile(BYTE byProfile)
{
    for ( int i = 0; i < PROFILE_COUNT; ++i )
        m_apProfileTab[i]->SetPrimaryTextureName(LString(i == byProfile ? s_szTabPressed : s_szTab), 0, 0);

    // The rows go into the shown profile first.
    if ( GetRowSelection(OPTION_ROW_PRESET) == SDisplayConfig::PRESET_CUSTOM )
        StoreRows(&ShownConfig().custom);
    DWORD_PTR dwModeData = 0;
    if ( !m_resolutionList.GetItemData(m_pResolutionCombo->GetSelection(), &dwModeData)
         && !BSAssertDialog(ASSERT_LINE_MODE, s_szSourceFile, "NULL") )
        __debugbreak();
    D3DDISPLAYMODE* pMode = reinterpret_cast<D3DDISPLAYMODE*>(dwModeData);
    pMode->RefreshRate = 0;
    for ( int i = 0; i < PROFILE_COUNT; ++i )
    {
        m_settings.aConfig[i].nScreenWidth  = pMode->Width;
        m_settings.aConfig[i].nScreenHeight = pMode->Height;
    }
    StoreRows(&ShownConfig().current);
    for ( int i = 0; i < PROFILE_COUNT; ++i )
        m_settings.aConfig[i].byOption21 = (BYTE)m_pBrightnessCombo->GetSelection();
    ShownConfig().byPreset = GetRowSelection(OPTION_ROW_PRESET);
    g_Game.m_abSilkCfgOption[CGame::SILKCFG_QUALITY_PRESET] = ShownConfig().byPreset;   // 0x4F9CB0 (inline)

    // Then byProfile is shown.
    m_settings.nSelected = byProfile;
    const SDisplayConfig& config = ShownConfig();
    ShowRows(config.current);
    m_pBrightnessCombo->SetSelection(config.byOption21);
    m_apOptionSlot[OPTION_ROW_PRESET]->m_pCombo->SetSelection(config.byPreset);

    // The walk ends with the resolution rows (the original tests one row per looked-up mode,
    // duplicates included, without checking GetItemData: past the last row the previous row's mode
    // is compared again).
    int nRow = 0;
    for ( LList<D3DDISPLAYMODE*>::Type::iterator it = m_listDisplayModes.begin(); it != m_listDisplayModes.end();
          ++it, ++nRow )
    {
        if ( !m_resolutionList.GetItemData(nRow, &dwModeData) )
            break;
        const D3DDISPLAYMODE* pRowMode = reinterpret_cast<const D3DDISPLAYMODE*>(dwModeData);
        if ( !pRowMode )
            continue;
        if ( config.nScreenWidth == (int)pRowMode->Width && config.nScreenHeight == (int)pRowMode->Height )
        {
            m_pResolutionCombo->SetSelection(nRow);
            return;
        }
    }
}

// 0x6F46B0
void CIFOption_Video::LoadSettings()
{
    const SDisplaySettings& gameSettings = g_Game.m_displaySettings;   // 0x4F9CC0 (inline)
    m_settings = gameSettings;
    const SDisplayConfig& config = gameSettings.aConfig[gameSettings.nSelected];
    ShowRows(config.current);
    m_pBrightnessCombo->SetSelection(config.byOption21);
    m_apOptionSlot[OPTION_ROW_PRESET]->m_pCombo->SetSelection(config.byPreset);

    // As in SelectVideoProfile (the original's first compare may read an uninitialised pointer when
    // there is no row).
    DWORD_PTR dwModeData = 0;
    int nRow = 0;
    for ( LList<D3DDISPLAYMODE*>::Type::iterator it = m_listDisplayModes.begin(); it != m_listDisplayModes.end();
          ++it, ++nRow )
    {
        if ( !m_resolutionList.GetItemData(nRow, &dwModeData) )
            break;
        const D3DDISPLAYMODE* pRowMode = reinterpret_cast<const D3DDISPLAYMODE*>(dwModeData);
        if ( !pRowMode )
            continue;
        if ( config.nScreenWidth == (int)pRowMode->Width && config.nScreenHeight == (int)pRowMode->Height )
        {
            m_pResolutionCombo->SetSelection(nRow);
            m_nAppliedResolution = nRow;
            break;
        }
    }
    SelectVideoProfile(gameSettings.nSelected);
}

// --- message-map handlers ---

// 0x6F2CE0
int CIFOption_Video::OnKeyUp(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    CGWnd* pParent = GetParent();
    if ( pParent->IsKindOf(&g_CIFOptionRuntimeClass) )
        static_cast<CIFWnd*>(GetParent())->CloseWindow();
    return 1;
}

// 0x6F2D30
void CIFOption_Video::OnBrightnessClicked()
{
}
