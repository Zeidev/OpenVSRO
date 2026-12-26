#include "CIFChatViewer.h"
#include "CIFCOSManager.h"
#include "CIFChatModeViewer.h"
#include "CIFWhisperList.h"
#include "CIFTextBox.h"
#include "CIFEdit.h"
#include "CIFStatic.h"
#include "CIFSelectableArea.h"
#include "CIFVerticalScroll.h"
#include "CLinkedScroll.h"
#include "SIFListItem.h"
#include "CGFontTexture.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CICPlayer.h"                          // g_pLocalPlayer, g_dwLocalPlayerGID
#include "CICUser.h"                            // g_CICUserRuntimeClass
#include "CIGIDObject.h"                        // GetGidByName / GetGidObject
#include "CCOSDataMgr.h"                        // SCOSInfo
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CIFMagicStateBoard.h"
#include "SMagicSkillState.h"
#include "CIFMessageBox.h"
#include "CNIFWnd.h"
#include "CNIFBlockWnd.h"
#include "SPartyMember.h"
#include "SChatMessage.h"
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CIFConsole.h"                         // CIFConsole::SplitCommandLine
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CProcess.h"                           // CProcess::DispatchToHandlers
#include "StringConvert.h"                      // WideToMulti / WideToLString
#include "client.h"                             // g_bDevMode / g_bDebugMode
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwFrameTime
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free, _wtol
#include <string.h>                             // wcscpy_s
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC168 (registered at 0xD71870): "CIFChatViewer", sizeof 0x4CC, base CIFWnd.
SGWndRuntimeClass g_CIFChatViewerRuntimeClass("CIFChatViewer", CIFChatViewer::CreateObject,
                                              CIFChatViewer::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFChatViewer), 0);

// 0xDBB6F0: the CIFChatViewer message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFChatViewer, CIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFChatViewer::OnKeyDownSubmitChat)   // 0x7AD400
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFChatViewer::TogglePinned)                               // 0x7A99B0
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFChatViewer::ToggleWhisperList)                          // 0x7A99D0
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CIFChatViewer::CycleChatHeight)                            // 0x7AC2A0
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFChatViewer::OnChatTabClicked)                         // 0x7AC2D0
    MSGMAP_ENTRY(0x2, 0x806D, 16, 16, MSGSIG_V_MESSAGE_HWND, CIFChatViewer::OnChatLineClicked)          // 0x7AC310
    MSGMAP_ENTRY(0x2, 0x806D, 17, 17, MSGSIG_V_MESSAGE_HWND, CIFChatViewer::OnChatLineClicked)          // 0x7AC310
    MSGMAP_ENTRY(0x2, 0x806D, 18, 18, MSGSIG_V_MESSAGE_HWND, CIFChatViewer::OnChatLineClicked)          // 0x7AC310
    MSGMAP_ENTRY(0x2, 0x806D, 19, 19, MSGSIG_V_MESSAGE_HWND, CIFChatViewer::OnChatLineClicked)          // 0x7AC310
    MSGMAP_ENTRY(0x2, 0x806D, 30, 30, MSGSIG_V_MESSAGE_HWND, CIFChatViewer::OnChatLineClicked)          // 0x7AC310
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CIFChatViewer::ToggleModeViewer)                           // 0x7A9F10
END_MSGMAP()

// --- unported callees ---
class CStringCheck;
#include "BSLib/Util/StringCheck.h"   // CStringCheck: the name / text filters

namespace
{
    const char* const s_szLayout      = "resinfo\\ifchatviewer.txt";
    const char* const s_szSourceFile  = "D:\\vss-od\\Silkroad\\Client\\client\\IFChatViewer.cpp";
    const int         ASSERT_LINE_NOT_WHISPER = 1627;
    const char* const s_szTabPicture  = "interface\\chattingwnd\\chat_long_tab.ddj";

    const int   CONTROL_TAB_BUTTON_BASE = 100;
    const int   CONTROL_COOLDOWN        = 52;
    const int   CONTROL_FRAME_TOP       = 5;
    const int   CONTROL_FRAME_MIDDLE    = 6;
    const int   CONTROL_FRAME_BOTTOM    = 7;
    const DWORD COOLDOWN_INTERVAL_MS    = 1000;
    const BYTE  LINE_SEQ_MAX            = 0xFA;     // line ids run 1 .. 251
    const int   ROWS_PER_HEIGHT_STEP    = 4;
    const int   PIXELS_PER_HEIGHT_STEP  = 56;
    const int   BOARD_MAX_ITEMS         = 100;
    const int   BOARD_ROW_HEIGHT        = 14;
    const DWORD BOARD_HOVER_COLOR       = 0x66FFFFFF;
    const int   FONT_STATE_UNSELECTED   = 3;        // CGFontTexture::SelectState of an unselected tab
    const int   SCROLL_TO_END           = 999;
    const int   CHAT_TYPE_NO_LINE_ID    = 255;      // AppendChatMessage: lines without an id

    // The input prefix of each board.
    const wchar_t* const s_aszTabPrefix[CIFChatViewer::TAB_COUNT] = { L"", L"#", L"@", L"%", L"&" };
    // Map tab index (0=All, 1=Party, 2=Guild, 3=Ally, 4=Academy) to m_apTabPages[] index
    // (controls 20, 22, 21, 23, 31: slots 1 and 2 are swapped relative to tab buttons).
    const int s_anPageOfTab[CIFChatViewer::TAB_COUNT] = { 0, 2, 1, 3, 4 };

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The next line id of a board (1 .. 251).
    BYTE NextLineSeq(BYTE& bySeq)
    {
        const BYTE byOld = bySeq;
        bySeq = (BYTE)(byOld + 1);
        if ( byOld > LINE_SEQ_MAX )
            bySeq = 1;
        return bySeq;
    }

    // 0x7AAB40 (free in the original): a line on pBoard (when there is one).
    void AppendTextToBoard(CIFTextBox* pBoard, const wchar_t* pszText, DWORD dwData, DWORD dwColor,
                           DWORD dwHoverColor, DWORD dwMaskValue)
    {
        if ( pBoard )
            pBoard->AddTextW(LWString(pszText), dwData, dwColor, dwHoverColor, 0xFFFFFFFF, 0, dwMaskValue);
    }

    // The linked-scroll part of a board.
    CLinkedScroll* LinkOf(CIFTextBox* pBoard)
    {
        return pBoard;
    }

    // --- the input line (OnKeyDownSubmitChat / ProcessChatCommand) ---
    const int   KEY_TAB    = 9;
    const int   KEY_ENTER  = 13;
    const int   KEY_ESCAPE = 27;

    // The chat types (m_byChatMode, SChatMessage::byChatType) the input prefix selects.
    const BYTE  CHAT_ALL           = 1;
    const BYTE  CHAT_WHISPER       = 2;     // '$'
    const BYTE  CHAT_GM            = 3;     // no prefix, GM account
    const BYTE  CHAT_PARTY         = 4;     // '#'
    const BYTE  CHAT_GUILD         = 5;     // '@'
    const BYTE  CHAT_GLOBAL        = 6;
    const BYTE  CHAT_UNION         = 11;    // '%'
    const BYTE  CHAT_TRAINING_CAMP = 16;    // '&'
    const BYTE  CHAT_COMMAND       = 0xFE;  // '/': ProcessChatCommand, not sent

