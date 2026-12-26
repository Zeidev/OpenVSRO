#include "CIFJobAlias.h"
#include "CIFStatic.h"
#include "CIFEdit.h"
#include "CIFButton.h"
#include "CIFMessageBox.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // the abuse filter
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "StringConvert.h"                      // WideToLString
#include "TextUtil.h"                           // FormatInt
#include "WStringFormat.h"                      // FormatWString
#include "BSLib/Util/StringCheck.h"             // CStringCheck::IsAllowedName
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB9F4 (registered at 0xD70220): "CIFJobAlias", sizeof 0x7E4, base CIFFrame.
SGWndRuntimeClass g_CIFJobAliasRuntimeClass("CIFJobAlias", CIFJobAlias::CreateObject, CIFJobAlias::DestroyObject,
                                            &g_CIFFrameRuntimeClass, sizeof(CIFJobAlias), 0);

// 0xDB4C70: the CIFJobAlias message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFJobAlias, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFJobAlias::OnValidateAlias)                       // 0x74AE10
    MSGMAP_ENTRY(0x1, 0x0, 30, 30, MSGSIG_V, CIFJobAlias::OnConfirmAlias)                        // 0x74B950 (a jump to OnConfirmAlias 0x74B110)
    MSGMAP_ENTRY(0x1, 0x0, 31, 31, MSGSIG_V, CIFJobAlias::OnCancel)                              // 0x74AAD0
    MSGMAP_ENTRY(0x1, 0x2, 13, 13, MSGSIG_V, CIFJobAlias::OnAliasTextChanged)                    // 0x74AFE0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFJobAlias::OnConfirmationResult)   // 0x74AC80
END_MSGMAP()

namespace
{
    const char* const s_szLayout     = "resinfo\\ifjobalias.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFJobAlias.cpp";

    // The title line and the drag area over the frame's head.
    const int   HEADER_LEFT          = 10;
    const int   TITLE_TOP            = 11;
    const int   TITLE_HEIGHT         = 12;
    const int   HEADER_RIGHT_MARGIN  = 21;
    const int   DRAG_AREA_HEIGHT     = 34;

    // The confirm / cancel buttons (window-relative) per mode.
    const int   CONFIRM_LEFT         = 74;
    const int   CANCEL_LEFT          = 159;
    const int   BUTTONS_TOP_CREATE   = 113;
    const int   BUTTONS_TOP_MODIFY   = 135;

    // The window and its body per mode.
    const int   WINDOW_CX            = 297;
    const int   WINDOW_CY_CREATE     = 165;
    const int   WINDOW_CY_MODIFY     = 180;
    const int   BODY_CX              = 265;
    const int   BODY_CY_CREATE       = 109;
    const int   BODY_CY_MODIFY       = 124;

    const UINT  ALIAS_MAX_LENGTH     = 12;
    const DWORD ALIAS_EDIT_STYLE     = 2;
    const size_t ALIAS_MIN_BYTES     = 2;       // the narrow alias length range
    const size_t ALIAS_MAX_BYTES     = 12;
    const int   MODIFY_PRICE_PER_LEVEL = 50000;

    // SInterfaceNetSender::SendJobAlias kinds.
    const BYTE  ALIAS_REQUEST_CHECK  = 0;
    const BYTE  ALIAS_REQUEST_SET    = 1;

    // The filtered-name notice (system message 18467, colour 0xFFDBC99B).
    const int   NOTICE_TYPE          = 24;
    const int   NOTICE_TEXT_ID       = 18467;
    const DWORD NOTICE_COLOR         = 0xFFDBC99B;

    // The confirmation box.
    const BYTE  CONFIRM_BOX_BUTTONS  = 1;
    const BYTE  CONFIRM_BOX_LAYOUT   = 9;   // CIFMessageBox::m_byLayout of the simple box
    const int   MSGBOX_ANSWER_YES    = 1;

    void EnableButton(CInterfaceResource& resource, int nId, bool bEnable)
    {
        static_cast<CIFButton*>(resource.FindValueByKey(nId, true))->SetEnabled(bEnable);
    }
}

// 0x74AB00
CIFJobAlias::CIFJobAlias()   // : CIFFrame() (0x8151E0)
    : m_byMode(MODE_CREATE)
    , m_dwNpcId(0)
    , m_bValidated(0)
    , m_pTitle(NULL)
    , m_pDragArea(NULL)
    , m_dwSimpleMsgBoxID(0)
{
}

// 0x74AB90 (scalar deleting 0x74AC60): the alias, then ~CIFFrame (0x815210).
CIFJobAlias::~CIFJobAlias()
{
}

