#include "CNIFQuestReward_ItemWnd.h"
#include "CNIFQuestReward.h"
#include "CNIFScrollBar.h"
#include "CIFSlotWithHelp.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CQuestRewardData.h"                   // SQuestRewardItemList / SQuestRewardText
#include "CSOItem.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/CItemData.h"                     // SItemRecord
#include "CIFSlotWithHelpEx.h"                // CIFSlotWithHelpEx host of an item slot
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9258 (registered at 0xD69A50): "CNIFQuestReward_ItemWnd", sizeof 0x3D8, base CNIFWnd.
SGWndRuntimeClass g_CNIFQuestReward_ItemWndRuntimeClass("CNIFQuestReward_ItemWnd",
                                                        CNIFQuestReward_ItemWnd::CreateObject,
                                                        CNIFQuestReward_ItemWnd::DestroyObject,
                                                        &g_CNIFWndRuntimeClass,
                                                        sizeof(CNIFQuestReward_ItemWnd), 0);

// 0xD97D04: the CNIFQuestReward_ItemWnd message map, walked by CObjChild::DispatchMessageToHandlers
// (0xB92790).
BEGIN_MSGMAP(CNIFQuestReward_ItemWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFQuestReward_ItemWnd::OnCreate)        // 0x607110
    MSGMAP_ENTRY(0x2, 0x1, 40, 40, MSGSIG_V_MESSAGE_HWND, CNIFQuestReward_ItemWnd::OnScrollChanged)   // 0x606FC0
    MSGMAP_ENTRY(0x1, 0x0, 301, 301, MSGSIG_V, CNIFQuestReward_ItemWnd::OnSlotClicked)                // 0x607510
END_MSGMAP()

namespace
{
    const char* const kNoIcon = "";   // 0xE16204

    // The item slot a CIFSlotWithHelpEx host carries.
    CIFSlotWithHelp* HostSlot(CNIFWnd* pHost)
    {
        return static_cast<CIFSlotWithHelpEx*>(pHost)->m_pSlot;
    }

    // A new reward item object of dwRefItemId (MemCacheAlloc; the original does not test the
    // allocation before writing it).
    CSOItem* NewRewardItem(DWORD dwRefItemId)
    {
        void* pBlock = MemCacheAlloc(sizeof(CSOItem));
        CSOItem* pItem = pBlock ? new (pBlock) CSOItem() : NULL;
        pItem->SetRefItemId(dwRefItemId);
        return pItem;
    }

    // A reward item of NewRewardItem freed (NULL is ignored).
    void FreeRewardItem(CSOItem* pItem)
    {
        if ( !pItem )
            return;
        pItem->~CSOItem();
        MemCacheFree(pItem);
    }

    // The system message and the notice of the text pszKey.
    void AnnounceText(const wchar_t* pszKey)
    {
        g_pCGInterface->ShowSystemMessageByType(0, g_TextStringManager.GetText(pszKey)->c_str());
        g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(pszKey));
    }
}

// 0x606810
CNIFQuestReward_ItemWnd::CNIFQuestReward_ItemWnd()   // : CNIFWnd() (0x46C3D0)
    : m_byChoiceCount(0),
      m_pScrollBar(NULL),
      m_byte3D4(0)
{
    // m_pItemList / m_apSlotHosts are set by SetRewardList / OnCreate. (The original also empties the
    // fresh id vector here.)
}

// 0x606910: m_vecSelectedIds (emptied first), m_vecRewards, m_vecSlotHosts, then ~CNIFWnd (0x46C690).
CNIFQuestReward_ItemWnd::~CNIFQuestReward_ItemWnd()
{
    m_vecSelectedIds.clear();
}

// 0x606F30
CNIFQuestReward_ItemWnd* CNIFQuestReward_ItemWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFQuestReward_ItemWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFQuestReward_ItemWnd();
}

// 0x6059D0
void CNIFQuestReward_ItemWnd::DestroyObject(CNIFQuestReward_ItemWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFQuestReward_ItemWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6068E0)
void* CNIFQuestReward_ItemWnd::GetClassMetadataAddress()
{
    return &g_CNIFQuestReward_ItemWndRuntimeClass;
}

