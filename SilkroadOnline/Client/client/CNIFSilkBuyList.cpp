#include "CNIFSilkBuyList.h"
#include "CIFNewItemMall.h"
#include "CNIFSilkRecieveListSlot.h"
#include "SNIFSilkCaptionHostView.h"
#include "CNIFStatic.h"
#include "CNIFScrollBar.h"
#include "CNIFComboBox.h"
#include "CNIFTabButton.h"
#include "CIFWnd.h"
#include "CGInterface.h"                        // g_pCGInterface (m_windows)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEC728: "CNIFSilkBuyList", sizeof 0x7EC, base CNIFMainFrame (registered at 0xD73250).
SGWndRuntimeClass g_CNIFSilkBuyListRuntimeClass("CNIFSilkBuyList", CNIFSilkBuyList::CreateObject,
                                                CNIFSilkBuyList::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                                sizeof(CNIFSilkBuyList), 0);

// 0xDCD4BC: the CNIFSilkBuyList message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFSilkBuyList, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSilkBuyList::OnBindControls)    // 0x7ECEF0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CNIFSilkBuyList::OnInquiryClicked)                 // 0x7ECB90
    MSGMAP_ENTRY(0x2, 0x1, 67, 67, MSGSIG_V_MESSAGE_HWND, CNIFSilkBuyList::OnScrollChanged)     // 0x7ECB20
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFSilkBuyList::OnKeyDown)   // 0x7E9BA0
END_MSGMAP()

namespace
{
    const int kItemMallWndId = 167;   // CGInterface window id of the item mall
}

// 0x7EDA00: the busy flag is left as it is.
CNIFSilkBuyList::CNIFSilkBuyList()   // : CNIFMainFrame() (0x4799C0)
    : m_pPeriodCombo(NULL),
      m_pScrollBar(NULL),
      m_dwTotal(0)
{
}

// 0x7ED660: the history map, the rows and the row list free themselves; then ~CNIFMainFrame (0x479A30).
CNIFSilkBuyList::~CNIFSilkBuyList()
{
}

// 0x7EDB00
CNIFSilkBuyList* CNIFSilkBuyList::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSilkBuyList));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSilkBuyList();
}

// 0x7E9B10
void CNIFSilkBuyList::DestroyObject(CNIFSilkBuyList* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSilkBuyList();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7ED760)
void* CNIFSilkBuyList::GetClassMetadataAddress()
{
    return &g_CNIFSilkBuyListRuntimeClass;
}

// slot 1 (0x7ED780): the dword at record+0x0C (0xEEC734).
INT_PTR CNIFSilkBuyList::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSilkBuyListRuntimeClass.pParent;
}

// slot 3 (0x7E9B70)
void* CNIFSilkBuyList::GetSharedDispatchMetadata()
{
    return &g_CNIFSilkBuyListMessageMap;
}

// slot 36 (0x7ECB40): only the low word of nDelta is tested.
int CNIFSilkBuyList::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshRows();
    return 1;
}

// slot 43 (0x7E9B80): the window itself is not hidden here.
char CNIFSilkBuyList::CloseWindow()
{
    static_cast<CIFNewItemMall*>(g_pCGInterface->m_windows.FindValueByKey(kItemMallWndId, true))->CloseHistoryWindow();
    return 1;
}

// 0x7E9BA0
int CNIFSilkBuyList::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    CloseWindow();
    return 1;
}

// 0x7ECEF0
int CNIFSilkBuyList::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pStatus      = static_cast<CNIFWnd*>(FindChildById(CONTROL_STATUS));
    m_pCaptionHost = static_cast<SNIFSilkCaptionHostView*>(FindChildById(CONTROL_CAPTION_HOST));
    m_pCaption     = m_pCaptionHost->pCaption;
    m_pCaption->SetText(g_TextStringManager.GetText(L"UIIT_STT_SILK_INQUIRY_MONTH_SILK")->c_str());
    m_pScrollBar   = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    m_pPeriodCombo = static_cast<CNIFComboBox*>(FindChildById(CONTROL_PERIOD_COMBO));
    m_pTotal       = static_cast<CNIFStatic*>(FindChildById(CONTROL_TOTAL));
    m_pTotal->SetTextFormatted(L"%d%s", m_dwTotal, g_TextStringManager.GetText(L"UIIT_STT_ROLL_OF_CLOTH")->c_str());
    static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_FIRST))->SetActive(1);
    m_pPeriodCombo->SetMaxVisibleItems(COMBO_VISIBLE_ITEMS);
    m_pPeriodCombo->SetLayoutValue1(1);
    m_pPeriodCombo->SetLayoutValue2(1);
    m_pPeriodCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_CTL_SILK_INQUIRY_ONEDAY")->c_str());
    m_pPeriodCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_CTL_SILK_INQUIRY_WEEK")->c_str());
    m_pPeriodCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_CTL_SILK_INQUIRY_MONTH")->c_str());
    m_pPeriodCombo->AppendItem(g_TextStringManager.GetText(L"UIIT_CTL_SILK_INQUIRY_THREE_MONTH")->c_str());
    m_pPeriodCombo->SetCurrentSelection(0);
    Reset();
    return 0;
}

