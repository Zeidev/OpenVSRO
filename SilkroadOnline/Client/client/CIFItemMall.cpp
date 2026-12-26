#include "CIFItemMall.h"
#include "CIFItemMallShop.h"
#include "CIFMallEventPopup.h"
#include "CIFSilkRecieveList.h"
#include "CIFSelectableArea.h"
#include "CIFMessageBox.h"
#include "CIFEdit.h"                            // SetMaxNumber / SetClampToMax of the silk-point edit
#include "CIFMainPopup.h"                       // GetEquipment / GetInventory
#include "CIFEquipment.h"                       // GetAvatarSlotItem, m_preview
#include "CIFInventory.h"                       // CountEmptySlots
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CSOItem.h"
#include "CSOPackageItem.h"
#include "CMallItemData.h"
#include "SMallNotifyRecord.h"
#include "CGame.h"                              // g_Game (the media file manager, the media path)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGlobalObj.h"                         // g_GlobalObj
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CGFXMainFrame.h"                      // g_pMainFrame (the current process)
#include "CProcess.h"                           // CProcess::DispatchToHandlers
#include "CD3DApplication.h"                    // g_fBackBufferWidth / g_fBackBufferHeight
#include "CRStateMgr.h"                         // g_RStateMgr
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "IObjRenderer.h"
#include "ICompoundObj.h"
#include "SGFXCamera.h"
#include "StringConvert.h"                      // WideToLString
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefShopGroupData.h"
#include "Data/SPackagePaymentData.h"           // GetPaymentDeviceKinds
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog, BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIFSilkBuyList.h"
#include <d3dx9.h>                              // D3DXVec3Normalize
#include <string.h>                             // memset
#include <stdlib.h>                             // free
#include <wchar.h>                              // wcscmp
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC2E8 (registered at 0xD71F80): "CIFItemMall", sizeof 0x9F0, base CIFMainFrame.
SGWndRuntimeClass g_CIFItemMallRuntimeClass("CIFItemMall", CIFItemMall::CreateObject,
                                            CIFItemMall::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                            sizeof(CIFItemMall), 0);

// 0xDC88E4: the CIFItemMall message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFItemMall, CIFMainFrame)
    MSGMAP_ENTRY(0x809, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFItemMall::OnMessage809)            // 0x7BD650
    MSGMAP_ENTRY(0x1, 0x0, 201, 201, MSGSIG_V, CIFItemMall::OnCategoryClicked)                   // 0x7BD5B0
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CIFItemMall::ShowFeaturedCategory)                    // 0x7BD600
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CIFItemMall::OnExitClicked)                           // 0x7BD620
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CIFItemMall::ResetCharacterPreview)                   // 0x7C09C0
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CIFItemMall::ShowBasketConfirmList)                   // 0x7BF7C0
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CIFItemMall::OnSilkBuyClicked)                        // 0x7BD630
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CIFItemMall::OnSilkReceiveClicked)                    // 0x7BD640
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFItemMall::OnConfirmationResult)   // 0x7C0490
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout     = "resinfo\\ifitemmall.txt";
    const char* const s_szNotifyFile = "event\\mall_notify.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFItemMall.cpp";

    const WORD  kOpItemOperationResult = 0xB034;   // the client-side item operation error {2, WORD text}
    const WORD  kTextMallNoSilk        = 0x1880;
    const WORD  kTextMallNoSlots       = 0x1807;
    const int   kMallKindItemMall      = 12;       // SendBuyItemMallItem handles only this kind
    const int   kSilkDevice            = 1;        // SPackagePaymentData::allPrice[1]: the silk price
    const DWORD kPointDeviceMask       = 0x10;     // device 4: the silk points may pay the package
    const int   kStoreMsgAvatarLumpBuy = CIFMessageBox::STOREMSG_AVATAR_LUMP_BUY;
    const DWORD kPurchaseTimeoutTimer11 = 5000;

    // The texts of the eight tabs.
    const wchar_t* const s_aszCategoryTexts[CIFItemMall::CATEGORY_COUNT] =
    {
        L"UIIT_STT_SILKMALL_CONSUMPTION",
        L"UIIT_STT_SILKMALL_AVATA",
        L"UIIT_STT_SILKMALL_PET",
        L"UIIT_STT_SILKMALL_PREMIUM",
        L"UIIT_STT_SILKMALL_ARCHEMY",
        L"UIIT_STT_SILKMALL_HOT_STORE",
        L"UIIT_STT_SILKMALL_PACKAGE",
        L"UIIT_STT_SILKMALL_SHOPPING_BASKET_LIST",
    };
    // The icon of each tab and the one shown when its shop has nothing to sell (the choice list is
    // never disabled).
    const char* const s_aszCategoryIcons[CIFItemMall::CATEGORY_COUNT] =
    {
        "interface\\mall\\mall_consum_icon.ddj",
        "interface\\mall\\mall_avatar_icon.ddj",
        "interface\\mall\\mall_pet_icon.ddj",
        "interface\\mall\\mall_premium_icon.ddj",
        "interface\\mall\\mall_alchemy_icon.ddj",
        "interface\\mall\\mall_hot_icon.ddj",
        "interface\\mall\\mall_bundle_icon.ddj",
        "interface\\mall\\mall_choicelist_icon.ddj",
    };
    const char* const s_aszCategoryDisabledIcons[CIFItemMall::CATEGORY_COUNT] =
    {
        "interface\\mall\\mall_consum_icon_disable.ddj",
        "interface\\mall\\mall_avatar_icon_disable.ddj",
        "interface\\mall\\mall_pet_icon_disable.ddj",
        "interface\\mall\\mall_premium_icon_disable.ddj",
        "interface\\mall\\mall_alchemy_icon_disable.ddj",
        "interface\\mall\\mall_hot_icon_disable.ddj",
        "interface\\mall\\mall_bundle_icon_disable.ddj",
        NULL,
    };
    // The layout controls of the shop windows, in tab order.
    const int s_anShopControls[CIFItemMall::CATEGORY_COUNT] = { 53, 55, 56, 61, 62, 52, 57, 58 };

    // Post the client-side item operation error wTextId (0xB034) to the current process's handlers.
    void PostItemOperationError(WORD wTextId)
    {
        CMsgStreamBuffer msg(kOpItemOperationResult);
        msg.BeginWrite();
        BYTE byType = 2;
        msg << byType << wTextId;
        msg.BeginRead();
        g_pMainFrame->m_pProcess->DispatchToHandlers(&msg);
    }

    // The silk price of the package a queued mall item sells.
    __int64 GetSilkPrice(CMallItemData* pItem)
    {
        return pItem->GetPackageItem()->GetPackage()->GetPaymentData().allPrice[kSilkDevice];
    }

    // The id of the package a queued mall item sells.
    int GetPackageId(CMallItemData* pItem)
    {
        return pItem->GetPackageItem()->GetPackage()->GetData()->nID;
    }

    // The value of a `Key "value"` line: the text between the next pair of quotes.
    void ReadQuotedText(CStringProcessW* pLine, LWString* pstrOut)
    {
        STRING_SEPARATORS_W quote;
        quote.AddSeparator(L'"');
        pLine->SkipTo(L'"', true);
        pLine->ReadToken(pstrOut, &quote, true, false);
    }

    // The value of a `Key "number"` line.
    int ReadQuotedNumber(CStringProcessW* pLine)
    {
        pLine->SkipTo(L'"', true);
        const int nValue = pLine->ReadInt(NULL, true);
        pLine->SkipTo(L'"', true);
        return nValue;
    }
}

