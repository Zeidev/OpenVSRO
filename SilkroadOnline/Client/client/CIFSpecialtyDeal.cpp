#include "CIFSpecialtyDeal.h"
#include "CIFMainPopup.h"
#include "CIFInventory.h"                       // the gold of the inventory
#include "CIFEdit.h"
#include "CIFComboBox.h"
#include "CIFButton.h"
#include "CIFMessageBox.h"                      // GetParam / SetParam
#include "CIFMagicStateBoard.h"                 // the magic state board (window 22)
#include "CIFStoreForPackage.h"                 // the specialty store (window 15)
#include "CIF_NPCWindow.h"
#include "CIF_NPCTalk.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // g_Game (the client settings)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCOSDataMgr.h"                        // SCOSInfo
#include "CCharacterDependentData.h"            // g_charDependentData (the party)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CSOItem.h"
#include "CSOPackageItem.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/CRefPackageItemData.h"
#include "Data/CRefScrapOfPackageItemData.h"
#include "Data/LevelGoldData.h"                 // SLevelGoldRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "StringConvert.h"                      // WideToLString
#include "TypeID.h"                             // STypeID
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog, BSDebugOutput
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // _snprintf_s
#include <stdlib.h>                             // atol
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBAB4 (registered at 0xD704F0): "CIFSpecialtyDeal", sizeof 0x808, base CIFMainFrame.
SGWndRuntimeClass g_CIFSpecialtyDealRuntimeClass("CIFSpecialtyDeal", CIFSpecialtyDeal::CreateObject,
                                                 CIFSpecialtyDeal::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                 sizeof(CIFSpecialtyDeal), 0);

// 0xDB585C: the CIFSpecialtyDeal message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSpecialtyDeal, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CIFSpecialtyDeal::OnOkClicked)                           // 0x74FBF0
    MSGMAP_ENTRY(0x1, 0x2, 30, 30, MSGSIG_V, CIFSpecialtyDeal::OnQuantityChanged)                     // 0x74E9E0
    MSGMAP_ENTRY(0x2, 0x806F, 34, 34, MSGSIG_V_MESSAGE_HWND, CIFSpecialtyDeal::OnTradeScaleChanged)   // 0x74FCE0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFSpecialtyDeal::OnMessageBoxResult)     // 0x74E350
END_MSGMAP()

// --- unported callees ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

namespace
{
    const char* const s_szLayout     = "resinfo\\ifspecialtydeal.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFSpecialtyDeal.cpp";
    const char* const s_szMsgType    = "msg_type";
    // byte_DB59C0 (CP949: "waited too long..").
    const char s_szTimeoutLog[]      = "\xb3\xca\xb9\xab \xbf\xc0\xb7\xa1 \xb1\xe2\xb4\xd9\xb7\xc8\xc0\xdd\xbe\xee..";
    // byte_DB5BF0 (CP949: "trade scale(%d) : total purchase price(%f)").
    const char s_szScaleLog[]        = "\xb9\xab\xbf\xaa\xb5\xee\xb1\xde(%d) : \xc3\xd1\xb1\xb8\xb8\xc5\xb0\xa1\xb0\xdd(%f)";

    const DWORD COLOR_CAPTION_GREY   = 0xFF999999;
    const int   MSG_TYPE_ERROR       = 5;
    const int   WND_SPECIALTY_STORE  = 15;      // CIFStoreForPackage
    const int   WND_MAGIC_STATE      = 22;      // CIFMagicStateBoard
    const int   MAGIC_STATE_KIND_6   = 6;
    const BYTE  INTERFACE_STATE_13   = 13;      // a CGInterface state (m_set4FC): the store pays 75 %
    const BYTE  NPC_FUNCTION_13      = 13;      // the NPC buys the goods for nothing (prices 0)
    const BYTE  COS_TYPE_TRANSPORT   = 1;
    const int   TRADE_SCALE_FULL_COS = 5;       // scale 5: as much as the transport COS holds
    const double TRADE_SCALE_POINT   = 348.0;
    const DWORD EDIT_STYLE_NUMBER    = 3;
    const float SELL_RATE_STATE_13   = 0.75f;

