#include "CGWnd.h"
#include "BSLib/BSDebug.h"   // BSDebugOutput (0x49D640)
#include "CGWndBase.h"
#include "CProcess.h"                           // g_CProcessRuntimeClass
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <string.h>                             // strcmp
#include <utility>                              // std::pair
#include <intrin.h>                             // __debugbreak


// Runtime-class records (built by the unported class-registration code).
// 0x0110F94C (registered at 0xD78EB0): "CGWnd", sizeof 0x84, base CGWndBase.
SGWndRuntimeClass g_CGWndRuntimeClass("CGWnd", CGWnd::CreateObject, CGWnd::DestroyObject,
                                      &g_CGWndBaseRuntimeClass, sizeof(CGWnd), 0);
// g_CProcessRuntimeClass (0x0110FA70, process windows) is declared by CProcess.h.

// --- process-global window state (gwnd.cpp) ---
CGWnd* CGWnd::s_pCaptureWindow = NULL;            // 0x0110F5FC
CGWnd* CGWnd::s_pFocusWindow   = NULL;            // 0x0110F600
CGWnd* CGWnd::s_pDragWindow    = NULL;            // 0x0110F604
CGWnd* CGWnd::s_pHoverWindow   = NULL;            // 0x0110F608
CGWnd* CGWnd::s_pMessageSender = NULL;            // 0x0110F60C
LList<CGWnd*>::Type CGWnd::s_rootWindows;          // 0x0110F624
DWORD  CGWnd::s_dwLastWindowId = 0;               // 0x0110F91C
LHashMap<DWORD, CGWnd*>::Type CGWnd::s_windowMap;  // 0x0110F924
LList<DWORD>::Type CGWnd::s_pendingDeleteIds;      // 0x0110F96C

// 0xB9E270
CGWnd::CGWnd()   // : CGWndBase() runs first
{
    m_bVisible = 1;
    m_bEnabled = 1;
    m_byPhaseGate = 1;
    m_by64 = 0;
    SetCanFocus(0);
}

// 0xB9E620
CGWnd* CGWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGWnd();
}

// 0xB9E250
void CGWnd::DestroyObject(CGWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CGWnd();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0xB9D7A0). Clears the capture / drag / focus windows when they still
// name this object, then chains to ~CGWndBase (0xB912C0, implicit tail). The hover window is not
// cleared here (DestroyWnd resets it).
CGWnd::~CGWnd()
{
    if ( s_pCaptureWindow == this )
        s_pCaptureWindow = NULL;
    if ( s_pDragWindow == this )
        s_pDragWindow = NULL;
    if ( s_pFocusWindow == this )
        s_pFocusWindow = NULL;
}

// slot 0 (0x571900)
void* CGWnd::GetClassMetadataAddress()
{
    return &g_CGWndRuntimeClass;
}

// slot 1 (0x571910): the dword at record+0x0C (0x0110F958).
INT_PTR CGWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CGWndRuntimeClass.pParent;
}

// slot 12 (0xB9D7E0)
void CGWnd::UpdateChildrenAndOrder()
{
    // Empty hook (single `retn`).
}

// slot 13 (0xB9D850). The hidden path returns 0 (the original leaves EAX untouched).
int CGWnd::DispatchEnabledPhases()
{
    // Not in the original (fix): entered again for its own picture, a bare window has none (the
    // original called itself until the stack overflowed).
    if ( s_pDrawnWnd == this )
        return 0;
    if ( m_bVisible )
    {
        CGWndBase* pOuter = s_pDrawnWnd;
        s_pDrawnWnd = this;
        DispatchEnabledPhases();           // virtual: the window's own picture
        s_pDrawnWnd = pOuter;
        OnPhaseMiddle();
        return OnPhaseLast();
    }
    return 0;
}