// 0x7BE070
CIFItemMall::CIFItemMall()   // : CIFMainFrame() (0x816F20)
    : m_byCategory(0)
    , m_ppCategoryTabs(NULL)
    , m_ppCategoryIcons(NULL)
    , m_pPreviewArea(NULL)
    , m_pFeaturedPage(NULL)
    , m_pEventPopup(NULL)
    , m_pSilkBuyList(NULL)
    , m_pSilkReceiveList(NULL)
    , m_previewChar(NULL)
    , m_llRemainingPoints(0)
    , m_bPurchasing(0)
    , m_bShowEventFirst(0)
{
    // The buttons, the confirmation box, its flag and the purchase lock are left to OnCreate.
    for ( int i = 0; i < CATEGORY_COUNT; ++i )
        m_apShopWindows[i] = NULL;
}

// 0x7BDDF0 (scalar deleting 0x7BDFD0, CTextBoard thunk 0x7BDEF0): the tab arrays (operator new ->
// free), the two lists and the preview model, then ~CIFMainFrame (0x816F60).
CIFItemMall::~CIFItemMall()
{
    if ( m_ppCategoryTabs )
    {
        free(m_ppCategoryTabs);
        m_ppCategoryTabs = NULL;
    }
    if ( m_ppCategoryIcons )
    {
        free(m_ppCategoryIcons);
        m_ppCategoryIcons = NULL;
    }
}

// 0x7BE180
CIFItemMall* CIFItemMall::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMall));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMall();
}

// 0x7BD010
void CIFItemMall::DestroyObject(CIFItemMall* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMall();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7BDEE0)
void* CIFItemMall::GetClassMetadataAddress()
{
    return &g_CIFItemMallRuntimeClass;
}

// slot 1 (0x7BDF00): the dword at record+0x0C (0xEEC2F4).
INT_PTR CIFItemMall::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallRuntimeClass.pParent;
}

// slot 3 (0x7BD0A0)
void* CIFItemMall::GetSharedDispatchMetadata()
{
    return &g_CIFItemMallMessageMap;
}

