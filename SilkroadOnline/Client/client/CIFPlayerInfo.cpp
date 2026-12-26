#include "CIFPlayerInfo.h"
#include "CIFButton.h"
#include "CIFGauge.h"
#include "CIFStatic.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGInterface.h"                        // g_pCGInterface->SendStatIncrease
#include "CCharacterDependentData.h"            // g_charDependentData: derived stats, training camp
#include "SCharacterDerivedStats.h"
#include "STrainingCampMember.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the level data
#include "Data/LevelData.h"                     // SLevelRecord
#include "Data/SObjectDefinition.h"             // byCountry
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <algorithm>                            // std::min
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA7E8 (registered at 0xD6C790): "CIFPlayerInfo", sizeof 0x3DC, base CIFWnd.
SGWndRuntimeClass g_CIFPlayerInfoRuntimeClass("CIFPlayerInfo", CIFPlayerInfo::CreateObject,
                                              CIFPlayerInfo::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFPlayerInfo), 0);

// 0xDA7A14: the CIFPlayerInfo message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFPlayerInfo, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFPlayerInfo::OnIncreaseStr)   // 0x6B83F0
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFPlayerInfo::OnIncreaseInt)   // 0x6B8410
END_MSGMAP()

namespace
{
    const char* const    s_szLayout          = "resinfo\\ifplayerinfo_trijob2.txt";
    const char* const    s_szPlusDisabled    = "interface\\ifcommon\\com_plus_button_disable.ddj";
    const wchar_t* const s_szLevelFormat     = L"UIIT_STT_LV_LEVEL";            // 0xD8C838
    const wchar_t* const s_szNoneKey         = L"UIIT_STT_NONE";                // 0xD96EB0
    const wchar_t* const s_szGradeKey        = L"UIIT_STT_GRADE";               // 0xDA1DF8
    const int            BALANCE_CAP         = 120;
    // The stat buttons' request to the interface: this window's id and the stat.
    const int            WND_PLAYER_INFO     = 75;
    const int            STAT_STR            = 1;
    const int            STAT_INT            = 2;

    // The job pictures and the job name keys (by the character's country: 0 the Chinese, 1 the
    // European name), one per job type 1 .. 3.
    struct SJobInfo
    {
        const char*    pszIcon;
        const wchar_t* apszNameFormat[2];
    };
    const SJobInfo s_aJobs[3] =
    {
        { "interface\\ifcommon\\com_job_merchant.ddj",
          { L"UIIT_STT_CLASS_MERCHANT_%d", L"UIIT_STT_CLASS_EU_MERCHANT_%d" } },     // 0xDA3F10 / 0xDA3ED4
        { "interface\\ifcommon\\com_job_thief.ddj",
          { L"UIIT_STT_CLASS_THIEF_%d",    L"UIIT_STT_CLASS_EU_THIEF_%d" } },        // 0xDA3EA4 / 0xDA3E6C
        { "interface\\ifcommon\\com_job_hunter.ddj",
          { L"UIIT_STT_CLASS_HUNTER_%d",   L"UIIT_STT_CLASS_EU_HUNTER_%d" } },       // 0xDA3E38 / 0xDA3DD0
    };

    // The physical balance (%) of the strength wStrength at the highest level byMaxLevel.
    int PhysicalBalance(WORD wStrength, BYTE byMaxLevel)
    {
        const double dValue = (double)(wStrength + 2 * byMaxLevel + 14) * 100.0;
        const float  fBase  = (float)(((double)(byMaxLevel - 1) * 7.0 + 56.0) * 0.8571428656578064);
        return (int)(dValue / fBase);
    }

    // The magical balance (%) of the intellect wIntellect at the highest level byMaxLevel.
    int MagicalBalance(WORD wIntellect, BYTE byMaxLevel)
    {
        return (int)((double)wIntellect * 100.0 / ((double)(5 * (byMaxLevel + 7)) * 0.8));
    }

