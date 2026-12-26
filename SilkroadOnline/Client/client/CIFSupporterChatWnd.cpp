#include "CIFSupporterChatWnd.h"
#include "CIFTextBox.h"
#include "CIFVerticalScroll.h"
#include "CIFEdit.h"
#include "CIFSliderCtrl.h"
#include "CIFButton.h"
#include "CGInterface.h"                        // g_pCGInterface->QueueChatMessage
#include "CGame.h"                              // g_Game.m_settings, m_pStringCheck, BeginNetRequest / SendNetMessage
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetHWnd
#include "CCharacterDependentData.h"            // g_charDependentData.GetTrainingCamp
#include "STrainingCampInfo.h"
#include "STrainingCampMember.h"
#include "SChatMessage.h"
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "StringConvert.h"                      // WideToMulti
#include "CTextStringManager.h"                 // g_TextStringManager
#include "client.h"                             // g_bDebugMode
#include "BSLib/ChunkAllocator.h"               // NetEngineLog
#include "BSLib/Util/StringCheck.h"             // CStringCheck
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7AE0 (registered at 0xD65D90): "CIFSupporterChatWnd", sizeof 0x888, base CIFMainFrame.
SGWndRuntimeClass g_CIFSupporterChatWndRuntimeClass("CIFSupporterChatWnd",
                                                    CIFSupporterChatWnd::CreateObject,
                                                    CIFSupporterChatWnd::DestroyObject,
                                                    &g_CIFMainFrameRuntimeClass,
                                                    sizeof(CIFSupporterChatWnd), 0);

// 0xD89FF8: the CIFSupporterChatWnd message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFSupporterChatWnd, CIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFSupporterChatWnd::OnKeyDown)          // 0x564410
    MSGMAP_ENTRY(0x5, 0x0, 0, 0, MSGSIG_V_WPARAM_POINT, CIFSupporterChatWnd::OnResized)                    // 0x563700
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CIFSupporterChatWnd::ToggleExpanded)                          // 0x563520
    MSGMAP_ENTRY(0x2, 0x806B, 19, 19, MSGSIG_V_MESSAGE_HWND, CIFSupporterChatWnd::OnTransparencyChanged)   // 0x562EA0
END_MSGMAP()


namespace
{
    const char* const s_szLayout       = "resinfo\\ifsupporterchatwnd.txt";
    const char* const s_szSourceFile   = "D:\\vss-od\\Silkroad\\Client\\client\\IFSupporterChatWnd.cpp";
    const char* const s_szSizeButton   = "interface\\chattingwnd\\chat_size_button.ddj";
    const char* const s_szScrollDown   = "interface\\chattingwnd\\chat_scroll_down.ddj";
    const char* const s_szScrollUp     = "interface\\chattingwnd\\chat_scroll_up.ddj";
    const char* const s_szSliderThumb  = "interface\\chattingwnd\\chat_transparency_button.ddj";
    const char* const s_szClampLog     = "CLAMP() ==> min(%.3f) exceeded max(%.3f) value), File: %s, Line: %d";
    const DWORD       CLAMP_LOG_FLAGS  = 0x2000001;

    const UINT  CHAR_TAB         = 9;
    const UINT  CHAR_ENTER       = 13;
    const UINT  CHAR_ESCAPE      = 27;
    const WORD  OP_CHAT          = 0x7025;
    const DWORD COLOR_FILTER     = 0xFFFF0000;   // the filter message
    const DWORD COLOR_DEFAULT    = 0xFFFFFFFF;
    const DWORD HOVER_RECT_COLOR = 0x66FFFFFF;
    const int   ROW_HEIGHT       = 14;
    const int   MAX_LINES        = 100;
    const int   MEMBER_ROWS      = 3;
    const int   ALPHA_MIN        = 50;
    const int   ALPHA_MAX        = 255;
    const int   ARROW_SIZE       = 8;

    // The chat and member boxes share this set-up (OnCreate).
    void SetUpTextBox(CIFTextBox* pBox, CIFWnd* pOwner)
    {
        pBox->m_dw1EC = reinterpret_cast<DWORD_PTR>(pOwner);   // the box's owner window
        pBox->SetRowHeight(ROW_HEIGHT);
        pBox->m_nMaxItems = MAX_LINES;
    }

