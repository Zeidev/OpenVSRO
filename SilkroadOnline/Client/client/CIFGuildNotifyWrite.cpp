#include "client/ClientNet.h"                 // winsock2.h before windows.h (CInterfaceNetSender.h)
#include "CIFGuildNotifyWrite.h"
#include "CIFEdit.h"
#include "CIFStatic.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB368 (registration call 0xD6EC50): "CIFGuildNotifyWrite", sizeof 0x7D0, base CIFFrame.
SGWndRuntimeClass g_CIFGuildNotifyWriteRuntimeClass("CIFGuildNotifyWrite", CIFGuildNotifyWrite::CreateObject,
                                                    CIFGuildNotifyWrite::DestroyObject, &g_CIFFrameRuntimeClass,
                                                    sizeof(CIFGuildNotifyWrite), 0);

// 0xDB048C: the CIFGuildNotifyWrite message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFGuildNotifyWrite, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFGuildNotifyWrite::OnTabKey)   // 0x70B5A0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFGuildNotifyWrite::OnConfirm)                       // 0x70BA30
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFGuildNotifyWrite::OnCancel)                        // 0x70B5F0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifguildnotifywrite.txt";

    const int   KEY_TAB                 = 9;
    const DWORD TEXT_EDIT_STYLE         = 0x42;     // CIFEdit::AddEditStyle: multi-line with a scroll bar
    const DWORD FONT_MASK_SLOT          = 5;

    // CGInterface::ShowSystemMessage channels, texts and colour.
    const int   SYSMSG_GUILD            = 16;
    const int   SYSMSG_TRAINING_CAMP    = 29;
    const int   TEXT_NO_TITLE           = 0x4C22;
    const int   TEXT_NO_TEXT            = 0x4C23;
    const int   TEXT_CAMP_NOTICE_EMPTY  = 0x6817;
    const DWORD kSystemMessageColor     = 0xFFDBC99B;
}

// 0x70B4B0
CIFGuildNotifyWrite::CIFGuildNotifyWrite()   // : CIFFrame() (0x8151E0)
{
    m_pTitleEdit = NULL;
    m_pTextEdit  = NULL;
    m_pRemaining = NULL;
    m_pControl12 = NULL;
    m_pControl13 = NULL;
    m_pDragBar   = NULL;
    m_pCaption   = NULL;
}

// 0x70B510 (scalar deleting 0x70B6A0)
CIFGuildNotifyWrite::~CIFGuildNotifyWrite()
{
    // ~CIFFrame (0x815210) - implicit.
}

// 0x70B620
CIFGuildNotifyWrite* CIFGuildNotifyWrite::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildNotifyWrite));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildNotifyWrite();
}

// 0x70B480
void CIFGuildNotifyWrite::DestroyObject(CIFGuildNotifyWrite* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildNotifyWrite();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x70B500)
void* CIFGuildNotifyWrite::GetClassMetadataAddress()
{
    return &g_CIFGuildNotifyWriteRuntimeClass;
}

// slot 1 (0x70B610): the dword at record+0x0C (0xEEB374).
INT_PTR CIFGuildNotifyWrite::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildNotifyWriteRuntimeClass.pParent;
}

// slot 3 (0x70B4A0)
void* CIFGuildNotifyWrite::GetSharedDispatchMetadata()
{
    return &g_CIFGuildNotifyWriteMessageMap;
}

// slot 21 (0x70B580)
int CIFGuildNotifyWrite::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutControls();
    return 0;   // the original returns LayoutControls' residue
}

// 0x70B530
void CIFGuildNotifyWrite::LayoutControls()
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    m_pDragBar->MoveTo(rc.left + 10, rc.top);
    m_pDragBar->SetExtentAlias(rc.right - 21, 34);
}

