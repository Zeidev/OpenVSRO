#include "CAlramGuideMgrWnd.h"
#include "CIFServerEventGuide.h"
#include "CIFOpenMarketAlramGuide.h"
#include "CIFEventGuideSecond.h"
#include "CIFConfirmReputationGuide.h"
#include "CIFEventGuide.h"
#include "CIFQuestInfoGuide.h"
#include "CIFLetterAlarmGuide.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE99A8 (registered at 0xD6B830): "CAlramGuideMgrWnd", sizeof 0x37C, base CIFWnd.
SGWndRuntimeClass g_CAlramGuideMgrWndRuntimeClass("CAlramGuideMgrWnd", CAlramGuideMgrWnd::CreateObject, CAlramGuideMgrWnd::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CAlramGuideMgrWnd), 0);

namespace
{
    const int GUIDE_SIZE      = 40;
    const int GUIDE_STEP_X    = 42;
    const int GUIDE_STEP_Y    = 44;
    const int GUIDES_PER_ROW  = 4;
}

// 0x65BF50
CAlramGuideMgrWnd::CAlramGuideMgrWnd()   // : CIFWnd() (0x654520)
{
    m_byCreatedCount = 0;
}

// 0x65C660: ~CIFWnd (0x653720).
CAlramGuideMgrWnd::~CAlramGuideMgrWnd()
{
    DestroyGuideWindows();
}

// 0x65C000
CAlramGuideMgrWnd* CAlramGuideMgrWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CAlramGuideMgrWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CAlramGuideMgrWnd();
}

// 0x65BB60
void CAlramGuideMgrWnd::DestroyObject(CAlramGuideMgrWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CAlramGuideMgrWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65BFD0)
void* CAlramGuideMgrWnd::GetClassMetadataAddress()
{
    return &g_CAlramGuideMgrWndRuntimeClass;
}

// slot 1 (0x65BFF0): the dword at record+0x0C.
INT_PTR CAlramGuideMgrWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CAlramGuideMgrWndRuntimeClass.pParent;
}

// slot 10 (0x65BB80)
char CAlramGuideMgrWnd::OnCreate(int /*nParam*/)
{
    SetVisible(1);
    return 1;
}

// 0x65C430
void CAlramGuideMgrWnd::LayoutGuideWindows()
{
    POINT pt;
    GetPosition(&pt);
    int nIndex = 1;
    for ( LList<CIFWnd*>::Type::iterator it = m_listGuides.begin(); it != m_listGuides.end(); ++it, ++nIndex )
    {
        pt.x -= GUIDE_STEP_X;
        CIFWnd* pGuide = *it;
        pGuide->MoveTo(pt.x, pt.y);
        pGuide->SetVisible(1);
        if ( m_byCreatedCount && !(nIndex % GUIDES_PER_ROW) )
        {
            POINT ptWindow;
            GetPosition(&ptWindow);
            pt.y += GUIDE_STEP_Y;
            pt.x = ptWindow.x;
        }
    }
}

// 0x65C4F0
void CAlramGuideMgrWnd::DestroyGuideWindows()
{
    for ( LList<CIFWnd*>::Type::iterator it = m_listGuides.begin(); it != m_listGuides.end(); ++it )
        CGWnd::ScheduleWindowDelete(*it);
}

// 0x65C540
char CAlramGuideMgrWnd::HasGuideWindow(int nControlId)
{
    for ( LList<CIFWnd*>::Type::iterator it = m_listGuides.begin(); it != m_listGuides.end(); ++it )
    {
        if ( (*it)->GetControlId() == nControlId )
            return 1;
    }
    return 0;
}

// 0x65C6F0
CIFWnd* CAlramGuideMgrWnd::GetOrCreateGuideWindow(UINT nControlId)
{
    for ( LList<CIFWnd*>::Type::iterator it = m_listGuides.begin(); it != m_listGuides.end(); ++it )
    {
        if ( (UINT)(*it)->GetControlId() == nControlId )
            return *it;
    }

    const RECT rcGuide = { 0, 0, GUIDE_SIZE, GUIDE_SIZE };   // x, y, cx, cy
    SGWndRuntimeClass* pClass = NULL;
    switch ( nControlId )
    {
    case GUIDE_SERVER_EVENT:        pClass = &g_CIFServerEventGuideRuntimeClass;       break;
    case GUIDE_OPEN_MARKET:         pClass = &g_CIFOpenMarketAlramGuideRuntimeClass;   break;
    case GUIDE_EVENT_SECOND:        pClass = &g_CIFEventGuideSecondRuntimeClass;       break;
    case GUIDE_CONFIRM_REPUTATION:  pClass = &g_CIFConfirmReputationGuideRuntimeClass; break;
    case GUIDE_EVENT:               pClass = &g_CIFEventGuideRuntimeClass;             break;
    case GUIDE_QUEST_INFO:          pClass = &g_CIFQuestInfoGuideRuntimeClass;         break;
    case GUIDE_LETTER_ALARM:        pClass = &g_CIFLetterAlarmGuideRuntimeClass;       break;
    }
    CIFWnd* pGuide = pClass ? static_cast<CIFWnd*>(CGWnd::CreateWnd(this, pClass, &rcGuide, nControlId, 0)) : NULL;
    ++m_byCreatedCount;
    m_listGuides.push_back(pGuide);
    LayoutGuideWindows();
    return pGuide;
}

// 0x65C870
void CAlramGuideMgrWnd::RemoveGuideWindow(int nControlId)
{
    for ( LList<CIFWnd*>::Type::iterator it = m_listGuides.begin(); it != m_listGuides.end(); ++it )
    {
        if ( (*it)->GetControlId() == nControlId )
        {
            CGWnd::ScheduleWindowDelete(*it);
            m_listGuides.erase(it);
            break;
        }
    }
    LayoutGuideWindows();
}