    CIFWnd* InterfaceWindow(int nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    // A count of gold amount as the grouped decimal text of a price line.
    void SetAmountText(CIFWnd* pLine, __int64 n64Amount)
    {
        LWString strAmount;
        FormatInt64Grouped(&strAmount, n64Amount, 3, NULL);
        pLine->SetText(FormatToStaticWString(L"%s", strAmount.c_str()));
    }

    // The trade scale rows of the combo: three on a tagged server login, else five.
    void FillTradeScales(CIFComboBox* pCombo)
    {
        static const wchar_t* const s_apszScales[] =
        {
            L"UIIT_STT_TRADE_TRADESCALE1", L"UIIT_STT_TRADE_TRADESCALE2", L"UIIT_STT_TRADE_TRADESCALE3",
            L"UIIT_STT_TRADE_TRADESCALE4", L"UIIT_STT_TRADE_TRADESCALE5",
        };
        const int nScales = g_Game.m_settings.bTaggedServerLogin ? 3 : 5;
        pCombo->SetMaxVisibleItems(nScales);
        pCombo->SetLayoutValue1(1);
        for ( int i = 0; i < nScales; ++i )
            pCombo->AppendItem(g_TextStringManager.GetText(s_apszScales[i])->c_str());
    }

    // The highest combo row (scale - 1).
    int LastTradeScaleRow()
    {
        return g_Game.m_settings.bTaggedServerLogin ? 2 : 4;
    }

    // The trade-scale divisor of the local player's level: levelgold * 10 / 8.
    DWORD LevelGoldDivisor()
    {
        const BYTE byLevel = g_pLocalPlayer->GetMaxLevel();
        return (10 * g_GlobalDataManager.GetLevelGoldData(byLevel)->dwGold) >> 3;
    }

    // The quantity edit: the count, numbers only, up to n64Max, focused.
    void SetupQuantityEdit(CIFEdit* pEdit, DWORD nCount, __int64 n64Max)
    {
        pEdit->SetText(FormatToStaticWString(L"%d", nCount));
        pEdit->SetHighlighted(1);
        pEdit->AddEditStyle(EDIT_STYLE_NUMBER);
        pEdit->SetClampToMin(0);
        pEdit->SetClampToMax(1);
        pEdit->SetMaxNumber(n64Max);
        pEdit->SetFocusWindow();
    }
}

// 0x74E040
CIFSpecialtyDeal::CIFSpecialtyDeal()   // : CIFMainFrame() (0x816F20)
    : m_pItem(NULL),
      m_pPackage(NULL),
      m_dwCosRefId(0),
      m_bBuying(0),
      m_nCount(0),
      m_n64UnitPrice(0),
      m_n64SellUnitPrice(0),
      m_n64SellTotal(0),
      m_bDealing(0),
      m_nDealt(0),
      m_nSrcArea(0),
      m_nSrcSlot(0),
      m_nDstArea(0),
      m_nDstSlot(0),
      m_bScaleChangeEnabled(1),
      m_dwSimpleMsgBoxId(0)
{
}

// 0x74E0F0 (scalar deleting 0x74E470, CTextBoard thunk 0x74E3E0): ~CIFMainFrame (0x816F60).
CIFSpecialtyDeal::~CIFSpecialtyDeal()
{
}

// 0x74E400
CIFSpecialtyDeal* CIFSpecialtyDeal::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSpecialtyDeal));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSpecialtyDeal();
}

// 0x74E010
void CIFSpecialtyDeal::DestroyObject(CIFSpecialtyDeal* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSpecialtyDeal();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x74E0E0)
void* CIFSpecialtyDeal::GetClassMetadataAddress()
{
    return &g_CIFSpecialtyDealRuntimeClass;
}

// slot 1 (0x74E3F0): the dword at record+0x0C (0xEEBAC0).
INT_PTR CIFSpecialtyDeal::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSpecialtyDealRuntimeClass.pParent;
}

// slot 3 (0x74E030)
void* CIFSpecialtyDeal::GetSharedDispatchMetadata()
{
    return &g_CIFSpecialtyDealMessageMap;
}

// slot 5 (0x74E490)
void CIFSpecialtyDeal::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_DEAL_TIMEOUT )
        return;
    BSDebugOutput(s_szTimeoutLog);
    CloseDeal();
}

// slot 10 (0x74EDD0)
char CIFSpecialtyDeal::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// slot 43 (0x74E110)
char CIFSpecialtyDeal::CloseWindow()
{
    if ( m_bDealing )
        return 0;
    g_pCGInterface->ShowSpecialtyDeal(0);
    return 1;
}

