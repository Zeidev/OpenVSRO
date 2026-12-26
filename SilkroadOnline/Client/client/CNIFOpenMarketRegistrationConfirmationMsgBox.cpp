#include "CNIFOpenMarketRegistrationConfirmationMsgBox.h"
#include "CNIFOpenMarket.h"
#include "CNIFOpenMarketRegistrationWnd.h"
#include "CNIFStatic.h"
#include "CNIFCheckBox.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8E70 (registered at 0xD68E40): "CNIFOpenMarketRegistrationConfirmationMsgBox", sizeof 0x7B8,
// base CNIFFrame.
SGWndRuntimeClass g_CNIFOpenMarketRegistrationConfirmationMsgBoxRuntimeClass("CNIFOpenMarketRegistrationConfirmationMsgBox",
                                                                             CNIFOpenMarketRegistrationConfirmationMsgBox::CreateObject,
                                                                             CNIFOpenMarketRegistrationConfirmationMsgBox::DestroyObject,
                                                                             &g_CNIFFrameRuntimeClass,
                                                                             sizeof(CNIFOpenMarketRegistrationConfirmationMsgBox), 0);

// 0xD94BD0: the CNIFOpenMarketRegistrationConfirmationMsgBox message map, walked by
// CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketRegistrationConfirmationMsgBox, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketRegistrationConfirmationMsgBox::OnBindControls)    // 0x5DCDF0
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFOpenMarketRegistrationConfirmationMsgBox::OnKeyDown)   // 0x5E4160
    MSGMAP_ENTRY(0x1, 0x0, 23, 23, MSGSIG_V, CNIFOpenMarketRegistrationConfirmationMsgBox::OnConfirmClicked)                 // 0x5E3DB0
    MSGMAP_ENTRY(0x1, 0x0, 24, 24, MSGSIG_V, CNIFOpenMarketRegistrationConfirmationMsgBox::OnCancelClicked)                  // 0x5DCEB0
END_MSGMAP()

// 0x0115E0B0: the CNIFDragableArea runtime-class record (unported).
extern SGWndRuntimeClass g_CNIFDragableAreaRuntimeClass;

namespace
{
    const DWORD NIF_OPEN_MARKET_WND = 190;
    const int   VK_RETURN_KEY       = 13;

    CNIFWnd* ChildWnd(CNIFWnd* pParent, int nControlId)
    {
        return static_cast<CNIFWnd*>(pParent->FindChildById(nControlId));
    }
}

// 0x5DCD80
CNIFOpenMarketRegistrationConfirmationMsgBox::CNIFOpenMarketRegistrationConfirmationMsgBox()   // : CNIFFrame() (0x473600)
{
    m_adwReserved7A8[0] = 0;
    m_adwReserved7A8[1] = 0;
    m_adwReserved7A8[2] = 0;
    m_adwReserved7A8[3] = 0;
}

// 0x5DCDD0: ~CNIFFrame - implicit.
CNIFOpenMarketRegistrationConfirmationMsgBox::~CNIFOpenMarketRegistrationConfirmationMsgBox()
{
}

// 0x5DDB60
CNIFOpenMarketRegistrationConfirmationMsgBox* CNIFOpenMarketRegistrationConfirmationMsgBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketRegistrationConfirmationMsgBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketRegistrationConfirmationMsgBox();
}

// 0x5DC980
void CNIFOpenMarketRegistrationConfirmationMsgBox::DestroyObject(CNIFOpenMarketRegistrationConfirmationMsgBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketRegistrationConfirmationMsgBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5DCDC0)
void* CNIFOpenMarketRegistrationConfirmationMsgBox::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketRegistrationConfirmationMsgBoxRuntimeClass;
}

// slot 1 (0x5DDB50): the dword at record+0x0C (0xEE8E7C).
INT_PTR CNIFOpenMarketRegistrationConfirmationMsgBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketRegistrationConfirmationMsgBoxRuntimeClass.pParent;
}

// slot 3 (0x5DCD70)
void* CNIFOpenMarketRegistrationConfirmationMsgBox::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketRegistrationConfirmationMsgBoxMessageMap;
}

// slot 43 (0x5DCEA0)
char CNIFOpenMarketRegistrationConfirmationMsgBox::CloseWindow()
{
    SetVisible(0);
    return 1;
}

// 0x5DCDF0
int CNIFOpenMarketRegistrationConfirmationMsgBox::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pControl25     = ChildWnd(this, 25);
    m_pFeeText       = static_cast<CNIFStatic*>(ChildWnd(this, 26));
    m_pControl27     = ChildWnd(this, 27);
    m_pWarningText   = static_cast<CNIFStatic*>(ChildWnd(this, 28));
    m_pControl29     = ChildWnd(this, 29);
    m_pAgreeCheckBox = static_cast<CNIFCheckBox*>(ChildWnd(this, 30));

    // The drag area covers the top 30 pixels ({0, 0, cx, 30}); the same rectangle is its content margins.
    RECT rc;
    GetRect(&rc);
    rc.left = 0;
    rc.top = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFDragableAreaRuntimeClass, &rc,
                                                         CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetContentMargins(&rc);
    return 1;
}

// 0x5E4160
int CNIFOpenMarketRegistrationConfirmationMsgBox::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_RETURN_KEY )
        return 0;
    OnConfirmClicked();
    return 1;
}

// 0x5E3DB0
void CNIFOpenMarketRegistrationConfirmationMsgBox::OnConfirmClicked()
{
    if ( m_pAgreeCheckBox->IsChecked() )
    {
        CNIFOpenMarket* pMarket = static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND));
        pMarket->m_pRegistrationWnd->SendRegistrations();
    }
    else
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_CHECKBOX_ERROR")->c_str());
    }
    g_NInterfaceResource.RemoveInterface(NIF_CONFIRM_BOX);
}

// 0x5DCEB0
void CNIFOpenMarketRegistrationConfirmationMsgBox::OnCancelClicked()
{
    CloseWindow();
}

// 0x5DDFF0
void CNIFOpenMarketRegistrationConfirmationMsgBox::ShowEnterMessage(__int64 n64Fee)
{
    wchar_t szText[256];
    swprintf_s(szText, 256, g_TextStringManager.GetText(L"UIIT_MSG_OPEN_MARKET_ENTER")->c_str(), n64Fee);
    m_pFeeText->SetText(szText);
    m_pWarningText->SetText(g_TextStringManager.GetText(L"UIIT_MSG_OPEN_MARKET_WARNING")->c_str());
    m_pAgreeCheckBox->SetChecked(1);
}
