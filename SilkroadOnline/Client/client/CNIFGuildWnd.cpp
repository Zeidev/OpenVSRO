#include "CNIFGuildWnd.h"
#include "CGuildManager.h"
#include "CNIFGuildUserSlot.h"
#include "CNIFGuildNotifyView.h"
#include "CNIFGuildNotifySlot.h"
#include "CNIFGuildGrantPow.h"
#include "CNIFAllianceGuild.h"
#include "CNIFHostileGuild.h"
#include "CNIFGuildWar.h"
#include "CNIFLetter.h"
#include "CNIFButton.h"
#include "CNIFTabButton.h"
#include "CNIFGauge.h"
#include "CNIFStatic.h"
#include "CNIFScrollBar.h"
#include "CNGFontTexture.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CIFFrame.h"
#include "CIF_NPCWindow.h"                      // the NPC window (30) and its talk panel
#include "CIF_NPCTalk.h"
#include "CIFMessageBox.h"                      // g_CIFMessageBoxRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface
#include "CMessageBoxManager.h"
#include "CGame.h"                              // m_pStringCheck, GetCurrentDisplayConfig
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "SDisplayConfig.h"
#include "CCharacterDependentData.h"            // g_charDependentData, GetKindredIconPath
#include "SGuildInfo.h"
#include "SGuildMember.h"
#include "SAllianceGuild.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CTextStringManager.h"                 // g_TextStringManager
#include "WStringFromQuotedLine.h"
#include "StringConvert.h"                      // MultiToWide / WideToLString
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIFGuildPositionGrant.h"
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8750: "CNIFGuildWnd", sizeof 0x840, base CNIFMainFrame (registered at 0xD67CF0).
SGWndRuntimeClass g_CNIFGuildWndRuntimeClass("CNIFGuildWnd", CNIFGuildWnd::CreateObject,
                                             CNIFGuildWnd::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                             sizeof(CNIFGuildWnd), 0);

// 0xD92350: the CNIFGuildWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFGuildWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFGuildWnd::OnKeyDown)       // 0x5B3CC0
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildWnd::OnBindControls)        // 0x5B57C0
    MSGMAP_ENTRY(0x1, 0x0, 220, 220, MSGSIG_V, CNIFGuildWnd::ShowGuildView)                      // 0x5B48E0
    MSGMAP_ENTRY(0x1, 0x0, 221, 221, MSGSIG_V, CNIFGuildWnd::ShowCommunityView)                  // 0x5B4930
    MSGMAP_ENTRY(0x1, 0x0, 37, 37, MSGSIG_V, CNIFGuildWnd::OnMemberButtonClicked)                // 0x5B63E0
    MSGMAP_ENTRY(0x1, 0x0, 38, 38, MSGSIG_V, CNIFGuildWnd::OnMemberButtonClicked)                // 0x5B63E0
    MSGMAP_ENTRY(0x1, 0x0, 39, 39, MSGSIG_V, CNIFGuildWnd::OnMemberButtonClicked)                // 0x5B63E0
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CNIFGuildWnd::OnMemberButtonClicked)                // 0x5B63E0
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CNIFGuildWnd::OnMemberButtonClicked)                // 0x5B63E0
    MSGMAP_ENTRY(0x1, 0x0, 400, 400, MSGSIG_V, CNIFGuildWnd::OnSortButtonClicked)                // 0x5BAAE0
    MSGMAP_ENTRY(0x1, 0x0, 401, 401, MSGSIG_V, CNIFGuildWnd::OnSortButtonClicked)                // 0x5BAAE0
    MSGMAP_ENTRY(0x1, 0x0, 402, 402, MSGSIG_V, CNIFGuildWnd::OnSortButtonClicked)                // 0x5BAAE0
    MSGMAP_ENTRY(0x1, 0x0, 403, 403, MSGSIG_V, CNIFGuildWnd::OnSortButtonClicked)                // 0x5BAAE0
    MSGMAP_ENTRY(0x1, 0x0, 23, 23, MSGSIG_V, CNIFGuildWnd::OnNameColumnClicked)                  // 0x5BA970
    MSGMAP_ENTRY(0x1, 0x0, 250, 250, MSGSIG_V, CNIFGuildWnd::OpenGuildPointUpWnd)                // 0x5B68A0
    MSGMAP_ENTRY(0x1, 0x0, 81, 81, MSGSIG_V, CNIFGuildWnd::OpenNoticeWriteWnd)                   // 0x5B3CB0
    MSGMAP_ENTRY(0x2, 0x1, 21, 21, MSGSIG_V_MESSAGE_HWND, CNIFGuildWnd::OnScrollChanged)         // 0x5B8720
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildWnd::OnNicknameBoxResult)   // 0x5B69B0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildWnd::OnExpelBoxResult)      // 0x5B4630
END_MSGMAP()

// --- unported callees ---
// The guild dialogs created by the member buttons.
extern SGWndRuntimeClass g_CIFGuildPointUpRuntimeClass;        // 0x00EEB388 CIFGuildPointUp (CIFFrame, 0x7C8)
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters

namespace
{
    const char s_szSourceFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\NIFGuildWnd.cpp";

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // 0xD92388: the member cap of each guild level (1..5); index 0 is never used (the original's
    // table starts one dword earlier, on 0xCECECECE padding).
    const int kMemberCapByLevel[6] = { 0, 15, 20, 25, 35, 50 };
    // 0xD92398: the guild points of the next level (level 5 is the last: 0).
    const DWORD kLevelUpPointsByLevel[6] = { 50, 5400, 50400, 135000, 378000, 0 };
    enum { MAX_GUILD_LEVEL = 5 };

    // The member buttons (m_apMemberButton, controls 37..41).
    enum
    {
        BUTTON_INVITE         = 0,
        BUTTON_GRANT_POWER    = 1,
        BUTTON_EXPEL          = 2,
        BUTTON_NICKNAME       = 3,
        BUTTON_POSITION_GRANT = 4,
    };
    // SGuildMember::dwGrantRights bits that enable them.
    enum
    {
        RIGHT_INVITE       = 0x01,
        RIGHT_EXPEL        = 0x02,
        RIGHT_NICKNAME     = 0x04,
        RIGHT_NOTICE       = 0x10,
        RIGHT_GRANT_POWER  = 0x10000000,
    };
    enum { NICKNAME_MIN_GUILD_LEVEL = 4 };

