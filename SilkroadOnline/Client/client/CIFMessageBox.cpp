#include "CIFMessageBox.h"
#include "CIFTimeDrivenWnd.h"
#include "CIFPML.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFStatic.h"
#include "CPMLParser.h"                         // CPMLParser::IsSml2Text (0x9B3AA0)
#include "CIFCheckBox.h"
#include "CIFButton.h"                          // g_CIFButtonRuntimeClass
#include "CIFTextBox.h"                         // the simple layout's text box
#include "CIFEdit.h"                            // the quantity / input / coupon / mentor edits
#include "CTextStringManager.h"                 // g_TextStringManager: the UI texts
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame: the default font, the quit process
#include "CGInterface.h"
#include "CNIFWorldMap.h"                         // SetDestinationMode
#include "CGEffSoundBody.h"                     // g_pSoundBody (snd_window_open / _close)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CIGIDObject.h"                        // GetGidObject
#include "CCharacterDependentData.h"
#include "SGuildMember.h"
#include "SMentorJoinRequest.h"
#include "CGFontTexture.h"                      // the text width of a text-box row / label
#include "SIFListItem.h"                        // the text-box rows
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord (byCountry)
#include "BSLib/BSDebug.h"                      // BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DTexture9, D3DSURFACE_DESC
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _wtol, _i64tow_s
#include <wchar.h>

// --- runtime-class records ---
// 0x00EE95A0 (registered at 0xD6ABF0): "CIFMessageBox", sizeof 0xCA0, base CIFFrame.
SGWndRuntimeClass g_CIFMessageBoxRuntimeClass("CIFMessageBox", CIFMessageBox::CreateObject,
                                              CIFMessageBox::DestroyObject, &g_CIFFrameRuntimeClass,
                                              sizeof(CIFMessageBox), 0);
extern SGWndRuntimeClass g_CIFStaticRuntimeClass;          // 0x00EE9720  CIFStatic
extern SGWndRuntimeClass g_CPSQuitRuntimeClass;            // 0x00EED894  CPSQuit

// The CIFMessageBox object list (statics 0xEB5E2C auto-link (1), 0xEB5E30 count, 0xEB5E34 head,
// 0xEB5E38 tail, 0xEB5E3C cursor, 0xEB5E40 cursor flags): every box links itself on construction.
template <> BOOL CClassLink<CIFMessageBox>::ms_bAutoLink = TRUE;

// 0xD9B174: the CIFMessageBox message map (its button handlers are the On*/Accept*/Cancel* members).
// The entry table is filled by a dynamic initializer; the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFMessageBox, CIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFMessageBox::HandleMessageBoxKey)   // 0x6449D0
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CIFMessageBox::AcceptMessageBox)                         // 0x63B6E0
    MSGMAP_ENTRY(0x1, 0x0, 201, 201, MSGSIG_V, CIFMessageBox::CancelMessageBox)                         // 0x63B8B0
    MSGMAP_ENTRY(0x1, 0x0, 202, 202, MSGSIG_V, CIFMessageBox::HandleAlternateAction)                    // 0x641EB0
    MSGMAP_ENTRY(0x1, 0x0, 203, 203, MSGSIG_V, CIFMessageBox::OnButtonToggleInterface)                  // 0x63B9A0
    MSGMAP_ENTRY(0x1, 0x0, 215, 215, MSGSIG_V, CIFMessageBox::AcceptNumericMessage)                     // 0x63D7F0
    MSGMAP_ENTRY(0x1, 0x0, 216, 216, MSGSIG_V, CIFMessageBox::CancelNumericMessage)                     // 0x63BC50
    MSGMAP_ENTRY(0x1, 0x0, 52, 52, MSGSIG_V, CIFMessageBox::OnConfirmPointClicked)                      // 0x640F10
    MSGMAP_ENTRY(0x1, 0x0, 205, 205, MSGSIG_V, CIFMessageBox::AcceptStringMessage)                      // 0x6444C0
    MSGMAP_ENTRY(0x1, 0x0, 206, 206, MSGSIG_V, CIFMessageBox::CancelStringMessage)                      // 0x63BE30
    MSGMAP_ENTRY(0x1, 0x0, 220, 220, MSGSIG_V, CIFMessageBox::AcceptSecondNumericMessage)               // 0x63D920
    MSGMAP_ENTRY(0x1, 0x0, 221, 221, MSGSIG_V, CIFMessageBox::CancelSecondNumericMessage)               // 0x63BE60
    MSGMAP_ENTRY(0x1, 0x0, 252, 252, MSGSIG_V, CIFMessageBox::AcceptPayloadMessage)                     // 0x644510
    MSGMAP_ENTRY(0x1, 0x0, 253, 253, MSGSIG_V, CIFMessageBox::CancelPayloadMessage)                     // 0x63BEE0
    MSGMAP_ENTRY(0x1, 0x0, 83, 83, MSGSIG_V, CIFMessageBox::OnButtonOkWithNumber)                       // 0x63DCC0
    MSGMAP_ENTRY(0x1, 0x0, 84, 84, MSGSIG_V, CIFMessageBox::OnButtonOk)                                 // 0x63BFD0
    MSGMAP_ENTRY(0x1, 0x0, 81, 81, MSGSIG_V, CIFMessageBox::OnNumberUp)                                 // 0x63DA40
    MSGMAP_ENTRY(0x1, 0x0, 82, 82, MSGSIG_V, CIFMessageBox::OnNumberDown)                               // 0x63DB90
    MSGMAP_ENTRY(0x1, 0x0, 300, 300, MSGSIG_V, CIFMessageBox::OnExtraTextClicked)                       // 0x63BFA0
    MSGMAP_ENTRY(0x1, 0x0, 301, 301, MSGSIG_V, CIFMessageBox::OnControl301Clicked)                      // 0x63BFB0
    MSGMAP_ENTRY(0x1, 0x0, 96, 96, MSGSIG_V, CIFMessageBox::AcceptSelectionMessage)                     // 0x63C010
    MSGMAP_ENTRY(0x1, 0x0, 95, 95, MSGSIG_V, CIFMessageBox::CancelSelectionMessage)                     // 0x63C060
    MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFMessageBox::AcceptSimpleSelectionMessage)             // 0x63C090
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFMessageBox::CancelSimpleSelectionMessage)             // 0x63C0C0
    MSGMAP_ENTRY(0x1, 0x0, 111, 111, MSGSIG_V, CIFMessageBox::ConfirmNumericAction)                     // 0x643310
    MSGMAP_ENTRY(0x1, 0x0, 110, 110, MSGSIG_V, CIFMessageBox::OnButtonCancel)                           // 0x63C0F0
    MSGMAP_ENTRY(0x1, 0x0, 121, 121, MSGSIG_V, CIFMessageBox::ConfirmAction)                            // 0x6434A0
    MSGMAP_ENTRY(0x1, 0x0, 120, 120, MSGSIG_V, CIFMessageBox::OnButtonCancel2)                          // 0x63C120
    MSGMAP_ENTRY(0x1, 0x0, 507, 507, MSGSIG_V, CIFMessageBox::OnSelectFirstMentorOption)                // 0x63C150
    MSGMAP_ENTRY(0x1, 0x0, 508, 508, MSGSIG_V, CIFMessageBox::OnSelectSecondMentorOption)               // 0x63C170
    MSGMAP_ENTRY(0x1, 0x0, 502, 502, MSGSIG_V, CIFMessageBox::OnButtonYesText)                          // 0x63DDF0
    MSGMAP_ENTRY(0x1, 0x0, 501, 501, MSGSIG_V, CIFMessageBox::OnButtonYes)                              // 0x63C190
END_MSGMAP()


// --- the game interface (CGInterface, g_pCGInterface 0x110F80C) ---
// The interface's windows 300 / 304 / 301 (its resource map, FindValueByKey(id, true)).



// --- more of the game interface ---
// The interface's window 28 (the world map, a CNIFWorldMap) and window 176.
// A notice line with the text (nothing for an empty text).

// --- more unported controls ---

namespace
{
    const char* const s_szMessageBoxLayout = "resinfo\\ifmessagebox.txt";
    const char* const s_szFramePath        = "interface\\messagebox\\msgbox2_window_";
    const char* const s_szRebirthImage     = "interface\\messagebox\\msgbox_rebirth.ddj";
    const char* const s_szRebirthButton    = "interface\\messagebox\\msgbox_rebirth_button.ddj";
    const char* const s_szBlackBox         = "interface\\messagebox\\msgbox_blackbox.ddj";
    const char* const s_szBlackBox04       = "interface\\messagebox\\msgbox_blackbox_04.ddj";
    const char* const s_szSkillNameImage   = "interface\\messagebox\\msgbox_skillname.ddj";
    const char* const s_szMallPicture      = "interface\\mall\\mall_pic.ddj";
    const char* const s_szReturnButton     = "interface\\ifcommon\\com_return_button.ddj";
    const char* const s_szMoneyIcon        = "interface\\icon\\moneyicon.ddj";
    const char* const s_szGoldIcon         = "interface\\minipopup\\mini_gold_icon.ddj";
    const char* const s_szNoImage          = "";   // 0xE16204 (an empty name: no texture)

    // The layout sections of SwitchBoxType, by LAYOUT_* (index 0 unused). (The original removes the
    // make-item-cancel layout as "MsgBoxMakeItem".)
    const char* const s_aszLayoutSection[] =
    {
        NULL, "MsgBoxINIF", "MsgBoxStore", "MsgBoxStoreMoney", "MsgBoxInsertMsg", "MsgBoxDivideCount",
        "MsgBoxStoreConfirm", "MsgBoxInsertCouponNumber", "MentorMatchRegister", "MsgBoxSimple",
        "MsgBoxTaxModify", "MsgBoxTaxLevy", "MsgBoxMakeItem", "MsgBoxMakeItemCancel",
    };

    const wchar_t s_emptyWide[] = L"";     // word_E17460
    const wchar_t s_szOne[]     = L"1";    // unk_D87BDC
    const wchar_t s_szZero[]    = L"0";    // unk_E1804C

    // The dark-yellow text colour of the input prompts and the orange one of the lump-buy total.
    const DWORD PROMPT_TEXT_COLOR = 0xFFEFDAA4;
    const DWORD TOTAL_TEXT_COLOR  = 0xFFFFCC26;

    // The CIFPML text and the text box of a text dialog lie 30 / 65 pixels inside the box; the box is
    // 60 / 122 pixels larger than its text; the buttons sit 37 pixels above its bottom edge.
    const int TEXT_DIALOG_MARGIN_X = 60;
    const int TEXT_DIALOG_MARGIN_Y = 122;
    const int TEXT_DIALOG_BUTTON_Y = 37;

    // Child ids of the insert-msg layout: the two frames behind the input edit, the edit itself.
    const int CONTROL_INPUT_FRAME_OUTER = 11;
    const int CONTROL_INPUT_FRAME_INNER = 12;
    const int CONTROL_INPUT_EDIT        = 15;
    // Store-layout children 81 / 82 (store-confirm, beside the quantity edit; hidden by the deposit /
    // withdraw / re-buy types) and 10 (hidden by the lump-buy types).
    const int CONTROL_STORE_CTL81       = 81;
    const int CONTROL_STORE_CTL82       = 82;
    const int CONTROL_STORE_CTL10       = 10;
    // The text line of a fortress aide box.
    const int CONTROL_FORTRESS_TEXT     = 9;
    // The world map window of the interface.
    const int WORLDMAP_DESTINATION_MODE = 1;

    const int TIMER_AUTOCLOSE_SHORT  = 10000;   // "simple_msgbox_type" 4
    const int TIMER_AUTOCLOSE_MEDIUM = 15000;   // "simple_msgbox_type" 8, party-match request
    const int TIMER_AUTOCLOSE_LONG   = 30000;

    // The text of a text-table key.
    const wchar_t* UIText(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // Move a child by (dx, dy) from its own position.
    void MoveBy(CIFWnd* pWnd, int dx, int dy)
    {
        POINT pt;
        pWnd->GetPosition(&pt);
        pWnd->MoveTo(pt.x + dx, pt.y + dy);
    }

    // The frame texture of a control (CTextBoard::SetPrimaryTextureName with no options).
    void SetImage(CIFWnd* pWnd, const char* pszPath)
    {
        pWnd->SetPrimaryTextureName(LString(pszPath), 0, 0);
    }

    // Read the number typed into an edit: 0 for no text, else the edit's value, limited to its
    // maximum when the edit clamps to it (inlined three times in UpdateChildrenAndOrder).
    __int64 ReadEditNumber(CIFEdit* pEdit)
    {
        LWString strText(pEdit->GetText());
        if ( strText.empty() )
            return 0;
        __int64 nValue = pEdit->GetNumericValue();
        if ( pEdit->GetClampToMax() && nValue > pEdit->GetMaxNumber() )
            nValue = pEdit->GetMaxNumber();
        return nValue;
    }

    // Move a control to (x, y) and give it the size cx x cy.
    void Place(CIFWnd* pWnd, int x, int y, int cx, int cy)
    {
        pWnd->MoveTo(x, y);
        pWnd->SetExtentAlias(cx, cy);
    }

    // The buttons of a text dialog for byListButtons, centred on x + cx / 2 at height y (inlined in
    // LayoutListMessageBox and ConfigureTextDialog): "yes" / "no" side by side, or one button.
    void PlaceTextDialogButtons(CIFButton* pOk, CIFButton* pCancel, BYTE byListButtons, int x, int cx, int y)
    {
        switch ( byListButtons )
        {
        case CIFMessageBox::LISTBUTTONS_CONFIRM:
            pOk->MoveTo(cx / 2 + x - 38, y);
            pOk->SetVisible(1);
            pOk->SetText(UIText(L"UIIT_CTL_CONFIRM"));
            pCancel->SetVisible(0);
            break;
        case CIFMessageBox::LISTBUTTONS_YES_NO:
            pOk->MoveTo(cx / 2 + x - 81, y);
            pCancel->MoveTo(cx / 2 + x + 5, y);
            pOk->SetText(UIText(L"UIIT_CTL_YES"));
            pOk->SetVisible(1);
            pCancel->SetText(UIText(L"UIIT_CTL_NO"));
            pCancel->SetVisible(1);
            break;
        case CIFMessageBox::LISTBUTTONS_CANCEL:
            pCancel->MoveTo(cx / 2 + x - 38, y);
            pCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
            pCancel->SetVisible(1);
            pOk->SetVisible(0);
            break;
        default:
            break;
        }
    }
}

// 0x6442B0
CIFMessageBox::CIFMessageBox()   // : CIFFrame() (0x8151E0), then the members in order
{
    // m_link (0x63C660, auto-links), m_params (0x641C20), m_wstrName, m_astrLabels, m_request
    // (0x565EC0), m_wstrInputText and m_awstrRowTexts are the compiler-emitted member construction.
    m_pNotifyTarget = NULL;
    m_pExtraText = NULL;
    m_pMaximumCaption = NULL;
    m_pMaximumUnit = NULL;
    m_pConfirmPoint = NULL;
    m_nMaximumQuantity = 0;
    m_dwUserParam1 = 0;
    m_dwUserParam2 = 0;
    ResetDialogState();
    m_fDiscountRate = 0.0f;
    m_dwRequestParam1 = 0;
    m_dwRequestParam2 = 0;
    m_pMakeItemCtlAA4 = NULL;
    m_dwAA8 = 0;
}

// 0x640D60 (scalar deleting 0x641380, CTextBoard thunk 0x640EF0)
CIFMessageBox::~CIFMessageBox()
{
    m_pNotifyTarget = NULL;
    // The members (m_link unlinks: 0x63C320) and ~CIFFrame (0x815210) - implicit.
}

// 0x644960
CIFMessageBox* CIFMessageBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMessageBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMessageBox();
}

