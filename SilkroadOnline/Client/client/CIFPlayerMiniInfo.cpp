#include "CIFPlayerMiniInfo.h"
#include "CIFPetMiniInfo.h"
#include "CIFButton.h"
#include "CIFGauge.h"
#include "CIFSelectableArea.h"
#include "CIFDecoratedStatic.h"
#include "CIFMainPopup.h"
#include "CIFEquipment.h"                       // the preview model of the portrait, the Hwan socket bonus
#include "CCObjCharacter.h"
#include "CBufRender.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CCharacterDependentData.h"            // g_charDependentData: derived stats, guild, party
#include "SCharacterDerivedStats.h"
#include "SGuildInfo.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the fortress war data
#include "Data/SObjectDefinition.h"             // byCountry
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "RefDataString.h"                      // SetRefDataString
#include "CGame.h"                              // g_Game: the alarm options
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CGlobalObj.h"                         // g_GlobalObj
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CRStateMgr.h"                         // g_RStateMgr
#include "IObjRenderer.h"
#include "ICompoundObj.h"
#include "SGFXCamera.h"
#include "SGWndRuntimeClass.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)
#include "EngineCommon/EngineMath.h"            // Vector3
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // D3DLIGHT9
#include <d3dx9math.h>                          // D3DXMATRIX
#include <stdio.h>                              // swprintf_s
#include <string.h>                             // memset, memcpy
#include <algorithm>                            // std::min
#include <stdlib.h>                             // rand
#include <new>                                  // placement new
#include "WStringFormat.h"               // FormatWString (0x653A20)
#include "CIFTargetWindow.h"             // the target window (16)

// --- runtime-class record ---
// 0x00EEC248 (registered at 0xD71D30): "CIFPlayerMiniInfo", sizeof 0x470, base CIFStatic.
SGWndRuntimeClass g_CIFPlayerMiniInfoRuntimeClass("CIFPlayerMiniInfo", CIFPlayerMiniInfo::CreateObject,
                                                  CIFPlayerMiniInfo::DestroyObject, &g_CIFStaticRuntimeClass,
                                                  sizeof(CIFPlayerMiniInfo), 0);

// 0xDBD474: the CIFPlayerMiniInfo message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFPlayerMiniInfo, CIFWnd)
    MSGMAP_ENTRY(0x801, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFPlayerMiniInfo::OnDeviceLost)       // 0x7B4B20
    MSGMAP_ENTRY(0x802, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFPlayerMiniInfo::OnDeviceRestored)   // 0x7B4B80
    MSGMAP_ENTRY(0x1, 0x0, 34, 34, MSGSIG_V, CIFPlayerMiniInfo::OnStatPointsClicked)              // 0x7B4C10
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFPlayerMiniInfo::OnAbilityToggleClicked)           // 0x7B4C60
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFPlayerMiniInfo::OnHwanButtonClicked)              // 0x7B4F00
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout          = "resinfo\\ifplayerminiinfo.txt";
    const char* const s_szSectionCreate   = "Create";
    const char* const s_szSourceFile      = "D:\\vss-od\\Silkroad\\Client\\client\\IFPlayerMiniInfo.cpp";
    const int         ASSERT_LINE_RELEASE = 393;
    const char* const s_szFaceFrame       = "interface\\playerminiinfo\\pmi_face.ddj";
    const char* const s_szHpBar           = "interface\\playerminiinfo\\pmi_hp.ddj";
    const char* const s_szMpBar           = "interface\\playerminiinfo\\pmi_mp.ddj";
    const char* const s_szHwanBurn        = "interface\\playerminiinfo\\pmi_jahwan_burn.ddj";
    const char* const s_szHwan2Burn       = "interface\\playerminiinfo\\pmi_jahwan_02_burn.ddj";
    const char* const s_szHwan2Orb        = "interface\\playerminiinfo\\pmi_jahwan_02.ddj";
    const char* const s_szHwan2Button     = "interface\\playerminiinfo\\pmi_jahwan_02_button.ddj";
    const char* const s_szHwan2Face       = "interface\\playerminiinfo\\pmi_jahwan_02_face.ddj";
    const char* const s_szHwan2Glow       = "interface\\playerminiinfo\\pmi_jahwan_02_glow.ddj";
    const char* const s_szAlarmSound      = "prim\\snd\\ui\\alarm_sound.wav";
    const char* const s_szHeadBone        = "Bip01 Head";

    const wchar_t* const s_szAbilityTooltip   = L"UIIT_STT_CHARACTER_ABILITY_VIEW_OFF";
    const wchar_t* const s_szLevelFormat      = L"UIIT_STT_LV_LEVEL";
    const wchar_t* const s_szPkDay            = L"UIIT_TOOLTIP_PK_DAY";
    const wchar_t* const s_szPkPenaltyTime    = L"UIIT_TOOLTIP_PK_PENALTY_TIME";
    const wchar_t* const s_szFortKills        = L"UIIT_STT_FORT_PK_NUM_01";
    const wchar_t* const s_szFortDeaths       = L"UIIT_STT_FORT_PK_NUM_02";
    const wchar_t* const s_szFortName         = L"UIIT_STT_FORT_OFFICAL_FORTRESSNAME";
    const wchar_t* const s_szFortGuild        = L"UIIT_STT_FORT_OFFICAL_OCCUPYGUILD";
    const wchar_t* const s_szEnterNotice      = L"UIIT_MSG_FORT_ETC_ENTER_COUNTDOWN";
    const wchar_t* const s_szEnterLabel       = L"UIIT_STT_FORT_ETC_ENTER_COUNTDOWN";
    const wchar_t* const s_szStoneNotice      = L"UIIT_MSG_FORT_ATTACK_FORT_STONE_COUNTDOWN";
    const wchar_t* const s_szStoneLabel       = L"UIIT_STT_FORT_ETC_ATTACK_FORT_STONE_COUNTDOWN";
    const wchar_t* const s_szSecond           = L"PARAM_SECOND";
    const wchar_t* const s_szMinute           = L"PARAM_MINUTE";
    // The tooltip line break of the interface text ("\n" as two characters).
    const wchar_t* const s_szTooltipBreak     = L"\\n";

    const int   MAIN_POPUP_CHARACTER      = 75;         // CIFMainPopup::SetPanel: the character panel
    const DWORD HWAN_FLAME_INTERVAL_MS    = 50;
    const DWORD FORTRESS_INTERVAL_MS      = 1000;
    const float HWAN_BASE_SECONDS         = 60.0f;
    const int   HWAN_FADE_STEPS           = 5;
    const int   HWAN_FLAME_FRAMES         = 12;
    const int   HWAN_FULL                 = 5;
    const float LOW_GAUGE                 = 0.3f;       // the gauge below which the blink and alarm run
    const int   BALANCE_CAP_FIRST         = 100;        // InitializePlayerStats
    const int   BALANCE_CAP               = 120;        // UpdateChildrenAndOrder

    // The portrait camera and its light (the same as CIFApprenticeShip's portrait).
    const int   PORTRAIT_ANIMATION        = 60;
    const float PORTRAIT_MODEL_YAW        = 0.1f;
    const float PORTRAIT_CAMERA_YAW       = 0.2f;
    const float PORTRAIT_CAMERA_DISTANCE  = 6.5f;
    const float PORTRAIT_CAMERA_FOV       = 30.0f;
    const float PORTRAIT_FOG              = 1000.0f;

    const int   WND_EVENT_VALUE_16        = 16;

    DWORD FloatBits(float fValue)
    {
        DWORD dwBits;
        memcpy(&dwBits, &fValue, sizeof(dwBits));
        return dwBits;
    }

    // The physical balance (%) of the strength wStrength at the highest level byMaxLevel.
    int PhysicalBalance(WORD wStrength, BYTE byMaxLevel)
    {
        const double dValue = (double)(wStrength + 2 * byMaxLevel + 14) * 100.0;
        const double dBase  = ((double)(byMaxLevel - 1) * 7.0 + 56.0) * 0.8571428656578064;
        return (int)(dValue / dBase);
    }

    // The magical balance (%) of the intellect wIntellect at level byLevel.
    int MagicalBalance(WORD wIntellect, BYTE byLevel)
    {
        return (int)((double)wIntellect * 100.0 / ((double)(5 * (byLevel + 7)) * 0.8));
    }

    // A fortress countdown of dwSeconds: the notice pszNoticeKey at whole minutes, at 90 and at 30
    // seconds and below, and the line "label : M min S s" in strTooltip.
    void AppendCountdown(LWString* pTooltip, DWORD dwSeconds, const wchar_t* pszNoticeKey,
                         const wchar_t* pszLabelKey)
    {
        const DWORD dwMinutes = dwSeconds / 60;
        const DWORD dwRest    = dwSeconds % 60;
        if ( !dwRest || dwSeconds == 90 || dwSeconds <= 30 )
        {
            // (the formatted text goes through swprintf_s once more, as the format)
            wchar_t szNotice[512];
            swprintf_s(szNotice, 512, FormatToStaticWString(g_TextStringManager.GetText(pszNoticeKey)->c_str(),
                                                            dwSeconds));
            const LWString strNotice(szNotice);
            g_pCGInterface->ShowNotificationIfNonEmpty(&strNotice);
        }
        const wchar_t* pszSecond = g_TextStringManager.GetText(s_szSecond)->c_str();
        wchar_t szLine[256];
        if ( dwMinutes )
            swprintf_s(szLine, 256, L"\n%s : %d%s %d%s ", g_TextStringManager.GetText(pszLabelKey)->c_str(),
                       dwMinutes, g_TextStringManager.GetText(s_szMinute)->c_str(), dwRest, pszSecond);
        else
            swprintf_s(szLine, 256, L"\n%s : %d%s ", g_TextStringManager.GetText(pszLabelKey)->c_str(),
                       dwRest, pszSecond);
        *pTooltip += szLine;
    }
}

