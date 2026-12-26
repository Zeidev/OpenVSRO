#include "CIFNewItemMall.h"
#include "ScriptText.h"                          // ParseDateTime
#include "CIFEdit.h"
#include "CIFNewItemSlotPopupWnd.h"
#include "CIFNewItemMallMessageBox.h"
#include "CIFNewItemMallShopSlot.h"
#include "CNewItemMallConfirmBuy.h"
#include "CIFButton.h"                          // SetEnabled of the history buttons
#include "CIFStatic.h"                          // the caption's font style
#include "CIFRenderStatic.h"
#include "CCObjAnimation.h"                     // GetModel(...)->m_pAnim
#include "CIFMainPopup.h"                       // GetEquipment / GetInventory
#include "CIFEquipment.h"                       // GetAvatarSlotItem, m_preview
#include "CIFInventory.h"                       // CountEmptySlots
#include "CNIFWnd.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource (the .2dt history windows)
#include "CNIFSilkBuyList.h"
#include "CNIFSilkRecieveList.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CSOItem.h"
#include "CSOPackageItem.h"
#include "CMallItemData.h"
#include "CGame.h"                              // g_Game (the media file manager / path, the server time)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGFXMainFrame.h"                      // g_pMainFrame (the current process, the window)
#include "CProcess.h"                           // CProcess::DispatchToHandlers
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // WideToLString
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "TypeID.h"                             // STypeID
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CRefPackageItemData.h"
#include "Data/SPackagePaymentData.h"
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "gfx/gfxmainframe/StringLineReaderW.h" // CStringLineReaderW
#include "gfx/gfxmainframe/StringProcessW.h"    // CStringProcessW
#include "gfx/gfxmainframe/StringSeparatorsW.h" // STRING_SEPARATORS_W
#include "BSLib/BSDebug.h"                      // BSAssertDialog / BSDebugOutput
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <string.h>                             // wcscmp
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC5E8 (registered at 0xD72AF0): "CIFNewItemMall", sizeof 0x860, base CIFMainFrame.
SGWndRuntimeClass g_CIFNewItemMallRuntimeClass("CIFNewItemMall", CIFNewItemMall::CreateObject,
                                               CIFNewItemMall::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                               sizeof(CIFNewItemMall), 0);

