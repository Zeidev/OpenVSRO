#include "CIFTreeCtrl.h"
#include "CIFButtonTree.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE97A0 (registered at 0xD6B0D0): "CIFTreeCtrl", sizeof 0x3B4, base CIFWnd.
SGWndRuntimeClass g_CIFTreeCtrlRuntimeClass("CIFTreeCtrl",
                                            CIFTreeCtrl::CreateObject,
                                            CIFTreeCtrl::DestroyObject,
                                            &g_CIFWndRuntimeClass,
                                            sizeof(CIFTreeCtrl), 0);

// 0xD9E458: the CIFTreeCtrl message map (static data of the original).
BEGIN_MSGMAP(CIFTreeCtrl, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFTreeCtrl::OnNodeClick)           // 0x651A20
    MSGMAP_ENTRY(0x5, 0x0, 0, 0, MSGSIG_V_WPARAM_POINT, CIFTreeCtrl::OnSize)   // 0x64FC10
END_MSGMAP()

namespace
{
    const char* const s_szGripTexture   = "icon\\icon_default.ddj";
    const int         GRIP_SIZE         = 8;
    const short       GRIP_OFFSET       = -2;
    const int         MIN_WIDTH         = 100;     // the resize limits
    const int         MIN_HEIGHT        = 200;
    const int         MAX_WIDTH         = 300;
    const int         MAX_HEIGHT        = 400;
    const int         ROW_TEXT_MARGIN   = 32;      // a row is its text plus room for the connectors
    const int         ROW_TEXT_LAYOUT   = 2;       // text-board layout value 1 of a row
    const DWORD       COLOR_NORMAL      = 0xFFFFFFFF;
    const DWORD       COLOR_SELECTED    = 0xFFFFFF00;
}

// 0x6521F0
CIFTreeCtrl::CIFTreeCtrl()   // : CIFWnd() (0x654520)
{
    // m_dwSelectedId is left as it is; the root and the node map are empty.
}

// 0x652110 (scalar deleting 0x652290)
CIFTreeCtrl::~CIFTreeCtrl()
{
    ClearNodes();
    // The node map and the root (0x650620) - implicit; ~CIFWnd (0x653720) - implicit.
}

// 0x6522B0
CIFTreeCtrl* CIFTreeCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTreeCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTreeCtrl();
}

// 0x64FB90
void CIFTreeCtrl::DestroyObject(CIFTreeCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTreeCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6521C0)
void* CIFTreeCtrl::GetClassMetadataAddress()
{
    return &g_CIFTreeCtrlRuntimeClass;
}

// slot 1 (0x6521E0): the dword at record+0x0C (0xEE97AC).
INT_PTR CIFTreeCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTreeCtrlRuntimeClass.pParent;
}

// slot 3 (0x64FBD0)
void* CIFTreeCtrl::GetSharedDispatchMetadata()
{
    return &g_CIFTreeCtrlMessageMap;
}

// slot 10 (0x650E10)
char CIFTreeCtrl::OnCreate(int /*nParam*/)
{
    const LString strGrip(s_szGripTexture);
    CreateResizer(1, GRIP_SIZE, GRIP_SIZE, GRIP_OFFSET, GRIP_OFFSET, &strGrip);
    ConfigureResizer(MIN_WIDTH, MIN_HEIGHT, MAX_WIDTH, MAX_HEIGHT);
    return 1;
}

// slot 12 (0x64FBF0)
void CIFTreeCtrl::UpdateChildrenAndOrder()
{
}

// slot 13 (0x64FC00)
int CIFTreeCtrl::DispatchEnabledPhases()
{
    return 0;
}

// 0x651A20
void CIFTreeCtrl::OnNodeClick()
{
    LMap<DWORD, SIFTreeNode*>::Type::iterator itSelected = m_mapNodes.find(m_dwSelectedId);
    if ( itSelected != m_mapNodes.end() )
        static_cast<CIFWnd*>(CGWnd::GetWindowById(itSelected->second->m_dwWindowId))
            ->FontTexture().SetAllColorSlots(COLOR_NORMAL);

    CIFButtonTree* pRow = static_cast<CIFButtonTree*>(CGWnd::s_pMessageSender);
    SIFTreeNode* pNode = pRow->GetNode();
    pNode->m_bCollapsed = !pNode->m_bCollapsed;
    pRow->FontTexture().SetAllColorSlots(COLOR_SELECTED);
    m_dwSelectedId = pNode->m_dwWindowId;
    UpdateTreeLayout();
}

