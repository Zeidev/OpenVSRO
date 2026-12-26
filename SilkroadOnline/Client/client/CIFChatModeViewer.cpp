#include "CIFChatModeViewer.h"
#include "CIFChatViewer.h"
#include "CIFTextBox.h"
#include "CIFEdit.h"
#include "CGInterface.h"                        // g_pCGInterface->GetSelectedObjectId
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICUser.h"                            // g_CICUserRuntimeClass
#include "CIGIDObject.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC148 (registered at 0xD717F0): "CIFChatModeViewer", sizeof 0x374, base CIFWnd.
SGWndRuntimeClass g_CIFChatModeViewerRuntimeClass("CIFChatModeViewer", CIFChatModeViewer::CreateObject,
                                                  CIFChatModeViewer::DestroyObject, &g_CIFWndRuntimeClass,
                                                  sizeof(CIFChatModeViewer), 0);

// 0xDBB6E8: the CIFChatModeViewer message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFChatModeViewer, CIFWnd)
    MSGMAP_ENTRY(0x2, 0x806D, 20, 20, MSGSIG_V_MESSAGE_HWND, CIFChatModeViewer::OnModeLineClicked)   // 0x7AA380
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifchatviewer.txt";
    const int         LAYOUT_EXTRA      = 8;            // the frame around the lines
    const int         FRAME_TOP_OVERLAP = 4;
    const DWORD       HOVER_RECT_COLOR  = 0x66FFFFFF;

    // The chat command each menu line starts (line 6: a whisper).
    const wchar_t* const s_aszLineCommand[] =
    {
        L"UIIT_STT_CHAT_COMMAND_FRIEND_INVITE1",
        L"UIIT_STT_CHAT_COMMAND_GUILD_INVITE1",
        L"UIIT_STT_CHAT_COMMAND_BLOCK",
        L"UIIT_STT_CHAT_COMMAND_ADMISSION",
        L"UIIT_STT_CHAT_COMMAND_WHISPER_BLOCK",
        L"UIIT_STT_CHAT_COMMAND_WHISPER_ADMISSION",
    };
    const int LINE_WHISPER = 6;
}

// 0x7A9800
CIFChatModeViewer::CIFChatModeViewer()   // : CIFWnd() (0x654520)
    : m_wLineCount(0)
{
    // m_pLines is left unset until OnCreate.
}

// 0x7A9840 (scalar deleting 0x7A9EF0): ~CIFWnd (0x653720).
CIFChatModeViewer::~CIFChatModeViewer()
{
}

// 0x7A9E80
CIFChatModeViewer* CIFChatModeViewer::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChatModeViewer));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChatModeViewer();
}

// 0x7A97B0
void CIFChatModeViewer::DestroyObject(CIFChatModeViewer* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChatModeViewer();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7A9830)
void* CIFChatModeViewer::GetClassMetadataAddress()
{
    return &g_CIFChatModeViewerRuntimeClass;
}

// slot 1 (0x7A9E70): the dword at record+0x0C (0xEEC154).
INT_PTR CIFChatModeViewer::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFChatModeViewerRuntimeClass.pParent;
}

// slot 3 (0x7A97F0)
void* CIFChatModeViewer::GetSharedDispatchMetadata()
{
    return &g_CIFChatModeViewerMessageMap;
}

// slot 10 (0x7AB850)
char CIFChatModeViewer::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("CreateChatMode"), this);
    m_pLines = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_LINES, true));
    m_pLines->SetRowHeight(LINE_HEIGHT);
    m_pLines->SetIndentWrappedLines(1);
    m_pLines->SetTrackHover(1);
    m_pLines->SetShowHoverRect(1);
    m_pLines->SetHoverRectColor(HOVER_RECT_COLOR);
    m_pLines->SetTextWidthRect(1);
    return 1;
}

// 0x7A9860
void CIFChatModeViewer::UpdateLayout()
{
    SIZE size;
    GetSize(&size);
    const int cx = size.cx;
    const int cy = LINE_HEIGHT * m_wLineCount + LAYOUT_EXTRA;
    SetExtent(cx, cy);
    m_resource.FindValueByKey(CONTROL_LINES, true)->SetExtent(cx, cy);
    m_resource.FindValueByKey(CONTROL_BACKGROUND, true)->SetExtent(cx, cy);
    m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true)->SetExtent(cx, cy);

    POINT ptMiddle;
    m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true)->GetPosition(&ptMiddle);
    SIZE sizeMiddle;
    m_resource.FindValueByKey(CONTROL_FRAME_MIDDLE, true)->GetSize(&sizeMiddle);
    m_resource.FindValueByKey(CONTROL_FRAME_TOP, true)->MoveTo(ptMiddle.x, ptMiddle.y - FRAME_TOP_OVERLAP);
    m_resource.FindValueByKey(CONTROL_FRAME_BOTTOM, true)->MoveTo(ptMiddle.x, ptMiddle.y + sizeMiddle.cy);
}

// 0x7AA0B0
void CIFChatModeViewer::AppendModeLine(LWString strLine)
{
    m_pLines->AddTextW(strLine, m_wLineCount, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0, 1);
    ++m_wLineCount;
    UpdateLayout();
}

// 0x7AA380
void CIFChatModeViewer::OnModeLineClicked(const int* /*pInfo*/, const void* /*pArgument*/)
{
    LWString strCommand;
    const int nLine = m_pLines->GetSelectedRow();
    if ( nLine >= 0 && nLine < LINE_WHISPER )
    {
        strCommand.assign(*g_TextStringManager.GetText(s_aszLineCommand[nLine]), 0, LWString::npos);
        strCommand.append(L" ");
    }
    else if ( nLine == LINE_WHISPER )
    {
        strCommand = L"$";
    }

    // The selected player (not the local one) is the command's target.
    CIGIDObject* pSelected = CIGIDObject::GetGidObject(g_pCGInterface->GetSelectedObjectId());
    if ( pSelected && pSelected != g_pLocalPlayer && pSelected->IsKindOf(&g_CICUserRuntimeClass) )
        strCommand.append(pSelected->m_strName, 0, LWString::npos);

    CIFChatViewer* pChatViewer = static_cast<CIFChatViewer*>(GetParent());
    pChatViewer->GetInputEdit()->SetText(strCommand.c_str());
    static_cast<CIFChatViewer*>(GetParent())->FocusInput();
    SetVisible(0);
}