// slot 14 (0xBA0300): run the middle phase over the window's children. Under the child-list lock,
// dispatch the base enabled-phase routine on each alive non-top-level owned child; then, outside the
// lock, dispatch CGWnd's own enabled-phase routine on each window of the top-level list.
int CGWnd::OnPhaseMiddle()
{
    LockChildList(1);
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        CGWndBase* pChild = *it;
        if ( pChild->m_nActive && !pChild->m_byTopLevel )
            pChild->CGWndBase::DispatchEnabledPhases();
    }
    UnlockChildList(1);

    if ( m_pTopLevelWindows )
    {
        LList<CGWndBase*>::Type& topLevel = *m_pTopLevelWindows;
        for ( LList<CGWndBase*>::Type::iterator it = topLevel.begin(); it != topLevel.end(); ++it )
            static_cast<CGWnd*>(*it)->CGWnd::DispatchEnabledPhases();
    }
    return 0;   // original EAX here is incidental residue of the traversal
}

// slot 15 (0xB9D880)
int CGWnd::OnPhaseLast()
{
    // Empty hook (single `retn`); EAX is left untouched by the original.
    return 0;
}

// slot 16 (0xB9D7F0)
int CGWnd::DispatchEnabledPhasesAlias()
{
    DispatchEnabledPhases();
    OnPhaseMiddle();
    return OnPhaseLast();
}

// slot 17 (0xB9D890)
char CGWnd::DispatchInputTree(MSG* /*pMsg*/)
{
    // `xor al, al; retn 4` - clears AL only; the high 24 bits of EAX survive in the original.
    return 0;
}

// slot 24 (0xB9D810)
int CGWnd::RedrawAtReferenceOffset(int x, int y)
{
    int dy = y - m_nPosY;
    int dx = x - m_nPosX;
    TranslateSubtree(dx, dy);          // through the stdcall forwarder 0xB90DB0
    DispatchEnabledPhasesAlias();      // vtable +0x40 == slot 16
    return TranslateSubtree(-dx, -dy);
}

// slot 25 (0xB9DB70)
char CGWnd::OnDragBegin(INT_PTR /*nParam*/)
{
    return 1;
}

// slot 26 (0xB9DB80)
void CGWnd::OnDragEnd(INT_PTR /*nParam*/)
{
    // Empty hook (`ret 4`).
}

// slot 27 (0xB9DB90)
char CGWnd::DefaultAccept()
{
    return 1;
}

// slot 28 (0xB9DBA0)
char CGWnd::DefaultReject(CGWnd* /*pSource*/, INT_PTR /*arg2*/, int /*nDepth*/)
{
    return 0;
}

// slots 29-35 (0x46FD70..0x46FD10): shared `xor eax, eax; retn 0Ch` stubs.
int CGWnd::StubReturnZero29(int, int, int) { return 0; }
int CGWnd::StubReturnZero30(int, int, int) { return 0; }
int CGWnd::StubReturnZero31(int, int, int) { return 0; }
int CGWnd::StubReturnZero32(int, int, int) { return 0; }
int CGWnd::StubReturnZero33(int, int, int) { return 0; }
int CGWnd::StubReturnZero34(int, int, int) { return 0; }
int CGWnd::StubReturnZero35(int, int, int) { return 0; }

// slot 36 (0x46FD00): `xor eax, eax; retn 10h`.
int CGWnd::OnMouseWheel(int /*nKeys*/, int /*nDelta*/, int /*x*/, int /*y*/)
{
    return 0;
}

// slot 37 (0x4F6CA0)
void CGWnd::OnGeometryChanged()
{
    // Empty hook (single `retn`).
}

// 0xB8F150
char CGWnd::BubbleMessage(int nId, DWORD dwMessage, const MSG* pMsg, int* pDepth)
{
    if ( !s_pMessageSender )
        s_pMessageSender = this;
    if ( DispatchMessageToHandlers(nId, dwMessage, pMsg, pDepth) )
    {
        s_pMessageSender = NULL;
        return 1;
    }
    if ( m_pParent && m_pParent->BubbleMessage(nId, dwMessage, pMsg, pDepth) )
    {
        s_pMessageSender = NULL;
        return 1;
    }
    s_pMessageSender = NULL;
    return 0;
}

// 0xB8F1D0
char CGWnd::BubbleMessageToParent(int nId, DWORD dwMessage, const MSG* pMsg, int* pDepth)
{
    if ( !s_pMessageSender )
        s_pMessageSender = this;
    if ( m_pParent )
        return m_pParent->BubbleMessage(nId, dwMessage, pMsg, pDepth);
    // Without a parent the sender is cleared as BubbleMessage would (the original keeps it, so the
    // next bubbled message reports this window as its sender).
    s_pMessageSender = NULL;
    return 0;
}

