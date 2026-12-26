#include "NavMesh_new/RegionManagerBody.h"   // (winsock2.h before windows.h, as the other window users)
#include "CPSTitle.h"
#include <new>                                  // placement new
#include <d3d9.h>                               // D3DRS_ZENABLE
#include "BSLib/BSDebug.h"                      // BSDebugOutput (0x49D640)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"
#include "CIFWnd.h"                             // the controls of the layout
#include "CCameraWorking.h"                     // the intro camera path (m_pCamera)
#include "CGFXMainFrame.h"                      // the main frame (0x0110F7D0): its camera, the next process
#include "CRStateMgr.h"   // g_RStateMgr (0x01112428): the render-state cache and the D3D9 device
#include "client/ClientNet.h"                 // g_pClientNet: the gateway requests
#include "Landscape/MapEngine/SWorld.h"                         // g_World
#include "CIntro.h"                             // g_Intro: the intro camera path and script
#include "CIFScrollBar.h"                       // the unity-server scroll bar (control 71)
#include "CIFSliderCtrl.h"                      // the server list's and the unity window's sliders
#include "CIFButton.h"                          // the slider buttons, the "[Block Detail]" button
#include "CIFConfirmbox.h"                      // the confirmation-code box (control 47)
#include "CInterfaceResource.h"                 // m_resource: the pstitle.txt layouts
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime
#include <stdio.h>                              // swprintf_s / sprintf_s / strcpy_s
#include <stdlib.h>                             // rand / _wtof
#include <string.h>                             // wcslen / wcsncmp
#include <string>                               // std::string (the ping endpoint host)
#include <shellapi.h>                           // ShellExecuteA
#include "GFXFileManager/FileManager.h"         // IFileManager (LoadServerList)
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer (ProcessPacket)
#include "CIFStatic.h"                          // the overlay / text labels, the version label
#include "CIFEdit.h"                            // the account / password edits (41 / 42)
#include "CTextStringManager.h"                 // g_TextStringManager: the UI texts
#include "CPSilkroad.h"                         // ScaleInterfaceToViewport
#include "CPSCharacterCreateEurope.h"           // FindWideSubstring
#include "ClientMsg.h"                          // DispatchOptionalClientCallback (the camera frame)
#include "CIGIDObject.h"                        // SetOriginRegion (the intro camera's region)
#include "gfx/gfxmainframe/RegistryString.h"    // Read / WriteRegistryString (the last server)
#include "CGFontTexture.h"                      // the version label's colour
#include "CMsgHooker.h"                         // g_pMsgHooker
#include "CControler.h"                         // g_szScreenShotTag
#include "CNGFontCharManager.h"                 // SNGFont (the block-detail button font)
#include "StringConvert.h"                      // WideToLString / MultiToWide / MultiToLWString
#include "CGame.h"                              // g_Game: the client settings, the media pack; GetCurrentDisplayConfig
#include "client.h"                             // g_szServerName (written by SelectServer)
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CIFOListCtrl.h"                      // the server list (control 51)
#include "CIFTextBox.h"                         // the log box, the unity-server text (control 72)
#include "CIFMessageBox.h"                     // the "no account" box
#include "SConfirmCodeImageView.h"              // the confirmation-code picture (0x1002)
#include "Data/RefShopLookups.h"                // g_GlobalDataManager: the unity-server names

// 0x00EEDBC4 (registered at 0xD75880): "CPSTitle", sizeof 0x1C8, base CPSOuterInterface.
SGWndRuntimeClass g_CPSTitleRuntimeClass("CPSTitle", CPSTitle::CreateObject, CPSTitle::DestroyObject,
                                         &g_CPSOuterInterfaceRuntimeClass, sizeof(CPSTitle), 0);

// Runtime-class records (defined with the class registration).
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;              // 0x00EED894
extern SGWndRuntimeClass g_CPSCharacterSelectRuntimeClass;   // 0x00EED914

// 0xDD8A68: the CPSTitle message map {base map 0xE08E2C (CObjChild's), entries 0xEC34E0}; the entry
// table is filled by the dynamic initializer 0xD75890 and walked by CObjChild::DispatchMessageToHandlers (0xB92790)
// (entries listed in CPSTitle.h).
BEGIN_MSGMAP(CPSTitle, CObjChild)
    MSGMAP_ENTRY(0x1, 0x0, 57, 57, MSGSIG_V, CPSTitle::UpdateSelectedChannel)                    // 0x865490
    MSGMAP_ENTRY(0x1, 0x0, 58, 58, MSGSIG_V, CPSTitle::SelectFirstChannel)                       // 0x866D90
    MSGMAP_ENTRY(0x1, 0x0, 59, 59, MSGSIG_V, CPSTitle::SelectSecondChannel)                      // 0x866E20
    MSGMAP_ENTRY(0x1, 0x0, 46, 46, MSGSIG_V, CPSTitle::ShowChannelSelection)                     // 0x865750
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CPSTitle::HandleKey)           // 0x86AE50
    MSGMAP_ENTRY(0x1, 0x0, 44, 44, MSGSIG_V, CPSTitle::OnServerListOpen)                         // 0x864C80
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CPSTitle::SubmitLogin)                              // 0x869460
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CPSTitle::OnQuitClicked)                            // 0x864C90
    MSGMAP_ENTRY(0x1, 0x0, 56, 56, MSGSIG_V, CPSTitle::ConfirmServerSelection)                   // 0x866EB0
    MSGMAP_ENTRY(0x1, 0x0, 55, 55, MSGSIG_V, CPSTitle::OnServerListClose)                        // 0x864CA0
    MSGMAP_ENTRY(0x8064, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CPSTitle::HandleLoginConfirmation)   // 0x865210
    MSGMAP_ENTRY(0x2, 0x806D, 51, 51, MSGSIG_V_MESSAGE_HWND, CPSTitle::OnServerListRowNotify)    // 0x864CB0
    MSGMAP_ENTRY(0x2, 0x806E, 51, 51, MSGSIG_V_MESSAGE_HWND, CPSTitle::HandleServerSelection)    // 0x866F80
    MSGMAP_ENTRY(0x2, 0x806B, 54, 54, MSGSIG_V_MESSAGE_HWND, CPSTitle::OnServerSliderScrolled)   // 0x864CE0
    MSGMAP_ENTRY(0x2, 0x806B, 76, 76, MSGSIG_V_MESSAGE_HWND, CPSTitle::OnUnitySliderScrolled)    // 0x864D10
    MSGMAP_ENTRY(0x1, 0x0, 800, 800, MSGSIG_V, CPSTitle::OnBlockDetailClicked)                   // 0x865CC0
    MSGMAP_NULL_ENTRY(0x1, 0x2, 41, 41, MSGSIG_V)
END_MSGMAP()

// 0x00EED9B8: the unity-server window is active (LoadServerList found event\unity_server.txt).
extern int g_bUnityServer;

// --- login screen (ProcessPacket / OnCreate and their helpers) ---------------------------------------

// Runtime-class records (defined with the class registration; CIFButton's comes with CIFButton.h,
// CIFMessageBox's with CIFMessageBox.h).

// 0x00EED9BC: the shard of the last login request (CPSTitle.h).
int g_nSelectedShardId = 0;

namespace
{
    const float kPingIntervalSec        = 3.0f;
    const float kServerListRefreshSec   = 5.0f;   // 0xE1B86C
}

// 0x86CF10
CPSTitle::CPSTitle()   // : CPSOuterInterface(); the maps, strings and the list empty
{
    // m_pingClient: constructed between m_strSelectedChannel and m_pingServers (0x4AB180).
    m_dwPingStamp = 1;
    g_World.SetOption(WORLD_OPTION_TITLE, 2);
    m_pBlockDetailWnd = NULL;
    m_bBlockLinkOpened = 0;
    m_bLoginPending = 0;
}

// 0x86D070
CPSTitle* CPSTitle::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CPSTitle));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CPSTitle();
}

// 0x864720
void CPSTitle::DestroyObject(CPSTitle* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CPSTitle();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x86CD60): close the ping client, schedule the block-detail popup for
// deletion; then the members (the ping client, 0x4AB2D0, between m_pingServers and m_strSelectedChannel)
// and ~CPSOuterInterface.
CPSTitle::~CPSTitle()
{
    m_pingClient.Close();
    if ( m_pBlockDetailWnd )
    {
        CGWnd::ScheduleWindowDelete(m_pBlockDetailWnd);
        m_pBlockDetailWnd = NULL;
    }
}

// slot 0 (0x86CEF0)
void* CPSTitle::GetClassMetadataAddress()
{
    return &g_CPSTitleRuntimeClass;
}

// slot 1 (0x86CF00): the dword at record+0x0C (0x00EEDBD0).
INT_PTR CPSTitle::GetClassMetadataValue()
{
    return (INT_PTR)g_CPSTitleRuntimeClass.pParent;
}

// slot 3 (0x864800)
void* CPSTitle::GetSharedDispatchMetadata()
{
    return &g_CPSTitleMessageMap;
}