// 0xDCBFF0: the CIFNewItemMall message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFNewItemMall, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 107, 107, MSGSIG_V, CIFNewItemMall::SearchItems)                      // 0x7D7410
    MSGMAP_ENTRY(0x1, 0x0, 104, 104, MSGSIG_V, CIFNewItemMall::OnCategoryHostClicked)            // 0x7D6EA0
    MSGMAP_ENTRY(0x1, 0x0, 109, 109, MSGSIG_V, CIFNewItemMall::ResetCharacterPreview)            // 0x7D8D30
    MSGMAP_ENTRY(0x1, 0x0, 110, 110, MSGSIG_V, CIFNewItemMall::ShowPurchaseAllDialog)            // 0x7D7080
    MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFNewItemMall::ShowPreviewPanel)                 // 0x7D6E60
    MSGMAP_ENTRY(0x1, 0x0, 131, 131, MSGSIG_V, CIFNewItemMall::ShowPurchaseHistory)              // 0x7D7130
    MSGMAP_ENTRY(0x1, 0x0, 132, 132, MSGSIG_V, CIFNewItemMall::ShowReceiveHistory)               // 0x7D71B0
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFNewItemMall::OnSearchKey)   // 0x7D7650
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout      = "resinfo\\ifnewitemmall.txt";
    const char* const s_szSourceFile  = "D:\\vss-od\\Silkroad\\Client\\client\\IFNewItemMall.cpp";
    const int         ASSERT_LINE_EQUIP = 486;
    const char* const s_szNotifyFile  = "event\\mall_notify.txt";
    const char* const s_szPurchaseHistoryFile = "res_ui\\silksearch.2dt";
    const char* const s_szReceiveHistoryFile  = "res_ui\\silkrecievelist.2dt";

    const int   KEY_ENTER  = 13;
    const int   KEY_ESCAPE = 27;

    const WORD  kOpItemOperationResult = 0xB034;   // the client-side item operation error {2, WORD text}
    const WORD  kTextMallNoSilk        = 0x1880;   // 6272
    const WORD  kTextMallNoSlots       = 0x1807;   // 6151
    const int   kMallKindItemMall      = 12;       // SendBuyItemMallItem handles only this kind
    const int   kSilkDevice            = 1;        // SPackagePaymentData::allPrice[1]: the silk price
    const DWORD kSearchEditColor       = 0xFF000000;
    const int   kSearchEditStyle       = 2;

    const RECT  kShopSlotRect          = { 13, 72, 551, 513 };
    const RECT  kPurchaseAllRect       = { 0, 0, 368, 348 };

    // The attached models of the avatar items (pets / vehicles of the preview).
    const D3DXVECTOR3 kPreviewTarget(0.0f, 13.0f, 0.0f);
    const D3DXVECTOR3 kPreviewAngles(0.0f, 6.2831855f, 0.0f);
    const float       kPreviewDistance = 35.0f;
    const float       kPreviewFar      = 500.0f;
    const D3DXVECTOR3 kLeftModelPosition(-5.5f, 0.0f, -2.5f);
    const D3DXVECTOR3 kRightModelPosition(4.5f, 0.0f, -2.5f);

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

    CRefPackageItemData* PackageOf(CMallItemData* pItem)
    {
        return pItem->GetPackageItem()->GetPackage();
    }

    // Same type id 1..4 (the cash and bionic bits ignored).
    bool SameItemKind(const SObjectDefinition* pA, const SObjectDefinition* pB)
    {
        return pA->GetTID1() == pB->GetTID1() && pA->GetTID2() == pB->GetTID2()
            && pA->GetTID3() == pB->GetTID3() && pA->GetTID4() == pB->GetTID4();
    }

    // An avatar attachment (not bionic, TypeID 3 / 2 / 1): its Param1 names the attached model.
    bool IsAvatarAttachment(const SObjectDefinition* pRecord)
    {
        return !pRecord->Bionic() && pRecord->GetTID1() == 3 && pRecord->GetTID2() == 2 && pRecord->GetTID3() == 1;
    }

    // The COS kinds of the attached models: TypeID4 3 (left of the character) / 4 (right).
    bool IsLeftAttachedModel(const SObjectDefinition* pRecord)
    {
        return STypeID(pRecord->wTypeBits).IsCos() && pRecord->GetTID4() == 3;
    }
    bool IsRightAttachedModel(const SObjectDefinition* pRecord)
    {
        return STypeID(pRecord->wTypeBits).IsTypeId_1_2_3_4();
    }

    CNIFSilkBuyList* PurchaseHistoryWindow()   // 0x7D6E30 (inline)
    {
        return static_cast<CNIFSilkBuyList*>(g_NInterfaceResource.GetInterface(CIFNewItemMall::WINDOW_PURCHASE_HISTORY));
    }
    CNIFSilkRecieveList* ReceiveHistoryWindow()   // 0x7D6E20 (inline)
    {
        return static_cast<CNIFSilkRecieveList*>(g_NInterfaceResource.GetInterface(CIFNewItemMall::WINDOW_RECEIVE_HISTORY));
    }

    // The value of a `Key "number"` line.
    int ReadQuotedNumber(CStringProcessW* pLine)
    {
        pLine->SkipTo(L'"', true);
        const int nValue = pLine->ReadInt(NULL, true);
        pLine->SkipTo(L'"', true);
        return nValue;
    }

    // The value of a `Key "value"` line: the text between the next pair of quotes.
    void ReadQuotedText(CStringProcessW* pLine, LWString* pstrOut)
    {
        STRING_SEPARATORS_W quote;
        quote.AddSeparator(L'"');
        pLine->SkipTo(L'"', true);
        pLine->ReadToken(pstrOut, &quote, true, false);
    }
}

// 0x7D7520
CIFNewItemMall::CIFNewItemMall()   // : CIFMainFrame() (0x816F20), the string and the three lists
    : m_pPurchaseHistoryWnd(NULL)
    , m_pReceiveHistoryWnd(NULL)
    , m_pOpenHistoryWnd(NULL)
    , m_bModalActive(0)
    , m_bBuyFromBasket(0)
    , m_bRefreshing(0)
    , m_pShopSlot(NULL)
    , m_pSlotPopup(NULL)
    , m_llRemainingPoints(0)
    , m_bPurchasing(0)
    , m_strEventButtonImage("")
    , m_dwSelectedItemId(0)
    , m_pSearchEdit(NULL)
    , m_pEventButton(NULL)
    , m_pEventPanel(NULL)
{
    // m_pActiveDialog, m_pPurchaseAllDialog, m_dwPendingPurchase (OnCreate) and the other controls are
    // left unset, as in the original.
}