// 0x64FC10
void CIFTreeCtrl::OnSize(int /*nParam1*/, int /*nParam2*/, int /*nParam3*/)
{
}

// 0x651AD0
int CIFTreeCtrl::ClearNodes()
{
    for ( LMap<DWORD, SIFTreeNode*>::Type::iterator it = m_mapNodes.begin(); it != m_mapNodes.end(); ++it )
        CGWnd::ScheduleWindowDeleteById(it->second->m_dwWindowId);
    m_mapNodes.clear();
    m_root.m_lstChildren.clear();
    return 1;
}

// 0x651BD0
int CIFTreeCtrl::SetNodeCollapsed(DWORD dwNodeId, BOOL bCollapsed)
{
    LMap<DWORD, SIFTreeNode*>::Type::iterator it = m_mapNodes.find(dwNodeId);
    if ( it == m_mapNodes.end() )
        return 0;
    it->second->m_bCollapsed = bCollapsed;
    return 1;
}

// 0x651F10
DWORD CIFTreeCtrl::AddNode(const wchar_t* pszText, DWORD dwParentId, int /*nUnused*/)
{
    SIFTreeNode* pParent = &m_root;
    if ( dwParentId )
    {
        LMap<DWORD, SIFTreeNode*>::Type::iterator it = m_mapNodes.find(dwParentId);
        if ( it == m_mapNodes.end() )
            return 0;
        pParent = it->second;
    }

    RECT rc = { 0, 0, 0, 0 };
    CIFButtonTree* pRow = static_cast<CIFButtonTree*>(
        CGWnd::CreateWnd(this, &g_CIFButtonTreeRuntimeClass, &rc, CONTROL_ROW, 0));
    pRow->SetText(pszText);
    pRow->SetExtentAlias(pRow->FontTexture().GetTextWidth() + ROW_TEXT_MARGIN, pRow->FontTexture().GetTextHeight());
    pRow->SetLayoutValue1(ROW_TEXT_LAYOUT);

    SIFTreeNode* pNode = pRow->GetNode();
    pNode->m_bCollapsed = TRUE;
    pNode->m_dwWindowId = pRow->GetWindowId();
    m_mapNodes[pNode->m_dwWindowId] = pNode;
    pParent->m_lstChildren.push_back(pNode);
    UpdateTreeLayout();
    return pNode->m_dwWindowId;
}

// 0x6517D0
void CIFTreeCtrl::UpdateTreeLayout()
{
    POINT pt;
    GetPosition(&pt);
    LayoutChildren(&m_root, &pt, FALSE);
}

// 0x6516F0
void CIFTreeCtrl::LayoutChildren(SIFTreeNode* pNode, POINT* pPos, BOOL bHidden)
{
    pPos->x += ROW_HEIGHT;
    for ( LList<SIFTreeNode*>::Type::iterator it = pNode->m_lstChildren.begin(); it != pNode->m_lstChildren.end(); ++it )
    {
        SIFTreeNode* pChild = *it;
        CIFWnd* pRow = static_cast<CIFWnd*>(CGWnd::GetWindowById(pChild->m_dwWindowId));
        if ( !bHidden )
        {
            pPos->y += ROW_HEIGHT;
            pRow->SetPosition(pPos->x, pPos->y);
            pRow->RebuildGeometry();
        }
        pRow->SetVisible(bHidden == FALSE);
        const int yBefore = pPos->y;
        LayoutChildren(pChild, pPos, bHidden ? TRUE : pChild->m_bCollapsed);
        pChild->m_nVisibleRows = (pPos->y - yBefore) / ROW_HEIGHT;
    }
    pPos->x -= ROW_HEIGHT;
}