    const WORD  OP_CHAT             = 0x7025;
    const int   SYSMSG_TYPE_GENERAL = 0;    // CGInterface::ShowSystemMessageByType channels
    const int   SYSMSG_TYPE_CHAT    = 4;
    const DWORD COLOR_FILTER        = 0xFFFF0000;
    const DWORD COLOR_ECHO          = 0xFFFFFFFF;

    // The anti-spam window: 4 lines in 4 s or 6 lines in 10 s start a 10 s cooldown.
    const BYTE  SPAM_COUNT_SHORT    = 4;
    const DWORD SPAM_WINDOW_SHORT   = 4000;
    const BYTE  SPAM_COUNT_LONG     = 6;
    const DWORD SPAM_WINDOW_LONG    = 10000;
    const int   SPAM_COOLDOWN_S     = 10;

    // The client-side error message: 0xB04C {byte 2, WORD text id}.
    const WORD  MSG_CLIENT_ERROR       = 0xB04C;
    const WORD  ERROR_RIDING_COS       = 6238;
    const WORD  ERROR_MURDERER         = 6261;
    const WORD  ERROR_STILL_ALIVE      = 6279;
    const WORD  ERROR_ITEM_STATE       = 6281;  // the character state forbids it
    const WORD  ERROR_SCROLL_USED_UP   = 6342;
    const WORD  ERROR_NO_SCROLL_STATE  = 6348;

    const WORD  STATE_ALIVE_BIT        = 0x0001;    // CICharactor::m_wActiveStates, state 0
    const BYTE  PK_STATE_MURDERER      = 2;         // CICharactor::m_byPkState
    const BYTE  COS_TYPE_RIDING        = 1;         // SCOSInfo::byType (0x99DDA0)
    const int   MSGBOX_REVERSE_RETURN  = 36;
    const DWORD PARTY_ANYONE_INVITES   = 1;         // SPartyInfo::dw08

    const int   CONTROL_MAGIC_STATE_BOARD = 22;     // CGInterface panel (0x799860)
    const int   COMMUNITY_CONTROL_BLOCK   = 0x3B;   // the block window in the community tab window

    // The commands to the active COS (CIFCOSManager::RelayToActiveCOSControl).
    const BYTE  COS_COMMAND_RIDE       = 1;
    const BYTE  COS_COMMAND_ATTACK     = 2;
    const BYTE  COS_COMMAND_FOLLOW     = 3;
    const BYTE  COS_COMMAND_RETURN     = 4;
    const BYTE  COS_COMMAND_LEAVE      = 5;
    const BYTE  COS_COMMAND_STANCE     = 6;
    const BYTE  COS_ARG_NONE           = 255;

    // The hot-key commands (CGInterface::OnHotkeyCommand) a chat command runs.
    const int   HOTKEY_GROUP_STALL     = 100;
    const DWORD HOTKEY_OPEN_STALL      = 1009;
    const int   HOTKEY_GROUP_COS       = 103;
    const DWORD HOTKEY_COS_CHARM       = 5000;

    // Post the client error message wTextId (0xB04C) to the current process's handlers.
    void PostClientError(WORD wTextId)
    {
        CMsgStreamBuffer msg(MSG_CLIENT_ERROR);
        msg.BeginWrite();
        BYTE byType = 2;
        msg.WriteBytes(&byType, 1);
        msg.WriteBytes(&wTextId, 2);
        msg.BeginRead();
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    }

    // args[0] is the chat command of the text key pszKey.
    bool IsCommand(const LWString& strArg, const wchar_t* pszKey)
    {
        return strArg == *g_TextStringManager.GetText(pszKey);
    }

    CIFMagicStateBoard* MagicStateBoard()
    {
        return static_cast<CIFMagicStateBoard*>(g_pCGInterface->m_windows.FindValueByKey(CONTROL_MAGIC_STATE_BOARD, true));
    }

    // 0x58EEB0 (inline): the block window, child 0x3B of the community tab window.
    CNIFBlockWnd* BlockWnd()
    {
        CNIFWnd* pCommunityTab = static_cast<CNIFWnd*>(g_pCGInterface->GetCommunityTabWnd());
        return static_cast<CNIFBlockWnd*>(pCommunityTab->FindChildById(COMMUNITY_CONTROL_BLOCK));
    }

    // The scroll the local player may use (return / reverse return): the checks common to both; the
    // error is posted and false returned when one fails.
    bool CanUseReturnScroll(const SMagicSkillState* pState)
    {
        if ( !pState->byCount )
        {
            PostClientError(ERROR_SCROLL_USED_UP);
            return false;
        }
        if ( !(g_pLocalPlayer->m_wActiveStates & STATE_ALIVE_BIT) )
        {
            PostClientError(ERROR_ITEM_STATE);
            return false;
        }
        CCOSDataMgr* pCosMgr = g_pLocalPlayer->GetCosDataMgr();
        SCOSInfo* pCos = pCosMgr->FindCos(pCosMgr->m_dwCurrentCosId);
        if ( pCos && pCos->byType == COS_TYPE_RIDING )
        {
            PostClientError(ERROR_RIDING_COS);
            return false;
        }
        if ( g_pLocalPlayer->m_byPkState == PK_STATE_MURDERER )
        {
            PostClientError(ERROR_MURDERER);
            return false;
        }
        return true;
    }
}

// 0x7AD2D0
CIFChatViewer::CIFChatViewer()   // : CIFWnd() (0x654520), the history list and strings
    : m_byRecentSendCount(0)
    , m_nCooldownSeconds(10)
    , m_bCanChat(1)
    , m_nHeightMode(2)
    , m_nVisibleRows(8)
    , m_pSettingButton(NULL)
    , m_bPinned(0)
    , m_ppTabButtons(NULL)
    , m_dw4A8(0)
    , m_bCollapsed(1)
    , m_strLastWhisperTarget(L"")
{
    m_itHistory = m_listHistory.begin();
    m_adw46C[0] = 0;
    m_adw46C[1] = 0;
    m_adw46C[2] = 0;
    m_bConsumeMouse = FALSE;
}

// 0x7AA530 (scalar deleting 0x7AB900, CTextBoard thunk 0x7AA630)
CIFChatViewer::~CIFChatViewer()
{
    if ( m_ppTabButtons )
    {
        free(m_ppTabButtons);       // operator new is malloc in this CRT
        m_ppTabButtons = NULL;
    }
    m_listHistory.clear();
    // Then the strings, the history list and ~CIFWnd (0x653720).
}

// 0x7AF5C0
CIFChatViewer* CIFChatViewer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChatViewer));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChatViewer();
}

// 0x7A97D0
void CIFChatViewer::DestroyObject(CIFChatViewer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChatViewer();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7AA620)
void* CIFChatViewer::GetClassMetadataAddress()
{
    return &g_CIFChatViewerRuntimeClass;
}

// slot 1 (0x7AA640): the dword at record+0x0C (0xEEC174).
INT_PTR CIFChatViewer::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFChatViewerRuntimeClass.pParent;
}

// slot 3 (0x7A9960)
void* CIFChatViewer::GetSharedDispatchMetadata()
{
    return &g_CIFChatViewerMessageMap;
}

// slot 4 (0x7A9970)
int CIFChatViewer::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( nId == CONTROL_TAB_BUTTON_BASE + i )
            return CONTROL_TAB_BUTTON_BASE;
    }
    return -1;
}