// 0x7D7290 (scalar deleting 0x7D73F0, CTextBoard thunk 0x7D73D0)
CIFNewItemMall::~CIFNewItemMall()
{
    m_bPurchasing = 0;
    m_listPreviewItems.clear();
    m_listPurchases.clear();
    SetPurchaseHistoryWindowEnabled(0);
    SetReceiveHistoryWindowEnabled(0);
    // Then the lists, the string and ~CIFMainFrame (0x816F60).
}

// 0x7D7D10
CIFNewItemMall* CIFNewItemMall::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemMall));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemMall();
}

// 0x7D6CD0
void CIFNewItemMall::DestroyObject(CIFNewItemMall* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemMall();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D73C0)
void* CIFNewItemMall::GetClassMetadataAddress()
{
    return &g_CIFNewItemMallRuntimeClass;
}

// slot 1 (0x7D73E0): the dword at record+0x0C (0xEEC5F4).
INT_PTR CIFNewItemMall::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemMallRuntimeClass.pParent;
}

// slot 3 (0x7D6D70)
void* CIFNewItemMall::GetSharedDispatchMetadata()
{
    return &g_CIFNewItemMallMessageMap;
}

// slot 5 (0x7D7230)
void CIFNewItemMall::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_PURCHASE_TIMEOUT )
        return;
    g_pCGInterface->ShowSystemMessageByType(0,
        g_TextStringManager.GetText(L"UIIT_STT_SILKMALL_FAIL_ITEMBUY_LOGOUT")->c_str());
    g_pCGInterface->StartTimer11(5000);
    EndPendingTransaction(2);
}

// slot 10 (0x7D8EF0)
char CIFNewItemMall::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("MyInfo"), this);

    m_pShopSlot = static_cast<CIFNewItemMallShopSlot*>(CGWnd::CreateWnd(this, &g_CIFNewItemMallShopSlotRuntimeClass,
                                                                        &kShopSlotRect, CONTROL_SHOP_SLOT, 0));
    m_pPreviewArea = m_resource.FindValueByKey(CONTROL_PREVIEW_AREA, true);
    m_pSlotPopup = static_cast<CIFNewItemSlotPopupWnd*>(m_resource.FindValueByKey(CONTROL_SLOT_POPUP, true));
    m_pSlotPopup->RequestTailReorder();
    m_pSlotPopup->SetVisible(0);
    m_pEventButton = m_resource.FindValueByKey(CONTROL_EVENT_BUTTON, true);
    m_pEventButton->SetVisible(0);
    m_pEventPanel = m_resource.FindValueByKey(CONTROL_EVENT_PANEL, true);
    m_pEventPanel->SetVisible(0);

    m_pSearchEdit = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_SEARCH_EDIT, true));
    m_pSearchEdit->SetHighlighted(1);
    m_pSearchEdit->SetFontOption((int)kSearchEditColor);
    m_pSearchEdit->AddEditStyle(kSearchEditStyle);

    m_pCategoryHost = m_resource.FindValueByKey(CONTROL_CATEGORY_HOST, true);
    m_pShopSlot->CreateCategoryItemColumn(m_pCategoryHost->GetControlId());

    // The two captions take the title's font style without its first bit.
    CIFWnd* pCaption1 = m_resource.FindValueByKey(CONTROL_CAPTION_1, true);
    CIFWnd* pCaption2 = m_resource.FindValueByKey(CONTROL_CAPTION_2, true);
    pCaption1->FontTexture().SetMaskSlot(5, m_pTitle->FontTexture().m_nStyle & ~1u);
    pCaption2->FontTexture().SetMaskSlot(5, m_pTitle->FontTexture().m_nStyle & ~1u);

    m_bPurchasing = 0;
    m_dwPendingPurchase = 0;
    m_llRemainingPoints = 0;

    // The preview over the preview area.
    RECT rcPreview;
    m_pPreviewArea->GetRect(&rcPreview);
    m_pPreview = static_cast<CIFRenderStatic*>(CGWnd::CreateWnd(this, &g_CIFRenderStaticRuntimeClass, &rcPreview,
                                                                CONTROL_PREVIEW, 0));
    m_pPreview->ResetPreview();
    m_pPreview->m_bConsumeMouse = 1;
    m_pPreview->SetVisible(0);
    InitializeCharacterPreview();

    // The event notice (its button image) or else the preview.
    m_bShowEventNotice = 0;
    const LString strNotifyPath = g_Game.m_settings.strMediaPath + s_szNotifyFile;
    if ( LoadMallConfiguration(strNotifyPath.c_str()) )
    {
        m_pEventButton->SetVisible(1);
        m_pEventButton->SetPrimaryTextureName(LString(m_strEventButtonImage.c_str()), 0, 0);
        m_pEventPanel->SetVisible(1);
    }
    else
    {
        m_pEventButton->SetVisible(0);
        m_pEventPanel->SetVisible(0);
        m_pPreview->SetVisible(1);
    }
    SetPurchaseHistoryWindowEnabled(1);
    SetReceiveHistoryWindowEnabled(0);
    return 1;
}