// slot 4 (0x7BD0B0)
int CIFItemMall::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int i = 0; i < CATEGORY_COUNT; ++i )
    {
        if ( nId == CONTROL_TAB_BASE + i || nId == CONTROL_TAB_ICON_BASE + i )
            return CONTROL_TAB_BASE;
    }
    return -1;
}

// slot 5 (0x7BD940)
void CIFItemMall::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_PURCHASE )
        return;
    const LWString* pText = g_TextStringManager.GetText(L"UIIT_STT_SILKMALL_FAIL_ITEMBUY_LOGOUT");
    g_pCGInterface->ShowSystemMessageByType(0, pText->c_str());
    g_pCGInterface->StartTimer11(kPurchaseTimeoutTimer11);
    EndPendingTransaction(2);
}

// slot 10 (0x7C09E0)
char CIFItemMall::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("ShopList"), this);
    m_resource.CreateControlsFromLayout(LString("MyInfo"), this);
    m_resource.CreateControlsFromLayout(LString("Trunk"), this);
    for ( int i = 0; i < BUTTON_COUNT; ++i )
        m_apButtons[i] = m_resource.FindValueByKey(CONTROL_HOME + i, true);
    m_pPreviewArea = m_resource.FindValueByKey(CONTROL_PREVIEW, true);
    for ( int i = 0; i < BUTTON_COUNT; ++i )
        m_apButtons[i]->SetShadow(1);
    m_bPurchasing = 0;
    m_pFeaturedPage = m_resource.FindValueByKey(CONTROL_FEATURED, true);
    m_pEventPopup = m_resource.FindValueByKey(CONTROL_EVENT_POPUP, true);
    for ( int i = 0; i < CATEGORY_COUNT; ++i )
        m_apShopWindows[i] = m_resource.FindValueByKey(s_anShopControls[i], true);
    m_pSilkBuyList = m_resource.FindValueByKey(CONTROL_SILK_BUY_LIST, true);
    m_pSilkReceiveList = m_resource.FindValueByKey(CONTROL_SILK_RECEIVE_LIST, true);
    InitializeCharacterPreview();

    // The tabs down the left side, each with its icon; a shop without items disables its tab.
    // operator new maps to the CRT malloc in this build: the destructor frees the arrays with free.
    m_ppCategoryTabs  = (CIFSelectableArea**)::operator new(CATEGORY_COUNT * sizeof(CIFSelectableArea*));
    m_ppCategoryIcons = (CIFSelectableArea**)::operator new(CATEGORY_COUNT * sizeof(CIFSelectableArea*));
    for ( int i = 0; i < CATEGORY_COUNT; ++i )
    {
        RECT rcMargins = { 33, 8, 19, 0 };
        RECT rcTab = { 12, 30 * i + 84, 116, 28 };
        m_ppCategoryTabs[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_BASE + i, 0));
        RECT rcIcon = { 6, 5, 20, 20 };
        m_ppCategoryIcons[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(m_ppCategoryTabs[i], &g_CIFSelectableAreaRuntimeClass, &rcIcon,
                             CONTROL_TAB_ICON_BASE + i, 0));
        CIFSelectableArea* pTab = m_ppCategoryTabs[i];
        CIFSelectableArea* pIcon = m_ppCategoryIcons[i];
        pTab->SetClientMargins(&rcMargins);
        pTab->SetFontOption(0);
        if ( i == CATEGORY_CHOICE_LIST )
            pTab->SetStateTextures(LString("interface\\mall\\mall_tab2_on.ddj"),
                                   LString("interface\\mall\\mall_tab2_off.ddj"), LString(""));
        else
            pTab->SetStateTextures(LString("interface\\mall\\mall_tab_on.ddj"),
                                   LString("interface\\mall\\mall_tab_off.ddj"),
                                   LString("interface\\mall\\mall_tab_disable.ddj"));
        pTab->SetLayoutValue1(1);
        pTab->SetLayoutValue2(0);

        if ( i == CATEGORY_CHOICE_LIST || static_cast<CIFItemMallShop*>(m_apShopWindows[i])->HasShopItems() )
        {
            pIcon->SetStateTextures(LString(s_aszCategoryIcons[i]), LString(s_aszCategoryIcons[i]),
                                    LString(""));
        }
        else
        {
            pTab->SetDisabled(1);
            pIcon->SetStateTextures(LString(s_aszCategoryDisabledIcons[i]),
                                    LString(s_aszCategoryDisabledIcons[i]), LString(""));
            pIcon->SetEnabled(0);
        }
        const LWString strKey(s_aszCategoryTexts[i]);
        pTab->SetText(g_TextStringManager.GetText(strKey)->c_str());
        pTab->SetSelected(0);
        pIcon->SetSelected(0);
    }

    m_dwPendingPurchase = 0;
    m_llRemainingPoints = 0;
    m_bShowEventFirst = 0;
    const LString strNotifyPath = g_Game.m_settings.strMediaPath + s_szNotifyFile;
    SelectCategory(LoadMallNotify(strNotifyPath.c_str()) ? CATEGORY_EVENT : CATEGORY_FEATURED);
    CreateConfirmationWindow();

    // The stock of the item mall shop group, when the stock table lists it.
    CRefShopGroupData* pShopGroup = g_GlobalDataManager.FindItemMallShopGroup();
    if ( g_GlobalDataManager.m_setStockQuantityKey.find(pShopGroup->GetData()->wGroupID)
         != g_GlobalDataManager.m_setStockQuantityKey.end() )
        g_InterfaceNetSender.SendItemMallStockRequest(pShopGroup->GetData()->wGroupID);
    return 1;
}