// 0x74ABF0
CIFJobAlias* CIFJobAlias::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFJobAlias));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFJobAlias();
}

// 0x74A950
void CIFJobAlias::DestroyObject(CIFJobAlias* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFJobAlias();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x74AB60)
void* CIFJobAlias::GetClassMetadataAddress()
{
    return &g_CIFJobAliasRuntimeClass;
}

// slot 1 (0x74AB80): the dword at record+0x0C (0xEEBA00).
INT_PTR CIFJobAlias::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFJobAliasRuntimeClass.pParent;
}

// slot 3 (0x74A970)
void* CIFJobAlias::GetSharedDispatchMetadata()
{
    return &g_CIFJobAliasMessageMap;
}

// slot 10 (0x74B4B0)
char CIFJobAlias::OnCreate(int nParam)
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
    if ( m_byMode == MODE_CREATE )
        m_pTitle->SetText(g_TextStringManager.GetText(L"UIIT_PAG_ALIAS_CREATE")->c_str());
    else if ( m_byMode == MODE_MODIFY )
        m_pTitle->SetText(g_TextStringManager.GetText(L"UIIT_PAG_ALIAS_MODIFY")->c_str());
    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);

    CIFEdit* pEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_ALIAS_EDIT, true));
    pEdit->SetMaxLength(ALIAS_MAX_LENGTH);
    pEdit->AddEditStyle(ALIAS_EDIT_STYLE);
    pEdit->SetFocusWindow();
    return 1;
}

// slot 21 (0x74AAE0)
int CIFJobAlias::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    UpdateLayout();
    return 0;   // the original returns UpdateLayout's register value
}

// slot 43 (0x74A980)
char CIFJobAlias::CloseWindow()
{
    g_pCGInterface->ToggleJobAliasWnd(0, 0, 0);
    return 1;
}

// 0x74A9A0
void CIFJobAlias::UpdateLayout()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int nWidth = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(nWidth, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    m_pDragArea->SetExtentAlias(nWidth, DRAG_AREA_HEIGHT);

    int nButtonsTop;
    if ( m_byMode == MODE_CREATE )
        nButtonsTop = BUTTONS_TOP_CREATE;
    else if ( m_byMode == MODE_MODIFY )
        nButtonsTop = BUTTONS_TOP_MODIFY;
    else
        return;
    m_resource.FindValueByKey(CONTROL_CONFIRM, true)->MoveTo(rcWindow.left + CONFIRM_LEFT, rcWindow.top + nButtonsTop);
    m_resource.FindValueByKey(CONTROL_CANCEL, true)->MoveTo(rcWindow.left + CANCEL_LEFT, rcWindow.top + nButtonsTop);
}

// 0x74AD60
void CIFJobAlias::OnAliasValidated(LWString strAlias)
{
    m_strAlias = strAlias;
    m_bValidated = 1;
    EnableButton(m_resource, CONTROL_VALIDATE, false);
    EnableButton(m_resource, CONTROL_CONFIRM, true);
}

// 0x74B6C0
void CIFJobAlias::SetMode(BYTE byMode, DWORD dwNpcId)
{
    m_byMode = byMode;
    if ( byMode == MODE_CREATE )
    {
        SetExtentAlias(WINDOW_CX, WINDOW_CY_CREATE);
        m_resource.DestroyControlsFromLayout(LString("AliasModify"));
        m_pTitle->SetText(g_TextStringManager.GetText(L"UIIT_PAG_ALIAS_CREATE")->c_str());
        m_resource.FindValueByKey(CONTROL_BODY, true)->SetExtentAlias(BODY_CX, BODY_CY_CREATE);
    }
    else if ( byMode == MODE_MODIFY )
    {
        SetExtentAlias(WINDOW_CX, WINDOW_CY_MODIFY);
        m_resource.CreateControlsFromLayout(LString("AliasModify"), this);
        m_pTitle->SetText(g_TextStringManager.GetText(L"UIIT_PAG_ALIAS_MODIFY")->c_str());
        m_resource.FindValueByKey(CONTROL_BODY, true)->SetExtentAlias(BODY_CX, BODY_CY_MODIFY);
        CIFWnd* pPrice = m_resource.FindValueByKey(CONTROL_PRICE, true);
        const LWString strPrice = FormatInt(MODIFY_PRICE_PER_LEVEL * g_pLocalPlayer->m_byLevel, 3, NULL);
        pPrice->SetText(FormatToStaticWString(L"%s", strPrice.c_str()));
    }
    else
    {
        return;
    }
    m_dwNpcId = dwNpcId;
    m_strAlias.clear();
    m_bValidated = 0;
    m_resource.FindValueByKey(CONTROL_ALIAS_EDIT, true)->SetText(L"");
    EnableButton(m_resource, CONTROL_VALIDATE, true);
    EnableButton(m_resource, CONTROL_CONFIRM, false);
    EnableButton(m_resource, CONTROL_CANCEL, true);
}