CIFWnd* CPSTitle::FindControl(int nControlId)
{
    return m_resource.FindValueByKey(nControlId, true);
}

// slot 5 (0x864D40)
void CPSTitle::OnTimer(DWORD dwTimerId)
{
    CPSOuterInterface::OnTimer(dwTimerId);
    if ( dwTimerId == TIMER_BLOCK_DETAIL && m_pBlockDetailWnd )
    {
        m_pBlockDetailWnd->SetVisible(0);
        KillTimer(TIMER_BLOCK_DETAIL);
    }
}

// slot 11 (0x864810)
char CPSTitle::OnDestroy()
{
    g_World.SetOption(WORLD_OPTION_LOD, 1);
    g_Intro.ReleaseScript();
    return 1;
}

// slot 12 (0x8691B0)
void CPSTitle::UpdateChildrenAndOrder()
{
    CPSOuterInterface::UpdateChildrenAndOrder();

    // Ping round: stamp every ping server, probe all endpoints.
    if ( g_pClientNet->m_dwShardListFormat == 1 )
    {
        m_fPingTimer -= g_fElapsedTime;
        if ( m_fPingTimer < 0.0f )
        {
            ++m_dwPingStamp;
            for ( LMap<DWORD, SPingServer>::Type::iterator it = m_pingServers.begin(); it != m_pingServers.end(); ++it )
                it->second.dwRefreshStamp = m_dwPingStamp;
            m_pingClient.PingTarget(PING_ALL_ENDPOINTS);
            m_fPingTimer = kPingIntervalSec;
        }
    }

    // Shard list refresh while the server list window is shown.
    if ( FindControl(CONTROL_SERVER_LIST_WINDOW)->IsVisible() )
    {
        m_fServerListRefresh -= g_fElapsedTime;
        if ( m_fServerListRefresh < 0.0f )
            RequestServerList(0);
    }

    m_fLoginCooldown -= g_fElapsedTime;

    // The intro camera path drives the main frame's camera.
    SGFXCamera& camera = g_pMainFrame->m_Camera;
    if ( m_pCamera->duration != 0.0f )
    {
        m_pCamera->Advance(g_fElapsedTime);
        camera.vLookAt.x = m_pCamera->pos[0];
        camera.vLookAt.y = m_pCamera->pos[1];
        camera.vLookAt.z = m_pCamera->pos[2];
        camera.fPitch    = m_pCamera->trackValue[0];
        camera.fYaw      = m_pCamera->trackValue[1];
        camera.fRoll     = m_pCamera->trackValue[2];
        camera.fDistance = m_pCamera->trackValue[3];
        DispatchOptionalClientCallback(&camera.vLookAt, &camera.vDirection, &camera.vUp);
    }
    g_World.UpdateWorld(&camera);

    // The intro camera reached its end: the login form.
    if ( m_nState == STATE_INTRO && m_pCamera->curTime == m_pCamera->duration )
        ShowLoginForm();

    if ( g_bUnityServer )
    {
        CIFSliderCtrl* pSlider = static_cast<CIFSliderCtrl*>(FindControl(CONTROL_UNITY_SLIDER));
        const CIFScrollBar* pScrollBar = static_cast<CIFScrollBar*>(FindControl(CONTROL_UNITY_SCROLL));
        pSlider->SetPos(pScrollBar->m_nPos, TRUE);
    }

    if ( CGWnd* pScriptWnd = g_Intro.GetScriptWnd() )
        pScriptWnd->UpdateChildrenAndOrder();
}

// slot 13 (0x869430)
int CPSTitle::DispatchEnabledPhases()
{
    CPSOuterInterface::DispatchEnabledPhases();
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 1);
    return g_World.Draw(0);
}

// slot 17 (0x8658C0)
char CPSTitle::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message != WM_LBUTTONDOWN || m_nState != STATE_INTRO )
        return 0;
    ShowLoginForm();
    return 1;
}

// 0x864840
void CPSTitle::RequestServerList(BYTE bRequested)
{
    m_bServerListRequested = bRequested;
    g_pClientNet->RequestShardList();
    m_fServerListRefresh = kServerListRefreshSec;
}

// 0x864C80 (command 44)
void CPSTitle::OnServerListOpen()
{
    SetServerListVisible(1, 0);
}

// 0x864CA0 (command 55)
void CPSTitle::OnServerListClose()
{
    SetServerListVisible(0, 0);
}

// 0x864C90 (command 12)
void CPSTitle::OnQuitClicked()
{
    ChangeProcess(&g_CPSQuitRuntimeClass);
}

// 0x869460 (command 11)
void CPSTitle::SubmitLogin()
{
    if ( !m_bLoginPending && m_nState == STATE_LOGIN )
        RequestLogin();
}

// 0x865210 (message 0x8064)
int CPSTitle::HandleLoginConfirmation(int /*wParam*/, int /*lParam*/)
{
    if ( m_nState == STATE_LOGIN_CONFIRM && CGWnd::GetMessageSenderControlId() == CONTROL_LOGIN_CONFIRM )
    {
        ChangeProcess(&g_CPSCharacterSelectRuntimeClass);
        static_cast<CPSOuterInterface*>(g_pMainFrame->m_pNextProcess)->m_nEntryMode = 0;
    }
    AdjustInputLockCount(0);
    return 0;
}

// 0x864CB0 (notify 0x806D from control 51)
int CPSTitle::OnServerListRowNotify(const SControlNotify* pNotify, int /*nUnused*/)
{
    return static_cast<CIFOListCtrl*>(FindControl(CONTROL_SERVER_LIST))->SetSelectedRow(pNotify->nValue);
}

// 0x864CE0 (notify 0x806B from control 54)
int CPSTitle::OnServerSliderScrolled(const SControlNotify* pNotify, int /*nUnused*/)
{
    static_cast<CIFOListCtrl*>(FindControl(CONTROL_SERVER_LIST))->SetFirstVisibleRow(pNotify->nValue);
    return pNotify->nValue;   // the original returns SetFirstVisibleRow's EAX residue (unused by the dispatcher)
}

// 0x864D10 (notify 0x806B from control 76)
int CPSTitle::OnUnitySliderScrolled(const SControlNotify* pNotify, int /*nUnused*/)
{
    CIFScrollBar* pScrollBar = static_cast<CIFScrollBar*>(FindControl(CONTROL_UNITY_SCROLL));
    pScrollBar->SetPos(pNotify->nValue);
    return pNotify->nValue;   // the original returns SetPos's EAX residue (unused by the dispatcher)
}

// =====================================================================================================
// The login screen: packets, creation, the server list and the login form.
// =====================================================================================================

// 0x00EEDBC0
CPSTitle* CPSTitle::s_pNoAccountBoxOwner = NULL;

namespace
{
    const wchar_t kEmptyText[]          = L"";                            // 0xE17460
    const wchar_t kServerTag[]          = L"#$T";                         // marks a tagged server name
    const float   kFadeSeconds          = 0.5f;                           // 0xE1B7E0
    const float   kLoginCooldownSec     = 3.0f;
    const float   kNoPingYetSec         = 100000.0f;                      // 0xE1B8A8: no ping before 0xA106
    const float   kIntroFadeSeconds     = 3.0f;
    const float   kIntroFadeElapsed     = -15.0f;
    const double  kPercent              = 0.01f;                          // the float constant, promoted
    const double  kBlockButtonFactorX   = 0.4f;                           // 0xDD9260
    const double  kBlockButtonFactorY   = 0.3f;                           // 0xDD9258
    // The world's time of day for the title (0xDD8EF4, 0xDD8EF0, 0xDD8EEC, 0xDD8EE8): one at random.
    const float   kTitleTimesOfDay[4]   = { 0.20833333f, 0.58333331f, 0.75f, 0.95833331f };
    const char    kRegistryKey[]        = "Software\\Joymax\\Silkroad";
    const char    kRecentServerValue[]  = "RECENTSERVER";
    const char    kBrowser[]            = "IEXPLORE.EXE";

    // The default intro camera key (when the intro has none): region 0x694E.
    const WORD    kIntroRegionId        = 0x694E;

    // Server list colours.
    const DWORD   kRowColor             = 0xFFFFFFFF;
    const DWORD   kTaggedRowColor       = 0xFFFFDC50;
    const DWORD   kPingColor            = 0xFFC8C8C8;
    const DWORD   kTestServerColor      = 0xFFC0BDFF;
    const DWORD   kExcellentColor       = 0xFF6DFFEF;
    const DWORD   kCrowdedColor         = 0xFFFFDA49;
    const DWORD   kFullColor            = 0xFFFF5858;
    const DWORD   kFullServiceColor     = 0xFFFFB541;
    const DWORD   kVersionColor         = 0xFFFF8080;
    const DWORD   kBlackOverlay         = 0xFF000000;