// 0x7B4A00
CIFPlayerMiniInfo::CIFPlayerMiniInfo()   // : CIFStatic() (0x64D5F0)
    : m_pTargetMarker(NULL)
    , m_bStatsInitialized(0)
    , m_pFaceRender(NULL)
    , m_bPortraitDirty(1)
    , m_pStatPointsButton(NULL)
    , m_pHpGauge(NULL)
    , m_pMpGauge(NULL)
    , m_pPartyLeaderIcon(NULL)
    , m_pHwanButton(NULL)
    , m_pNameText(NULL)
    , m_pLevelText(NULL)
    , m_pHpText(NULL)
    , m_pMpText(NULL)
    , m_pFace(NULL)
    , m_pAbilityToggle(NULL)
    , m_pStrengthText(NULL)
    , m_pIntellectText(NULL)
    , m_pPhyAttackText(NULL)
    , m_pPhyDefenseText(NULL)
    , m_pMagAttackText(NULL)
    , m_pMagDefenseText(NULL)
    , m_pHitRateText(NULL)
    , m_pParryRateText(NULL)
    , m_pPhyBalanceText(NULL)
    , m_pMagBalanceText(NULL)
    , m_pHwanFace(NULL)
    , m_pHwanGlow(NULL)
    , m_pPkPenaltyIcon(NULL)
    , m_pIcon51(NULL)
    , m_pFortressRankIcon(NULL)
    , m_pFortressStatusIcon(NULL)
    , m_dwHwanFadeStep(0)
    , m_bHpAlarm(FALSE)
    , m_bMpAlarm(FALSE)
    , m_dwUnused45C(0)
    , m_dwBlinkTime(0)
    , m_byUnused464(0)
    , m_pHpLowBlink(NULL)
    , m_pMpLowBlink(NULL)
{
    // The original sets only the members it uses before OnCreate; the rest are set there.
    m_bConsumeMouse = 1;
    for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
    {
        m_apHwanOrbs[i] = NULL;
        m_apHwanFlames[i] = NULL;
    }
    for ( int i = 0; i < ABILITY_LABEL_COUNT; ++i )
        m_apAbilityLabels[i] = NULL;
    m_pFaceRender = new CBufRender();       // operator new(0x28)
}

