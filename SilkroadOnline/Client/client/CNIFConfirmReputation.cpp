#include "CNIFConfirmReputation.h"
#include "CNIFConfirmReputationSlot.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "SShrineReputationEntry.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8290: "CNIFConfirmReputation", sizeof 0x7A8, base CNIFMainFrame (registered at 0xD66D80).
SGWndRuntimeClass g_CNIFConfirmReputationRuntimeClass("CNIFConfirmReputation", CNIFConfirmReputation::CreateObject,
                                                      CNIFConfirmReputation::DestroyObject,
                                                      &g_CNIFMainFrameRuntimeClass,
                                                      sizeof(CNIFConfirmReputation), 0);

// 0xD8E71C: the CNIFConfirmReputation message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFConfirmReputation, CNIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CNIFConfirmReputation::OnKeyDown)   // 0x58F070
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFConfirmReputation::OnBindControls)    // 0x5905A0
END_MSGMAP()

namespace
{
    // "<text of pszFirst> / <text of pszSecond>"
    LWString ShrineName(const wchar_t* pszFirst, const wchar_t* pszSecond)
    {
        return LWString(g_TextStringManager.GetText(pszFirst)->c_str()) + L" / "
               + *g_TextStringManager.GetText(pszSecond);
    }
}

// 0x590160
CNIFConfirmReputation::CNIFConfirmReputation()   // : CNIFMainFrame() (0x4799C0)
{
}

// 0x590440: the vector frees itself; then ~CNIFMainFrame (0x479A30).
CNIFConfirmReputation::~CNIFConfirmReputation()
{
}

// 0x5903D0
CNIFConfirmReputation* CNIFConfirmReputation::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFConfirmReputation));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFConfirmReputation();
}

// 0x58EFF0
void CNIFConfirmReputation::DestroyObject(CNIFConfirmReputation* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFConfirmReputation();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5901C0)
void* CNIFConfirmReputation::GetClassMetadataAddress()
{
    return &g_CNIFConfirmReputationRuntimeClass;
}

// slot 1 (0x5901E0): the dword at record+0x0C (0xEE829C).
INT_PTR CNIFConfirmReputation::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFConfirmReputationRuntimeClass.pParent;
}

// slot 3 (0x58F010)
void* CNIFConfirmReputation::GetSharedDispatchMetadata()
{
    return &g_CNIFConfirmReputationMessageMap;
}

// slot 5 (0x58F050)
void CNIFConfirmReputation::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == REFRESH_TIMER_ID && IsVisible() )
        g_InterfaceNetSender.SendShrineStateRequest();
}

// slot 10 (0x58F020)
char CNIFConfirmReputation::OnCreate(int nParam)
{
    CNIFMainFrame::OnCreate(nParam);
    return 1;
}

// slot 43 (0x58F030)
char CNIFConfirmReputation::CloseWindow()
{
    g_pCGInterface->ToggleReputationWnd(0);
    KillTimer(REFRESH_TIMER_ID);
    return 0;
}

// 0x58F070
int CNIFConfirmReputation::OnKeyDown(int nKey, int /*nArg2*/, int /*nArg3*/)
{
    if ( nKey != VK_ESCAPE )
        return 0;
    CloseWindow();
    return 1;
}

// 0x5901F0
void CNIFConfirmReputation::RefreshReputation()
{
    if ( m_vecSlots.empty() )
        return;
    LMap<DWORD, void*>::Type& mapShrines = g_GlobalDataManager.m_map764;   // 0x8CBCA0 (inline)
    if ( mapShrines.empty() )
        return;
    for ( DWORD dwShrine = 0; dwShrine != SHRINE_COUNT; ++dwShrine )
    {
        LMap<DWORD, void*>::Type::iterator it = mapShrines.find(dwShrine);
        if ( it == mapShrines.end() )
            continue;
        const SShrineReputationEntry* pEntry = static_cast<const SShrineReputationEntry*>(it->second);
        m_vecSlots.at(dwShrine)->SetShrineSchedule(pEntry->byUnionKind, pEntry->abyEntranceTime,
                                                   pEntry->abyPeriodStart);
        m_vecSlots.at(dwShrine)->SetReputation(pEntry->dwReputationA, pEntry->dwReputationB);
    }
}

// 0x5905A0
int CNIFConfirmReputation::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CNIFConfirmReputationSlot* pFirst = static_cast<CNIFConfirmReputationSlot*>(FindChildById(CONTROL_FIRST_SHRINE));
    m_vecSlots.push_back(pFirst);
    CNIFConfirmReputationSlot* pSecond = static_cast<CNIFConfirmReputationSlot*>(FindChildById(CONTROL_SECOND_SHRINE));
    m_vecSlots.push_back(pSecond);
    static_cast<CNIFWnd*>(pFirst->FindChildById(CONTROL_SHRINE_NAME))->SetText(
        ShrineName(L"SN_ZONE_21837_2", L"SN_ZONE_21836_2").c_str());
    static_cast<CNIFWnd*>(pSecond->FindChildById(CONTROL_SHRINE_NAME))->SetText(
        ShrineName(L"SN_ZONE_21836_4", L"SN_ZONE_21836_5").c_str());
    for ( size_t i = 0; i < SHRINE_COUNT; ++i )
        m_vecSlots.at(i)->InitializeControls();
    if ( IsVisible() )
        AddTimer(REFRESH_TIMER_ID, REFRESH_INTERVAL_MS);
    return 0;
}
