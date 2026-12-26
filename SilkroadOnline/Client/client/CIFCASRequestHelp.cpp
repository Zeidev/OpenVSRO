#include "CIFCASRequestHelp.h"
#include "CIFComboBox.h"
#include "CIFEdit.h"
#include "CIFMessageBox.h"
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // g_pMainFrame: the text filter
#include "BSLib/Util/StringCheck.h"             // CStringCheck::IsBannedText (0x8C4020)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <wchar.h>                              // wcslen

// --- runtime-class record ---
// 0x00EEC7E8 (registered at 0xD737B0): "CIFCASRequestHelp", sizeof 0x810, base CIFFrame.
SGWndRuntimeClass g_CIFCASRequestHelpRuntimeClass("CIFCASRequestHelp", CIFCASRequestHelp::CreateObject,
                                                  CIFCASRequestHelp::DestroyObject, &g_CIFFrameRuntimeClass,
                                                  sizeof(CIFCASRequestHelp), 0);

// 0xDCDF18: the CIFCASRequestHelp message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFCASRequestHelp, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFCASRequestHelp::OnKeyDown)      // 0x7F0E00
    MSGMAP_ENTRY(0x1, 0x0, 35, 35, MSGSIG_V, CIFCASRequestHelp::ValidateAndSubmitRequest)            // 0x7F0A60
    MSGMAP_ENTRY(0x1, 0x0, 36, 36, MSGSIG_V, CIFCASRequestHelp::OnCancel)                            // 0x7F0450
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFCASRequestHelp::OnMessageBoxResult)   // 0x7F0460
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifcasrequesthelp.txt";

    // The combo entries, CATEGORY_* order.
    const wchar_t* const s_aszCategoryKeys[] =
    {
        L"UIIT_STT_CAS_CUSTOMER_CENTER_REPORT_NOT_MOVE",
        L"UIIT_STT_CAS_CUSTOMER_CENTER_REPORT_BAD_MANNERED",
        L"UIIT_STT_CAS_CUSTOMER_CENTER_REPORT_ADVERTISING",
        L"UIIT_STT_CAS_CUSTOMER_CENTER_REPORT_ACCOUNT_RELATED",
        L"UIIT_STT_CAS_CUSTOMER_CENTER_REPORT_BUG",
        L"UIIT_STT_CAS_CUSTOMER_CENTER_REPORT_ILLEGAL_SOFTWARE",
        L"UIIT_STT_CAS_CUSTOMER_CENTER_ETC",                        // 0xDB6648
    };
    const int CATEGORY_COUNT = sizeof(s_aszCategoryKeys) / sizeof(s_aszCategoryKeys[0]);

    // The edit limits (SetMaxLength) and the limits checked on submit.
    const UINT   CHAR_NAME_MAX_INPUT  = 12;
    const UINT   EMAIL_MAX_INPUT      = 30;
    const UINT   CONTENTS_MAX_INPUT   = 512;
    const size_t CHAR_NAME_MAX        = 0x11;
    const size_t EMAIL_MAX            = 0x28;
    const size_t CONTENTS_MAX         = 0x200;
    const DWORD  CONTENTS_EDIT_STYLE  = 0x42;

    // The title line and the drag area over the frame's head.
    const int    HEADER_LEFT          = 10;
    const int    TITLE_TOP            = 11;
    const int    TITLE_HEIGHT         = 12;
    const int    HEADER_RIGHT_MARGIN  = 21;
    const int    DRAG_AREA_HEIGHT     = 34;

    // The confirm box of a request (SetParam "type").
    const DWORD  BOX_SEND_REQUEST     = 300;
    const BYTE   LISTBUTTONS_YES_NO   = 1;
    const int    SYSTEM_MESSAGE_NOTICE = 0;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The error as a system message and a notification.
    void ShowInputError(const wchar_t* pszKey)
    {
        const LWString strError(Text(pszKey));
        g_pCGInterface->ShowSystemMessageByType(SYSTEM_MESSAGE_NOTICE, strError.c_str());
        g_pCGInterface->ShowNotificationIfNonEmpty(&strError);
    }
}