// slot 12 (0x7BD0F0)
void CIFItemMall::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
    m_previewChar.SetAnimationBlendTime(1, 0.0f);
}

// slot 15 (0x7BFF70)
int CIFItemMall::OnPhaseLast()
{
    // The preview area: child 9's rect inset by 2 / 15 / 2 / 37 pixels, drawn when it lies inside the
    // screen.
    RECT rcArea;   // {x, y, cx, cy}
    m_pPreviewArea->GetRect(&rcArea);
    RECT rcPreview;
    rcPreview.left   = rcArea.left + 2;
    rcPreview.top    = rcArea.top + 15;
    rcPreview.right  = rcArea.right - 2;
    rcPreview.bottom = rcArea.bottom - 37;
    if ( rcPreview.left < 0 || g_fBackBufferWidth < (float)(rcPreview.left + rcPreview.right)
         || rcPreview.top < 0 || g_fBackBufferHeight < (float)(rcPreview.top + rcPreview.bottom) )
        return 0;

    // A grey directional light along +z.
    D3DLIGHT9 light;
    memset(&light, 0, sizeof(light));
    light.Type       = D3DLIGHT_DIRECTIONAL;
    light.Diffuse.r  = 0.7f;
    light.Diffuse.g  = 0.7f;
    light.Diffuse.b  = 0.7f;
    light.Specular.r = 1.0f;
    light.Specular.g = 1.0f;
    light.Specular.b = 1.0f;
    light.Ambient.r  = 0.3f;
    light.Ambient.g  = 0.3f;
    light.Ambient.b  = 0.3f;
    const D3DXVECTOR3 vLight(0.0f, 0.0f, 1.0f);
    D3DXVECTOR3 vDirection;
    D3DXVec3Normalize(&vDirection, &vLight);   // 0x4FA840
    light.Direction = vDirection;
    light.Range     = 10000.0f;

    SetClippedViewport(&rcPreview);
    g_RStateMgr.m_pDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.m_pDevice->SetLight(0, &light);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);

    // A 30 degree camera 40 units in front of (0, 9, 0).
    SGFXCamera camera;
    camera.vLookAt     = D3DXVECTOR3(0.0f, 9.0f, 0.0f);
    camera.fPitch      = 0.0f;
    camera.fYaw        = 0.0f;
    camera.fRoll       = 0.0f;
    camera.fDistance   = 40.0f;
    camera.fFovDegrees = 30.0f;
    camera.UpdateMatrices(TRUE);
    g_pCamera->ApplyCameraTransforms(&camera);
    g_GlobalObj.SetViewProjectionMatrices(&camera.matView, &camera.matProj);

    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
    g_GlobalObj.GetRenderer()->QueueRenderItem(m_previewChar.m_pAnim, NULL);
    g_GlobalObj.GetRenderer()->ResetAlphaTestState();
    g_GlobalObj.GetRenderer()->RenderQueue();
    g_GlobalObj.GetRenderer()->ResetQueue();
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    RestoreFullViewport();
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    return 0;
}

// slot 43 (0x7BD530)
char CIFItemMall::CloseWindow()
{
    if ( m_pConfirmBox && m_pConfirmBox->IsVisible() )
    {
        CreateConfirmationWindow();
        return 1;
    }
    CIFSilkRecieveList* pReceiveList = static_cast<CIFSilkRecieveList*>(GetSilkReceiveList());
    if ( pReceiveList->IsRequestPending() || static_cast<CIFSilkBuyList*>(GetSilkBuyList())->IsRequestPending() )
        pReceiveList->CancelSilkHistoryRequest();
    if ( m_dwPendingPurchase )
        return 0;
    g_pCGInterface->ClearPendingActions();
    return CIFWnd::CloseWindow();
}

// 0x7BD650 (message 0x809)
int CIFItemMall::OnMessage809(int /*wParam*/, int /*lParam*/)
{
    return 1;
}

// 0x7BD5B0 (control 201)
void CIFItemMall::OnCategoryClicked()
{
    const DWORD dwSender = (DWORD)CGWnd::GetMessageSenderId();
    for ( int i = 0; i < CATEGORY_COUNT; ++i )
    {
        if ( dwSender == m_ppCategoryTabs[i]->GetWindowId()
             || dwSender == m_ppCategoryIcons[i]->GetWindowId() )
        {
            SelectCategory((BYTE)i);
            return;
        }
    }
}