    void SetUpTextBoxHover(CIFTextBox* pBox, BYTE bBottomAlign)
    {
        pBox->m_bBottomAlign = bBottomAlign;              // inline 0x638B50
        pBox->SetIndentWrappedLines(1);
        pBox->SetTrackHover(1);
        pBox->SetShowHoverRect(1);
        pBox->SetOption388(1);
        pBox->SetHoverRectColor(HOVER_RECT_COLOR);
        pBox->SetTextWidthRect(1);
        pBox->OnScrollPos(0);
    }

    // The scroll bar of a box: the arrow pictures, no track, 8 x 8 arrows, at the end.
    void SetUpScrollBar(CIFVerticalScroll* pScroll)
    {
        pScroll->SetTrackImages(LString(s_szScrollUp), LString(s_szScrollDown), LString(""));
        pScroll->SetDrawTrack(0);
        pScroll->GetDecrementButton()->SetExtentAlias(ARROW_SIZE, ARROW_SIZE);
        pScroll->GetIncrementButton()->SetExtentAlias(ARROW_SIZE, ARROW_SIZE);
        pScroll->ScrollBy(999);
    }

    // A control's {x, y, cx, cy} with x / y relative to rcWindow.
    void TakeRelativeRect(CIFWnd* pControl, const RECT& rcWindow, RECT* pOut)
    {
        pControl->GetRect(pOut);
        pOut->left -= rcWindow.left;
        pOut->top  -= rcWindow.top;
    }

    // A scroll bar's arrows placed at its top (x, y) and bottom (y + nHeight).
    void PlaceScrollArrows(CIFVerticalScroll* pScroll, int x, int y, int nHeight)
    {
        pScroll->GetDecrementButton()->MoveToAlias(x, y);
        SIZE szArrow;
        pScroll->GetIncrementButton()->GetSize(&szArrow);
        pScroll->GetIncrementButton()->MoveToAlias(x, y + nHeight - szArrow.cy);
    }
}

// 0x562E20
CIFSupporterChatWnd::CIFSupporterChatWnd()   // : CIFMainFrame() (0x816F20)
    : m_bExpanded(1)
    , m_pChat(NULL)
    , m_pChatScroll(NULL)
    , m_pMemberList(NULL)
    , m_pMemberScroll(NULL)
    , m_pInput(NULL)
    , m_pSlider(NULL)
{
    // The rects are taken by OnCreate.
}

// 0x562E80 (scalar deleting 0x5636E0): ~CIFMainFrame (0x816F60).
CIFSupporterChatWnd::~CIFSupporterChatWnd()
{
}

// 0x563670
CIFSupporterChatWnd* CIFSupporterChatWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSupporterChatWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSupporterChatWnd();
}

// 0x562DE0
void CIFSupporterChatWnd::DestroyObject(CIFSupporterChatWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSupporterChatWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x562E70)
void* CIFSupporterChatWnd::GetClassMetadataAddress()
{
    return &g_CIFSupporterChatWndRuntimeClass;
}

// slot 1 (0x563660): the dword at record+0x0C (0xEE7AEC).
INT_PTR CIFSupporterChatWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSupporterChatWndRuntimeClass.pParent;
}

// slot 3 (0x562E10)
void* CIFSupporterChatWnd::GetSharedDispatchMetadata()
{
    return &g_CIFSupporterChatWndMessageMap;
}

// 0x562EA0
void CIFSupporterChatWnd::OnTransparencyChanged(const int* pInfo, int /*nArg*/)
{
    enum { INFO_VALUE = 3 };
    int nAlpha = pInfo[INFO_VALUE];
    if ( nAlpha < ALPHA_MIN )
        nAlpha = ALPHA_MIN;
    else if ( nAlpha >= ALPHA_MAX )
        nAlpha = ALPHA_MAX;
    SetAlpha((unsigned char)nAlpha);
    m_pInput->SetAlpha((unsigned char)nAlpha);
}