// 0x7B5530 (scalar deleting 0x7B6080, CTextBoard thunk 0x7B54A0): the face render target is deleted
// and the face frame picture released; then ~CIFStatic (0x64D690).
CIFPlayerMiniInfo::~CIFPlayerMiniInfo()
{
    if ( m_pFaceRender )
        delete m_pFaceRender;
    ReleaseCachedTextureByName(LString(s_szFaceFrame));
}

// 0x7B54C0
CIFPlayerMiniInfo* CIFPlayerMiniInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPlayerMiniInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPlayerMiniInfo();
}

// 0x7B49C0
void CIFPlayerMiniInfo::DestroyObject(CIFPlayerMiniInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPlayerMiniInfo();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B4B00)
void* CIFPlayerMiniInfo::GetClassMetadataAddress()
{
    return &g_CIFPlayerMiniInfoRuntimeClass;
}

// slot 1 (0x7B54B0): the dword at record+0x0C (0xEEC254).
INT_PTR CIFPlayerMiniInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPlayerMiniInfoRuntimeClass.pParent;
}

// slot 3 (0x7B49F0)
void* CIFPlayerMiniInfo::GetSharedDispatchMetadata()
{
    return &g_CIFPlayerMiniInfoMessageMap;
}

// slot 13 (0x7B4B10)
int CIFPlayerMiniInfo::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// slot 23 (0x7B4F10)
int CIFPlayerMiniInfo::SetVisible(unsigned char bVisible)
{
    m_pAbilityToggle->SetVisible(bVisible);
    return CIFWnd::SetVisible(bVisible);
}

// slot 30 (0x7B4BE0)
int CIFPlayerMiniInfo::StubReturnZero30(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    g_pCGInterface->OnTargetChanged(g_pLocalPlayer->m_dwGID);
    return 1;
}

// slot 10 (0x7B5600)
char CIFPlayerMiniInfo::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);

    // The face: the frame picture as its selected texture, the render target as its picture.
    m_pFace = static_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_FACE, true));
    m_pFace->m_pSelectedTexture = AcquireCachedTextureByName(LString(s_szFaceFrame));
    m_pFaceRender->Create(FACE_TEXTURE_SIZE, FACE_TEXTURE_SIZE);
    m_pFace->SetPrimaryTexturePointer(m_pFaceRender->m_pTexture);

    m_pHpGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP_GAUGE, true));
    m_pMpGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_MP_GAUGE, true));
    m_pHpGauge->SetDisplayMode(1);
    m_pMpGauge->SetDisplayMode(1);
    for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
        m_apHwanOrbs[i] = m_resource.FindValueByKey(CONTROL_HWAN_ORB + i, true);
    m_pNameText         = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pLevelText        = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pHpText           = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_HP_TEXT, true));
    m_pMpText           = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_MP_TEXT, true));
    m_pHwanButton       = m_resource.FindValueByKey(CONTROL_HWAN_BUTTON, true);
    m_pStatPointsButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_STAT_POINTS, true));
    m_pPartyLeaderIcon  = m_resource.FindValueByKey(CONTROL_PARTY_LEADER, true);
    m_pTargetMarker     = m_resource.FindValueByKey(CONTROL_TARGET_MARKER, true);

    // The gauges start empty.
    m_pHpGauge->m_fCurrent = 0.0f;
    m_pMpGauge->m_fCurrent = 0.0f;
    m_pHpGauge->m_fTarget  = 0.0f;
    m_pMpGauge->m_fTarget  = 0.0f;
    m_pHpGauge->m_fBase    = 0.0f;
    m_pMpGauge->m_fBase    = 0.0f;
    m_pHpGauge->SetPrimaryTextureName(LString(s_szHpBar), 0, 0);
    m_pMpGauge->SetPrimaryTextureName(LString(s_szMpBar), 0, 0);

    // The ability page: the toggle, the labels and the values.
    static const int s_anAbilityLabels[ABILITY_LABEL_COUNT] = { 21, 35, 36, 22, 23, 24, 25, 26, 27, 52, 53 };
    m_pAbilityToggle = m_resource.FindValueByKey(CONTROL_ABILITY_TOGGLE, true);
    for ( int i = 0; i < ABILITY_LABEL_COUNT; ++i )
        m_apAbilityLabels[i] = m_resource.FindValueByKey(s_anAbilityLabels[i], true);
    m_pStrengthText   = static_cast<CIFStatic*>(m_resource.FindValueByKey(37, true));
    m_pIntellectText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(38, true));
    m_pPhyAttackText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(28, true));
    m_pPhyDefenseText = static_cast<CIFStatic*>(m_resource.FindValueByKey(29, true));
    m_pMagAttackText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(30, true));
    m_pMagDefenseText = static_cast<CIFStatic*>(m_resource.FindValueByKey(31, true));
    m_pHitRateText    = static_cast<CIFStatic*>(m_resource.FindValueByKey(32, true));
    m_pParryRateText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(33, true));
    m_pPhyBalanceText = static_cast<CIFStatic*>(m_resource.FindValueByKey(54, true));
    m_pMagBalanceText = static_cast<CIFStatic*>(m_resource.FindValueByKey(55, true));

    m_pHwanFace           = m_resource.FindValueByKey(CONTROL_HWAN_FACE, true);
    m_pHwanGlow           = m_resource.FindValueByKey(CONTROL_HWAN_GLOW, true);
    m_pPkPenaltyIcon      = m_resource.FindValueByKey(CONTROL_PK_PENALTY, true);
    m_pIcon51             = m_resource.FindValueByKey(CONTROL_ICON_51, true);
    m_pFortressRankIcon   = m_resource.FindValueByKey(CONTROL_FORTRESS_RANK, true);
    m_pFortressRankIcon->AddStyle(STYLE_TOOLTIP);
    m_pFortressStatusIcon = m_resource.FindValueByKey(CONTROL_FORTRESS_STATUS, true);
    m_pFortressStatusIcon->AddStyle(STYLE_TOOLTIP);
    m_pHpLowBlink         = m_resource.FindValueByKey(CONTROL_HP_LOW_BLINK, true);
    m_pMpLowBlink         = m_resource.FindValueByKey(CONTROL_MP_LOW_BLINK, true);
    m_pPkPenaltyIcon->AddStyle(STYLE_TOOLTIP);
    m_pIcon51->SetVisible(0);

    // The Hwan flames: 12 frames of 16 x 28, hidden.
    for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
    {
        CIFDecoratedStatic* pFlame = static_cast<CIFDecoratedStatic*>(
            m_resource.FindValueByKey(CONTROL_HWAN_FLAME + i, true));
        m_apHwanFlames[i] = pFlame;
        pFlame->SetDecorationTexture(LString(s_szHwanBurn));
        pFlame->SetBlendMode(1);
        pFlame->SetCellGrid(100);
        pFlame->SetFlag39D(1);
        pFlame->SetFrameCount(HWAN_FLAME_FRAMES);
        pFlame->SetDecorationProgress(0);
        pFlame->SetDecorationCellSize(16, 28);
        pFlame->SetVisible(0);
    }

    // The ability page starts hidden.
    for ( int i = 0; i < ABILITY_LABEL_COUNT; ++i )
        m_apAbilityLabels[i]->SetVisible(0);
    CIFStatic* apValues[] = { m_pStrengthText, m_pIntellectText, m_pPhyAttackText, m_pPhyDefenseText,
                              m_pMagAttackText, m_pMagDefenseText, m_pHitRateText, m_pParryRateText,
                              m_pPhyBalanceText, m_pMagBalanceText };
    for ( int i = 0; i < (int)(sizeof(apValues) / sizeof(apValues[0])); ++i )
        apValues[i]->SetVisible(0);

    LWString strTooltip;
    strTooltip = *g_TextStringManager.GetText(s_szAbilityTooltip);
    m_pAbilityToggle->SetTooltipText(&strTooltip);
    m_pAbilityToggle->AddStyle(STYLE_TOOLTIP);
    m_pStatPointsButton->RequestTailReorder();
    ShowPetMiniInfo(0, 0);
    return 1;
}

