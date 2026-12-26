#include "CNIFSilkRecieveList.h"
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
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEC748: "CNIFSilkRecieveList", sizeof 0x7E4, base CNIFMainFrame (registered at 0xD73320).
SGWndRuntimeClass g_CNIFSilkRecieveListRuntimeClass("CNIFSilkRecieveList", CNIFSilkRecieveList::CreateObject,
                                                    CNIFSilkRecieveList::DestroyObject,
                                                    &g_CNIFMainFrameRuntimeClass, sizeof(CNIFSilkRecieveList), 0);

// 0xDCD4C4: the CNIFSilkRecieveList message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFSilkRecieveList, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSilkRecieveList::OnBindControls)    // 0x7ED1E0
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CNIFSilkRecieveList::OnTabClicked)                     // 0x7ECDD0
    MSGMAP_ENTRY(0x1, 0x0, 131, 131, MSGSIG_V, CNIFSilkRecieveList::OnTabClicked)                   // 0x7ECDD0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CNIFSilkRecieveList::OnPeriodChanged)                  // 0x7ECE10
    MSGMAP_ENTRY(0x2, 0x1, 67, 67, MSGSIG_V_MESSAGE_HWND, CNIFSilkRecieveList::OnScrollChanged)     // 0x7ECD60
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFSilkRecieveList::OnKeyDown)   // 0x7E9BF0
END_MSGMAP()

namespace
{
    const int kItemMallWndId = 167;   // CGInterface window id of the item mall
}

// 0x7ED790
CNIFSilkRecieveList::CNIFSilkRecieveList()   // : CNIFMainFrame() (0x4799C0)
    : m_byKind(0xFF),
      m_dwTotal(0),
      m_pStatus(NULL),
      m_pPeriodCombo(NULL),
      m_pScrollBar(NULL)
{
}

// 0x7ED890: the history map, the rows and the row list free themselves; then ~CNIFMainFrame (0x479A30).
CNIFSilkRecieveList::~CNIFSilkRecieveList()
{
}

// 0x7ED990
CNIFSilkRecieveList* CNIFSilkRecieveList::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSilkRecieveList));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSilkRecieveList();
}

// 0x7E9B30
void CNIFSilkRecieveList::DestroyObject(CNIFSilkRecieveList* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSilkRecieveList();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7ED860)
void* CNIFSilkRecieveList::GetClassMetadataAddress()
{
    return &g_CNIFSilkRecieveListRuntimeClass;
}

// slot 1 (0x7ED880): the dword at record+0x0C (0xEEC754).
INT_PTR CNIFSilkRecieveList::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSilkRecieveListRuntimeClass.pParent;
}

// slot 3 (0x7E9BC0)
void* CNIFSilkRecieveList::GetSharedDispatchMetadata()
{
    return &g_CNIFSilkRecieveListMessageMap;
}

// slot 36 (0x7ECD80): only the low word of nDelta is tested.
int CNIFSilkRecieveList::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshRows(m_byKind);
    return 1;
}

// slot 43 (0x7E9BD0): the window itself is not hidden here.
char CNIFSilkRecieveList::CloseWindow()
{
    static_cast<CIFNewItemMall*>(g_pCGInterface->m_windows.FindValueByKey(kItemMallWndId, true))->CloseHistoryWindow();
    return 1;
}

// 0x7E9BF0
int CNIFSilkRecieveList::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    CloseWindow();
    return 1;
}

// 0x7ED1E0
int CNIFSilkRecieveList::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pCaptionHost = static_cast<SNIFSilkCaptionHostView*>(FindChildById(CONTROL_CAPTION_HOST));
    m_pCaption     = m_pCaptionHost->pCaption;
    m_pCaption->SetText(g_TextStringManager.GetText(L"UIIT_STT_SILK_INQUIRY_MONTH_GIFT")->c_str());
    m_pStatus      = static_cast<CNIFWnd*>(FindChildById(CONTROL_STATUS));
    m_pScrollBar   = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_FIRST))->SetActive(1);
    static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_SECOND))->SetActive(0);
    m_pPeriodCombo = static_cast<CNIFComboBox*>(FindChildById(CONTROL_PERIOD_COMBO));
    m_pTotal       = static_cast<CNIFStatic*>(FindChildById(CONTROL_TOTAL));
    m_pTotal->SetTextFormatted(L"%d%s", m_dwTotal, g_TextStringManager.GetText(L"UIIT_STT_ROLL_OF_CLOTH")->c_str());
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

// 0x7ECCF0
void CNIFSilkRecieveList::Reset()
{
    static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_FIRST))->SetActive(1);
    static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_SECOND))->SetActive(0);
    m_bBusy = 0;
    m_pPeriodCombo->SetCurrentSelection(0);
    m_mapRecords.clear();   // 0x7EAE90
    ClearRows();
    UpdateScrollRange();
    RefreshRows(m_byKind);
}

// 0x7ECDD0
void CNIFSilkRecieveList::OnTabClicked()
{
    m_mapRecords.clear();
    ClearRows();
    m_pPeriodCombo->SetCurrentSelection(0);
    UpdateScrollRange();
    RefreshRows(m_byKind);
}

// 0x7ECE10
void CNIFSilkRecieveList::OnPeriodChanged()
{
    m_mapRecords.clear();
    ClearRows();
    UpdateScrollRange();
    RefreshRows(m_byKind);
}

// 0x7ECD60
void CNIFSilkRecieveList::OnScrollChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pScrollBar )
        RefreshRows(m_byKind);
}

// 0x7ED3D0
void CNIFSilkRecieveList::RegisterSlot(CNIFSilkRecieveListSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFSilkRecieveListSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x7EBBE0
void CNIFSilkRecieveList::ClearRows()
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots.at(i)->ClearColumns();
    m_dwTotal = 0;
    m_pStatus->SetText(L"");
}

// 0x7EA700
void CNIFSilkRecieveList::ShowNotInquired()
{
    m_pStatus->SetText(g_TextStringManager.GetText(L"UIIT_MSG_SILK_INQUIRY_NOT_INQUIRY")->c_str());
    m_bBusy = 0;
}

// 0x7EA2A0
void CNIFSilkRecieveList::UpdateScrollRange()
{
    const int nOverflow = (int)m_mapRecords.size() - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
}

// 0x7EC750: a line of another list is ignored (the total is still restarted by line 0). The amount is
// added to the total even when the index was already listed.
void CNIFSilkRecieveList::AddRecord(WORD wIndex, DWORD dwAmount, DWORD dwDate, BYTE byKind)
{
    m_pStatus->SetText(L"");
    if ( !wIndex )
        m_dwTotal = 0;
    // As in the original: below 2 the compare is against byKind - 2, which no BYTE kind can equal.
    if ( byKind >= 2 || (int)byKind - 2 == (int)m_byKind )
    {
        SSilkHistoryRecord record;
        record.wNumber   = (WORD)(wIndex + 1);
        record.wReserved = 0;
        record.dwAmount  = dwAmount;
        record.dwDate    = dwDate;
        m_mapRecords.insert(LMap<DWORD, SSilkHistoryRecord>::Type::value_type(wIndex, record));
        m_dwTotal += dwAmount;
    }
}

// 0x7EC7F0: rows past the history keep their columns (ClearRows empties them first).
void CNIFSilkRecieveList::RefreshRows(BYTE byKind)
{
    if ( !(byKind >= 2 || (int)byKind - 2 == (int)m_byKind) )
        return;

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