    // Notification 0xFF1 (gateway connection) results.
    enum
    {
        CONNECT_OK              = 1,
        CONNECT_BAD_VERSION     = 2,
        CONNECT_NOT_SERVICE     = 3,
        CONNECT_FAILED          = 4,
    };
    // Notification 0xFF3 (login) results (the second dword); 3 has a sub-result (the first dword).
    enum
    {
        LOGIN_OK                    = 1,
        LOGIN_WRONG_PASSWORD        = 2,
        LOGIN_ACCOUNT_ERROR         = 3,
        LOGIN_ALREADY_CONNECTED     = 4,
        LOGIN_SERVER_ERROR_5        = 5,
        LOGIN_SERVER_BUSY           = 6,
        LOGIN_SERVER_ERROR_7        = 7,
        LOGIN_SERVER_ERROR_8        = 8,
        LOGIN_SERVER_ERROR_9        = 9,
        LOGIN_SERVER_ERROR_10       = 10,
        LOGIN_IP_LIMIT              = 11,
        LOGIN_BILLING_FAILED        = 12,
        LOGIN_BILLING_RELATED       = 13,
        LOGIN_ADULT_ONLY            = 14,
        LOGIN_TEEN_OVER_ONLY        = 15,
        LOGIN_TEEN_SERVER_ADULT     = 16,

        ACCOUNT_BLOCKED             = 1,
        ACCOUNT_CONNECT_IMPOSSIBLE  = 2,
        ACCOUNT_NO_INFO             = 3,
        ACCOUNT_FREE_USER_BLOCKED   = 4,

        CONFIRM_CODE_WRONG          = 2,   // 0x1003 detail
    };

    const wchar_t* GetUiText(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    int ClampToZero(int nValue)
    {
        return nValue < 0 ? 0 : nValue;
    }
}

// 0x867830
void CPSTitle::SServerEntry::AssignShard(const SShardInfo& shard)
{
    SShardInfo::operator=(shard);
    MultiToWide(strName.c_str(), &strDisplayName);
    int nTag = (int)strDisplayName.find(kServerTag, 0, 3);
    if ( nTag >= 0 )
    {
        bTaggedServer = 1;
        strDisplayName = strDisplayName.substr(0, nTag);
    }
    else
    {
        bTaggedServer = 0;
    }
}

// 0x864790
bool CPSTitle::EndsWithWideSubstring(const wchar_t* psz, const wchar_t* pszSuffix)
{
    const wchar_t* pCurrent = psz;
    const wchar_t* pNext = CharNextW(psz);
    size_t nSuffixLength = wcslen(pszSuffix);
    if ( !*psz )
        return false;
    while ( *pNext || wcsncmp(pCurrent, pszSuffix, nSuffixLength) )
    {
        pCurrent = CharNextW(pCurrent);
        pNext = CharNextW(pCurrent);
        if ( !*pCurrent )
            return false;
    }
    return true;
}

void CPSTitle::FadeControl(int nControlId, unsigned char byEndAlpha)
{
    CIFWnd* pWnd = FindControl(nControlId);
    pWnd->SetFadeMode(pWnd->m_currentAlpha, byEndAlpha, kFadeSeconds, 0.0f, 1);
}

// slot 6 (0x86BFC0)
int CPSTitle::ReturnZeroForArgument(void* pArg)
{
    CMsgStreamBuffer* pMsg = static_cast<CMsgStreamBuffer*>(pArg);
    DWORD dwResult = 0;
    DWORD dwDetail = 0;
    if ( pMsg->m_wMsgID != MSG_PING_SERVER_LIST )
    {
        if ( pMsg->m_nWritten < 8 )
        {
            pMsg->m_nRead = pMsg->m_nWritten;   // skip the body
            return 0;
        }
        pMsg->ReadBytes(&dwResult, sizeof(dwResult));
        pMsg->ReadBytes(&dwDetail, sizeof(dwDetail));
    }
    WORD wResultLow = LOWORD(dwResult);
    WORD wResultHigh = HIWORD(dwResult);

    switch ( pMsg->m_wMsgID )
    {
    case MSG_CONNECT_RESULT:
        switch ( dwResult )
        {
        case CONNECT_OK:
            RequestServerList(1);
            if ( g_pClientNet->m_dwShardListFormat == 1 )
                g_pClientNet->RequestShardListPing();
            break;
        case CONNECT_BAD_VERSION:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_VERSION");
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        case CONNECT_NOT_SERVICE:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_NOT_SERVICE_TIME");
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        case CONNECT_FAILED:
            ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", L'C', dwResult);
            ChangeProcess(&g_CPSQuitRuntimeClass);
            break;
        default:
            return 0;
        }
        break;

    case MSG_SHARD_LIST:
        PopulateServerList();
        break;

    case MSG_LOGIN_RESULT:
        AdjustInputLockCount(0);
        switch ( dwDetail )
        {
        case LOGIN_OK:
            if ( m_pBlockDetailWnd )
                m_pBlockDetailWnd->SetVisible(0);
            SelectServer();
            break;
        case LOGIN_WRONG_PASSWORD:
        {
            wchar_t szText[128];
            swprintf_s(szText, 128, GetUiText(L"UIIT_STT_GLOBAL_PASSWORD_INPUT_ERROR"), wResultLow, wResultHigh);
            ShowErrorMessage(szText, GetLogTextColor());
            break;
        }
        case LOGIN_ACCOUNT_ERROR:
            switch ( dwResult )
            {
            case ACCOUNT_BLOCKED:
            {
                std::string strReasonA;
                std::string strEndTimeA;
                g_pClientNet->GetBlockInfo(&strReasonA, &strEndTimeA);
                LWString strReason = MultiToLWString(strReasonA.c_str());
                LWString strEndTime = MultiToLWString(strEndTimeA.c_str());
                if ( EndsWithWideSubstring(strReason.c_str(), L"#") )
                {
                    // "reason#link#": the link goes to the "[Block Detail]" button.
                    // FindWideSubstring returns a byte offset: the character index is half of it (the
                    // original uses the byte offset, so the split lands at twice the '#' position and
                    // past the middle it throws).
                    int nSplit = FindWideSubstring(strReason.c_str(), L"#") / (int)sizeof(wchar_t);
                    if ( nSplit != (int)strReason.size() - 1 )
                    {
                        m_strBlockLink = strReason;
                        m_strBlockLink.erase(0, nSplit + 1);
                        m_strBlockLink.resize(m_strBlockLink.size() - 1);
                    }
                    strReason.erase(nSplit);

                    RECT rcTitle;
                    FindControl(CONTROL_TITLE_BOTTOM)->GetRect(&rcTitle);   // {x, y, cx, cy}
                    RECT rcButton;
                    rcButton.left   = (int)(rcTitle.right * kBlockButtonFactorX + rcTitle.left);
                    rcButton.top    = (int)(rcTitle.bottom * kBlockButtonFactorY + rcTitle.top);
                    rcButton.right  = 120;
                    rcButton.bottom = 30;
                    if ( m_pBlockDetailWnd )
                    {
                        m_pBlockDetailWnd->SetVisible(1);
                    }
                    else
                    {
                        m_pBlockDetailWnd = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass,
                                                                                  &rcButton, CONTROL_BLOCK_DETAIL, 0));
                        // The font record outlives the button: it is made once and kept (the original
                        // builds it on the stack, so the button keeps a handle into a dead frame, and
                        // leaks its GDI faces on every first block message).
                        static SNGFont s_font;
                        static bool s_bFontCreated = false;
                        if ( !s_bFontCreated )
                        {
                            s_font.CreateFaces(2, 10, WideToLString(GetUiText(L"UIC_STT_FONTNAME")).c_str(), 0, 0, 0);
                            s_bFontCreated = true;
                        }
                        m_pBlockDetailWnd->SetFontHandle((int)(INT_PTR)&s_font);
                        m_pBlockDetailWnd->SetLayoutValue1(0);
                        m_pBlockDetailWnd->SetText(L"[Block Detail]");
                    }
                    m_bBlockLinkOpened = 0;
                    KillTimer(TIMER_BLOCK_DETAIL);
                    AddTimer(TIMER_BLOCK_DETAIL, BLOCK_DETAIL_SHOW_MS);
                }
                wchar_t szText[512];
                swprintf_s(szText, 512, L"%s\n%s%s\n%s%s", GetUiText(L"UIO_MSG_ERROR_ACCOUNT_STOP"),
                           GetUiText(L"UIO_MSG_ERROR_ACCOUNT_STOP_BLOCK"), strReason.c_str(),
                           GetUiText(L"UIO_MSG_ERROR_ACCOUNT_BLOCK_TIME"), strEndTime.c_str());
                ShowErrorMessage(szText, GetLogTextColor());
                break;
            }
            case ACCOUNT_CONNECT_IMPOSSIBLE:
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_ACCOUNT_CONNECT_IMPOSSIBILE");
                break;
            case ACCOUNT_NO_INFO:
            {
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_THERE_IS_NO_ACCOUNT_INFO");
                m_nState = STATE_NO_ACCOUNT;
                RECT rcBox;
                rcBox.right  = 348;
                rcBox.bottom = 144;
                rcBox.left   = (GetCurrentDisplayConfig()->nScreenWidth - rcBox.right) / 2;
                rcBox.top    = (GetCurrentDisplayConfig()->nScreenHeight - rcBox.bottom) / 2;
                s_pNoAccountBoxOwner = this;
                CIFMessageBox* pBox = static_cast<CIFMessageBox*>(
                    CGWnd::CreateWnd(g_pMainFrame->m_pProcess, &g_CIFMessageBoxRuntimeClass, &rcBox,
                                     CONTROL_NO_ACCOUNT_BOX, 0));
                pBox->SwitchBoxType(CIFMessageBox::LAYOUT_INFORMATION);
                // The alternate button runs the "default" parameter: the home-page opener.
                CIFMessageBox::PFN_ACTION pfnOpenHomePage = &CPSTitle::OpenUrlInBrowser;
                pBox->SetupMessageBox(CIFMessageBox::MSGBOX_NO_ACCOUNT, (DWORD_PTR)pfnOpenHomePage);
                break;
            }
            case ACCOUNT_FREE_USER_BLOCKED:
                ShowLocalizedMessageBox(L"UIO_MSG_ERROR_GRATIS_USER_BLOCKED");
                break;
            default:
                return 0;
            }
            break;
        case LOGIN_ALREADY_CONNECTED:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_OVERLAP");
            break;
        case LOGIN_SERVER_ERROR_5:
        case LOGIN_SERVER_ERROR_7:
        case LOGIN_SERVER_ERROR_8:
        case LOGIN_SERVER_ERROR_9:
        case LOGIN_SERVER_ERROR_10:
            ShowCodedError(L"UIO_MSG_ERROR_SEVER_CONNECT", L'C', dwDetail);
            break;
        case LOGIN_SERVER_BUSY:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_SERVER_BUSY_CONNECT_IMPOSSIBILE");
            break;
        case LOGIN_IP_LIMIT:
            ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CONTENT_FAIL_INSUFFICIENT_IP");
            break;
        case LOGIN_BILLING_FAILED:
            ShowLocalizedError(L"UIIO_CLIENT_START_CONTENT_FAIL_BILLING_FAILED", 0xFFFFFFFF);
            break;
        case LOGIN_BILLING_RELATED:
            ShowLocalizedError(L"UIIO_CLIENT_START_CONTENT_FAIL_BILLING_RELATED", 0xFFFFFFFF);
            break;
        case LOGIN_ADULT_ONLY:
            ShowLocalizedMessageBox(L"UIIO_SMERR_ADULT_ONLY_SERVER");
            break;
        case LOGIN_TEEN_OVER_ONLY:
            ShowLocalizedMessageBox(L"UIIO_SMERR_TEENOVER_ONLY_SERVER");
            break;
        case LOGIN_TEEN_SERVER_ADULT:
            ShowLocalizedMessageBox(L"UITT_TEENSERVER_ERRMGS_ADULT");
            break;
        default:
            return 0;
        }
        break;