// slot 12 (0x7D6E40)
void CIFNewItemMall::UpdateChildrenAndOrder()
{
}

// slot 15 (0x7D6E50)
int CIFNewItemMall::OnPhaseLast()
{
    return 0;
}

// slot 43 (0x7D7020)
char CIFNewItemMall::CloseWindow()
{
    if ( m_bModalActive )
        return 0;
    CNIFSilkBuyList* pPurchaseHistory = PurchaseHistoryWindow();
    if ( pPurchaseHistory && pPurchaseHistory->m_bBusy )
        PurchaseHistoryWindow()->CancelInquiry();
    g_NInterfaceResource.RemoveInterface(WINDOW_PURCHASE_HISTORY);
    if ( m_dwPendingPurchase )
        return 0;
    g_pCGInterface->ClearPendingActions();
    return CIFWnd::CloseWindow();
}

// 0x7D7650
int CIFNewItemMall::OnSearchKey(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey == KEY_ENTER )
    {
        if ( !m_pSearchEdit->IsFocused() )
            return 0;
        SearchItems();
        return 1;
    }
    if ( nKey != KEY_ESCAPE )
        return 0;
    if ( m_pSearchEdit->IsFocused() )
    {
        SetFocus(g_pMainFrame->GetHWnd());
        GetParent()->SetFocusWindow();
    }
    else
    {
        CloseWindow();
    }
    return 1;
}

// --- purchase ---

// 0x7D6D80
BOOL CIFNewItemMall::TryLockPendingId(DWORD dwPending)
{
    if ( m_dwPendingPurchase )
        return FALSE;
    m_dwPendingPurchase = dwPending;
    return TRUE;
}

// 0x7D6DA0
void CIFNewItemMall::ReleasePendingPurchase()
{
    if ( !(m_bBuyFromBasket || m_bPurchasing) || (int)--m_dwPendingPurchase <= 0 )
        m_dwPendingPurchase = 0;
    KillTimer(TIMER_PURCHASE);
}

// 0x7D6DE0
void CIFNewItemMall::EndPendingTransaction(int nResult)
{
    if ( nResult == 1 || nResult == 2 )
        m_dwPendingPurchase = 0;
    if ( HasTimer(TIMER_PURCHASE) )
        KillTimer(TIMER_PURCHASE);
}

// 0x7D7080
void CIFNewItemMall::ShowPurchaseAllDialog()
{
    if ( m_dwPendingPurchase || m_listPurchases.empty() || m_bModalActive )
        return;
    m_pPurchaseAllDialog = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFNewItemMallMessageBoxRuntimeClass,
                                                                 &kPurchaseAllRect, CONTROL_PURCHASE_ALL, 0));
    g_pCGInterface->CenterWndOnScreen(m_pPurchaseAllDialog, 0);
    m_pPurchaseAllDialog->RequestTailReorder();
    static_cast<CIFNewItemMallMessageBox*>(m_pPurchaseAllDialog)->ShowPurchaseAllSummary(&m_listPurchases);
    static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd())->m_bModalActive = 1;
}