// slot 5 (0x7A9F70)
void CIFChatViewer::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_COOLDOWN )
        return;
    wchar_t szText[256];
    swprintf_s(szText, 255, Text(L"UIIT_STT_CANT_CHATTING"), m_nCooldownSeconds);
    m_pCooldownLabel->FontTexture().SetMaskSlot(5, 1);
    m_pCooldownLabel->SetText(szText);
    m_pCooldownLabel->SetVisible(1);
    if ( m_nCooldownSeconds > -1 )
    {
        --m_nCooldownSeconds;
        return;
    }
    m_resource.FindValueByKey(CONTROL_COOLDOWN, true)->SetVisible(0);
    KillTimer(TIMER_COOLDOWN);
    m_bCanChat = 1;
    m_pInputEdit->SetText(L"");
    RestoreGameFocus();
}

// slot 10 (0x7AB920)
char CIFChatViewer::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pWhisperList = static_cast<CIFWhisperList*>(m_resource.FindValueByKey(51, true));

    // The five tab buttons (71 x 20, 70 pixels apart): "all" selected.
    static const wchar_t* const s_aszTabNames[TAB_COUNT] =
    {
        L"UIIT_CTL_CHAT_ALL", L"UIIT_CTL_CHATMENU_PARTY", L"UIIT_CTL_CHATMENU_GUILD",
        L"UIIT_CTL_CHATMENU_ALLY", L"UIIT_CTL_CHATMENU_TRAININGCAMP",
    };
    m_ppTabButtons = static_cast<CIFSelectableArea**>(::operator new(TAB_COUNT * sizeof(CIFSelectableArea*)));
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        m_abyLineSeq[i] = 1;
        RECT rcMargins = { 5, 6, 0, 4 };
        RECT rcTab = { 70 * i + 45, 0, 71, 20 };
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_BUTTON_BASE + i, 0));
        m_ppTabButtons[i] = pTab;
        pTab->SetClientMargins(&rcMargins);
        pTab->SetFontHandle((int)m_fontContextHandle);
        pTab->SetStateTextures(LString(s_szTabPicture), LString(s_szTabPicture), LString(""));
        pTab->SetText(Text(s_aszTabNames[i]));
        pTab->SetSelected(i == 0 ? 1 : 0);
    }

    m_pAutoOffButton     = m_resource.FindValueByKey(12, true);
    m_pWhisperListButton = m_resource.FindValueByKey(14, true);
    m_pSettingButton     = m_resource.FindValueByKey(15, true);
    m_pInputEdit         = static_cast<CIFEdit*>(m_resource.FindValueByKey(11, true));
    m_pModeButton        = m_resource.FindValueByKey(41, true);
    m_pModeViewer        = static_cast<CIFChatModeViewer*>(m_resource.FindValueByKey(42, true));
    m_pModeViewer->RequestTailReorder();

    // The chat mode menu.
    static const wchar_t* const s_aszModeLines[] =
    {
        L"UIIT_STT_CHAT_FRIEND_INVITE", L"UIIT_STT_CHAT_GUILD_INVITE", L"UIIT_STT_CHAT_BLOCK",
        L"UIIT_STT_CHAT_ADMISSION", L"UIIT_STT_CHAT_WHISPER_BLOCK", L"UIIT_STT_CHAT_WHISPER_ADMISSION",
        L"UIIT_STT_CHAT_COMMAND_WHISPER1",
    };
    for ( int i = 0; i < (int)(sizeof(s_aszModeLines) / sizeof(s_aszModeLines[0])); ++i )
        m_pModeViewer->AppendModeLine(*g_TextStringManager.GetText(s_aszModeLines[i]));

    // The boards: only "all" visible; 100 lines kept, 4 rows a height step.
    static const int s_anBoardIds[TAB_COUNT] = { 16, 17, 18, 19, 30 };
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_apBoards[i] = static_cast<CIFTextBox*>(m_resource.FindValueByKey(s_anBoardIds[i], true));
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        CIFTextBox* pBoard = m_apBoards[i];
        pBoard->m_dw1EC = (DWORD_PTR)this;     // the owner the boards report to
        pBoard->SetVisible(i == 0 ? 1 : 0);
        pBoard->SetRowHeight(BOARD_ROW_HEIGHT);
        pBoard->m_nMaxItems = BOARD_MAX_ITEMS;
        pBoard->m_nMaxVisibleRows = ROWS_PER_HEIGHT_STEP * m_nHeightMode;
        pBoard->m_bBottomAlign = 1;
        pBoard->SetIndentWrappedLines(1);
        pBoard->SetTrackHover(1);
        pBoard->SetShowHoverRect(1);
        pBoard->SetOption388(1);
        pBoard->SetHoverRectColor(BOARD_HOVER_COLOR);
        pBoard->SetTextWidthRect(1);
    }
    m_pScrollBar = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(24, true));
    m_pScrollBar->Initialize(308, 0, 0, 1);

    // The tab pages (the decoration under each tab button).
    m_apTabPages[0] = m_resource.FindValueByKey(20, true);
    m_apTabPages[1] = m_resource.FindValueByKey(22, true);
    m_apTabPages[2] = m_resource.FindValueByKey(21, true);
    m_apTabPages[3] = m_resource.FindValueByKey(23, true);
    m_apTabPages[0]->SetVisible(1);
    m_apTabPages[1]->SetVisible(0);
    m_apTabPages[2]->SetVisible(0);
    m_apTabPages[3]->SetVisible(0);
    for ( int i = 0; i < 4; ++i )
        m_apTabPages[i]->RequestTailReorder();
    m_apTabPages[4] = m_resource.FindValueByKey(31, true);
    m_apTabPages[4]->SetVisible(0);
    m_apTabPages[4]->RequestTailReorder();
    LinkOf(m_apBoards[4])->OnScrollPos(0);
    POINT ptWindow;
    GetPosition(&ptWindow);
    const int x = ptWindow.x + 48;
    const int y = ptWindow.y + 6;
    m_apTabPages[0]->MoveTo(x, y);
    m_apTabPages[2]->MoveTo(x + 70, y);
    m_apTabPages[1]->MoveTo(x + 140, y);
    m_apTabPages[3]->MoveTo(x + 210, y);
    m_apTabPages[4]->MoveTo(x + 280, y);
    for ( int i = 0; i < 4; ++i )
        LinkOf(m_apBoards[i])->OnScrollPos(0);

    // The button tooltips.
    LWString strTooltip;
    strTooltip.assign(*g_TextStringManager.GetText(L"UIIT_STT_CHATING_VIEW_AUTO_OFF"));
    m_pAutoOffButton->SetTooltipText(&strTooltip);
    m_pAutoOffButton->AddStyle(STYLE_TOOLTIP);
    strTooltip.assign(*g_TextStringManager.GetText(L"UIIT_CTL_WHISPER_LIST"));
    m_pWhisperListButton->SetTooltipText(&strTooltip);
    m_pWhisperListButton->AddStyle(STYLE_TOOLTIP);
    strTooltip.assign(*g_TextStringManager.GetText(L"UIIT_STT_TOGGLE_CHATING_WINDOW_SETING"));
    m_pSettingButton->SetTooltipText(&strTooltip);
    m_pSettingButton->AddStyle(STYLE_TOOLTIP);
    strTooltip.clear();

    SelectChatTab(0);
    SetCollapsed(0);
    m_pCooldownLabel = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_COOLDOWN, true));
    UpdateLayout();
    return 1;
}

// slot 13 (0x7A99A0)
int CIFChatViewer::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// slot 23 (0x7A9B60)
int CIFChatViewer::SetVisible(unsigned char bVisible)
{
    m_pAutoOffButton->SetVisible(bVisible);
    return CIFWnd::SetVisible(bVisible);
}