// 0x63B3B0
void CIFMessageBox::DestroyObject(CIFMessageBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMessageBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x640EE0)
void* CIFMessageBox::GetClassMetadataAddress()
{
    return &g_CIFMessageBoxRuntimeClass;
}

// slot 1 (0x640F00): the dword at record+0x0C (0xEE95AC).
INT_PTR CIFMessageBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMessageBoxRuntimeClass.pParent;
}

// slot 3 (0x63B410)
void* CIFMessageBox::GetSharedDispatchMetadata()
{
    return &g_CIFMessageBoxMessageMap;
}

// slot 5 (0x63BF40)
void CIFMessageBox::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_CLOSE )
        return;
    KillTimer(TIMER_CLOSE);
    if ( m_nMsgType == MSGBOX_PARTYMATCH_JOIN )
        g_pCGInterface->ExecuteActionAndClose(this, 1, &m_wstrName);
    else
        CGWnd::ScheduleWindowDelete(this);
}

// slot 10 (0x63E380)
char CIFMessageBox::OnCreate(int nParam)
{
    RequestTailReorder();
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szMessageBoxLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetPrimaryTextureName(LString(s_szFramePath), 0, 0);   // CIFTileWnd: LoadFrameTextures

    RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWnd;
    GetRect(&rcWnd);   // {x, y, cx, cy}

    RECT rc;           // child rects {x, y, cx, cy}, relative to this window
    rc.left = 10;  rc.top = 11;  rc.right = rcWnd.right - 21;  rc.bottom = 12;
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    rc.top = 0;  rc.bottom = 34;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));

    m_pTitle->SetClientMargins(&rcNoMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);

    m_bShowMaximum = 0;
    LayoutChildren();
    return 1;
}

// slot 12 (0x63D340)
void CIFMessageBox::UpdateChildrenAndOrder()
{
    switch ( m_byLayout )
    {
    case LAYOUT_TAX_LEVY:
        m_nSelectionValue = ReadEditNumber(m_pInputEdit);
        break;

    case LAYOUT_STORE:
    case LAYOUT_STORE_MONEY:
    case LAYOUT_STORE_CONFIRM:
        m_nQuantity = ReadEditNumber(m_pQuantityEdit);
        if ( m_pSecondEdit )
            m_nSecondValue = ReadEditNumber(m_pSecondEdit);
        if ( m_pMaximumEdit && m_pMaximumEdit->GetClampToMax()
             && m_nMaximumQuantity > m_pMaximumEdit->GetMaxNumber() )
        {
            // The whole 64-bit limit (the original cuts it to its low 32 bits, cdq of the low dword).
            m_nMaximumQuantity = m_pMaximumEdit->GetMaxNumber();
        }

        switch ( m_nTotalMode )   // inlined getter 0x63BD20
        {
        case 1:
        case 2:
            m_pTotalLabel->SetNumberText((__int64)CalculateTotalPrice(), false);
            break;
        case 5:
            m_pTotalLabel->SetNumberText(m_nQuantity >= 1 ? m_nQuantity : 1, false);
            break;
        case 7:
        {
            wchar_t szBuffer[256];
            swprintf_s(szBuffer, 256, s_emptyWide);
            m_pTotalLabel->SetText(szBuffer);
            break;
        }
        case 10:
            m_pTotalLabel->SetNumberText(m_nSecondValue, false);
            break;
        case 15:
        case 21:
            m_pTotalLabel->SetNumberText(m_nMaximumQuantity, false);
            break;
        default:
            break;
        }
        break;

    default:
        break;
    }
}

// slot 21 (0x63B5E0)
int CIFMessageBox::SetExtentAlias(int cx, int cy)
{
    int nResult = CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutChildren();
    return nResult;
}

// slot 23 (0x63B630)
int CIFMessageBox::SetVisible(unsigned char bVisible)
{
    bool bInterfaceShown = g_pCGInterface->IsVisible() != 0;
    if ( bVisible )
    {
        m_nQuantity = 1;
        if ( bInterfaceShown )
            g_pSoundBody->PlayUiSound(L"snd_window_open");
        RequestTailReorder();
    }
    else if ( bInterfaceShown )
    {
        g_pSoundBody->PlayUiSound(L"snd_window_close");
    }
    return CIFWnd::SetVisible(bVisible);
}

// slot 45 (0x63B600)
char CIFMessageBox::SetText(const wchar_t* pszText)
{
    return m_pTitle->SetText(pszText);
}

// 0x63B4D0
void CIFMessageBox::ResetDialogState()
{
    m_pButtonOk = NULL;
    m_pButtonCancel = NULL;
    m_pButtonThird = NULL;
    if ( m_pExtraText )
        CGWnd::DestroyWnd(m_pExtraText);
    m_byLayout = LAYOUT_NONE;
    m_dwItemRefId = 0;
    m_nSelectionValue = 0;
    m_pSecondEdit = NULL;
    m_pMaximumEdit = NULL;
    m_pQuantityEdit = NULL;
    m_pQuantityFrame = NULL;
    m_pStoreCtl890 = NULL;
    m_pStoreCtl894 = NULL;
    m_nSecondValue = 0;
    m_nTotalMode = 0;
    m_by8D8 = 0;
    m_pInputPrompt = NULL;
    m_dwPayloadWndId = 0;
    m_pTextBox = NULL;
    m_pExtraText = NULL;
    m_nInputMode = 3;
    m_nQuantity = 1;   // low dword 1, high dword 0
    m_dw8D0 = 0xFFFF;
    m_adw998[0] = 0;
    m_adw998[1] = 0;
    m_adw998[2] = 0;
    m_adw998[3] = 0;
}

// 0x63B420
void CIFMessageBox::LayoutChildren()
{
    RECT rc;
    GetRect(&rc);   // {x, y, cx, cy}
    int nCaptionWidth = rc.right - 21;
    m_pTitle->MoveTo(rc.left + 10, rc.top + 11);
    m_pTitle->SetExtentAlias(nCaptionWidth, 12);
    m_pDragArea->MoveTo(rc.left + 10, rc.top);
    m_pDragArea->SetExtentAlias(nCaptionWidth, 34);
    m_resource.FindValueByKey(0, true)->SetExtentAlias(rc.right - 32, rc.bottom - 56);
}

// 0x63BA10
void CIFMessageBox::LayoutButtons()
{
    RECT rcBox;
    GetRect(&rcBox);   // {x, y, cx, cy}

    // The first three labels span the box width at their own height.
    for ( int nLabel = 0; nLabel < 3; ++nLabel )
    {
        CIFStatic* pLabel = m_apLabel[nLabel];
        if ( !pLabel->IsVisible() )
            continue;
        RECT rcLabel;
        pLabel->GetRect(&rcLabel);
        pLabel->MoveTo(rcBox.left, rcLabel.top);
        pLabel->SetExtentAlias(rcBox.right, rcLabel.bottom);
    }

    // The visible buttons in a row (first, third, second), centred, 10 pixels apart.
    int nVisible = (m_pButtonThird->IsVisible() != 0) + (m_pButtonCancel->IsVisible() != 0)
                 + (m_pButtonOk->IsVisible() != 0);
    if ( !nVisible )
        return;

    RECT rcButton;
    m_pButtonOk->GetRect(&rcButton);
    int nStep = rcButton.right + 10;
    int x = rcBox.left + (rcBox.right - nVisible * nStep + 10) / 2;
    int y = rcButton.top;
    if ( m_pButtonOk->IsVisible() )
        m_pButtonOk->MoveToAlias(x, y);
    if ( m_pButtonThird->IsVisible() )
    {
        x += nStep;
        m_pButtonThird->MoveToAlias(x, y);
    }
    if ( m_pButtonCancel->IsVisible() )
        m_pButtonCancel->MoveToAlias(x + nStep, y);
}

// 0x63E650
void CIFMessageBox::ShowConfirmPoint(char bShow)
{
    if ( bShow )
    {
        m_resource.CreateControlsFromLayout(LString("ConfirmPoint"), this);
        m_pConfirmPoint = m_resource.FindValueByKey(400, true);
    }
    else
    {
        m_resource.DestroyControlsFromLayout(LString("ConfirmPoint"));
        m_pConfirmPoint = NULL;
    }
}

// 0x644410
void CIFMessageBox::SetParam(const char* pszName, DWORD_PTR dwValue)
{
    m_params[LString(pszName)] = dwValue;   // operator[] 0x6441B0
}

// 0x641DB0
DWORD_PTR CIFMessageBox::GetParam(const char* pszName)
{
    LHashMap<LString, DWORD_PTR>::Type::iterator it = m_params.find(LString(pszName));
    if ( it == m_params.end() )
        return (DWORD)-1;
    return it->second;
}

// 0x644650
void CIFMessageBox::StartAutoCloseTimer()
{
    if ( m_params[LString("simple_msgbox_type")] == 4 )
    {
        AddTimer(TIMER_CLOSE, TIMER_AUTOCLOSE_SHORT);
        return;
    }
    bool bMedium = m_params[LString("simple_msgbox_type")] == 8;
    AddTimer(TIMER_CLOSE, bMedium ? TIMER_AUTOCLOSE_MEDIUM : TIMER_AUTOCLOSE_LONG);
}

// 0x63B5B0
void CIFMessageBox::SetNotifyTarget(CGWnd* pTarget)
{
    m_pNotifyTarget = pTarget;
    if ( pTarget )
        AddToTopLevelList();
}

// 0x63B980
void CIFMessageBox::SetUserParams(DWORD dwParam1, DWORD dwParam2)
{
    m_dwUserParam1 = dwParam1;
    m_dwUserParam2 = dwParam2;
}

// 0x63C240
void CIFMessageBox::SetRowPrice(int nIndex, __int64 nPrice)
{
    m_anRowPrice[nIndex] = nPrice;
}

// 0x63E6E0
void CIFMessageBox::SetMaximumQuantity(int nMaximum)
{
    m_nMaximumQuantity = nMaximum;
    ShowConfirmPoint(0);
}

// 0x63BC00
void CIFMessageBox::SetNumber(int nNumber)
{
    m_nNumber = nNumber;
    m_apLabel[2]->SetTextFormatted(L"%d", nNumber);
}

// 0x63BC80
void CIFMessageBox::SetInputMode(int nMode)
{
    m_nInputMode = nMode;
    if ( nMode == 2 )
    {
        m_pQuantityEdit->SetVisible(1);
        m_pQuantityFrame->SetVisible(1);
    }
    else if ( nMode == 3 && m_pQuantityEdit && m_pQuantityFrame )
    {
        m_pQuantityEdit->SetVisible(0);
        m_pQuantityFrame->SetVisible(0);
        if ( m_pStoreCtl890 && m_pStoreCtl894 )
        {
            m_pStoreCtl890->SetVisible(0);
            m_pStoreCtl894->SetVisible(0);
        }
    }
}

// 0x63BEA0
void CIFMessageBox::SetTextBoxLayout(int nLayoutValue1, int nLayoutValue2)
{
    m_pTextBox->SetLayoutValue1(nLayoutValue1);
    m_pTextBox->SetLayoutValue2(nLayoutValue2);
}

// 0x63BD60
unsigned __int64 CIFMessageBox::CalculateTotalPrice() const
{
    unsigned __int64 nTotal = (unsigned __int64)((double)m_nQuantity * (double)m_nUnitPrice);
    return nTotal - (unsigned __int64)(m_fDiscountRate * (double)nTotal);
}

// 0x63C1C0
int CIFMessageBox::GetSelectedRadio()
{
    if ( static_cast<CIFCheckBox*>(m_pMentorRadio1)->IsChecked() )
        return 1;
    return static_cast<CIFCheckBox*>(m_pMentorRadio2)->IsChecked() ? 2 : 0;
}

// 0x63C8A0
void CIFMessageBox::SetInputText(const LWString& strText)
{
    m_pInputEdit->SetText(strText.c_str());
}

// --- button handlers ---------------------------------------------------------------------------------

// 0x63BFD0
void CIFMessageBox::OnButtonOk()
{
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_OK, (INT_PTR)this, 0);
    SetVisible(0);
}

// 0x63BC50
void CIFMessageBox::CancelNumericMessage()
{
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_OK, (INT_PTR)this, 0);
    SetVisible(0);
}

// 0x63BE30
void CIFMessageBox::CancelStringMessage()
{
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 0);
    SetVisible(0);
}

// 0x63BE60
void CIFMessageBox::CancelSecondNumericMessage()
{
    SetVisible(0);
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_SECOND, (INT_PTR)this, 0);
}

// 0x63BEE0
void CIFMessageBox::CancelPayloadMessage()
{
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_YES, (int)m_dwPayloadWndId, 0);
    SetVisible(0);
}

// 0x63C190
void CIFMessageBox::OnButtonYes()
{
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_YES, (INT_PTR)this, 0);
    SetVisible(0);
}

// 0x63DDF0
void CIFMessageBox::OnButtonYesText()
{
    m_wstrInputText.assign(m_resource.FindValueByKey(513, true)->GetText());
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_YES, (INT_PTR)this, 1);
}

// 0x6444C0
void CIFMessageBox::AcceptStringMessage()
{
    SetParam("string", (DWORD_PTR)m_pInputEdit->GetText());
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 1);
    SetVisible(0);
}

// 0x63C010
void CIFMessageBox::AcceptSelectionMessage()
{
    m_request.nValue10 = m_nSelectionValue;
    if ( m_nSelectionValue )
        g_pCGInterface->GetWnd300()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 1);
    SetVisible(0);
}

// 0x63C060
void CIFMessageBox::CancelSelectionMessage()
{
    g_pCGInterface->GetWnd300()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 0);
    SetVisible(0);
}

// 0x63C090
void CIFMessageBox::AcceptSimpleSelectionMessage()
{
    g_pCGInterface->GetWnd300()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 1);
    SetVisible(0);
}

// 0x63C0C0
void CIFMessageBox::CancelSimpleSelectionMessage()
{
    g_pCGInterface->GetWnd300()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 0);
    SetVisible(0);
}

// 0x63C0F0
void CIFMessageBox::OnButtonCancel()
{
    g_pCGInterface->GetWnd304()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 0);
    SetVisible(0);
}

// 0x63C120
void CIFMessageBox::OnButtonCancel2()
{
    g_pCGInterface->GetWnd304()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 0);
    SetVisible(0);
}

// 0x63C150
void CIFMessageBox::OnSelectFirstMentorOption()
{
    static_cast<CIFCheckBox*>(m_pMentorRadio1)->SetChecked(1);
    static_cast<CIFCheckBox*>(m_pMentorRadio2)->SetChecked(0);
}

// 0x63C170
void CIFMessageBox::OnSelectSecondMentorOption()
{
    static_cast<CIFCheckBox*>(m_pMentorRadio1)->SetChecked(0);
    static_cast<CIFCheckBox*>(m_pMentorRadio2)->SetChecked(1);
}

