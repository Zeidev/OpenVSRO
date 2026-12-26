#include "CIFPrevJobInfo.h"
#include "CIFGauge.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGame.h"                              // g_Game.m_settings
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the job experience per level
#include "Data/LevelData.h"                     // SLevelRecord
#include "Data/SObjectDefinition.h"             // byCountry
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBA94 (registration call 0xD70470): "CIFPrevJobInfo", sizeof 0x7BC, base CIFMainFrame.
SGWndRuntimeClass g_CIFPrevJobInfoRuntimeClass("CIFPrevJobInfo", CIFPrevJobInfo::CreateObject,
                                               CIFPrevJobInfo::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                               sizeof(CIFPrevJobInfo), 0);

// 0xDB5704: the CIFPrevJobInfo message map (OnConfirm 0x74D820), walked by the dispatcher.
BEGIN_MSGMAP(CIFPrevJobInfo, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CIFPrevJobInfo::OnConfirm)   // 0x74D820
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifprevjobinfo.txt";

    const BYTE  COUNTRY_CHINESE   = 0;
    const BYTE  COUNTRY_EUROPEAN  = 1;
    const BYTE  MAX_JOB_LEVEL     = 7;          // and above: a full gauge

    const wchar_t* const s_szGradeFormat   = L"%d %s";             // 0xD955A4
    const wchar_t* const s_szGradeKey      = L"UIIT_STT_GRADE";    // 0xDA1DF8
    const wchar_t* const s_szPercentFormat = L"%d%% (%d)";         // 0xDA7BA0
    const wchar_t* const s_szFullPercent   = L"100%";              // 0xDB5824 holds "100%%" (not formatted)

    // The controls and texts of one job row.
    struct SJobRow
    {
        int             nGradeControl;      // "<level> grade"
        int             nClassControl;      // the class name
        int             nPercentControl;    // "<percent>% (<exp>)"
        int             nGaugeControl;      // CIFGauge
        const wchar_t*  pszChineseClass;    // the class name keys ("%d": the level)
        const wchar_t*  pszEuropeanClass;
    };
    const SJobRow s_rowTrader = { 25, 30, 50, 45, L"UIIT_STT_CLASS_MERCHANT_%d", L"UIIT_STT_CLASS_EU_MERCHANT_%d" };   // 0xDA3F10 / 0xDA3ED4
    const SJobRow s_rowHunter = { 26, 31, 51, 46, L"UIIT_STT_CLASS_HUNTER_%d",   L"UIIT_STT_CLASS_EU_HUNTER_%d" };     // 0xDA3E38 / 0xDA3DD0
    const SJobRow s_rowThief  = { 27, 32, 52, 47, L"UIIT_STT_CLASS_THIEF_%d",    L"UIIT_STT_CLASS_EU_THIEF_%d" };      // 0xDA3EA4 / 0xDA3E6C

    // The thief row's other controls (frame pieces), shown with it.
    const int s_anThiefRowExtras[3] = { 12, 17, 22 };

    // The job experience of a level of the row's job.
    typedef int (*JobExpOfLevel)(const SLevelRecord* pLevel);
    int TraderExp(const SLevelRecord* pLevel) { return pLevel->nJobExp_Trader; }
    int HunterExp(const SLevelRecord* pLevel) { return pLevel->nJobExp_Hunter; }
    int ThiefExp(const SLevelRecord* pLevel)  { return pLevel->nJobExp_Robber; }
}