// 0x7B53E0
void CIFPlayerMiniInfo::SetFortressTimer(BYTE bOn)
{
    if ( bOn )
        AddTimer(TIMER_FORTRESS, FORTRESS_INTERVAL_MS);
    else
        KillTimer(TIMER_FORTRESS);
}

// 0x7B5420
void CIFPlayerMiniInfo::ShowPetMiniInfo(BYTE bShow, DWORD dwCosId)
{
    CIFWnd* pPetInfo = m_resource.FindValueByKey(CONTROL_PET_MINI_INFO, true);
    pPetInfo->SetVisible(bShow);
    if ( bShow )
        static_cast<CIFPetMiniInfo*>(pPetInfo)->BindPet(dwCosId);
}

// 0x7B5460
CIFWnd* CIFPlayerMiniInfo::GetVisiblePetMiniInfo()
{
    CIFWnd* pPetInfo = m_resource.FindValueByKey(CONTROL_PET_MINI_INFO, true);
    return pPetInfo->IsVisible() ? pPetInfo : NULL;
}

// 0x7B5490
void CIFPlayerMiniInfo::ShowTargetMarker(BYTE bShow)
{
    m_pTargetMarker->SetVisible(bShow);
}

// --- the Hwan gauge ---

// 0x7B4F40
void CIFPlayerMiniInfo::SetHwanAnimation(BYTE bAnimate)
{
    if ( bAnimate )
    {
        m_pHwanButton->SetVisible(0);
        if ( HasTimer(TIMER_HWAN_FADE) )
            return;

        // The Hwan time: 60 s, the player's extra time and the equipment's Hwan socket bonus; the
        // orbs fade out in five steps over it.
        const float fSeconds = (float)g_pLocalPlayer->GetUnknown20F8() + HWAN_BASE_SECONDS
                             + (float)(unsigned int)g_pCGInterface->GetMainPopup()->GetEquipment()->GetHwanSocketBonus();
        AddTimer(TIMER_HWAN_FLAMES, HWAN_FLAME_INTERVAL_MS);
        AddTimer(TIMER_HWAN_FADE, (DWORD)(__int64)(fSeconds * 1000.0 / HWAN_FADE_STEPS));
        m_dwHwanFadeStep = 0;
        for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
            m_apHwanFlames[i]->SetDecorationProgress(rand() % HWAN_FLAME_FRAMES);
        for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
            m_apHwanFlames[i]->SetVisible(1);
        for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
            m_apHwanFlames[i]->SetFadeMode(0, 255, 1.0f, 0.0f, 0);
        m_pHwanFace->SetVisible(1);
        m_pHwanFace->SetFadeMode(0, 255, 3.0f, 0.0f, 0);
        m_pHwanGlow->SetVisible(1);
        m_pHwanGlow->SetFadeMode(0, 255, 3.0f, 0.0f, 0);
        return;
    }

    for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
        m_apHwanFlames[i]->SetVisible(0);
    m_pHwanButton->SetVisible(0);
    BYTE byHwan = g_pLocalPlayer->m_byHwanCount;
    m_pHwanButton->SetVisible(byHwan == HWAN_FULL ? 1 : 0);
    // The orbs light from the last one down, one per Hwan point.
    for ( int i = HWAN_ORB_COUNT - 1; i >= 0; --i )
    {
        m_apHwanOrbs[i]->SetFade(255, 255, 0.0f, 0.0f);
        m_apHwanOrbs[i]->SetAlpha(255);
        if ( byHwan )
        {
            m_apHwanOrbs[i]->SetVisible(1);
            --byHwan;
        }
        else
        {
            m_apHwanOrbs[i]->SetVisible(0);
        }
    }
}

// 0x7B5300
void CIFPlayerMiniInfo::StopHwanAnimation()
{
    if ( !HasTimer(TIMER_HWAN_FADE) )
        return;
    for ( int i = HWAN_ORB_COUNT - 1; i >= 0; --i )
    {
        if ( m_apHwanFlames[i]->IsVisible() )
        {
            m_apHwanOrbs[i]->SetFadeMode(255, 0, 1.0f, 0.0f, 0);
            m_apHwanFlames[i]->SetFadeMode(255, 0, 1.0f, 0.0f, 0);
        }
    }
    if ( m_pHwanGlow->m_currentAlpha == 255 )
        m_pHwanGlow->SetFadeMode(255, 0, 3.0f, 0.0f, 0);
    if ( m_pHwanFace->m_currentAlpha == 255 )
        m_pHwanFace->SetFadeMode(255, 0, 3.0f, 0.0f, 0);
    KillTimer(TIMER_HWAN_FADE);
}