// 0x562F00
void CIFSupporterChatWnd::ResizeLayout(int cx, int cy)
{
    // CLAMP(cx, created width, 552) / CLAMP(cy, created height, 411); a created size over the maximum
    // is logged and kept.
    if ( m_rcWindow.right > MAX_WIDTH )
    {
        NetEngineLog(CLAMP_LOG_FLAGS, s_szClampLog, (double)m_rcWindow.right, (double)MAX_WIDTH, s_szSourceFile, 209);
        cx = m_rcWindow.right;
    }
    if ( cx < m_rcWindow.right )
        cx = m_rcWindow.right;
    else if ( cx >= MAX_WIDTH )
        cx = MAX_WIDTH;
    if ( m_rcWindow.bottom > MAX_HEIGHT )
    {
        NetEngineLog(CLAMP_LOG_FLAGS, s_szClampLog, (double)m_rcWindow.bottom, (double)MAX_HEIGHT, s_szSourceFile, 210);
        cy = m_rcWindow.bottom;
    }
    if ( cy < m_rcWindow.bottom )
        cy = m_rcWindow.bottom;
    else if ( cy >= MAX_HEIGHT )
        cy = MAX_HEIGHT;

    SetExtentAlias(cx, cy);
    RECT rc;
    GetRect(&rc);
    const int x  = rc.left;
    const int y  = rc.top;
    const int dx = cx - m_rcWindow.right;    // the growth over the created size
    const int dy = cy - m_rcWindow.bottom;

    // The caption band.
    m_pTitle->MoveToAlias(x, y + 3);
    m_pTitle->SetExtent(cx, 19);
    m_pDragArea->MoveToAlias(x, y);
    m_pDragArea->SetExtent(cx, 19);
    SIZE sz;
    CIFWnd* pBar = m_resource.FindValueByKey(CONTROL_BAR_22, true);
    pBar->GetSize(&sz);
    pBar->SetExtent(cx, sz.cy);
    pBar = m_resource.FindValueByKey(CONTROL_BAR_21, true);
    pBar->GetSize(&sz);
    pBar->SetExtent(cx, sz.cy);

    // The member list (shown while expanded).
    CIFWnd* pFrame10 = m_resource.FindValueByKey(CONTROL_FRAME_10, true);
    pFrame10->SetExtent(m_rcFrame10.right + dx, m_rcFrame10.bottom);
    pFrame10->SetVisible(m_bExpanded);
    CIFWnd* pMembers = m_resource.FindValueByKey(CONTROL_MEMBER_LIST, true);
    pMembers->SetExtent(m_rcMemberList.right + dx, m_rcMemberList.bottom);
    pMembers->SetVisible(m_bExpanded);
    CIFVerticalScroll* pMemberScroll =
        static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_MEMBER_SCROLL, true));
    const int xMemberScroll = x + m_rcMemberScroll.left + dx;
    const int yMemberScroll = y + m_rcMemberScroll.top;
    pMemberScroll->MoveToAlias(xMemberScroll, yMemberScroll);
    pMemberScroll->SetVisible(m_bExpanded);
    PlaceScrollArrows(pMemberScroll, xMemberScroll, yMemberScroll, m_rcMemberScroll.bottom);

    // The chat part starts below the member list, or where the list is while collapsed.
    int nTop12, nTopChat, nTopChatScroll;
    if ( m_bExpanded )
    {
        nTop12         = m_rcFrame12.top;
        nTopChat       = m_rcChat.top;
        nTopChatScroll = m_rcChatScroll.top;
    }
    else
    {
        nTop12         = m_rcFrame10.top;
        nTopChat       = m_rcMemberList.top;
        nTopChatScroll = m_rcMemberScroll.top;
    }

    CIFWnd* pFrame12 = m_resource.FindValueByKey(CONTROL_FRAME_12, true);
    pFrame12->MoveToAlias(x + m_rcFrame12.left, y + nTop12);
    pFrame12->SetExtent(m_rcFrame12.right + dx, dy + m_rcFrame12.top + m_rcFrame12.bottom - nTop12);

    CIFTextBox* pChat = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_CHAT, true));
    pChat->MoveToAlias(x + m_rcChat.left, y + nTopChat);
    pChat->SetExtent(m_rcChat.right + dx, dy + m_rcChat.top + m_rcChat.bottom - nTopChat);
    pChat->m_nMaxVisibleRows = pChat->GetVisibleExtent();

    CIFVerticalScroll* pChatScroll =
        static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_CHAT_SCROLL, true));
    const int xChatScroll = x + m_rcChatScroll.left + dx;
    const int yChatScroll = y + nTopChatScroll;
    const int nChatScrollHeight = dy + m_rcChatScroll.top + m_rcChatScroll.bottom - nTopChatScroll;
    pChatScroll->MoveToAlias(xChatScroll, yChatScroll);
    pChatScroll->SetExtent(m_rcChatScroll.right, nChatScrollHeight);
    static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_CHAT, true))->SetScrollBar(pChatScroll);
    PlaceScrollArrows(pChatScroll, xChatScroll, yChatScroll, nChatScrollHeight);

    // The input line and the bottom band follow the bottom edge.
    CIFWnd* pInput = m_resource.FindValueByKey(CONTROL_INPUT, true);
    pInput->MoveToAlias(x + m_rcInput.left, y + m_rcInput.top + dy);
    pInput->SetExtent(m_rcInput.right + dx, m_rcInput.bottom);
    CIFWnd* pFrame20 = m_resource.FindValueByKey(CONTROL_FRAME_20, true);
    pFrame20->MoveToAlias(x + m_rcFrame20.left, y + m_rcFrame20.top + dy);
    pFrame20->SetExtent(m_rcFrame20.right + dx, m_rcFrame20.bottom);

    // The slider follows the right edge.
    m_resource.FindValueByKey(CONTROL_SLIDER, true)->MoveToAlias(x + m_rcSlider.left + dx, y + m_rcSlider.top);
}