// slot 36 (0x7A9A00)
int CIFChatViewer::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollBy(0);
    return 1;
}

// slot 49 (0x7AAA50)
void CIFChatViewer::AppendWideText(const wchar_t* pszText, DWORD dwColor, DWORD dwMaskValue)
{
    LWString strText(pszText);
    NextLineSeq(m_abyLineSeq[0]);
    m_apBoards[0]->AddTextW(strText, 0, dwColor, dwColor, dwColor, 0, dwMaskValue);
}

// slot 50 (0x7AC940)
void CIFChatViewer::AppendAnsiText(const char* pszText, DWORD dwColor, DWORD dwMaskValue)
{
    LString strText(pszText);
    NextLineSeq(m_abyLineSeq[0]);
    m_apBoards[0]->AddTextA(strText, 0, dwColor, dwColor, dwColor, 0, dwMaskValue);
}

// 0x7A99B0
void CIFChatViewer::TogglePinned()
{
    m_bPinned = m_bPinned == 0;
}

// 0x7A99D0
void CIFChatViewer::ToggleWhisperList()
{
    m_pWhisperList->SetVisible(m_pWhisperList->IsVisible() == 0);
}

// 0x7A9F10
void CIFChatViewer::ToggleModeViewer()
{
    m_pModeViewer->SetVisible(m_pModeViewer->IsVisible() == 0);
    PositionModeViewer();
}

// 0x7AC2A0
void CIFChatViewer::CycleChatHeight()
{
    if ( ++m_nHeightMode >= HEIGHT_MODE_COUNT )
        m_nHeightMode = 0;
    UpdateLayout();
    PositionModeViewer();
}

// 0x7AC2D0
void CIFChatViewer::OnChatTabClicked()
{
    const DWORD dwSenderId = (DWORD)CGWnd::GetMessageSenderId();
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( m_ppTabButtons[i]->GetWindowId() == dwSenderId )
        {
            SelectChatTab(i);
            return;
        }
    }
    FocusInput();
}

// 0x7AC310
void CIFChatViewer::OnChatLineClicked(const int* /*pInfo*/, const void* /*pArgument*/)
{
    // A click from no known board, or without a selected line, is ignored (the original reads the
    // viewer itself as a list control and the selection without a test).
    const DWORD dwSenderId = (DWORD)CGWnd::GetMessageSenderId();
    CIFListCtrl* pBoard = NULL;
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( m_apBoards[i]->GetWindowId() == dwSenderId )
        {
            pBoard = m_apBoards[i];
            break;
        }
    }

    if ( !pBoard )
        return;
    SIFListItem* pSelected = pBoard->GetSelectedItem();
    if ( !pSelected )
        return;
    LWString strLine;
    pSelected->pFont->GetText(&strLine);
    if ( strLine.empty() )
        return;
    const LWString::size_type nColon = strLine.find(L':');
    if ( nColon == LWString::npos )
        return;
    strLine = strLine.substr(0, nColon);   // the sender part

    if ( strLine.find(L'(') != LWString::npos )
    {
        // A "(...)" tag after the name: only the known channel tags are cut off.
        LWString strTag = strLine.substr(strLine.find(L'('), strLine.size());
        if ( strTag.find(L'-') < strTag.find(L')') )
        {
            strTag = strTag.substr(0, strTag.find(L'-'));
            strTag.append(L")");
        }
        const LWString strTrainingCamp = LWString(L"(") + Text(L"UIIT_CTL_TC_TRAININGCAMP") + L")";
        const LWString strWhisperFrom  = LWString(L"(") + Text(L"UIIT_CHATERR_WHISPER_FROM_MESSAGE") + L")";
        const LWString strWhisperTo    = LWString(L"(") + Text(L"UIIT_CHATERR_WHISPER_TO_MESSAGE") + L")";
        const LWString strGuild        = LWString(L"(") + Text(L"UIIT_CTL_GUILD") + L")";
        const LWString strParty        = LWString(L"(") + Text(L"UIIT_CTL_PARTY") + L")";
        const LWString strAlly         = LWString(L"(") + Text(L"UIIT_STT_GUILD_RESPECT_ALLY") + L")";
        if ( !(strTag == strWhisperFrom || strTag == strWhisperTo || strTag == strGuild || strTag == strParty
            || strTag == strTrainingCamp || strTag == strAlly) )
            return;
        strLine = strLine.substr(0, strLine.find(L'('));
    }
    if ( strLine.size() - 2 <= 10 )   // 2 .. 12 characters
    {
        SetWhisperPrefix(&strLine);
        FocusInput();
    }
}