    // The job experience needed by job type byJobType (1 .. 3) at the record's level.
    int JobExpOfType(const SLevelRecord* pLevel, BYTE byJobType)
    {
        if ( byJobType == 1 )
            return pLevel->nJobExp_Trader;
        if ( byJobType == 2 )
            return pLevel->nJobExp_Robber;
        return pLevel->nJobExp_Hunter;
    }

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x6B8210
CIFPlayerInfo::CIFPlayerInfo()   // : CIFWnd() (0x654520)
    : m_pLevelText(NULL), m_pExpText(NULL), m_pExpMaxText(NULL), m_pStatPointsText(NULL),
      m_pCampRankText(NULL), m_pCampRow(NULL), m_pHpText(NULL), m_pStrengthText(NULL), m_pMpText(NULL),
      m_pIntellectText(NULL), m_pStrengthButton(NULL), m_pIntellectButton(NULL), m_pHpGauge(NULL),
      m_pMpGauge(NULL), m_pPhyAttackText(NULL), m_pPhyDefenseText(NULL), m_pPhyBalanceText(NULL),
      m_pHitRateText(NULL), m_pMagAttackText(NULL), m_pMagDefenseText(NULL), m_pMagBalanceText(NULL),
      m_pParryRateText(NULL), m_pJobAliasText(NULL), m_pJobIcon(NULL), m_pJobNameText(NULL),
      m_pJobGradeText(NULL), m_pJobExpText(NULL), m_pJobExpGauge(NULL)
{
}

// 0x6B82F0 (scalar deleting 0x6B84C0): ~CIFWnd (0x653720).
CIFPlayerInfo::~CIFPlayerInfo()
{
}

// 0x6B8450
CIFPlayerInfo* CIFPlayerInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPlayerInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPlayerInfo();
}

// 0x6B81C0
void CIFPlayerInfo::DestroyObject(CIFPlayerInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPlayerInfo();
        MemCacheFree(pObject);
    }
}

// 0x6B83F0
void CIFPlayerInfo::OnIncreaseStr()
{
    g_pCGInterface->SendStatIncrease(WND_PLAYER_INFO, STAT_STR, 0, 1);
}

// 0x6B8410
void CIFPlayerInfo::OnIncreaseInt()
{
    g_pCGInterface->SendStatIncrease(WND_PLAYER_INFO, STAT_INT, 0, 1);
}

// slot 0 (0x6B82E0)
void* CIFPlayerInfo::GetClassMetadataAddress()
{
    return &g_CIFPlayerInfoRuntimeClass;
}

// slot 1 (0x6B8440): the dword at record+0x0C (0xEEA7F4).
INT_PTR CIFPlayerInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPlayerInfoRuntimeClass.pParent;
}

// slot 3 (0x6B8200)
void* CIFPlayerInfo::GetSharedDispatchMetadata()
{
    return &g_CIFPlayerInfoMessageMap;
}

// slot 23 (0x6B8310): the start values of the gauges.
int CIFPlayerInfo::SetVisible(unsigned char bVisible)
{
    CICPlayer* pPlayer = g_pLocalPlayer;
    if ( bVisible && pPlayer && pPlayer->m_wStrength )
    {
        // The HP and MP ratios, as UpdateChildrenAndOrder sets them (the original divides the health by
        // ten times the strength / intellect).
        const DWORD dwHealth = (std::min)(pPlayer->GetClampedHealth(), pPlayer->m_dwMaxHealth);
        const DWORD dwMana = (std::min)(pPlayer->m_dwMana, pPlayer->m_dwMaxMana);
        m_pHpGauge->m_fTarget = pPlayer->m_dwMaxHealth ? (float)((double)dwHealth / (double)pPlayer->m_dwMaxHealth)
                                                       : 0.0f;
        m_pMpGauge->m_fTarget = pPlayer->m_dwMaxMana ? (float)((double)dwMana / (double)pPlayer->m_dwMaxMana) : 0.0f;
        m_pHpGauge->m_fCurrent = m_pHpGauge->m_fTarget;
        m_pMpGauge->m_fCurrent = m_pMpGauge->m_fTarget;
    }
    return CIFWnd::SetVisible(bVisible);
}