// 0x7F0490
CIFCASRequestHelp::CIFCASRequestHelp()   // : CIFFrame() (0x8151E0)
    : m_pTitle(NULL),
      m_pDragArea(NULL)
{
}

// 0x7F0520 (scalar deleting 0x7F0660): the three strings, then ~CIFFrame (0x815210).
CIFCASRequestHelp::~CIFCASRequestHelp()
{
}

// 0x7F05F0
CIFCASRequestHelp* CIFCASRequestHelp::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCASRequestHelp));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCASRequestHelp();
}

// 0x7F0390
void CIFCASRequestHelp::DestroyObject(CIFCASRequestHelp* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCASRequestHelp();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7F04F0)
void* CIFCASRequestHelp::GetClassMetadataAddress()
{
    return &g_CIFCASRequestHelpRuntimeClass;
}

// slot 1 (0x7F0510): the dword at record+0x0C (0xEEC7F4).
INT_PTR CIFCASRequestHelp::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCASRequestHelpRuntimeClass.pParent;
}

// slot 3 (0x7F03B0)
void* CIFCASRequestHelp::GetSharedDispatchMetadata()
{
    return &g_CIFCASRequestHelpMessageMap;
}

// slot 10 (0x7F0860)
char CIFCASRequestHelp::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    CIFComboBox* pCategory = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_CATEGORY, true));
    pCategory->SetMaxVisibleItems(CATEGORY_COUNT);
    pCategory->SetLayoutValue1(0);
    for ( int i = 0; i < CATEGORY_COUNT; ++i )
        pCategory->AppendItem(Text(s_aszCategoryKeys[i]));
    pCategory->SetCurrentSelection(CATEGORY_NOT_MOVE);

    CIFEdit* pCharName = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_CHAR_NAME, true));
    pCharName->SetMaxLength(CHAR_NAME_MAX_INPUT);
    static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_EMAIL, true))->SetMaxLength(EMAIL_MAX_INPUT);
    CIFEdit* pContents = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_CONTENTS, true));
    pContents->SetMaxLength(CONTENTS_MAX_INPUT);
    pContents->AddEditStyle(CONTENTS_EDIT_STYLE);
    RECT rcContents;   // {x, y, cx, cy}
    pContents->GetRect(&rcContents);
    pContents->SetWidth(rcContents.right);
    pCharName->SetFocusWindow();
    return 1;
}

// slot 21 (0x7F0470)
int CIFCASRequestHelp::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutTitleControls();
    return 0;   // the original returns the last child call's register value
}

// slot 43 (0x7F03C0)
char CIFCASRequestHelp::CloseWindow()
{
    // The original calls the empty stub 0x799010 (nullsub) with 0 here.
    return 1;
}