    // OnGuildUpdate flags.
    enum
    {
        GUILD_UPDATE_NAME    = 0x02,
        GUILD_UPDATE_LEVEL   = 0x04,
        GUILD_UPDATE_POINTS  = 0x08,
        GUILD_UPDATE_NOTICE  = 0x10,
        GUILD_UPDATE_FLAGS   = 0x40,
    };
    // OnMemberUpdate flags.
    enum
    {
        MEMBER_UPDATE_LEVEL     = 0x01,
        MEMBER_UPDATE_STATUS    = 0x02,
        MEMBER_UPDATE_POSITION  = 0x04,
        MEMBER_UPDATE_POINTS    = 0x08,
        MEMBER_UPDATE_RIGHTS    = 0x10,
        MEMBER_UPDATE_NAME      = 0x20,
        MEMBER_UPDATE_AUTHORITY = 0x40,
    };
    enum { MEMBER_ONLINE = 0 };
    enum { POSITION_MASTER = 0 };
    // The NPC talk menu that a guild master change refreshes.
    // CMessageBoxManager type of the nickname confirmation.
    enum { MSGBOX_TYPE_GUILD_NICKNAME = 23 };
    // The member's fortress role (SGuildMember::byAuthority) and its title text.
    struct SAuthorityTitle { BYTE byAuthority; const wchar_t* pszKey; };
    const SAuthorityTitle kAuthorityTitles[] =
    {
        { 0x01, L"UIIT_STT_FORT_GUILD_COMMANDER" },
        { 0x02, L"UIIT_STT_FORT_GUILD_SUBCOMMANDER" },
        { 0x04, L"UIIT_STT_FORT_GUILD_BATTLEMANAGER" },
        { 0x08, L"UIIT_STT_FORT_GUILD_PRODUCTMANAGER" },
        { 0x10, L"UIIT_STT_FORT_GUILD_TRAINERMANAGER" },
        { 0x20, L"UIIT_STT_FORT_GUILD_ENGINEER" },
    };

    const char* const kFrameTexturePath = "interface\\messagebox\\msgbox2_window_";

    // The guild point progress (dwPoints of the level's next-level points), as the gauge fill.
    // Level 5 divides by 0 (an infinite fill, replaced by 0 afterwards by the callers).
    float GetLevelUpRatio(DWORD dwPoints, BYTE byLevel)
    {
        return (float)((double)dwPoints / (double)kLevelUpPointsByLevel[byLevel]);
    }

    // A message-box framed dialog of class pClass (control nControlId under pParent).
    CIFFrame* CreateFramedDialog(CNIFWnd* pParent, SGWndRuntimeClass* pClass, RECT* pRect, int nControlId)
    {
        CIFFrame* pDialog = static_cast<CIFFrame*>(CGWnd::CreateWnd(pParent, pClass, pRect, nControlId, 0));
        pDialog->LoadFrameTextures(LString(kFrameTexturePath));
        return pDialog;
    }

    // Centre pDialog on the screen, bring it to the front and show it.
    void ShowCentred(CIFFrame* pDialog)
    {
        const int nCenterX = GetCurrentDisplayConfig()->nScreenWidth / 2;
        const int nCenterY = GetCurrentDisplayConfig()->nScreenHeight / 2;
        SIZE size;
        pDialog->GetSize(&size);
        pDialog->MoveTo(nCenterX - size.cx / 2, nCenterY - size.cy / 2);
        pDialog->RequestTailReorder();
        pDialog->SetVisible(1);
    }
}

// 0x5B91D0
CNIFGuildWnd::CNIFGuildWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_nTab(0),
      m_dwSelectedMemberId(0),
      m_bySortMode(SORT_BY_POSITION),
      m_byNameColumn(NAME_COLUMN_NAME),
      m_by7A2(1),
      m_byNameColumnCycle(0),
      m_pCommunityView(NULL),
      m_pScrollBar(NULL),
      m_pMsgBox(NULL)
{
}

// 0x5B56B0: the containers free themselves; then ~CNIFMainFrame (0x479A30).
CNIFGuildWnd::~CNIFGuildWnd()
{
}

// 0x5B9580
CNIFGuildWnd* CNIFGuildWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildWnd();
}

// 0x5B3AA0
void CNIFGuildWnd::DestroyObject(CNIFGuildWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5B5790)
void* CNIFGuildWnd::GetClassMetadataAddress()
{
    return &g_CNIFGuildWndRuntimeClass;
}

// slot 1 (0x5B57B0): the dword at record+0x0C (0xEE875C).
INT_PTR CNIFGuildWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildWndRuntimeClass.pParent;
}

// slot 3 (0x5B3B50)
void* CNIFGuildWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildWndMessageMap;
}

// --- page helpers ---------------------------------------------------------------------------

// 0x5B3C30
CNIFAllianceGuild* CNIFGuildWnd::GetAllianceGuildWnd()
{
    CNIFWnd* pTab = static_cast<CNIFWnd*>(FindChildById(CONTROL_ALLIANCE_TAB));
    return static_cast<CNIFAllianceGuild*>(pTab->FindChildById(CONTROL_ALLIANCE_PAGE));
}

// 0x5B3C50
CNIFHostileGuild* CNIFGuildWnd::GetHostileGuildWnd()
{
    CNIFWnd* pTab = static_cast<CNIFWnd*>(FindChildById(CONTROL_ALLIANCE_TAB));
    return static_cast<CNIFHostileGuild*>(pTab->FindChildById(CONTROL_HOSTILE_PAGE));
}

// 0x5B3C70
CNIFGuildWar* CNIFGuildWnd::GetGuildWarWnd()
{
    return static_cast<CNIFGuildWar*>(FindChildById(CONTROL_WAR_PAGE));
}

// 0x5B3BA0
void CNIFGuildWnd::ShowGuildPages(BYTE bShow)
{
    static_cast<CNIFWnd*>(FindChildById(CONTROL_ALLIANCE_TAB))->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_WAR_PAGE))->SetVisible(bShow);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->SetVisible(bShow);
    if ( bShow )
    {
        static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_GUILD))->SetActive(1);
        static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_RESPECT))->SetActive(0);
        static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_WAR))->SetActive(0);
    }
}

// 0x5B3C80
void CNIFGuildWnd::ShowGuildNotice(BYTE bShow)
{
    m_pNotifyView->SetVisible(bShow);
    m_pNotifyView->RequestTailReorder();
}

// 0x5B3CB0
void CNIFGuildWnd::OpenNoticeWriteWnd()
{
    g_pCGInterface->ToggleGuildNotifyWriteWnd(1, 1);
}

// 0x5B3CC0
int CNIFGuildWnd::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    // Control 700 under 177 is the letter window (0x58EEA0, inline).
    CNIFWnd* pLetterTab = static_cast<CNIFWnd*>(FindChildById(177));
    CNIFLetter* pLetter = static_cast<CNIFLetter*>(pLetterTab->FindChildById(700));
    if ( pLetter->IsDetailVisible() )
        pLetter->ShowDetail(0);
    else
        CloseWindow();
    return 1;
}

// 0x5B3D30
void CNIFGuildWnd::DestroyMsgBox()
{
    if ( m_pMsgBox )
    {
        CGWnd::ScheduleWindowDelete(m_pMsgBox);
        m_pMsgBox = NULL;
    }
}

// 0x5B4630: the original ignores pBox (m_pMsgBox is the box).
int CNIFGuildWnd::OnExpelBoxResult(CIFMessageBox* /*pBox*/, int nResult)
{
    if ( nResult == 1 )
        g_InterfaceNetSender.SendGuildExpel(m_dwSelectedMemberId);
    DestroyMsgBox();
    return 1;
}

// 0x5B48E0
void CNIFGuildWnd::ShowGuildView()
{
    m_pCommunityView->SetVisible(0);
    SetText(Text(L"UIIT_STT_GUILDVIEW"));
}

// 0x5B4930
void CNIFGuildWnd::ShowCommunityView()
{
    m_pCommunityView->SetVisible(1);
    SetText(Text(L"UIIT_STT_COMMUNITY"));
}