// 0x74AAD0
char CIFJobAlias::OnCancel()
{
    return CloseWindow();
}

// 0x74AE10
void CIFJobAlias::OnValidateAlias()
{
    const LWString strText(m_resource.FindValueByKey(CONTROL_ALIAS_EDIT, true)->GetText());
    if ( !m_strAlias.empty() && m_strAlias == strText )
        return;
    CStringCheck* pFilter = static_cast<CGame*>(g_pMainFrame)->m_pStringCheck;   // 0x4F9C90 (inline)
    const size_t nBytes = WideToLString(strText).size();
    if ( nBytes < ALIAS_MIN_BYTES || nBytes > ALIAS_MAX_BYTES )
        return;
    if ( pFilter->IsAllowedName(strText) )
        g_InterfaceNetSender.SendJobAlias(m_dwNpcId, ALIAS_REQUEST_CHECK, strText);
    else
        g_pCGInterface->ShowSystemMessage(NOTICE_TYPE, NOTICE_TEXT_ID, NOTICE_COLOR, 0, 1);   // 0x778190 (inline)
}

// 0x74AFE0
void CIFJobAlias::OnAliasTextChanged()
{
    if ( m_strAlias.empty() )
        return;
    const LWString strText(m_resource.FindValueByKey(CONTROL_ALIAS_EDIT, true)->GetText());
    if ( m_strAlias == strText )
        return;
    m_bValidated = 0;
    m_strAlias.clear();
    EnableButton(m_resource, CONTROL_VALIDATE, true);
    EnableButton(m_resource, CONTROL_CONFIRM, false);
}

// 0x74B110
char CIFJobAlias::OnConfirmAlias()
{
    if ( m_dwSimpleMsgBoxID )
    {
        g_pCGInterface->CloseSimpleMsgBox(m_dwSimpleMsgBoxID);
        m_dwSimpleMsgBoxID = 0;
    }

    LWString strMessage;
    if ( m_byMode == MODE_CREATE )
    {
        FormatWString(&strMessage, g_TextStringManager.GetText(L"UIIT_STT_ALIAS_CREATE_WINDOW")->c_str(),
                      g_pLocalPlayer->GetCharName().c_str(), m_strAlias.c_str());
    }
    else if ( m_byMode == MODE_MODIFY )
    {
        const LWString strPrice = FormatInt(MODIFY_PRICE_PER_LEVEL * g_pLocalPlayer->m_byLevel, 3, NULL);
        FormatWString(&strMessage, g_TextStringManager.GetText(L"UIIT_STT_ALIAS_MODIFY_WINDOW")->c_str(),
                      g_pLocalPlayer->GetJobAlias().c_str(), m_strAlias.c_str(), strPrice.c_str());
    }
    else
    {
        return 0;
    }

    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(this, LWString(L""), LWString(L"UIIT_STT_CONFIRM_BOX"),
                                                             CONFIRM_BOX_BUTTONS, NULL);
    pBox->SetTextBoxLayout(0, 1);
    pBox->SetMessageText(strMessage, 0xFFFFFFFF, 1);
    pBox->AddToTopLevelList();
    m_dwSimpleMsgBoxID = pBox->m_dwPayloadWndId;
    return 1;
}

// 0x74AC80
int CIFJobAlias::OnConfirmationResult(DWORD dwBoxId, int nAnswer)
{
    if ( m_dwSimpleMsgBoxID != dwBoxId && !BSAssertDialog(265, s_szSourceFile, "m_dwSimpleMsgBoxID == wParam") )
        __debugbreak();
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(dwBoxId));
    if ( pBox->m_byLayout == CONFIRM_BOX_LAYOUT && nAnswer == MSGBOX_ANSWER_YES && m_byMode <= MODE_MODIFY
      && m_bValidated )
    {
        if ( m_strAlias.empty() && !BSAssertDialog(278, s_szSourceFile, "!m_strAlias.empty()") )
            __debugbreak();
        g_InterfaceNetSender.SendJobAlias(m_dwNpcId, ALIAS_REQUEST_SET, m_strAlias);
        CloseWindow();
    }
    g_pCGInterface->CloseSimpleMsgBox(dwBoxId);
    m_dwSimpleMsgBoxID = 0;
    return 1;
}