// slot 1 (0x606900): the dword at record+0x0C (0xEE9264).
INT_PTR CNIFQuestReward_ItemWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFQuestReward_ItemWndRuntimeClass.pParent;
}

// slot 3 (0x605A30)
void* CNIFQuestReward_ItemWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFQuestReward_ItemWndMessageMap;
}

// slot 4 (0x605A40)
int CNIFQuestReward_ItemWnd::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( (unsigned int)(nId - CONTROL_SLOT_FIRST) > CONTROL_SLOT_LAST - CONTROL_SLOT_FIRST )
        return -1;
    for ( int nSlot = CONTROL_SLOT_FIRST; nSlot <= CONTROL_SLOT_LAST; ++nSlot )
    {
        if ( nSlot == nId )
            return CONTROL_SLOT_FIRST;
    }
    return -1;
}

// slot 36 (0x606FF0)
int CNIFQuestReward_ItemWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    if ( static_cast<CNIFQuestReward*>(GetParent())->GetConfirmWnd() || m_pScrollBar->m_nMax == 0 )
        return 0;
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshRewardPage();   // also for a zero delta
    return 1;
}

// 0x607110
int CNIFQuestReward_ItemWnd::OnCreate(const int* /*pInfo*/, const void* /*pArgument*/)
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

// 0x606FC0
void CNIFQuestReward_ItemWnd::OnScrollChanged(int /*nUnused1*/, int /*nUnused2*/)
{
    // The original reads m_nMax before it tests the scroll bar pointer.
    if ( !static_cast<CNIFQuestReward*>(GetParent())->GetConfirmWnd() && m_pScrollBar->m_nMax != 0 && m_pScrollBar )
        RefreshRewardPage();
}

// 0x607510
void CNIFQuestReward_ItemWnd::OnSlotClicked()
{
    if ( !m_byChoiceCount || static_cast<CNIFQuestReward*>(GetParent())->GetConfirmWnd() )
        return;
    // The message came from the slot inside a host: the host's control id.
    const int nControlId = CGWnd::s_pMessageSender->GetParent()->GetControlId();
    if ( m_byChoiceCount <= 1 )
        OnSlotClickedSingle(nControlId);
    else
        OnSlotClickedMulti(nControlId);
}

// 0x605C00
void CNIFQuestReward_ItemWnd::UpdateScrollRange()
{
    const int nPast = (int)m_vecRewards.size() - (int)m_vecSlotHosts.size();
    if ( nPast <= 0 )
        m_pScrollBar->SetRange(0, 0, 1);
    else
        m_pScrollBar->SetRange(0, nPast, 1);
}

// 0x6071D0
void CNIFQuestReward_ItemWnd::SetRewardList(SQuestRewardItemList* pList)
{
    m_pItemList = pList;
    m_byChoiceCount = pList->bFlag5;
    for ( size_t i = 0; i < pList->vecTexts.size(); ++i )
    {
        bool bAllowed = true;
        if ( pList->bFlag0 )
        {
            CSOItem* pItem = NewRewardItem(pList->vecTexts[i]->dwValue1);
            // bFlag3: the item's race (+0x1C4) must be the player's.
            if ( pList->bFlag3 )
                bAllowed = g_pLocalPlayer->m_pCharRecord->dwExt1C4 == pItem->GetRefObjData()->dwExt1C4;
            // bFlag1: the item's country must be the player's.
            if ( pList->bFlag1 )
                bAllowed = g_pLocalPlayer->GetEffectiveReferenceData()->byCountry
                        == pItem->GetRefObjData()->byCountryCopy;
            FreeRewardItem(pItem);
        }
        if ( bAllowed )
            m_vecRewards.push_back(pList->vecTexts[i]);
    }
    UpdateScrollRange();
    RefreshRewardPage();
}

// 0x605D30
LVector<DWORD>::Type* CNIFQuestReward_ItemWnd::ValidateSelection()
{
    const size_t nChosen = m_vecSelectedIds.size();
    if ( m_byChoiceCount <= nChosen )
        return &m_vecSelectedIds;
    if ( m_byChoiceCount - nChosen == m_byChoiceCount )
        AnnounceText(L"UIIT_STT_QUESTREWARD_MSG01");
    else
        AnnounceText(L"UIIT_STT_QUESTREWARD_MSG04");
    return NULL;
}