// 0x74E130
void CIFSpecialtyDeal::SetTransactionValues(int nSrcArea, int nSrcSlot, int nDstArea, int nDstSlot)
{
    m_nSrcArea = nSrcArea;
    m_nSrcSlot = nSrcSlot;
    m_nDstArea = nDstArea;
    m_nDstSlot = nDstSlot;
}

// 0x74E180
void CIFSpecialtyDeal::SetDealing(BYTE bDealing)
{
    m_bDealing = bDealing;
    if ( bDealing == 1 )
    {
        m_resource.FindValueByKey(CONTROL_QUANTITY, true)->SetEnabled(0);
        m_resource.FindValueByKey(CONTROL_TRADE_SCALE, true)->SetEnabled(0);
    }
}

// 0x74E1D0
void CIFSpecialtyDeal::CloseDeal()
{
    if ( m_dwSimpleMsgBoxId )
    {
        CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(m_dwSimpleMsgBoxId));
        if ( pBox->GetParam(s_szMsgType) == MSG_TYPE_PROGRESS )
        {
            g_pCGInterface->CloseSimpleMsgBox(m_dwSimpleMsgBoxId);
            m_dwSimpleMsgBoxId = 0;
        }
    }
    SetDealing(0);
    CloseWindow();
}

// 0x74E230
int CIFSpecialtyDeal::CalculateTradeScale(unsigned __int64 n64Total)
{
    const DWORD dwDivisor = LevelGoldDivisor();
    float fRarityFactor = 1.0f;
    const DWORD dwRarity = g_GlobalDataManager.GetCharacterData(m_dwCosRefId)->dwRarity;
    if ( dwRarity == 1 )
        fRarityFactor = 40.0f;
    else if ( dwRarity == 2 )
        fRarityFactor = 30.0f;

    // Not in the original (fix): the points come from the total passed in: total / unit price is the quantity it buys
    // (348 is TRADE_SCALE_POINT, the same constant OnTradeScaleChanged inverts). With a zero
    // unit price the current quantity stands in.
    const DWORD dwCount = m_n64UnitPrice
        ? (DWORD)(n64Total / (unsigned __int64)m_n64UnitPrice)
        : m_nCount;
    const DWORD dwPoints = (DWORD)(348 * dwCount) / dwDivisor;
    const __int64 n64Points = (__int64)((double)dwPoints / (40.0 / fRarityFactor));
    if ( !n64Points )
        return 0;

    const int nLast = g_GlobalDataManager.GetTradeScaleCount() - 1;
    for ( int i = 0; i < nLast; ++i )
        if ( (DWORD)n64Points <= g_GlobalDataManager.GetTradeScaleLimit(i) )
            return i;
    return nLast;
}

// 0x74E350
int CIFSpecialtyDeal::OnMessageBoxResult(DWORD dwBoxId, int nResult)
{
    if ( m_dwSimpleMsgBoxId != dwBoxId
         && !BSAssertDialog(919, s_szSourceFile, "m_dwSimpleMsgBoxID == wParam") )
        __debugbreak();
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(dwBoxId));
    if ( pBox->GetParam(s_szMsgType) != MSG_TYPE_PROGRESS || nResult )
    {
        g_pCGInterface->CloseSimpleMsgBox(dwBoxId);
        m_dwSimpleMsgBoxId = 0;
        return 1;
    }
    CloseDeal();
    return 1;
}

// 0x74E900
void CIFSpecialtyDeal::ShowPurchaseProgress()
{
    if ( m_dwSimpleMsgBoxId )
        return;
    const LWString* pText = g_TextStringManager.GetText(L"UIIT_MSG_SPECIALTY_ALLBUY_PROGRESS_WINDOW");
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
        g_pCGInterface, LWString(pText->c_str()), LWString(L"UIIT_STT_EVENTGUIDE"), 2, this);
    pBox->SetParam(s_szMsgType, MSG_TYPE_PROGRESS);
    pBox->AddToTopLevelList();
    m_dwSimpleMsgBoxId = pBox->m_dwPayloadWndId;
}