// 0xB8F3D0
bool CGWnd::HitTestPoint(int x, int y) const
{
    if ( m_nPosX + m_hitAdjust[0] <= x && x <= m_nPosX + m_nExtentX + m_hitAdjust[2] )
    {
        if ( m_nPosY + m_hitAdjust[1] <= y && y <= m_nPosY + m_nExtentY + m_hitAdjust[3] )
            return true;
    }
    return false;
}

// 0xB8F540
int CGWnd::SetEnabled(unsigned char bEnabled)
{
    m_bEnabled = bEnabled;
    return SendCommandMessage(0x4005, bEnabled, 0);
}

// 0xB9D8A0
int CGWnd::SendCommandMessage(int nCode, INT_PTR wParam, int lParam)
{
    // The command travels as a MSG {message = code, wParam, lParam}; hwnd/time/pt stay unset as in
    // the original. Depth 1: only this window's handlers.
    MSG msg;
    msg.message = nCode;
    msg.wParam = wParam;
    msg.lParam = lParam;
    int nDepth = 1;
    return (unsigned char)BubbleMessage(0, nCode << 16, &msg, &nDepth);
}

// 0xB9D8F0
int CGWnd::SendCommandMessageAndParent(int nCode, int wParam, int lParam)
{
    if ( !m_pParent )
        return 0;
    MSG msg;
    msg.message = nCode;
    msg.wParam = wParam;
    msg.lParam = lParam;
    int nDepth = 2;
    return (unsigned char)BubbleMessage(0, nCode << 16, &msg, &nDepth);
}

// 0xB9D940
bool CGWnd::IsAncestorOf(const CGWnd* pWnd) const
{
    if ( this )   // the original tests ECX (callers pass possibly-null windows)
    {
        for ( const CGWnd* pWalk = pWnd; pWalk; pWalk = pWalk->m_pParent )
        {
            if ( pWalk == this )
                return true;
        }
    }
    return false;
}

// 0xB9D980
CGWnd* CGWnd::SetCapture()
{
    CGWnd* pPrevious = s_pCaptureWindow;
    s_pCaptureWindow = this;
    SendCommandMessage(0x4007, 1, 0);
    return pPrevious;
}

// 0xB9D9C0
char CGWnd::ReleaseCapture()
{
    if ( s_pCaptureWindow != this )
        return 0;
    s_pCaptureWindow = NULL;
    SendCommandMessage(0x4007, 0, 0);
    return 1;
}

// 0xB9D9F0
CGWnd* CGWnd::SetFocusWindow()
{
    CGWnd* pPrevious = s_pFocusWindow;
    if ( pPrevious != this )
    {
        if ( m_bCanFocus )
        {
            s_pFocusWindow = this;
            SendCommandMessage(0x4008, 1, 0);
        }
        else
        {
            s_pFocusWindow = NULL;
        }
        if ( pPrevious )
            pPrevious->SendCommandMessage(0x4008, 0, 0);
    }
    return pPrevious;
}

// 0xB9DA80
bool CGWnd::IsInFocusChain(int bNoFocusCounts) const
{
    const CGWnd* pWalk = this;
    for ( ;; )
    {
        if ( bNoFocusCounts && !GetFocusWindow() )
            return true;
        if ( !pWalk->GetParent() )
            return false;
        if ( pWalk->IsFocus() )
            return true;
        pWalk = pWalk->GetParent();
    }
}

// 0xB9DB10
void CGWnd::SetDragWindow(CGWnd* pWnd)
{
    if ( s_pDragWindow == pWnd )
        return;
    if ( s_pDragWindow )
        s_pDragWindow->OnDragEnd(0);           // slot 26 via [vptr+0x68]
    s_pDragWindow = pWnd;
    if ( pWnd && !pWnd->OnDragBegin(0) )       // slot 25 via [vptr+0x64]
        s_pDragWindow = NULL;
}