// 0x7BD600 (control 3)
void CIFItemMall::ShowFeaturedCategory()
{
    SelectCategory(m_bShowEventFirst ? CATEGORY_EVENT : CATEGORY_FEATURED);
}

// 0x7BD620 (control 8)
char CIFItemMall::OnExitClicked()
{
    return CloseWindow();
}

// 0x7C09C0 (control 5)
void CIFItemMall::ResetCharacterPreview()
{
    ClearPreviewItems();
    ClearPurchaseQueue();
    InitializeCharacterPreview();
}

// 0x7BF7C0 (control 4)
void CIFItemMall::ShowBasketConfirmList()
{
    if ( m_bConfirmBoxShown )
        return;
    m_pConfirmBox->SetNotifyTarget(this);
    RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    m_bConfirmBoxShown = 1;
    m_pConfirmBox->SwitchBoxType(CIFMessageBox::LAYOUT_STORE);

    __int64 llTotal = 0;
    int nRow = 0;
    for ( PurchaseList::iterator it = m_listPurchases.begin(); it != m_listPurchases.end(); ++it, ++nRow )
    {
        CMallItemData* pItem = *it;
        CRefPackageItemData* pPackage = pItem->GetPackageItem()->GetPackage();
        const LWString strName(g_TextStringManager.GetText(pPackage->GetData()->strNameStrID)->c_str());
        const __int64 llPrice = GetSilkPrice(pItem);
        const DWORD dwDeviceMask = pPackage->GetPaymentData().dwDeviceMask;
        GetPaymentDeviceKinds();   // called and dropped (the table's first-use initialisation)
        if ( dwDeviceMask & kPointDeviceMask )
            m_pConfirmBox->m_bShowMaximum = 1;          // inline setter 0x63BC30
        llTotal += llPrice;
        m_pConfirmBox->m_pMaximumEdit->SetClampToMax(1);
        m_pConfirmBox->m_awstrRowTexts[nRow] = strName;   // inline setter 0x63DED0
        m_pConfirmBox->SetRowPrice(nRow, llPrice);
    }
    m_pConfirmBox->SetUserParams((DWORD)llTotal, (DWORD)(llTotal >> 32));
    m_pConfirmBox->m_nRowCount = nRow;                  // inline setter 0x63C260
    m_pConfirmBox->m_pMaximumEdit->SetMaxNumber(llTotal);
    m_pConfirmBox->SetVisible(1);
    m_pConfirmBox->SetMessageType(kStoreMsgAvatarLumpBuy);
}

// 0x7BD630 (control 6)
void CIFItemMall::OnSilkBuyClicked()
{
    SelectCategory(CATEGORY_SILK_BUY);
}

// 0x7BD640 (control 7)
void CIFItemMall::OnSilkReceiveClicked()
{
    SelectCategory(CATEGORY_SILK_RECEIVE);
}

// 0x7C0490 (command 0x8074)
int CIFItemMall::OnConfirmationResult(int /*wParam*/, int lParam)
{
    if ( m_pConfirmBox->m_byLayout != CIFMessageBox::LAYOUT_STORE )   // inline getter 0x63B5D0
        return 1;
    if ( lParam == 1 && m_pConfirmBox->m_nTotalMode == kStoreMsgAvatarLumpBuy )   // inline 0x63BD20
        BeginPurchase();
    CreateConfirmationWindow();
    return 0;
}

// 0x7BD110
void CIFItemMall::SelectCategory(BYTE nCategory)
{
    if ( m_dwPendingPurchase )
        return;
    switch ( nCategory )
    {
    case CATEGORY_FEATURED:
        m_pSilkBuyList->SetVisible(0);
        m_pSilkReceiveList->SetVisible(0);
        m_pEventPopup->SetVisible(0);
        m_pFeaturedPage->SetVisible(1);
        break;
    case CATEGORY_SILK_BUY:
        m_pFeaturedPage->SetVisible(0);
        m_pEventPopup->SetVisible(0);
        m_pSilkReceiveList->SetVisible(0);
        m_pSilkBuyList->SetVisible(1);
        break;
    case CATEGORY_EVENT:
        m_pSilkBuyList->SetVisible(0);
        m_pSilkReceiveList->SetVisible(0);
        m_pFeaturedPage->SetVisible(0);
        m_pEventPopup->SetVisible(1);
        m_bShowEventFirst = 1;
        break;
    default:
        // A shop tab (and CATEGORY_SILK_RECEIVE) shows the silk receive list beside it.
        m_pFeaturedPage->SetVisible(0);
        m_pEventPopup->SetVisible(0);
        m_pSilkBuyList->SetVisible(0);
        m_pSilkReceiveList->SetVisible(1);
        break;
    }
    for ( int i = 0; i < CATEGORY_COUNT; ++i )
    {
        if ( i == nCategory )
        {
            m_ppCategoryTabs[i]->SetSelected(1);
            m_ppCategoryIcons[i]->SetSelected(1);
            m_apShopWindows[i]->SetVisible(1);
            static_cast<CIFItemMallShop*>(m_apShopWindows[i])->ResetPages();   // slot 51
        }
        else
        {
            m_ppCategoryTabs[i]->SetSelected(0);
            m_ppCategoryIcons[i]->SetSelected(0);
            m_apShopWindows[i]->SetVisible(0);
        }
    }
    m_byCategory = nCategory;
}