// 0x6434A0
void CIFMessageBox::ConfirmAction()
{
    m_request.dwSenderId = g_pLocalPlayer->QuerySiegeFortress();
    DWORD dwType = (DWORD)GetParam("type");
    if ( dwType == 400 )
        m_request.byType = 15;
    else if ( dwType == 401 )
        m_request.byType = 19;
    m_request.dwFieldA4 = m_dwItemRefId;
    g_pCGInterface->GetWnd304()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 1);
    SetVisible(0);
}

// 0x643310
void CIFMessageBox::ConfirmNumericAction()
{
    long nCount = _wtol(m_pInputEdit->m_textString.c_str());
    if ( !(WORD)nCount )
        return;
    m_request.dwSenderId = g_pLocalPlayer->QuerySiegeFortress();
    m_request.wFieldA8 = (WORD)nCount;
    DWORD dwType = (DWORD)GetParam("type");
    if ( dwType == 100 )
        m_request.byType = 14;
    else if ( dwType == 101 )
        m_request.byType = 18;
    m_request.dwFieldA4 = m_dwItemRefId;
    g_pCGInterface->GetWnd304()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, 1);
    SetVisible(0);
}

// 0x63B8B0
void CIFMessageBox::CancelMessageBox()
{
    m_nAnswer = 0;
    switch ( m_nMsgType )
    {
    case MSGBOX_HIDE_THIRD_BUTTON:
        GetParent()->SendCommandMessage(CMD_MSGBOX_YES, (INT_PTR)this, 0);
        break;
    case MSGBOX_SET_REBIRTH_POINT:
        g_pCGInterface->ExecuteActionAndClose(this, 0, &m_wstrName);
        break;
    case MSGBOX_PARTYMATCH_JOIN:
        g_pCGInterface->ExecuteActionAndClose(this, 1, &m_wstrName);
        break;
    case MSGBOX_FORT_AIDE_REPAIR:
    case MSGBOX_FORT_STRUCTURE:
    case MSGBOX_FORT_STRUCTURE2:
        if ( g_pCGInterface->GetWnd301() )
            g_pCGInterface->GetWnd301()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, m_nAnswer);
        break;
    default:
        BSDebugOutput("\xc5\xb8\xc0\xce\xc0\xc7 \xb1\xb8\xc1\xb6\xb8\xa6 \xb1\xe2\xb4\xd9\xb8\xb3\xb4\xcf\xb4\xd9.");   // "waiting for the other's rescue" (Korean, CP949)
        g_pCGInterface->ExecuteActionAndClose(this, 0, &m_wstrName);
        break;
    }
}

// 0x63D7F0
void CIFMessageBox::AcceptNumericMessage()
{
    int nAnswer = 1;
    if ( m_nInputMode == 2 )
    {
        // An empty quantity counts as cancelled.
        const LWString strText(m_pQuantityEdit->GetText());
        m_nQuantity = m_pQuantityEdit->GetNumericValue();
        if ( strText.empty() )
            nAnswer = 0;
    }
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_OK, (INT_PTR)this, nAnswer);
    SetVisible(0);
}

// 0x63DCC0
void CIFMessageBox::OnButtonOkWithNumber()
{
    int nAnswer = 1;
    if ( m_nInputMode == 2 )
    {
        // An empty quantity counts as cancelled.
        const LWString strText(m_pQuantityEdit->GetText());
        m_nQuantity = m_pQuantityEdit->GetNumericValue();
        if ( strText.empty() )
            nAnswer = 0;
    }
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_OK, (INT_PTR)this, nAnswer);
    SetVisible(0);
}

// 0x63D920
void CIFMessageBox::AcceptSecondNumericMessage()
{
    // An empty or zero quantity counts as cancelled.
    const LWString strText(m_pDivideCtl900->GetText());
    m_nQuantity = m_pDivideCtl900->GetNumericValue();
    const int nAnswer = (!strText.empty() && m_nQuantity != 0) ? 1 : 0;
    SetVisible(0);
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_SECOND, (INT_PTR)this, nAnswer);
}

// 0x63DA40
void CIFMessageBox::OnNumberUp()
{
    LWString strText(m_pQuantityEdit->GetText());
    m_nQuantity = (__int64)_wtol(strText.c_str()) + 1;
    if ( m_nQuantity > m_pQuantityEdit->GetMaxNumber() )
        m_nQuantity = m_pQuantityEdit->GetMaxNumber();
    m_pQuantityEdit->SetTextFormatted(L"%u", (unsigned int)m_nQuantity);   // the low dword ("%u")
}

// 0x63DB90
void CIFMessageBox::OnNumberDown()
{
    LWString strText(m_pQuantityEdit->GetText());
    m_nQuantity = (__int64)_wtol(strText.c_str());
    if ( m_nQuantity > 0 )
        m_nQuantity = m_nQuantity - 1;
    m_pQuantityEdit->SetTextFormatted(L"%u", (unsigned int)m_nQuantity);   // the low dword ("%u")
}

// 0x641EB0
void CIFMessageBox::HandleAlternateAction()
{
    m_nAnswer = 2;
    if ( g_pCGInterface )
        g_pCGInterface->ExecuteActionAndClose(this, 1, &m_wstrName);
    switch ( m_nMsgType )
    {
    case MSGBOX_NETOFF:
        g_pMainFrame->SetNextProcess(&g_CPSQuitRuntimeClass);
        break;
    case MSGBOX_NO_ACCOUNT:
    {
        PFN_ACTION pfnAction = (PFN_ACTION)GetParam("default");
        pfnAction();
        break;
    }
    case MSGBOX_HIDE_BUTTONS:
        GetParent()->SendCommandMessage(CMD_MSGBOX_YES, (INT_PTR)this, 0);
        break;
    default:
        break;
    }
}

// 0x63B6E0
void CIFMessageBox::AcceptMessageBox()
{
    m_nAnswer = 1;
    switch ( m_nMsgType )
    {
    case MSGBOX_HIDE_THIRD_BUTTON:
        GetParent()->SendCommandMessage(CMD_MSGBOX_YES, (INT_PTR)this, 1);
        break;
    case MSGBOX_SET_REBIRTH_POINT:
    case MSGBOX_PARTYMATCH_JOIN:
        g_pCGInterface->ExecuteActionAndClose(this, 1, &m_wstrName);
        break;
    case MSGBOX_REPAIR_ALL:
        g_pCGInterface->SendPetItemAction(2, -1, -1);
        g_pCGInterface->ExecuteActionAndClose(this, 1, &m_wstrName);
        break;
    case MSGBOX_FORT_AIDE_REPAIR:
    case MSGBOX_FORT_STRUCTURE:
    case MSGBOX_FORT_STRUCTURE2:
        if ( g_pCGInterface->GetWnd301() )
            g_pCGInterface->GetWnd301()->SendCommandMessage(CMD_MSGBOX_ANSWER, (INT_PTR)this, m_nAnswer);
        break;
    case MSGBOX_NO_ACCOUNT:
    case MSGBOX_SKILL_RESURRECTION:
        g_pCGInterface->StopTimer22();
        g_pCGInterface->ExecuteActionAndClose(this, 1, &m_wstrName);
        break;
    default:
        g_pCGInterface->ExecuteActionAndClose(this, 1, &m_wstrName);
        if ( m_nMsgType != MSGBOX_REBIRTH )
            break;
        BSDebugOutput("\xc1\xf6\xc1\xa4\xc6\xf7\xc0\xce\xc6\xae\xbf\xa1\xbc\xad \xba\xce\xc8\xb0\xc7\xd5\xb4\xcf\xb4\xd9.");   // "revive at the appointed point" (Korean, CP949)
        // A flag-war player gets the countdown to the zone (one window at a time).
        if ( g_pLocalPlayer->m_byEventTeam != 0xFF && !CIFTimeDrivenWnd::s_pInstance )
        {
            RECT rcNone = { 0, 0, 0, 0 };
            CIFTimeDrivenWnd* pCountdown = static_cast<CIFTimeDrivenWnd*>(CGWnd::CreateWnd(g_pCGInterface,
                                                 &g_CIFTimeDrivenWndRuntimeClass, &rcNone, 30008, 0));
            pCountdown->SetCountdown(10000, 17, g_TextStringManager.GetText(L"UIIT_MSG_FLAGWAR_GO_TO_ZONE"));
            pCountdown->EnsureCountdownTimer();
            g_pCGInterface->CenterWndOnScreen(pCountdown, 0);
        }
        g_pCGInterface->RefreshPlayerActionState(0);
        break;
    }
}

// 0x63B9A0
void CIFMessageBox::OnButtonToggleInterface()
{
    m_nAnswer = 3;
    if ( !g_pCGInterface )
        return;
    SetVisible(0);
    g_pCGInterface->GetWorldMapWnd()->SetVisible(1);
    static_cast<CNIFWorldMap*>(g_pCGInterface->GetWorldMapWnd())->SetDestinationMode(WORLDMAP_DESTINATION_MODE,
                                                                                    m_nMsgType);
    g_pCGInterface->GetWorldMapWnd()->RequestTailReorder();
}

// 0x644510
void CIFMessageBox::AcceptPayloadMessage()
{
    bool bQuestInstance = m_params[LString("simple_msgbox_type")] == 4;
    if ( bQuestInstance && !(g_pLocalPlayer->m_wActiveStates & 1) )
    {
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(L"UIIT_MSG_QUEST_INS_DEATH"));
        return;
    }
    CGWnd* pTarget = m_pNotifyTarget ? m_pNotifyTarget : GetParent();
    pTarget->SendCommandMessage(CMD_MSGBOX_YES, (int)m_dwPayloadWndId, 1);
    SetVisible(0);
}

// 0x6449D0
int CIFMessageBox::HandleMessageBoxKey(UINT nKey, UINT /*nRepeat*/, UINT /*nFlags*/)
{
    // Only Enter and Escape belong to a layout.
    if ( nKey != VK_RETURN && nKey != VK_ESCAPE )
        return 0;
    bool bEnter = nKey == VK_RETURN;

    switch ( m_byLayout )
    {
    case LAYOUT_INFORMATION:
        // Enter answers "no" in a rebirth box; Escape answers "no" while the second button is shown.
        // Otherwise the first visible of the first / third button is pressed.
        if ( bEnter ? m_nMsgType == MSGBOX_REBIRTH : m_pButtonCancel->IsVisible() != 0 )
        {
            CancelMessageBox();
            return 1;
        }
        if ( m_pButtonOk->IsVisible() )
            AcceptMessageBox();
        else if ( m_pButtonThird->IsVisible() )
            HandleAlternateAction();
        return 1;

    case LAYOUT_STORE:
    case LAYOUT_STORE_MONEY:
    case LAYOUT_STORE_CONFIRM:
        if ( bEnter )
        {
            if ( m_nTotalMode != STOREMSG_AMOUNT_MONEY2 && m_pButtonOk->IsVisible() )
                AcceptNumericMessage();
        }
        else if ( m_pButtonCancel->IsVisible() )
        {
            CancelNumericMessage();
        }
        return 1;

    case LAYOUT_INSERT_MSG:
        if ( bEnter )
        {
            if ( m_pButtonOk->IsVisible() )
                AcceptStringMessage();
        }
        else if ( m_pButtonCancel->IsVisible() )
        {
            CancelStringMessage();
        }
        return 1;

    case LAYOUT_DIVIDE_COUNT:
        if ( bEnter )
        {
            if ( m_pButtonOk->IsVisible() )
                AcceptSecondNumericMessage();
        }
        else if ( m_pButtonCancel->IsVisible() )
        {
            CancelSecondNumericMessage();
        }
        return 1;

    case LAYOUT_SIMPLE:
        // Escape cancels while the second button is shown, else it accepts like Enter.
        if ( bEnter )
        {
            if ( !m_pButtonOk->IsVisible() )
                return 1;
        }
        else if ( m_pButtonCancel->IsVisible() )
        {
            CancelPayloadMessage();
            return 1;
        }
        AcceptPayloadMessage();
        return 1;

    case LAYOUT_TAX_MODIFY:
        // Both keys test the first button.
        if ( m_pButtonOk->IsVisible() )
        {
            if ( bEnter )
                AcceptSimpleSelectionMessage();
            else
                CancelSimpleSelectionMessage();
        }
        return 1;

    case LAYOUT_TAX_LEVY:
        if ( bEnter )
        {
            if ( m_pButtonOk->IsVisible() )
                AcceptSelectionMessage();
        }
        else if ( m_pButtonCancel->IsVisible() )
        {
            CancelSelectionMessage();
        }
        return 1;

    default:
        return 0;
    }
}

// 0x648810
int CIFMessageBox::SimulateAcceptKey()
{
    return HandleMessageBoxKey(VK_RETURN, 1, 0);
}

// 0x648820 (the argument by value: its destructor runs on return)
void CIFMessageBox::SetContext(SUIEventInfo info)
{
    m_request = info;   // operator= 0x644790
}

// --- layouts ----------------------------------------------------------------------------------------

// 0x643C20
void CIFMessageBox::SwitchBoxType(BYTE byLayout)
{
    if ( m_byLayout >= LAYOUT_INFORMATION && m_byLayout <= LAYOUT_MAKE_ITEM_CANCEL )
        m_resource.DestroyControlsFromLayout(LString(s_aszLayoutSection[m_byLayout]));

    ResetDialogState();
    m_byLayout = byLayout;
    switch ( byLayout )
    {
    case LAYOUT_INFORMATION:      CreateInformationLayout();         break;
    case LAYOUT_STORE:            CreateStoreLayout();               break;
    case LAYOUT_STORE_MONEY:      CreateStoreMoneyLayout();          break;
    case LAYOUT_INSERT_MSG:       CreateTextInputLayout();           break;
    case LAYOUT_DIVIDE_COUNT:     CreateDivideCountLayout();         break;
    case LAYOUT_STORE_CONFIRM:    CreateStoreConfirmLayout();        break;
    case LAYOUT_COUPON:           CreateCouponNumberLayout();        break;
    case LAYOUT_MENTOR:           CreateMentorMatchRegisterLayout(); break;
    case LAYOUT_SIMPLE:           CreateSimpleLayout();              break;
    case LAYOUT_TAX_MODIFY:       CreateTaxModifyLayout();           break;
    case LAYOUT_TAX_LEVY:         CreateTaxLevyLayout();             break;
    case LAYOUT_MAKE_ITEM:        CreateMakeItemLayout();            break;
    case LAYOUT_MAKE_ITEM_CANCEL: InitializeItemCancelDialog();      break;
    default:                                                         break;
    }
}

// 0x63E570
void CIFMessageBox::CreateInformationLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxINIF"), this);
    m_apLabel[0] = static_cast<CIFStatic*>(m_resource.FindValueByKey(1, true));
    m_apLabel[1] = static_cast<CIFStatic*>(m_resource.FindValueByKey(2, true));
    m_apLabel[2] = static_cast<CIFStatic*>(m_resource.FindValueByKey(3, true));
    m_apLabel[3] = static_cast<CIFStatic*>(m_resource.FindValueByKey(4, true));
    m_apLabel[4] = static_cast<CIFStatic*>(m_resource.FindValueByKey(8, true));
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(200, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(201, true));
    m_pButtonThird  = static_cast<CIFButton*>(m_resource.FindValueByKey(202, true));
    m_nNumber = 0;
    m_nAnswer = 0;
}