// 0xB9DBB0
void CGWnd::SetHoverWindow(CGWnd* pWnd)
{
    CGWnd* pPrevious = s_pHoverWindow;
    if ( pPrevious == pWnd )
        return;
    s_pHoverWindow = pWnd;
    // Only the message field of the local MSG is set (the rest is stack residue in the original).
    MSG msg;
    if ( pPrevious )
    {
        msg.message = 0x400A;                   // hover leave
        pPrevious->OnWndMessage(&msg);          // slot 19 via [vptr+0x4C]
    }
    if ( pWnd )
    {
        msg.message = 0x4009;                   // hover enter
        pWnd->OnWndMessage(&msg);
    }
}

// 0xB9DC30
int CGWnd::GetMessageSenderId()
{
    if ( s_pMessageSender )
        return (int)s_pMessageSender->GetWindowId();
    return -1;
}

// 0xB9DC60
int CGWnd::GetMessageSenderControlId()
{
    if ( s_pMessageSender )
        return s_pMessageSender->GetControlId();
    return -1;
}

// 0xBA03A0
void CGWnd::AddToTopLevelList()
{
    if ( !m_byTopLevel )
    {
        m_byTopLevel = 1;
        s_topLevelWindows.push_back(this);
    }
}

// 0xBA03F0 (no list guard in the original)
bool CGWnd::HasCaptureInChildren()
{
    for ( LList<CGWndBase*>::Type::iterator it = m_children.begin(); it != m_children.end(); ++it )
    {
        CGWnd* pChild = static_cast<CGWnd*>(*it);
        if ( pChild->m_nActive && (pChild->IsCapture() || pChild->HasCaptureInChildren()) )
            return true;
    }
    return false;
}

// 0xBA0E10
bool CGWnd::IsWindowRegistered(const CGWnd* pWnd)
{
    for ( LHashMap<DWORD, CGWnd*>::Type::const_iterator it = s_windowMap.begin(); it != s_windowMap.end(); ++it )
    {
        if ( it->second == pWnd )
            return true;
    }
    return false;
}

// 0xBA0E40
int CGWnd::ScheduleWindowDelete(CGWnd* pWnd)
{
    if ( !IsWindowRegistered(pWnd) || !pWnd->IsDerivedKindOf(&g_CGWndRuntimeClass) )
        return 0;
    pWnd->m_nActive = 0;
    s_pendingDeleteIds.push_back(pWnd->GetWindowId());
    return 1;
}

// 0xBA1140
CGWnd* CGWnd::GetWindowById(DWORD dwId)
{
    LHashMap<DWORD, CGWnd*>::Type::iterator it = s_windowMap.find(dwId);
    if ( it == s_windowMap.end() )
        return NULL;
    return it->second;
}

// 0xBA12B0
int CGWnd::DestroyScheduledWindows()
{
    for ( LList<DWORD>::Type::iterator it = s_pendingDeleteIds.begin(); it != s_pendingDeleteIds.end(); ++it )
    {
        CGWnd* pWnd = GetWindowById(*it);
        if ( pWnd )
            DestroyWnd(pWnd);
    }
    s_pendingDeleteIds.clear();
    return 1;
}

// 0xBA1330
int CGWnd::ScheduleWindowDeleteById(DWORD dwId)
{
    CGWnd* pWnd = GetWindowById(dwId);
    if ( !pWnd )
        return 0;
    return ScheduleWindowDelete(pWnd);
}