// 0x7BD360
CIFWnd* CIFItemMall::FindCategoryWindow(DWORD dwShopId)
{
    if ( !dwShopId )
    {
        if ( m_byCategory == CATEGORY_FEATURED )
            return m_pFeaturedPage;
        // The silk lists and the event notice (10..12) have no shop window: NULL (the original
        // indexes past the eight shop windows).
        if ( m_byCategory >= sizeof(m_apShopWindows) / sizeof(m_apShopWindows[0]) )
            return NULL;
        return m_apShopWindows[m_byCategory];
    }
    for ( int i = 0; i < CATEGORY_COUNT; ++i )
    {
        if ( static_cast<CIFItemMallShop*>(m_apShopWindows[i])->GetShopGroupId() == dwShopId )
            return m_apShopWindows[i];
    }
    return NULL;
}

// 0x7BD330
CIFWnd* CIFItemMall::GetTrunk()
{
    return m_resource.FindValueByKey(CONTROL_TRUNK, true);
}

// 0x7BD340
CIFWnd* CIFItemMall::GetSilkBuyList()
{
    return m_resource.FindValueByKey(CONTROL_SILK_BUY_LIST, true);
}

// 0x7BD350
CIFWnd* CIFItemMall::GetSilkReceiveList()
{
    return m_resource.FindValueByKey(CONTROL_SILK_RECEIVE_LIST, true);
}

// 0x7BD3E0 (thunk 0x7BD470)
void CIFItemMall::CreateConfirmationWindow()
{
    if ( m_pConfirmBox )
    {
        CGWnd::ScheduleWindowDelete(m_pConfirmBox);
        m_pConfirmBox = NULL;
    }
    RECT rcBox = { 0, 0, 308, 148 };
    m_pConfirmBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
    m_pConfirmBox->SetVisible(0);
    m_pConfirmBox->SetNotifyTarget(this);
    m_bConfirmBoxShown = 0;
    g_pCGInterface->CenterWndOnScreen(m_pConfirmBox, 0);
}

// 0x7BD480
BOOL CIFItemMall::TryLockPendingId(DWORD dwPending)
{
    if ( m_dwPendingPurchase )
        return FALSE;
    m_dwPendingPurchase = dwPending;
    return TRUE;
}

// 0x7BD4F0
void CIFItemMall::EndPendingTransaction(int nResult)
{
    if ( nResult == 1 || nResult == 2 )
        m_dwPendingPurchase = 0;
    if ( HasTimer(TIMER_PURCHASE) )
        KillTimer(TIMER_PURCHASE);
}

// 0x7BFBD0
void CIFItemMall::BeginPurchase()
{
    m_bPurchasing = 1;
    // The silk, the gift silk and the silk points of the account (inline getters 0x778E20 / 30 / 40).
    const DWORD dwBalance = g_pCGInterface->m_dw4AC + g_pCGInterface->m_dw4B0 + g_pCGInterface->m_dw4B4;
    const int nPackages = m_pConfirmBox->m_nRowCount;   // one inventory slot each
    const __int64 llTotal = ((__int64)m_pConfirmBox->m_dwUserParam2 << 32) | m_pConfirmBox->m_dwUserParam1;
    if ( (__int64)dwBalance < llTotal )
    {
        PostItemOperationError(kTextMallNoSilk);
        return;
    }
    if ( g_pCGInterface->GetMainPopup()->GetInventory()->CountEmptySlots() < nPackages )
    {
        PostItemOperationError(kTextMallNoSlots);
        return;
    }
    TryLockPendingId((DWORD)nPackages);
    BSDebugOutput("\xC2\xF8\xBF\xEB\xB9\xB0\xC7\xB0\xB1\xB8\xC0\xD4 : \xC3\xD1 %d \xBC\xBC\xC6\xAE", nPackages);
    if ( m_listPurchases.empty() )
        return;

    // The first package; the silk points typed in the box pay as much of it as they cover.
    CMallItemData* pItem = m_listPurchases.front();
    const SMallItemSlotKey* pKey = pItem->GetSlotKey();
    const __int64 llPrice = GetSilkPrice(pItem);
    const __int64 llPoints = m_pConfirmBox->m_nMaximumQuantity;   // inline getter 0x63BC40
    __int64 llPointPrice;
    if ( llPoints <= llPrice )
    {
        llPointPrice = llPoints;
    }
    else
    {
        llPointPrice = llPrice;
        m_llRemainingPoints = llPoints - llPrice;
    }
    if ( !g_pCGInterface->SendBuyItemMallItem(kMallKindItemMall, pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                              llPrice, 1, 0, llPointPrice, LString("")) )
        EndPendingTransaction(1);
}

