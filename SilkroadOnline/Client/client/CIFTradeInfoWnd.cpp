#include "CIFTradeInfoWnd.h"
#include "CIFTradeInfoWndStoreSlot.h"
#include "CIFTradeInfoWndQuotationSlot.h"
#include "CIFVerticalScroll.h"
#include "CIFBarWnd.h"
#include "CIFButton.h"
#include "CGFontTexture.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CItemData.h"
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7B68 (registered at 0xD65F50): "CIFTradeInfoWnd", sizeof 0x800, base CIFMainFrame.
SGWndRuntimeClass g_CIFTradeInfoWndRuntimeClass("CIFTradeInfoWnd", CIFTradeInfoWnd::CreateObject,
                                                CIFTradeInfoWnd::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                                sizeof(CIFTradeInfoWnd), 0);

// 0xD8A720: the CIFTradeInfoWnd message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFTradeInfoWnd, CIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFTradeInfoWnd::OnKeyDown)    // 0x567100
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CIFTradeInfoWnd::RequestQuotations)                 // 0x569DD0
    MSGMAP_ENTRY(0x1, 0x0, 21, 21, MSGSIG_V, CIFTradeInfoWnd::OnStoreSlotClicked)                // 0x569430
    MSGMAP_ENTRY(0x2, 0x1, 35, 35, MSGSIG_V_MESSAGE_HWND, CIFTradeInfoWnd::OnStoreScroll)        // 0x569AA0
    MSGMAP_ENTRY(0x2, 0x1, 36, 36, MSGSIG_V_MESSAGE_HWND, CIFTradeInfoWnd::OnQuotationScroll)    // 0x569AE0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\iftradeinfo.txt";

    const int  HEADER_ALIGN_LEFT     = 0;
    const int  HEADER_ALIGN_CENTRE   = 1;
    const DWORD HEADER_TEXT_STYLE    = 1;
    const int  STORE_TEXT_ALIGN      = 0;
}

// 0x5699B0
CIFTradeInfoWnd::CIFTradeInfoWnd()   // : CIFMainFrame() (0x816F20)
    : m_pStoreScroll(NULL)
    , m_pQuotationScroll(NULL)
    , m_pSelectedStore(NULL)
{
}

// 0x569C50 (scalar deleting 0x569F00): the lists and vectors, then ~CIFMainFrame (0x816F60).
CIFTradeInfoWnd::~CIFTradeInfoWnd()
{
}

// 0x569BE0
CIFTradeInfoWnd* CIFTradeInfoWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTradeInfoWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTradeInfoWnd();
}

// 0x566F10
void CIFTradeInfoWnd::DestroyObject(CIFTradeInfoWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTradeInfoWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x569A70)
void* CIFTradeInfoWnd::GetClassMetadataAddress()
{
    return &g_CIFTradeInfoWndRuntimeClass;
}

// slot 1 (0x569A90): the dword at record+0x0C (0xEE7B74).
INT_PTR CIFTradeInfoWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTradeInfoWndRuntimeClass.pParent;
}

// slot 3 (0x566FB0)
void* CIFTradeInfoWnd::GetSharedDispatchMetadata()
{
    return &g_CIFTradeInfoWndMessageMap;
}

// slot 4 (0x566FC0)
int CIFTradeInfoWnd::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( nId < CONTROL_STORE_SLOT_FIRST || nId > CONTROL_STORE_SLOT_LAST )
        return -1;
    return CONTROL_STORE_SLOT_FIRST;
}

// slot 5 (0x5670C0)
void CIFTradeInfoWnd::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_REQUEST )
        return;
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_REQUEST, true))->SetEnabled(true);
    KillTimer(TIMER_REQUEST);
}

// slot 10 (0x569F20)
char CIFTradeInfoWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("SlotList"), this);

    for ( int nHeader = CONTROL_HEADER_FIRST; nHeader <= CONTROL_HEADER_LAST; ++nHeader )
    {
        CIFBarWnd* pHeader = static_cast<CIFBarWnd*>(m_resource.FindValueByKey(nHeader, true));
        pHeader->SetTextAlignment(HEADER_ALIGN_LEFT, HEADER_ALIGN_CENTRE);
        pHeader->AddTextStyle(HEADER_TEXT_STYLE);
    }
    m_resource.FindValueByKey(CONTROL_REQUEST, true)->FontTexture().AddMaskSlot(CGFontTexture::SLOT_ALL,
                                                                                 CGFontTexture::STYLE_SHADOW);

    // The special NPCs whose title text exists are the stores.
    LVector<DWORD>::Type vecNpcIds;
    g_GlobalDataManager.CollectSpecialNpcIds(&vecNpcIds);
    for ( size_t i = 0; i < vecNpcIds.size(); ++i )
    {
        const DWORD dwNpcId = vecNpcIds[i];
        if ( !GetNpcTitle(dwNpcId).empty() )
            m_vecStoreNpcIds.push_back(dwNpcId);
    }

    // The store rows show the first stores.
    for ( size_t nRow = 0; nRow < VISIBLE_ROWS; ++nRow )
    {
        CIFTradeInfoWndStoreSlot* pSlot = static_cast<CIFTradeInfoWndStoreSlot*>(
            m_resource.FindValueByKey(CONTROL_STORE_SLOT_FIRST + (int)nRow, true));
        m_lstStoreSlots.push_back(pSlot);
        if ( nRow < m_vecStoreNpcIds.size() )
        {
            const DWORD dwNpcId = m_vecStoreNpcIds.at(nRow);
            pSlot->SetStore(GetNpcTitle(dwNpcId), STORE_TEXT_ALIGN, dwNpcId);
            pSlot->m_bSelectable = 1;
        }
    }
    for ( int nRow = 0; nRow < VISIBLE_ROWS; ++nRow )
    {
        m_lstQuotationSlots.push_back(static_cast<CIFTradeInfoWndQuotationSlot*>(
            m_resource.FindValueByKey(CONTROL_QUOTATION_SLOT_FIRST + nRow, true)));
    }

    m_pStoreScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_STORE_SCROLL, true));
    if ( m_lstStoreSlots.size() < m_vecStoreNpcIds.size() )
        m_pStoreScroll->SetRange(0, (int)m_vecStoreNpcIds.size() - VISIBLE_ROWS, 1);
    else
        m_pStoreScroll->SetRange(0, 0, 0);
    m_pQuotationScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_QUOTATION_SCROLL, true));
    m_pQuotationScroll->SetRange(0, 0, 0);
    return 1;
}