// 0x74E4C0
void CIFSpecialtyDeal::SetupItemPurchase(CSOItem* pItem, DWORD dwCosRefId)
{
    if ( !pItem || !g_GlobalDataManager.FindCharacterDataOnDemand(dwCosRefId) )
        return;
    m_pItem      = pItem;
    m_dwCosRefId = dwCosRefId;
    SItemRecord* pRecord = pItem->GetRefObjData();
    InterfaceWindow(WND_SPECIALTY_STORE);   // looked up and dropped by the original
    m_bBuying      = 1;
    m_nCount       = pItem->GetOverlapCount();
    m_n64UnitPrice = (__int64)pRecord->qwPrice;

    m_resource.FindValueByKey(CONTROL_22, true)->FontTexture().SetAllColorSlots(COLOR_CAPTION_GREY);
    m_resource.FindValueByKey(CONTROL_23, true)->FontTexture().SetAllColorSlots(COLOR_CAPTION_GREY);
    CIFEdit*     pEdit      = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY, true));
    CIFWnd*      pPrice     = m_resource.FindValueByKey(CONTROL_PRICE, true);
    CIFWnd*      pSellPrice = m_resource.FindValueByKey(CONTROL_SELL_PRICE, true);
    CIFWnd*      pProfit    = m_resource.FindValueByKey(CONTROL_PROFIT, true);
    CIFComboBox* pScales    = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_TRADE_SCALE, true));
    m_resource.FindValueByKey(CONTROL_TITLE, true)->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());

    const __int64 n64Gold = g_pCGInterface->GetMainPopup()->GetInventory()->m_n64Gold;
    SetupQuantityEdit(pEdit, m_nCount, n64Gold / m_n64UnitPrice);
    const unsigned __int64 n64Total = (unsigned __int64)m_nCount * m_n64UnitPrice;
    SetAmountText(pPrice, n64Total);
    pSellPrice->SetText(L"");
    pProfit->SetText(L"");
    CalculateTradeScale(n64Total);   // result dropped
    FillTradeScales(pScales);
    SetScaleChangeEnabled(0);
    SetScaleChangeEnabled(1);
}

// 0x74EE30
void CIFSpecialtyDeal::SetupSpecialtyPurchase(CSOPackageItem* pPackage, DWORD dwCosRefId)
{
    if ( !pPackage || !g_GlobalDataManager.FindCharacterDataOnDemand(dwCosRefId) )
        return;
    m_pPackage   = pPackage;
    m_dwCosRefId = dwCosRefId;
    InterfaceWindow(WND_SPECIALTY_STORE);   // looked up and dropped by the original
    m_bBuying = 1;

    // A package of several items is bought five at a time; a single item package by the stack of its
    // scrap row (a stackable consumable without a fixed count: its maximum stack). Without a matching
    // row the count keeps its value.
    if ( pPackage->HasSeveralItems() )
    {
        m_nCount = 5;
    }
    else
    {
        LVector<CRefScrapOfPackageItemData*>::Type& scraps = *pPackage->GetPackage()->GetItems();
        for ( LVector<CRefScrapOfPackageItemData*>::Type::iterator it = scraps.begin(); it != scraps.end(); ++it )
        {
            const SRefScrapOfPackageItemData& scrap = (*it)->m_Data;
            CSOItem* pFirst = pPackage->GetItems()->front();
            if ( (DWORD)scrap.nScrapItemID != pFirst->GetRefObjData()->dwID )
                continue;
            if ( !STypeID(pFirst->GetRefObjData()->wTypeBits).IsExpendable() || scrap.nB )
                m_nCount = 5;
            else
                m_nCount = pFirst->GetRefObjData()->dwExt1C0;
        }
    }

    m_n64UnitPrice = pPackage->GetPackage()->GetPaymentData().allPrice[0];
    CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
    if ( pNpcWindow->GetTalk() )
        m_n64UnitPrice = (DWORD)pNpcWindow->GetTalk()->GetDiscountedPrice(m_n64UnitPrice, true);   // low dword kept

    m_resource.FindValueByKey(CONTROL_22, true)->FontTexture().SetAllColorSlots(COLOR_CAPTION_GREY);
    m_resource.FindValueByKey(CONTROL_23, true)->FontTexture().SetAllColorSlots(COLOR_CAPTION_GREY);
    CIFEdit*     pEdit      = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY, true));
    CIFWnd*      pPrice     = m_resource.FindValueByKey(CONTROL_PRICE, true);
    CIFWnd*      pSellPrice = m_resource.FindValueByKey(CONTROL_SELL_PRICE, true);
    CIFWnd*      pProfit    = m_resource.FindValueByKey(CONTROL_PROFIT, true);
    CIFComboBox* pScales    = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_TRADE_SCALE, true));
    m_resource.FindValueByKey(CONTROL_TITLE, true)
        ->SetText(g_TextStringManager.GetText(m_pPackage->GetPackage()->GetData()->strCodeName)->c_str());

    const __int64 n64Gold = g_pCGInterface->GetMainPopup()->GetInventory()->m_n64Gold;
    SetupQuantityEdit(pEdit, m_nCount, n64Gold / m_n64UnitPrice);
    const unsigned __int64 n64Total = (unsigned __int64)m_nCount * m_n64UnitPrice;
    SetAmountText(pPrice, n64Total);
    pSellPrice->SetText(L"");
    pProfit->SetText(L"");
    CalculateTradeScale(n64Total);   // result dropped
    FillTradeScales(pScales);
    SetScaleChangeEnabled(0);
    SetScaleChangeEnabled(1);
}

