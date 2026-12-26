#include "CIFSilkBuyList.h"
#include "CIFScrollManager.h"
#include "CIFComboBox.h"
#include "CIFStatic.h"
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "CTextStringManager.h"                 // g_TextStringManager
#include "MsgStreamBuffer.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC588 (registered at 0xD72980): "CIFSilkBuyList", sizeof 0x498, base CIFItemMallShop.
SGWndRuntimeClass g_CIFSilkBuyListRuntimeClass("CIFSilkBuyList", CIFSilkBuyList::CreateObject,
                                               CIFSilkBuyList::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                               sizeof(CIFSilkBuyList), 0);

// 0xDCB820: the CIFSilkBuyList message map (the period combo -> RequestSilkInquiry).
BEGIN_MSGMAP(CIFSilkBuyList, CIFItemMallShop)
    MSGMAP_ENTRY(0x1, 0x0, 28, 28, MSGSIG_V, CIFSilkBuyList::RequestSilkInquiry)                 // 0x7D40C0
    MSGMAP_NULL_ENTRY(0x2, 0x806f, 70, 70, MSGSIG_V_MESSAGE_HWND)
END_MSGMAP()

namespace
{
    const BYTE  SHOP_TYPE_SILK_BUY_LIST = 10;
    const WORD  kSilkHistoryOpcode      = 0x711A;
    const BYTE  CATEGORY_BOUGHT         = 1;      // the first byte of 0x711A
    const int   PERIOD_LAST             = 3;      // the combo's entries: one day .. three months
    const int   PERIOD_COUNT            = 4;

    const int   CONTROL_TOTAL           = 26;
    const int   CONTROL_HEADER          = 30;
    const int   CONTROL_LIST            = 34;
    const int   CONTROL_TITLE           = 40;
    const int   CONTROL_PERIOD_COMBO    = 70;
    const int   CONTROL_ROW             = 80;
    const int   LIST_ROW_HEIGHT         = 23;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x7D5AE0
CIFSilkBuyList::CIFSilkBuyList()   // : CIFItemMallShop() (0x7CE1E0)
    : m_pList(NULL),
      m_bRequestPending(0),
      m_nPeriod(0),
      m_nTotal(0),
      m_pTotalText(NULL),
      m_dwReserved48C(0),
      m_pPeriodCombo(NULL),
      m_pTitle(NULL)
{
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i] = NULL;
    for ( int i = 0; i < HEADER_COUNT; ++i )
        m_apHeaders[i] = NULL;
}

// 0x7D5A10 (scalar deleting 0x7D5BE0)
CIFSilkBuyList::~CIFSilkBuyList()
{
    // m_mapBuyHistory destroyed by the member; ~CIFItemMallShop (0x7CDFE0) - implicit.
}

// 0x7D5C00
CIFSilkBuyList* CIFSilkBuyList::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSilkBuyList));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSilkBuyList();
}

// 0x7D3B60
void CIFSilkBuyList::DestroyObject(CIFSilkBuyList* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSilkBuyList();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D5AB0)
void* CIFSilkBuyList::GetClassMetadataAddress()
{
    return &g_CIFSilkBuyListRuntimeClass;
}

// slot 1 (0x7D5AD0): the dword at record+0x0C (0xEEC594).
INT_PTR CIFSilkBuyList::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSilkBuyListRuntimeClass.pParent;
}

// slot 3 (0x7D3B80)
void* CIFSilkBuyList::GetSharedDispatchMetadata()
{
    return &g_CIFSilkBuyListMessageMap;
}