// 0x5B4980
void CNIFGuildWnd::ToggleGuildWindow()
{
    if ( IsVisible() )
    {
        ShowGuildView();
        SetVisible(0);
    }
    else
    {
        ShowGuildView();
        SetVisible(1);
    }
}

// 0x5B49C0
void CNIFGuildWnd::ToggleCommunityWindow()
{
    if ( IsVisible() )
    {
        ShowCommunityView();
        SetVisible(0);
    }
    else
    {
        ShowCommunityView();
        SetVisible(1);
    }
}

// slot 43 (0x5B4CC0)
char CNIFGuildWnd::CloseWindow()
{
    ShowGuildView();
    SetVisible(0);
    return 1;
}

// 0x5B5150
void CNIFGuildWnd::RefreshMemberButtons()
{
    CNIFWnd* pGrantPow = static_cast<CNIFWnd*>(
        static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_GRANT_POW));
    if ( pGrantPow->IsVisible() )
    {
        ShowMemberButtons(0);
        return;
    }

    for ( int i = 0; i < MEMBER_BUTTON_COUNT; ++i )
    {
        if ( m_nTab == TAB_GUILD )
        {
            m_apMemberButton[i]->SetVisible(1);
            m_apMemberButton[i]->SetEnabled(false);
        }
        else
        {
            m_apMemberButton[i]->SetVisible(0);
        }
    }
    m_pNoticeWriteButton->SetEnabled(false);

    const bool bInGuild = g_charDependentData.IsGuildByte04Set();
    bool  bMaster = false;
    DWORD dwRights = 0;
    if ( bInGuild && g_charDependentData.FindGuildMemberByName(g_pLocalPlayer->GetCharName()) )
    {
        dwRights = g_charDependentData.FindGuildMemberByName(g_pLocalPlayer->GetCharName())->dwGrantRights;
        bMaster = g_charDependentData.IsGuildMaster(g_pLocalPlayer->GetCharName());
    }

    if ( m_nTab == TAB_GUILD )
    {
        if ( dwRights & RIGHT_INVITE )
            m_apMemberButton[BUTTON_INVITE]->SetEnabled(true);
        if ( dwRights & RIGHT_EXPEL )
            m_apMemberButton[BUTTON_EXPEL]->SetEnabled(true);
        if ( dwRights & RIGHT_NICKNAME )
            m_apMemberButton[BUTTON_NICKNAME]->SetEnabled(true);
        if ( dwRights & RIGHT_GRANT_POWER )
            m_apMemberButton[BUTTON_GRANT_POWER]->SetEnabled(true);
        if ( bInGuild )
        {
            if ( bMaster )
            {
                m_apMemberButton[BUTTON_GRANT_POWER]->SetText(Text(L"UIIT_CTL_GUILD_UNION_CHAT_GRANT"));
                m_apMemberButton[BUTTON_GRANT_POWER]->SetEnabled(true);
                m_apMemberButton[BUTTON_NICKNAME]->SetEnabled(
                    g_charDependentData.GetGuild()->byLevel >= NICKNAME_MIN_GUILD_LEVEL);
                m_apMemberButton[BUTTON_POSITION_GRANT]->SetEnabled(true);
            }
            else
            {
                m_apMemberButton[BUTTON_GRANT_POWER]->SetText(Text(L"UIIT_CTL_GUILD_UNION_CHAT_CONFIRM"));
                m_apMemberButton[BUTTON_GRANT_POWER]->SetEnabled(true);
                m_apMemberButton[BUTTON_NICKNAME]->SetEnabled(false);
            }
        }
    }
    if ( dwRights & RIGHT_NOTICE )
        m_pNoticeWriteButton->SetEnabled(true);
}

// 0x5B5460
void CNIFGuildWnd::SetGuildTab(int nTab)
{
    if ( nTab )
        m_nTab = nTab;
    RefreshMemberButtons();
}

// 0x5B5480
void CNIFGuildWnd::ShowMemberButtons(BYTE bShow)
{
    for ( int i = 0; i < MEMBER_BUTTON_COUNT; ++i )
        m_apMemberButton[i]->SetVisible(bShow);
    if ( bShow )
        RefreshMemberButtons();
}

// slot 23 (0x5BB150)
int CNIFGuildWnd::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
    {
        RefreshGuildPanels();
        CGInterface::CenterNifWnd(176);
        CNIFWnd* pGrantPow = static_cast<CNIFWnd*>(
            static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_GRANT_POW));
        if ( pGrantPow->IsVisible() )
            ShowMemberButtons(0);
        RequestTailReorder();
    }
    return CNIFWnd::SetVisible(bVisible);
}