// 0x74F430
void CIFSpecialtyDeal::SetupItemSale(CSOItem* pItem, DWORD dwCosRefId)
{
    if ( !pItem || !g_GlobalDataManager.FindCharacterDataOnDemand(dwCosRefId) )
        return;
    m_pItem      = pItem;
    m_dwCosRefId = dwCosRefId;
    SItemRecord* pRecord = pItem->GetRefObjData();
    CIFStoreForPackage* pStore = static_cast<CIFStoreForPackage*>(InterfaceWindow(WND_SPECIALTY_STORE));
    m_bBuying      = 0;
    m_nCount       = pItem->GetOverlapCount();
    m_n64UnitPrice = (__int64)pRecord->qwPrice;

    if ( g_pCGInterface->m_set4FC.find(INTERFACE_STATE_13) != g_pCGInterface->m_set4FC.end() )   // 0x676390 inlined
    {
        // The store pays 75 % of the price (only the low dword is kept); in a party the gain is
        // shared: (1 + 5 % per other member) / members.
        m_n64SellUnitPrice = (DWORD)(__int64)((double)(__int64)pRecord->qwPrice * SELL_RATE_STATE_13);
        m_n64SellTotal = (unsigned __int64)(SELL_RATE_STATE_13 * (double)(__int64)pRecord->qwPrice * (double)m_nCount);
        if ( g_charDependentData.IsPartyActive() )
        {
            const int nMembers = g_charDependentData.GetParty()->nMemberCount;   // 0x987040 inlined
            m_n64SellTotal = (unsigned __int64)(((double)(nMembers - 1) * 0.05f + 1.0)
                                                * (double)(__int64)m_n64SellTotal / (double)nMembers);
        }
    }
    else
    {
        m_n64SellUnitPrice = (DWORD)pStore->GetItemPrice(pRecord->dwID);   // low dword kept
        m_n64SellTotal = (unsigned __int64)m_nCount * m_n64SellUnitPrice;
    }

    m_resource.FindValueByKey(CONTROL_24, true)->FontTexture().SetAllColorSlots(COLOR_CAPTION_GREY);
    CIFEdit* pEdit      = static_cast<CIFEdit*>(m_resource.FindValueByKey(CONTROL_QUANTITY, true));
    CIFWnd*  pPrice     = m_resource.FindValueByKey(CONTROL_PRICE, true);
    CIFWnd*  pSellPrice = m_resource.FindValueByKey(CONTROL_SELL_PRICE, true);
    CIFWnd*  pProfit    = m_resource.FindValueByKey(CONTROL_PROFIT, true);
    CIFWnd*  pScales    = m_resource.FindValueByKey(CONTROL_TRADE_SCALE, true);
    m_resource.FindValueByKey(CONTROL_TITLE, true)->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());

    const __int64 n64Value = (__int64)m_nCount * m_n64UnitPrice;
    pEdit->SetText(FormatToStaticWString(L"%d", m_nCount));
    pEdit->AddEditStyle(EDIT_STYLE_NUMBER);
    pEdit->SetClampToMin(0);
    pEdit->SetClampToMax(1);
    pEdit->SetMaxNumber(m_nCount < pRecord->dwExt1C0 ? m_nCount : pRecord->dwExt1C0);
    pEdit->SetHighlighted(1);
    pEdit->SetFocusWindow();

    CIF_NPCWindow* pNpcWindow = static_cast<CIF_NPCWindow*>(g_pCGInterface->GetNpcWindow());
    if ( pNpcWindow->GetTalk()->HasFunction(NPC_FUNCTION_13) )
    {
        pPrice->SetText(FormatToStaticWString(L"%d", 0));
        SetAmountText(pSellPrice, m_n64SellTotal);
        SetAmountText(pProfit, m_n64SellTotal);
    }
    else
    {
        SetAmountText(pPrice, n64Value);
        SetAmountText(pSellPrice, m_n64SellTotal);
        SetAmountText(pProfit, m_n64SellTotal - n64Value);
    }
    pScales->SetEnabled(0);
}