    case MSG_SERVER_NOTICE:
        HandleDisconnect(pMsg);
        break;

    case MSG_CONFIRM_CODE:
        if ( g_pClientNet )
        {
            const SConfirmCodeImageView* pImage = g_pConfirmCodeImage;
            static_cast<CIFConfirmbox*>(FindControl(CONTROL_CONFIRM_CODE_BOX))->LoadConfirmationBitmap(
                pImage->wWidth, pImage->wHeight, pImage->wPackedSize, pImage->wDataSize, pImage->abyData);
            m_bLoginPending = 1;
            FindControl(CONTROL_CONFIRM_CODE_BOX)->SetVisible(1);
            FindControl(CONTROL_CONFIRM_CODE_BOX)->SetEnabled(1);
            CIFConfirmbox* pBox = static_cast<CIFConfirmbox*>(FindControl(CONTROL_CONFIRM_CODE_BOX));
            pBox->SetVisible(1);
            pBox->SetEnabled(1);
            pBox->ResetInput();
        }
        break;

    case MSG_CONFIRM_CODE_RESULT:
        AdjustInputLockCount(0);
        if ( dwDetail == CONFIRM_CODE_WRONG )
        {
            wchar_t szText[128];
            swprintf_s(szText, 128, GetUiText(L"UIIT_STT_GLOBAL_AUTHENTICATION_INPUT_ERROR"), wResultLow,
                       wResultHigh);
            ShowErrorMessage(szText, GetLogTextColor());
        }
        m_bLoginPending = 0;
        FindControl(CONTROL_CONFIRM_CODE_BOX)->SetVisible(m_bLoginPending);
        break;

    case MSG_PING_SERVER_LIST:
    {
        m_pingServers.clear();
        m_pingClient.Close();
        m_pingClient.Open(g_pMainFrame->GetHWnd(), WM_PING_REPLY);
        BYTE byCount = 0;
        pMsg->ReadBytes(&byCount, sizeof(byCount));
        for ( int nIndex = 0; nIndex < byCount; ++nIndex )
        {
            BYTE  byId = 0;
            DWORD dwAddress = 0;
            pMsg->ReadBytes(&byId, sizeof(byId));
            pMsg->ReadBytes(&dwAddress, sizeof(dwAddress));
            SPingServer& server = m_pingServers[byId];
            server.wIndex = (WORD)nIndex;
            server.strLatency = L"N/A";
            char szHost[256];
            sprintf_s(szHost, 255, "%d.%d.%d.%d", dwAddress & 0xFF, (dwAddress >> 8) & 0xFF,
                      (dwAddress >> 16) & 0xFF, dwAddress >> 24);
            std::string strHost(szHost);
            m_pingClient.AddTarget((WORD)nIndex, strHost, PING_SERVER_PORT);
        }
        m_fPingTimer = 0.0f;
        break;
    }

    default:
        pMsg->m_nRead = pMsg->m_nWritten;   // skip the body
        break;
    }
    return 0;
}