// 0x5B57C0
int CNIFGuildWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static_cast<CNIFWnd*>(FindChildById(1300))->m_bConsumeMouse = 1;
    CNIFWnd* pGuildRead  = g_NInterfaceResource.LoadInterfaceFile("res_ui\\guild_r.2dt", this, false);
    CNIFWnd* pGuildWrite = g_NInterfaceResource.LoadInterfaceFile("res_ui\\guild_w.2dt", this, false);
    CNIFWnd* pGuildPage  = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE));
    POINT pt;
    pGuildPage->GetPosition(&pt);
    pGuildRead->MoveTo(pt.x, pt.y);
    pGuildWrite->MoveTo(pt.x, pt.y);

    m_pCommunityView = g_NInterfaceResource.LoadInterfaceFile("res_ui\\cumunity_friend.2dt", this, false);
    m_pCommunityView->SetVisible(0);
    m_pNotifyView = static_cast<CNIFGuildNotifyView*>(pGuildPage->FindChildById(CONTROL_NOTIFY_VIEW));
    m_pNotifyView->SetVisible(0);

    CNIFWnd* pAllianceTab = static_cast<CNIFWnd*>(FindChildById(CONTROL_ALLIANCE_TAB));
    CNIFTabButton* pAllyTab = static_cast<CNIFTabButton*>(pAllianceTab->FindChildById(87));
    CNIFTabButton* pWarTab  = static_cast<CNIFTabButton*>(pAllianceTab->FindChildById(88));
    CNIFTabButton* pTabGuild   = static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_GUILD));
    CNIFTabButton* pTabRespect = static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_RESPECT));
    CNIFTabButton* pTabWar     = static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_WAR));
    pAllyTab->SetActive(1);
    pWarTab->SetActive(0);
    pTabGuild->SetActive(1);
    pTabRespect->SetActive(0);
    pTabWar->SetActive(0);
    pAllyTab->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pWarTab->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pTabGuild->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pTabRespect->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pTabWar->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pAllyTab->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_GUILD_RESPECT_ALLY"));
    pWarTab->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_GUILD_RESPECT_WAR"));
    pTabGuild->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_GUILD_INFO"));
    pTabRespect->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_GUILD_RESPECT"));
    pTabWar->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_WARSIT_WARSITUATION"));
    CNIFWnd* pGuildWarButton = static_cast<CNIFWnd*>(pGuildWrite->FindChildById(87));
    pGuildWarButton->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pGuildWarButton->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_WARSIT_GUILDWAR"));
    CNIFWnd* pWorkGuild = static_cast<CNIFWnd*>(FindChildById(220));
    CNIFWnd* pSilkMallCommunity = static_cast<CNIFWnd*>(FindChildById(221));
    pWorkGuild->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pSilkMallCommunity->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pWorkGuild->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_WK_GUILD"));
    pSilkMallCommunity->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_SILKMALL_COMMUNITY"));
    CNIFWnd* pPointHelp = static_cast<CNIFWnd*>(pGuildPage->FindChildById(250));
    pPointHelp->AddStyle(CNIFWnd::STYLE_TOOLTIP);
    pPointHelp->SetTooltipText(g_TextStringManager.GetText(L"UIIT_MSG_GUILD_SP_GP_TOOLTIP"));
    SetText(Text(L"UIIT_STT_GUILDVIEW"));

    m_pPointGauge        = static_cast<CNIFGauge*>(pGuildPage->FindChildById(120));
    m_pControl130        = static_cast<CNIFStatic*>(pGuildPage->FindChildById(130));
    m_pGuildName         = static_cast<CNIFStatic*>(pGuildPage->FindChildById(66));
    m_pLevel             = static_cast<CNIFStatic*>(pGuildPage->FindChildById(115));
    m_pMasterKindredIcon = static_cast<CNIFStatic*>(pGuildPage->FindChildById(150));
    m_pMasterName        = static_cast<CNIFStatic*>(pGuildPage->FindChildById(124));
    m_pMemberCount       = static_cast<CNIFStatic*>(pGuildPage->FindChildById(126));
    m_pPointPercent      = static_cast<CNIFStatic*>(pGuildPage->FindChildById(121));
    m_pGuildPoints       = static_cast<CNIFStatic*>(pGuildPage->FindChildById(116));
    m_pGuildName->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_BOLD);
    m_pLevel->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_BOLD);
    m_pLevel->m_font.SetAllColorSlots(0xFFFFD953);
    m_pPointPercent->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    m_pPointGauge->m_fCurrent   = 0.0f;
    m_pPointGauge->m_fBase      = 0.0f;
    m_pPointGauge->m_fEaseSpeed = 0.1f;   // 0xE1B7FC

    m_pScrollBar = static_cast<CNIFScrollBar*>(pGuildPage->FindChildById(CONTROL_SCROLL_BAR));
    m_pScrollBar->SetPos(0);
    for ( int i = 0; i < SORT_BUTTON_COUNT; ++i )
    {
        m_apSortButton[i] = static_cast<CNIFWnd*>(pGuildPage->FindChildById(CONTROL_SORT_FIRST + i));
        m_apSortButton[i]->m_font.AddMaskSlot(CNGFontTexture::SLOT_ALL, CNGFontTexture::STYLE_SHADOW);
    }
    for ( int i = 0; i < MEMBER_BUTTON_COUNT; ++i )
        m_apMemberButton[i] = static_cast<CNIFButton*>(pGuildPage->FindChildById(CONTROL_MEMBER_BUTTON_FIRST + i));
    CNIFWnd* pNoticeToggle = static_cast<CNIFWnd*>(pGuildPage->FindChildById(CONTROL_NOTICE_TOGGLE));
    m_pNoticeWriteButton = static_cast<CNIFButton*>(pNoticeToggle->FindChildById(81));
    SetGuildTab(TAB_GUILD);
    SetVisible(0);
    return 0;
}

// 0x5B5EB0
void CNIFGuildWnd::RefreshGuildInfo()
{
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    CNIFGuildNotifySlot* pNoticeToggle = static_cast<CNIFGuildNotifySlot*>(
        static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_NOTICE_TOGGLE));
    if ( !pGuild->by04 )
    {
        m_pGuildName->SetText(Text(L"UIIT_STT_NO_GUILD"));
        m_pLevel->SetText(L"");
        m_pMasterKindredIcon->SetVisible(0);
        m_pMasterName->SetText(L"");
        m_pMemberCount->SetText(L"");
        m_pGuildPoints->SetText(L"");
        m_pPointPercent->SetText(L"");
        m_pPointGauge->m_fTarget  = 0.0f;
        m_pPointGauge->m_fCurrent = 0.0f;
        pNoticeToggle->SetNoticeTitle(LWString(L""));
    }
    else
    {
        m_pGuildName->SetText(pGuild->strName.c_str());
        m_pLevel->SetTextFormatted(L"Level %d", pGuild->byLevel);
        m_pMasterKindredIcon->SetVisible(1);
        LString strKindredIcon;
        const SGuildMember* pMaster = g_charDependentData.FindGuildMemberByName(pGuild->strMasterName);
        if ( pMaster )
        {
            CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(pMaster->dwRefObjId);
            if ( pCharacter )
                strKindredIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, 1);
        }
        m_pMasterKindredIcon->SetPrimaryTextureName(strKindredIcon, 0, 0);
        m_pMasterName->SetText(pGuild->strMasterName.c_str());
        m_pMemberCount->SetTextFormatted(L"%d / %d", (int)pGuild->mapMembers.size(),   // 0x988A40 (inline)
                                         kMemberCapByLevel[pGuild->byLevel]);
        m_pGuildPoints->SetTextFormatted(L"%d / %d", pGuild->dwGuildPoints,
                                         kLevelUpPointsByLevel[pGuild->byLevel]);
        const float fRatio = GetLevelUpRatio(pGuild->dwGuildPoints, pGuild->byLevel);
        m_pPointPercent->SetTextFormatted(L"%d%%", (int)(fRatio * 100.0));
        m_pPointGauge->m_fTarget  = fRatio;
        m_pPointGauge->m_fCurrent = fRatio;
        if ( !pGuild->strNoticeTitle.empty() )
            pNoticeToggle->SetNoticeTitle(pGuild->strNoticeTitle);
        else
            pNoticeToggle->SetNoticeTitle(LWString(Text(L"UIIT_MSG_GUILD_COMMON_NOTEXIST")));
        if ( pGuild->byLevel == MAX_GUILD_LEVEL )
        {
            m_pPointGauge->m_fTarget  = 0.0f;
            m_pPointGauge->m_fCurrent = 0.0f;
            m_pPointPercent->SetTextFormatted(L"%d%%", 0);
        }
    }
    m_pNotifyView->SetNoticeText(pGuild->strNoticeText);
}

// 0x5B6390
void CNIFGuildWnd::SetGuildName(const LWString& strName)
{
    if ( !g_charDependentData.GetGuild()->by04 )
        return;
    LWString strText(strName);
    m_pGuildName->SetText(strText.c_str());
}

