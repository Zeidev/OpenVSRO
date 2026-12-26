#include "CIFSilkRecieveList.h"
#include "CIFSilkRecieveListSlot.h"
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
// 0x00EEC5A8 (registered at 0xD72A10): "CIFSilkRecieveList", sizeof 0x4A4, base CIFItemMallShop.
SGWndRuntimeClass g_CIFSilkRecieveListRuntimeClass("CIFSilkRecieveList", CIFSilkRecieveList::CreateObject,
                                                   CIFSilkRecieveList::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                   sizeof(CIFSilkRecieveList), 0);

// 0xDCBC28: the CIFSilkRecieveList message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSilkRecieveList, CIFItemMallShop)
    MSGMAP_ENTRY(0x1, 0x0, 28, 28, MSGSIG_V, CIFSilkRecieveList::RequestSelectedPeriod)   // 0x7D5EA0
    MSGMAP_NULL_ENTRY(0x2, 0x806F, 27, 27, MSGSIG_V_MESSAGE_HWND)
    MSGMAP_NULL_ENTRY(0x2, 0x806F, 60, 60, MSGSIG_V_MESSAGE_HWND)
END_MSGMAP()

namespace
{
    const BYTE  SHOP_TYPE_SILK_LIST    = 11;
    const WORD  kSilkHistoryOpcode     = 0x711A;
    const BYTE  PERIOD_CANCEL          = 0xFF;
    const int   PERIOD_LAST            = 3;        // three months
    const int   ROW_WIDTH              = 350;
    const int   ROW_HEIGHT             = 24;
    const int   LIST_ROW_HEIGHT        = 23;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // Request 0x711A {byCategory, byPeriod}.
    void SendSilkHistoryRequest(BYTE byCategory, BYTE byPeriod)
    {
        if ( !BeginNetRequest(kSilkHistoryOpcode, FALSE) )
            return;
        CMsgStreamBuffer msg(kSilkHistoryOpcode);
        msg.WriteBytes(&byCategory, 1);
        msg.WriteBytes(&byPeriod, 1);
        SendNetMessage(&msg);
    }
}

// 0x7D5CA0
CIFSilkRecieveList::CIFSilkRecieveList()   // : CIFItemMallShop() (0x7CE1E0)
    : m_dwReserved42C(0),
      m_pLastRow(NULL),
      m_dwReserved49C(0)
{
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i] = NULL;
    for ( int i = 0; i < 3; ++i )
        m_apHeaders[i] = NULL;
    m_apPeriodCombos[0] = NULL;
    m_apPeriodCombos[1] = NULL;
}

// 0x7D5D60 (scalar deleting 0x7D5E20): ~CIFItemMallShop (0x7CDFE0).
CIFSilkRecieveList::~CIFSilkRecieveList()
{
}

// 0x7D5DB0
CIFSilkRecieveList* CIFSilkRecieveList::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSilkRecieveList));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSilkRecieveList();
}

// 0x7D5C70
void CIFSilkRecieveList::DestroyObject(CIFSilkRecieveList* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSilkRecieveList();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D5D50)
void* CIFSilkRecieveList::GetClassMetadataAddress()
{
    return &g_CIFSilkRecieveListRuntimeClass;
}

// slot 1 (0x7D5DA0): the dword at record+0x0C (0xEEC5B4).
INT_PTR CIFSilkRecieveList::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSilkRecieveListRuntimeClass.pParent;
}

// slot 3 (0x7D5C90)
void* CIFSilkRecieveList::GetSharedDispatchMetadata()
{
    return &g_CIFSilkRecieveListMessageMap;
}

// 0x7D5EA0
void CIFSilkRecieveList::RequestSelectedPeriod()
{
    // (The original reads the combo before testing the category; no category means no request.)
    if ( !m_byCategory )
        return;
    const int nPeriod = m_apPeriodCombos[m_byCategory - CATEGORY_GIFT]->m_nSelection;   // inline 0x6321C0
    if ( nPeriod < 0 || nPeriod > PERIOD_LAST )
        return;
    m_pSilkInquiryContent->SetText(Text(L"UIIT_MSG_SILK_INQUIRY_WAIT"));
    m_bRequestPending = 1;
    SendSilkHistoryRequest(m_byCategory, (BYTE)(nPeriod + 1));
}

// 0x7D6000
void CIFSilkRecieveList::CancelSilkHistoryRequest()
{
    SendSilkHistoryRequest(CATEGORY_GIFT, PERIOD_CANCEL);
}