// 0x7AD400
int CIFChatViewer::OnKeyDownSubmitChat(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( !m_bCanChat )
    {
        m_pInputEdit->SetText(L"");
        wchar_t szBuffer[64];
        swprintf_s(szBuffer, 64, Text(L"UIIT_MSG_CANT_CHATTING"));   // the text is the format
        g_pCGInterface->ShowSystemMessageByType(SYSMSG_TYPE_GENERAL, szBuffer);
        return 0;
    }
    if ( !m_pInputEdit->IsFocused() || !g_pLocalPlayer )
        return 0;
    if ( nKey == KEY_TAB )
        return 1;
    if ( nKey == KEY_ESCAPE )
    {
        RestoreGameFocus();
        return 1;
    }
    if ( nKey != KEY_ENTER )
        return 0;

    LWString strInput;
    LWString strWhisperTarget;
    strInput = m_pInputEdit->GetText();
    if ( strInput.empty() )
    {
        RestoreGameFocus();
        return 1;
    }

    // The first character selects the chat type; lines without a prefix count for the anti-spam.
    switch ( strInput[0] )
    {
    case L'$': m_byChatMode = CHAT_WHISPER;        break;
    case L'#': m_byChatMode = CHAT_PARTY;          break;
    case L'@': m_byChatMode = CHAT_GUILD;          break;
    case L'/': m_byChatMode = CHAT_COMMAND;        break;
    case L'%': m_byChatMode = CHAT_UNION;          break;
    case L'&': m_byChatMode = CHAT_TRAINING_CAMP;  break;
    default:
        m_byChatMode = g_pLocalPlayer->GetAccountFlag0() ? CHAT_GM : CHAT_ALL;
        for ( int i = _countof(m_adwSendTimes) - 1; i > 0; --i )
            m_adwSendTimes[i] = m_adwSendTimes[i - 1];
        m_adwSendTimes[0] = g_dwFrameTime;
        if ( ++m_byRecentSendCount > SPAM_COUNT_LONG )
            m_byRecentSendCount = SPAM_COUNT_LONG;
        if ( (m_byRecentSendCount >= SPAM_COUNT_SHORT
              && g_dwFrameTime - m_adwSendTimes[SPAM_COUNT_SHORT - 1] < SPAM_WINDOW_SHORT)
          || (m_byRecentSendCount >= SPAM_COUNT_LONG
              && g_dwFrameTime - m_adwSendTimes[SPAM_COUNT_LONG - 1] < SPAM_WINDOW_LONG) )
        {
            StartChatCooldown(SPAM_COOLDOWN_S);
            return 0;
        }
        break;
    }

    const wchar_t* pszText = strInput.c_str();
    LVector<LWString>::Type vecDebugArgs;
    int nDebugCommand = 0;
    if ( g_bDebugMode
      && g_pCGInterface->ResolveSlashCommand(pszText, &nDebugCommand, &vecDebugArgs) >= 0 )
    {
        m_pInputEdit->SetText(L"");
        return 1;
    }

    SWhisperLine whisper;
    // Not in the start-up mission (SClientSettings::bForceWindowed, 0x4F9C50).
    if ( !g_Game.m_settings.bForceWindowed )
    {
        const BYTE byMode = m_byChatMode;
        if ( byMode == CHAT_WHISPER )
        {
            whisper = SeparateWhisperName(LWString(pszText));
            if ( whisper.nMessageLength == 0 || whisper.nNameLength == 0 )
            {
                RestoreGameFocus();
                return 1;
            }
        }
        else if ( byMode == CHAT_COMMAND )
        {
            if ( !ProcessChatCommand(pszText) )
                m_pInputEdit->SetText(L"");
            return 1;
        }
        else if ( byMode != CHAT_ALL && byMode != CHAT_GM && byMode != CHAT_GLOBAL )
        {
            ++pszText;   // past the prefix character
            if ( strInput.size() == 1 )
            {
                RestoreGameFocus();
                return 1;
            }
            const wchar_t* pszError = NULL;
            if ( byMode == CHAT_PARTY && !g_charDependentData.IsPartyActive() )
                pszError = L"UIIT_MSG_PARTYERR_CANT_FIND_PARTY";
            else if ( byMode == CHAT_GUILD && !g_charDependentData.IsGuildByte04Set() )
                pszError = L"UIIT_MSG_GUILD_NON_EXISTING";
            else if ( byMode == CHAT_TRAINING_CAMP && !g_charDependentData.HasTrainingCamp() )
                pszError = L"UIIT_MSG_TC_ERROR_NOT_POSITION";
            if ( pszError )
            {
                g_pCGInterface->ShowSystemMessageByType(SYSMSG_TYPE_CHAT, Text(pszError));
                m_pInputEdit->SetText(L"");
                return 1;
            }
        }

        strWhisperTarget.assign(whisper.strName, 0, LWString::npos);
        if ( whisper.strMessage.empty() )
            whisper.strMessage.assign(pszText);

        CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
        const LWString strChecked(pszText);
        if ( pFilter->IsBannedText(strChecked) )
        {
            AppendWideText(Text(L"UIIT_MSG_CHATWND_MESSAGE_FILTER"), COLOR_FILTER, 1);
            m_pInputEdit->SetText(L"");
            return 1;
        }

        SChatMessage chat;
        chat.byChatType = m_byChatMode;
        chat.strReceiver.assign(whisper.strName, 0, LWString::npos);
        chat.strMessage.assign(whisper.strMessage, 0, LWString::npos);
        // The union chat starts with "-<guild name>): ".
        if ( m_byChatMode == CHAT_UNION && g_pLocalPlayer && g_charDependentData.HasAllianceGuilds() )
        {
            LWString strPrefix(*g_pLocalPlayer->GetGuildName());
            wchar_t szPrefix[256];
            swprintf_s(szPrefix, 256, L"-%s): ", strPrefix.c_str());
            strPrefix = szPrefix;
            chat.strMessage.assign(strPrefix + chat.strMessage, 0, LWString::npos);
        }
        g_pCGInterface->QueueChatMessage(&chat);
        if ( BeginNetRequest(OP_CHAT, FALSE) )
        {
            CMsgStreamBuffer msg(OP_CHAT);
            msg.BeginWrite();
            msg << chat.byChatType << chat.bySequence;
            LString strNarrowText;
            WideToMulti(chat.strMessage.c_str(), &strNarrowText);
            switch ( chat.byChatType )
            {
            case CHAT_ALL:
            case CHAT_GM:
            case CHAT_PARTY:
            case CHAT_GUILD:
            case CHAT_GLOBAL:
            case CHAT_UNION:
            case CHAT_TRAINING_CAMP:
                msg << strNarrowText;
                break;
            case CHAT_WHISPER:
                msg << WideToLString(chat.strReceiver) << strNarrowText;
                break;
            default:
                break;
            }
            msg.BeginRead();
            SendNetMessage(&msg);
        }
    }

    // The start-up mission only echoes the line and keeps it in the history.
    if ( g_Game.m_settings.bForceWindowed )
    {
        AppendWideText(pszText, COLOR_ECHO, 1);
        m_listHistory.push_front(LWString(pszText));
    }

    // The input keeps the prefix of the chat type just used ...
    switch ( m_byChatMode )
    {
    case CHAT_GM:
        m_pInputEdit->SetText(strInput[0] == L';' ? L";" : L"");
        break;
    case CHAT_ALL:
    case CHAT_GLOBAL:
        m_pInputEdit->SetText(L"");
        break;
    case CHAT_WHISPER:
        RememberWhisperTarget(&strWhisperTarget);
        strWhisperTarget = L"$" + strWhisperTarget;
        strWhisperTarget += L" ";
        m_pInputEdit->SetText(strWhisperTarget.c_str());
        break;
    case CHAT_PARTY:         m_pInputEdit->SetText(L"#"); break;
    case CHAT_GUILD:         m_pInputEdit->SetText(L"@"); break;
    case CHAT_UNION:         m_pInputEdit->SetText(L"%"); break;
    case CHAT_TRAINING_CAMP: m_pInputEdit->SetText(L"&"); break;
    default:
        break;
    }
    // ... or, on a channel board, the prefix of that board.
    if ( m_nCurrentTab >= 1 && m_nCurrentTab < TAB_COUNT )
        m_pInputEdit->SetText(s_aszTabPrefix[m_nCurrentTab]);
    return 1;
}