// 0x63E700
void CIFMessageBox::CreateStoreLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxStore"), this);
    m_pStoreIcon = m_resource.FindValueByKey(12, true);
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(215, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(216, true));
    m_pStoreCaption = m_resource.FindValueByKey(1, true);
    m_pStoreMessage  = m_resource.FindValueByKey(9, true);
    m_pTotalLabel   = static_cast<CIFStatic*>(m_resource.FindValueByKey(2, true));
    m_pQuantityEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(3, true));
    m_pQuantityFrame  = m_resource.FindValueByKey(4, true);
    m_pTotalCaption  = m_resource.FindValueByKey(8, true);
    m_pCurrencyLabel  = m_resource.FindValueByKey(7, true);
    m_pMaximumEdit  = static_cast<CIFEdit*>(m_resource.FindValueByKey(51, true));
    m_pMaximumEdit->SetLayoutValue2(2);
    m_pMaximumEdit->AddEditStyle(CIFEdit::EDIT_STYLE_READ_ONLY | CIFEdit::EDIT_STYLE_NUMERIC);
    m_pMaximumUnit  = m_resource.FindValueByKey(52, true);
    m_pMaximumCaption  = m_resource.FindValueByKey(50, true);
    m_pMaximumEdit->SetVisible(0);
    m_pMaximumUnit->SetVisible(0);
    m_pMaximumCaption->SetVisible(0);

    // Ten rows of a name label (180..189) and a value label (190..199).
    RECT rcName  = {  70, 100, 100, 16 };   // {x, y, cx, cy}
    RECT rcValue = { 165, 100,  40, 16 };
    for ( int nRow = 0; nRow < LIST_ROW_COUNT; ++nRow )
    {
        m_apRowName[nRow] = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcName,
                                                                     180 + nRow, 0));
        m_apRowName[nRow]->SetLayoutValue1(2);
        rcName.top += 16;
        m_apRowValue[nRow] = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcValue,
                                                                      190 + nRow, 0));
        m_apRowValue[nRow]->SetLayoutValue1(2);
        rcValue.top += 16;
    }
    m_pQuantityEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC | CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    m_dw868 = 0;
    m_dw86C = 0;
}

// 0x63E940
void CIFMessageBox::CreateStoreMoneyLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxStoreMoney"), this);
    m_pStoreIcon = m_resource.FindValueByKey(12, true);
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(215, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(216, true));
    m_pStoreCaption = m_resource.FindValueByKey(1, true);
    m_pStoreMessage  = m_resource.FindValueByKey(9, true);
    m_pTotalLabel   = static_cast<CIFStatic*>(m_resource.FindValueByKey(2, true));
    m_pQuantityEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(3, true));
    m_pQuantityFrame  = m_resource.FindValueByKey(4, true);
    m_pTotalCaption  = m_resource.FindValueByKey(8, true);
    m_pSecondEdit   = static_cast<CIFEdit*>(m_resource.FindValueByKey(11, true));
    m_pQuantityEdit->SetText(s_szOne);
    m_pSecondEdit->SetText(s_szOne);
    m_pQuantityEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC);
    m_pSecondEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC);
    m_dw868 = 0;
    m_dw86C = 0;
}

// 0x63FF90
void CIFMessageBox::CreateTextInputLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxInsertMsg"), this);
    m_pInputPrompt = m_resource.FindValueByKey(10, true);
    m_pInputEdit    = static_cast<CIFEdit*>(m_resource.FindValueByKey(15, true));
    m_pInputEdit->SetMaxLength(64);
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(205, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(206, true));
}

// 0x640020
void CIFMessageBox::CreateDivideCountLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxDivideCount"), this);
    m_pStoreCaption = m_resource.FindValueByKey(12, true);
    m_pStoreIcon = m_resource.FindValueByKey(11, true);
    m_pDivideCtl900 = static_cast<CIFEdit*>(m_resource.FindValueByKey(17, true));
    m_pDivideCtl904 = m_resource.FindValueByKey(15, true);
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(220, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(221, true));
    SetExtentAlias(300, 183);
    SetText(UIText(L"UIIT_STT_INPUT_BOX"));
}

// 0x640300
void CIFMessageBox::CreateStoreConfirmLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxStoreConfirm"), this);
    m_pStoreIcon = m_resource.FindValueByKey(73, true);
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(83, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(84, true));
    m_pStoreCaption = m_resource.FindValueByKey(79, true);
    m_pTotalLabel   = static_cast<CIFStatic*>(m_resource.FindValueByKey(85, true));
    m_pQuantityEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(80, true));
    m_pQuantityFrame  = m_resource.FindValueByKey(78, true);
    m_pStoreCtl890  = m_resource.FindValueByKey(75, true);
    m_pStoreCtl894  = m_resource.FindValueByKey(77, true);
    m_pTotalCaption  = m_resource.FindValueByKey(86, true);
    m_pCurrencyLabel  = m_resource.FindValueByKey(87, true);
    m_pQuantityEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC | CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    m_dw868 = 0;
    m_dw86C = 0;
}

// 0x640210
void CIFMessageBox::CreateCouponNumberLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxInsertCouponNumber"), this);
    SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(300, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(301, true));
    for ( int nEdit = 0; nEdit < COUPON_EDIT_COUNT; ++nEdit )
    {
        m_apCouponEdit[nEdit] = static_cast<CIFEdit*>(m_resource.FindValueByKey(325 + nEdit, true));
        m_apCouponEdit[nEdit]->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
        m_apCouponEdit[nEdit]->SetMaxLength(8);
    }
    m_apCouponEdit[0]->SetText(s_emptyWide);
    m_apCouponEdit[0]->SetCanFocus(1);
    m_apCouponEdit[0]->SetFocusWindow();
}

// 0x640660
void CIFMessageBox::CreateMentorMatchRegisterLayout()
{
    m_resource.CreateControlsFromLayout(LString("MentorMatchRegister"), this);
    SetText(UIText(L"UIIT_CTL_TC_MACHING_ENTER"));
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(502, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(501, true));
    m_pMentorEdit   = static_cast<CIFEdit*>(m_resource.FindValueByKey(513, true));
    m_pMentorEdit->SetMaxLength(50);
    m_pMentorRadio1 = m_resource.FindValueByKey(507, true);
    m_pMentorRadio2 = m_resource.FindValueByKey(508, true);
    static_cast<CIFCheckBox*>(m_pMentorRadio1)->SetChecked(1);
    static_cast<CIFCheckBox*>(m_pMentorRadio2)->SetChecked(0);
}

// 0x640120
void CIFMessageBox::CreateSimpleLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxSimple"), this);
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(252, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(253, true));
    m_pTextBox      = static_cast<CIFTextBox*>(m_resource.FindValueByKey(251, true));
    m_pTextBox->SetRowHeight(23);
    m_pTextBox->SetExtentAlias(600, 1);
    m_pTextBox->SetTextBoxInputOption(0);
    m_pTextBox->SetTextBoxSelectionOption(1);
    m_pTextBox->SetLayoutValue1(1);
    m_pTextBox->SetLayoutValue2(1);
    m_pExtraText = NULL;
}

// 0x640540
void CIFMessageBox::CreateTaxModifyLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxTaxModify"), this);
    m_apInfoLabel[0]    = m_resource.FindValueByKey(104, true);
    m_apInfoLabel[1]    = m_resource.FindValueByKey(105, true);
    m_apInfoLabel[2]    = m_resource.FindValueByKey(106, true);
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(101, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(100, true));
}

// 0x640420
void CIFMessageBox::CreateTaxLevyLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxTaxLevy"), this);
    m_pInputEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(94, true));
    m_pInputEdit->SetMaxLength(64);
    m_pInputEdit->SetLayoutValue1(2);
    __int64 nTax = m_request.nValue18;
    if ( (unsigned __int64)m_pInputEdit->GetMaxNumber() < (unsigned __int64)nTax )
        m_pInputEdit->SetMaxNumber(nTax);
    wchar_t szBuffer[256];
    _i64tow_s(m_request.nValue18, szBuffer, 256, 10);
    m_pInputEdit->SetText(szBuffer);
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(96, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(95, true));
}

// 0x6405D0
void CIFMessageBox::CreateMakeItemLayout()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxMakeItem"), this);
    m_apInfoLabel[0]      = m_resource.FindValueByKey(114, true);
    m_pMakeItemCtlAA4 = m_resource.FindValueByKey(115, true);
    m_pInputEdit      = static_cast<CIFEdit*>(m_resource.FindValueByKey(116, true));
    m_pButtonOk       = static_cast<CIFButton*>(m_resource.FindValueByKey(111, true));
    m_pButtonCancel   = static_cast<CIFButton*>(m_resource.FindValueByKey(110, true));
}

// 0x6433B0
void CIFMessageBox::InitializeItemCancelDialog()
{
    m_resource.CreateControlsFromLayout(LString("MsgBoxMakeItemCancel"), this);
    m_apInfoLabel[0]      = m_resource.FindValueByKey(124, true);
    m_pMakeItemCtlAA4 = m_resource.FindValueByKey(125, true);
    m_pInputEdit      = static_cast<CIFEdit*>(m_resource.FindValueByKey(126, true));
    m_pInputEdit->SetMaxLength(16);
    m_pInputEdit->SetLayoutValue1(2);
    m_pInputEdit->SetEnabled(0);
    m_pInputEdit->SetTextFormatted(L"%d", GetParam("count"));
    m_pButtonOk     = static_cast<CIFButton*>(m_resource.FindValueByKey(121, true));
    m_pButtonCancel = static_cast<CIFButton*>(m_resource.FindValueByKey(120, true));
}

// --- message types ----------------------------------------------------------------------------------