// slot 10 (0x6B84E0)
char CIFPlayerInfo::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pLevelText       = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pExpText         = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_EXP, true));
    m_pExpMaxText      = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_EXP_MAX, true));
    m_pStatPointsText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_STAT_POINTS, true));
    m_pCampRankText    = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_CAMP_RANK, true));
    m_pCampRow         = m_resource.FindValueByKey(CONTROL_CAMP_ROW, true);
    m_pHpText          = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_HP, true));
    m_pMpText          = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_MP, true));
    m_pStrengthText    = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_STR, true));
    m_pIntellectText   = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_INT, true));
    m_pPhyAttackText   = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PHY_ATTACK, true));
    m_pPhyDefenseText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PHY_DEFENSE, true));
    m_pPhyBalanceText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PHY_BALANCE, true));
    m_pHitRateText     = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_HIT_RATE, true));
    m_pMagAttackText   = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_MAG_ATTACK, true));
    m_pMagDefenseText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_MAG_DEFENSE, true));
    m_pMagBalanceText  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_MAG_BALANCE, true));
    m_pParryRateText   = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_PARRY_RATE, true));
    m_pJobAliasText    = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_JOB_ALIAS, true));
    m_pJobIcon         = m_resource.FindValueByKey(CONTROL_JOB_ICON, true);
    m_pJobNameText     = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_JOB_NAME, true));
    m_pJobGradeText    = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_JOB_GRADE, true));
    m_pJobExpText      = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_JOB_EXP, true));
    m_pJobExpGauge     = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_JOB_GAUGE, true));
    m_pIntellectButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_INT_BUTTON, true));
    m_pStrengthButton  = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_STR_BUTTON, true));
    m_pHpGauge         = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP_GAUGE, true));
    m_pMpGauge         = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_MP_GAUGE, true));

    m_pStrengthButton->SetDisabledTexture(LString(s_szPlusDisabled));
    m_pIntellectButton->SetDisabledTexture(LString(s_szPlusDisabled));

    m_pHpGauge->m_fCurrent = 0.0f;
    m_pMpGauge->m_fCurrent = 0.0f;
    m_pHpGauge->m_fTarget = 0.0f;
    m_pMpGauge->m_fTarget = 0.0f;
    m_pHpGauge->m_fEaseSpeed = 0.1f;
    m_pMpGauge->m_fEaseSpeed = 0.1f;

    const SCharacterDerivedStats* pStats = g_charDependentData.GetDerivedStats();
    m_pPhyAttackText->SetTextFormatted(L"%d ~ %d", pStats->dwValue00, pStats->dwValue04);            // 0xDA7B30
    m_pPhyDefenseText->SetTextFormatted(L"%d", pStats->GetPhysicalDefense());
    m_pPhyBalanceText->SetText(L"");
    m_pHitRateText->SetTextFormatted(L"%d", pStats->GetHitRate());
    m_pMagAttackText->SetTextFormatted(L"%d ~ %d", pStats->dwValue08, pStats->dwValue0C);
    m_pMagDefenseText->SetTextFormatted(L"%d", pStats->GetMagicalDefense());
    m_pMagBalanceText->SetText(L"");
    m_pParryRateText->SetTextFormatted(L"%d", pStats->GetParryRate());
    return 1;
}