// slot 10 (0x86B190)
char CPSTitle::OnCreate(int nParam)
{
    BSDebugOutput("CPSTitle::OnCreate (%d)", nParam);
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot6();
    m_fPingTimer = kNoPingYetSec;
    if ( g_Game.m_settings.dwLanguage == 1 )
    {
        g_pClientNet->SetShardListFormat(1);
        g_pClientNet->RequestShardListPing();
    }
    else if ( g_Game.m_settings.dwLanguage == 5 )
    {
        g_pClientNet->SetShardListFormat(4);
        g_pClientNet->RequestShardListPing();
    }
    else
    {
        g_pClientNet->SetShardListFormat(4);
    }
    g_nOuterScreenFlag = 1;   // setter 0x849C50
    g_World.SetOption(WORLD_OPTION_LOD, 0);
    g_World.SetTimeOfDay(kTitleTimesOfDay[rand() % 4], 0);

    m_bChannelListShown = 0;
    m_strSelectedChannel = GetUiText(L"UILM_STT_CHANNEL_01");
    m_fLoginCooldown = 0.0f;
    m_bServerListPending = 0;
    m_bServerListReceived = 0;
    m_bServerListRequested = 0;

    // The layouts of resinfo\pstitle.txt.
    m_resource.SetResourceNameAndHash("resinfo\\pstitle.txt");
    m_resource.CreateControlsFromLayout(LString("Title"), this);
    m_resource.CreateControlsFromLayout(LString("Login"), FindControl(CONTROL_LOGIN_WINDOW));
    m_resource.CreateControlsFromLayout(LString("Server"), FindControl(CONTROL_SERVER_LIST_WINDOW));
    m_resource.CreateControlsFromLayout(LString("Slider"), FindControl(CONTROL_SERVER_SLIDER));
    m_resource.CreateControlsFromLayout(LString("Channel"), FindControl(CONTROL_CHANNEL_LIST));
    m_resource.CreateControlsFromLayout(LString("ChannelList"), FindControl(CONTROL_CHANNEL_LIST_FRAME));
    m_resource.CreateControlsFromLayout(LString("Validate"), this);
    FindControl(CONTROL_UNITY_WINDOW)->SetVisible(0);

    // The unity-server window, when event\unity_server.txt opens it.
    LString strUnityPath(g_Game.m_settings.strMediaPath);
    strUnityPath += "event\\unity_server.txt";
    g_bUnityServer = LoadServerList(strUnityPath.c_str());
    if ( g_bUnityServer )
    {
        m_resource.CreateControlsFromLayout(LString("UnityServer"), FindControl(CONTROL_UNITY_WINDOW));
        m_resource.CreateControlsFromLayout(LString("Unity_Slider"), FindControl(CONTROL_UNITY_SLIDER));
        CIFScrollBar* pScrollBar = static_cast<CIFScrollBar*>(FindControl(CONTROL_UNITY_SCROLL));
        CIFSliderCtrl* pSlider = static_cast<CIFSliderCtrl*>(FindControl(CONTROL_UNITY_SLIDER));
        pSlider->SetHorizontal(0);
        pSlider->BindSliderControls(static_cast<CIFButton*>(FindControl(CONTROL_UNITY_SLIDER_UP)),
                                    static_cast<CIFButton*>(FindControl(CONTROL_UNITY_SLIDER_DOWN)),
                                    static_cast<CIFButton*>(FindControl(CONTROL_UNITY_SLIDER_THUMB)));
        pSlider->SetTrackLength(234);
        pScrollBar->SetVisible(0);
        // A CIFTextBox: one SetText fills it with several wrapped rows, scrolled by bar 71.
        CIFTextBox* pText = static_cast<CIFTextBox*>(FindControl(CONTROL_UNITY_TEXT));
        pText->SetText(GetUiText(L"UIO_STT_UNITY_SERVER_CHANGE_WINDOW"));
        pText->SetScrollBar(pScrollBar);
        pSlider->SetPos(pScrollBar->m_nPos, TRUE);
        pSlider->SetRange(pScrollBar->GetMin(), pScrollBar->m_nMax - 4, pScrollBar->GetLineStep(), TRUE);
    }

    SetInputBlockExceptions(1, FindControl(CONTROL_QUIT_BUTTON));
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_TOP), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_BOTTOM), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_FADE_1), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_FADE_2), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_LOGIN_BACKGROUND), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_TITLE_LOGO), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_LOGIN_FRAME), 0);
    ScaleInterfaceToViewport(FindControl(CONTROL_LOGIN_CONFIRM), 0);
    LayoutLoginControls();
    // The log box: 15-pixel rows (inlined setter 0x638C20).
    static_cast<CIFTextBox*>(FindControl(CONTROL_LOG_TEXTBOX))->SetRowHeight(15);

    // Start state: the title covered in black, the login parts hidden and transparent.
    CIFStatic* pFade1 = static_cast<CIFStatic*>(FindControl(CONTROL_TITLE_FADE_1));
    pFade1->SetOverlayColor(kBlackOverlay);
    pFade1->SetAlpha(255);
    CIFStatic* pFade2 = static_cast<CIFStatic*>(FindControl(CONTROL_TITLE_FADE_2));
    pFade2->SetOverlayColor(kBlackOverlay);
    pFade2->SetAlpha(255);
    FindControl(CONTROL_TITLE_LOGO)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_WINDOW)->SetVisible(0);
    FindControl(CONTROL_SERVER_LIST_WINDOW)->SetVisible(0);
    if ( g_bUnityServer )
        FindControl(CONTROL_UNITY_WINDOW)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_BUTTON)->SetVisible(0);
    FindControl(CONTROL_QUIT_BUTTON)->SetVisible(0);
    FindControl(CONTROL_SERVER_LIST_OK)->SetVisible(0);
    FindControl(CONTROL_SERVER_LIST_CANCEL)->SetVisible(0);
    FindControl(CONTROL_CHANNEL_LIST)->SetAlpha(0);
    FindControl(CONTROL_SERVER_LIST_WINDOW)->SetAlpha(0);
    FindControl(CONTROL_SERVER_LIST_OK)->SetAlpha(0);
    FindControl(CONTROL_SERVER_LIST_CANCEL)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_FRAME)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_WINDOW)->SetAlpha(0);
    FindControl(CONTROL_LOGIN_BUTTON)->SetAlpha(0);
    FindControl(CONTROL_QUIT_BUTTON)->SetAlpha(0);

    // The server list, its slider.
    CIFSliderCtrl* pServerSlider = static_cast<CIFSliderCtrl*>(FindControl(CONTROL_SERVER_SLIDER));
    pServerSlider->SetHorizontal(0);
    pServerSlider->BindSliderControls(static_cast<CIFButton*>(FindControl(CONTROL_SERVER_SLIDER_UP)),
                                      static_cast<CIFButton*>(FindControl(CONTROL_SERVER_SLIDER_DOWN)),
                                      static_cast<CIFButton*>(FindControl(CONTROL_SERVER_SLIDER_THUMB)));
    pServerSlider->SetTrackLength(246);
    CIFOListCtrl* pList = static_cast<CIFOListCtrl*>(FindControl(CONTROL_SERVER_LIST));
    pList->SetMaxVisibleRows(13);
    pList->AddColumn(15, 120);    // server name
    pList->AddColumn(100, 45);    // ping
    pList->AddColumn(152, 45);    // status
    pList->SetHighlightRect(0, 0, 204, 20);
    pList->SetSelectionTexture(LString("interface\\outer\\server_select.ddj"));
    pList->SetHoverTexture(LString("interface\\outer\\server_rollover.ddj"));
    pList->SetColumnAlignment(COLUMN_PING, 2);

    CIFStatic* pConfirm = static_cast<CIFStatic*>(FindControl(CONTROL_LOGIN_CONFIRM));
    pConfirm->SetOverlayColor(kBlackOverlay);
    pConfirm->SetFadeMode(255, 0, kFadeSeconds, 0.0f, 1);

    // The recent server (registry), the channel, the account.
    BYTE abyRecentServer[256];
    DWORD cbRecentServer = 255;
    if ( ReadRegistryString(HKEY_CURRENT_USER, kRegistryKey, kRecentServerValue, abyRecentServer, &cbRecentServer) )
        MultiToWide(reinterpret_cast<LPCSTR>(abyRecentServer), &g_Game.m_settings.strRecentServer);
    else
        g_Game.m_settings.strRecentServer.assign(kEmptyText, (size_t)0);
    FindControl(CONTROL_CHANNEL_TEXT)->SetText(m_strSelectedChannel.c_str());
    static_cast<CIFStatic*>(FindControl(CONTROL_CHANNEL_EXPLANATION))->SetTextFormatted(
        GetUiText(L"UILM_MSG_SELECTED_CHANNEL_EXPLANATION"), m_strSelectedChannel.c_str());
    CIFEdit* pAccount = static_cast<CIFEdit*>(FindControl(CONTROL_ACCOUNT_EDIT));
    pAccount->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    pAccount->SetText(g_Game.m_settings.strAccountId.c_str());
    CIFEdit* pPassword = static_cast<CIFEdit*>(FindControl(CONTROL_PASSWORD_EDIT));
    pPassword->AddStyle(2);   // CIFWnd style: masked
    pPassword->AddEditStyle(0x08 | CIFEdit::EDIT_STYLE_NOTIFY_KEYS);   // (bit 0x08 is not read by CIFEdit)
    FindControl(CONTROL_SERVER_NAME)->SetText(g_Game.m_settings.strRecentServer.c_str());

    // The client version, bottom left.
    RECT rcVersion;
    rcVersion.left   = 5;
    rcVersion.top    = GetCurrentDisplayConfig()->nScreenHeight - 25;
    rcVersion.right  = 80;
    rcVersion.bottom = 20;
    CIFStatic* pVersion = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcVersion, 0, 0));
    DWORD dwVersion = g_Game.m_settings.dwClientVersion + 1000;
    pVersion->FontTexture().SetAllColorSlots(kVersionColor);
    pVersion->SetTextFormatted(L"Ver %d.%03d", dwVersion / 1000, dwVersion % 1000);

    // Language 3: the Intel Centrino logo in the bottom title picture's corner.
    if ( g_Game.m_settings.dwLanguage == 3 )
    {
        SIZE sizeTitle;
        FindControl(CONTROL_TITLE_BOTTOM)->GetSize(&sizeTitle);
        RECT rcLogo;
        rcLogo.left   = sizeTitle.cx - 65;
        rcLogo.top    = sizeTitle.cy - 75;
        rcLogo.right  = 62;
        rcLogo.bottom = 72;
        CIFStatic* pLogo = static_cast<CIFStatic*>(CGWnd::CreateWnd(FindControl(CONTROL_TITLE_BOTTOM),
                                                                   &g_CIFStaticRuntimeClass, &rcLogo, 0, 0));
        pLogo->SetPrimaryTextureName(LString("interface\\outer\\intel_centrino.ddj"), 0, 0);
    }

    // The intro camera ends where the main frame's camera starts.
    m_pCamera->Reset();
    WORD wRegionId = kIntroRegionId;
    D3DXVECTOR3 vPosition(1035.6f, 126.8f, 2134.7f);              // 0xDD8D98 / 0xDD8D94 / 0xDD8D90
    float afTrack[4] = { -0.334f, 5.894f, 0.017f, 10.0f };        // 0xDD8D8C / 0xDD8D88 / 0xDD8D84 / 0xD81A88
    g_Intro.GetLastCameraKeyframe(&wRegionId, &vPosition, afTrack);
    SetOriginRegion(wRegionId);
    SGFXCamera& camera = g_pMainFrame->m_Camera;
    camera.vLookAt   = vPosition;
    camera.fPitch    = afTrack[0];
    camera.fYaw      = afTrack[1];
    camera.fRoll     = afTrack[2];
    camera.fDistance = afTrack[3];

    FindControl(CONTROL_CHANNEL_LIST)->SetVisible(0);
    FindControl(CONTROL_HIDDEN_104)->SetVisible(0);
    FindControl(CONTROL_CHANNEL_TEXT)->SetVisible(0);
    FindControl(CONTROL_CHANNEL_BUTTON)->SetVisible(0);
    FindControl(CONTROL_CHANNEL_EXPLANATION)->SetVisible(0);
    g_pSoundBody->SetMusicPriority(g_Game.m_settings.strTitleMusic.c_str(), 0, 1);   // slot 21

    // Entry mode 0 (from the logo screen): the intro; 1 (back from the character select): the form.
    if ( m_nEntryMode == 0 )
        ResetLoginView();
    else if ( m_nEntryMode == 1 )
        ShowLoginForm();

    m_strBlockLink = *g_TextStringManager.GetText(L"UIO_MSG_ERROR_ACCOUNT_BLOCK_LINK");

    // The confirmation-code box below the top title picture, hidden.
    CIFWnd* pCodeBox = FindControl(CONTROL_CONFIRM_CODE_BOX);
    SIZE sizeBox;
    pCodeBox->GetSize(&sizeBox);
    SIZE sizeTop;
    FindControl(CONTROL_TITLE_TOP)->GetSize(&sizeTop);
    pCodeBox->TranslateSubtree(0, sizeTop.cy - 2);
    SIZE sizeFade;
    FindControl(CONTROL_TITLE_FADE_2)->GetSize(&sizeFade);
    FindControl(CONTROL_TITLE_TOP)->GetSize(&sizeTop);
    pCodeBox->SetExtentAlias(sizeBox.cx, sizeBox.cy - sizeFade.cy - sizeTop.cy + 2);
    pCodeBox->SetVisible(0);
    return 1;
}