// 0x644C90
void CIFMessageBox::SetupMessageBox(int nType, DWORD_PTR dwParam)
{
    SetParam("default", dwParam);
    m_nMsgType = nType;
    POINT pos;
    GetPosition(&pos);
    wchar_t szBuffer[256];
    RECT rcMargins = { 0, 0, 0, 0 };

    switch ( nType )
    {
    case MSGBOX_NETOFF:
    case MSGBOX_FLAGWAR_JOIN:
        // One line of text; only the third button (quit / join) stays.
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        swprintf_s(szBuffer, 256, L"%s", UIText(nType == MSGBOX_NETOFF ? L"UIIT_MSG_MSGBOX_NETOFF"
                                                                       : L"UIIT_MSG_FLAGWAR_EVENT_JOIN"));
        m_apLabel[0]->SetText(szBuffer);
        m_pButtonOk->SetVisible(0);
        m_pButtonCancel->SetVisible(0);
        return;

    case MSGBOX_NO_ACCOUNT:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(348, 148);
        MoveBy(m_apLabel[0], 20, 0);
        MoveBy(m_apLabel[1], 20, 0);
        swprintf_s(szBuffer, 256, L"%s", UIText(L"UIO_MSG_ERROR_NO_ACCOUNT_INFO_GOTO_HOMEPAGE"));
        m_apLabel[0]->SetText(szBuffer);
        swprintf_s(szBuffer, 256, L"%s", UIText(L"UIO_MSG_ERROR_NO_ACCOUNT_INFO_GOTO_HOMEPAGE_1"));
        m_apLabel[1]->SetText(szBuffer);
        m_pButtonOk->SetVisible(0);
        m_pButtonCancel->SetVisible(0);
        MoveBy(m_pButtonThird, 20, 0);
        return;

    case MSGBOX_REBIRTH:
    {
        BSDebugOutput("\xba\xce\xc8\xb0\xc3\xa2 Open");   // "rebirth window open" (Korean, CP949)
        int nExtraHeight = 0;
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(400, 210);
        if ( m_pExtraText )
            CGWnd::DestroyWnd(m_pExtraText);
        m_pExtraText = NULL;
        m_apLabel[0]->MoveTo(pos.x + 128, pos.y + 43);
        m_apLabel[0]->SetExtentAlias(148, 52);
        SetImage(m_apLabel[0], s_szRebirthImage);
        m_apLabel[1]->MoveTo(pos.x, pos.y + 134);
        m_apLabel[1]->SetExtentAlias(400, 20);
        m_apLabel[2]->MoveTo(pos.x, pos.y + 150);
        m_apLabel[2]->SetExtentAlias(400, 20);

        // In a fortress war the box grows by two lines that explain the revive penalty.
        if ( g_GlobalDataManager.IsFortressWarActive(g_pLocalPlayer->QuerySiegeFortress()) )
        {
            SetExtentAlias(400, 242);
            nExtraHeight = 32;
            m_apLabel[3]->MoveTo(pos.x, pos.y + 166);
            m_apLabel[3]->SetExtentAlias(400, 20);
            m_apLabel[4]->MoveTo(pos.x, pos.y + 182);
            m_apLabel[4]->SetExtentAlias(400, 20);

            BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
            LWString strFortressGuild;
            if ( g_GlobalDataManager.IsFortressWarActive(byFortress) )
            {
                if ( g_charDependentData.IsSiegeGuild(g_pLocalPlayer->GetGuildId()) )
                {
                    strFortressGuild.assign(g_GlobalDataManager.GetFortressGuildName(byFortress),
                                            0, LWString::npos);
                    bool bOwnFortress = strFortressGuild == g_charDependentData.m_guild.strName;
                    m_apLabel[1]->SetText(UIText(bOwnFortress ? L"UIIT_MSG_FORT_REVIVE_TEXT_03"
                                                              : L"UIIT_MSG_FORT_REVIVE_TEXT_04"));
                    m_apLabel[2]->SetText(UIText(L"UIIT_MSG_FORT_REVIVE_PENALTY_TEXT_01"));
                    m_apLabel[3]->SetText(UIText(L"UIIT_MSG_FORT_REVIVE_PENALTY_TEXT_02"));
                }
                else
                {
                    m_apLabel[1]->SetText(UIText(L"UIIT_MSG_FORT_REVIVE_TEXT_01"));
                    m_apLabel[2]->SetText(UIText(L"UIIT_MSG_FORT_REVIVE_TEXT_NEW_01"));
                    m_apLabel[3]->SetText(UIText(L"UIIT_MSG_FORT_REVIVE_PENALTY_TEXT_01"));
                    m_apLabel[4]->SetText(UIText(L"UIIT_MSG_FORT_REVIVE_PENALTY_TEXT_02"));
                }
            }
            else
            {
                m_apLabel[1]->SetText(UIText(L"UIIT_MSG_MSGBOX_ASK_SELF_REBIRTH_2"));
            }
        }

        RECT rcText = { 0, 0, 400, 16 };   // {x, y, cx, cy}
        m_pExtraText = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFPMLRuntimeClass, &rcText,
                                                             CONTROL_EXTRA_TEXT, 0));
        m_pExtraText->MoveTo(pos.x, pos.y + 117);
        m_pExtraText->SetLayoutValue1(1);
        m_pExtraText->SetText(UIText(L"UIIT_MSG_MSGBOX_ASK_SELF_REBIRTH_1"));
        m_pButtonThird->SetVisible(0);

        m_pButtonOk->MoveTo(pos.x + 22, pos.y + nExtraHeight + 168);
        m_pButtonOk->SetExtentAlias(176, 24);
        SetImage(m_pButtonOk, s_szRebirthButton);
        const wchar_t* pszOkKey;
        if ( !g_pLocalPlayer || g_pLocalPlayer->m_byEventTeam == 0xFF )
            pszOkKey = dwParam == 2 ? L"UIIT_MSG_MSGBOX_REBIRTH_STANDING_BUTTON" : L"UIIT_MSG_MSGBOX_REBIRTH_POINT_BUTTON";
        else
            pszOkKey = L"UIIT_MSG_FLAGWAR_GO_TO_REVIVAL";
        m_pButtonOk->SetText(UIText(pszOkKey));

        m_pButtonCancel->MoveTo(pos.x + 202, pos.y + nExtraHeight + 168);
        m_pButtonCancel->SetExtentAlias(176, 24);
        SetImage(m_pButtonCancel, s_szRebirthButton);
        m_pButtonCancel->SetText(UIText(g_pLocalPlayer->GetMaxLevel() > 10 ? L"UIIT_MSG_MSGBOX_REBIRTH_HELP_BUTTON"
                                                                           : L"UIIT_MSG_MSGBOX_REBIRTH_STANDING_BUTTON"));
        return;
    }

    case MSGBOX_SKILL_RESURRECTION:
        SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
        SetExtentAlias(400, 210);
        m_pButtonOk->MoveTo(pos.x + 123, pos.y + 168);
        m_pButtonCancel->MoveTo(pos.x + 203, pos.y + 168);
        m_apLabel[0]->MoveTo(pos.x + 46, pos.y + 59);
        m_apLabel[1]->MoveTo(pos.x + 46, pos.y + 77);
        m_apLabel[2]->MoveTo(pos.x + 46, pos.y + 113);
        m_apLabel[0]->SetExtentAlias(306, 16);
        m_apLabel[1]->SetExtentAlias(306, 16);
        m_apLabel[2]->SetExtentAlias(306, 16);
        m_apLabel[2]->m_fontTexture.SetMaskSlot(CGFontTexture::SLOT_ALL, 0x20);
        m_apLabel[2]->m_fontTexture.SetAllColorSlots(0xFFFFF1D3);
        m_apLabel[0]->SetText(UIText(L"UIIT_MSG_MSGBOX_ASK_SKL_RESURRECTION_0"));
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_MSGBOX_ASK_SKL_RESURRECTION_1"));
        m_apLabel[2]->SetText(UIText(L"UIIT_MSG_MSGBOX_ASK_SKL_RESURRECTION_2"));
        m_pButtonThird->SetVisible(0);
        StartAutoCloseTimer();
        return;

    case MSGBOX_SET_REBIRTH_POINT:
        SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
        if ( g_pLocalPlayer )
        {
            // The region name of the current position.
            swprintf_s(szBuffer, 256, L"%d", g_pLocalPlayer->m_wRegionId);
            const wchar_t* pszRegion = UIText(szBuffer);
            swprintf_s(szBuffer, 256, L"%s", pszRegion);
            m_apLabel[0]->SetTextFormatted(UIText(L"UIIT_MSG_MSGBOX_SETREBIRTH_CURPOS"), szBuffer);
        }
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_MSGBOX_SETREBIRTH_ASKCERTIFY"));
        break;

    case MSGBOX_PARTY_PROPOSAL:
    case MSGBOX_PARTY_PROPOSAL2:
    {
        // dwParam: party settings bit 0 item share, bit 1 exp share, bit 2 anyone may join.
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(300, 176);
        m_apLabel[0]->SetTextFormatted(UIText(L"UIIT_STT_PARTY_SOMEUSER"), m_wstrName.c_str());
        m_apLabel[0]->MoveTo(pos.x + 16, pos.y + 48);
        m_apLabel[1]->SetText(UIText(L"UIIT_STT_PARTY_PROPOSAL_ASK"));
        m_apLabel[1]->MoveTo(pos.x + 16, pos.y + 64);
        m_pButtonOk->MoveTo(pos.x + 72, pos.y + 139);
        m_pButtonCancel->MoveTo(pos.x + 152, pos.y + 139);
        m_pButtonThird->SetVisible(0);
        SetImage(m_apLabel[2], s_szBlackBox);
        SetImage(m_apLabel[3], s_szBlackBox);
        D3DSURFACE_DESC desc;
        static_cast<IDirect3DTexture9*>(m_apLabel[2]->m_currentPrimaryTexture)->GetLevelDesc(0, &desc);
        m_apLabel[2]->SetExtentAlias(desc.Width, desc.Height);
        m_apLabel[3]->SetExtentAlias(desc.Width, desc.Height);
        rcMargins.left = 3;  rcMargins.top = 7;  rcMargins.right = 3;  rcMargins.bottom = 6;
        m_apLabel[2]->MoveTo(pos.x + 44, pos.y + 93);
        m_apLabel[2]->SetClientMargins(&rcMargins);
        m_apLabel[3]->MoveTo(pos.x + 156, pos.y + 93);
        m_apLabel[3]->SetClientMargins(&rcMargins);
        m_apLabel[4]->MoveTo(pos.x + 6, pos.y + 121);
        m_apLabel[2]->SetTextFormatted(L"%s", UIText((dwParam & 2) ? L"UIIT_STT_PARTY_EXP_SHARE"
                                                                   : L"UIIT_STT_PARTY_EXP_SELF"));
        m_apLabel[3]->SetTextFormatted(L"%s", UIText((dwParam & 1) ? L"UIIT_STT_PARTY_ITEM_SHARE"
                                                                   : L"UIIT_STT_PARTY_ITEM_SELF"));
        m_apLabel[4]->SetText((dwParam & 4) ? UIText(L"UIIT_STT_PARTY_JOIN_ANYONE") : s_emptyWide);
        m_pButtonOk->SetTextFormatted(L"%s", UIText(L"UIIT_STT_ACCEPT"));
        m_pButtonCancel->SetTextFormatted(L"%s", UIText(L"UIIT_STT_REFUSE"));
        StartAutoCloseTimer();
        return;
    }

    case MSGBOX_DEAL_ASK:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        swprintf_s(szBuffer, 256, L"%s", UIText(L"UIIT_STT_PARTY_SOMEUSER"));
        m_apLabel[0]->SetTextFormatted(szBuffer, m_wstrName.c_str());
        swprintf_s(szBuffer, 256, L"%s", UIText(L"UIIT_MSG_DEAL_ASK"));
        m_apLabel[1]->SetText(szBuffer);
        m_pButtonOk->SetTextFormatted(L"%s", UIText(L"UIIT_STT_ACCEPT"));
        m_pButtonCancel->SetTextFormatted(L"%s", UIText(L"UIIT_STT_REFUSE"));
        break;

    case MSGBOX_SKILL_POINT_SHORT:
    case MSGBOX_SKILL_POINT_RECOVER:
    case MSGBOX_SKILL_POINT_RECOVER2:
        // A notice without buttons.
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_apLabel[0]->SetTextFormatted(L"%s", UIText(nType == MSGBOX_SKILL_POINT_SHORT
                                                         ? L"UIIT_STT_SKILL_POINT_INSUFFICIENCY"
                                                         : L"UIIT_STT_SKILL_POINT_INSUFFICIENCY_RECOVER_FAIL"));
        m_pButtonOk->SetVisible(0);
        m_pButtonCancel->SetVisible(0);
        return;

    case MSGBOX_REPAIR_ALL:
        SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
        SetExtentAlias(400, 210);
        MoveTo(pos.x - 46, pos.y - 33);
        GetPosition(&pos);
        m_pButtonOk->MoveTo(pos.x + 123, pos.y + 168);
        m_pButtonCancel->MoveTo(pos.x + 203, pos.y + 168);
        SetImage(m_apLabel[0], s_szSkillNameImage);
        m_apLabel[0]->MoveTo(pos.x + 94, pos.y + 46);
        m_apLabel[0]->SetExtentAlias(212, 26);
        m_apLabel[0]->SetLayoutValue1(1);
        m_apLabel[0]->SetLayoutValue2(1);
        m_apLabel[0]->SetText(UIText(L"UIIT_CTL_REPAIR_ALL"));
        m_apLabel[1]->MoveTo(pos.x, pos.y + 100);
        m_apLabel[1]->SetExtentAlias(400, 12);
        m_apLabel[1]->SetLayoutValue1(1);
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_MSGBOX_REPAIR_ITEM"));
        SetImage(m_apLabel[2], s_szBlackBox04);
        m_apLabel[2]->MoveTo(pos.x + 149, pos.y + 124);
        m_apLabel[2]->SetExtentAlias(124, 24);
        m_apLabel[2]->SetLayoutValue1(2);
        m_apLabel[2]->SetLayoutValue2(1);
        rcMargins.left = 0;  rcMargins.top = 2;  rcMargins.right = 9;  rcMargins.bottom = 0;
        m_apLabel[2]->SetClientMargins(&rcMargins);
        m_apLabel[2]->SetTextFormatted(L"%d", m_nNumber);
        m_apLabel[3]->MoveTo(pos.x + 278, pos.y + 131);
        m_apLabel[3]->SetExtentAlias(30, 12);
        m_apLabel[3]->SetText(UIText(L"UIIT_STT_GOLD"));
        break;

    case MSGBOX_COS_CLEAN:
        SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
        SetExtentAlias(388, 144);
        MoveBy(m_apLabel[0], 40, 0);
        MoveBy(m_apLabel[1], 40, 0);
        m_apLabel[0]->SetText(UIText(L"UIIT_MSG_COS_CLEAN_CONFIRM1"));
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_COS_CLEAN_CONFIRM2"));
        MoveBy(m_pButtonOk, 40, 0);
        MoveBy(m_pButtonCancel, 40, 0);
        break;

    case MSGBOX_PARTYMATCH_JOIN:
    {
        const SMentorJoinRequest* pRequest = reinterpret_cast<const SMentorJoinRequest*>(dwParam);
        m_dwRequestParam1 = pRequest->dwRequestParam1;
        m_dwRequestParam2 = pRequest->dwRequestParam2;
        SetText(UIText(L"UIIT_PAG_PARTYMATCH_JOINREQUEST"));
        SetExtentAlias(360, 215);
        m_pButtonOk->MoveTo(pos.x + 101, pos.y + 174);
        m_pButtonCancel->MoveTo(pos.x + 189, pos.y + 174);
        m_pButtonThird->SetVisible(0);
        if ( m_pExtraText )
            CGWnd::DestroyWnd(m_pExtraText);
        m_pExtraText = NULL;
        RECT rcText = { 0, 0, 320, 16 };   // {x, y, cx, cy}
        m_pExtraText = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFPMLRuntimeClass, &rcText,
                                                             CONTROL_EXTRA_TEXT, 0));
        m_pExtraText->MoveTo(pos.x + 14, pos.y + 59);
        m_pExtraText->SetLayoutValue1(1);
        static_cast<CIFPML*>(m_pExtraText)->SetFormattedText(UIText(L"UIIT_STT_TC_JOIN_REQUEST"), m_wstrName.c_str());
        m_apLabel[1]->SetText(UIText(L"UIIT_CTL_WARENETWORK_RESULT_LEVEL"));
        m_apLabel[1]->MoveTo(pos.x + 15, pos.y + 121);
        m_apLabel[1]->SetExtentAlias(58, 11);
        m_apLabel[2]->SetText(UIText(L"UIIT_CTL_PARTYMATCH_PSEARCH_LIST_RACE"));
        m_apLabel[2]->MoveTo(pos.x + 181, pos.y + 121);
        m_apLabel[2]->SetExtentAlias(58, 11);
        SetImage(m_apLabel[3], s_szBlackBox);
        m_apLabel[3]->SetExtentAlias(58, 20);
        m_apLabel[3]->MoveTo(pos.x + 98, pos.y + 121);
        SetImage(m_apLabel[4], s_szBlackBox);
        m_apLabel[4]->SetExtentAlias(58, 20);
        m_apLabel[4]->MoveTo(pos.x + 264, pos.y + 121);
        m_apLabel[3]->SetText(FormatToStaticWString(L"%d(%d)", pRequest->byLevel, pRequest->byMaxLevel));
        BYTE byCountry = g_GlobalDataManager.GetCharacterData(pRequest->dwRefObjId)->byCountry;
        if ( byCountry == 0 )
            m_apLabel[4]->SetText(UIText(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_CH"));
        else if ( byCountry == 1 )
            m_apLabel[4]->SetText(UIText(L"UIIT_CTL_PARTYMATCH_AUTOMATCH_RACE_EU"));
        AddTimer(TIMER_CLOSE, TIMER_AUTOCLOSE_MEDIUM);
        return;
    }

    case MSGBOX_GUILD_JOIN_REQUEST:
        SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
        m_apLabel[0]->SetTextFormatted(UIText(L"UIIT_MSG_GUILD_JOIN_REQUEST"),
                                       CIGIDObject::GetGidObject(m_dwTargetId)->m_strName.c_str());
        m_apLabel[1]->SetTextFormatted(UIText(L"UIIT_MSG_GUILD_QUESTION_JOIN"), m_wstrName.c_str());
        m_pButtonThird->SetVisible(0);
        StartAutoCloseTimer();
        return;

    case MSGBOX_GUILD_NAME_CONFIRM:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_apLabel[0]->SetTextFormatted(UIText(L"UIIT_MSG_GUILD_QUESTION_NAME_CONFIRM"), m_wstrName.c_str());
        break;

    case MSGBOX_GUILD_CREATE:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(440, 144);
        MoveBy(m_apLabel[0], 66, 0);
        MoveBy(m_apLabel[1], 66, 0);
        m_apLabel[0]->SetTextFormatted(UIText(L"UIIT_MSG_GUILD_QUESTION_CREATE"), m_wstrName.c_str());
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_GUILD_QUESTION_CREATE_CONFIRM"));
        MoveBy(m_pButtonOk, 66, 0);
        MoveBy(m_pButtonCancel, 66, 0);
        break;

    case MSGBOX_GUILD_BREAK:
        SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
        m_apLabel[0]->SetText(UIText(L"UIIT_MSG_GUILD_BREAK_CONFIRM"));
        break;

    case MSGBOX_GUILD_SECESSION:
    case MSGBOX_GUILD_CREST_DELETE:
    case MSGBOX_UNION_CREST_DELETE:
    case MSGBOX_GUILD_RECALL:
    {
        const wchar_t* pszKey = L"UIIT_MSG_GUILD_SECESSION_CONFIRM";
        if ( nType == MSGBOX_GUILD_CREST_DELETE )
            pszKey = L"UIIT_MSG_GUILD_CREST_DELETE";
        else if ( nType == MSGBOX_UNION_CREST_DELETE )
            pszKey = L"UIIT_MSG_UNION_CREST_DELETE";
        else if ( nType == MSGBOX_GUILD_RECALL )
            pszKey = L"UIIT_MSG_GUILD_RECALL";
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_apLabel[0]->SetText(UIText(pszKey));
        break;
    }

    case MSGBOX_GUILD_CREST_REGISTER:
    case MSGBOX_UNION_CREST_REGISTER:
    {
        // Four lines; the buttons 80 / 60 pixels further.
        bool bGuild = nType == MSGBOX_GUILD_CREST_REGISTER;
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(460, 210);
        m_apLabel[0]->MoveTo(pos.x + 50, pos.y + 51);
        m_apLabel[1]->MoveTo(pos.x + 50, pos.y + 68);
        m_apLabel[2]->MoveTo(pos.x + 50, pos.y + 85);
        m_apLabel[3]->MoveTo(pos.x + 50, pos.y + 122);
        for ( int nLabel = 0; nLabel < 4; ++nLabel )
            m_apLabel[nLabel]->SetExtentAlias(359, 15);
        m_apLabel[0]->SetText(UIText(bGuild ? L"UIIT_MSG_GUILD_USER_CREST" : L"UIIT_MSG_UNION_USER_CREST"));
        m_apLabel[1]->SetText(UIText(bGuild ? L"UIIT_MSG_GUILD_USER_CREST_FILE" : L"UIIT_MSG_UNION_USER_CREST_FOLDER"));
        m_apLabel[2]->SetText(UIText(bGuild ? L"UIIT_MSG_GUILD_USER_CREST_FOLDER" : L"UIIT_CTL_UNION_CREST_REGISTER"));
        m_apLabel[3]->SetText(UIText(bGuild ? L"UIIT_MSG_GUILD_CREST_REGISTER" : L"UIIT_MSG_UNION_CREST_REGISTER"));
        MoveBy(m_pButtonOk, 80, 60);
        MoveBy(m_pButtonCancel, 80, 60);
        break;
    }

    case MSGBOX_GUILD_NAME_GRANT:
    {
        SetExtentAlias(380, 160);
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SGuildMember* pMember = g_charDependentData.FindGuildMember((DWORD)GetParam("default"));
        wchar_t szQuestion[128];
        swprintf_s(szQuestion, 128, UIText(L"UIIT_MSG_GUILD_QUESTION_NAME_GRANT"), pMember->strName.c_str(),
                   m_wstrName.c_str());
        m_apLabel[0]->MoveTo(pos.x + 40, pos.y + 60);
        m_apLabel[0]->SetText(szQuestion);
        m_pButtonThird->SetVisible(0);
        MoveBy(m_pButtonOk, 40, 10);
        MoveBy(m_pButtonCancel, 40, 10);
        return;
    }

    case MSGBOX_GUILD_CREST_DONE:
    case MSGBOX_UNION_CREST_DONE:
        // Five lines and only the OK button ("confirm").
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(460, 210);
        m_apLabel[0]->MoveTo(pos.x + 50, pos.y + 55);
        m_apLabel[1]->MoveTo(pos.x + 50, pos.y + 90);
        m_apLabel[2]->MoveTo(pos.x + 50, pos.y + 107);
        m_apLabel[3]->MoveTo(pos.x + 50, pos.y + 124);
        m_apLabel[4]->MoveTo(pos.x + 50, pos.y + 141);
        for ( int nLabel = 0; nLabel < LABEL_COUNT; ++nLabel )
            m_apLabel[nLabel]->SetExtentAlias(359, 15);
        m_apLabel[0]->SetText(UIText(nType == MSGBOX_GUILD_CREST_DONE ? L"UIIT_MSG_GUILD_CREST_REGISTER_COMPLETE"
                                                                      : L"UIIT_MSG_UNION_CREST_REGISTER_COMPLETE"));
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_CREST_REGISTER_INFORMATION_01"));
        m_apLabel[2]->SetText(UIText(L"UIIT_MSG_CREST_REGISTER_INFORMATION_02"));
        m_apLabel[3]->SetText(UIText(L"UIIT_MSG_CREST_REGISTER_INFORMATION_03"));
        m_apLabel[4]->SetText(UIText(L"UIIT_MSG_CREST_REGISTER_INFORMATION_04"));
        MoveBy(m_pButtonOk, 120, 60);
        m_pButtonOk->SetText(UIText(L"UIIT_CTL_CONFIRM"));
        m_pButtonCancel->SetVisible(0);
        m_pButtonThird->SetVisible(0);
        return;

    case MSGBOX_GUILD_ALLY_JOIN:
    {
        SetExtentAlias(470, 144);
        RECT rcWnd;
        GetRect(&rcWnd);   // read but unused
        SetText(UIText(L"UIIT_STT_GUILD_RESPECT_ALLY_JOIN"));
        m_apLabel[0]->SetTextFormatted(UIText(L"UIIT_MSG_QUESTION_GUILD_RESPECT_ALLY_JOIN"), m_wstrName.c_str());
        MoveBy(m_apLabel[0], 76, 0);
        MoveBy(m_pButtonOk, 81, 0);
        MoveBy(m_pButtonCancel, 81, 0);
        m_pButtonThird->SetVisible(0);
        StartAutoCloseTimer();
        return;
    }

    case MSGBOX_SILKMALL_ENTER:
        SetText(UIText(L"UIIT_STT_SILKMALL_ENTER"));
        SetExtentAlias(400, 210);
        m_pButtonOk->MoveTo(pos.x + 123, pos.y + 168);
        m_pButtonCancel->MoveTo(pos.x + 203, pos.y + 168);
        m_apLabel[0]->MoveTo(pos.x + 128, pos.y + 43);
        m_apLabel[0]->SetExtentAlias(148, 52);
        SetImage(m_apLabel[0], s_szMallPicture);
        m_apLabel[1]->MoveTo(pos.x + 20, pos.y + 108);
        m_apLabel[2]->MoveTo(pos.x + 20, pos.y + 125);
        m_apLabel[3]->MoveTo(pos.x + 20, pos.y + 142);
        m_apLabel[1]->SetExtentAlias(359, 15);
        m_apLabel[2]->SetExtentAlias(359, 15);
        m_apLabel[3]->SetExtentAlias(359, 15);
        m_apLabel[1]->SetText(UIText(L"UIIT_STT_SILKMALL_WARNING_1"));
        m_apLabel[2]->SetText(UIText(L"UIIT_STT_SILKMALL_WARNING_2"));
        m_apLabel[3]->SetText(UIText(L"UIIT_STT_SILKMALL_WARNING_3"));
        break;

    case MSGBOX_SILKMALL_ITEM_USE:
    case MSGBOX_NASRUN_START:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_apLabel[0]->SetText(UIText(nType == MSGBOX_SILKMALL_ITEM_USE ? L"UIIT_MSG_QUESTION_SILKMALL_ITEM_USE"
                                                                       : L"UIIT_STT_NASRUN_START"));
        m_pButtonThird->SetVisible(0);
        AddToTopLevelList();
        return;

    case MSGBOX_MAGIC_HOLE_GATE:
        SetExtentAlias(500, 144);
        m_apLabel[0]->MoveTo(pos.x + 20, pos.y + 55);
        m_apLabel[0]->SetExtentAlias(460, 15);
        MoveBy(m_pButtonOk, 80, 0);
        MoveBy(m_pButtonCancel, 100, 0);
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_apLabel[0]->SetText(UIText(L"UIIT_MSG_USE_MAGIC_HOLE_CREATE_GATE"));
        m_pButtonThird->SetVisible(0);
        AddToTopLevelList();
        return;

    case MSGBOX_SILKMALL_ITEM_CANCEL:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_apLabel[0]->SetText(UIText(L"UIIT_MSG_QUESTION_SILKMALL_ITEM_USE_CANCLE_1"));
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_QUESTION_SILKMALL_ITEM_USE_CANCLE_2"));
        break;

    case MSGBOX_REVERSE_PORTAL:
    case MSGBOX_REVERSE_PORTAL2:
    {
        // Four stacked wide buttons: last return point, appointed point (the extra "return" button),
        // last death point, cancel.
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        RECT rcButton = { 0, 0, 252, 24 };   // {x, y, cx, cy}
        m_pButtonReturn = static_cast<CIFButton*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rcButton,
                                                                   CONTROL_RETURN, 0));
        SetExtentAlias(300, 204);
        m_pButtonOk->MoveTo(pos.x + 25, pos.y + 76);
        m_pButtonThird->MoveTo(pos.x + 25, pos.y + 107);
        m_pButtonCancel->MoveTo(pos.x + 25, pos.y + 169);
        SetImage(m_pButtonReturn, s_szReturnButton);
        m_pButtonReturn->SetExtentAlias(252, 24);
        m_pButtonReturn->MoveTo(pos.x + 25, pos.y + 138);
        m_pButtonReturn->SetText(UIText(L"UIIT_CLT_REVERSE_RETRUN_SCROLL_TO_APPOINT_CHANGE"));
        m_pButtonReturn->m_fontTexture.SetAllColorSlots(0xFFFEFBD8);
        m_pButtonReturn->SetVisible(1);
        m_apLabel[0]->MoveTo(pos.x + 27, pos.y + 48);
        m_apLabel[0]->SetExtentAlias(246, 20);
        m_apLabel[0]->SetText(UIText(L"UIIT_MSG_QUESTION_SILKMALL_ITEM_USE_REVERSE_PORTAL"));
        m_pButtonOk->SetExtentAlias(252, 24);
        m_pButtonThird->SetExtentAlias(252, 24);
        m_pButtonCancel->SetExtentAlias(252, 24);
        SetImage(m_pButtonOk, s_szReturnButton);
        SetImage(m_pButtonThird, s_szReturnButton);
        SetImage(m_pButtonCancel, s_szReturnButton);
        m_pButtonOk->SetText(UIText(L"UIIT_MSG_ITEM_USE_REVERSE_PORTAL_RETRUN_TO_LAST_RETURN"));
        m_pButtonThird->SetText(UIText(L"UIIT_MSG_ITEM_USE_REVERSE_PORTAL_RETRUN_TO_LAST_DEATH"));
        m_pButtonCancel->SetText(UIText(L"UIO_COMMON_CTL_CANCEL"));
        return;
    }

    case MSGBOX_FRIEND_CONCLUSION:
    {
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(360, 151);
        m_apLabel[0]->MoveTo(pos.x + 8, pos.y + 49);
        m_apLabel[0]->SetExtentAlias(343, 12);
        m_apLabel[0]->m_fontTexture.SetAllColorSlots(0xFFEFDAA4);
        m_apLabel[0]->SetLayoutValue1(1);
        m_apLabel[1]->MoveTo(pos.x + 25, pos.y + 78);
        m_apLabel[1]->SetExtentAlias(308, 12);
        m_apLabel[1]->SetLayoutValue1(1);
        LWString strOwnName = g_pLocalPlayer->GetCharName();
        m_apLabel[0]->SetTextFormatted(UIText(L"UIIT_MSG_YOUNME"), m_wstrName.c_str(), strOwnName.c_str());
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_FRIEND_CONCLUSION"));
        m_pButtonOk->MoveTo(pos.x + 141, pos.y + 114);
        m_pButtonCancel->SetVisible(0);
        m_pButtonThird->SetVisible(0);
        return;
    }

    case MSGBOX_FRIEND_REQUEST:
    {
        SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
        SetExtentAlias(360, 151);
        m_apLabel[0]->SetExtentAlias(200, 12);
        m_apLabel[0]->m_fontTexture.SetAllColorSlots(0xFFEFDAA4);
        m_apLabel[0]->SetLayoutValue1(0);
        m_apLabel[1]->SetExtentAlias(200, 12);
        m_apLabel[1]->SetLayoutValue1(0);
        m_apLabel[2]->MoveTo(pos.x + 25, pos.y + 78);
        m_apLabel[2]->SetExtentAlias(308, 12);
        m_apLabel[2]->SetLayoutValue1(1);
        swprintf_s(szBuffer, 256, L"'%s'", m_wstrName.c_str());
        m_apLabel[0]->SetText(szBuffer);
        m_apLabel[1]->SetText(UIText(L"UIIT_MSG_FRIEND_REQUEST_01"));
        // "'name'" and the request text side by side, centred in the 343-pixel line.
        int nNameWidth = m_apLabel[0]->FontTexture().GetTextWidth() + 3;
        int nLeft = (343 - m_apLabel[1]->FontTexture().GetTextWidth() - nNameWidth) / 2;
        m_apLabel[0]->MoveTo(nLeft + pos.x + 8, pos.y + 49);
        m_apLabel[1]->MoveTo(nNameWidth + nLeft + pos.x + 8, pos.y + 49);
        m_apLabel[2]->SetText(UIText(L"UIIT_MSG_FRIEND_REQUEST_02"));
        m_pButtonOk->MoveTo(pos.x + 98, pos.y + 114);
        m_pButtonCancel->MoveTo(pos.x + 186, pos.y + 114);
        m_pButtonOk->SetText(UIText(L"UIIT_STT_ACCEPT"));
        m_pButtonCancel->SetText(UIText(L"UIIT_STT_REFUSE"));   // the original sets the hidden third button
        m_pButtonThird->SetVisible(0);
        StartAutoCloseTimer();
        return;
    }

    case MSGBOX_FORT_GUARD_SET:
    case MSGBOX_FORT_SUMMON_SET:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_apLabel[0]->MoveTo(pos.x + 5, pos.y + 60);
        m_apLabel[0]->SetText(UIText(nType == MSGBOX_FORT_GUARD_SET ? L"UIIT_MSG_FORT_GUARD_SET_WINDOW"
                                                                    : L"UIIT_MSG_FORT_SUMMONMON_SET_WINDOW"));
        m_pButtonThird->SetVisible(0);
        SetVisible(0);   // the original ends by hiding the box itself; the caller shows it
        return;

    case MSGBOX_FORT_AIDE_REPAIR:
    case MSGBOX_FORT_STRUCTURE:
    case MSGBOX_FORT_STRUCTURE2:
        SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
        SetExtentAlias(400, 200);
        MoveTo(pos.x - 46, pos.y - 33);
        GetPosition(&pos);
        m_pButtonOk->MoveTo(pos.x + 123, pos.y + 148);
        m_pButtonCancel->MoveTo(pos.x + 203, pos.y + 148);
        SetImage(m_apLabel[0], s_szSkillNameImage);
        m_apLabel[0]->MoveTo(pos.x + 94, pos.y + 46);
        m_apLabel[0]->SetExtentAlias(212, 26);
        m_apLabel[0]->SetLayoutValue1(1);
        m_apLabel[0]->SetLayoutValue2(1);
        m_apLabel[0]->SetText(UIText(m_nMsgType == MSGBOX_FORT_AIDE_REPAIR ? L"UIIT_STT_FORT_BATTLEAIDE_REPAIR_TITLE"
                                                                           : L"SN_FORTRESS_BATTLEAIDE_STRUCTURE"));
        m_apLabel[1]->SetVisible(0);
        m_apLabel[2]->SetVisible(0);
        m_apLabel[3]->SetVisible(0);
        m_resource.FindValueByKey(9, true)->TranslateSubtree(50, 0);
        break;

    case MSGBOX_HIDE_THIRD_BUTTON:
        m_pButtonThird->SetVisible(0);
        return;

    case MSGBOX_HIDE_BUTTONS:
        m_pButtonOk->SetVisible(0);
        m_pButtonCancel->SetVisible(0);
        return;

    default:   // also type 16
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_nMsgType = -1;
        break;
    }

    // The common end: no third button.
    m_pButtonThird->SetVisible(0);
}