// 0x7B5F40
void CIFPlayerMiniInfo::SetAdvancedHwanPictures(BYTE bAdvanced)
{
    if ( !bAdvanced )
        return;
    for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
    {
        m_apHwanFlames[i]->SetDecorationTexture(LString(s_szHwan2Burn));
        m_apHwanOrbs[i]->SetPrimaryTextureName(LString(s_szHwan2Orb), 0, 0);
    }
    m_pHwanButton->SetPrimaryTextureName(LString(s_szHwan2Button), 0, 0);
    m_pHwanFace->SetPrimaryTextureName(LString(s_szHwan2Face), 0, 0);
    m_pHwanGlow->SetPrimaryTextureName(LString(s_szHwan2Glow), 0, 0);
}

// slot 5 (0x7B7580)
void CIFPlayerMiniInfo::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_HWAN_FLAMES )
    {
        for ( int i = 0; i < HWAN_ORB_COUNT; ++i )
            m_apHwanFlames[i]->AdvanceFrame();
        KillTimer(TIMER_HWAN_FLAMES);
        AddTimer(TIMER_HWAN_FLAMES, HWAN_FLAME_INTERVAL_MS);
    }
    else if ( dwTimerId == TIMER_HWAN_FADE )
    {
        // The next orb and its flame fade out; after the fifth the Hwan time is over.
        if ( m_dwHwanFadeStep >= HWAN_FADE_STEPS )
            return;
        m_apHwanOrbs[m_dwHwanFadeStep]->SetFadeMode(255, 0, 1.0f, 0.0f, 0);
        m_apHwanFlames[m_dwHwanFadeStep]->SetFadeMode(255, 0, 1.0f, 0.0f, 0);
        if ( ++m_dwHwanFadeStep != HWAN_FADE_STEPS )
            return;
        for ( int i = HWAN_ORB_COUNT - 1; i >= 0; --i )
        {
            if ( m_apHwanFlames[i]->IsVisible() )
            {
                m_apHwanOrbs[i]->SetAlpha(255);
                m_apHwanFlames[i]->SetAlpha(255);
                m_apHwanOrbs[i]->SetVisible(0);
                m_apHwanFlames[i]->SetVisible(0);
            }
        }
        m_pHwanGlow->SetFadeMode(255, 0, 3.0f, 0.0f, 0);
        m_pHwanFace->SetFadeMode(255, 0, 3.0f, 0.0f, 0);
        KillTimer(TIMER_HWAN_FLAMES);
        KillTimer(TIMER_HWAN_FADE);
    }
    else if ( dwTimerId == TIMER_FORTRESS )
    {
        RefreshFortressStatus();
    }
}

// --- the tooltip icons ---

// 0x7B5DB0
void CIFPlayerMiniInfo::HideFortressRank()
{
    LWString strEmpty;
    g_pLocalPlayer->SetUnknown20C0(0);
    g_pLocalPlayer->SetUnknown20C4(0);
    m_pFortressRankIcon->SetVisible(0);
    m_pFortressRankIcon->SetTooltipText(&strEmpty);
}

// 0x7B5E80
void CIFPlayerMiniInfo::HideFortressStatus()
{
    LWString strEmpty;
    m_pFortressStatusIcon->SetVisible(0);
    m_pFortressStatusIcon->SetTooltipText(&strEmpty);
}

// 0x7B60A0
void CIFPlayerMiniInfo::RefreshPkPenaltyTooltip()
{
    if ( !g_pLocalPlayer->GetDailyPK() && !g_pLocalPlayer->GetTotalPK() && !g_pLocalPlayer->GetPKPenaltyPoint() )
    {
        m_pPkPenaltyIcon->SetVisible(0);
        const LWString strEmpty(L"");
        m_pPkPenaltyIcon->SetTooltipText(&strEmpty);
        return;
    }

    m_pPkPenaltyIcon->SetVisible(1);
    wchar_t szDay[256];
    swprintf_s(szDay, 256, g_TextStringManager.GetText(s_szPkDay)->c_str(), g_pLocalPlayer->GetDailyPK());
    wchar_t szPenalty[256];
    swprintf_s(szPenalty, 256, g_TextStringManager.GetText(s_szPkPenaltyTime)->c_str(),
               g_pLocalPlayer->GetPKPenaltyPoint());
    LWString strTooltip(szDay);
    strTooltip += s_szTooltipBreak;
    strTooltip += szPenalty;
    m_pPkPenaltyIcon->SetTooltipText(&strTooltip);
}

// 0x7B62C0
void CIFPlayerMiniInfo::RefreshFortressRank()
{
    BYTE byRank = 0;
    if ( g_GlobalDataManager.IsFortressWarActive(g_pLocalPlayer->QuerySiegeFortress()) )
        byRank = g_GlobalDataManager.GetBattleRankForScore(g_pLocalPlayer->GetUnknown20C0());
    if ( !byRank )
    {
        HideFortressRank();
        return;
    }

    // "rank title \n kills \n deaths" with the rank's icon.
    LWString strKills;
    FormatWString(&strKills, g_TextStringManager.GetText(s_szFortKills)->c_str(), g_pLocalPlayer->GetUnknown20C0());
    LWString strDeaths;
    FormatWString(&strDeaths, g_TextStringManager.GetText(s_szFortDeaths)->c_str(), g_pLocalPlayer->GetUnknown20C4());
    LWString strTitle = g_GlobalDataManager.GetBattleRankTitle(byRank);
    LString strIconFile = g_GlobalDataManager.GetBattleRankName(byRank);
    LString strIcon;
    SetRefDataString(&strIcon, strIconFile.c_str(), REFDATA_FOLDER_ICON);

    LWString strTooltip = strTitle + s_szTooltipBreak + strKills + s_szTooltipBreak + strDeaths;
    m_pFortressRankIcon->SetVisible(1);
    m_pFortressRankIcon->SetPrimaryTextureName(strIcon, 0, 0);
    m_pFortressRankIcon->SetTooltipText(&strTooltip);
}