// slot 36 (0x566FF0)
int CIFTradeInfoWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int x, int y)
{
    const short nWheel = (short)nDelta;
    CIFVerticalScroll* pScroll;
    if ( m_resource.FindValueByKey(CONTROL_STORE_AREA, true)->HitTestPoint(x, y) )
        pScroll = m_pStoreScroll;
    else if ( m_resource.FindValueByKey(CONTROL_QUOTATION_AREA, true)->HitTestPoint(x, y) )
        pScroll = m_pQuotationScroll;
    else
        return 1;

    if ( nWheel > 0 )
        pScroll->ScrollBackward(0);
    else if ( nWheel < pScroll->m_nMax )   // the original compares with the range end (0x659130)
        pScroll->ScrollBy(0);
    return 1;
}

// slot 43 (0x5670F0)
char CIFTradeInfoWnd::CloseWindow()
{
    g_pCGInterface->ToggleTradeInfoWnd(0);
    return 0;
}

// 0x568440
LWString CIFTradeInfoWnd::GetNpcTitle(DWORD dwNpcId)
{
    const SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(dwNpcId);
    LWString strKey(pRecord->strNameStrID);
    strKey.append(L"_T", 2);
    return LWString(g_TextStringManager.GetText(strKey.c_str())->c_str());
}

// 0x5676C0
void CIFTradeInfoWnd::UpdateQuotationScroll()
{
    if ( m_vecQuotations.size() >= VISIBLE_ROWS )
        m_pQuotationScroll->SetRange(0, (int)m_vecQuotations.size() - VISIBLE_ROWS, 1);
    else
        m_pQuotationScroll->SetRange(0, 0, 0);
}

// 0x5694C0
void CIFTradeInfoWnd::RefreshStoreSlots()
{
    size_t nIndex = (size_t)m_pStoreScroll->m_nPos;
    for ( StoreSlotList::iterator it = m_lstStoreSlots.begin(); it != m_lstStoreSlots.end(); ++it )
    {
        CIFTradeInfoWndStoreSlot* pSlot = *it;
        const DWORD dwNpcId = m_vecStoreNpcIds.at(nIndex);
        pSlot->SetStore(GetNpcTitle(dwNpcId), STORE_TEXT_ALIGN, dwNpcId);
        pSlot->m_bSelectable = 1;
        if ( ++nIndex >= m_vecStoreNpcIds.size() )
            return;
    }
}

// 0x5696C0
void CIFTradeInfoWnd::FillQuotationSlots()
{
    size_t nIndex = (size_t)m_pQuotationScroll->m_nPos;
    for ( QuotationSlotList::iterator it = m_lstQuotationSlots.begin(); it != m_lstQuotationSlots.end(); ++it )
    {
        const STradeQuotation& quotation = m_vecQuotations.at(nIndex);
        CItemData* pItem = g_GlobalDataManager.FindItemDataOnDemand(quotation.dwRefItemId);
        const LWString strStoreTitle = GetNpcTitle(pItem->GetRecord()->dwShopNpcID);
        (*it)->SetQuotation(pItem->GetRecord()->strNameStrID, strStoreTitle, quotation.wPriceRate);
        if ( ++nIndex >= m_vecQuotations.size() )
            return;
    }
}

// 0x567100
int CIFTradeInfoWnd::OnKeyDown(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    CloseWindow();
    return 1;
}

// 0x569430
void CIFTradeInfoWnd::OnStoreSlotClicked()
{
    const int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( StoreSlotList::iterator it = m_lstStoreSlots.begin(); it != m_lstStoreSlots.end(); ++it )
    {
        CIFTradeInfoWndStoreSlot* pSlot = *it;
        if ( pSlot->GetControlId() != nSenderId )
            continue;
        if ( m_pSelectedStore )
            m_pSelectedStore->SetSelected(false);
        m_pSelectedStore = pSlot;
        if ( !pSlot->SetSelected(true) )
            m_pSelectedStore = NULL;
    }
}

// 0x569DD0
void CIFTradeInfoWnd::RequestQuotations()
{
    if ( !m_pSelectedStore )
        return;
    m_vecQuotations.clear();
    g_InterfaceNetSender.SendRequest74D4(m_pSelectedStore->m_dwData);
    AddTimer(TIMER_REQUEST, REQUEST_DELAY_MS);
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_REQUEST, true))->SetEnabled(false);
}

// 0x569AA0
void CIFTradeInfoWnd::OnStoreScroll(int /*nParam1*/, int /*nParam2*/)
{
    if ( m_pStoreScroll && !m_lstStoreSlots.empty() && !m_vecStoreNpcIds.empty() )
        RefreshStoreSlots();
}

// 0x569AE0
void CIFTradeInfoWnd::OnQuotationScroll(int /*nParam1*/, int /*nParam2*/)
{
    if ( m_pQuotationScroll && !m_vecQuotations.empty() )
        FillQuotationSlots();
}