// One job row: the grade, the class name of the player's country, the percent and the gauge.
static void ShowJobRow(CInterfaceResource& resource, const SJobRow& row, BYTE byLevel, DWORD dwExp,
                       JobExpOfLevel pfnLevelExp)
{
    CIFWnd* pGrade   = resource.FindValueByKey(row.nGradeControl, true);
    CIFWnd* pClass   = resource.FindValueByKey(row.nClassControl, true);
    CIFWnd* pPercent = resource.FindValueByKey(row.nPercentControl, true);
    CIFGauge* pGauge = static_cast<CIFGauge*>(resource.FindValueByKey(row.nGaugeControl, true));

    pGrade->SetText(FormatToStaticWString(s_szGradeFormat, byLevel, g_TextStringManager.GetText(s_szGradeKey)->c_str()));

    // The original leaves the key buffer as it was for a country other than the two.
    wchar_t szClassKey[256] = { 0 };
    const BYTE byCountry = g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;
    if ( byCountry == COUNTRY_CHINESE )
        swprintf_s(szClassKey, 256, row.pszChineseClass, byLevel);
    else if ( byCountry == COUNTRY_EUROPEAN )
        swprintf_s(szClassKey, 256, row.pszEuropeanClass, byLevel);
    pClass->SetText(g_TextStringManager.GetText(szClassKey)->c_str());

    if ( byLevel >= MAX_JOB_LEVEL )
    {
        pPercent->SetText(s_szFullPercent);
        pGauge->m_fTarget  = 1.0f;
        pGauge->m_fCurrent = 1.0f;
        return;
    }
    const SLevelRecord* pLevel = g_GlobalDataManager.GetLevelData(byLevel);
    const float fExp = (float)dwExp;
    const float fRatio = (float)(fExp / (double)(unsigned int)pfnLevelExp(pLevel));
    pPercent->SetText(FormatToStaticWString(s_szPercentFormat, (int)(fRatio * 100.0), dwExp));
    pGauge->m_fCurrent = fRatio;
    pGauge->m_fTarget  = fRatio;
}

// 0x74D7B0
CIFPrevJobInfo::CIFPrevJobInfo()   // : CIFMainFrame() (0x816F20)
{
}

// 0x74D7E0 (scalar deleting 0x74D8C0, CTextBoard thunk 0x74D830)
CIFPrevJobInfo::~CIFPrevJobInfo()
{
    // ~CIFMainFrame (0x816F60) - implicit.
}

// 0x74D850
CIFPrevJobInfo* CIFPrevJobInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPrevJobInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPrevJobInfo();
}

// 0x74D780
void CIFPrevJobInfo::DestroyObject(CIFPrevJobInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPrevJobInfo();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x74D7D0)
void* CIFPrevJobInfo::GetClassMetadataAddress()
{
    return &g_CIFPrevJobInfoRuntimeClass;
}

// slot 1 (0x74D840): the dword at record+0x0C (0xEEBAA0).
INT_PTR CIFPrevJobInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPrevJobInfoRuntimeClass.pParent;
}

// slot 3 (0x74D7A0)
void* CIFPrevJobInfo::GetSharedDispatchMetadata()
{
    return &g_CIFPrevJobInfoMessageMap;
}

// slot 10 (0x74DFB0)
char CIFPrevJobInfo::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// slot 43 (0x74D800)
char CIFPrevJobInfo::CloseWindow()
{
    g_pCGInterface->TogglePrevJobInfoWnd(0, 0, 0, 0, 0, 0, 0);
    return 1;
}

// 0x74D820
void CIFPrevJobInfo::OnConfirm()
{
    CloseWindow();
}

// 0x74D8E0
void CIFPrevJobInfo::SetJobProgress(BYTE byTraderLevel, DWORD dwTraderExp, BYTE byHunterLevel, DWORD dwHunterExp,
                                    BYTE byThiefLevel, DWORD dwThiefExp)
{
    ShowJobRow(m_resource, s_rowTrader, byTraderLevel, dwTraderExp, TraderExp);
    ShowJobRow(m_resource, s_rowHunter, byHunterLevel, dwHunterExp, HunterExp);

    // The thief row only with the client option.
    const BYTE bShowThief = g_Game.m_settings.byLoginOption12D ? 1 : 0;
    for ( int i = 0; i < 3; ++i )
        m_resource.FindValueByKey(s_anThiefRowExtras[i], true)->SetVisible(bShowThief);
    m_resource.FindValueByKey(s_rowThief.nGradeControl, true)->SetVisible(bShowThief);
    m_resource.FindValueByKey(s_rowThief.nClassControl, true)->SetVisible(bShowThief);
    m_resource.FindValueByKey(s_rowThief.nPercentControl, true)->SetVisible(bShowThief);
    m_resource.FindValueByKey(s_rowThief.nGaugeControl, true)->SetVisible(bShowThief);
    if ( bShowThief )
        ShowJobRow(m_resource, s_rowThief, byThiefLevel, dwThiefExp, ThiefExp);
}
