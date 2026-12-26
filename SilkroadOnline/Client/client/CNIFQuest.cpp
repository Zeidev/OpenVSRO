#include "CNIFQuest.h"
#include "CNIFQuestSlot.h"
#include "CNIFScrollBar.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "CGInterface.h"                        // g_pCGInterface, CenterNifWnd
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CQuestManager.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SQuest.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free

// --- runtime-class record ---
// 0x00EEAE74 (registered at 0xD6D4F0): "CNIFQuest", sizeof 0x808, base CNIFMainFrame.
SGWndRuntimeClass g_CNIFQuestRuntimeClass("CNIFQuest", CNIFQuest::CreateObject, CNIFQuest::DestroyObject,
                                          &g_CNIFMainFrameRuntimeClass, sizeof(CNIFQuest), 0);

// 0xDA9B1C: the CNIFQuest message map (base CNIFMainFrame's 0xE15F20, entries 0xEB9698), walked by
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFQuest, CNIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFQuest::OnKeyDown)   // 0x6DBE40
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFQuest::OnCreate)          // 0x6E3FF0
    MSGMAP_ENTRY(0x2, 0x1, 6, 6, MSGSIG_V_MESSAGE_HWND, CNIFQuest::OnScrollChanged)       // 0x6E03C0
END_MSGMAP()

// 0x00EEAE70
DWORD CNIFQuest::s_dwSelectedQuestId = 0;

namespace
{
    enum
    {
        AREA_NO_TIME_LIMIT     = 0x10001,   // CICPlayer::GetAreaId: no countdown notice here
        ANNOUNCE_EVERY_SECONDS = 10,
    };

    // The time-limit fields (CNIFQuest::Time*), as masks of the packed DWORD.
    const DWORD kTimeLowBits = 0x000003FF;
    const DWORD kTimeDays    = 0x00007C00;
    const DWORD kTimeHours   = 0x000F8000;
    const DWORD kTimeMinutes = 0x03F00000;
    const DWORD kTimeSeconds = 0xFC000000;
}

// 0x6E4760
CNIFQuest::CNIFQuest()   // : CNIFMainFrame() (0x4799C0)
    : m_pRawBlock(NULL),
      m_pScrollBar(NULL),
      m_bySlotCursor(0)
{
    // m_dw7E8 is left as allocated, like the original.
}

// 0x6E4560: the CRT block, then the members (m_str7EC, m_setTimedQuests, m_vecQuests, m_listSlots,
// m_vecSlots, m_map798) and ~CNIFMainFrame (0x479A30).
CNIFQuest::~CNIFQuest()
{
    if ( m_pRawBlock )
    {
        free(m_pRawBlock);
        m_pRawBlock = NULL;
    }
}

// 0x6E48A0
CNIFQuest* CNIFQuest::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFQuest));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFQuest();
}

// 0x6DBD80
void CNIFQuest::DestroyObject(CNIFQuest* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFQuest();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6E4730)
void* CNIFQuest::GetClassMetadataAddress()
{
    return &g_CNIFQuestRuntimeClass;
}

// slot 1 (0x6E4750): the dword at record+0x0C (0xEEAE80).
INT_PTR CNIFQuest::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFQuestRuntimeClass.pParent;
}

// slot 3 (0x6DBDE0)
void* CNIFQuest::GetSharedDispatchMetadata()
{
    return &g_CNIFQuestMessageMap;
}

// slot 4 (0x6DBDF0)
int CNIFQuest::ReturnMinusOneForArgument(void* /*pId*/)
{
    return -1;
}

// slot 36 (0x6DBE00)
int CNIFQuest::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    return 1;
}

// slot 23 (0x6E12B0)
int CNIFQuest::SetVisible(unsigned char bVisible)
{
    // The original returns OnScrollChanged's eax residue.
    const int nResult = CNIFMainFrame::SetVisible(bVisible);
    OnScrollChanged(0, 0);
    return nResult;
}

// 0x6DBE40
int CNIFQuest::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    SetVisible(0);
    return 1;
}

// 0x6E3FF0
int CNIFQuest::OnCreate(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    CNIFQuestSlot::s_byTrackedQuestCount = 0;
    CGInterface::CenterNifWnd(NIF_QUEST);
    // The original reads the display config twice here without using it.
    GetCurrentDisplayConfig();
    GetCurrentDisplayConfig();
    POINT pt;
    GetPosition(&pt);
    MoveTo(WINDOW_X, pt.y);
    SetVisible(0);
    RefreshQuestList();
    return 0;
}

// 0x6E3700
void CNIFQuest::RegisterQuestSlot(CNIFQuestSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFQuestSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x6E3810
void CNIFQuest::RefreshQuestList()
{
    CQuestManager::QuestList& listQuests = g_pLocalPlayer->GetQuestManager()->GetQuestList();
    m_vecQuests.clear();
    for ( CQuestManager::QuestList::iterator it = listQuests.begin(); it != listQuests.end(); ++it )
    {
        SQuest* pQuest = *it;
        m_vecQuests.push_back(pQuest);
        if ( pQuest->m_param0C != NO_TIME_LIMIT && m_setTimedQuests.find(pQuest) == m_setTimedQuests.end() )
            m_setTimedQuests.insert(pQuest);
    }

    if ( !HasTimer(TIMER_COUNTDOWN) && !m_setTimedQuests.empty() )
        AddTimer(TIMER_COUNTDOWN, COUNTDOWN_MS);

    if ( !m_vecQuests.empty() )
        m_pScrollBar->SetRange(0, (int)m_vecQuests.size() - 1, 1);
    else
        m_pScrollBar->SetRange(0, 0, 1);
    m_pScrollBar->SetPos(0);
    OnScrollChanged(0, 0);
}

// Not in the original: see CGInterface::RemoveQuest.
void CNIFQuest::ForgetQuest(SQuest* pQuest)
{
    m_setTimedQuests.erase(pQuest);
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        // A row that shows an objective now keeps the quest it showed before.
        if ( m_vecSlots[i]->m_pQuest == pQuest )
        {
            m_vecSlots[i]->m_pQuest = NULL;
            m_vecSlots[i]->m_pContents = NULL;
        }
    }
}