// 0x74E9E0 (control 30)
void CIFSpecialtyDeal::OnQuantityChanged()
{
    CIFWnd* pEdit = m_resource.FindValueByKey(CONTROL_QUANTITY, true);
    const LString strText = WideToLString(LWString(pEdit->GetText()));
    if ( strText.empty() )
        return;
    char szText[256];
    _snprintf_s(szText, sizeof(szText), _TRUNCATE, "%s", strText.c_str());   // 0x49EBF0
    const long nCount = atol(szText);
    if ( nCount < 0 )
        return;

    CIFWnd* pPrice     = m_resource.FindValueByKey(CONTROL_PRICE, true);
    CIFWnd* pSellPrice = m_resource.FindValueByKey(CONTROL_SELL_PRICE, true);
    CIFWnd* pProfit    = m_resource.FindValueByKey(CONTROL_PROFIT, true);
    m_nCount = (DWORD)nCount;
    const unsigned __int64 n64Value = (unsigned __int64)(DWORD)nCount * m_n64UnitPrice;
    SetAmountText(pPrice, n64Value);
    if ( m_bBuying )
    {
        int nScale = CalculateTradeScale(n64Value);
        if ( nScale < 1 )
            nScale = 1;
        CIFComboBox* pScales = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_TRADE_SCALE, true));
        SetScaleChangeEnabled(0);
        int nRow = nScale - 1;
        if ( nRow > LastTradeScaleRow() )
            nRow = LastTradeScaleRow();
        pScales->SetCurrentSelection(nRow);
        SetScaleChangeEnabled(1);
    }
    else
    {
        const unsigned __int64 n64Sell = (unsigned __int64)m_n64SellUnitPrice * m_nCount;
        SetAmountText(pSellPrice, n64Sell);
        SetAmountText(pProfit, n64Sell - n64Value);
    }
}

// 0x74FCE0 (control 34)
void CIFSpecialtyDeal::OnTradeScaleChanged(const int* pInfo, int /*nArg2*/)
{
    if ( !m_bScaleChangeEnabled )
        return;
    const int   nScale    = pInfo[3] + 1;
    const DWORD dwDivisor = LevelGoldDivisor();
    DWORD dwCount = 0;
    unsigned __int64 n64Total;
    SCOSInfo* pTransport = g_pLocalPlayer->GetCosDataMgr()->FindCosByType(COS_TYPE_TRANSPORT);

    if ( nScale == TRADE_SCALE_FULL_COS )
    {
        // As much as the transport COS holds of the package's item.
        if ( pTransport && !m_pPackage->HasSeveralItems() )
            dwCount = pTransport->dwItemCount * m_pPackage->GetItems()->front()->GetRefObjData()->dwExt1C0;
        n64Total = (unsigned __int64)m_n64UnitPrice * dwCount;
    }
    else
    {
        // The total that reaches the scale's upper limit, then the quantity it buys (capped by the
        // transport COS).
        const int nLimit = (int)g_GlobalDataManager.GetTradeScaleLimit(nScale) + 1;
        int nRarityFactor = 1;
        const DWORD dwRarity = g_GlobalDataManager.GetCharacterData(m_dwCosRefId)->dwRarity;
        if ( dwRarity == 1 )
            nRarityFactor = 40;
        else if ( dwRarity == 2 )
            nRarityFactor = 30;
        n64Total = (unsigned __int64)(__int64)((double)nLimit / TRADE_SCALE_POINT * (double)m_n64UnitPrice
                                               * (double)(int)dwDivisor * (40.0 / (double)nRarityFactor));
        dwCount = (DWORD)(((__int64)n64Total - 1) / m_n64UnitPrice);
        if ( pTransport && !m_pPackage->HasSeveralItems() )
        {
            const DWORD dwCapacity = pTransport->dwItemCount
                                   * m_pPackage->GetItems()->front()->GetRefObjData()->dwExt1C0;
            if ( dwCapacity < dwCount )
            {
                dwCount  = dwCapacity;
                n64Total = (unsigned __int64)dwCapacity * m_n64UnitPrice;
            }
        }
    }

    int nShownScale = CalculateTradeScale(n64Total);
    if ( nShownScale < 1 )
        nShownScale = 1;
    CIFComboBox* pScales = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_TRADE_SCALE, true));
    SetScaleChangeEnabled(0);
    int nRow = nShownScale - 1;
    if ( nRow > LastTradeScaleRow() )
        nRow = LastTradeScaleRow();
    pScales->SetCurrentSelection(nRow);
    SetScaleChangeEnabled(1);
    m_resource.FindValueByKey(CONTROL_QUANTITY, true)->SetText(FormatToStaticWString(L"%d", dwCount));
    // The original passes stale stack slots for the two values of this debug line.
    BSDebugOutput(s_szScaleLog, nScale, (double)(__int64)n64Total);
}