// 0x7ADF70: the "/" chat commands (the command words are text keys); true when the command was
// carried out. The input line is cleared (except after the reply commands).
bool CIFChatViewer::ProcessChatCommand(const wchar_t* pszLine)
{
    LVector<LWString>::Type vecArgs;
    const int nArgs = CIFConsole::SplitCommandLine(pszLine, &vecArgs);
    bool bHandled = false;

    // The developer camera tween: "/cs a b c d".
    if ( g_bDevMode && vecArgs[0] == L"/cs" && nArgs >= 5 )
    {
        g_pCGInterface->StartCameraTween(_wtol(vecArgs[1].c_str()), _wtol(vecArgs[2].c_str()),
                                         _wtol(vecArgs[3].c_str()), _wtol(vecArgs[4].c_str()));
    }

    const LWString& strCommand = vecArgs[0];
    if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_FINDUSER") )
    {
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_TRADE")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_TRADE2") )
    {
        if ( nArgs >= 2 )
        {
            const DWORD dwTargetId = CIGIDObject::GetGidByName(vecArgs[1]);
            CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
            if ( pTarget && pTarget->IsKindOf(&g_CICUserRuntimeClass) )
            {
                bHandled = true;
                g_InterfaceNetSender.SendExchangeRequest(dwTargetId);
            }
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_PVP_PROPOSAL") )
    {
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_PARTY_INVITE") )
    {
        if ( nArgs >= 2 )
        {
            const DWORD dwTargetId = CIGIDObject::GetGidByName(vecArgs[1]);
            CIGIDObject* pTarget = CIGIDObject::GetGidObject(dwTargetId);
            if ( pTarget && pTarget->IsKindOf(&g_CICUserRuntimeClass) )
            {
                bHandled = true;
                if ( !g_charDependentData.IsPartyActive() )
                    g_InterfaceNetSender.SendPartyCreateRequest(dwTargetId);
                else if ( g_charDependentData.IsLocalPartyLeader()
                       || g_charDependentData.GetParty()->dw08 == PARTY_ANYONE_INVITES )
                    g_InterfaceNetSender.SendPartyInviteRequest(dwTargetId);
            }
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_PARTY_EXPEL") )
    {
        // The name is needed, as for the other commands (the original reads past the arguments).
        if ( vecArgs.size() >= 2 && g_charDependentData.IsPartyActive()
             && g_charDependentData.IsLocalPartyLeader() )
        {
            SPartyMember* pMember = g_charDependentData.FindPartyPlayerByName(vecArgs[1]);
            if ( pMember )
            {
                bHandled = true;
                g_InterfaceNetSender.SendPartyBanRequest(pMember->dwPlayerId);
            }
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_SECRET_TALK") )
    {
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_STREETSTORE") )
    {
        g_pCGInterface->OnHotkeyCommand(HOTKEY_GROUP_STALL, HOTKEY_OPEN_STALL);
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_PARTY_EXIT") )
    {
        if ( g_charDependentData.IsPartyActive() )
        {
            bHandled = true;
            g_InterfaceNetSender.SendPartyLeaveRequest();
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_PREMIUM_COMMAND_RETURN_HIGH_SPEED") )
    {
        CIFMagicStateBoard::SkillStateMap* pStates = MagicStateBoard()->GetSkillStateMap();
        if ( pStates->empty() )
            PostClientError(ERROR_NO_SCROLL_STATE);
        for ( CIFMagicStateBoard::SkillStateMap::iterator it = pStates->begin(); it != pStates->end(); ++it )
        {
            SMagicSkillState* pState = it->second;
            if ( pState->dwKey != g_GlobalDataManager.GetItemIdByWideName(L"ITEM_MALL_RETURN_SCROLL_HIGH_SPEED") )
                continue;
            if ( !CanUseReturnScroll(pState) )
                break;
            g_InterfaceNetSender.SendReverseReturn(pState->dwValue, pState->dwKey, 0);
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_PREMIUM_COMMAND_REVERSE_RETURN") )
    {
        CIFMagicStateBoard::SkillStateMap* pStates = MagicStateBoard()->GetSkillStateMap();
        if ( pStates->empty() )
            PostClientError(ERROR_NO_SCROLL_STATE);
        for ( CIFMagicStateBoard::SkillStateMap::iterator it = pStates->begin(); it != pStates->end(); ++it )
        {
            SMagicSkillState* pState = it->second;
            if ( pState->dwKey != g_GlobalDataManager.GetItemIdByWideName(L"ITEM_MALL_REVERSE_RETURN_SCROLL") )
                continue;
            if ( !CanUseReturnScroll(pState) )
                break;
            // The destination is chosen in the message box.
            CIFMessageBox* pBox = g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(
                g_pCGInterface, MSGBOX_REVERSE_RETURN, 2, g_dwLocalPlayerGID, LWString(L""));
            if ( pBox )
            {
                pBox->SetParam("1", pState->dwValue);
                pBox->SetParam("2", pState->dwKey);
                break;
            }
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_PREMIUM_COMMAND_RESURRECTION_100%") )
    {
        CIFMagicStateBoard::SkillStateMap* pStates = MagicStateBoard()->GetSkillStateMap();
        if ( pStates->empty() )
            PostClientError(ERROR_NO_SCROLL_STATE);
        for ( CIFMagicStateBoard::SkillStateMap::iterator it = pStates->begin(); it != pStates->end(); ++it )
        {
            SMagicSkillState* pState = it->second;
            const DWORD dwItemId = pState->dwKey;
            if ( dwItemId != g_GlobalDataManager.GetItemIdByWideName(L"ITEM_MALL_RESURRECTION_100P_SCROLL") )
                continue;
            if ( !pState->byCount )
            {
                PostClientError(ERROR_SCROLL_USED_UP);
                break;
            }
            if ( g_pLocalPlayer->m_wActiveStates & STATE_ALIVE_BIT )
            {
                PostClientError(ERROR_STILL_ALIVE);
                break;
            }
            g_InterfaceNetSender.SendReverseReturn(pState->dwValue, dwItemId, 0);
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_KEY_COS_ATTACK") )
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl(COS_COMMAND_ATTACK, COS_ARG_NONE);
    else if ( IsCommand(strCommand, L"UIIT_KEY_COS_RETURN") )
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl(COS_COMMAND_RETURN, COS_ARG_NONE);
    else if ( IsCommand(strCommand, L"UIIT_KEY_COS_RIDING")
           || IsCommand(strCommand, L"UIIT_KEY_COS_DISMOUNT") )
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl(COS_COMMAND_RIDE, COS_ARG_NONE);
    else if ( IsCommand(strCommand, L"UIIT_KEY_COS_LEAVEOUT") )
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl(COS_COMMAND_LEAVE, COS_ARG_NONE);
    else if ( IsCommand(strCommand, L"UIIT_KEY_COS_FOLLOW") )
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl(COS_COMMAND_FOLLOW, COS_ARG_NONE);
    else if ( IsCommand(strCommand, L"UIIT_KEY_COS_AGGRESSIVE") )
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl(COS_COMMAND_STANCE, 1);
    else if ( IsCommand(strCommand, L"UIIT_KEY_COS_DEFENSIVE") )
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl(COS_COMMAND_STANCE, 0);
    else if ( IsCommand(strCommand, L"UIIT_KEY_COS_CHARM") )
        g_pCGInterface->OnHotkeyCommand(HOTKEY_GROUP_COS, HOTKEY_COS_CHARM);
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_FRIEND_INVITE1")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_FRIEND_INVITE2") )
    {
        if ( nArgs >= 2 )
            g_InterfaceNetSender.SendFriendRequest(&vecArgs[1]);
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_GUILD_INVITE1")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_GUILD_INVITE2") )
    {
        if ( nArgs >= 2 )
        {
            const DWORD dwTargetId = CIGIDObject::GetGidByName(vecArgs[1]);
            if ( dwTargetId )
                g_InterfaceNetSender.SendGuildInvite(dwTargetId);
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_BLOCK") )
    {
        if ( nArgs >= 2 )
            BlockWnd()->AddPermanentName(vecArgs[1]);
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_ADMISSION") )
    {
        if ( nArgs >= 2 )
            BlockWnd()->RemovePermanentName(vecArgs[1]);
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_WHISPER_BLOCK") )
    {
        if ( nArgs >= 2 )
        {
            CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
            if ( pFilter->IsAllowedName(vecArgs[1]) )
                g_InterfaceNetSender.SendChatBlockRequest(1, vecArgs[1]);
            else
                g_pCGInterface->ShowSystemMessageByType(SYSMSG_TYPE_GENERAL, Text(L"UIO_MSG_ERROR_CHARACTER_WRONGSTRING"));
        }
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_WHISPER_ADMISSION") )
    {
        if ( nArgs >= 2 )
            g_InterfaceNetSender.SendChatBlockRequest(2, vecArgs[1]);
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_REPLY1")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_REPLY2")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_REPLY3")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_REPLY4") )
    {
        // The input starts a whisper to the last partner (and keeps it).
        LWString strTarget = GetLastWhisperTarget();
        if ( !strTarget.empty() )
            SetWhisperPrefix(&strTarget);
        return true;
    }
    else if ( IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_WHISPER1")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_WHISPER2")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_WHISPER3")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_WHISPER4")
           || IsCommand(strCommand, L"UIIT_STT_CHAT_COMMAND_WHISPER5") )
    {
        // "/w name words..." is sent as "$name words...".
        if ( nArgs >= 3 )
        {
            LWString strMessage;
            for ( int i = 2; i < nArgs; ++i )
            {
                strMessage.append(vecArgs[i], 0, LWString::npos);
                strMessage.append(L" ");
            }
            LWString strLine(L"$");
            strLine.append(vecArgs[1], 0, LWString::npos);
            strLine.append(L" ");
            strLine.append(strMessage, 0, LWString::npos);
            m_pInputEdit->SetText(strLine.c_str());
            OnKeyDownSubmitChat(KEY_ENTER, 0, 0);
            bHandled = true;
        }
    }

    m_pInputEdit->SetText(L"");
    return bHandled;
}

// 0x7A9A40
void CIFChatViewer::RestoreGameFocus()
{
    SetFocus(g_pMainFrame->GetHWnd());
    GetParent()->SetFocusWindow();
}

// 0x7A9A80
void CIFChatViewer::SetCollapsed(BYTE bCollapsed)
{
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_ppTabButtons[i]->SetVisible(bCollapsed == 0);
    for ( int i = 0; i < TAB_COUNT; ++i )
        m_apTabPages[i]->SetVisible(0);
    // Map tab index to m_apTabPages[] (tabs 1 and 2 are swapped: controls 20, 22, 21, 23, 31).
    if ( !bCollapsed && m_nCurrentTab >= 0 && m_nCurrentTab < TAB_COUNT )
        m_apTabPages[s_anPageOfTab[m_nCurrentTab]]->SetVisible(1);
    m_bCollapsed = bCollapsed;
}

// 0x7A9A70 (inline)
void CIFChatViewer::FocusInput()
{
    m_pInputEdit->SetFocusWindow();
}

// 0x7A9BB0
void CIFChatViewer::StartChatCooldown(int nSeconds)
{
    m_bCanChat = 0;
    m_nCooldownSeconds = nSeconds;
    AddTimer(TIMER_COOLDOWN, COOLDOWN_INTERVAL_MS);
}

// 0x7A9BD0
void CIFChatViewer::ShowChatViewerControls(BYTE bShow)
{
    m_resource.FindValueByKey(12, true)->SetVisible(bShow);
    m_resource.FindValueByKey(14, true)->SetVisible(bShow);
    m_pSettingButton->SetVisible(bShow);
    m_pInputEdit->SetVisible(bShow);
    m_pModeButton->SetVisible(bShow);
    if ( !bShow )
    {
        m_pWhisperList->SetVisible(0);
        m_pModeViewer->SetVisible(0);
    }
    if ( m_nHeightMode )
    {
        m_resource.FindValueByKey(CONTROL_FRAME_TOP, true)->SetVisible(bShow);
        m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true)->SetVisible(bShow);
        m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true)->SetVisible(bShow);
        m_pScrollBar->SetVisible(bShow);
        SetCollapsed(bShow == 0);
    }
    else
    {
        m_pAutoOffButton->SetVisible(0);
        m_pWhisperListButton->SetVisible(0);
        m_pModeViewer->SetVisible(0);
    }
}

// 0x7A9D10
bool CIFChatViewer::ContainsScreenPoint(int x, int y)
{
    return HitTestPoint(x, y) || m_pInputEdit->IsFocused() || m_pWhisperList->HitTestPoint(x, y);
}

// 0x7A9D60
void CIFChatViewer::PositionModeViewer()
{
    POINT ptFrame;
    m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true)->GetPosition(&ptFrame);
    SIZE sizeMenu;
    m_pModeViewer->GetSize(&sizeMenu);
    m_pModeViewer->MoveToAlias(ptFrame.x + 4, ptFrame.y - 4 - sizeMenu.cy);
}

// 0x7AA690
void CIFChatViewer::SelectChatTab(int nTab)
{
    m_apTabPages[0]->SetVisible(0);
    m_apTabPages[2]->SetVisible(0);
    m_apTabPages[1]->SetVisible(0);
    m_apTabPages[3]->SetVisible(0);
    m_apTabPages[4]->SetVisible(0);
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        m_apBoards[i]->SetVisible(0);
        LinkOf(m_apBoards[i])->SetScrollBar(NULL);
    }
    m_nCurrentTab = nTab;
    m_pCurrentBoard = m_apBoards[nTab];
    LinkOf(m_pCurrentBoard)->SetScrollBar(m_pScrollBar);
    m_pScrollBar->ScrollBy(SCROLL_TO_END);
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( i == nTab )
            continue;
        m_ppTabButtons[i]->SetSelected(0);
        m_ppTabButtons[i]->FontTexture().SelectState(FONT_STATE_UNSELECTED);
    }

    // The tab's prefix replaces an empty input or a lone prefix character.
    const LWString strInput(m_pInputEdit->GetText());
    bool bReplacePrefix = false;
    if ( strInput.empty() )
        bReplacePrefix = true;
    else if ( strInput.size() == 1 )
    {
        switch ( strInput[0] )
        {
        case L'#': case L'$': case L'%': case L'&': case L'/': case L'@': case L'^': case L'~':
            bReplacePrefix = true;
            break;
        default:
            break;
        }
    }
    m_ppTabButtons[nTab]->SetSelected(1);
    if ( nTab < 0 || nTab >= TAB_COUNT )
        return;

    // The page under the tab button (tab 1 shows page 2 and tab 2 page 1: the pages are stored in
    // control order 20, 22, 21, 23, 31).
    if ( !m_bCollapsed )
        m_apTabPages[s_anPageOfTab[nTab]]->SetVisible(1);
    if ( m_nHeightMode )
        m_apBoards[nTab]->SetVisible(1);
    if ( bReplacePrefix )
        m_pInputEdit->SetText(s_aszTabPrefix[nTab]);
}

// 0x7AAC20
void CIFChatViewer::UpdateLayout()
{
    const int nTopLimit = GetCurrentDisplayConfig()->nScreenHeight - 467;
    const int nBottom   = GetCurrentDisplayConfig()->nScreenHeight - 68;
    m_nVisibleRows = ROWS_PER_HEIGHT_STEP * m_nHeightMode;
    POINT ptWindow, ptControl;
    SIZE  size;
    RECT  rc;

    if ( !m_nHeightMode )
    {
        // Collapsed: the input line only.
        MoveTo(2, nBottom - 21);
        GetSize(&size);
        SetExtentAlias(size.cx, 21);
        GetPosition(&ptWindow);
        m_pSettingButton->MoveToAlias(ptWindow.x, ptWindow.y);
        m_pInputEdit->GetPosition(&ptControl);
        GetPosition(&ptWindow);
        m_pInputEdit->MoveTo(ptControl.x, ptWindow.y);
        m_pCooldownLabel->GetPosition(&ptControl);
        GetPosition(&ptWindow);
        m_pCooldownLabel->MoveTo(ptControl.x, ptWindow.y + 3);
        m_pModeButton->GetPosition(&ptControl);
        GetPosition(&ptWindow);
        m_pModeButton->MoveTo(ptControl.x, ptWindow.y);
        SetCollapsed(1);
        for ( int i = 0; i < 4; ++i )
            m_apTabPages[i]->SetVisible(0);
        for ( int i = 0; i < 4; ++i )
            m_apBoards[i]->SetVisible(0);
        m_pScrollBar->SetVisible(0);
        m_pWhisperListButton->SetVisible(0);
        m_pAutoOffButton->SetVisible(0);
        m_pWhisperList->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_FRAME_TOP, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true)->SetVisible(0);
    }
    else
    {
        m_pWhisperListButton->SetVisible(1);
        m_pAutoOffButton->SetVisible(1);
        const int y = nTopLimit + PIXELS_PER_HEIGHT_STEP * (HEIGHT_MODE_COUNT - 1 - m_nHeightMode);
        MoveTo(2, y);
        GetSize(&size);
        SetExtentAlias(size.cx, nBottom - y);

        const int nBoardHeight = PIXELS_PER_HEIGHT_STEP * m_nHeightMode;
        const float fTrackLength = (float)(nBoardHeight - 28);
        m_pScrollBar->SetVisible(1);
        m_pScrollBar->GetRect(&rc);
        m_pScrollBar->SetTrackLength((short)(int)fTrackLength);
        m_pScrollBar->SetExtentAlias(rc.right, nBoardHeight - 28);

        // The boards share the width of the first one.
        m_apBoards[0]->GetRect(&rc);
        for ( int i = 0; i < 4; ++i )
            m_apBoards[i]->SetExtentAlias(rc.right, nBoardHeight + 7);
        for ( int i = 0; i < 4; ++i )
            m_apBoards[i]->m_nMaxVisibleRows = m_nVisibleRows;
        m_apBoards[4]->SetExtentAlias(rc.right, nBoardHeight + 7);
        m_apBoards[4]->m_nMaxVisibleRows = m_nVisibleRows;

        // The frame: top, the middle stretched, the bottom under it, then the input row.
        m_resource.FindValueByKey(CONTROL_FRAME_TOP, true)->SetVisible(1);
        CIFWnd* pMiddle = m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true);
        pMiddle->SetVisible(1);
        pMiddle->GetRect(&rc);
        pMiddle->SetExtentAlias(rc.right, nBoardHeight + 12);
        pMiddle->GetRect(&rc);
        CIFWnd* pBottom = m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true);
        pBottom->SetVisible(1);
        pBottom->GetPosition(&ptControl);
        pBottom->MoveTo(ptControl.x, rc.top + rc.bottom);
        pBottom->GetRect(&rc);
        m_pSettingButton->GetPosition(&ptControl);
        m_pSettingButton->MoveTo(ptControl.x, rc.top + rc.bottom + 1);
        POINT ptSetting;
        m_pInputEdit->GetPosition(&ptControl);
        m_pSettingButton->GetPosition(&ptSetting);
        m_pInputEdit->MoveTo(ptControl.x, ptSetting.y);
        m_pCooldownLabel->GetPosition(&ptControl);
        m_pSettingButton->GetPosition(&ptSetting);
        m_pCooldownLabel->MoveTo(ptControl.x, ptSetting.y + 3);
        m_pModeButton->GetPosition(&ptControl);
        m_pSettingButton->GetPosition(&ptSetting);
        m_pModeButton->MoveTo(ptControl.x, ptSetting.y);
        SetCollapsed(0);
    }
    SelectChatTab(m_nCurrentTab);
}

// 0x7AA2B0
LWString CIFChatViewer::GetLastWhisperTarget()
{
    return LWString(m_strLastWhisperTarget, 0, LWString::npos);
}

// 0x7AB230
SWhisperLine CIFChatViewer::SeparateWhisperName(LWString strLine)
{
    SWhisperLine line;
    if ( strLine[0] != L'$'
      && !BSAssertDialog(ASSERT_LINE_NOT_WHISPER, s_szSourceFile, "It isn't Whisper, but tried to separate name") )
        __debugbreak();
    if ( strLine[1] == L' ' || strLine[1] == L'\0' )
        return line;

    wchar_t szRest[1024];
    wcscpy_s(szRest, 1024, strLine.c_str() + 1);
    const wchar_t* p = szRest;
    while ( *p != L' ' && *p != L'\0' )
        line.strName.append(1, *p++);
    line.nNameLength = (int)line.strName.size();
    if ( *p != L'\0' )
        ++p;
    line.strMessage.assign(p);
    line.nMessageLength = (int)line.strMessage.size();
    return line;
}

// 0x7AB470
void CIFChatViewer::SetWhisperPrefix(const LWString* pName)
{
    if ( !g_pLocalPlayer )
        return;
    if ( *pName == g_pLocalPlayer->GetCharName() )
        return;
    LWString strPrefix = L"$" + *pName;
    strPrefix.append(L" ", 1);
    m_pInputEdit->SetText(strPrefix.c_str());
}

// 0x7AB5C0
void CIFChatViewer::UpdateWhisperTarget(const LWString* pName)
{
    if ( !g_pLocalPlayer )
        return;
    if ( *pName == g_pLocalPlayer->GetCharName() )
        return;
    m_strLastWhisperTarget.assign(pName->c_str());
}

// 0x7ACA30
void CIFChatViewer::AppendChatMessage(int nType, DWORD dwColor, const wchar_t* pszText, int /*nUnused*/,
                                      DWORD dwMaskValue)
{
    // The channel board of the type (beside "all"); the line-id slot it counts in.
    CIFTextBox* pChannelBoard = NULL;
    int nSeqSlot = -1;
    switch ( nType )
    {
    case 1: case 2: case 3: case 6: case 10: case 13: case CHAT_TYPE_NO_LINE_ID:
        break;
    case 4:     pChannelBoard = m_apBoards[1]; nSeqSlot = 1; break;
    case 5:     pChannelBoard = m_apBoards[2]; nSeqSlot = 2; break;
    case 8:     nSeqSlot = 3; break;     // no channel board
    case 11:    pChannelBoard = m_apBoards[3]; nSeqSlot = 3; break;
    case 16:    pChannelBoard = m_apBoards[4]; nSeqSlot = 4; break;
    default:
        return;
    }

    if ( m_apBoards[0] )
    {
        const BYTE bySeq = NextLineSeq(m_abyLineSeq[0]);
        m_apBoards[0]->AddTextW(LWString(pszText), nType == CHAT_TYPE_NO_LINE_ID ? 0 : bySeq, dwColor, dwColor,
                                0xFFFFFFFF, 0, dwMaskValue);
    }
    if ( pChannelBoard )
    {
        const BYTE bySeq = NextLineSeq(m_abyLineSeq[nSeqSlot]);
        pChannelBoard->AddTextW(LWString(pszText), nType == CHAT_TYPE_NO_LINE_ID ? 0 : bySeq, dwColor, dwColor,
                                0xFFFFFFFF, 0, dwMaskValue);
    }

    // Notices and the general types also go to the four channel boards.
    if ( nType == 2 || nType == CHAT_TYPE_NO_LINE_ID || nType == 10 || nType == 3 )
    {
        for ( int i = 1; i < TAB_COUNT; ++i )
            NextLineSeq(m_abyLineSeq[i]);
        for ( int i = 1; i < TAB_COUNT; ++i )
            AppendTextToBoard(m_apBoards[i], pszText, nType == CHAT_TYPE_NO_LINE_ID ? 0 : m_abyLineSeq[i],
                              dwColor, dwColor, 1);
    }
}

// 0x7ACFD0
void CIFChatViewer::RememberWhisperTarget(const LWString* pName)
{
    if ( !g_pLocalPlayer )
        return;
    if ( *pName == g_pLocalPlayer->GetCharName() )
        return;
    m_pWhisperList->AddWhisperContact(pName);
    UpdateWhisperTarget(pName);
}