// 0x7F03D0
void CIFCASRequestHelp::LayoutTitleControls()
{
    // m_pTitle / m_pDragArea are never created: they start NULL and are left out (the original never
    // initialises them, so a resize calls through whatever the allocation left there).
    if ( !m_pTitle || !m_pDragArea )
        return;
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int nWidth = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(nWidth, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    m_pDragArea->SetExtentAlias(nWidth, DRAG_AREA_HEIGHT);
}

// 0x7F0680
void CIFCASRequestHelp::ShowRequestConfirmation()
{
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(GetParent(), LWString(L""),
                                                             LWString(L"UIIT_STT_CAS_CUSTOMER_CENTER"),
                                                             LISTBUTTONS_YES_NO, this);
    if ( !pBox )
        return;
    pBox->SetMessageText(LWString(Text(L"UIIT_STT_CAS_CUSTOMER_CENTER_HELP_REQUEST_1")), 0xFFFFFFFF, 1);
    pBox->SetMessageText(LWString(Text(L"UIIT_STT_CAS_CUSTOMER_CENTER_HELP_REQUEST_2")), 0xFFFFFFFF, 1);
    pBox->SetMessageText(LWString(Text(L"UIIT_STT_CAS_CUSTOMER_CENTER_HELP_REQUEST_3")), 0xFFFFFFFF, 1);
    pBox->SetParam("type", BOX_SEND_REQUEST);
}

// 0x7F0E00
int CIFCASRequestHelp::OnKeyDown(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey == VK_TAB )
    {
        CIFEdit* pCharName = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_CHAR_NAME, true));
        int nNext = CONTROL_EMAIL;
        if ( !pCharName->IsFocused() )
        {
            if ( static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_EMAIL, true))->IsFocused() )
            {
                m_resource.FindValueByKey(CONTROL_CONTENTS, true)->SetFocusWindow();
                return 1;
            }
            if ( static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_CHAR_NAME, true))->IsFocused() )
                return 1;
            nNext = CONTROL_CHAR_NAME;
        }
        m_resource.FindValueByKey(nNext, true)->SetFocusWindow();
        return 1;
    }
    if ( nKey != VK_RETURN )
        return 0;
    ValidateAndSubmitRequest();
    return 1;
}

// 0x7F0A60
void CIFCASRequestHelp::ValidateAndSubmitRequest()
{
    CIFComboBox* pCategory = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_CATEGORY, true));
    CIFWnd* pCharName = m_resource.FindValueByKey(CONTROL_CHAR_NAME, true);
    CIFWnd* pEmail = m_resource.FindValueByKey(CONTROL_EMAIL, true);
    CIFWnd* pContents = m_resource.FindValueByKey(CONTROL_CONTENTS, true);
    if ( !pCategory || !pCharName || !pEmail || !pContents )
    {
        CloseWindow();
        return;
    }

    m_nCategory = pCategory->m_nSelection;          // inline 0x6321C0
    m_strCharName = pCharName->GetText();
    m_strEmail = pEmail->GetText();
    m_strContents = pContents->GetText();

    // A report about another player needs his name.
    if ( (m_nCategory == CATEGORY_BAD_MANNERED || m_nCategory == CATEGORY_ADVERTISING
          || m_nCategory == CATEGORY_ACCOUNT_RELATED || m_nCategory == CATEGORY_ILLEGAL_SOFTWARE)
         && m_strCharName.empty() )
    {
        ShowInputError(L"UIO_MSG_ERROR_INPUT");
        return;
    }
    if ( m_strEmail.empty() )
    {
        ShowInputError(L"UIIT_MSG_CAS_CUSTOMER_CENTER_ERR_EMAIL");
        return;
    }
    if ( m_strContents.empty() )
    {
        ShowInputError(L"UIIT_MSG_CAS_CUSTOMER_CENTER_ERR_NOTINPUT");
        return;
    }
    CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
    if ( pFilter->IsBannedText(m_strContents) || pFilter->IsBannedText(m_strEmail)
         || pFilter->IsBannedText(m_strCharName) )
    {
        ShowInputError(L"UIIT_MSG_CHATWND_MESSAGE_FILTER");                    // 0xD8A248
        return;
    }
    if ( wcslen(m_strContents.c_str()) > CONTENTS_MAX || wcslen(m_strEmail.c_str()) > EMAIL_MAX
         || wcslen(m_strCharName.c_str()) > CHAR_NAME_MAX )
    {
        // Not in the original (fix): the over-long input is reported and the request stops here, like every other input
        // error (the original still opened the confirm box below).
        ShowInputError(L"UIIT_MSG_CAS_CUSTOMER_CENTER_ERR_INPUTERR");
        return;
    }
    ShowRequestConfirmation();
}

// 0x7F0450
char CIFCASRequestHelp::OnCancel()
{
    return CloseWindow();
}

// 0x7F0460
int CIFCASRequestHelp::OnMessageBoxResult(int /*wParam*/, int /*lParam*/)
{
    return 1;
}