// --- message texts ----------------------------------------------------------------------------------

// 0x63CDD0
void CIFMessageBox::SetFortressActionMessage(LWString strName, int nValue1, int nValue2)
{
    wchar_t szBuffer[256];
    switch ( m_nMsgType )
    {
    case MSGBOX_FORT_AIDE_REPAIR:
        swprintf_s(szBuffer, 256, UIText(L"UIIT_MSG_FORT_BATTLEAIDE_REPAIR_WINDOW"), strName.c_str(), nValue1);
        break;
    case MSGBOX_FORT_STRUCTURE:
        swprintf_s(szBuffer, 256, UIText(L"UIIT_MSG_FORT_BATTLEAIDE_CONSTRUCTION_WINDOW"), strName.c_str(),
                   nValue1, nValue2);
        break;
    case MSGBOX_FORT_STRUCTURE2:
        swprintf_s(szBuffer, 256, UIText(L"UIIT_MSG_FORT_BATTLEAIDE_UPGRADE_WINDOW"), strName.c_str(),
                   nValue1, nValue2);
        break;
    default:
        return;
    }
    CIFWnd* pText = m_resource.FindValueByKey(CONTROL_FORTRESS_TEXT, true);
    pText->SetText(szBuffer);
    pText->SetVisible(1);
}