// 0x7D7D80
void CIFNewItemMall::PurchaseItems(int nCount, __int64 llTotal)
{
    m_bPurchasing = 1;
    // The silk, the gift silk and the silk points of the account (inline getters 0x778E20 / 30 / 40).
    const DWORD dwBalance = g_pCGInterface->m_dw4AC + g_pCGInterface->m_dw4B0 + g_pCGInterface->m_dw4B4;
    if ( (__int64)dwBalance < llTotal )
    {
        PostItemOperationError(kTextMallNoSilk);
        return;
    }
    if ( g_pCGInterface->GetMainPopup()->GetInventory()->CountEmptySlots() < nCount )
    {
        PostItemOperationError(kTextMallNoSlots);
        return;
    }
    TryLockPendingId((DWORD)nCount);
    BSDebugOutput("\xC2\xF8\xBF\xEB\xB9\xB0\xC7\xB0\xB1\xB8\xC0\xD4 : \xC3\xD1 %d \xBC\xBC\xC6\xAE", nCount);
    if ( m_listPurchases.empty() )
        return;

    // The first item; the silk points typed in the lump-buy box pay as much of it as they cover.
    CMallItemData* pItem = m_listPurchases.front();
    const SMallItemSlotKey* pKey = pItem->GetSlotKey();
    const __int64 llPrice = PackageOf(pItem)->GetPaymentData().allPrice[kSilkDevice];
    const __int64 llPoints = static_cast<CIFNewItemMallMessageBox*>(m_pPurchaseAllDialog)->m_llPointsToUse;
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
    const LString strItemCode = WideToLString(PackageOf(pItem)->GetData()->strCodeName);
    g_pCGInterface->SetItemMovePending(1);
    if ( !g_pCGInterface->SendBuyItemMallItem(kMallKindItemMall, pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                              llPrice, 1, 0, llPointPrice, strItemCode) )
        EndPendingTransaction(1);
}

// 0x7D8140
char CIFNewItemMall::RemovePurchaseAndContinue(int nPackageId, char bContinue)
{
    for ( PurchaseList::iterator it = m_listPurchases.begin(); it != m_listPurchases.end(); ++it )
    {
        if ( PackageOf(*it)->GetData()->nID == nPackageId )
        {
            m_listPurchases.erase(it);
            break;
        }
    }
    if ( !bContinue || m_listPurchases.empty() )
    {
        m_bPurchasing = 0;
        return 0;
    }

    m_bPurchasing = 1;
    CMallItemData* pItem = m_listPurchases.front();
    const SMallItemSlotKey* pKey = pItem->GetSlotKey();
    const __int64 llPrice = PackageOf(pItem)->GetPaymentData().allPrice[kSilkDevice];
    __int64 llPointPrice;
    if ( m_llRemainingPoints <= llPrice )
    {
        llPointPrice = m_llRemainingPoints;
        m_llRemainingPoints = 0;
    }
    else
    {
        llPointPrice = llPrice;
        m_llRemainingPoints -= llPrice;
    }
    const LString strItemCode = WideToLString(PackageOf(pItem)->GetData()->strCodeName);
    if ( !g_pCGInterface->SendBuyItemMallItem(kMallKindItemMall, pKey->dwShopId, pKey->byTab, pKey->bySlot,
                                              llPrice, 1, 0, llPointPrice, strItemCode) )
        EndPendingTransaction(1);
    return 1;
}

// 0x7D8720
void CIFNewItemMall::AddPurchaseItem(CMallItemData* pItem)
{
    if ( !pItem )
        return;
    // A selected item whose first package item has the same type word is replaced.
    CSOItem* pNewFirst = pItem->GetPackageItem()->GetItems()->front();
    for ( PurchaseList::iterator it = m_listPurchases.begin(); it != m_listPurchases.end(); ++it )
    {
        CSOItem* pSelectedFirst = (*it)->GetPackageItem()->GetItems()->front();
        if ( pSelectedFirst->GetRefObjData()->wTypeBits == pNewFirst->GetRefObjData()->wTypeBits )
        {
            RemovePurchaseAndContinue(PackageOf(*it)->GetData()->nID, 0);
            break;
        }
    }
    m_listPurchases.push_back(pItem);
}

// 0x7D8840
void CIFNewItemMall::ClearPurchaseSelection()
{
    m_listPurchases.clear();
}

// --- history windows ---

// 0x7D6EB0
void CIFNewItemMall::SetPurchaseHistoryWindowEnabled(BYTE bEnable)
{
    CNIFWnd* pExisting = PurchaseHistoryWindow();
    if ( bEnable )
    {
        if ( pExisting )
            return;
        m_pPurchaseHistoryWnd = g_NInterfaceResource.GetInterface(WINDOW_PURCHASE_HISTORY);
        m_pPurchaseHistoryWnd = g_NInterfaceResource.LoadInterfaceFile(s_szPurchaseHistoryFile, this, false);
        CGInterface::CenterNifWndOnScreen(m_pPurchaseHistoryWnd);
        m_pPurchaseHistoryWnd->SetVisible(0);
    }
    else if ( pExisting )
    {
        g_NInterfaceResource.RemoveInterface(WINDOW_PURCHASE_HISTORY);
    }
    else
    {
        static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_PURCHASE_HISTORY_BUTTON, true))->SetEnabled(false);
    }
}

