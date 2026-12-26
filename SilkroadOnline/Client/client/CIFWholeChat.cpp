#include "CIFWholeChat.h"
#include "CIFStatic.h"
#include "CIFEdit.h"
#include "CIFButton.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFMainPopup.h"                       // GetInventory
#include "CIFInventory.h"                       // GetItemAt
#include "CSOItem.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // g_pMainFrame: the text filter
#include "BSLib/Util/StringCheck.h"             // CStringCheck::IsBannedText (0x8C4020)
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC7A8 (registered at 0xD73650): "CIFWholeChat", sizeof 0x7C4, base CIFFrame.
SGWndRuntimeClass g_CIFWholeChatRuntimeClass("CIFWholeChat", CIFWholeChat::CreateObject, CIFWholeChat::DestroyObject,
                                             &g_CIFFrameRuntimeClass, sizeof(CIFWholeChat), 0);

// 0xDCDA78: the CIFWholeChat message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFWholeChat, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFWholeChat::OnKeyDown)       // 0x7EF900
    MSGMAP_ENTRY(0x1, 0x0, 31, 31, MSGSIG_V, CIFWholeChat::SubmitMessage)                        // 0x7EF550
    MSGMAP_ENTRY(0x1, 0x0, 32, 32, MSGSIG_V, CIFWholeChat::OnCancel)                             // 0x7EF490
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifwholechat.txt";

    // The title line and the drag area over the frame's head.
    const int   HEADER_LEFT          = 10;
    const int   TITLE_TOP            = 12;
    const int   TITLE_HEIGHT         = 12;
    const int   HEADER_RIGHT_MARGIN  = 21;
    const int   DRAG_AREA_HEIGHT     = 34;

    const DWORD INPUT_EDIT_STYLE     = 2;
    const UINT  INPUT_MAX_LENGTH     = 100;
    const int   SYSTEM_MESSAGE_NOTICE = 0;

    void ShowNotice(const wchar_t* pszKey)
    {
        g_pCGInterface->ShowSystemMessageByType(SYSTEM_MESSAGE_NOTICE, g_TextStringManager.GetText(pszKey)->c_str());
    }
}

// 0x7EF2B0
CIFWholeChat::CIFWholeChat()   // : CIFFrame() (0x8151E0)
    : m_nInventorySlot(-1)
    , m_nRemainingCount(0)
    , m_pInput(NULL)
    , m_pTitle(NULL)
    , m_pDragArea(NULL)
{
}

// 0x7EF300 (scalar deleting 0x7EF530): ~CIFFrame (0x815210).
CIFWholeChat::~CIFWholeChat()
{
}

// 0x7EF4C0
CIFWholeChat* CIFWholeChat::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFWholeChat));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFWholeChat();
}

// 0x7EF270
void CIFWholeChat::DestroyObject(CIFWholeChat* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFWholeChat();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7EF2F0)
void* CIFWholeChat::GetClassMetadataAddress()
{
    return &g_CIFWholeChatRuntimeClass;
}

// slot 1 (0x7EF4B0): the dword at record+0x0C (0xEEC7B4).
INT_PTR CIFWholeChat::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFWholeChatRuntimeClass.pParent;
}

// slot 3 (0x7EF2A0)
void* CIFWholeChat::GetSharedDispatchMetadata()
{
    return &g_CIFWholeChatMessageMap;
}

// slot 10 (0x7EF6F0)
char CIFWholeChat::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // The title line and the drag area over the frame's head (x, y, cx, cy).
    const RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWindow;
    GetRect(&rcWindow);
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    m_pTitle->SetClientMargins(&rcNoMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pTitle->SetText(g_TextStringManager.GetText(L"UIIT_STT_WHOLECHAT")->c_str());
    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);

    m_pInput = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_INPUT, true));
    m_pInput->AddEditStyle(INPUT_EDIT_STYLE);
    m_pInput->SetMaxLength(INPUT_MAX_LENGTH);
    RECT rcInput;   // {x, y, cx, cy}
    m_pInput->GetRect(&rcInput);
    m_pInput->SetWidth(rcInput.right);
    m_pInput->SetFocusWindow();
    return 1;
}

// slot 21 (0x7EF3A0)
int CIFWholeChat::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutTitleControls();
    return 0;   // the original returns the last child call's register value
}

// slot 43 (0x7EF3C0)
char CIFWholeChat::CloseWindow()
{
    g_pCGInterface->ShowWholeChat(0, -1);
    return 1;
}

// 0x7EF320
void CIFWholeChat::LayoutTitleControls()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int nWidth = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(nWidth, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    m_pDragArea->SetExtentAlias(nWidth, DRAG_AREA_HEIGHT);
}

// 0x7EF400
void CIFWholeChat::UpdateRemainingCount(int nCount)
{
    if ( nCount < 0 )
        nCount = (int)g_pCGInterface->GetMainPopup()->GetInventory()->GetItemAt(m_nInventorySlot)->GetOverlapCount();
    m_nRemainingCount = nCount;
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_SEND, true))->SetEnabled(nCount != 0);
    static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_COUNT, true))->SetTextFormatted(L"%d", nCount);
}

// 0x7EF550
void CIFWholeChat::SubmitMessage()
{
    const LWString strMessage(m_pInput->GetText());
    if ( m_nRemainingCount > 0 )
    {
        CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
        if ( strMessage.empty() )
            ShowNotice(L"UIIT_STT_WHOLECHAT_INPUTMSG");
        else if ( pFilter->IsBannedText(strMessage) )
            ShowNotice(L"UIIT_MSG_WHOLECHATERR_NOTINUSEMSG");
        else
            g_pCGInterface->UseGlobalChatItem(GetInventorySlot(), strMessage);
    }
    m_pInput->SetText(L"");
}

// 0x7EF490
char CIFWholeChat::OnCancel()
{
    return CloseWindow();
}

// 0x7EF900
int CIFWholeChat::OnKeyDown(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey == VK_RETURN )
    {
        SubmitMessage();
        return 1;
    }
    if ( nKey == VK_ESCAPE )
    {
        OnCancel();
        return 1;
    }
    return 0;
}
