#include "CNIFOpenMarketRegistrationCancelMsgBox.h"
#include "CNIFDragableArea.h"                   // g_CNIFDragableAreaRuntimeClass (0x0115E0B0)
#include "CNIFOpenMarket.h"
#include "CNIFOpenMarketRegistrationWnd.h"
#include "CNIFStatic.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8E50 (registered at 0xD68D70): "CNIFOpenMarketRegistrationCancelMsgBox", sizeof 0x7AC, base CNIFFrame.
SGWndRuntimeClass g_CNIFOpenMarketRegistrationCancelMsgBoxRuntimeClass("CNIFOpenMarketRegistrationCancelMsgBox",
                                                                       CNIFOpenMarketRegistrationCancelMsgBox::CreateObject,
                                                                       CNIFOpenMarketRegistrationCancelMsgBox::DestroyObject,
                                                                       &g_CNIFFrameRuntimeClass,
                                                                       sizeof(CNIFOpenMarketRegistrationCancelMsgBox), 0);

// 0xD94BC8: the CNIFOpenMarketRegistrationCancelMsgBox message map, walked by
// CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFOpenMarketRegistrationCancelMsgBox, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFOpenMarketRegistrationCancelMsgBox::OnBindControls)    // 0x5DCCE0
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFOpenMarketRegistrationCancelMsgBox::OnKeyDown)   // 0x5DF640
    MSGMAP_ENTRY(0x1, 0x0, 23, 23, MSGSIG_V, CNIFOpenMarketRegistrationCancelMsgBox::OnConfirmClicked)                 // 0x5DF510
    MSGMAP_ENTRY(0x1, 0x0, 24, 24, MSGSIG_V, CNIFOpenMarketRegistrationCancelMsgBox::OnCancelClicked)                  // 0x5DCD60
END_MSGMAP()


namespace
{
    const DWORD NIF_OPEN_MARKET_WND = 190;
    const int   VK_RETURN_KEY       = 13;
}

// 0x5DCC70
CNIFOpenMarketRegistrationCancelMsgBox::CNIFOpenMarketRegistrationCancelMsgBox()   // : CNIFFrame() (0x473600)
{
    m_adwReserved79C[0] = 0;
    m_adwReserved79C[1] = 0;
    m_adwReserved79C[2] = 0;
    m_adwReserved79C[3] = 0;
}

// 0x5DCCC0: ~CNIFFrame - implicit.
CNIFOpenMarketRegistrationCancelMsgBox::~CNIFOpenMarketRegistrationCancelMsgBox()
{
}

// 0x5DDAE0
CNIFOpenMarketRegistrationCancelMsgBox* CNIFOpenMarketRegistrationCancelMsgBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFOpenMarketRegistrationCancelMsgBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFOpenMarketRegistrationCancelMsgBox();
}

// 0x5DC960
void CNIFOpenMarketRegistrationCancelMsgBox::DestroyObject(CNIFOpenMarketRegistrationCancelMsgBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFOpenMarketRegistrationCancelMsgBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5DCCB0)
void* CNIFOpenMarketRegistrationCancelMsgBox::GetClassMetadataAddress()
{
    return &g_CNIFOpenMarketRegistrationCancelMsgBoxRuntimeClass;
}

// slot 1 (0x5DDAD0): the dword at record+0x0C (0xEE8E5C).
INT_PTR CNIFOpenMarketRegistrationCancelMsgBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFOpenMarketRegistrationCancelMsgBoxRuntimeClass.pParent;
}

// slot 3 (0x5DCC60)
void* CNIFOpenMarketRegistrationCancelMsgBox::GetSharedDispatchMetadata()
{
    return &g_CNIFOpenMarketRegistrationCancelMsgBoxMessageMap;
}

// slot 43 (0x5DCD50)
char CNIFOpenMarketRegistrationCancelMsgBox::CloseWindow()
{
    SetVisible(0);
    return 1;
}

// 0x5DCCE0
int CNIFOpenMarketRegistrationCancelMsgBox::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pMessage = static_cast<CNIFStatic*>(FindChildById(CONTROL_MESSAGE));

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

// 0x5DF640
int CNIFOpenMarketRegistrationCancelMsgBox::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_RETURN_KEY )
        return 0;
    OnConfirmClicked();
    return 1;
}

// 0x5DF510
void CNIFOpenMarketRegistrationCancelMsgBox::OnConfirmClicked()
{
    CNIFOpenMarket* pMarket = static_cast<CNIFOpenMarket*>(g_NInterfaceResource.GetInterface(NIF_OPEN_MARKET_WND));
    pMarket->m_pRegistrationWnd->ExecuteEnterCancelAction(m_byMode);
    g_NInterfaceResource.RemoveInterface(NIF_CANCEL_BOX);
}

// 0x5DCD60
void CNIFOpenMarketRegistrationCancelMsgBox::OnCancelClicked()
{
    CloseWindow();
}

// 0x5DED80
void CNIFOpenMarketRegistrationCancelMsgBox::SetMode(BYTE byMode, LWString strItemName)
{
    wchar_t szText[512];
    switch ( byMode )
    {
    case MODE_CANCEL_ALL_WAITING:
        m_pMessage->SetText(g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_TEMP_ENTER_CANCEL_ALL")->c_str());
        m_byMode = MODE_CANCEL_ALL_WAITING;
        break;
    case MODE_CANCEL_ALL_ENTERED:
        m_pMessage->SetText(g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_ENTER_CANCEL_ALL")->c_str());
        m_byMode = MODE_CANCEL_ALL_ENTERED;
        break;
    case MODE_CANCEL_ENTERED:
        swprintf_s(szText, 512, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_ENTER_CANCEL")->c_str(),
                   strItemName.c_str());
        m_pMessage->SetText(szText);
        m_byMode = MODE_CANCEL_ENTERED;
        break;
    case MODE_CANCEL_WAITING:
        swprintf_s(szText, 512, g_TextStringManager.GetText(L"UIIT_STT_OPEN_MARKET_TEMP_ENTER_CANCEL")->c_str(),
                   strItemName.c_str());
        m_pMessage->SetText(szText);
        m_byMode = MODE_CANCEL_WAITING;
        break;
    }
}