// 0x7D6F50
void CIFNewItemMall::SetReceiveHistoryWindowEnabled(BYTE bEnable)
{
    CNIFWnd* pExisting = ReceiveHistoryWindow();
    if ( bEnable )
    {
        if ( pExisting )
            return;
        m_pReceiveHistoryWnd = g_NInterfaceResource.GetInterface(WINDOW_RECEIVE_HISTORY);
        m_pReceiveHistoryWnd = g_NInterfaceResource.LoadInterfaceFile(s_szReceiveHistoryFile, this, false);
        CGInterface::CenterNifWndOnScreen(m_pReceiveHistoryWnd);
        m_pReceiveHistoryWnd->SetVisible(0);
    }
    else if ( pExisting )
    {
        g_NInterfaceResource.RemoveInterface(WINDOW_RECEIVE_HISTORY);
    }
    else
    {
        static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_RECEIVE_HISTORY_BUTTON, true))->SetEnabled(false);
    }
}

// 0x7D7130
void CIFNewItemMall::ShowPurchaseHistory()
{
    if ( m_bModalActive || m_dwPendingPurchase )
        return;
    if ( m_pOpenHistoryWnd )
        CloseHistoryWindow();
    m_pPurchaseHistoryWnd->SetVisible(1);
    m_pPurchaseHistoryWnd->RequestTailReorder();
    CGInterface::CenterNifWndOnScreen(m_pPurchaseHistoryWnd);
    PurchaseHistoryWindow()->Reset();
    m_pOpenHistoryWnd = m_pPurchaseHistoryWnd;
    m_bModalActive = 1;
}

// 0x7D71B0
void CIFNewItemMall::ShowReceiveHistory()
{
    if ( m_bModalActive || m_dwPendingPurchase )
        return;
    if ( m_pOpenHistoryWnd )
        CloseHistoryWindow();
    m_pReceiveHistoryWnd->SetVisible(1);
    m_pReceiveHistoryWnd->RequestTailReorder();
    CGInterface::CenterNifWndOnScreen(m_pReceiveHistoryWnd);
    ReceiveHistoryWindow()->Reset();
    m_pOpenHistoryWnd = m_pReceiveHistoryWnd;
    m_bModalActive = 1;
}

// 0x7D6FF0
void CIFNewItemMall::CloseHistoryWindow()
{
    if ( m_bModalActive )
        m_bModalActive = 0;
    m_pOpenHistoryWnd->SetVisible(0);
    m_pOpenHistoryWnd = NULL;
}

// --- preview / search ---

// 0x7D6E60
void CIFNewItemMall::ShowPreviewPanel()
{
    m_pEventButton->SetVisible(0);
    m_pEventPanel->SetVisible(0);
    m_pPreview->SetVisible(1);
}

// 0x7D7410
void CIFNewItemMall::SearchItems()
{
    LWString strKeyword(m_pSearchEdit->GetText());
    if ( m_pSlotPopup->IsVisible() )
    {
        m_pSlotPopup->SetSourceSlot(NULL);
        m_pSlotPopup->SetVisible(0);
    }
    m_pShopSlot->SearchItems(strKeyword);
}

// 0x7D88C0
void CIFNewItemMall::AddPreviewItem(CSOItem* pItem)
{
    // A worn item of the same kind comes off first.
    const SItemRecord* pNew = pItem->GetRefObjData();
    for ( PreviewItemList::iterator it = m_listPreviewItems.begin(); it != m_listPreviewItems.end(); ++it )
    {
        const DWORD dwWornId = *it;
        if ( SameItemKind(g_GlobalDataManager.GetItemData(dwWornId), pNew) )
        {
            RemovePreviewItem(dwWornId, 0);
            break;
        }
    }
    m_listPreviewItems.push_back(pItem->GetRefItemId());

    if ( pItem->CheckRequirements(0xFFFF) )
    {
        // The player may wear it: the preview character puts it on.
        if ( m_pPreview->GetModel(m_nPreviewCharIndex)->m_pAnim )
            m_pPreview->EquipModelItem(m_nPreviewCharIndex, pItem->GetRefItemId(), 1);
        return;
    }
    // An avatar attachment shows its model next to the character.
    const SItemRecord* pRecord = pItem->GetRefObjData();
    if ( !IsAvatarAttachment(pRecord) )
        return;
    const SObjectDefinition* pLinked = g_GlobalDataManager.FindObjectRecordByCodeName(pRecord->astrParam[0]);
    if ( !pLinked->Bionic() )
        return;
    if ( IsLeftAttachedModel(pLinked) )
    {
        if ( m_nPreviewLeftIndex == -1 )
            m_nPreviewLeftIndex = m_pPreview->AddModelByObjectId(pLinked->dwID);
        else
            m_pPreview->SetModelAnimationMode(m_nPreviewLeftIndex, pLinked->dwID);
        m_pPreview->SetModelPosition(m_nPreviewLeftIndex, &kLeftModelPosition);
        m_pPreview->PlayModelAnimation(m_nPreviewLeftIndex, 0);
    }
    else if ( IsRightAttachedModel(pLinked) )
    {
        if ( m_nPreviewRightIndex == -1 )
            m_nPreviewRightIndex = m_pPreview->AddModelByObjectId(pLinked->dwID);
        else
            m_pPreview->SetModelAnimationMode(m_nPreviewRightIndex, pLinked->dwID);
        m_pPreview->SetModelPosition(m_nPreviewRightIndex, &kRightModelPosition);
        m_pPreview->PlayModelAnimation(m_nPreviewRightIndex, 0);
    }
}