// 0x864870
void CPSTitle::SetServerListVisible(BYTE bShow, BYTE bQuiet)
{
    if ( m_bChannelListShown )
        return;
    if ( m_bServerListPending )
    {
        bShow = 1;
        m_bServerListPending = 0;
    }
    if ( FindControl(CONTROL_SERVER_LIST_WINDOW)->IsVisible() == bShow && !bQuiet )
        return;

    AdjustInputLockCount(1);
    if ( bShow )
    {
        RequestServerList(1);
        CIFOListCtrl* pList = static_cast<CIFOListCtrl*>(FindControl(CONTROL_SERVER_LIST));
        pList->SetSelectedRow(pList->FindRowByText(COLUMN_NAME, FindControl(CONTROL_SERVER_NAME)->GetText()));
        FadeControl(CONTROL_SERVER_LIST_WINDOW, 255);
        FadeControl(CONTROL_SERVER_LIST_OK, 255);
        FadeControl(CONTROL_SERVER_LIST_CANCEL, 255);
        if ( g_bUnityServer )
            FadeControl(CONTROL_UNITY_WINDOW, 255);
        FadeControl(CONTROL_LOGIN_FRAME, 0);
        FadeControl(CONTROL_LOGIN_WINDOW, 0);
        FadeControl(CONTROL_LOGIN_BUTTON, 0);
        FadeControl(CONTROL_QUIT_BUTTON, 0);
        if ( !bQuiet )
            g_pSoundBody->PlayUiSound(L"snd_window_open");
    }
    else
    {
        FadeControl(CONTROL_SERVER_LIST_WINDOW, 0);
        FadeControl(CONTROL_SERVER_LIST_OK, 0);
        FadeControl(CONTROL_SERVER_LIST_CANCEL, 0);
        FadeControl(CONTROL_LOGIN_FRAME, 255);
        FadeControl(CONTROL_LOGIN_WINDOW, 255);
        FadeControl(CONTROL_LOGIN_BUTTON, 255);
        FadeControl(CONTROL_QUIT_BUTTON, 255);
        if ( g_bUnityServer )
            FadeControl(CONTROL_UNITY_WINDOW, 255);
        if ( !bQuiet )
            g_pSoundBody->PlayUiSound(L"snd_window_close");
    }
}

// 0x865490 (command 57)
void CPSTitle::UpdateSelectedChannel()
{
    FindControl(CONTROL_CHANNEL_TEXT)->SetText(m_strSelectedChannel.c_str());
    FadeControl(CONTROL_CHANNEL_LIST, 0);
    m_bChannelListShown = 0;
    static_cast<CIFStatic*>(FindControl(CONTROL_CHANNEL_EXPLANATION))->SetTextFormatted(
        GetUiText(L"UILM_MSG_SELECTED_CHANNEL_EXPLANATION"), m_strSelectedChannel.c_str());
}

// 0x865630
void CPSTitle::ShowLoginForm()
{
    FadeControl(CONTROL_TITLE_FADE_1, 0);
    FadeControl(CONTROL_TITLE_FADE_2, 0);
    FadeControl(CONTROL_TITLE_LOGO, 0);
    FadeControl(CONTROL_LOGIN_BACKGROUND, 255);
    SetServerListVisible(g_Game.m_settings.strRecentServer.empty(), 1);
    FindControl(CONTROL_ACCOUNT_EDIT)->SetFocusWindow();
    m_nState = STATE_LOGIN;
}

// 0x865750 (command 46)
void CPSTitle::ShowChannelSelection()
{
    if ( m_bChannelListShown )
        return;
    // The marker moves to the chosen channel's button unless the channel is the first button's text.
    if ( m_strSelectedChannel.compare(FindControl(CONTROL_CHANNEL_1)->GetText()) != 0 )
    {
        int nButton = 0;
        if ( m_strSelectedChannel.compare(GetUiText(L"UILM_STT_CHANNEL_01")) == 0 )
            nButton = CONTROL_CHANNEL_1;
        else if ( m_strSelectedChannel.compare(GetUiText(L"UILM_STT_CHANNEL_02")) == 0 )
            nButton = CONTROL_CHANNEL_2;
        if ( nButton )
        {
            POINT ptButton;
            FindControl(nButton)->GetPosition(&ptButton);
            FindControl(CONTROL_CHANNEL_MARKER)->MoveTo(ptButton.x, ptButton.y);
        }
    }
    FadeControl(CONTROL_CHANNEL_LIST, 255);
    m_bChannelListShown = 1;
}

// 0x865B10
void CPSTitle::SelectServer()
{
    const wchar_t* pszServer = FindControl(CONTROL_SERVER_NAME)->GetText();
    const wchar_t* pszAccount = FindControl(CONTROL_ACCOUNT_EDIT)->GetText();
    _snwprintf_s(g_szServerName, 128, _TRUNCATE, L"%s", pszServer);
    strcpy_s(g_szScreenShotTag, 128, WideToLString(pszServer).c_str());
    if ( g_pMsgHooker )
        g_pMsgHooker->Slot5((DWORD)(DWORD_PTR)pszAccount);
    WriteRegistryString(HKEY_CURRENT_USER, kRegistryKey, kRecentServerValue,
                        reinterpret_cast<const BYTE*>(WideToLString(pszServer).c_str()));
    m_nState = STATE_LOGIN_CONFIRM;
    FindControl(CONTROL_LOGIN_CONFIRM)->SetFadeMode(0, 255, kFadeSeconds, 0.0f, 1);
    AdjustInputLockCount(1);
}

// 0x865CC0 (command 800)
void CPSTitle::OnBlockDetailClicked()
{
    char szBrowser[MAX_PATH];
    sprintf_s(szBrowser, MAX_PATH, kBrowser);
    wchar_t szLink[MAX_PATH];
    _snwprintf_s(szLink, MAX_PATH, _TRUNCATE, L"%s", m_strBlockLink.c_str());
    if ( m_strBlockLink.empty() )
        return;
    // A second click does nothing: the link counts as opened (the original tests an uninitialised
    // result).
    if ( m_bBlockLinkOpened )
        return;
    HINSTANCE hResult = ShellExecuteA(NULL, "open", szBrowser, WideToLString(szLink).c_str(), NULL, SW_SHOWNORMAL);
    if ( (INT_PTR)hResult >= 32 )
    {
        m_bBlockLinkOpened = 1;
    }
    else
    {
        m_bBlockLinkOpened = 0;
        MessageBoxA(NULL, "Explorer Execute ERROR", "Silkroad Online", MB_OK);
    }
}