// 0x7C04E0
void CIFItemMall::RemovePurchaseAndContinue(int nPackageId, char bContinue)
{
    for ( PurchaseList::iterator it = m_listPurchases.begin(); it != m_listPurchases.end(); ++it )
    {
        if ( GetPackageId(*it) == nPackageId )
        {
            m_listPurchases.erase(it);
            break;
        }
    }
    if ( !bContinue || m_listPurchases.empty() )
    {
        m_bPurchasing = 0;
        return;
    }

    m_bPurchasing = 1;
    CMallItemData* pItem = m_listPurchases.front();
    const SMallItemSlotKey* pKey = pItem->GetSlotKey();
    const __int64 llPrice = GetSilkPrice(pItem);
    __int64 llPointPrice;
    if ( m_llRemainingPoints <= llPrice )
    {
        llPointPrice = m_llRemainingPoints;
    }
    else
    {
        llPointPrice = llPrice;
        m_llRemainingPoints -= llPrice;
    }
    if ( !g_pCGInterface->SendBuyItemMallItem(kMallKindItemMall, pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                              llPrice, 1, 0, llPointPrice, LString("")) )
        EndPendingTransaction(1);
}

// 0x7C0680
void CIFItemMall::AddPurchaseItem(CMallItemData* pItem)
{
    if ( !pItem )
        return;
    // A queued package whose first item has the same type id is replaced.
    CSOItem* pNewFirst = pItem->GetPackageItem()->GetItems()->front();
    for ( PurchaseList::iterator it = m_listPurchases.begin(); it != m_listPurchases.end(); ++it )
    {
        CSOItem* pQueuedFirst = (*it)->GetPackageItem()->GetItems()->front();
        if ( pQueuedFirst->GetRefObjData()->wTypeBits == pNewFirst->GetRefObjData()->wTypeBits )
        {
            RemovePurchaseAndContinue(GetPackageId(*it), 0);
            break;
        }
    }
    m_listPurchases.push_back(pItem);
}

// 0x7C0410
void CIFItemMall::ClearPurchaseQueue()
{
    m_listPurchases.clear();
}

// 0x7C07A0
void CIFItemMall::AddSelectedItem(CSOItem* pPreviewItem, CMallItemData* pPurchase)
{
    AddPreviewItem(pPreviewItem);
    AddPurchaseItem(pPurchase);
}

// 0x7BFA90
void CIFItemMall::AddPreviewItem(CSOItem* pItem)
{
    // An item of the same kind (type id 1..4; the cash and bionic bits ignored) comes off first.
    for ( PreviewItemList::iterator it = m_listPreviewItems.begin(); it != m_listPreviewItems.end(); ++it )
    {
        const SItemRecord* pWorn = (*it)->GetRefObjData();
        const SItemRecord* pNew = pItem->GetRefObjData();
        if ( pWorn->GetTID1() == pNew->GetTID1() && pWorn->GetTID2() == pNew->GetTID2()
             && pWorn->GetTID3() == pNew->GetTID3() && pWorn->GetTID4() == pNew->GetTID4() )
        {
            RemovePreviewItem(*it, 0);
            break;
        }
    }
    m_listPreviewItems.push_back(pItem);
    if ( !m_previewChar.m_pAnim || !pItem )
        return;
    m_previewChar.m_pAnim->QueueFilteredStopCommand(-1, 1);
    m_previewChar.AddItemVisuals(pItem->GetRefItemId());
    m_previewChar.RefreshAnimation();
    m_previewChar.PlayNamedAnimationWithFallback(const_cast<LString*>(m_previewChar.GetAnimationSetName()),
                                                 0, 0, 0, 0, 1.0f, 1.0f);
}

// 0x7C07C0
void CIFItemMall::RemovePreviewItem(CSOItem* pItem, char bRestoreOwn)
{
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    for ( PreviewItemList::iterator it = m_listPreviewItems.begin(); it != m_listPreviewItems.end(); ++it )
    {
        if ( (*it)->GetRefItemId() != pItem->GetRefItemId() )
            continue;
        m_previewChar.RemoveItemVisuals((*it)->GetRefItemId());
        m_previewChar.RefreshAnimation();
        m_listPreviewItems.erase(it);
        if ( bRestoreOwn )
        {
            // The player's own avatar item of that type goes back on.
            for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
            {
                CSOItem* pOwn = pEquipment->GetAvatarSlotItem(i);
                if ( pOwn && pOwn->m_bValid
                     && pOwn->GetRefObjData()->wTypeBits == pItem->GetRefObjData()->wTypeBits )
                    AddSelectedItem(pOwn, NULL);
            }
        }
        return;
    }
}

