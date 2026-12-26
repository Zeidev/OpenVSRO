#include "CNIFMiniQuestWnd.h"
#include "CNIFMiniQuestSlot.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CQuestManager.h"
#include "SDisplayConfig.h"
#include "SQuest.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8890 (registered at 0xD68630): "CNIFMiniQuestWnd", sizeof 0x374, base CNIFWnd.
SGWndRuntimeClass g_CNIFMiniQuestWndRuntimeClass("CNIFMiniQuestWnd", CNIFMiniQuestWnd::CreateObject,
                                                 CNIFMiniQuestWnd::DestroyObject, &g_CNIFWndRuntimeClass,
                                                 sizeof(CNIFMiniQuestWnd), 0);

// 0xD93F0C: the CNIFMiniQuestWnd message map (OnCreate 0x5C4EF0), walked by
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFMiniQuestWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFMiniQuestWnd::OnCreate)   // 0x5C4EF0
END_MSGMAP()

// 0x5C7E70
CNIFMiniQuestWnd::CNIFMiniQuestWnd()   // : CNIFWnd() (0x46C3D0)
    : m_byte348(0)
{
    m_bConsumeMouse = 0;
}

// 0x5C63E0: m_listTrackedQuests, m_listSlots, m_vecSlots, then ~CNIFWnd (0x46C690) - implicit.
CNIFMiniQuestWnd::~CNIFMiniQuestWnd()
{
}

// 0x5C8130
CNIFMiniQuestWnd* CNIFMiniQuestWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFMiniQuestWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFMiniQuestWnd();
}

// 0x5C4EB0
void CNIFMiniQuestWnd::DestroyObject(CNIFMiniQuestWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFMiniQuestWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5C6480)
void* CNIFMiniQuestWnd::GetClassMetadataAddress()
{
    return &g_CNIFMiniQuestWndRuntimeClass;
}

// slot 1 (0x5C64A0): the dword at record+0x0C (0xEE889C).
INT_PTR CNIFMiniQuestWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFMiniQuestWndRuntimeClass.pParent;
}

// slot 3 (0x5C4EE0)
void* CNIFMiniQuestWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFMiniQuestWndMessageMap;
}

// 0x5C4EF0
int CNIFMiniQuestWnd::OnCreate(const int* /*pInfo*/, const void* /*pArgument*/)
{
    POINT pt;
    GetPosition(&pt);
    MoveTo(GetCurrentDisplayConfig()->nScreenWidth - RIGHT_MARGIN, pt.y);
    return 0;
}

// 0x5C88C0
void CNIFMiniQuestWnd::RegisterSlot(CNIFMiniQuestSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFMiniQuestSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5C89D0
void CNIFMiniQuestWnd::RefreshQuestEntries()
{
    LList<SQuest*>::Type::iterator itQuest = m_listTrackedQuests.begin();
    // The original leaves the position unset when there is no slot (the loop does not run then).
    POINT pt = { 0, 0 };
    if ( !m_vecSlots.empty() )
        m_vecSlots[0]->GetPosition(&pt);

    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        CNIFMiniQuestSlot* pSlot = m_vecSlots[i];
        if ( itQuest == m_listTrackedQuests.end() )
        {
            pSlot->DestroyQuestEntryWnds();
            continue;
        }
        pSlot->ShowQuestEntryDetail(*itQuest);
        pSlot->MoveTo(pt.x, pt.y);
        pSlot->GetPosition(&pt);
        SIZE size;
        pSlot->GetSize(&size);
        pt.y += size.cy;
        ++itQuest;
    }
}

// 0x5C7B90
bool CNIFMiniQuestWnd::ContainsQuest(SQuest* pQuest) const
{
    for ( LList<SQuest*>::Type::const_iterator it = m_listTrackedQuests.begin(); it != m_listTrackedQuests.end(); ++it )
    {
        if ( *it == pQuest )
            return true;
    }
    return false;
}

// 0x5C8D60
void CNIFMiniQuestWnd::AddActiveQuest(SQuest* pQuest)
{
    if ( m_listTrackedQuests.size() < MAX_TRACKED_QUESTS )
        m_listTrackedQuests.push_back(pQuest);
    RefreshQuestEntries();
}

// 0x5C8F40
void CNIFMiniQuestWnd::AddTrackedQuests(LVector<DWORD>::Type& vecQuestIds)
{
    if ( !g_pLocalPlayer )
        return;
    for ( size_t i = 0; i < vecQuestIds.size(); ++i )
    {
        // A saved id the quest manager does not know is not tracked (the original tracks its NULL,
        // which RemoveActiveQuest / GetTrackedQuestIds read through later).
        SQuest* pQuest = g_pLocalPlayer->GetQuestManager()->FindQuest(vecQuestIds[i]);
        if ( pQuest )
            AddActiveQuest(pQuest);
    }
}

// 0x5C8E80
void CNIFMiniQuestWnd::RemoveTrackedQuest(SQuest* pQuest)
{
    for ( LList<SQuest*>::Type::iterator it = m_listTrackedQuests.begin(); it != m_listTrackedQuests.end(); ++it )
    {
        if ( *it == pQuest )
        {
            m_listTrackedQuests.erase(it);
            break;
        }
    }
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        if ( m_vecSlots[i]->GetQuest() == pQuest )
            m_vecSlots[i]->SetQuestListOpenState(true);
    }
    RefreshQuestEntries();
}

// 0x5C8DB0
void CNIFMiniQuestWnd::RemoveActiveQuest(DWORD dwQuestId)
{
    for ( LList<SQuest*>::Type::iterator it = m_listTrackedQuests.begin(); it != m_listTrackedQuests.end(); ++it )
    {
        if ( (*it)->m_questId == dwQuestId )
        {
            m_listTrackedQuests.erase(it);
            break;
        }
    }
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        SQuest* pQuest = m_vecSlots[i]->GetQuest();
        if ( pQuest && pQuest->m_questId == dwQuestId )
            m_vecSlots[i]->SetQuestListOpenState(true);
    }
    RefreshQuestEntries();
}

// Not in the original: see CGInterface::RemoveQuest. A slot emptied by RefreshQuestEntries keeps its
// last quest.
void CNIFMiniQuestWnd::ForgetQuest(SQuest* pQuest)
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        if ( m_vecSlots[i]->GetQuest() == pQuest )
            m_vecSlots[i]->m_pQuest = NULL;
    }
}

// 0x5C8FB0
void CNIFMiniQuestWnd::RefreshQuest(DWORD dwQuestId)
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        SQuest* pQuest = m_vecSlots[i]->GetQuest();
        if ( pQuest && pQuest->m_questId == dwQuestId )
        {
            m_vecSlots[i]->RefreshQuestEntry();
            break;
        }
    }
    RefreshQuestEntries();
}

// 0x5C8BA0
void CNIFMiniQuestWnd::GetTrackedQuestIds(LVector<DWORD>::Type& vecQuestIds)
{
    for ( LList<SQuest*>::Type::iterator it = m_listTrackedQuests.begin(); it != m_listTrackedQuests.end(); ++it )
        vecQuestIds.push_back((*it)->m_questId);
}