// 0x866760
void CPSTitle::LayoutLoginControls()
{
    RECT rcTop;
    FindControl(CONTROL_TITLE_TOP)->GetRect(&rcTop);         // {x, y, cx, cy}
    RECT rcBottom;
    FindControl(CONTROL_TITLE_BOTTOM)->GetRect(&rcBottom);
    int nCentreX = GetCurrentDisplayConfig()->nScreenWidth >> 1;
    int nCentreY = ((rcBottom.top - rcTop.bottom) >> 1) + rcTop.bottom;   // between the two pictures
    int nFormX = nCentreX - 144;
    int nFormY = nCentreY + 6;

    CIFWnd* pFrame = FindControl(CONTROL_LOGIN_FRAME);
    SIZE sizeFrame;
    pFrame->GetSize(&sizeFrame);
    pFrame->MoveTo(nCentreX - (sizeFrame.cx >> 1), nFormY - 120);
    CIFWnd* pLogin = FindControl(CONTROL_LOGIN_WINDOW);
    pLogin->SetPrimaryTextureName(LString("interface\\outer\\login_window_europe.ddj"), 0, 0);
    pLogin->MoveTo(nFormX, nFormY);
    FindControl(CONTROL_LOGIN_BUTTON)->MoveTo(nFormX + 44, nFormY + 150);
    FindControl(CONTROL_QUIT_BUTTON)->MoveTo(nFormX + 153, nFormY + 150);
    FindControl(CONTROL_CHANNEL_EXPLANATION)->SetVisible(0);

    int nListX = ClampToZero(nCentreX - 120);
    int nListY = ClampToZero(nCentreY - 175);
    FindControl(CONTROL_SERVER_LIST_WINDOW)->MoveTo(nListX, nListY);
    FindControl(CONTROL_SERVER_LIST_OK)->MoveTo(nListX + 21, nListY + 350);
    FindControl(CONTROL_SERVER_LIST_CANCEL)->MoveTo(nListX + 130, nListY + 350);

    FindControl(CONTROL_LOG_TEXTBOX)->MoveTo(rcBottom.left + 9, rcBottom.top + 24);
    FindControl(CONTROL_LOG_TEXTBOX)->SetExtentAlias(GetCurrentDisplayConfig()->nScreenWidth, 73);
    FindControl(CONTROL_UNITY_WINDOW)->MoveTo(ClampToZero(nFormX - 319), ClampToZero(nFormY - 169));
}

// 0x866C30
void CPSTitle::SelectServerByName(const wchar_t* pszName)
{
    CIFOListCtrl* pList = static_cast<CIFOListCtrl*>(FindControl(CONTROL_SERVER_LIST));
    DWORD_PTR nOperating = 0;
    int nRow = pList->FindRowByText(COLUMN_NAME, pszName);
    pList->GetCellData(nRow, COLUMN_STATUS, &nOperating);
    if ( nOperating )
    {
        LWString strName;
        pList->GetCellText(nRow, COLUMN_NAME, &strName);
        FindControl(CONTROL_SERVER_NAME)->SetText(strName.c_str());
        g_Game.m_settings.strRecentServer = strName;
        pList->SetSelectedRow(nRow);
    }
    else
    {
        FindControl(CONTROL_SERVER_NAME)->SetText(kEmptyText);
        g_Game.m_settings.strRecentServer.assign(kEmptyText, (size_t)0);
        pList->SetSelectedRow(-1);
    }
}

// 0x866D90 (command 58)
void CPSTitle::SelectFirstChannel()
{
    POINT ptButton;
    FindControl(CONTROL_CHANNEL_1)->GetPosition(&ptButton);
    FindControl(CONTROL_CHANNEL_MARKER)->MoveTo(ptButton.x, ptButton.y);
    m_strSelectedChannel = GetUiText(L"UILM_STT_CHANNEL_01");
}

// 0x866E20 (command 59)
void CPSTitle::SelectSecondChannel()
{
    POINT ptButton;
    FindControl(CONTROL_CHANNEL_2)->GetPosition(&ptButton);
    FindControl(CONTROL_CHANNEL_MARKER)->MoveTo(ptButton.x, ptButton.y);
    m_strSelectedChannel = GetUiText(L"UILM_STT_CHANNEL_02");
}

// 0x866EB0 (command 56)
void CPSTitle::ConfirmServerSelection()
{
    CIFOListCtrl* pList = static_cast<CIFOListCtrl*>(FindControl(CONTROL_SERVER_LIST));
    LWString strName;
    pList->GetCellText(pList->m_nSelectedRow, COLUMN_NAME, &strName);
    SelectServerByName(strName.c_str());
    SetServerListVisible(0, 0);
}

// 0x866F80 (notify 0x806E from control 51)
int CPSTitle::HandleServerSelection(int /*wParam*/, int /*lParam*/)
{
    CIFOListCtrl* pList = static_cast<CIFOListCtrl*>(FindControl(CONTROL_SERVER_LIST));
    if ( m_nState == STATE_LOGIN )
    {
        g_pSoundBody->PlayUiSound(L"snd_button_click");
        int nRow = pList->m_nSelectedRow;
        if ( nRow != -1 )
        {
            LWString strName;
            pList->GetCellText(nRow, COLUMN_NAME, &strName);
            SelectServerByName(strName.c_str());
            SetServerListVisible(0, 0);
        }
    }
    // The original returns an incidental register value (nonzero on every path).
    return 1;
}

// 0x867930
bool CPSTitle::LoadServerList(const char* pszPath)
{
    IFileManager* pFM = g_Game.m_pMediaFM;
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                 // slot 11
    if ( hFile == INVALID_HANDLE_VALUE )
        return false;
    g_GlobalDataManager.GetUnityServerMap()->clear();

    DWORD dwSize = pFM->GetFileSize(hFile, NULL);                      // slot 35
    DWORD nChars = dwSize >> 1;                                        // UTF-16LE
    wchar_t* pszText = static_cast<wchar_t*>(::operator new(2 * (nChars + 1)));
    DWORD dwRead = 0;
    pFM->Read(hFile, pszText, dwSize, &dwRead);                        // slot 18
    pFM->Close(hFile);                                                 // slot 17
    pszText[nChars] = 0;

    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pszText + 1, (int)nChars - 1);                      // past the byte-order mark
    LWString strToken;
    STRING_SEPARATORS_W separators;
    separators.AddSeparator(L'{').AddSeparator(L'}').AddSeparator(L',').AddSeparator(L' ').AddSeparator(L'"');

    while ( CStringProcessW* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( strToken.compare(L"Open") == 0 )
        {
            // Open "<0|1>": 0 keeps the unity-server window closed.
            pLine->SkipTo(L'"', true);
            int bOpen = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L'"', true);
            if ( !bOpen )
            {
                ::operator delete(pszText);
                return false;
            }
        }
        else if ( strToken.compare(L"ServerID") == 0 )
        {
            // ServerID = <id> "<name>"
            pLine->SkipTo(L'=', true);
            pLine->SkipTo(L' ', true);
            WORD wServerId = (WORD)pLine->ReadInt(NULL, true);
            pLine->SkipTo(L'"', true);
            pLine->ReadToken(&strToken, &separators, true, false);
            pLine->SkipTo(L'"', true);
            g_GlobalDataManager.AddUnityServer(wServerId, strToken);
        }
    }
    ::operator delete(pszText);
    return true;
}

// 0x8688F0
void CPSTitle::RequestLogin()
{
    if ( m_fLoginCooldown > 0.0f )
        return;
    LWString strServer(FindControl(CONTROL_SERVER_NAME)->GetText());
    LWString strAccount(FindControl(CONTROL_ACCOUNT_EDIT)->GetText());
    LWString strPassword(FindControl(CONTROL_PASSWORD_EDIT)->GetText());
    LString strPasswordA = WideToLString(strPassword);
    if ( strAccount.empty() || strPasswordA.empty() || strServer.empty() )
        return;

    // The shard of the server name (the last match wins).
    WORD wShardId = 0;
    for ( LList<SServerEntry>::Type::iterator it = m_servers.begin(); it != m_servers.end(); ++it )
    {
        if ( it->strDisplayName != strServer )
            continue;
        wShardId = it->wShardId;
        if ( g_Game.m_settings.dwLanguage == 0 )
        {
            g_Game.m_settings.bTaggedServerLogin = it->bTaggedServer;
            BYTE byOption = g_Game.m_settings.bTaggedServerLogin ? 0 : 1;
            g_Game.m_settings.byLoginOption129 = byOption;
            g_Game.m_settings.byLoginOption12D = byOption;
            g_Game.m_settings.byLoginOption12E = byOption;
        }
        g_Game.m_settings.bShardSelected = 1;
        g_Game.m_settings.dwSelectedShardId = wShardId;
    }
    if ( !wShardId )
        return;

    ShowLocalizedMessageBox(L"UIO_MSG_ERROR_CITATION");
    AdjustInputLockCount(1);
    bool bSent = g_pClientNet->Login(WideToLString(strAccount).c_str(), strPasswordA.c_str(), wShardId, 0);
    if ( !bSent )
        ShowLocalizedMessageBox(L"UIO_MSG_ERROR_SEVER_CONNECT");
    g_nSelectedShardId = wShardId;
    m_fLoginCooldown = kLoginCooldownSec;
}

// 0x869480 (window message 1174)
int CPSTitle::UpdateServerStatus(int wParam, int lParam)
{
    WORD wIndex = LOWORD(wParam);
    bool bFailed = HIWORD(wParam) != 0;
    for ( LMap<DWORD, SPingServer>::Type::iterator it = m_pingServers.begin(); it != m_pingServers.end(); ++it )
    {
        if ( it->second.wIndex != wIndex )
            continue;
        wchar_t szText[256];
        if ( bFailed )
            swprintf_s(szText, 255, L"N/A", lParam);
        else
            swprintf_s(szText, 255, L"%d ms", lParam);
        it->second.strLatency = szText;
        break;
    }
    return 0;
}