// 0x7C0370
void CIFItemMall::ClearPreviewItems()
{
    for ( PreviewItemList::iterator it = m_listPreviewItems.begin(); it != m_listPreviewItems.end(); )
    {
        m_previewChar.RemoveItemVisuals((*it)->GetRefItemId());
        m_previewChar.RefreshAnimation();
        it = m_listPreviewItems.erase(it);
    }
}

// 0x7C08E0
void CIFItemMall::InitializeCharacterPreview()
{
    SObjectDefinition* pRecord = g_pLocalPlayer->GetEffectiveReferenceData();
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    if ( !pEquipment && !BSAssertDialog(402, s_szSourceFile, "pEquip") )
        __debugbreak();
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
    {
        CSOItem* pOwn = pEquipment->GetAvatarSlotItem(i);
        if ( pOwn && pOwn->m_bValid )
            AddSelectedItem(pOwn, NULL);
    }
    m_previewChar.LoadCopiedCharacterAppearance(&pRecord->strModelFile, &pEquipment->m_preview, pRecord, 0);
    m_previewChar.PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);
    const D3DXVECTOR3 vOrigin(0.0f, 0.0f, 0.0f);
    m_previewChar.SetModelPosition(&vOrigin);
}

// 0x7BE6A0
BOOL CIFItemMall::LoadMallNotify(const char* pszPath)
{
    IFileManager* pFM = g_Game.m_pMediaFM;
    HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);                // slot 11
    if ( hFile == INVALID_HANDLE_VALUE )
        return FALSE;
    const DWORD dwSize = pFM->GetFileSize(hFile, NULL);                 // slot 35
    const DWORD nChars = dwSize >> 1;                                   // UTF-16LE
    // operator new maps to the CRT malloc in this build, so the matching release below is free().
    wchar_t* pBuf = (wchar_t*)::operator new(2 * (nChars + 1));
    pBuf[nChars] = 0;
    DWORD dwRead = 0;
    pFM->Read(hFile, pBuf, dwSize, &dwRead);                            // slot 18
    pFM->Close(hFile);                                                  // slot 17

    SMallNotifyRecord record;
    CStringLineReaderW reader(TRUE, TRUE);
    reader.Attach(pBuf + 1, (int)nChars - 1);                           // skip the UTF-16 BOM
    STRING_SEPARATORS_W keySeparators;
    keySeparators.AddSeparator(L'{').AddSeparator(L'}').AddSeparator(L',').AddSeparator(L' ');
    LWString strKey;
    LWString strValue;
    while ( CStringProcessW* pLine = reader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strKey, &keySeparators, true, false);
        const wchar_t* pszKey = strKey.c_str();
        if ( !wcscmp(pszKey, L"Mall_Open") && !ReadQuotedNumber(pLine) )
        {
            free(pBuf);
            return FALSE;
        }
        if ( !wcscmp(pszKey, L"Mall_FrontImg") )
        {
            ReadQuotedText(pLine, &strValue);
            record.strFrontImage = WideToLString(strValue);
        }
        else if ( !wcscmp(pszKey, L"Mall_ManItemString") )
        {
            ReadQuotedText(pLine, &strValue);
            record.wstrManItemText = strValue;
        }
        else if ( !wcscmp(pszKey, L"Mall_WomanItemString") )
        {
            ReadQuotedText(pLine, &strValue);
            record.wstrWomanItemText = strValue;
        }
        else if ( !wcscmp(pszKey, L"Mall_SellingTime") )
        {
            ReadQuotedText(pLine, &strValue);
            record.wstrSellingTime = strValue;
        }
        if ( !wcscmp(pszKey, L"Mall_Type") )
            record.byType = (BYTE)ReadQuotedNumber(pLine);
        if ( !wcscmp(pszKey, L"Mall_MainTabIndex") )
            record.nMainTabIndex = ReadQuotedNumber(pLine);
        if ( !wcscmp(pszKey, L"Mall_SubTabIndex") )
            record.nSubTabIndex = ReadQuotedNumber(pLine);
        if ( !wcscmp(pszKey, L"Mall_ButtonImg") )
        {
            ReadQuotedText(pLine, &strValue);
            record.strButtonImage = WideToLString(strValue);
        }
        if ( !wcscmp(pszKey, L"Mall_ButtonPosition") )
        {
            // "x, y, width, height"
            pLine->SkipTo(L'"', true);
            record.nButtonX = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L',', true);
            record.nButtonY = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L',', true);
            record.nButtonWidth = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L',', true);
            record.nButtonHeight = pLine->ReadInt(NULL, true);
            pLine->SkipTo(L'"', true);
        }
        if ( !wcscmp(pszKey, L"Mall_ButtonString") )
        {
            ReadQuotedText(pLine, &strValue);
            record.wstrButtonText = strValue;
        }
    }
    free(pBuf);
    static_cast<CIFMallEventPopup*>(m_pEventPopup)->ApplyEventRecord(&record);
    return TRUE;
}