// 0x7D8500
void CIFNewItemMall::RemovePreviewItem(DWORD dwRefItemId, char bRestoreOwn)
{
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    for ( PreviewItemList::iterator it = m_listPreviewItems.begin(); it != m_listPreviewItems.end(); ++it )
    {
        if ( *it != dwRefItemId )
            continue;
        const SItemRecord* pRecord = g_GlobalDataManager.GetItemData(dwRefItemId);
        if ( pRecord->Bionic() )
            continue;

        if ( pRecord->GetTID1() == 3 && pRecord->GetTID2() == 1 )
        {
            // Equipment: the preview character takes it off.
            m_pPreview->UnequipModelItem(m_nPreviewCharIndex, dwRefItemId, 1);
            m_listPreviewItems.erase(it);
            if ( bRestoreOwn )
            {
                // The player's own avatar item of that type goes back on.
                for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
                {
                    CSOItem* pOwn = pEquipment->GetAvatarSlotItem(i);
                    if ( pOwn && pOwn->m_bValid && pOwn->GetRefObjData()->wTypeBits == pRecord->wTypeBits )
                        AddSelectedItem(pOwn, NULL);
                }
            }
            return;
        }

        if ( !IsAvatarAttachment(pRecord) )
            continue;
        // An avatar attachment: its model goes.
        const SObjectDefinition* pLinked = g_GlobalDataManager.FindObjectRecordByCodeName(pRecord->astrParam[0]);
        if ( IsLeftAttachedModel(pLinked) )
        {
            if ( m_nPreviewLeftIndex != -1 )
            {
                m_pPreview->RemoveModelByObjectId(pLinked->dwID);
                m_nPreviewLeftIndex = -1;
            }
        }
        else if ( STypeID(pLinked->wTypeBits).IsTypeId_1_2_3_4() && m_nPreviewRightIndex != -1 )
        {
            m_pPreview->RemoveModelByObjectId(pLinked->dwID);
            m_nPreviewRightIndex = -1;
        }
        m_listPreviewItems.erase(it);
        return;
    }
}

// 0x7D8BD0
void CIFNewItemMall::AddSelectedItem(CSOItem* pPreviewItem, CMallItemData* pPurchase)
{
    AddPreviewItem(pPreviewItem);
    AddPurchaseItem(pPurchase);
}

// 0x7D8480
void CIFNewItemMall::ClearPreviewItems()
{
    m_listPreviewItems.clear();
    m_pPreview->ClearModels();
}

// 0x7D8BF0
void CIFNewItemMall::InitializeCharacterPreview()
{
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    if ( !pEquipment && !BSAssertDialog(ASSERT_LINE_EQUIP, s_szSourceFile, "pEquip") )
        __debugbreak();
    m_nPreviewCharIndex = -1;
    m_nPreviewRightIndex = -1;
    m_nPreviewLeftIndex = -1;

    const SObjectDefinition* pRecord = g_pLocalPlayer->GetEffectiveReferenceData();
    m_nPreviewCharIndex = m_pPreview->AddItemModel(pRecord->dwID, &pEquipment->m_preview);
    m_pPreview->PlayModelAnimation(m_nPreviewCharIndex, 0);
    m_pPreview->RecalculateModelBounds();
    m_pPreview->SetCameraTarget(&kPreviewTarget);
    m_pPreview->SetCameraPositionAndDistance(&kPreviewAngles, kPreviewDistance);
    m_pPreview->m_camera.fFar = kPreviewFar;
    m_pPreview->SetModelTransform(m_nPreviewCharIndex, 0);
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
    {
        CSOItem* pOwn = pEquipment->GetAvatarSlotItem(i);
        if ( pOwn && pOwn->m_bValid )
            AddSelectedItem(pOwn, NULL);
    }
}