// slot 12 (0x6B8910)
void CIFPlayerInfo::UpdateChildrenAndOrder()
{
    CICPlayer* pPlayer = g_pLocalPlayer;
    if ( !pPlayer || !pPlayer->m_dwMaxHealth || !IsVisible() )
        return;

    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(pPlayer->GetCharName().c_str());

    // The level, the experience and the stat points (set once with the formatted setter here, once
    // more with its alias below).
    const SLevelRecord* pLevel = g_GlobalDataManager.GetLevelData(pPlayer->m_byLevel);
    m_pLevelText->SetTextFormatted(Text(s_szLevelFormat), pPlayer->m_byLevel);
    m_pExpText->SetTextFormatted(L"%I64d", pPlayer->m_qwExpOffset);                                 // 0xE1800C
    m_pExpMaxText->SetTextFormatted(L"%I64d", pLevel->nExp_C);
    m_pStatPointsText->SetTextFormatted(L"%d", pPlayer->m_wStatPoints);

    // The training camp rank (the row shows unless the camp has no record of the player).
    bool bShowCampRow = true;
    if ( g_charDependentData.HasTrainingCamp() )
    {
        const STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByName(pPlayer->GetCharName());
        if ( pMember )
            m_pCampRankText->SetTextFormatted(L"%d", pMember->dwValue5C);
        else
            bShowCampRow = false;
    }
    else
    {
        m_pCampRankText->SetTextFormatted(Text(L"UIIT_STT_TC_CAMP_NOT_JOIN"));
    }
    if ( bShowCampRow )
        m_pCampRow->SetVisible(1);

    const bool bHasStatPoints = pPlayer->m_wStatPoints != 0;
    m_pStrengthButton->SetEnabled(bHasStatPoints);
    m_pIntellectButton->SetEnabled(bHasStatPoints);

    const DWORD dwHealth = (std::min)(pPlayer->GetClampedHealth(), pPlayer->m_dwMaxHealth);
    m_pHpGauge->m_fTarget = (float)((double)dwHealth / (double)pPlayer->m_dwMaxHealth);
    const DWORD dwMana = (std::min)(pPlayer->m_dwMana, pPlayer->m_dwMaxMana);
    m_pMpGauge->m_fTarget = (float)((double)dwMana / (double)pPlayer->m_dwMaxMana);

    const BYTE byLevel = pPlayer->m_byLevel;
    m_pLevelText->SetTextFormattedAlias(Text(s_szLevelFormat), byLevel);
    m_pExpText->SetTextFormattedAlias(L"%I64d", pPlayer->m_qwExpOffset);
    m_pExpMaxText->SetTextFormattedAlias(L"%I64d", g_GlobalDataManager.GetLevelData(byLevel)->nExp_C);
    m_pStatPointsText->SetTextFormattedAlias(L"%d", pPlayer->m_wStatPoints);
    if ( g_charDependentData.IsTrainingCampMaster(pPlayer->GetCharName()) )
    {
        const STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByName(pPlayer->GetCharName());
        if ( pMember )
            m_pCampRankText->SetTextFormattedAlias(L"%d", pMember->dwValue5C);
    }

    m_pHpText->SetTextFormattedAlias(L"%d / %d", (std::min)(pPlayer->GetClampedHealth(), pPlayer->m_dwMaxHealth),
                                     pPlayer->m_dwMaxHealth);                                      // 0xD92BA0
    m_pMpText->SetTextFormattedAlias(L"%d / %d", (std::min)(pPlayer->m_dwMana, pPlayer->m_dwMaxMana),
                                     pPlayer->m_dwMaxMana);
    m_pStrengthText->SetTextFormattedAlias(L"%d", pPlayer->m_wStrength);
    m_pIntellectText->SetTextFormattedAlias(L"%d", pPlayer->m_wIntellect);

    const SCharacterDerivedStats* pStats = g_charDependentData.GetDerivedStats();
    m_pPhyAttackText->SetTextFormattedAlias(L"%d ~ %d", pStats->dwValue00, pStats->dwValue04);
    m_pPhyDefenseText->SetTextFormattedAlias(L"%d", pStats->GetPhysicalDefense());
    m_pPhyBalanceText->SetTextFormattedAlias(L"%d %%",
        (std::min)(PhysicalBalance(pPlayer->m_wStrength, pPlayer->GetMaxLevel()), BALANCE_CAP));    // 0xDA7C40
    m_pHitRateText->SetTextFormattedAlias(L"%d", pStats->GetHitRate());
    m_pMagAttackText->SetTextFormattedAlias(L"%d ~ %d", pStats->dwValue08, pStats->dwValue0C);
    m_pMagDefenseText->SetTextFormattedAlias(L"%d", pStats->GetMagicalDefense());
    m_pMagBalanceText->SetTextFormattedAlias(L"%d %%",
        (std::min)(MagicalBalance(pPlayer->m_wIntellect, pPlayer->GetMaxLevel()), BALANCE_CAP));
    m_pParryRateText->SetTextFormattedAlias(L"%d", pStats->GetParryRate());

    // The job alias ("<none>" without one).
    const LWString strAlias = pPlayer->GetJobAlias();
    if ( strAlias.empty() )
        m_pJobAliasText->SetText(FormatToStaticWString(L"<%s>", Text(s_szNoneKey)));
    else
        m_pJobAliasText->SetText(strAlias.c_str());

    // The job: none, or its picture, name, grade and experience.
    const BYTE byJobType = pPlayer->GetJobType();
    if ( !byJobType )
    {
        m_pJobIcon->SetPrimaryTextureName(LString(), 0, 0);
        m_pJobNameText->SetText(FormatToStaticWString(L"<%s>", Text(s_szNoneKey)));
        m_pJobGradeText->SetText(L"");
        m_pJobExpGauge->m_fTarget = 0.0f;
        m_pJobExpGauge->m_fCurrent = 0.0f;
        m_pJobExpText->SetText(L"0%");
        return;
    }
    if ( byJobType > 3 )
        return;

    const SJobInfo& job = s_aJobs[byJobType - 1];
    const SLevelRecord* pJobLevel = g_GlobalDataManager.GetLevelData(pPlayer->GetJobLevel());
    m_pJobIcon->SetPrimaryTextureName(LString(job.pszIcon), 0, 0);
    const int nJobExpNeeded = JobExpOfType(pJobLevel, byJobType);
    wchar_t szNameKey[256] = L"";   // empty for a country other than 0 / 1
    const BYTE byCountry = pPlayer->GetEffectiveReferenceData()->byCountry;
    if ( byCountry <= 1 )
        swprintf_s(szNameKey, 256, job.apszNameFormat[byCountry], pPlayer->GetJobLevel());
    m_pJobNameText->SetText(Text(szNameKey));
    m_pJobGradeText->SetText(FormatToStaticWString(L"%d %s", pPlayer->GetJobLevel(), Text(s_szGradeKey)));   // 0xD955A4

    if ( nJobExpNeeded != -1 )
    {
        m_pJobExpGauge->m_fCurrent = (float)((double)pPlayer->GetJobData0() / (double)(DWORD)nJobExpNeeded);
        m_pJobExpGauge->m_fTarget = m_pJobExpGauge->m_fCurrent;
        m_pJobExpText->SetText(FormatToStaticWString(L"%d%% (%d)", (int)(m_pJobExpGauge->m_fCurrent * 100.0),
                                                     pPlayer->GetJobData0()));                       // 0xDA7BA0
        return;
    }
    m_pJobExpGauge->m_fTarget = 1.0f;
    m_pJobExpGauge->m_fCurrent = 1.0f;
    m_pJobExpText->SetText(L"100%");
}