// 0xBA1190
int CGWnd::DestroyWnd(CGWnd* pWnd)
{
    // A parentless window leaves the root list (first match).
    if ( !pWnd->m_pParent )
    {
        for ( LList<CGWnd*>::Type::iterator it = s_rootWindows.begin(); it != s_rootWindows.end(); ++it )
        {
            if ( *it == pWnd )
            {
                s_rootWindows.erase(it);
                break;
            }
        }
    }

    // Children first; each one unlinks itself from this list (RemoveChildReference below).
    while ( !pWnd->m_children.empty() )
    {
        pWnd->LockChildList(1);
        CGWndBase* pFirst = pWnd->m_children.front();
        pWnd->UnlockChildList(1);
        DestroyWnd(static_cast<CGWnd*>(pFirst));
    }

    pWnd->OnDestroy();                         // slot 11 via [vptr+0x2C]
    if ( GetHoverWindow() == pWnd )
        SetHoverWindow(NULL);
    if ( CGWnd* pParent = pWnd->GetParent() )
        pParent->RemoveChildReference(pWnd);   // slot 9 via [vptr+0x24]

    LHashMap<DWORD, CGWnd*>::Type::iterator it = s_windowMap.find(pWnd->m_hgWnd);
    if ( it == s_windowMap.end() )
        return 0;
    s_windowMap.erase(it);
    pWnd->m_hgWnd = 0;
    const SGWndRuntimeClass* pClass = static_cast<const SGWndRuntimeClass*>(pWnd->GetClassMetadataAddress());
    pClass->pfnDestroyObject(pWnd);
    return 1;
}

// 0xBA1950
void CGWnd::LogWindowStatistics()
{
    // Pointer-identity name checks in the original (string pooling); compared by content here.
    static const char s_szStateSlot[]       = "CIFStateSlot";
    static const char s_szMagicStateBoard[] = "CIFMagicStateBoard";
    static const char s_szBuffViewer[]      = "CIFBuffViewer";
    static const char s_szStatic[]          = "CIFStatic";
    const int nReportThreshold = 10;          // per-class counts below this are not listed

    int nTotal = (int)s_windowMap.size();
    int nDead = 0;
    int nVisible = 0;
    int nMagicStateBoardChildren = 0;         // child count of the last CIFMagicStateBoard seen
    int nMagicStateBoardSlots = 0;            // CIFStateSlots whose parent is a CIFMagicStateBoard
    int nBuffViewerChildren = 0;              // summed child count of the CIFBuffViewers
    int nBuffViewerSlots = 0;                 // CIFStateSlots whose parent is a CIFBuffViewer
    LHashMap<LString, int>::Type countByName;
    LHashMap<LString, int>::Type deadCountByName;
    LMap<std::pair<int, int>, int>::Type staticCountByPosition;   // CIFStatic windows per position

    for ( LHashMap<DWORD, CGWnd*>::Type::iterator it = s_windowMap.begin(); it != s_windowMap.end(); ++it )
    {
        CGWnd* pWnd = it->second;
        const SGWndRuntimeClass* pClass = static_cast<const SGWndRuntimeClass*>(pWnd->GetClassMetadataAddress());
        LString strName(pClass->pszName);

        if ( !pWnd->m_nActive )
        {
            ++nDead;
            ++deadCountByName[strName];
        }

        LVector<int>::Type childIds;
        if ( strName == s_szStateSlot )
        {
            const SGWndRuntimeClass* pParentClass =
                static_cast<const SGWndRuntimeClass*>(pWnd->GetParent()->GetClassMetadataAddress());
            if ( strcmp(pParentClass->pszName, s_szMagicStateBoard) == 0 )
                ++nMagicStateBoardSlots;
            pParentClass = static_cast<const SGWndRuntimeClass*>(pWnd->GetParent()->GetClassMetadataAddress());
            if ( strcmp(pParentClass->pszName, s_szBuffViewer) == 0 )
                ++nBuffViewerSlots;
        }
        else if ( strName == s_szMagicStateBoard )
        {
            nMagicStateBoardChildren = pWnd->CollectChildControlIds(&childIds);
        }
        else if ( strName == s_szBuffViewer )
        {
            nBuffViewerChildren += pWnd->CollectChildControlIds(&childIds);
        }
        else if ( strName == s_szStatic )
        {
            POINT ptPos;
            pWnd->GetPosition(&ptPos);
            ++staticCountByPosition[std::make_pair((int)ptPos.x, (int)ptPos.y)];
        }

        if ( pWnd->IsVisible() )
            ++nVisible;
        ++countByName[strName];
    }

    BSDebugOutput("T(%d), D(%d : %d), S(%d), C(%d) ST(%d)", nTotal, nDead, (int)s_pendingDeleteIds.size(),
                   nVisible, (int)countByName.size(), (int)staticCountByPosition.size());
    for ( LHashMap<LString, int>::Type::iterator it = countByName.begin(); it != countByName.end(); ++it )
    {
        if ( (unsigned)it->second >= (unsigned)nReportThreshold )
            BSDebugOutput("%s - %d", it->first.c_str(), it->second);
    }
    BSDebugOutput("%s : child(%d), RefChild(%d)", s_szMagicStateBoard, nMagicStateBoardChildren, nMagicStateBoardSlots);
    BSDebugOutput("%s : child(%d), RefChild(%d)", s_szBuffViewer, nBuffViewerChildren, nBuffViewerSlots);
    for ( LHashMap<LString, int>::Type::iterator it = deadCountByName.begin(); it != deadCountByName.end(); ++it )
    {
        if ( (unsigned)it->second >= (unsigned)nReportThreshold )
            BSDebugOutput("Dead Wnd : %s - %d", it->first.c_str(), it->second);
    }
    BSDebugOutput("Del WndCnt( Cnt:%d)", (int)s_pendingDeleteIds.size());
}