// 0x869B50
void CPSTitle::ResetLoginView()
{
    FindControl(CONTROL_LOGIN_BACKGROUND)->SetVisible(0);
    FindControl(CONTROL_TITLE_LOGO)->SetFadeMode(0, 255, kIntroFadeSeconds, kIntroFadeElapsed, 0);
    FindControl(CONTROL_LOGIN_FRAME)->SetVisible(0);
    FindControl(CONTROL_LOGIN_WINDOW)->SetVisible(0);
    if ( g_bUnityServer )
        FindControl(CONTROL_UNITY_WINDOW)->SetVisible(0);
    FindControl(CONTROL_LOGIN_BUTTON)->SetVisible(0);
    FindControl(CONTROL_QUIT_BUTTON)->SetVisible(0);

    // The intro camera path; its last key ends it.
    LVector<SIntroCameraKey*>::Type& keys = g_Intro.GetCameraKeys();
    for ( size_t i = 0; i < keys.size(); ++i )
    {
        const SIntroCameraKey* pKey = keys[i];
        m_pCamera->AddKey(pKey->fTime, pKey->vPosition, pKey->afTrack);
        if ( i == keys.size() - 1 )
            m_pCamera->duration = pKey->fTime;
    }
    m_nState = STATE_INTRO;
    RequestServerList(1);
}

// 0x869CD0 (notification 0xFF2)
void CPSTitle::PopulateServerList()
{
    CIFOListCtrl* pList = static_cast<CIFOListCtrl*>(FindControl(CONTROL_SERVER_LIST));
    LWString strSelected;
    if ( pList->m_nSelectedRow != -1 )
        pList->GetCellText(pList->m_nSelectedRow, COLUMN_NAME, &strSelected);

    // m_servers = the gateway's shards.
    const ClientShardList* pShards = g_pClientNet->GetShardList();
    m_servers.clear();
    for ( ClientShardList::const_iterator it = pShards->begin(); it != pShards->end(); ++it )
    {
        SServerEntry entry;
        entry.AssignShard(**it);
        m_servers.push_back(entry);
    }

    // The rows in display order.
    LList<SServerEntry>::Type rows;
    if ( pList->m_nRowCount == 0 )
    {
        // First fill: ascending by current users (equal loads keep their order) ...
        for ( LList<SServerEntry>::Type::iterator itServer = m_servers.begin(); itServer != m_servers.end();
              ++itServer )
        {
            LList<SServerEntry>::Type::iterator itPos = rows.begin();
            while ( itPos != rows.end() && !(itServer->wCurrentUsers < itPos->wCurrentUsers) )
                ++itPos;
            rows.insert(itPos, *itServer);
        }
        // ... the second row moves to the end ...
        if ( rows.size() > 1 )
        {
            LList<SServerEntry>::Type::iterator itSecond = ++rows.begin();
            SServerEntry moved = *itSecond;
            rows.erase(itSecond);
            rows.push_back(moved);
        }
        // ... and the recent server goes first.
        LString strRecent = WideToLString(g_Game.m_settings.strRecentServer);
        for ( LList<SServerEntry>::Type::iterator itRow = rows.begin(); itRow != rows.end(); ++itRow )
        {
            if ( itRow->strName.compare(strRecent.c_str()) == 0 )
            {
                SServerEntry recent = *itRow;
                rows.erase(itRow);
                rows.push_front(recent);
                break;
            }
        }
    }
    else
    {
        // A refresh keeps the shown order: the rows' names, then each shard's values into its row.
        for ( int nRow = 0; nRow < pList->m_nRowCount; ++nRow )
        {
            SServerEntry row;
            pList->GetCellText(nRow, COLUMN_NAME, &row.strDisplayName);
            rows.push_back(row);
        }
        for ( LList<SServerEntry>::Type::iterator itServer = m_servers.begin(); itServer != m_servers.end();
              ++itServer )
        {
            for ( LList<SServerEntry>::Type::iterator itRow = rows.begin(); itRow != rows.end(); ++itRow )
            {
                if ( itRow->strDisplayName == itServer->strDisplayName )
                {
                    *itRow = *itServer;
                    break;
                }
            }
        }
    }

    // Load thresholds (percent texts of the text table).
    double dExcellentBelow = _wtof(LWString(GetUiText(L"UIO_STT_SERVER_35")).c_str()) * kPercent;
    double dCrowdedBelow = _wtof(LWString(GetUiText(L"UIO_STT_SERVER_75")).c_str()) * kPercent;

    pList->ClearRows();
    for ( LList<SServerEntry>::Type::iterator itRow = rows.begin(); itRow != rows.end(); ++itRow )
    {
        const SServerEntry& row = *itRow;
        int nRow = pList->m_nRowCount;
        pList->InsertRow(nRow, row.strDisplayName, 0, row.bTaggedServer ? kTaggedRowColor : kRowColor);

        if ( g_pClientNet->m_dwShardListFormat == 1 )
        {
            LMap<DWORD, SPingServer>::Type::iterator itPing = m_pingServers.find(row.byFarmId);
            if ( itPing != m_pingServers.end() )
                pList->SetCellText(nRow, COLUMN_PING, itPing->second.strLatency, 0, kPingColor);
        }

        const wchar_t* pszStatusKey;
        int   nOperating;
        DWORD dwStatusColor;
        if ( !row.bOperating )
        {
            pszStatusKey = L"UIO_STT_SERVER_TEST";
            nOperating = 0;
            dwStatusColor = kTestServerColor;
        }
        else
        {
            nOperating = 1;
            float fLoad = (float)((double)row.wCurrentUsers / (double)row.wMaxUsers);
            if ( fLoad < dExcellentBelow )
            {
                pszStatusKey = L"UIO_STT_EXCELLENT";
                dwStatusColor = kExcellentColor;
            }
            else if ( fLoad < dCrowdedBelow )
            {
                pszStatusKey = L"UIO_STT_CROWDEDNESS";
                dwStatusColor = kCrowdedColor;
            }
            else if ( fLoad < 1.0 )
            {
                pszStatusKey = L"UIO_STT_SERVER_FULL";
                dwStatusColor = g_Game.m_settings.dwLanguage ? kFullColor : kFullServiceColor;
            }
            else
            {
                pszStatusKey = g_Game.m_settings.dwLanguage ? L"UIO_STT_SERVER_FULL" : L"UIO_STT_SERVER_MAX_FULL";
                dwStatusColor = kFullColor;
            }
        }
        pList->SetCellText(nRow, COLUMN_STATUS, LWString(GetUiText(pszStatusKey)), nOperating, dwStatusColor);
    }

    // Keep the selected row; the first list after a request selects the recent server.
    pList->SetSelectedRow(pList->FindRowByText(COLUMN_NAME, strSelected.c_str()));
    if ( m_bServerListRequested )
    {
        m_bServerListRequested = 0;
        SelectServerByName(g_Game.m_settings.strRecentServer.c_str());
    }
    if ( !FindControl(CONTROL_SERVER_NAME)->IsVisible() && !m_bServerListReceived && pList->m_nSelectedRow == -1 )
        FindControl(CONTROL_SERVER_NAME)->SetText(kEmptyText);
    m_bServerListReceived = 1;

    int nHiddenRows = pList->m_nRowCount - pList->m_nMaxVisibleRows;
    static_cast<CIFSliderCtrl*>(FindControl(CONTROL_SERVER_SLIDER))->SetRange(0, ClampToZero(nHiddenRows), 1, TRUE);
}

// 0x86AE50 (WM_CHAR)
int CPSTitle::HandleKey(UINT nChar, UINT /*nRepeat*/, UINT /*nFlags*/)
{
    if ( m_nState == STATE_INTRO )
        ShowLoginForm();
    if ( nChar == VK_TAB )
    {
        int nNext = static_cast<CIFEdit*>(FindControl(CONTROL_ACCOUNT_EDIT))->IsFocused() ? CONTROL_PASSWORD_EDIT
                                                                                       : CONTROL_ACCOUNT_EDIT;
        FindControl(nNext)->SetFocusWindow();
        return 1;
    }
    if ( nChar == VK_RETURN )
    {
        SubmitLogin();
        SetFocusWindow();
        return 1;
    }
    return 0;
}

// 0x866A00
void CPSTitle::OpenUrlInBrowser()
{
    ShowWindow(g_pMainFrame->GetHWnd(), SW_HIDE);
    s_pNoAccountBoxOwner->ChangeProcess(&g_CPSQuitRuntimeClass);
    LWString strUrl(L"HTTP://", 7);
    strUrl += GetUiText(L"UIO_MSG_GOTO_URL");
    ShellExecuteA(NULL, "open", kBrowser, WideToLString(strUrl).c_str(), NULL, SW_SHOWNORMAL);
}