// 0x5B63E0
void CNIFGuildWnd::OnMemberButtonClicked()
{
    const DWORD dwSender = (DWORD)CGWnd::GetMessageSenderId();
    int nButton = 0;
    while ( m_apMemberButton[nButton]->GetWindowId() != dwSender )
    {
        if ( ++nButton >= MEMBER_BUTTON_COUNT )
            return;
    }

    switch ( nButton )
    {
    case BUTTON_INVITE:
        g_InterfaceNetSender.SendGuildInvite(0);
        break;

    case BUTTON_GRANT_POWER:
        if ( g_charDependentData.IsGuildByte04Set() )
        {
            CNIFGuildGrantPow* pGrantPow = static_cast<CNIFGuildGrantPow*>(
                static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_GRANT_POW));
            pGrantPow->SetVisible(1);
            pGrantPow->RebuildEntryList(m_vecMemberIds);
            ShowMemberButtons(0);
            const bool bMaster = g_charDependentData.IsGuildMaster(g_pLocalPlayer->GetCharName());
            pGrantPow->SetRowsEditable(bMaster);
        }
        break;

    case BUTTON_EXPEL:
        if ( m_dwSelectedMemberId && !m_pMsgBox )
        {
            RECT rcBox = { 0, 0, 280, 144 };
            m_pMsgBox = static_cast<CIFMessageBox*>(
                CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
            m_pMsgBox->SwitchBoxType(CIFMessageBox::LAYOUT_SIMPLE);
            const SGuildMember* pMember = g_charDependentData.FindGuildMember(m_dwSelectedMemberId);
            if ( pMember )
            {
                wchar_t szText[128];
                swprintf_s(szText, 128, Text(L"UIIT_MSG_GUILD_QUESTION_EXPULSION_ANYONE"), pMember->strName.c_str());
                m_pMsgBox->ConfigureTextDialog(LWString(szText), LWString(L"UIIT_STT_CONFIRM_BOX"),
                                               CIFMessageBox::LISTBUTTONS_YES_NO, 280, 144);
                m_pMsgBox->SetVisible(1);
                m_pMsgBox->SetNotifyTarget(this);
                g_pCGInterface->CenterWndOnScreen(m_pMsgBox, 0);
            }
        }
        break;

    case BUTTON_NICKNAME:
        if ( m_dwSelectedMemberId && !m_pMsgBox )
        {
            POINT pt;
            GetPosition(&pt);
            RECT rcBox = { pt.x, pt.y, 280, 144 };
            m_pMsgBox = static_cast<CIFMessageBox*>(
                CGWnd::CreateWnd(g_pCGInterface, &g_CIFMessageBoxRuntimeClass, &rcBox, 500, 0));
            m_pMsgBox->SetParam("UserName", m_dwSelectedMemberId);
            m_pMsgBox->SwitchBoxType(CIFMessageBox::LAYOUT_INSERT_MSG);
            m_pMsgBox->SetInputBoxLayout(CIFMessageBox::INPUTBOX_GUILD_NAME_GRANT);
            g_pCGInterface->CenterWndOnScreen(m_pMsgBox, 0);
            m_pMsgBox->AddToTopLevelList();
        }
        break;

    case BUTTON_POSITION_GRANT:
        if ( m_dwSelectedMemberId )
        {
            RECT rcDialog = { 0, 0, 286, 310 };
            CNIFWnd* pGuildPage = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE));
            if ( !pGuildPage->FindChildById(CONTROL_POSITION_GRANT) )
            {
                CIFFrame* pDialog = CreateFramedDialog(pGuildPage, &g_CIFGuildPositionGrantRuntimeClass,
                                                      &rcDialog, CONTROL_POSITION_GRANT);
                pDialog->SetText(Text(L"UIIT_CTL_GUILD_POSITION_GRANT"));
                static_cast<CIFGuildPositionGrant*>(pDialog)->SetMemberId(m_dwSelectedMemberId);
                ShowCentred(pDialog);
            }
        }
        break;
    }
}

// 0x5B68A0
void CNIFGuildWnd::OpenGuildPointUpWnd()
{
    if ( !g_charDependentData.IsGuildByte04Set() )
        return;
    RECT rcDialog = { 0, 0, 360, 240 };
    CNIFWnd* pGuildPage = static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE));
    if ( pGuildPage->FindChildById(CONTROL_GUILD_POINT_UP) )
        return;
    CIFFrame* pDialog = CreateFramedDialog(pGuildPage, &g_CIFGuildPointUpRuntimeClass, &rcDialog,
                                          CONTROL_GUILD_POINT_UP);
    ShowCentred(pDialog);
}

// 0x5B69B0
int CNIFGuildWnd::OnNicknameBoxResult(CIFMessageBox* pBox, int nResult)
{
    if ( pBox->m_byLayout == CIFMessageBox::LAYOUT_INSERT_MSG                       // 0x63B5D0 (inline)
         && pBox->m_byInputBoxType == CIFMessageBox::INPUTBOX_GUILD_NAME_GRANT      // 0x63BE20 (inline)
         && nResult == 1 )
    {
        // The "string" parameter holds the address of the typed name.
        const LWString strNickName(reinterpret_cast<const wchar_t*>(pBox->GetParam("string")));
        if ( WideToLString(strNickName).size() > NICKNAME_MAX_BYTES )
        {
            g_pCGInterface->ShowSystemMessage(16, 19533, 0xFFDBC99B, 0, 1);
            return 0;   // the box stays open
        }
        CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
        if ( pFilter->IsAllowedGuildName(strNickName) )
            g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(g_pCGInterface, MSGBOX_TYPE_GUILD_NICKNAME,
                                                                     m_dwSelectedMemberId, g_dwLocalPlayerGID,
                                                                     strNickName);
        else
            g_pCGInterface->ShowSystemMessage(16, 19533, 0xFFDBC99B, 0, 1);
    }
    DestroyMsgBox();
    return 1;
}