// 0x7B69A0
void CIFPlayerMiniInfo::RefreshFortressStatus()
{
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    const DWORD dwFortressId = pGuild ? pGuild->dwFortressId : 0;
    if ( !dwFortressId || !g_GlobalDataManager.IsFortressWarActive(dwFortressId) )
    {
        HideFortressStatus();
        return;
    }

    // "fortress : name\n" and "owner guild : name", then the countdowns.
    const LWString strGuild    = g_GlobalDataManager.GetFortressGuildName(dwFortressId);
    const LWString strFortress = g_GlobalDataManager.GetSiegeFortressName(dwFortressId);
    LWString strTooltip;
    wchar_t szLine[256];
    swprintf_s(szLine, 256, L"%s : %s\\n", g_TextStringManager.GetText(s_szFortName)->c_str(),   // 0xDBD9EC
               strFortress.c_str());
    strTooltip += szLine;
    swprintf_s(szLine, 256, L"%s : %s", g_TextStringManager.GetText(s_szFortGuild)->c_str(),      // 0xD99600
               strGuild.c_str());
    strTooltip += szLine;

    bool bCountdown = false;
    const DWORD dwEnterSeconds = g_GlobalDataManager.GetMap5E4Value(dwFortressId);
    if ( dwEnterSeconds )
    {
        AppendCountdown(&strTooltip, dwEnterSeconds, s_szEnterNotice, s_szEnterLabel);
        bCountdown = true;
    }
    const DWORD dwStoneSeconds = g_GlobalDataManager.GetMap5F0Value(dwFortressId);
    if ( dwStoneSeconds )
        AppendCountdown(&strTooltip, dwStoneSeconds, s_szStoneNotice, s_szStoneLabel);
    else if ( !bCountdown )
        SetFortressTimer(0);

    m_pFortressStatusIcon->SetVisible(1);
    m_pFortressStatusIcon->SetTooltipText(&strTooltip);
}

// --- the stats ---

// 0x7B6FD0
void CIFPlayerMiniInfo::InitializePlayerStats()
{
    m_bStatsInitialized = 1;
    CIFWnd* pKindred = m_resource.FindValueByKey(CONTROL_KINDRED_ICON, true);
    pKindred->SetVisible(1);
    pKindred = m_resource.FindValueByKey(CONTROL_KINDRED_ICON, true);
    pKindred->SetPrimaryTextureName(GetKindredIconPath(g_pLocalPlayer->GetEffectiveReferenceData()->byCountry, FALSE),
                                    0, 0);

    CICPlayer* pPlayer = g_pLocalPlayer;
    const DWORD dwHealth = (std::min)(pPlayer->GetClampedHealth(), pPlayer->m_dwMaxHealth);
    m_pHpGauge->m_fTarget = (float)((double)dwHealth / (double)pPlayer->m_dwMaxHealth);
    const DWORD dwMana = (std::min)(pPlayer->m_dwMana, pPlayer->m_dwMaxMana);
    m_pMpGauge->m_fTarget = (float)((double)dwMana / (double)pPlayer->m_dwMaxMana);

    m_pNameText->SetTextFormattedAlias(L"%s", pPlayer->GetCharName().c_str());                    // 0xE18044
    m_pLevelText->SetTextFormattedAlias(g_TextStringManager.GetText(s_szLevelFormat)->c_str(), pPlayer->m_byLevel);
    m_pHpText->SetTextFormattedAlias(L"%d / %d", (std::min)(pPlayer->GetClampedHealth(), pPlayer->m_dwMaxHealth),
                                     pPlayer->m_dwMaxHealth);                                      // 0xD92BA0
    m_pMpText->SetTextFormattedAlias(L"%d / %d", (std::min)(pPlayer->m_dwMana, pPlayer->m_dwMaxMana),
                                     pPlayer->m_dwMaxMana);
    m_pStrengthText->SetTextFormattedAlias(L"%d", pPlayer->m_wStrength);                           // 0xE18B1C
    m_pIntellectText->SetTextFormattedAlias(L"%d", pPlayer->m_wIntellect);

    const SCharacterDerivedStats* pStats = g_charDependentData.GetDerivedStats();
    m_pPhyAttackText->SetTextFormattedAlias(L"%d ~ %d", pStats->dwValue00, pStats->dwValue04);       // 0xDA7B30
    m_pPhyDefenseText->SetTextFormattedAlias(L"%d", pStats->GetPhysicalDefense());
    m_pMagAttackText->SetTextFormattedAlias(L"%d ~ %d", pStats->dwValue08, pStats->dwValue0C);
    m_pMagDefenseText->SetTextFormattedAlias(L"%d", pStats->GetMagicalDefense());
    m_pHitRateText->SetTextFormattedAlias(L"%d", pStats->GetHitRate());
    m_pParryRateText->SetTextFormattedAlias(L"%d", pStats->GetParryRate());

    if ( pPlayer->m_wStrength )
    {
        const int nPhysical = (std::min)(PhysicalBalance(pPlayer->m_wStrength, pPlayer->GetMaxLevel()), BALANCE_CAP_FIRST);
        m_pPhyBalanceText->SetTextFormattedAlias(L"%d %%", nPhysical);                             // 0xDA7C40
        // (the first fill takes the current level for the magical balance, the updates the highest)
        const int nMagical = (std::min)(MagicalBalance(pPlayer->m_wIntellect, pPlayer->m_byLevel), BALANCE_CAP_FIRST);
        m_pMagBalanceText->SetTextFormattedAlias(L"%d %%", nMagical);
    }

    RefreshPkPenaltyTooltip();
    RefreshFortressRank();
    RefreshFortressStatus();
    SetHwanAnimation(0);
    SetAdvancedHwanPictures(pPlayer->m_bHwanMode);
}

