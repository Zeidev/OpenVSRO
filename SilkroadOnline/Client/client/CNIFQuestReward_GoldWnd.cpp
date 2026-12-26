#include "CNIFQuestReward_GoldWnd.h"
#include "CNIFGoldSlot.h"
#include "CNIFScrollBar.h"
#include "CQuestRewardData.h"                   // SQuestRewardParams
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <utility>                              // std::make_pair

// --- runtime-class record ---
// 0x00EE9218 (registered at 0xD69940): "CNIFQuestReward_GoldWnd", sizeof 0x374, base CNIFWnd.
SGWndRuntimeClass g_CNIFQuestReward_GoldWndRuntimeClass("CNIFQuestReward_GoldWnd",
                                                        CNIFQuestReward_GoldWnd::CreateObject,
                                                        CNIFQuestReward_GoldWnd::DestroyObject,
                                                        &g_CNIFWndRuntimeClass,
                                                        sizeof(CNIFQuestReward_GoldWnd), 0);

// 0xD979A0: the CNIFQuestReward_GoldWnd message map, walked by CObjChild::DispatchMessageToHandlers
// (0xB92790).
BEGIN_MSGMAP(CNIFQuestReward_GoldWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFQuestReward_GoldWnd::OnCreate)        // 0x602CD0
    MSGMAP_ENTRY(0x2, 0x1, 40, 40, MSGSIG_V_MESSAGE_HWND, CNIFQuestReward_GoldWnd::OnScrollChanged)   // 0x6051E0
END_MSGMAP()

// 0x605880
CNIFQuestReward_GoldWnd::CNIFQuestReward_GoldWnd()   // : CNIFWnd() (0x46C3D0)
    : m_pScrollBar(NULL)
{
}

// 0x605760: m_listSlots, m_mapRewards, m_vecSlots, then ~CNIFWnd (0x46C690) - implicit.
CNIFQuestReward_GoldWnd::~CNIFQuestReward_GoldWnd()
{
}

// 0x605960
CNIFQuestReward_GoldWnd* CNIFQuestReward_GoldWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFQuestReward_GoldWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFQuestReward_GoldWnd();
}

// 0x6023F0
void CNIFQuestReward_GoldWnd::DestroyObject(CNIFQuestReward_GoldWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFQuestReward_GoldWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x605850)
void* CNIFQuestReward_GoldWnd::GetClassMetadataAddress()
{
    return &g_CNIFQuestReward_GoldWndRuntimeClass;
}

// slot 1 (0x605870): the dword at record+0x0C (0xEE9224).
INT_PTR CNIFQuestReward_GoldWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFQuestReward_GoldWndRuntimeClass.pParent;
}

// slot 3 (0x602430)
void* CNIFQuestReward_GoldWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFQuestReward_GoldWndMessageMap;
}

// slot 36 (0x605200)
int CNIFQuestReward_GoldWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    if ( !m_pScrollBar )
        return 0;
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshRewardPage();   // also for a zero delta
    return 1;
}

// 0x602CD0
int CNIFQuestReward_GoldWnd::OnCreate(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    m_pScrollBar->SetVisible(0);
    UpdateScrollRange();
    return 0;
}

// 0x6051E0
void CNIFQuestReward_GoldWnd::OnScrollChanged(int /*nUnused1*/, int /*nUnused2*/)
{
    if ( m_pScrollBar )
        RefreshRewardPage();
}

// 0x605510
void CNIFQuestReward_GoldWnd::RegisterSlot(CNIFGoldSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFGoldSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x6029D0
void CNIFQuestReward_GoldWnd::UpdateScrollRange()
{
    const int nPast = (int)m_mapRewards.size() - (int)m_vecSlots.size();
    if ( nPast <= 0 )
        m_pScrollBar->SetRange(0, 0, 1);
    else
        m_pScrollBar->SetRange(0, nPast, 1);
}

// 0x605250
void CNIFQuestReward_GoldWnd::AddRewardValues(SQuestRewardParams* pValues)
{
    int nKey = 0;
    for ( int nKind = 0; nKind < VALUE_KIND_COUNT; ++nKind )
    {
        DWORD dwValue;
        const wchar_t* pszCaption;
        switch ( nKind )
        {
        case 0:  dwValue = pValues->dwParam1; pszCaption = L"UIIT_STT_QUESTREWARD_EXP";   break;
        case 1:  dwValue = pValues->dwParam0; pszCaption = L"UIIT_STT_QUESTREWARD_GOLD";  break;
        case 2:  dwValue = pValues->dwParam2; pszCaption = L"UIIT_STT_QUESTREWARD_SPEXP"; break;
        case 3:  dwValue = pValues->dwParam3; pszCaption = L"UIIT_STT_QUESTREWARD_SP";    break;
        default: dwValue = pValues->dwParam4; pszCaption = L"UIIT_STT_QUESTREWARD_AP";    break;
        }
        SReward reward;
        reward.n64Amount = dwValue;   // zero-extended
        reward.strName.assign(*g_TextStringManager.GetText(pszCaption), 0, LWString::npos);
        if ( reward.n64Amount )
        {
            // A key already present keeps its entry (map insert).
            m_mapRewards.insert(std::make_pair(nKey, reward));
            ++nKey;
        }
    }
    UpdateScrollRange();
    RefreshRewardPage();
}

// 0x604DB0
void CNIFQuestReward_GoldWnd::RefreshRewardPage()
{
    if ( m_mapRewards.size() > m_vecSlots.size() )
        m_pScrollBar->SetVisible(1);
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots[i]->ClearReward();

    int nKey = 2 * m_pScrollBar->GetPos();
    for ( size_t nRow = 0; nRow < m_mapRewards.size(); ++nRow )
    {
        if ( nRow >= m_vecSlots.size() )
            continue;
        LMap<int, SReward>::Type::iterator it = m_mapRewards.find(nKey);
        if ( it == m_mapRewards.end() )
            continue;
        const LWString strName = it->second.strName;
        const __int64 n64Amount = it->second.n64Amount;
        m_vecSlots[nRow]->ClearReward();
        m_vecSlots[nRow]->SetReward(strName, n64Amount);
        ++nKey;
    }
}