// 0x5B7B80
void CNIFGuildWnd::OnGuildUpdate(CMsgStreamBuffer* pMsg)
{
    SGuildInfo* pGuild = g_charDependentData.GetGuild();
    if ( !pGuild->by04 )
    {
        // "updating the guild data without being in a guild"
        if ( !BSAssertDialog(426, s_szSourceFile, "\xB1\xE6\xB5\xE5\xB5\xB5 \xB0\xA1\xC0\xD4 \xBE\xC8\xC7\xCF\xB0\xED "
                             "\xB1\xE6\xB5\xE5\xB5\xA5\xC0\xCC\xC5\xCD\xB8\xA6 \xBE\xF7\xB5\xA5\xC0\xCC\xC6\xAE "
                             "\xC7\xD1\xB4\xD9.") )
            __debugbreak();
        return;
    }

    BYTE byFlags;
    *pMsg >> byFlags;
    if ( byFlags & GUILD_UPDATE_NAME )
    {
        *pMsg >> pGuild->strName;
        SetGuildName(pGuild->strName);
    }
    if ( byFlags & GUILD_UPDATE_LEVEL )
    {
        *pMsg >> pGuild->byLevel;
        m_pLevel->SetTextFormatted(L"Level %d", pGuild->byLevel);
        m_pMemberCount->SetTextFormatted(L"%d / %d", (int)pGuild->mapMembers.size(),
                                         kMemberCapByLevel[pGuild->byLevel]);
        m_pGuildPoints->SetTextFormatted(L"%d / %d", pGuild->dwGuildPoints,
                                         kLevelUpPointsByLevel[pGuild->byLevel]);
        const float fRatio = GetLevelUpRatio(pGuild->dwGuildPoints, pGuild->byLevel);
        m_pPointPercent->SetTextFormatted(L"%d%%", (int)(fRatio * 100.0));
        m_pPointGauge->m_fTarget  = fRatio;
        m_pPointGauge->m_fCurrent = fRatio;
        if ( g_charDependentData.HasAllianceGuilds()
             && g_charDependentData.SetAllianceGuildLevel(pGuild->dwGuildId, pGuild->byLevel) )
        {
            GetAllianceGuildWnd()->UpdateAllianceInfo(0);
        }
        wchar_t szText[256];
        swprintf_s(szText, 256, Text(L"UIIT_MSG_GUILD_LEVEL_UP_RESULT"), pGuild->byLevel);
        g_pCGInterface->ShowSystemMessageByType(0, szText);
        RefreshMemberButtons();
    }
    if ( byFlags & GUILD_UPDATE_POINTS )
    {
        *pMsg >> pGuild->dwGuildPoints;
        m_pGuildPoints->SetTextFormatted(L"%d / %d", pGuild->dwGuildPoints,
                                         kLevelUpPointsByLevel[pGuild->byLevel]);
        const float fRatio = GetLevelUpRatio(pGuild->dwGuildPoints, pGuild->byLevel);
        m_pPointPercent->SetTextFormatted(L"%d%%", (int)(fRatio * 100.0));
        m_pPointGauge->m_fTarget  = fRatio;
        m_pPointGauge->m_fCurrent = fRatio;
    }
    if ( byFlags & GUILD_UPDATE_NOTICE )
    {
        LString strTitle;
        LString strText;
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_GUILD_COMMON_KNOW_REMIND_UPDATE"));
        *pMsg >> strTitle;
        *pMsg >> strText;
        MultiToWide(strTitle.c_str(), &pGuild->strNoticeTitle);
        MultiToWide(strText.c_str(), &pGuild->strNoticeText);
        m_pNotifyView->SetNoticeText(pGuild->strNoticeText);
        CNIFGuildNotifySlot* pNoticeToggle = static_cast<CNIFGuildNotifySlot*>(
            static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_NOTICE_TOGGLE));
        pNoticeToggle->SetNoticeTitle(pGuild->strNoticeTitle);
    }
    if ( byFlags & GUILD_UPDATE_FLAGS )
    {
        BYTE byGuildFlags;
        *pMsg >> byGuildFlags;
        // 0 clears the soldier abilities, other values are or-ed in.
        if ( byGuildFlags )
            pGuild->bySoldierAbilities |= byGuildFlags;
        else
            pGuild->bySoldierAbilities = 0;
        CIFWnd* pNpcWindow = g_pCGInterface->GetNpcWindow();
        if ( static_cast<CIF_NPCWindow*>(pNpcWindow)->GetTalk()->IsVisible() )
        {
            int nIndex = 1;
            static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow())->GetTalk()->ShowGuildSoldierAbilityMenu(&nIndex);
        }
    }
    if ( pGuild->byLevel == MAX_GUILD_LEVEL )
    {
        m_pPointGauge->m_fTarget  = 0.0f;
        m_pPointGauge->m_fCurrent = 0.0f;
        m_pPointPercent->SetTextFormatted(L"%d%%", 0);
    }
}

// 0x5B80A0
void CNIFGuildWnd::SetGuildNotificationChecked(BYTE bChecked)
{
    CNIFGuildNotifySlot* pNoticeToggle = static_cast<CNIFGuildNotifySlot*>(
        static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_NOTICE_TOGGLE));
    pNoticeToggle->SetChecked(bChecked);
}

// 0x5B8580: the bound tested is m_vecMemberIds' size, the id read is m_vecSortedMemberIds' (the same
// length after SortMemberList).
void CNIFGuildWnd::RefreshMemberRows()
{
    size_t nMember = (size_t)m_pScrollBar->m_nPos;
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nMember )
    {
        if ( (int)nMember < (int)m_vecMemberIds.size() )
            m_vecSlots.at(nRow)->SetMember(m_vecSortedMemberIds.at(nMember), m_byNameColumn);
        else
            m_vecSlots.at(nRow)->SetMember(0, 0);
    }
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow )
        m_vecSlots[nRow]->SetSelected(m_dwSelectedMemberId);
}

// 0x5B86C0
void CNIFGuildWnd::SelectGuildUser(DWORD dwMemberId)
{
    if ( dwMemberId == m_dwSelectedMemberId )
        return;
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots[i]->SetSelected(dwMemberId);
    m_dwSelectedMemberId = dwMemberId;
}

// 0x5B8720
int CNIFGuildWnd::OnScrollChanged(int /*nArg1*/, int /*nArg2*/)
{
    if ( m_pScrollBar )
        RefreshMemberRows();
    return 0;
}

// slot 36 (0x5B8740)
int CNIFGuildWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshMemberRows();
    return 1;
}