// slot 12 (0x7B7C60)
void CIFPlayerMiniInfo::UpdateChildrenAndOrder()
{
    CICPlayer* pPlayer = g_pLocalPlayer;
    if ( !pPlayer )
        return;
    if ( !m_bStatsInitialized )
        InitializePlayerStats();

    // The marker shows while the local player is the selected object.
    const DWORD dwSelected = static_cast<CIFTargetWindow*>(
        g_pCGInterface->m_windows.FindValueByKey(WND_EVENT_VALUE_16, true))->m_dwTargetId;   // 0x778140 (inline)
    ShowTargetMarker(dwSelected && dwSelected == g_dwLocalPlayerGID ? 1 : 0);

    if ( pPlayer->m_dwMaxHealth )
    {
        const DWORD dwHealth = (std::min)(pPlayer->GetClampedHealth(), pPlayer->m_dwMaxHealth);
        m_pHpGauge->m_fTarget = (float)((double)dwHealth / (double)pPlayer->m_dwMaxHealth);
        const DWORD dwMana = (std::min)(pPlayer->m_dwMana, pPlayer->m_dwMaxMana);
        m_pMpGauge->m_fTarget = (float)((double)dwMana / (double)pPlayer->m_dwMaxMana);

        if ( IsVisible() )
        {
            if ( pPlayer->m_wStatPoints )
            {
                m_pStatPointsButton->SetVisible(1);
                m_pStatPointsButton->SetEnabled(true);
            }
            else
            {
                m_pStatPointsButton->SetVisible(0);
            }
            m_pLevelText->SetTextFormattedAlias(g_TextStringManager.GetText(s_szLevelFormat)->c_str(), pPlayer->m_byLevel);
            m_pHpText->SetTextFormattedAlias(L"%d / %d", (std::min)(pPlayer->GetClampedHealth(), pPlayer->m_dwMaxHealth),
                                             pPlayer->m_dwMaxHealth);
            m_pMpText->SetTextFormattedAlias(L"%d / %d", (std::min)(pPlayer->m_dwMana, pPlayer->m_dwMaxMana),
                                             pPlayer->m_dwMaxMana);
            m_pStrengthText->SetTextFormattedAlias(L"%d", pPlayer->m_wStrength);
            m_pIntellectText->SetTextFormattedAlias(L"%d", pPlayer->m_wIntellect);

            const SCharacterDerivedStats* pStats = g_charDependentData.GetDerivedStats();
            m_pPhyAttackText->SetTextFormattedAlias(L"%d ~ %d", pStats->dwValue00, pStats->dwValue04);
            m_pPhyDefenseText->SetTextFormattedAlias(L"%d", pStats->GetPhysicalDefense());
            m_pMagAttackText->SetTextFormattedAlias(L"%d ~ %d", pStats->dwValue08, pStats->dwValue0C);
            m_pMagDefenseText->SetTextFormattedAlias(L"%d", pStats->GetMagicalDefense());
            m_pHitRateText->SetTextFormattedAlias(L"%d", pStats->GetHitRate());
            m_pParryRateText->SetTextFormattedAlias(L"%d", pStats->GetParryRate());

            const int nPhysical = (std::min)(PhysicalBalance(pPlayer->m_wStrength, pPlayer->GetMaxLevel()), BALANCE_CAP);
            m_pPhyBalanceText->SetTextFormattedAlias(L"%d %%", nPhysical);
            const int nMagical = (std::min)(MagicalBalance(pPlayer->m_wIntellect, pPlayer->GetMaxLevel()), BALANCE_CAP);
            m_pMagBalanceText->SetTextFormattedAlias(L"%d %%", nMagical);

            m_pPartyLeaderIcon->SetVisible(g_charDependentData.IsLocalPartyLeader() ? 1 : 0);

            // The low HP / MP blink (one clock for both, the HP window's cycle) and the alarm, which
            // plays once when the gauge falls under 30 %.
            const SIFAnimSettings* pAnim = m_pHpLowBlink->GetAnimationSettings();
            DWORD dwCycle = pAnim->dwFrameTime * pAnim->byFrameCount;
            if ( pAnim->bDelayInCycle )
                dwCycle += pAnim->dwRestartDelay;
            m_dwBlinkTime = (m_dwBlinkTime + g_dwElapsedTime) % dwCycle;

            const SGameOptions& options = g_Game.m_gameOptions;
            Vector3 vPos;
            vPos.x = pPlayer->m_vWorldPos.x;
            vPos.y = pPlayer->m_vWorldPos.y;
            vPos.z = pPlayer->m_vWorldPos.z;

            if ( m_pHpGauge->m_fTarget >= LOW_GAUGE || m_pHpGauge->m_fTarget == 0.0f )
            {
                m_bHpAlarm = FALSE;
                m_pHpLowBlink->StopAnimationTimers();
            }
            else
            {
                if ( !m_bHpAlarm )
                {
                    m_bHpAlarm = TRUE;
                    if ( options.byOption12 && options.byOption14 )
                        g_pSoundBody->PlayOneShotSound(LString(s_szAlarmSound), &vPos, 1.0f);    // slot 12
                }
                m_pHpLowBlink->SeekAnimationTime(m_dwBlinkTime);
            }
            if ( m_pMpGauge->m_fTarget >= LOW_GAUGE || m_pMpGauge->m_fTarget == 0.0f )
            {
                m_bMpAlarm = FALSE;
                m_pMpLowBlink->StopAnimationTimers();
            }
            else
            {
                if ( !m_bMpAlarm )
                {
                    m_bMpAlarm = TRUE;
                    if ( options.byOption13 && options.byOption14 )
                        g_pSoundBody->PlayOneShotSound(LString(s_szAlarmSound), &vPos, 1.0f);
                }
                m_pMpLowBlink->SeekAnimationTime(m_dwBlinkTime);
            }
            if ( m_bHpAlarm )
                m_pHpLowBlink->SetVisible(options.byOption12);
            if ( m_bMpAlarm )
                m_pMpLowBlink->SetVisible(options.byOption13);
        }
    }

    if ( m_bPortraitDirty )
        RenderPortrait();
}

