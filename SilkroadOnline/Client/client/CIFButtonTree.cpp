#include "CIFButtonTree.h"
#include "SIFTreeNode.h"
#include "SGWndRuntimeClass.h"
#include "CGame.h"                              // DrawScreenLine
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9780 (registered at 0xD6B0C0): "CIFButtonTree", sizeof 0x3D8, base CIFButton.
SGWndRuntimeClass g_CIFButtonTreeRuntimeClass("CIFButtonTree",
                                              CIFButtonTree::CreateObject,
                                              CIFButtonTree::DestroyObject,
                                              &g_CIFButtonRuntimeClass,
                                              sizeof(CIFButtonTree), 0);

// 0xD9E460: the CIFButtonTree message map (static data of the original).
BEGIN_MSGMAP(CIFButtonTree, CIFButton)
END_MSGMAP()

namespace
{
    const DWORD kConnectorColor = 0xFF20FF20;   // the tree's connector lines
    const float kConnectorDepth = 1.0f;
    const int   kOriginX        = 4;            // the expander's top-left from the row position
    const int   kOriginY        = 3;
    const int   kExpanderSize   = 6;            // the expander box
    const int   kStemEnd        = 26;           // the stem ends 26 px right of the origin
    const int   kBranchX        = 19;           // the branch line under the row
    const int   kRowHeight      = 16;           // CIFTreeCtrl's row pitch
}

// 0x650900
CIFButtonTree::CIFButtonTree()   // : CIFButton() (0x656490)
{
    m_pNode = new SIFTreeNode();
}

// 0x6507F0 (scalar deleting 0x650990, CTextBoard thunk 0x650840)
CIFButtonTree::~CIFButtonTree()
{
    // The node is freed with the CRT (operator delete).
    delete m_pNode;
    // ~CIFButton (0x656760) - implicit.
}

// 0x6509B0
CIFButtonTree* CIFButtonTree::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFButtonTree));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFButtonTree();
}

// 0x64FBB0
void CIFButtonTree::DestroyObject(CIFButtonTree* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFButtonTree();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x650830)
void* CIFButtonTree::GetClassMetadataAddress()
{
    return &g_CIFButtonTreeRuntimeClass;
}

// slot 1 (0x650850): the dword at record+0x0C (0xEE978C).
INT_PTR CIFButtonTree::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFButtonTreeRuntimeClass.pParent;
}

// slot 3 (0x64FBE0)
void* CIFButtonTree::GetSharedDispatchMetadata()
{
    return &g_CIFButtonTreeMessageMap;
}

// slot 13 (0x64FF90)
int CIFButtonTree::DispatchEnabledPhases()
{
    // (EAX of the original is a leftover of the last call; the button's result is returned here.)
    const int nResult = CIFButton::DispatchEnabledPhases();
    POINT pt;
    GetPosition(&pt);
    const int x = pt.x + kOriginX;
    const int y = pt.y + kOriginY;
    const int yMid = y + kExpanderSize / 2;
    const bool bHasChildren = m_pNode->m_lstChildren.size() != 0;

    // The stem: from the expander's left edge, or from its middle for a leaf.
    DrawScreenLine(bHasChildren ? x : x + kExpanderSize / 2, yMid, x + kStemEnd, yMid, kConnectorColor,
                   kConnectorDepth);
    if ( !bHasChildren )
        return nResult;

    // The expander box and its vertical bar.
    DrawScreenLine(x, y, x + kExpanderSize, y, kConnectorColor, kConnectorDepth);
    DrawScreenLine(x + kExpanderSize, y, x + kExpanderSize, y + kExpanderSize, kConnectorColor, kConnectorDepth);
    DrawScreenLine(x + kExpanderSize, y + kExpanderSize, x, y + kExpanderSize, kConnectorColor, kConnectorDepth);
    DrawScreenLine(x, y + kExpanderSize, x, y, kConnectorColor, kConnectorDepth);
    DrawScreenLine(x + kExpanderSize / 2, y, x + kExpanderSize / 2, y + kExpanderSize, kConnectorColor,
                   kConnectorDepth);

    // The branch line down along the visible child rows.
    if ( m_pNode->m_nVisibleRows )
        DrawScreenLine(x + kBranchX, yMid, x + kBranchX, yMid + kRowHeight * m_pNode->m_nVisibleRows,
                       kConnectorColor, kConnectorDepth);
    return nResult;
}