// 0x5B9760
void CNIFGuildWnd::RegisterUserSlot(CNIFGuildUserSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFGuildUserSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5BA310: an empty member list keeps the order empty; an unknown mode leaves it empty and returns
// before the mode is stored.
void CNIFGuildWnd::SortMemberList(BYTE bySortMode)
{
    m_vecSortedMemberIds.clear();
    if ( !m_vecMemberIds.empty() )
    {
        switch ( bySortMode )
        {
        case SORT_BY_NAME:
        {
            LMultiMap<LWString, DWORD>::Type mapByName;
            for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
            {
                const DWORD dwMemberId = m_vecMemberIds[i];
                const SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
                const LWString* pKey;
                if ( m_byNameColumn == NAME_COLUMN_NAME )
                    pKey = &pMember->strName;
                else if ( m_byNameColumn == NAME_COLUMN_NICKNAME )
                    pKey = &pMember->strNickName;
                else if ( m_byNameColumn == NAME_COLUMN_FORTRESS_TITLE )
                    pKey = &pMember->strSiegeAuthority;
                else
                    continue;
                mapByName.insert(LMultiMap<LWString, DWORD>::Type::value_type(*pKey, dwMemberId));
            }
            for ( LMultiMap<LWString, DWORD>::Type::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
                m_vecSortedMemberIds.push_back(it->second);
            break;
        }
        case SORT_BY_LEVEL:
        {
            LMultiMap<BYTE, DWORD>::Type mapByLevel;
            for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
            {
                const SGuildMember* pMember = g_charDependentData.FindGuildMember(m_vecMemberIds[i]);
                mapByLevel.insert(LMultiMap<BYTE, DWORD>::Type::value_type(pMember->byLevel, pMember->dwMemberId));
            }
            for ( LMultiMap<BYTE, DWORD>::Type::reverse_iterator it = mapByLevel.rbegin(); it != mapByLevel.rend(); ++it )
                m_vecSortedMemberIds.push_back(it->second);
            break;
        }
        case SORT_BY_POSITION:
        {
            LMultiMap<BYTE, DWORD>::Type mapByPosition;
            for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
            {
                const SGuildMember* pMember = g_charDependentData.FindGuildMember(m_vecMemberIds[i]);
                mapByPosition.insert(LMultiMap<BYTE, DWORD>::Type::value_type(pMember->byPosition, pMember->dwMemberId));
            }
            for ( LMultiMap<BYTE, DWORD>::Type::iterator it = mapByPosition.begin(); it != mapByPosition.end(); ++it )
                m_vecSortedMemberIds.push_back(it->second);
            break;
        }
        case SORT_BY_POINTS:
        {
            LMultiMap<DWORD, DWORD>::Type mapByPoints;
            for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
            {
                const SGuildMember* pMember = g_charDependentData.FindGuildMember(m_vecMemberIds[i]);
                mapByPoints.insert(LMultiMap<DWORD, DWORD>::Type::value_type(pMember->dw28, pMember->dwMemberId));
            }
            for ( LMultiMap<DWORD, DWORD>::Type::reverse_iterator it = mapByPoints.rbegin(); it != mapByPoints.rend(); ++it )
                m_vecSortedMemberIds.push_back(it->second);
            break;
        }
        default:
            return;
        }
    }
    m_bySortMode = bySortMode;
    RefreshMemberRows();
}

// 0x5BA970: not a function in IDA (the code follows SortMemberList's end).
void CNIFGuildWnd::OnNameColumnClicked()
{
    m_byNameColumnCycle = (BYTE)((m_byNameColumnCycle + 1) % NAME_COLUMN_COUNT);
    CNIFWnd* pHeader = static_cast<CNIFWnd*>(
        static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_SORT_FIRST));
    if ( m_byNameColumnCycle == NAME_COLUMN_NAME )
    {
        pHeader->SetText(Text(L"UIIT_STT_GUILDSMAN"));
        m_byNameColumn = NAME_COLUMN_NAME;
    }
    else if ( m_byNameColumnCycle == NAME_COLUMN_NICKNAME )
    {
        pHeader->SetText(Text(L"UIIT_STT_TITLE"));
        m_byNameColumn = NAME_COLUMN_NICKNAME;
    }
    else if ( m_byNameColumnCycle == NAME_COLUMN_FORTRESS_TITLE )
    {
        pHeader->SetText(Text(L"UIIT_STT_GUILD_POSITION"));
        m_byNameColumn = NAME_COLUMN_FORTRESS_TITLE;
    }
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots.at(i)->ShowNameColumn(m_byNameColumnCycle);
    SortMemberList(m_bySortMode);
}

// 0x5BAAE0
void CNIFGuildWnd::OnSortButtonClicked()
{
    const int nControl = CGWnd::GetMessageSenderControlId();
    if ( nControl >= CONTROL_SORT_FIRST && nControl < CONTROL_SORT_FIRST + SORT_BUTTON_COUNT )
        m_bySortMode = (BYTE)(nControl - CONTROL_SORT_FIRST);
    SortMemberList(m_bySortMode);
}

// 0x5BAB70
void CNIFGuildWnd::RebuildMemberList()
{
    LMap<DWORD, SGuildMember*>::Type mapMembers;
    g_charDependentData.CopyGuildMembers(mapMembers);
    m_vecMemberIds.clear();
    for ( LMap<DWORD, SGuildMember*>::Type::iterator it = mapMembers.begin(); it != mapMembers.end(); ++it )
        m_vecMemberIds.push_back(it->first);

    const int nOverflow = (int)m_vecMemberIds.size() - (int)m_vecSlots.size();
    SortMemberList(m_bySortMode);
    RefreshMemberButtons();
    if ( nOverflow <= 0 )
    {
        m_pScrollBar->SetRange(0, 0, 1);
    }
    else
    {
        const int nPos = m_pScrollBar->m_nPos;
        m_pScrollBar->SetRange(0, nOverflow, 1);
        if ( nPos <= nOverflow )
            m_pScrollBar->SetPos(nPos);
    }
}

// 0x5BADB0
void CNIFGuildWnd::AddMember(DWORD dwMemberId, const LWString& strName, DWORD dwRefObjId, BYTE byLevel,
                             BYTE byPosition, DWORD dw28, DWORD dwGrantRights, BYTE byStatus,
                             DWORD dwDonatedPoints, DWORD dwWarKills, DWORD dwWarDeaths, LWString strNickName,
                             BYTE byAuthority)
{
    g_charDependentData.AddGuildMember(dwMemberId, strName, dwRefObjId, byLevel, byPosition, dw28, dwGrantRights,
                                       byStatus, dwDonatedPoints, dwWarKills, dwWarDeaths, strNickName, byAuthority);
    g_charDependentData.RecomputeGuildMemberRanks();
    RefreshGuildInfo();
    RebuildMemberList();
    if ( g_charDependentData.HasAllianceGuilds() )
    {
        const DWORD dwGuildId = g_charDependentData.GetGuild()->dwGuildId;
        const BYTE byMemberCount = (BYTE)g_charDependentData.GetGuild()->mapMembers.size();   // 0x988A40 (inline)
        if ( g_charDependentData.SetAllianceGuildMemberCount(dwGuildId, byMemberCount) )
        {
            CNIFGuildWnd* pGuildWnd = static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd());
            pGuildWnd->GetAllianceGuildWnd()->OnAllianceGuildChanged(dwGuildId, 8);
        }
    }
    if ( g_charDependentData.HasHostileGuilds() )
    {
        CNIFGuildWnd* pGuildWnd = static_cast<CNIFGuildWnd*>(g_pCGInterface->GetCommunityWnd());
        CNIFGuildWar* pWar = pGuildWnd->GetGuildWarWnd();
        if ( pWar )
            pWar->SortContributions(0);
    }
}

// 0x5BAF30: the original copies the leaving member's name first (unused).
void CNIFGuildWnd::RemoveMember(DWORD dwMemberId)
{
    g_charDependentData.RemoveGuildMember(dwMemberId);
    g_charDependentData.RecomputeGuildMemberRanks();
    RebuildMemberList();
    RefreshGuildInfo();
    CNIFGuildGrantPow* pGrantPow = static_cast<CNIFGuildGrantPow*>(
        static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_GRANT_POW));
    pGrantPow->RebuildEntryList(m_vecMemberIds);
    if ( g_charDependentData.HasAllianceGuilds() )
    {
        const DWORD dwGuildId = g_charDependentData.GetGuild()->dwGuildId;
        const BYTE byMemberCount = (BYTE)g_charDependentData.GetGuild()->mapMembers.size();   // 0x988A40 (inline)
        if ( g_charDependentData.SetAllianceGuildMemberCount(dwGuildId, byMemberCount) )
        {
            GetAllianceGuildWnd()->RebuildGuildIdList();
            GetAllianceGuildWnd()->UpdateAllianceInfo(0);
        }
    }
    GetGuildWarWnd()->SortContributions(0);
}

// 0x5BB0A0
void CNIFGuildWnd::RefreshGuildPanels()
{
    CNIFWnd* pGrantPow = static_cast<CNIFWnd*>(
        static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_GRANT_POW));
    pGrantPow->SetVisible(0);
    ShowMemberButtons(1);
    RebuildMemberList();
    RefreshGuildInfo();
    GetAllianceGuildWnd()->RebuildGuildIdList();
    GetAllianceGuildWnd()->UpdateAllianceInfo(0);
    GetHostileGuildWnd()->RebuildHostileGuildList();
    GetHostileGuildWnd()->RefreshHostileGuildPanel(0);
    GetGuildWarWnd()->RefreshEntryRows();
    GetGuildWarWnd()->RefreshSelectedInfoPanel(0);
    GetGuildWarWnd()->SortContributions(0);
}