// 0x563520
void CIFSupporterChatWnd::ToggleExpanded()
{
    m_bExpanded = !m_bExpanded;
    SIZE sz;
    GetSize(&sz);
    ResizeLayout(sz.cx, sz.cy);
}

// slot 36 (0x563560)
int CIFSupporterChatWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pChatScroll->ScrollBackward(0);   // one line step
    else if ( nWheel < 0 )
        m_pChatScroll->ScrollBy(0);
    return 1;
}

// 0x5635A0
void CIFSupporterChatWnd::RestoreGameFocus()
{
    SetFocus(g_pMainFrame->GetHWnd());
    GetParent()->SetFocusWindow();
}

// 0x563700
void CIFSupporterChatWnd::OnResized(int /*nArg*/, int cx, int cy)
{
    ResizeLayout(cx, cy);
}

// 0x563730
void CIFSupporterChatWnd::SendChatLine(const wchar_t* pszText, DWORD dwColor, BYTE byArg)
{
    m_pChat->AddTextW(LWString(pszText), 0, dwColor, dwColor, dwColor, 0, byArg);
}

// slot 10 (0x563990)
char CIFSupporterChatWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    {
        const LString strSizeButton(s_szSizeButton);
        CreateResizer(1, 12, 12, -1, -1, &strSizeButton);
    }
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pTitle->SetVisible(0);
    m_pCloseButton->SetVisible(0);
    CIFWnd* pBar = m_resource.FindValueByKey(CONTROL_BAR_21, true);
    pBar->SetLayoutValue1(1);
    pBar->SetLayoutValue2(1);

    // The created rects, the controls relative to the window.
    GetRect(&m_rcWindow);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_FRAME_10, true),      m_rcWindow, &m_rcFrame10);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_MEMBER_LIST, true),   m_rcWindow, &m_rcMemberList);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_MEMBER_SCROLL, true), m_rcWindow, &m_rcMemberScroll);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_FRAME_12, true),      m_rcWindow, &m_rcFrame12);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_CHAT, true),          m_rcWindow, &m_rcChat);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_CHAT_SCROLL, true),   m_rcWindow, &m_rcChatScroll);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_INPUT, true),         m_rcWindow, &m_rcInput);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_FRAME_20, true),      m_rcWindow, &m_rcFrame20);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_FRAME_17, true),      m_rcWindow, &m_rcFrame17);
    TakeRelativeRect(m_resource.FindValueByKey(CONTROL_SLIDER, true),        m_rcWindow, &m_rcSlider);

    // The chat lines.
    m_pChat = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_CHAT, true));
    SetUpTextBox(m_pChat, this);
    SetUpTextBoxHover(m_pChat, 1);
    m_pChatScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_CHAT_SCROLL, true));
    SetUpScrollBar(m_pChatScroll);
    m_pChat->SetScrollBar(m_pChatScroll);

    // The camp members.
    m_pMemberList = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_MEMBER_LIST, true));
    SetUpTextBox(m_pMemberList, this);
    m_pMemberList->m_nMaxVisibleRows = MEMBER_ROWS;
    SetUpTextBoxHover(m_pMemberList, 0);
    m_pMemberScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_MEMBER_SCROLL, true));
    SetUpScrollBar(m_pMemberScroll);
    m_pMemberList->SetScrollBar(m_pMemberScroll);

    // The input line and the transparency slider.
    m_pInput  = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_INPUT, true));
    m_pSlider = static_cast<CIFSliderCtrl*>(m_resource.FindValueByKey(CONTROL_SLIDER, true));
    m_pSlider->CreateTrackImages(LString(""), LString(""), LString(s_szSliderThumb));
    m_pSlider->SetRange(ALPHA_MIN, ALPHA_MAX, 1, 1);
    m_pSlider->SetPos(ALPHA_MAX, 1);
    m_pSlider->PositionTrackChildren(0, 0, 0, 0, 2, -1);
    SIZE szThumb;
    m_pSlider->GetThumb()->GetSize(&szThumb);
    m_pSlider->SetTrackLength(m_rcSlider.right - szThumb.cx - 2);
    m_pSlider->SetPos(m_pSlider->m_nPos, 1);

    ConfigureResizer(m_rcWindow.right, m_rcWindow.bottom, MAX_WIDTH, MAX_HEIGHT);
    SIZE sz;
    GetSize(&sz);
    ResizeLayout(sz.cx, sz.cy);
    return 1;
}