// 0x6DCD50
bool CNIFQuest::HasNextSlot() const
{
    return (size_t)m_bySlotCursor + 1 < m_vecSlots.size();
}

// 0x6E0570
void CNIFQuest::AppendObjectiveSlot(BYTE bInProgress, const LWString& strText)
{
    ++m_bySlotCursor;
    m_vecSlots[m_bySlotCursor]->SetObjectiveMode(1);
    LWString strCopy;
    strCopy.assign(strText, 0, LWString::npos);
    m_vecSlots[m_bySlotCursor]->SetObjectiveText(bInProgress, strCopy);
}

// 0x6E03C0
void CNIFQuest::OnScrollChanged(int /*nUnused1*/, int /*nUnused2*/)
{
    if ( !m_pScrollBar )
        return;
    m_bySlotCursor = 0;
    size_t nQuest = (size_t)m_pScrollBar->GetPos();
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        if ( nQuest >= m_vecQuests.size() || m_bySlotCursor >= m_vecSlots.size() )
        {
            // Out of quests: the rows from the cursor on are emptied (out of rows: nothing).
            if ( nQuest >= m_vecQuests.size() )
            {
                for ( size_t j = m_bySlotCursor; j < m_vecSlots.size(); ++j )
                    m_vecSlots[j]->SetQuest(NULL);
            }
            return;
        }
        SQuest* pQuest = m_vecQuests[nQuest];
        m_vecSlots[m_bySlotCursor]->SetObjectiveMode(0);
        m_vecSlots[m_bySlotCursor]->SetQuest(pQuest);   // may take the following rows for objectives
        ++m_bySlotCursor;
        ++nQuest;
    }
}

// Part of OnTimer (0x6E39D0): the bit-field decrement of the original. Borrowing from the minutes sets
// the seconds to 59; borrowing from the hours sets the minutes to 59 and from the days the hours to 23
// and the minutes to 59 (the seconds stay 0 in both).
bool CNIFQuest::CountDown(SQuest* pQuest)
{
    DWORD& dwTime = pQuest->m_param0C;
    if ( dwTime == NO_TIME_LIMIT )
        return true;

    if ( dwTime & kTimeSeconds )
    {
        dwTime = (dwTime & ~kTimeSeconds) | ((DWORD)(TimeSeconds(dwTime) - 1) << 26);
        if ( TimeMinutes(dwTime) == 0 && g_pLocalPlayer->GetAreaId() != AREA_NO_TIME_LIMIT )
        {
            const int nSeconds = TimeSeconds(dwTime);
            if ( nSeconds == 0 )
                return true;
            if ( nSeconds % ANNOUNCE_EVERY_SECONDS == 0 || nSeconds < ANNOUNCE_EVERY_SECONDS )
            {
                wchar_t szText[128];
                swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_QUEST_INS_TIMEOUT")->c_str(), nSeconds);
                LWString strText(szText);
                g_pCGInterface->ShowNotificationIfNonEmpty42(&strText);
            }
        }
        return false;
    }
    if ( dwTime & kTimeMinutes )
    {
        dwTime = (dwTime & (kTimeLowBits | kTimeDays | kTimeHours))
               | ((DWORD)((TimeMinutes(dwTime) - 1) & 0x3F) << 20) | (59u << 26);
        return false;
    }
    if ( dwTime & kTimeHours )
    {
        dwTime = (dwTime & ~kTimeHours) | ((DWORD)((TimeHours(dwTime) - 1) & 0x1F) << 15) | (59u << 20);
        return false;
    }
    if ( dwTime & kTimeDays )
    {
        dwTime = (dwTime & ~kTimeDays) | ((DWORD)((TimeDays(dwTime) - 1) & 0x1F) << 10) | (23u << 15) | (59u << 20);
        return false;
    }
    dwTime &= ~(kTimeDays | kTimeHours | kTimeMinutes);
    return true;
}

// slot 5 (0x6E39D0)
void CNIFQuest::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_COUNTDOWN )
        return;

    // The original also formats "%d%s%d%s" (hours, minutes) / "%d%s" (minutes) with
    // UIIT_STT_HOUR / UIIT_STT_MINUTE into a local buffer after each step and never uses it.
    LVector<SQuest*>::Type vecExpired;
    for ( LSet<SQuest*>::Type::iterator it = m_setTimedQuests.begin(); it != m_setTimedQuests.end(); ++it )
    {
        if ( CountDown(*it) )
            vecExpired.push_back(*it);
    }
    for ( size_t i = 0; i < vecExpired.size(); ++i )
    {
        LSet<SQuest*>::Type::iterator it = m_setTimedQuests.find(vecExpired[i]);
        if ( it != m_setTimedQuests.end() )
            m_setTimedQuests.erase(it);
    }
    if ( m_setTimedQuests.empty() )
        KillTimer(TIMER_COUNTDOWN);
}