// 0x5BB1B0
void CNIFGuildWnd::OnMemberUpdate(DWORD dwMemberId, BYTE byFlags, CMsgStreamBuffer* pMsg)
{
    SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
    if ( !pMember && !BSAssertDialog(742, s_szSourceFile, "Illigal Guild Member : %d", dwMemberId) )
        __debugbreak();

    bool bRebuild = false;   // the member list is read again
    bool bResort  = false;   // the order is computed again
    if ( byFlags & MEMBER_UPDATE_LEVEL )
    {
        *pMsg >> pMember->byLevel;
        bRebuild = true;
        bResort = true;
    }
    if ( byFlags & MEMBER_UPDATE_STATUS )
    {
        *pMsg >> pMember->byStatus;
        bRebuild = true;
        wchar_t szText[128];
        if ( pMember->byStatus != MEMBER_ONLINE )
        {
            // Went offline: told unless it is the local player.
            swprintf_s(szText, 128, Text(L"UIIT_MSG_GUILD_DISCONNECT"), pMember->strName.c_str());
            const LWString strMessage(szText);
            if ( g_pLocalPlayer->GetCharName() != pMember->strName )
                g_pCGInterface->ShowSystemMessageByType(0, strMessage.c_str());
            pMember->bConnectNoticed = 0;
        }
        else
        {
            LWString strJoinedGuild;
            strJoinedGuild = g_guildManager.GetGuildName();
            if ( pMember->strName == strJoinedGuild )
            {
                // The member just joined: the join message once, then the pending name is cleared.
                swprintf_s(szText, 128, Text(L"UIIT_MSG_GUILD_JOIN_RESULT"), pMember->strName.c_str());
                g_pCGInterface->ShowSystemMessageByType(0, szText);
                g_guildManager.SetGuildName(LWString(L""));
                pMember->bConnectNoticed = 1;
            }
            else
            {
                if ( !pMember->bConnectNoticed )
                {
                    swprintf_s(szText, 128, Text(L"UIIT_MSG_GUILD_CONNECT"), pMember->strName.c_str());
                    const LWString strMessage(szText);
                    if ( g_pLocalPlayer->GetCharName() != pMember->strName )
                    {
                        g_pCGInterface->ShowSystemMessageByType(0, strMessage.c_str());
                    }
                    else
                    {
                        // The local player connected: the guild notice title, when there is one.
                        const SGuildInfo* pGuild = g_charDependentData.GetGuild();
                        if ( g_pLocalPlayer->GetCharName() == pMember->strName && !pGuild->strNoticeTitle.empty() )
                        {
                            wchar_t szNotice[256];
                            swprintf_s(szNotice, 256, Text(L"UIIT_MSG_GUILD_CONNECT_NOTICE"),
                                       pGuild->strNoticeTitle.c_str());
                            g_pCGInterface->ShowSystemMessageByType(0, szNotice);
                        }
                    }
                }
                pMember->bConnectNoticed = 1;
            }
        }
    }
    if ( byFlags & MEMBER_UPDATE_POSITION )
    {
        *pMsg >> pMember->byPosition;
        if ( pMember->byPosition == POSITION_MASTER )
        {
            g_charDependentData.SetGuildMaster(dwMemberId);
            CIFWnd* pNpcWindow = g_pCGInterface->GetNpcWindow();
            if ( pNpcWindow->IsVisible() )
            {
                CIF_NPCTalk* pTalk = static_cast<CIF_NPCWindow*>(pNpcWindow)->GetTalk();
                if ( pTalk->HasFunction(CIF_NPCTalk::FUNC_GUILD) )
                    pTalk->ShowNpcMenu();
            }
            if ( g_charDependentData.HasAllianceGuilds() )
            {
                const DWORD dwGuildId = g_charDependentData.GetGuild()->dwGuildId;
                const LWString strMasterName(g_charDependentData.GetGuild()->strMasterName);
                if ( g_charDependentData.SetAllianceGuildMasterName(dwGuildId, strMasterName) )
                {
                    GetAllianceGuildWnd()->RebuildGuildIdList();
                    GetAllianceGuildWnd()->UpdateAllianceInfo(0);
                }
            }
        }
        const SGuildInfo* pGuild = g_charDependentData.GetGuild();
        m_pMasterName->SetText(pGuild->strMasterName.c_str());
        const SAllianceGuild* pAllianceMaster = g_charDependentData.FindAllianceMasterGuild();
        if ( pAllianceMaster && pAllianceMaster->strName == pGuild->strName )
            GetAllianceGuildWnd()->SetAllianceMaster(LWString(pGuild->strMasterName), 0);
        GetAllianceGuildWnd()->UpdateActionButtons();
        GetHostileGuildWnd()->UpdateActionButtons();
        bRebuild = true;
        bResort = true;
    }
    if ( byFlags & MEMBER_UPDATE_POINTS )
    {
        *pMsg >> pMember->dw28;
        bRebuild = true;
    }
    if ( byFlags & MEMBER_UPDATE_RIGHTS )
    {
        *pMsg >> pMember->dwGrantRights;
        bRebuild = true;
        CNIFGuildGrantPow* pGrantPow = static_cast<CNIFGuildGrantPow*>(
            static_cast<CNIFWnd*>(FindChildById(CONTROL_GUILD_PAGE))->FindChildById(CONTROL_GRANT_POW));
        if ( pGrantPow )
            pGrantPow->RefreshRows();
        if ( pMember->strName == g_pLocalPlayer->GetCharName() )
            RefreshMemberButtons();
    }
    if ( byFlags & MEMBER_UPDATE_NAME )
    {
        LString strName;
        *pMsg >> strName;
        if ( pMember->byPosition == POSITION_MASTER )
        {
            // The master was renamed: the guild's master name follows.
            LWString strWideName;
            MultiToWide(strName.c_str(), &strWideName);
            SGuildInfo* pGuild = g_charDependentData.GetGuild();
            if ( pGuild->strMasterName != strWideName )
            {
                pGuild->strMasterName = strWideName;
                m_pMasterName->SetText(pGuild->strMasterName.c_str());
                if ( g_charDependentData.HasAllianceGuilds()
                     && g_charDependentData.SetAllianceGuildMasterName(pGuild->dwGuildId, LWString(pGuild->strMasterName)) )
                {
                    GetAllianceGuildWnd()->RebuildGuildIdList();
                    GetAllianceGuildWnd()->UpdateAllianceInfo(0);
                }
            }
        }
        MultiToWide(strName.c_str(), &pMember->strName);
        bRebuild = true;
    }
    if ( byFlags & MEMBER_UPDATE_AUTHORITY )
    {
        BYTE byAuthority;
        *pMsg >> byAuthority;
        if ( byAuthority )
        {
            for ( size_t i = 0; i < sizeof(kAuthorityTitles) / sizeof(kAuthorityTitles[0]); ++i )
            {
                if ( kAuthorityTitles[i].byAuthority == byAuthority )
                {
                    pMember->strSiegeAuthority = WStringFromQuotedLine(Text(kAuthorityTitles[i].pszKey));
                    break;
                }
            }
            pMember->byAuthority = byAuthority;
        }
        else
        {
            pMember->strSiegeAuthority.assign(L"", (size_t)0);
            pMember->byAuthority = 0;
        }
        bRebuild = true;
    }
    if ( bRebuild )
        RebuildMemberList();
    if ( bResort )
        SortMemberList(m_bySortMode);
}

// 0x5BBD60
void CNIFGuildWnd::ResetGuild()
{
    g_charDependentData.ClearAllGuildData();
    RefreshGuildPanels();
}
