#include "CNIFQuestReward_ConfirmWnd.h"
#include "CNIFQuestReward.h"
#include "CNIFScrollBar.h"
#include "CIFSlotWithHelp.h"
#include "CSOItem.h"
#include "Data/CItemData.h"                     // SItemRecord::strAssocFileIcon
#include "CIFSlotWithHelpEx.h"                // CIFSlotWithHelpEx host of an item slot
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE91F8 (registered at 0xD69870): "CNIFQuestReward_ConfirmWnd", sizeof 0x7D4, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFQuestReward_ConfirmWndRuntimeClass("CNIFQuestReward_ConfirmWnd",
                                                           CNIFQuestReward_ConfirmWnd::CreateObject,
                                                           CNIFQuestReward_ConfirmWnd::DestroyObject,
                                                           &g_CNIFMainFrameRuntimeClass,
                                                           sizeof(CNIFQuestReward_ConfirmWnd), 0);

// 0xD97714: the CNIFQuestReward_ConfirmWnd message map, walked by CObjChild::DispatchMessageToHandlers
// (0xB92790).
BEGIN_MSGMAP(CNIFQuestReward_ConfirmWnd, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFQuestReward_ConfirmWnd::OnCreate)          // 0x602330
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CNIFQuestReward_ConfirmWnd::OnAccept)                           // 0x602170
    MSGMAP_ENTRY(0x1, 0x0, 8, 8, MSGSIG_V, CNIFQuestReward_ConfirmWnd::OnCancel)                           // 0x600A60
    MSGMAP_ENTRY(0x2, 0x1, 204, 204, MSGSIG_V_MESSAGE_HWND, CNIFQuestReward_ConfirmWnd::OnScrollChanged)   // 0x601EE0
END_MSGMAP()

namespace
{
    const char* const kNoIcon = "";   // 0xE16204

    // The item slot a CIFSlotWithHelpEx host carries.
    CIFSlotWithHelp* HostSlot(CNIFWnd* pHost)
    {
        return static_cast<CIFSlotWithHelpEx*>(pHost)->m_pSlot;
    }
}

// 0x6020F0
CNIFQuestReward_ConfirmWnd::CNIFQuestReward_ConfirmWnd()   // : CNIFMainFrame() (0x4799C0)
    : m_pScrollBar(NULL),
      m_pItemIds(NULL)
{
    // m_apSlotHosts is set by OnCreate.
}

// 0x601570: m_vec7C4, m_vecSlotHosts, then ~CNIFMainFrame (0x479A30) - implicit.
CNIFQuestReward_ConfirmWnd::~CNIFQuestReward_ConfirmWnd()
{
}

// 0x602250
CNIFQuestReward_ConfirmWnd* CNIFQuestReward_ConfirmWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFQuestReward_ConfirmWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFQuestReward_ConfirmWnd();
}

// 0x600900
void CNIFQuestReward_ConfirmWnd::DestroyObject(CNIFQuestReward_ConfirmWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFQuestReward_ConfirmWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x601600)
void* CNIFQuestReward_ConfirmWnd::GetClassMetadataAddress()
{
    return &g_CNIFQuestReward_ConfirmWndRuntimeClass;
}

// slot 1 (0x601620): the dword at record+0x0C (0xEE9204).
INT_PTR CNIFQuestReward_ConfirmWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFQuestReward_ConfirmWndRuntimeClass.pParent;
}

// slot 3 (0x600A50)
void* CNIFQuestReward_ConfirmWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFQuestReward_ConfirmWndMessageMap;
}

// slot 36 (0x601F00)
int CNIFQuestReward_ConfirmWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshRewardPage();   // also for a zero delta
    return 1;
}

// slot 43 (0x601F50)
char CNIFQuestReward_ConfirmWnd::CloseWindow()
{
    static_cast<CNIFQuestReward*>(GetParent())->ShowConfirmation(false);
    return 1;
}

// 0x601D60
void CNIFQuestReward_ConfirmWnd::SetRewards(LVector<DWORD>::Type* pItemIds)
{
    m_pItemIds = pItemIds;
    UpdateScrollRange();
    RefreshRewardPage();
}

// 0x600D90
void CNIFQuestReward_ConfirmWnd::UpdateScrollRange()
{
    const int nPast = m_pItemIds ? (int)m_pItemIds->size() - (int)m_vecSlotHosts.size() : 0;
    if ( m_pItemIds && nPast > 0 )
        m_pScrollBar->SetRange(0, nPast, 1);
    else
        m_pScrollBar->SetRange(0, 0, 1);
}

// 0x601AD0
void CNIFQuestReward_ConfirmWnd::RefreshRewardPage()
{
    if ( !m_pItemIds )
        return;

    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = HostSlot(m_apSlotHosts[i]);
        if ( CSOItem* pOld = pSlot->GetSlotObject() )
        {
            pOld->~CSOItem();   // the item of the previous page
            MemCacheFree(pOld);
        }
        pSlot->SetSlotObject(NULL);
        HostSlot(m_apSlotHosts[i])->m_slotItem.SetRefItemId(0);
        HostSlot(m_apSlotHosts[i])->SetPrimaryTextureName(LString(kNoIcon), 0, 0);
    }

    // The page starts at item 5 * position; host i is control 26 + i.
    size_t nItem = (size_t)m_pScrollBar->GetPos() * SLOT_COUNT;
    for ( size_t i = 0; i < m_vecSlotHosts.size(); ++i, ++nItem )
    {
        if ( nItem >= m_pItemIds->size() )
            continue;
        const DWORD dwRefItemId = (*m_pItemIds)[nItem];
        // The slot keeps the item object (the next refresh frees it); the original does not test the
        // allocation before writing it.
        void* pBlock = MemCacheAlloc(sizeof(CSOItem));
        CSOItem* pItem = pBlock ? new (pBlock) CSOItem() : NULL;
        pItem->SetRefItemId(dwRefItemId);
        pItem->m_bValid = 1;
        m_apSlotHosts[i] = static_cast<CNIFWnd*>(FindChildById(CONTROL_SLOT_FIRST + (int)i));
        if ( !m_apSlotHosts[i] )
            continue;
        HostSlot(m_apSlotHosts[i])->SetSlotObject(pItem);
        HostSlot(m_apSlotHosts[i])->m_slotItem.SetRefItemId((*m_pItemIds)[nItem]);
        HostSlot(m_apSlotHosts[i])->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
        HostSlot(m_apSlotHosts[i])->SetSlotKind(SLOT_KIND_REWARD);
    }
}

// 0x602330
int CNIFQuestReward_ConfirmWnd::OnCreate(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_vecSlotHosts.clear();
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        m_apSlotHosts[i] = NULL;
        m_apSlotHosts[i] = static_cast<CNIFWnd*>(FindChildById(CONTROL_SLOT_FIRST + i));
        HostSlot(m_apSlotHosts[i])->SetFlag64(0);
        HostSlot(m_apSlotHosts[i])->m_bSlotEnabled = 1;
        m_vecSlotHosts.push_back(m_apSlotHosts[i]);
    }
    m_pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    UpdateScrollRange();
    return 0;
}

// 0x602170
void CNIFQuestReward_ConfirmWnd::OnAccept()
{
    static_cast<CNIFQuestReward*>(GetParent())->AcceptRewards();
}

// 0x600A60
char CNIFQuestReward_ConfirmWnd::OnCancel()
{
    return CloseWindow();
}

// 0x601EE0
void CNIFQuestReward_ConfirmWnd::OnScrollChanged(int /*nUnused1*/, int /*nUnused2*/)
{
    if ( m_pScrollBar )
        RefreshRewardPage();
}