// 0x7D40C0
void CIFSilkBuyList::RequestSilkInquiry()
{
    const int nPeriod = m_pPeriodCombo->m_nSelection;   // inline 0x6321C0
    if ( nPeriod < 0 || nPeriod > PERIOD_LAST )
        return;
    m_bRequestPending = 1;
    m_pSilkInquiryContent->SetText(Text(L"UIIT_MSG_SILK_INQUIRY_WAIT"));
    BYTE byPeriod = (BYTE)(nPeriod + 1);
    if ( !BeginNetRequest(kSilkHistoryOpcode, FALSE) )
        return;
    CMsgStreamBuffer msg(kSilkHistoryOpcode);
    BYTE byCategory = CATEGORY_BOUGHT;
    msg.WriteBytes(&byCategory, 1);
    msg.WriteBytes(&byPeriod, 1);
    SendNetMessage(&msg);
}

// slot 10 (0x7D4940)
char CIFSilkBuyList::OnCreate(int nParam)
{
    CIFItemMallShop::OnCreate(nParam);
    m_nTotal = 0;
    m_bRequestPending = 0;
    m_mapBuyHistory.clear();
    m_list3FC.clear();
    m_list3D8.clear();
    SetShopType(SHOP_TYPE_SILK_BUY_LIST);
    m_resource.CreateControlsFromLayout(LString("SilkUseList"), this);
    m_resource.CreateControlsFromLayout(LString("BuySilkPeriodCombo"), this);

    m_pPeriodCombo = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_PERIOD_COMBO, true));
    m_pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(1);
    m_pTitle->SetText(Text(L"UIIT_STT_SILK_INQUIRY_MONTH_SILK"));

    for ( int i = 0; i < HEADER_COUNT; ++i )
        m_apHeaders[i] = m_resource.FindValueByKey(CONTROL_HEADER + i, true);
    m_apHeaders[0]->SetLayoutValue1(1);
    m_apHeaders[0]->SetLayoutValue2(1);
    m_apHeaders[0]->SetText(Text(L"UIIT_STT_SILK_INQUIRY_NUMBER"));
    m_apHeaders[1]->SetLayoutValue1(1);
    m_apHeaders[1]->SetLayoutValue2(1);
    m_apHeaders[1]->SetText(Text(L"UIIT_STT_SILK_INQUIRY_CHARGE_SILK"));
    m_apHeaders[2]->SetLayoutValue1(1);
    m_apHeaders[2]->SetLayoutValue2(1);
    m_apHeaders[2]->SetText(Text(L"UIIT_STT_SILK_INQUIRY_DATE"));

    CreateSilkInquiryContent();
    CreateSilkInquiryButton();

    m_nPeriod = 0;
    m_pPeriodCombo->SetMaxVisibleItems(PERIOD_COUNT);
    m_pPeriodCombo->SetLayoutValue1(1);
    m_pPeriodCombo->SetLayoutValue2(1);
    m_pPeriodCombo->AppendItem(Text(L"UIIT_CTL_SILK_INQUIRY_ONEDAY"));
    m_pPeriodCombo->AppendItem(Text(L"UIIT_CTL_SILK_INQUIRY_WEEK"));
    m_pPeriodCombo->AppendItem(Text(L"UIIT_CTL_SILK_INQUIRY_MONTH"));
    m_pPeriodCombo->AppendItem(Text(L"UIIT_CTL_SILK_INQUIRY_THREE_MONTH"));
    m_pPeriodCombo->SetCurrentSelection(m_nPeriod);

    CreateLabeledTabs(1, Text(L"UIIT_CTL_SILK_INQUIRY"));
    SelectTab(0);

    m_pTotalText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_TOTAL, true));
    m_pTotalText->SetTextFormatted(L"%d%s", m_nTotal, Text(L"UIIT_STT_ROLL_OF_CLOTH"));   // 0xDA2AA4 / 0xD9B63C

    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    m_pList->SetRowHeight(LIST_ROW_HEIGHT);
    m_pList->SetVisibleItemCount(ROW_COUNT);
    m_pList->SetTopOffset(0);
    m_pList->ConfigureMargins(0, 0);
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i] = m_resource.FindValueByKey(CONTROL_ROW + i, true);
    m_pList->ClearItemList();
    return 1;
}