// 0x7B7740
void CIFPlayerMiniInfo::RenderPortrait()
{
    m_bPortraitDirty = 0;
    // The game camera, re-aimed below. (The original also reads GetParent, unused.)
    SGFXCamera camera = *g_pCamera->GetCamera();

    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    CCObjCharacter& model = pEquipment->m_preview;
    if ( !model.m_pAnim->AreAllGeometryBuffersReady() )
    {
        m_bPortraitDirty = 1;
        return;
    }

    // The preview plays the idle animation and faces the camera while the face is drawn.
    model.FindDefaultAnimation(0, 0);
    model.PlayDefaultAnimation(PORTRAIT_ANIMATION, 0, 0, 0, 1.0f, 1.0f);
    model.SetAnimationBlendTime(1, 0.0f);

    // The camera on the head from 6.5 units, 30 degrees wide.
    const D3DXMATRIX* pHead = static_cast<const D3DXMATRIX*>(model.m_pAnim->FindNodeTransform(LString(s_szHeadBone)));
    if ( pHead )
    {
        camera.vLookAt.x = pHead->_41;
        camera.vLookAt.y = pHead->_42 + 1.0f;
        camera.vLookAt.z = pHead->_43;
    }
    camera.fPitch      = 0.0f;
    camera.fYaw        = PORTRAIT_CAMERA_YAW;
    camera.fRoll       = 0.0f;
    camera.fDistance   = PORTRAIT_CAMERA_DISTANCE;
    camera.fFovDegrees = PORTRAIT_CAMERA_FOV;
    model.SetModelYaw(PORTRAIT_MODEL_YAW);

    if ( m_pFaceRender->BeginRendering(0) )
    {
        camera.UpdateMatrices(TRUE);
        g_pCamera->ApplyCameraTransforms(&camera);
        g_GlobalObj.SetViewProjectionMatrices(&camera.matView, &camera.matProj);

        // A grey directional light straight into the screen.
        D3DLIGHT9 light;
        memset(&light, 0, sizeof(light));
        light.Type = D3DLIGHT_DIRECTIONAL;
        light.Diffuse.r  = light.Diffuse.g  = light.Diffuse.b  = 0.7f;
        light.Specular.r = light.Specular.g = light.Specular.b = 0.58f;
        light.Ambient.r  = light.Ambient.g  = light.Ambient.b  = 0.3f;
        light.Direction.x = 0.0f;
        light.Direction.y = 0.0f;
        light.Direction.z = 1.0f;
        light.Range = PORTRAIT_FOG;
        g_RStateMgr.SetRenderState(D3DRS_FOGSTART, FloatBits(PORTRAIT_FOG));
        g_RStateMgr.SetRenderState(D3DRS_FOGEND, FloatBits(PORTRAIT_FOG));
        g_GlobalObj.GetRenderer()->SetFog(PORTRAIT_FOG, PORTRAIT_FOG, 0.0f);
        g_RStateMgr.m_pDevice->SetLight(0, &light);
        g_RStateMgr.LightEnable(0, TRUE);
        g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
        g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

        g_GlobalObj.GetRenderer()->QueueRenderItem(model.m_pAnim, NULL);
        g_GlobalObj.GetRenderer()->ResetAlphaTestState();
        g_GlobalObj.GetRenderer()->RenderQueue();
        g_GlobalObj.GetRenderer()->ResetQueue();

        g_RStateMgr.LightEnable(0, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        m_pFaceRender->EndRendering();
    }

    // The preview back to the equipment window's yaw and animation.
    model.SetModelYaw(pEquipment->m_fPreviewYaw);
    model.FindDefaultAnimation(PORTRAIT_ANIMATION, 0);
    model.PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);
    model.SetAnimationBlendTime(1, 0.0f);
}

// --- message-map handlers ---

// 0x7B4B20
int CIFPlayerMiniInfo::OnDeviceLost(int /*nParam1*/, int /*nParam2*/)
{
    if ( m_pFaceRender )
    {
        if ( !m_pFaceRender->ReleaseResources()
             && !BSAssertDialog(ASSERT_LINE_RELEASE, s_szSourceFile, "m_pBufRender->Release()") )
            __debugbreak();
        m_resource.FindValueByKey(CONTROL_FACE, true)->ForgetPrimaryTexture();
    }
    return 1;
}

// 0x7B4B80
int CIFPlayerMiniInfo::OnDeviceRestored(int /*nParam1*/, int /*nParam2*/)
{
    if ( m_pFaceRender )
    {
        m_pFaceRender->Create(FACE_TEXTURE_SIZE, FACE_TEXTURE_SIZE);
        m_resource.FindValueByKey(CONTROL_FACE, true)->SetPrimaryTexturePointer(m_pFaceRender->m_pTexture);
    }
    m_bPortraitDirty = 1;
    return 1;
}

// 0x7B4C10
void CIFPlayerMiniInfo::OnStatPointsClicked()
{
    g_pCGInterface->GetMainPopup()->SetVisible(1);
    g_pCGInterface->GetMainPopup()->SetPanel(MAIN_POPUP_CHARACTER);
    g_pCGInterface->OnWndToggled(g_pCGInterface->GetMainPopup());
}

// 0x7B4C60
void CIFPlayerMiniInfo::OnAbilityToggleClicked()
{
    // The first label flips; every other window of the page follows it.
    m_apAbilityLabels[0]->SetVisible(m_apAbilityLabels[0]->IsVisible() ? 0 : 1);
    const unsigned char bShown = m_apAbilityLabels[0]->IsVisible();
    for ( int i = 1; i < ABILITY_LABEL_COUNT; ++i )
        m_apAbilityLabels[i]->SetVisible(bShown);
    CIFStatic* apValues[] = { m_pStrengthText, m_pIntellectText, m_pPhyAttackText, m_pPhyDefenseText,
                              m_pMagAttackText, m_pMagDefenseText, m_pHitRateText, m_pParryRateText,
                              m_pPhyBalanceText, m_pMagBalanceText };
    for ( int i = 0; i < (int)(sizeof(apValues) / sizeof(apValues[0])); ++i )
        apValues[i]->SetVisible(bShown);
}

// 0x7B4F00
void CIFPlayerMiniInfo::OnHwanButtonClicked()
{
    CGInterface::ReleaseHwanIfFull();
}