// 0x74FBF0 (control 40)
void CIFSpecialtyDeal::OnOkClicked()
{
    if ( !m_bBuying )
    {
        if ( !m_nCount )
        {
            CloseWindow();
            return;
        }
        if ( m_pItem && m_pItem->GetOverlapCount() < m_nCount )
            ShowPurchaseProgress();
    }
    else
    {
        if ( !m_pPackage )
        {
            CloseWindow();
            return;
        }
        if ( m_pPackage->HasSeveralItems() || !m_nCount )
            return;
        // One stack of the package's scrap row at a time.
        const CRefScrapOfPackageItemData* pScrap = m_pPackage->GetPackage()->GetItems()->front();
        if ( (DWORD)pScrap->m_Data.nB < m_nCount )
            ShowPurchaseProgress();
    }
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_OK, true))->SetEnabled(0);
    SetDealing(1);
    AddDealCount(0);
}

// 0x74F960
void CIFSpecialtyDeal::AddDealCount(int nAdded)
{
    CIFStoreForPackage* pStore = static_cast<CIFStoreForPackage*>(InterfaceWindow(WND_SPECIALTY_STORE));
    if ( (!IsVisible() || m_bDealing != 1)
         && !BSAssertDialog(397, s_szSourceFile, "IsShowGWnd() && m_bDealing == true") )
        __debugbreak();
    if ( m_nCount < m_nDealt + nAdded
         && !BSAssertDialog(399, s_szSourceFile, "( %d >= 0 ) && ( %d >= %d+%d )", nAdded) )
        __debugbreak();
    m_nDealt += nAdded;
    if ( m_nCount == m_nDealt )
    {
        CloseDeal();
        return;
    }

    // The next move: the rest, at most one stack. While the magic state 6 is on, buying from a store
    // of trade goods is refused.
    const DWORD dwLeft = m_nCount - m_nDealt;
    DWORD dwStack;
    if ( !m_pPackage )
        dwStack = m_pItem->GetOverlapCount();
    else
        dwStack = m_pPackage->GetItems()->front()->GetOverlapCount();
    const bool bRefused = static_cast<CIFMagicStateBoard*>(InterfaceWindow(WND_MAGIC_STATE))->HasState(MAGIC_STATE_KIND_6, 0)
                          && m_bBuying == 1 && pStore->HasTradeGoods();
    if ( bRefused )
    {
        g_pCGInterface->ShowSystemMessageByType(MSG_TYPE_ERROR,
            g_TextStringManager.GetText(L"UIIT_MSG_SPECIALTY_ERR_TRADESHOP")->c_str());
        CloseDeal();
        return;
    }
    const DWORD dwQuantity = (dwLeft < dwStack) ? dwLeft : dwStack;
    g_pCGInterface->SendItemMovePacket(m_nSrcArea, m_nSrcSlot, m_nDstArea, m_nDstSlot, dwQuantity, 0);
    KillTimer(TIMER_DEAL_TIMEOUT);
    AddTimer(TIMER_DEAL_TIMEOUT, DEAL_TIMEOUT_MS);
}