// 0x643250
void CIFMessageBox::SetMessageText(LWString strText, DWORD dwColor, int nLineOption)
{
    if ( CPMLParser::IsSml2Text(strText) )
    {
        SetListMessageText(strText);
        return;
    }
    m_pTextBox->SetExtentAlias(600, 1);
    m_pTextBox->AddTextW(strText, 0, dwColor, dwColor, dwColor, 0, nLineOption);
    LayoutListMessageBox();
}

// 0x6419F0
void CIFMessageBox::SetListMessageText(const LWString& strText)
{
    if ( m_pExtraText )
        CGWnd::DestroyWnd(m_pExtraText);
    m_pExtraText = NULL;
    RECT rcNone = { 0, 0, 0, 0 };
    m_pExtraText = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFPMLRuntimeClass, &rcNone, CONTROL_EXTRA_TEXT, 0));

    // The markup text goes below the text box's lines, with the text box's alignment.
    int nLinesHeight = m_pTextBox->GetContentExtent() * m_pTextBox->GetRowHeight();
    POINT ptTextBox;
    m_pTextBox->GetPosition(&ptTextBox);
    m_pExtraText->MoveTo(ptTextBox.x, ptTextBox.y + nLinesHeight);
    m_pExtraText->SetLayoutValue1(m_pTextBox->m_layoutValue1);
    m_pExtraText->SetLayoutValue2(m_pTextBox->m_layoutValue2);
    m_pExtraText->SetText(strText.c_str());
    static_cast<CIFPML*>(m_pExtraText)->FitToText();

    // Blank text-box lines reserve its height, so that LayoutListMessageBox sizes the box for it.
    SIZE sizeText;
    m_pExtraText->GetSize(&sizeText);
    int nBlankLines = (m_pTextBox->GetRowHeight() + sizeText.cy - 1) / m_pTextBox->GetRowHeight();
    if ( nBlankLines > 0 )
    {
        LString strBlank(" ");
        for ( ; nBlankLines; --nBlankLines )
            m_pTextBox->AddTextA(strBlank, 0, (DWORD)-1, (DWORD)-1, (DWORD)-1, 0, 1);
    }
    LayoutListMessageBox();
}

// 0x6413A0
void CIFMessageBox::LayoutListMessageBox()
{
    // The widest line and the number of lines of the text box.
    int nTextWidth = 0;
    int nLines = 0;
    LList<SIFListItem>::Type* pItems = m_pTextBox->GetItems();
    for ( LList<SIFListItem>::Type::iterator it = pItems->begin(); it != pItems->end(); ++it )
    {
        int nWidth = it->pFont->GetTextWidth();
        if ( nTextWidth <= nWidth )
            nTextWidth = nWidth;
        ++nLines;
    }
    if ( m_pExtraText )
    {
        SIZE sizeText;
        m_pExtraText->GetSize(&sizeText);
        if ( nTextWidth <= sizeText.cx )
            nTextWidth = sizeText.cx;
    }
    int nTextHeight = nLines * m_pTextBox->GetRowHeight();

    // The box grows to the text (never shrinks below its current size).
    RECT rcBox;
    GetRect(&rcBox);   // {x, y, cx, cy}
    int cx = rcBox.right - TEXT_DIALOG_MARGIN_X;
    int cy = rcBox.bottom - TEXT_DIALOG_MARGIN_Y;
    if ( nTextWidth > cx )
        cx = nTextWidth;
    if ( nTextHeight > cy )
        cy = nTextHeight;
    SetExtentAlias(cx + TEXT_DIALOG_MARGIN_X, cy + TEXT_DIALOG_MARGIN_Y);
    m_pTextBox->SetExtentAlias(cx, cy);

    GetRect(&rcBox);
    if ( m_pExtraText )
    {
        // Centre the markup text horizontally.
        RECT rcText;
        m_pExtraText->GetRect(&rcText);
        m_pExtraText->MoveTo(rcBox.left, rcText.top);
        m_pExtraText->TranslateSubtree((rcBox.right - rcText.right) / 2, 0);
    }
    PlaceTextDialogButtons(m_pButtonOk, m_pButtonCancel, m_byListButtons, rcBox.left, rcBox.right,
                           rcBox.top + rcBox.bottom - TEXT_DIALOG_BUTTON_Y);
}

// 0x643E50
void CIFMessageBox::ConfigureTextDialog(LWString strText, LWString strTitleKey, BYTE byListButtons, int cx, int cy)
{
    m_byListButtons = byListButtons;
    SetExtentAlias(cx, cy);
    POINT pos;
    GetPosition(&pos);
    SetText(g_TextStringManager.GetText(strTitleKey)->c_str());
    m_pTextBox->MoveTo(pos.x + 30, pos.y + 65);
    m_pTextBox->SetExtentAlias(cx - TEXT_DIALOG_MARGIN_X, cy - TEXT_DIALOG_MARGIN_Y);
    m_pTextBox->Clear();

    if ( !strText.empty() )
    {
        // SetMessageText also places the buttons (LayoutListMessageBox).
        SetMessageText(strText, (DWORD)-1, 1);
        return;
    }
    SIZE size;
    GetSize(&size);
    // The button row in screen coordinates (the original leaves out the box's y position).
    PlaceTextDialogButtons(m_pButtonOk, m_pButtonCancel, byListButtons, pos.x, size.cx,
                           pos.y + size.cy - TEXT_DIALOG_BUTTON_Y);
}

// --- input box --------------------------------------------------------------------------------------

// 0x641F40
void CIFMessageBox::SetInputBoxLayout(BYTE byType)
{
    m_byInputBoxType = byType;
    RECT rcBox;
    GetRect(&rcBox);   // {x, y, cx, cy}
    int x = rcBox.left;
    int y = rcBox.top;
    SetText(UIText(L"UIIT_STT_INPUT_BOX"));

    wchar_t szBuffer[128];
    switch ( byType )
    {
    case INPUTBOX_STALL_NAME:
    case INPUTBOX_STALL_MESSAGE:
    case INPUTBOX_GUILD_NAME:
    {
        // The prompt, the two frames and the edit in a row; the stall kinds prefill the edit with the
        // current text or the default one.
        CIFWnd* pFrameOuter = m_resource.FindValueByKey(CONTROL_INPUT_FRAME_OUTER, true);
        CIFWnd* pFrameInner = m_resource.FindValueByKey(CONTROL_INPUT_FRAME_INNER, true);
        if ( byType == INPUTBOX_STALL_NAME )
        {
            Place(m_pInputPrompt, x + 27, y + 47, 225, 14);
            m_pInputPrompt->SetText(UIText(L"UIIT_STT_INSERT_STALL_NAME"));
            Place(pFrameOuter, x + 11, y + 68, 257, 25);
            Place(pFrameInner, x + 15, y + 72, 249, 17);
            m_pInputEdit->SetMaxLength(40);
            LWString* pStallName = g_pLocalPlayer->GetStallName();   // "[title]"
            if ( pStallName->size() )
            {
                LWString strTitle = pStallName->substr(1, pStallName->size() - 2);
                m_pInputEdit->SetText(strTitle.c_str());
            }
            else
            {
                swprintf_s(szBuffer, 128, UIText(L"UIIT_STT_STALL_DEFAULT_TITLE"), g_pLocalPlayer->m_strName.c_str());
                m_pInputEdit->SetText(szBuffer);
            }
        }
        else if ( byType == INPUTBOX_STALL_MESSAGE )
        {
            Place(m_pInputPrompt, x, y + 48, 420, 12);
            m_pInputPrompt->SetText(UIText(L"UIIT_STT_INSERT_OWNER_MESSAGE"));
            Place(pFrameOuter, x + 9, y + 66, 400, 28);
            Place(pFrameInner, x + 13, y + 70, 392, 20);
            m_pInputEdit->SetMaxLength(64);
            if ( g_pLocalPlayer->m_strStallMessage.size() )
            {
                m_pInputEdit->SetText(g_pLocalPlayer->m_strStallMessage.c_str());
            }
            else
            {
                swprintf_s(szBuffer, 128, UIText(L"UIIT_STT_STALL_DEFAULT_OWNERMSG"), g_pLocalPlayer->m_strName.c_str());
                m_pInputEdit->SetText(szBuffer);
            }
            Place(m_pInputEdit, x + 16, y + 68, 386, 20);
            m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
            m_pButtonOk->MoveTo(x + 128, y + 104);
            m_pButtonCancel->MoveTo(x + 216, y + 104);
            break;
        }
        else
        {
            Place(m_pInputPrompt, x + 27, y + 47, 225, 14);
            m_pInputPrompt->SetText(UIText(L"UIIT_MSG_GUILD_NAME_INPUT"));
            Place(pFrameOuter, x + 11, y + 68, 260, 28);
            Place(pFrameInner, x + 15, y + 72, 252, 20);
            m_pInputEdit->SetMaxLength(12);
            m_pInputEdit->SetText(s_emptyWide);
        }
        Place(m_pInputEdit, x + 18, y + 70, 243, 20);
        m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
        m_pButtonOk->MoveTo(x + 55, y + 104);
        m_pButtonCancel->MoveTo(x + 143, y + 104);
        break;
    }

    case INPUTBOX_GUILD_NAME_GRANT:
    {
        // The nickname of the guild member "UserName"; the answer goes to the interface's window 176.
        SetExtentAlias(360, 170);
        Place(m_pInputPrompt, x + 67, y + 57, 225, 14);
        SGuildMember* pMember = g_charDependentData.FindGuildMember((DWORD)GetParam("UserName"));
        swprintf_s(szBuffer, 128, UIText(L"UIIT_MSG_GUILD_NAME_GRANT_INPUT"), pMember->strName.c_str());
        m_pInputPrompt->SetText(szBuffer);
        Place(m_resource.FindValueByKey(CONTROL_INPUT_FRAME_OUTER, true), x + 51, y + 78, 260, 28);
        Place(m_resource.FindValueByKey(CONTROL_INPUT_FRAME_INNER, true), x + 55, y + 82, 252, 20);
        m_pInputEdit->SetMaxLength(12);
        m_pInputEdit->SetText(s_emptyWide);
        Place(m_pInputEdit, x + 58, y + 82, 243, 20);
        m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
        m_pButtonOk->MoveTo(x + 95, y + 124);
        m_pButtonCancel->MoveTo(x + 183, y + 124);
        m_pNotifyTarget = g_pCGInterface->GetCommunityWnd();
        break;
    }

    case INPUTBOX_FRIEND_NAME:
    case INPUTBOX_MENTOR_ID:
    case INPUTBOX_PET_NAME:
    case INPUTBOX_BLOCK_ENTRY:
    {
        // A one-line centred prompt in the prompt colour (not for the mentor id); the edit gets the
        // keyboard focus.
        CIFWnd* pFrameOuter = m_resource.FindValueByKey(CONTROL_INPUT_FRAME_OUTER, true);
        CIFWnd* pFrameInner = m_resource.FindValueByKey(CONTROL_INPUT_FRAME_INNER, true);
        if ( byType == INPUTBOX_MENTOR_ID )
        {
            SetExtentAlias(360, 151);
            Place(m_pInputPrompt, x + 7, y + 49, 344, 16);
            m_pInputPrompt->SetLayoutValue1(1);
            m_pInputPrompt->SetText(UIText(L"UIIT_MSG_MRECOM_INPUTID"));
            Place(pFrameOuter, x + 102, y + 73, 160, 25);
            Place(pFrameInner, x + 106, y + 77, 152, 17);
            m_pInputEdit->SetText(s_emptyWide);
            Place(m_pInputEdit, x + 122, y + 76, 132, 20);
            m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
            m_pButtonOk->MoveTo(x + 102, y + 114);
            m_pButtonCancel->MoveTo(x + 185, y + 114);
            m_pInputEdit->SetFocusWindow();
            break;
        }
        if ( byType == INPUTBOX_PET_NAME )
        {
            SetExtentAlias(306, 151);
            Place(m_pInputPrompt, x + 16, y + 49, 275, 11);
        }
        else
        {
            Place(m_pInputPrompt, x + 1, y + 49, 305, 12);
        }
        m_pInputPrompt->SetLayoutValue1(1);
        m_pInputPrompt->m_fontTexture.SetAllColorSlots(PROMPT_TEXT_COLOR);
        const wchar_t* pszPromptKey = L"UIIT_MSG_FRIEND_IDINPUT";
        if ( byType == INPUTBOX_PET_NAME )
            pszPromptKey = L"UIIT_STT_COSPET_MAKENAME";
        else if ( byType == INPUTBOX_BLOCK_ENTRY )
            pszPromptKey = L"UIIT_STT_BLOCKMAN_ENTRY_WND";
        m_pInputPrompt->SetText(UIText(pszPromptKey));
        Place(pFrameOuter, x + 12, y + 71, 281, 25);
        Place(pFrameInner, x + 16, y + 75, 273, 17);
        if ( byType == INPUTBOX_PET_NAME )
        {
            m_pInputEdit->SetMaxLength(12);
            m_pInputEdit->SetText(s_emptyWide);
            Place(m_pInputEdit, x + 24, y + 78, 245, 16);
        }
        else
        {
            if ( byType == INPUTBOX_BLOCK_ENTRY )
                m_pInputEdit->SetMaxLength(13);
            m_pInputEdit->SetText(s_emptyWide);
            Place(m_pInputEdit, x + 19, y + 73, 266, 20);
        }
        m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
        m_pButtonOk->MoveTo(x + 72, y + 114);
        m_pButtonCancel->MoveTo(x + 160, y + 114);
        m_pInputEdit->SetFocusWindow();
        break;
    }

    case INPUTBOX_TAX_CHANGE:
    {
        // The tax-modify layout: the fortress name and the two tax rates.
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        LMap<DWORD, SSiegeFortressRecord*>::Type* pFortresses = g_GlobalDataManager.GetSiegeFortressMap();
        if ( pFortresses->find(m_request.dwSenderId) != pFortresses->end() )
        {
            LWString strFortress = g_GlobalDataManager.GetSiegeFortressName(m_request.dwSenderId);
            swprintf_s(szBuffer, 128, UIText(L"UIIT_MSG_FORT_MANAGER_TAXCHANGE_WINDOW1"), strFortress.c_str());
            m_apInfoLabel[0]->SetText(szBuffer);
        }
        swprintf_s(szBuffer, 128, UIText(L"UIIT_MSG_FORT_MANAGER_TAXCHANGE_WINDOW2"), (int)(short)m_request.wField0C);
        m_apInfoLabel[1]->SetText(szBuffer);
        swprintf_s(szBuffer, 128, UIText(L"UIIT_MSG_FORT_MANAGER_TAXCHANGE_WINDOW3"), (int)(short)m_request.wField0E);
        m_apInfoLabel[2]->SetText(szBuffer);
        break;
    }

    case INPUTBOX_TAX_LEVY:
        // A number up to the request's value.
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC);
        m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
        m_pInputEdit->SetClampToMin(0);
        m_pInputEdit->SetClampToMax(1);
        m_pInputEdit->SetFocusWindow();
        m_pInputEdit->SetMaxNumber(m_request.nValue18);
        break;

    case INPUTBOX_MAKE_ITEM:
    case INPUTBOX_MAKE_ITEM_CANCEL:
    {
        // The item name in the first line; a count of 0..20 to make, or of up to 512 to cancel.
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(m_dwItemRefId);
        const LWString* pItemName = g_TextStringManager.GetText(pItem->strNameStrID);
        swprintf_s(szBuffer, 128, UIText(byType == INPUTBOX_MAKE_ITEM ? L"UIIT_MSG_FORT_SMITH_PRODUCT_WINDOW"
                                                                      : L"UIIT_MSG_FORT_SMITH_PRODUCT_CANCEL_WINDOW"),
                   pItemName->c_str());
        m_apInfoLabel[0]->SetText(szBuffer);
        if ( byType == INPUTBOX_MAKE_ITEM )
        {
            m_pInputEdit->SetEditStyle(CIFEdit::EDIT_STYLE_NUMERIC);
            m_pInputEdit->SetText(s_szZero);
            m_pInputEdit->SetLayoutValue1(2);
            m_pInputEdit->SetMaxLength(3);
            m_pInputEdit->SetClampToMin(0);
            m_pInputEdit->SetClampToMax(1);
            m_pInputEdit->SetMaxNumber(20);
            m_pInputEdit->SetFocusWindow();
        }
        else
        {
            m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NUMERIC);
            m_pInputEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
            m_pInputEdit->SetClampToMin(0);
            m_pInputEdit->SetClampToMax(1);
            m_pInputEdit->SetMaxNumber(0x200);
        }
        break;
    }

    default:
        break;
    }

    // Every kind: the insert-msg edit (child 15) takes the focus, its text selected.
    CIFEdit* pEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_INPUT_EDIT, true));
    if ( pEdit )
    {
        pEdit->AddEditStyle(CIFEdit::EDIT_STYLE_NOTIFY_KEYS);
        pEdit->SetFocusWindow();
        if ( wcslen(pEdit->m_textString.c_str()) )
            pEdit->SetHighlighted(1);
    }
}