// 0xBA20B0
CGWnd* CGWnd::CreateWnd(CGWnd* pParent, SGWndRuntimeClass* pClass, const RECT* pRect, int nControlId,
                        DWORD dwCreateParam)
{
    if ( !pClass && !BSAssertDialog(668, ".\\gwnd.cpp", "p") )
        __debugbreak();

    if ( !pParent )
    {
        if ( !BSAssertDialog(669, ".\\gwnd.cpp", "pParent == NULL (%s,%d,%d)", pClass->pszName2, nControlId,
                             dwCreateParam) )
            __debugbreak();
    }
    else if ( pParent == (CGWnd*)-1 )
    {
        pParent = NULL;                        // explicit "no parent"
    }

    if ( !pClass->IsBaseDerivedFrom(&g_CGWndRuntimeClass) )
    {
        if ( !BSAssertDialog(675, ".\\gwnd.cpp", "%s", pClass->pszName, g_CGWndRuntimeClass.pszName) )
            __debugbreak();
        return NULL;
    }

    if ( s_windowMap.size() >= (size_t)MAX_WINDOWS )
    {
        LogWindowStatistics();
        if ( !BSAssertDialog(681, ".\\gwnd.cpp", "%s Create Err(Overed 7000)! ", pClass->pszName) )
            __debugbreak();
        return NULL;
    }

    CGWnd* pWnd = static_cast<CGWnd*>(pClass->pfnCreateObject());

    // Next free window id; 0 is never used.
    do
    {
        do
            ++s_dwLastWindowId;
        while ( !s_dwLastWindowId );
    }
    while ( s_windowMap.find(s_dwLastWindowId) != s_windowMap.end() );

    pWnd->m_hgWnd = s_dwLastWindowId;
    pWnd->m_pParent = pParent;
    pWnd->m_nControlId = nControlId;
    pWnd->m_dwCreateParam = dwCreateParam;
    pWnd->m_nPosX = pRect->left;               // {x, y, cx, cy} carried in a RECT
    pWnd->m_nPosY = pRect->top;
    pWnd->m_nExtentX = pRect->right;
    pWnd->m_nExtentY = pRect->bottom;
    s_windowMap[s_dwLastWindowId] = pWnd;

    if ( pParent )
    {
        // The original appends under the READ guard (slot 7 itself takes no lock).
        pParent->LockChildList(1);
        pParent->AppendChildReference(pWnd);   // slot 7 via [vptr+0x1C]
        pParent->UnlockChildList(1);
        pWnd->m_nPosX += pParent->m_nPosX;
        pWnd->m_nPosY += pParent->m_nPosY;
    }

    if ( pClass->IsBaseDerivedFrom(&g_CProcessRuntimeClass) )
    {
        // Process windows are top-level and route input / draw through the top-level list first.
        pWnd->m_byTopLevel = 1;
        pWnd->m_pTopLevelWindows = &s_topLevelWindows;
    }
    else
    {
        pWnd->OnCreate(0);                     // slot 10 via [vptr+0x28]
        if ( !pParent )
            s_rootWindows.push_back(pWnd);
    }

    pWnd->SendCommandMessage(0x4001, 0, 0);    // created
    return pWnd;
}