// 0x7ECAD0
void CNIFSilkBuyList::Reset()
{
    static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_FIRST))->SetActive(1);
    m_bBusy = 0;
    m_pPeriodCombo->SetCurrentSelection(0);
    m_mapRecords.clear();   // 0x7EAE50
    ClearRows();
    UpdateScrollRange();
    RefreshRows();
}

// 0x7ECB90
void CNIFSilkBuyList::OnInquiryClicked()
{
    m_mapRecords.clear();
    ClearRows();
    UpdateScrollRange();
    RefreshRows();

    const int nSelection = m_pPeriodCombo->GetSelection();
    if ( nSelection < 0 || nSelection > MAX_PERIOD_SELECTION )
        return;
    m_bBusy = 1;
    m_pStatus->SetText(g_TextStringManager.GetText(L"UIIT_MSG_SILK_INQUIRY_WAIT")->c_str());
    BYTE byPeriod = (BYTE)(nSelection + 1);
    if ( !BeginNetRequest(OPCODE_SILK_HISTORY, FALSE) )
        return;
    CMsgStreamBuffer msg((WORD)OPCODE_SILK_HISTORY);
    BYTE byKind = HISTORY_KIND_PURCHASE;
    msg.WriteBytes(&byKind, 1);
    msg.WriteBytes(&byPeriod, 1);
    SendNetMessage(&msg);
}

// 0x7EABE0
void CNIFSilkBuyList::CancelInquiry()
{
    if ( !BeginNetRequest(OPCODE_SILK_HISTORY, FALSE) )
        return;
    CMsgStreamBuffer msg((WORD)OPCODE_SILK_HISTORY);
    msg.BeginWrite();
    BYTE byKind = HISTORY_KIND_PURCHASE;
    BYTE byPeriod = HISTORY_PERIOD_CANCEL;
    msg.WriteBytes(&byKind, 1);
    msg.WriteBytes(&byPeriod, 1);
    msg.BeginRead();
    SendNetMessage(&msg);
}

// 0x7ECB20
void CNIFSilkBuyList::OnScrollChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pScrollBar )
        RefreshRows();
}

// 0x7ED0D0
void CNIFSilkBuyList::RegisterSlot(CNIFSilkRecieveListSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFSilkRecieveListSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x7EBB70
void CNIFSilkBuyList::ClearRows()
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots.at(i)->ClearColumns();
    m_dwTotal = 0;
    m_pStatus->SetText(L"");
}

// 0x7EA6C0
void CNIFSilkBuyList::ShowNotInquired()
{
    m_pStatus->SetText(g_TextStringManager.GetText(L"UIIT_MSG_SILK_INQUIRY_NOT_INQUIRY")->c_str());
    m_bBusy = 0;
}

// 0x7EA240
void CNIFSilkBuyList::UpdateScrollRange()
{
    const int nOverflow = (int)m_mapRecords.size() - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
}

// 0x7EC5B0: the amount is added to the total even when the index was already listed.
void CNIFSilkBuyList::AddRecord(WORD wIndex, DWORD dwAmount, DWORD dwDate)
{
    m_pStatus->SetText(L"");
    if ( !wIndex )
        m_dwTotal = 0;
    SSilkHistoryRecord record;
    record.wNumber   = (WORD)(wIndex + 1);
    record.wReserved = 0;
    record.dwAmount  = dwAmount;
    record.dwDate    = dwDate;
    m_mapRecords.insert(LMap<DWORD, SSilkHistoryRecord>::Type::value_type(wIndex, record));
    m_dwTotal += dwAmount;
}

// 0x7EC630: rows past the history keep their columns (ClearRows empties them first).
void CNIFSilkBuyList::RefreshRows()
{
    DWORD dwIndex = (DWORD)m_pScrollBar->GetPos();
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++dwIndex )
    {
        if ( dwIndex >= m_mapRecords.size() )
            continue;
        LMap<DWORD, SSilkHistoryRecord>::Type::const_iterator it = m_mapRecords.find(dwIndex);
        if ( it != m_mapRecords.end() )
            m_vecSlots.at(nRow)->SetRow(it->second.wNumber, it->second.dwAmount, it->second.dwDate);
    }
    m_pTotal->SetTextFormatted(L"%d%s", m_dwTotal, g_TextStringManager.GetText(L"UIIT_STT_ROLL_OF_CLOTH")->c_str());
    m_bBusy = 0;
}
