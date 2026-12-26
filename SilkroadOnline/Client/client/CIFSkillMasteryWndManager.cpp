#include "CIFSkillMasteryWndManager.h"
#include "CIFSkillMastery.h"
#include "CIFSkill.h"                           // the parent skill window
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA67C (registered at 0xD6C230): "CIFSkillMasteryWndManager", sizeof 0x384, base CIFWnd.
SGWndRuntimeClass g_CIFSkillMasteryWndManagerRuntimeClass("CIFSkillMasteryWndManager",
                                                          CIFSkillMasteryWndManager::CreateObject,
                                                          CIFSkillMasteryWndManager::DestroyObject,
                                                          &g_CIFWndRuntimeClass,
                                                          sizeof(CIFSkillMasteryWndManager), 0);

// 0xDA6018: the CIFSkillMasteryWndManager message map (tab 100 -> OnMasteryTabClicked).
BEGIN_MSGMAP(CIFSkillMasteryWndManager, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFSkillMasteryWndManager::OnMasteryTabClicked)   // 0x6A05D0
END_MSGMAP()

namespace
{
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFSkillMasteryWndManager.cpp";
    const int         ASSERT_LINE_NO_ACTIVE = 125;
    const int         CONTROL_TAB_BASE = 100;
    const int         TAB_WIDTH        = 68;
    const int         TAB_HEIGHT       = 28;

    // The skill window the manager belongs to.
    CIFSkill* OwnerSkillWnd(CGWnd* pManager)
    {
        return static_cast<CIFSkill*>(pManager->GetParent());
    }
}

// 0x69FE70
CIFSkillMasteryWndManager::CIFSkillMasteryWndManager()   // : CIFWnd() (0x654520), the tab list
    : m_nActiveIndex(0)
    , m_dwCurActiveMasteryId(0)
{
}

// 0x69FD40 (scalar deleting 0x69FE10, CTextBoard thunk 0x69FD90): the tab list (the tabs stay with
// the window tree), then ~CIFWnd (0x653720).
CIFSkillMasteryWndManager::~CIFSkillMasteryWndManager()
{
}

// 0x69FEF0
CIFSkillMasteryWndManager* CIFSkillMasteryWndManager::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkillMasteryWndManager));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkillMasteryWndManager();
}

// 0x69F9C0
void CIFSkillMasteryWndManager::DestroyObject(CIFSkillMasteryWndManager* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkillMasteryWndManager();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x69FD80)
void* CIFSkillMasteryWndManager::GetClassMetadataAddress()
{
    return &g_CIFSkillMasteryWndManagerRuntimeClass;
}

// slot 1 (0x69FDA0): the dword at record+0x0C (0xEEA688).
INT_PTR CIFSkillMasteryWndManager::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillMasteryWndManagerRuntimeClass.pParent;
}

// slot 3 (0x69F9E0)
void* CIFSkillMasteryWndManager::GetSharedDispatchMetadata()
{
    return &g_CIFSkillMasteryWndManagerMessageMap;
}

// slot 4 (0x6A0320)
int CIFSkillMasteryWndManager::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( TabList::iterator it = m_listTabs.begin(); it != m_listTabs.end(); ++it )
    {
        if ( (*it)->GetControlId() == nId )
            return CONTROL_TAB_BASE;
    }
    return -1;
}

// slot 10 (0x69F9F0)
char CIFSkillMasteryWndManager::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x6A05D0
void CIFSkillMasteryWndManager::OnMasteryTabClicked()
{
    const int nSenderId = CGWnd::GetMessageSenderControlId();
    for ( TabList::iterator it = m_listTabs.begin(); it != m_listTabs.end(); ++it )
    {
        if ( (*it)->GetControlId() == nSenderId )
            SelectMastery((*it)->GetMasteryId());
    }
}

// 0x6A0380
void CIFSkillMasteryWndManager::ClearMasteryTabs()
{
    for ( TabList::iterator it = m_listTabs.begin(); it != m_listTabs.end(); ++it )
        CGWnd::ScheduleWindowDeleteById((*it)->GetWindowId());
    m_listTabs.clear();
}

// 0x6A0400
void CIFSkillMasteryWndManager::AddMasteryTab(DWORD dwMasteryId)
{
    RECT rcTab = { 0, 0, TAB_WIDTH, TAB_HEIGHT };
    CIFSkillMastery* pTab = static_cast<CIFSkillMastery*>(
        CGWnd::CreateWnd(this, &g_CIFSkillMasteryRuntimeClass, &rcTab, dwMasteryId + CONTROL_TAB_BASE, 0));
    pTab->SetMasteryId(dwMasteryId);
    m_listTabs.push_back(pTab);

    // The tabs side by side from the manager's corner.
    RECT rc;
    GetRect(&rc);
    int x = 0;
    for ( TabList::iterator it = m_listTabs.begin(); it != m_listTabs.end(); ++it, x += TAB_WIDTH )
        (*it)->MoveTo(x + rc.left, rc.top);
}

// 0x6A04E0
void CIFSkillMasteryWndManager::SelectMastery(DWORD dwMasteryId)
{
    if ( !dwMasteryId )
    {
        dwMasteryId = m_dwCurActiveMasteryId;
        if ( !dwMasteryId && !BSAssertDialog(ASSERT_LINE_NO_ACTIVE, s_szSourceFile, "m_dwCurActiveMasteryID") )
            __debugbreak();
    }
    int nIndex = 0;
    for ( TabList::iterator it = m_listTabs.begin(); it != m_listTabs.end(); ++it, ++nIndex )
    {
        CIFSkillMastery* pTab = *it;
        if ( pTab->GetMasteryId() == dwMasteryId )
        {
            m_nActiveIndex = nIndex;
            m_dwCurActiveMasteryId = pTab->GetMasteryId();
            OwnerSkillWnd(this)->SetSelectedMastery(dwMasteryId);
            pTab->SetSelected(1);
        }
        else
        {
            pTab->SetSelected(0);
        }
    }
    OwnerSkillWnd(this)->UpdateMasterySkills(dwMasteryId);
}

// 0x6A0650
bool CIFSkillMasteryWndManager::SelectFirstMastery()
{
    if ( m_listTabs.empty() )
        return false;
    SelectMastery(m_listTabs.front()->GetMasteryId());
    return true;
}