// slot 10 (0x70BA50)
char CIFGuildNotifyWrite::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    RECT rcMargins = { 0, 0, 0, 0 };
    RECT rcWindow;
    GetRect(&rcWindow);
    RECT rcBar = { 10, 0, rcWindow.right - 21, 34 };   // {x, y, cx, cy}
    m_pDragBar = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rcBar, CONTROL_DRAG_BAR, 0));
    m_pDragBar->SetClientMargins(&rcMargins);
    m_pDragBar->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragBar->SetLayoutValue1(1);
    m_pDragBar->SetLayoutValue2(0);

    m_pRemaining = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_REMAINING, true));
    m_pTitleEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_TITLE_EDIT, true));
    m_pTextEdit  = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_TEXT_EDIT, true));
    m_pControl12 = m_resource.FindValueByKey(CONTROL_12, true);
    m_pControl13 = m_resource.FindValueByKey(CONTROL_13, true);
    m_pCaption   = m_resource.FindValueByKey(CONTROL_CAPTION, true);
    m_pControl12->m_fontTexture.AddMaskSlot(FONT_MASK_SLOT, 1);
    m_pControl13->m_fontTexture.AddMaskSlot(FONT_MASK_SLOT, 1);

    m_pTitleEdit->SetMaxLength(TITLE_MAX_LENGTH);
    m_pTextEdit->SetMaxLength(TEXT_MAX_BYTES);
    m_pTextEdit->AddEditStyle(TEXT_EDIT_STYLE);
    RECT rcText;
    m_pTextEdit->GetRect(&rcText);
    m_pTextEdit->SetWidth(rcText.right);
    m_pTitleEdit->SetFocusWindow();
    return 1;
}

// slot 12 (0x70B6C0)
void CIFGuildNotifyWrite::UpdateChildrenAndOrder()
{
    const int nUsedBytes = (int)m_pTextEdit->m_strMultiByte.size();
    m_pRemaining->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_MSG_GUILD_COMMON_KNOW_REMIND")->c_str(),
                                   nUsedBytes, TEXT_MAX_BYTES);
    CIFWnd::UpdateChildrenAndOrder();
}

// 0x70B720
void CIFGuildNotifyWrite::SetNoticeType(BYTE byType)
{
    m_byNoticeType = byType;
    if ( byType == NOTICE_GUILD )
        m_pCaption->SetText(g_TextStringManager.GetText(L"UIIT_STT_GUILD_COMMON_KNOW")->c_str());
    else if ( byType == NOTICE_TRAINING_CAMP )
        m_pCaption->SetText(g_TextStringManager.GetText(L"UIIT_CTL_TC_COMMON")->c_str());
}

// 0x70B5A0
int CIFGuildNotifyWrite::OnTabKey(int nKey, int /*nRepeat*/, int /*nFlags*/)
{
    if ( nKey != KEY_TAB )
        return 0;
    if ( m_pTitleEdit->IsFocused() )
        m_pTextEdit->SetFocusWindow();
    else
        m_pTitleEdit->SetFocusWindow();
    return 1;
}

// 0x70B7B0
char CIFGuildNotifyWrite::SubmitNotice()
{
    LWString strTitle(m_pTitleEdit->GetText());
    LWString strText(m_pTextEdit->GetText());
    switch ( m_byNoticeType )
    {
    case NOTICE_GUILD:
        if ( strTitle.empty() )
        {
            g_pCGInterface->ShowSystemMessage(SYSMSG_GUILD, TEXT_NO_TITLE, kSystemMessageColor, 0, 1);
            return 0;
        }
        if ( strText.empty() )
        {
            g_pCGInterface->ShowSystemMessage(SYSMSG_GUILD, TEXT_NO_TEXT, kSystemMessageColor, 0, 1);
            return 0;
        }
        g_InterfaceNetSender.SendGuildNotice(&strTitle, &strText);
        break;
    case NOTICE_TRAINING_CAMP:
        if ( strTitle.empty() || strText.empty() )
        {
            g_pCGInterface->ShowSystemMessage(SYSMSG_TRAINING_CAMP, TEXT_CAMP_NOTICE_EMPTY, kSystemMessageColor, 0, 1);
            return 0;
        }
        g_InterfaceNetSender.SendTrainingCampNotice(&strTitle, &strText);
        break;
    }
    return 1;
}

// 0x70BA30 (message-map handler): the notice sent, the window closes.
void CIFGuildNotifyWrite::OnConfirm()
{
    if ( SubmitNotice() )
        g_pCGInterface->ToggleGuildNotifyWriteWnd(0, 0);
}

// 0x70B5F0 (message-map handler): the window closes.
void CIFGuildNotifyWrite::OnCancel()
{
    g_pCGInterface->ToggleGuildNotifyWriteWnd(0, 0);
}