// slot 10 (0x7D60E0)
char CIFSilkRecieveList::OnCreate(int nParam)
{
    CIFItemMallShop::OnCreate(nParam);
    m_byCategory = 0;
    m_bRequestPending = 0;
    SetShopType(SHOP_TYPE_SILK_LIST);
    m_resource.CreateControlsFromLayout(LString("SilkUseList"), this);
    m_resource.CreateControlsFromLayout(LString("RecieveSilkPeriodCombo"), this);
    for ( int i = 0; i < 2; ++i )
    {
        m_aHistoryEntries[i].clear();
        m_aHistoryRows[i].clear();
        m_anTotals[i] = 0;
    }

    m_apPeriodCombos[0] = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_GIFT_COMBO, true));
    m_apPeriodCombos[1] = static_cast<CIFComboBox*>(m_resource.FindValueByKey(CONTROL_GET_COMBO, true));
    m_pTotalText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_TOTAL, true));
    m_pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(1);

    for ( int i = 0; i < 3; ++i )
        m_apHeaders[i] = m_resource.FindValueByKey(CONTROL_HEADER + i, true);
    m_apHeaders[0]->SetLayoutValue1(1);
    m_apHeaders[0]->SetLayoutValue2(0);
    m_apHeaders[0]->SetText(Text(L"UIIT_STT_SILK_INQUIRY_NUMBER"));
    m_apHeaders[1]->SetLayoutValue1(1);
    m_apHeaders[1]->SetLayoutValue2(1);
    m_apHeaders[1]->SetText(Text(L"UIIT_STT_SILK_INQUIRY_SILK_POINT"));
    m_apHeaders[2]->SetLayoutValue1(1);
    m_apHeaders[2]->SetLayoutValue2(1);
    m_apHeaders[2]->SetText(Text(L"UIIT_STT_SILK_INQUIRY_DATE"));

    CreateSilkInquiryContent();
    CreateSilkInquiryButton();

    for ( int i = 0; i < 2; ++i )
    {
        m_abyPeriod[i] = 0;
        CIFComboBox* pCombo = m_apPeriodCombos[i];
        pCombo->SetMaxVisibleItems(4);
        pCombo->SetLayoutValue1(1);
        pCombo->SetLayoutValue2(1);
        pCombo->AppendItem(Text(L"UIIT_CTL_SILK_INQUIRY_ONEDAY"));
        pCombo->AppendItem(Text(L"UIIT_CTL_SILK_INQUIRY_WEEK"));
        pCombo->AppendItem(Text(L"UIIT_CTL_SILK_INQUIRY_MONTH"));
        pCombo->AppendItem(Text(L"UIIT_CTL_SILK_INQUIRY_THREE_MONTH"));
        pCombo->SetCurrentSelection(m_abyPeriod[i]);
    }

    CreateLabeledTabs(2, Text(L"UIIT_CTL_SILK_INQUIRY_GIFT_SILK"), Text(L"UIIT_CTL_SILK_INQUIRY_GET_SILK"));
    SelectTab(0);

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

// 0x7D65F0: the first row slot is forgotten with each cleared list (sic).
void CIFSilkRecieveList::RebuildReceiveRows(BYTE byCategory)
{
    m_byCategory = byCategory;
    if ( byCategory < CATEGORY_GIFT )
        return;

    for ( int i = 0; i < 2; ++i )
    {
        LList<CIFWnd*>::Type& rows = m_aHistoryRows[i];
        if ( rows.empty() )
            continue;
        for ( LList<CIFWnd*>::Type::iterator it = rows.begin(); it != rows.end(); ++it )
        {
            static_cast<CIFSilkRecieveListSlot*>(*it)->ClearRow();
            m_pList->ClearItemList();
        }
        m_apRows[0] = NULL;
        rows.clear();
    }

    const int nIndex = m_byCategory - CATEGORY_GIFT;
    int nTotal = 0;
    int nControlId = CONTROL_ROW;
    LList<SSilkHistoryEntry>::Type& entries = m_aHistoryEntries[nIndex];
    for ( LList<SSilkHistoryEntry>::Type::iterator it = entries.begin(); it != entries.end(); ++it, ++nControlId )
    {
        RECT rcRow = { 0, 0, ROW_WIDTH, ROW_HEIGHT };
        m_pLastRow = static_cast<CIFSilkRecieveListSlot*>(
            CGWnd::CreateWnd(this, &g_CIFSilkRecieveListSlotRuntimeClass, &rcRow, nControlId, 0));
        m_pLastRow->SetRow((WORD)it->dwNumber, it->dwSilk, it->dwPackedTime);
        m_pList->InsertItem(m_pLastRow, 1, 0);
        m_aHistoryRows[nIndex].push_back(m_pLastRow);
        nTotal += it->dwSilk;
    }
    m_anTotals[byCategory - CATEGORY_GIFT] = nTotal;
    m_pTotalText->SetTextFormatted(L"%d%s", m_anTotals[byCategory - CATEGORY_GIFT],
                                   Text(L"UIIT_STT_ROLL_OF_CLOTH"));                               // 0xDA2AA4 / 0xD9B63C
    m_bRequestPending = 0;
}

// slot 50 (0x7D6840)
void CIFSilkRecieveList::SelectTab(BYTE byTab)
{
    CIFItemMallShop::SelectTab(byTab);
    if ( byTab == 0 )
    {
        m_pTitle->SetText(Text(L"UIIT_STT_SILK_INQUIRY_MONTH_GIFT"));
        m_byCategory = CATEGORY_GIFT;
        RebuildReceiveRows(CATEGORY_GIFT);
        m_apPeriodCombos[0]->SetVisible(1);
        m_apPeriodCombos[1]->SetVisible(0);
    }
    else if ( byTab == 1 )
    {
        m_pTitle->SetText(Text(L"UIIT_STT_SILK_INQUIRY_MONTH_GET"));
        m_byCategory = CATEGORY_RECEIVED;
        RebuildReceiveRows(CATEGORY_RECEIVED);
        m_apPeriodCombos[0]->SetVisible(0);
        m_apPeriodCombos[1]->SetVisible(1);
    }
    RefreshPage();
}