// 0x7D8D30
void CIFNewItemMall::ResetCharacterPreview()
{
    if ( m_bModalActive )
        return;
    ClearPreviewItems();
    ClearPurchaseSelection();
    InitializeCharacterPreview();
}

// 0x7D8D60
char CIFNewItemMall::RefreshPreview()
{
    if ( m_bRefreshing && !m_pShopSlot )
        return 0;
    const BYTE bModal = m_bModalActive;
    m_bRefreshing = 1;
    const int nSubcategory = m_pShopSlot->m_nSelectedSubCategory;
    const int nMainCategory = m_pShopSlot->m_nSelectedMainCategory;

    // A shown buy / item information dialog closes.
    if ( bModal && m_pActiveDialog && !m_pOpenHistoryWnd
         && (m_pActiveDialog->IsKindOf(&g_CIFNewItemMallMessageBoxRuntimeClass)
             || m_pActiveDialog->IsKindOf(&g_CNewItemMallConfirmBuyRuntimeClass)) )
        m_pActiveDialog->CloseWindow();
    if ( m_pSlotPopup->IsVisible() )
    {
        m_pSlotPopup->SetSourceSlot(NULL);
        m_pSlotPopup->SetVisible(0);
    }
    ResetCharacterPreview();

    // A new shop panel with the old selection.
    // Not in the original: the old panel deletes its goods records (its destructor), so it gives them up
    // (they leak, as in the original) while a dialog or a purchase may still point to them.
    if ( m_pShopSlot && (m_bModalActive || m_dwPendingPurchase || !m_listPurchases.empty()) )
        m_pShopSlot->m_mapShopItems.clear();
    CGWnd::ScheduleWindowDelete(m_pShopSlot);
    m_pShopSlot = NULL;
    m_pShopSlot = static_cast<CIFNewItemMallShopSlot*>(CGWnd::CreateWnd(this, &g_CIFNewItemMallShopSlotRuntimeClass,
                                                                        &kShopSlotRect, CONTROL_SHOP_SLOT, 0));
    m_pShopSlot->CreateCategoryItemColumn(m_pCategoryHost->GetControlId());
    if ( nMainCategory )
    {
        if ( nMainCategory != m_pCategoryHost->GetControlId() )
            m_pShopSlot->SelectMainCategory(nMainCategory);
    }
    else
    {
        SearchItems();
    }
    if ( nSubcategory )
        m_pShopSlot->SelectSubcategory(nSubcategory);
    m_pSlotPopup->RequestTailReorder();
    if ( m_pOpenHistoryWnd )
        m_pOpenHistoryWnd->RequestTailReorder();
    m_bRefreshing = 0;
    return 1;
}

// 0x7D76E0
BOOL CIFNewItemMall::LoadMallConfiguration(const char* pszPath)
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
        if ( !wcscmp(pszKey, L"Mall_Open") )
        {
            if ( !ReadQuotedNumber(pLine) )
            {
                free(pBuf);
                return FALSE;
            }
        }
        else if ( !wcscmp(pszKey, L"Mall_BeginTime") )
        {
            __time32_t tBegin = 0;
            if ( ParseDateTime(pLine, &tBegin) == 1 && g_Game.HasServerTimeBase()
                 && g_Game.GetCurrentServerTimeT() < tBegin )
            {
                free(pBuf);
                return FALSE;
            }
        }
        else if ( !wcscmp(pszKey, L"Mall_EndTime") )
        {
            __time32_t tEnd = 0;
            if ( ParseDateTime(pLine, &tEnd) == 1 && g_Game.HasServerTimeBase()
                 && g_Game.GetCurrentServerTimeT() > tEnd )
            {
                free(pBuf);
                return FALSE;
            }
        }
        if ( !wcscmp(pszKey, L"Mall_FrontImg") )
        {
            ReadQuotedText(pLine, &strValue);
            m_strEventButtonImage = WideToLString(strValue);
        }
    }
    free(pBuf);
    return TRUE;
}

// 0x7D6EA0
void CIFNewItemMall::OnCategoryHostClicked()
{
    m_pShopSlot->ResetView();
}
