#include "CIFNewItemSlotPopupWnd.h"
#include "CIFNewItemMallShopItemSlot.h"
#include "CIFButton.h"
#include "CControler.h"                         // g_pControler (the cursor)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC6E8 (registered at 0xD73080): "CIFNewItemSlotPopupWnd", sizeof 0x7C8, base CIFFrame.
SGWndRuntimeClass g_CIFNewItemSlotPopupWndRuntimeClass("CIFNewItemSlotPopupWnd", CIFNewItemSlotPopupWnd::CreateObject,
                                                       CIFNewItemSlotPopupWnd::DestroyObject, &g_CIFFrameRuntimeClass,
                                                       sizeof(CIFNewItemSlotPopupWnd), 0);

// 0xDCD1CC: the CIFNewItemSlotPopupWnd message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFNewItemSlotPopupWnd, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFNewItemSlotPopupWnd::OnPreviewClicked)   // 0x7E65E0
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFNewItemSlotPopupWnd::OnBuyClicked)       // 0x7E65F0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFNewItemSlotPopupWnd::OnInfoClicked)      // 0x7E6600
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFNewItemSlotPopupWnd::OnBasketClicked)    // 0x7E6610
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifnewitemslotpopupwnd.txt";
    const char* const s_szTilePicture = "interface\\mall\\mall_item_wnd.ddj";
}

// 0x7E6560
CIFNewItemSlotPopupWnd::CIFNewItemSlotPopupWnd()   // : CIFFrame() (0x8151E0)
    : m_pSourceSlot(NULL)
    , m_pPrevSourceSlot(NULL)
    , m_pPreviewButton(NULL)
    , m_pBuyButton(NULL)
    , m_pInfoButton(NULL)
    , m_pBasketButton(NULL)
{
}

// 0x7E65C0 (scalar deleting 0x7E66C0): ~CIFFrame (0x815210).
CIFNewItemSlotPopupWnd::~CIFNewItemSlotPopupWnd()
{
}

// 0x7E6650
CIFNewItemSlotPopupWnd* CIFNewItemSlotPopupWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemSlotPopupWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemSlotPopupWnd();
}

// 0x7E6530
void CIFNewItemSlotPopupWnd::DestroyObject(CIFNewItemSlotPopupWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemSlotPopupWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7E65B0)
void* CIFNewItemSlotPopupWnd::GetClassMetadataAddress()
{
    return &g_CIFNewItemSlotPopupWndRuntimeClass;
}

// slot 1 (0x7E6640): the dword at record+0x0C (0xEEC6F4).
INT_PTR CIFNewItemSlotPopupWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemSlotPopupWndRuntimeClass.pParent;
}

// slot 3 (0x7E6550)
void* CIFNewItemSlotPopupWnd::GetSharedDispatchMetadata()
{
    return &g_CIFNewItemSlotPopupWndMessageMap;
}

// slot 10 (0x7E66E0)
char CIFNewItemSlotPopupWnd::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPreviewButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_PREVIEW, true));
    m_pPreviewButton->SetEnabled(false);
    m_pBuyButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_BUY, true));
    m_pInfoButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_INFO, true));
    m_pInfoButton->SetEnabled(false);
    m_pBasketButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_BASKET, true));
    return 1;
}

// slot 12 (0x7E6790)
void CIFNewItemSlotPopupWnd::UpdateChildrenAndOrder()
{
    const POINT ptCursor = { g_pControler->m_nMouseX, g_pControler->m_nMouseY };
    RECT rc;
    GetRect(&rc);
    if ( IsPointInRect(&ptCursor, &rc) )
        return;
    m_pSourceSlot->GetRect(&rc);
    if ( IsPointInRect(&ptCursor, &rc) )
        return;
    SetVisible(0);
    m_pInfoButton->SetEnabled(false);
    m_pPreviewButton->SetEnabled(false);
    m_pBuyButton->SetEnabled(false);
    m_pBasketButton->SetText(g_TextStringManager.GetText(L"UIIT_STT_SILKMALL_DO_ZZIM")->c_str());
    m_pSourceSlot->SetPrimaryTextureName(LString(s_szTilePicture), 0, 0);
}

// 0x7E68A0
void CIFNewItemSlotPopupWnd::SetSourceSlot(CIFNewItemMallShopItemSlot* pSlot)
{
    CIFNewItemMallShopItemSlot* pPrevious = m_pPrevSourceSlot;
    m_pSourceSlot = pSlot;
    if ( pPrevious != pSlot && pPrevious )
        pPrevious->SetPrimaryTextureName(LString(s_szTilePicture), 0, 0);
    m_pPrevSourceSlot = m_pSourceSlot;
}

// 0x7E6610
void CIFNewItemSlotPopupWnd::OnBasketClicked()
{
    if ( m_pSourceSlot->m_bBasketMode )
        m_pSourceSlot->ShowRemoveFromBasketDialog();
    else
        m_pSourceSlot->ShowAddToBasketDialog();
}

// 0x7E65E0
void CIFNewItemSlotPopupWnd::OnPreviewClicked()
{
    m_pSourceSlot->PreviewItem();
}

// 0x7E65F0
void CIFNewItemSlotPopupWnd::OnBuyClicked()
{
    m_pSourceSlot->ShowBuyDialog();
}

// 0x7E6600
void CIFNewItemSlotPopupWnd::OnInfoClicked()
{
    m_pSourceSlot->ShowPackageInformation();
}
