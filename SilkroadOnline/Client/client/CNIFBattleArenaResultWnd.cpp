#include "CNIFBattleArenaResultWnd.h"
#include "CIFNumberWnd.h"                     // the score digits, g_CIFNumberWndRuntimeClass
#include "CNIFStatic.h"
#include "CIFWnd.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE80F0: "CNIFBattleArenaResultWnd", sizeof 0x7A8, base CNIFMainFrame (registered at 0xD664B0).
SGWndRuntimeClass g_CNIFBattleArenaResultWndRuntimeClass("CNIFBattleArenaResultWnd",
                                                         CNIFBattleArenaResultWnd::CreateObject,
                                                         CNIFBattleArenaResultWnd::DestroyObject,
                                                         &g_CNIFMainFrameRuntimeClass,
                                                         sizeof(CNIFBattleArenaResultWnd), 0);

// 0xD8CE9C: the CNIFBattleArenaResultWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFBattleArenaResultWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBattleArenaResultWnd::OnBindControls)    // 0x5834C0
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFBattleArenaResultWnd::OnKeyDown)   // 0x5832A0
END_MSGMAP()


namespace
{
    const char kWinTexture[]        = "interface\\guild\\gil_win.ddj";
    const char kLoseTexture[]       = "interface\\guild\\gil_lose.ddj";
    const char kDrawTexture[]       = "interface\\guild\\gil_draw.ddj";
    const char kCountTexture[]      = "interface\\guild\\gil_count.ddj";
    const char kDigitPrefix[]       = "interface\\guild\\gil_count_";
    const char kDragonTeamTexture[] = "interface\\guild\\gil_arena_dragon_team.ddj";
    const char kTigerTeamTexture[]  = "interface\\guild\\gil_arena_tiger_team.ddj";
}

// 0x583180
CNIFBattleArenaResultWnd::CNIFBattleArenaResultWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_pDragonNumber(NULL),
      m_pTigerNumber(NULL)
{
}

// 0x5831C0: the digit windows are scheduled for deletion; then ~CNIFMainFrame (0x479A30).
CNIFBattleArenaResultWnd::~CNIFBattleArenaResultWnd()
{
    if ( m_pDragonNumber )
        CGWnd::ScheduleWindowDelete(m_pDragonNumber);
    if ( m_pTigerNumber )
        CGWnd::ScheduleWindowDelete(m_pTigerNumber);
}

// 0x583300
CNIFBattleArenaResultWnd* CNIFBattleArenaResultWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBattleArenaResultWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBattleArenaResultWnd();
}

// 0x583150
void CNIFBattleArenaResultWnd::DestroyObject(CNIFBattleArenaResultWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBattleArenaResultWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5831B0)
void* CNIFBattleArenaResultWnd::GetClassMetadataAddress()
{
    return &g_CNIFBattleArenaResultWndRuntimeClass;
}

// slot 1 (0x5832F0): the dword at record+0x0C (0xEE80FC).
INT_PTR CNIFBattleArenaResultWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFBattleArenaResultWndRuntimeClass.pParent;
}

// slot 3 (0x583170)
void* CNIFBattleArenaResultWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFBattleArenaResultWndMessageMap;
}

// slot 10 (0x583250)
char CNIFBattleArenaResultWnd::OnCreate(int nParam)
{
    CNIFMainFrame::OnCreate(nParam);
    return 1;
}

// slot 43 (0x5832C0)
char CNIFBattleArenaResultWnd::CloseWindow()
{
    g_NInterfaceResource.RemoveInterface(NIF_BATTLE_ARENA_RESULT);
    return 1;
}

// 0x5832A0
int CNIFBattleArenaResultWnd::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    CloseWindow();
    return 1;
}

// 0x583260
void CNIFBattleArenaResultWnd::SetScores(int nDragonScore, int nTigerScore)
{
    m_nDragonScore = nDragonScore;
    m_nTigerScore  = nTigerScore;
    m_pDragonNumber->SetNumber(nDragonScore);
    m_pTigerNumber->SetNumber(nTigerScore);
}

// 0x583390
void CNIFBattleArenaResultWnd::SetRewardSummary(BYTE byHonorMedals, int nSkillPoints)
{
    CNIFStatic* pHonorMedals = static_cast<CNIFStatic*>(FindChildById(CONTROL_HONOR_MEDALS));
    pHonorMedals->SetLayoutValue1(0);
    pHonorMedals->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_MSG_ARENA_RESULT_WINDOW_HONORMEDAL")->c_str(),
                                   byHonorMedals);
    CNIFStatic* pSkillPoints = static_cast<CNIFStatic*>(FindChildById(CONTROL_SKILL_POINTS));
    pSkillPoints->SetLayoutValue1(0);
    pSkillPoints->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_MSG_ARENA_RESULT_WINDOW_SKILLPOINT")->c_str(),
                                   nSkillPoints);
}

// 0x5834C0
int CNIFBattleArenaResultWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    MoveTo(GetCurrentDisplayConfig()->nScreenWidth / 2 - HALF_WIDTH,
           GetCurrentDisplayConfig()->nScreenHeight / 2 - HALF_HEIGHT);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_RESULT))->SetPrimaryTextureName(LString(kDrawTexture), 0, 0);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COUNT_IMAGE))->SetPrimaryTextureName(LString(kCountTexture), 0, 0);

    RECT rcDigits;
    SetRect(&rcDigits, 0, 0, DIGIT_WIDTH, DIGIT_HEIGHT);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_DRAGON_EMBLEM))->SetPrimaryTextureName(LString(kDragonTeamTexture), 0, 0);
    m_pDragonNumber = static_cast<CIFNumberWnd*>(CGWnd::CreateWnd(static_cast<CGWnd*>(FindChildById(CONTROL_DRAGON_NUMBER_HOST)),
                                                            &g_CIFNumberWndRuntimeClass, &rcDigits,
                                                            CONTROL_DRAGON_NUMBER, 0));
    const LString strDigitPrefix(kDigitPrefix);
    m_pDragonNumber->ConfigureDigits(&strDigitPrefix, DIGIT_WIDTH, DIGIT_HEIGHT, 0, 0, 0);
    m_pDragonNumber->SetNumber(0);

    static_cast<CNIFWnd*>(FindChildById(CONTROL_TIGER_EMBLEM))->SetPrimaryTextureName(LString(kTigerTeamTexture), 0, 0);
    m_pTigerNumber = static_cast<CIFNumberWnd*>(CGWnd::CreateWnd(static_cast<CGWnd*>(FindChildById(CONTROL_TIGER_NUMBER_HOST)),
                                                           &g_CIFNumberWndRuntimeClass, &rcDigits,
                                                           CONTROL_TIGER_NUMBER, 0));
    m_pTigerNumber->ConfigureDigits(&strDigitPrefix, DIGIT_WIDTH, DIGIT_HEIGHT, 0, 0, 1);
    m_pTigerNumber->SetNumber(0);
    return 1;
}

// 0x583770
void CNIFBattleArenaResultWnd::SetMatchResult(BYTE byResult)
{
    const char* pszTexture;
    if ( byResult == RESULT_WIN )
        pszTexture = kWinTexture;
    else if ( byResult == RESULT_LOSE )
        pszTexture = kLoseTexture;
    else if ( byResult == RESULT_DRAW )
        pszTexture = kDrawTexture;
    else
        return;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_RESULT))->SetPrimaryTextureName(LString(pszTexture), 0, 0);
}