// 0x564160
void CIFSupporterChatWnd::AppendChatMessage(const char* pszText, DWORD dwColor, BYTE byArg)
{
    m_pChat->AddTextA(LString(pszText), 0, dwColor, dwColor, dwColor, 0, byArg);
}

// 0x564370
void CIFSupporterChatWnd::RefreshSupporterList()
{
    m_pMemberList->Clear();
    STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();
    if ( !pCamp )
        return;
    for ( LMap<DWORD, STrainingCampMember*>::Type::iterator it = pCamp->mapMembers.begin();
          it != pCamp->mapMembers.end(); ++it )
    {
        STrainingCampMember* pMember = it->second;
        if ( !pMember->byValue74 )
            m_pMemberList->AddTextW(pMember->strName, 0, COLOR_DEFAULT, COLOR_DEFAULT, COLOR_DEFAULT, 0, 1);
    }
}

// 0x564410
int CIFSupporterChatWnd::OnKeyDown(UINT nChar, UINT /*nRepeat*/, UINT /*nFlags*/)
{
    if ( !m_pInput->IsFocused() )
        return 0;
    if ( nChar == CHAR_TAB )
        return 1;
    if ( nChar == CHAR_ESCAPE )
    {
        RestoreGameFocus();
        return 1;
    }
    if ( nChar != CHAR_ENTER )
        return 0;

    LWString strText(m_pInput->GetText());
    if ( strText.empty() )
    {
        RestoreGameFocus();
        return 1;
    }

    const wchar_t* pszText = strText.c_str();
    LVector<LWString>::Type vecDebugArgs;
    int nDebugCommand = 0;
    if ( !(g_bDebugMode
           && g_pCGInterface->ResolveSlashCommand(pszText, &nDebugCommand, &vecDebugArgs) >= 0) )
    {
        if ( !g_Game.m_settings.bForceWindowed )   // inline 0x4F9C50: not in the start-up mission
        {
            CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
            if ( pFilter->IsBannedText(strText) )
            {
                SendChatLine(g_TextStringManager.GetText(L"UIIT_MSG_CHATWND_MESSAGE_FILTER")->c_str(),
                             COLOR_FILTER, 1);
                m_pInput->SetText(L"");
                return 1;
            }

            SChatMessage chat;
            chat.byChatType  = CHAT_TYPE_SUPPORTER;
            chat.strReceiver = L"";
            chat.strMessage  = m_pInput->GetText();
            g_pCGInterface->QueueChatMessage(&chat);
            if ( BeginNetRequest(OP_CHAT, FALSE) )
            {
                CMsgStreamBuffer msg(OP_CHAT);
                msg.BeginWrite();
                msg << chat.byChatType << chat.bySequence;
                LString strNarrow;
                WideToMulti(chat.strMessage.c_str(), &strNarrow);
                msg << strNarrow;
                msg.BeginRead();
                SendNetMessage(&msg);
            }
        }
        if ( g_Game.m_settings.bForceWindowed )
        {
            // The narrow line for the ANSI AppendChatMessage (the original passes the UTF-16 text, so
            // only its first character is shown).
            LString strLine;
            WideToMulti(pszText, &strLine);
            AppendChatMessage(strLine.c_str(), (DWORD)-1, 1);
        }
    }
    m_pInput->SetText(L"");
    return 1;
}