// --- store questions --------------------------------------------------------------------------------

// 0x63EA80
void CIFMessageBox::SetMessageType(int nType)
{
    POINT pos;
    GetPosition(&pos);
    m_nTotalMode = nType;
    m_pStoreCaption->SetVisible(1);
    m_pTotalCaption->SetVisible(1);
    if ( m_pSecondEdit )
        m_pSecondEdit->SetVisible(0);

    switch ( nType )
    {
    case STOREMSG_BUY:
    case STOREMSG_CONFIRM:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_pButtonOk->SetText(UIText(nType == STOREMSG_BUY ? L"UIIT_STT_BUY" : L"UIIT_CTL_CONFIRM"));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        m_pStoreMessage->SetVisible(0);
        break;

    case STOREMSG_SELL:
        SetExtentAlias(327, 175);
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_pButtonOk->SetText(UIText(L"UIIT_STT_SELL"));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        break;

    case STOREMSG_REBUY:
        SetExtentAlias(327, 175);
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        m_pButtonOk->SetText(UIText(L"UIIT_STT_RE_BUY_OBJECT"));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        m_resource.FindValueByKey(CONTROL_STORE_CTL81, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_STORE_CTL82, true)->SetVisible(0);
        m_pQuantityEdit->AddEditStyle(CIFEdit::EDIT_STYLE_READ_ONLY | CIFEdit::EDIT_STYLE_NUMERIC);
        break;

    case STOREMSG_DEPOSIT:
    case STOREMSG_DEPOSIT2:
    case STOREMSG_WITHDRAW:
    case STOREMSG_WITHDRAW2:
    {
        bool bDeposit = nType == STOREMSG_DEPOSIT || nType == STOREMSG_DEPOSIT2;
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(327, 175);
        m_resource.FindValueByKey(CONTROL_STORE_CTL81, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_STORE_CTL82, true)->SetVisible(0);
        m_pQuantityEdit->AddEditStyle(CIFEdit::EDIT_STYLE_READ_ONLY | CIFEdit::EDIT_STYLE_NUMERIC);
        m_pButtonOk->SetText(UIText(bDeposit ? L"UIIT_STT_DEPOSIT" : L"UIIT_STT_WITHDRAW"));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        if ( !bDeposit )
        {
            m_pTotalCaption->SetVisible(0);
            m_pStoreCaption->SetVisible(0);
        }
        break;
    }

    case STOREMSG_DEPOSIT_MONEY:
    case STOREMSG_DEPOSIT_MONEY2:
    case STOREMSG_WITHDRAW_MONEY:
    case STOREMSG_WITHDRAW_MONEY2:
    case STOREMSG_AMOUNT_MONEY:
    case STOREMSG_AMOUNT_MONEY2:
    {
        // An amount of gold: the money icon, the caption, the quantity edit without its frame image.
        const char*    pszIcon = s_szMoneyIcon;
        const wchar_t* pszCaptionKey = L"UIIT_STT_AMOUNT_MONEY";
        const wchar_t* pszOkKey = L"UIIT_CTL_CONFIRM";
        if ( nType == STOREMSG_DEPOSIT_MONEY || nType == STOREMSG_DEPOSIT_MONEY2 )
        {
            pszCaptionKey = L"UIIT_STT_DEPOSITMONEY";
            pszOkKey = L"UIIT_STT_DEPOSIT";
        }
        else if ( nType == STOREMSG_WITHDRAW_MONEY || nType == STOREMSG_WITHDRAW_MONEY2 )
        {
            pszCaptionKey = L"UIIT_STT_WITHDRAWMONEY";
            pszOkKey = L"UIIT_STT_WITHDRAW";
        }
        else
        {
            pszIcon = s_szGoldIcon;
        }
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetImage(m_pStoreIcon, pszIcon);
        m_pStoreCaption->SetText(UIText(pszCaptionKey));
        m_pButtonOk->SetText(UIText(pszOkKey));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        SetImage(m_pQuantityEdit, s_szNoImage);
        Place(m_pQuantityEdit, pos.x + 121, pos.y + 66, 121, 24);
        m_pTotalCaption->SetVisible(0);
        m_pStoreMessage->SetVisible(0);
        if ( nType != STOREMSG_AMOUNT_MONEY )
            m_pTotalLabel->SetVisible(0);
        break;
    }

    case STOREMSG_STALL_REGISTER:
    case STOREMSG_STALL_BUY:
        // The second edit (the price) is shown.
        if ( nType == STOREMSG_STALL_REGISTER )
        {
            SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
            m_pButtonOk->SetText(UIText(L"UIIT_CTL_STALL_REGISTER"));
        }
        else
        {
            SetText(UIText(L"UIIT_STT_AGREEMENT_BOX"));
            m_pButtonOk->SetText(UIText(L"UIIT_STT_BUY"));
        }
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        m_pStoreMessage->SetVisible(0);
        m_pSecondEdit->SetVisible(1);
        m_pTotalLabel->SetVisible(0);
        break;

    case STOREMSG_SILKMALL_BUY:
        SetText(UIText(L"UIIT_STT_SILKMALL_BUY_CONFIRM"));
        m_pButtonOk->SetText(UIText(L"UIIT_STT_BUY"));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        m_pCurrencyLabel->SetText(UIText(L"UIIT_STT_ROLL_OF_CLOTH"));
        m_pStoreMessage->SetVisible(0);
        break;

    case STOREMSG_SILKMALL_WISH:
    {
        // The question in a new CIFPML text.
        SetText(UIText(L"UIIT_STT_SILKMALL_DO_ZZIM"));
        SetExtentAlias(300, 203);
        m_pButtonOk->MoveTo(pos.x + 72, pos.y + 167);
        m_pButtonCancel->MoveTo(pos.x + 152, pos.y + 167);
        m_pButtonOk->SetText(UIText(L"UIIT_STT_SILKMALL_ZZIM"));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        m_pCurrencyLabel->SetText(UIText(L"UIIT_STT_ROLL_OF_CLOTH"));
        if ( m_pExtraText )
            CGWnd::DestroyWnd(m_pExtraText);
        m_pExtraText = NULL;
        RECT rcText = { 0, 0, 263, 55 };   // {x, y, cx, cy}
        m_pExtraText = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFPMLRuntimeClass, &rcText,
                                                             CONTROL_EXTRA_TEXT, 0));
        m_pExtraText->MoveTo(pos.x + 19, pos.y + 107);
        m_pExtraText->SetLayoutValue1(0);
        m_pExtraText->SetText(UIText(L"UIIT_MSG_SILKMALL_ZZIM_CONFIRM"));
        break;
    }

    case STOREMSG_SILKMALL_WISH_DEL:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        SetExtentAlias(300, 183);
        m_pButtonOk->MoveTo(pos.x + 72, pos.y + 147);
        m_pButtonCancel->MoveTo(pos.x + 152, pos.y + 147);
        m_pButtonOk->SetText(UIText(L"UIIT_STT_SILKMALL_DEL"));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        m_pCurrencyLabel->SetText(UIText(L"UIIT_STT_ROLL_OF_CLOTH"));
        Place(m_pStoreMessage, pos.x + 19, pos.y + 100, 263, 55);
        m_pStoreMessage->SetLayoutValue1(0);
        m_pStoreMessage->SetText(UIText(L"UIIT_MSG_SILKMALL_ZZIM_DELITE"));
        break;

    case STOREMSG_SILKMALL_LUMP_BUY:
        // The total of the wish list in one line.
        SetText(UIText(L"UIIT_STT_SILKMALL_ZZIM_LUMP_BUY"));
        SetExtentAlias(300, 150);
        m_pButtonOk->MoveTo(pos.x + 70, pos.y + 116);
        m_pButtonCancel->MoveTo(pos.x + 150, pos.y + 116);
        m_pButtonOk->SetText(UIText(L"UIIT_STT_BUY"));
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        Place(m_pTotalCaption, pos.x + 91, pos.y + 74, 50, 14);
        m_pTotalCaption->SetText(UIText(L"UIIT_MSG_QUESTION_SILKMALL_ZZIM_LUMP_BUY_TOTAL"));
        Place(m_pCurrencyLabel, pos.x + 183, pos.y + 74, 26, 14);
        m_pCurrencyLabel->SetText(UIText(L"UIIT_STT_ROLL_OF_CLOTH"));
        Place(m_pStoreMessage, pos.x + 12, pos.y + 49, 276, 14);
        m_pStoreMessage->SetText(UIText(L"UIIT_MSG_QUESTION_SILKMALL_ZZIM_LUMP_BUY"));
        if ( m_bShowMaximum )
        {
            m_pMaximumEdit->SetVisible(1);
            m_pMaximumUnit->SetVisible(1);
            m_pMaximumCaption->SetVisible(1);
        }
        m_pQuantityEdit->SetVisible(0);
        m_pQuantityFrame->SetVisible(0);
        m_pStoreCaption->SetVisible(0);
        m_pStoreIcon->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_STORE_CTL10, true)->SetVisible(0);
        break;

    case STOREMSG_AVATAR_LUMP_BUY:
    {
        // One row per priced item (name, price), the total below the rows; the box grows with them.
        SetText(UIText(L"UIIT_STT_SILKMALL_PUT_ON_CLOSE_BUY"));
        Place(m_pStoreMessage, pos.x + 12, pos.y + 49, 276, 14);
        m_pStoreMessage->SetText(UIText(L"UIIT_MSG_AVATAR_SILKMALL_LUMP_BUY"));
        wchar_t szBuffer[256];
        for ( int nRow = 0; nRow < m_nRowCount; ++nRow )
        {
            if ( !m_anRowPrice[nRow] )
                continue;
            swprintf_s(szBuffer, 256, L"%s", m_awstrRowTexts[nRow].c_str());
            m_apRowName[nRow]->SetText(szBuffer);
            m_apRowName[nRow]->SetVisible(1);
            // The 64-bit price, then the currency (the original passes the 64-bit price to "%d %s",
            // so the currency text is read from the price's high dword).
            swprintf_s(szBuffer, 256, L"%I64d %s", m_anRowPrice[nRow], UIText(L"UIIT_STT_ROLL_OF_CLOTH"));
            m_apRowValue[nRow]->SetText(szBuffer);
            m_apRowValue[nRow]->SetVisible(1);
        }

        // The row after the last one is the anchor; with LIST_ROW_COUNT rows it is one row step
        // (16) below the last row (the original indexes past m_apRowName).
        POINT ptRow;
        if ( m_nRowCount < LIST_ROW_COUNT )
        {
            m_apRowName[m_nRowCount]->GetPosition(&ptRow);
        }
        else
        {
            m_apRowName[LIST_ROW_COUNT - 1]->GetPosition(&ptRow);
            ptRow.y += 16;
        }
        POINT ptBox;
        GetPosition(&ptBox);
        SetExtentAlias(300, ptRow.y - ptBox.y + 100);

        Place(m_pTotalCaption, pos.x + 121, ptRow.y + 4, 50, 14);
        m_pTotalCaption->SetText(UIText(L"UIIT_MSG_QUESTION_SILKMALL_ZZIM_LUMP_BUY_TOTAL"));
        m_pTotalCaption->SetLayoutValue1(2);
        m_pTotalLabel->MoveTo(pos.x + 176, ptRow.y + 4);
        m_pTotalLabel->SetLayoutValue1(2);
        m_pTotalLabel->SetExtentAlias(28, 14);
        m_pTotalLabel->m_fontTexture.SetAllColorSlots(TOTAL_TEXT_COLOR);
        Place(m_pCurrencyLabel, pos.x + 218, ptRow.y + 4, 26, 14);
        m_pCurrencyLabel->SetText(UIText(L"UIIT_STT_ROLL_OF_CLOTH"));
        m_pButtonOk->MoveTo(pos.x + 70, ptRow.y + 50);
        m_pButtonOk->SetText(UIText(L"UIIT_STT_BUY"));
        m_pButtonCancel->MoveTo(pos.x + 150, ptRow.y + 50);
        m_pButtonCancel->SetText(UIText(L"UIIT_CTL_CANCEL"));
        if ( m_bShowMaximum )
        {
            m_pMaximumEdit->MoveTo(pos.x + 110, ptRow.y + 22);
            m_pMaximumEdit->SetVisible(1);
            m_pMaximumUnit->MoveTo(pos.x + 185, ptRow.y + 22);
            m_pMaximumUnit->SetVisible(1);
            m_pMaximumCaption->MoveTo(pos.x + 65, ptRow.y + 22);
            m_pMaximumCaption->SetVisible(1);
        }
        m_pQuantityEdit->SetVisible(0);
        m_pQuantityFrame->SetVisible(0);
        m_pStoreCaption->SetVisible(0);
        m_pStoreIcon->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_STORE_CTL10, true)->SetVisible(0);
        break;
    }

    default:
        SetText(UIText(L"UIIT_STT_CONFIRM_BOX"));
        break;
    }
}

// 0x640F10
void CIFMessageBox::OnConfirmPointClicked()
{
    ShowConfirmPoint(1);
}

// 0x63BFA0
void CIFMessageBox::OnExtraTextClicked()
{
}

// 0x63BFB0
void CIFMessageBox::OnControl301Clicked()
{
}