// 0x606A50
void CNIFQuestReward_ItemWnd::RefreshRewardPage()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = HostSlot(m_apSlotHosts[i]);
        FreeRewardItem(pSlot->GetSlotObject());   // the item of the previous page
        pSlot->SetSlotObject(NULL);
        pSlot->m_slotItem.SetRefItemId(0);
        HostSlot(m_apSlotHosts[i])->SetPrimaryTextureName(LString(kNoIcon), 0, 0);
        HostSlot(m_apSlotHosts[i])->m_b596 = 0;
        HostSlot(m_apSlotHosts[i])->SetEffectAnimation(0);
    }

    size_t nEntry = (size_t)m_pScrollBar->GetPos() * PAGE_STEP;
    for ( size_t i = 0; i < m_vecSlotHosts.size(); ++i, ++nEntry )
    {
        if ( nEntry >= m_vecRewards.size() )
            continue;
        // The slot keeps the item object; the next refresh frees it.
        CSOItem* pItem = NewRewardItem(m_vecRewards[nEntry]->dwValue1);
        pItem->m_bValid = 1;
        m_apSlotHosts[i] = static_cast<CNIFWnd*>(FindChildById(CONTROL_SLOT_FIRST + (int)i));
        if ( !m_apSlotHosts[i] )
            continue;
        CIFSlotWithHelp* pSlot = HostSlot(m_apSlotHosts[i]);
        pSlot->SetSlotObject(pItem);
        pSlot->m_slotItem.SetRefItemId(m_vecRewards[nEntry]->dwValue1);
        pSlot->SetPrimaryTextureName(pItem->GetRefObjData()->strAssocFileIcon, 0, 0);
        pSlot->m_wOverlapCount = (short)m_vecRewards[nEntry]->dwValue0;
        pSlot->SetSlotKind(SLOT_KIND_REWARD);
        for ( size_t j = 0; j < m_vecSelectedIds.size(); ++j )
        {
            if ( m_vecSelectedIds[j] == pSlot->m_slotItem.GetRefItemId() )
            {
                pSlot->m_b596 = 1;
                pSlot->SetEffectAnimation(1);
                break;
            }
        }
    }
}

// 0x607050
void CNIFQuestReward_ItemWnd::SelectReward(CNIFWnd* pHost)
{
    CIFSlotWithHelp* pSlot = HostSlot(pHost);
    pSlot->m_b596 = 1;
    pSlot->SetEffectAnimation(1);
    m_vecSelectedIds.push_back(pSlot->m_slotItem.GetRefItemId());
}

// 0x606DC0
void CNIFQuestReward_ItemWnd::DeselectReward(CNIFWnd* pHost)
{
    CIFSlotWithHelp* pSlot = HostSlot(pHost);
    pSlot->m_b596 = 0;
    pSlot->SetEffectAnimation(0);
    for ( LVector<DWORD>::Type::iterator it = m_vecSelectedIds.begin(); it != m_vecSelectedIds.end(); ++it )
    {
        if ( *it == HostSlot(pHost)->m_slotItem.GetRefItemId() )
        {
            m_vecSelectedIds.erase(it);
            return;
        }
    }
}

// 0x607350
void CNIFQuestReward_ItemWnd::OnSlotClickedMulti(int nControlId)
{
    for ( size_t i = 0; i < SLOT_COUNT; ++i )
    {
        CNIFWnd* pHost = m_vecSlotHosts[i];
        if ( !pHost )
            break;
        if ( pHost->GetControlId() != nControlId )
            continue;
        if ( HostSlot(pHost)->m_b596 )
            DeselectReward(pHost);
        else if ( m_vecSelectedIds.size() < m_byChoiceCount )
            SelectReward(pHost);
        else
            AnnounceText(L"UIIT_STT_QUESTREWARD_MSG03");
    }
}

// 0x607450
void CNIFQuestReward_ItemWnd::OnSlotClickedSingle(int nControlId)
{
    for ( size_t i = 0; i < SLOT_COUNT; ++i )
    {
        CNIFWnd* pHost = m_vecSlotHosts[i];
        if ( !pHost )
            return;
        DeselectReward(pHost);
        if ( m_vecSlotHosts[i]->GetControlId() == nControlId )
            SelectReward(m_vecSlotHosts[i]);
    }
}
