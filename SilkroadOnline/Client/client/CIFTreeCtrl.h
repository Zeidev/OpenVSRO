#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap
#include "CIFWnd.h"
#include "SIFTreeNode.h"

struct SGWndRuntimeClass;

// CIFTreeCtrl (RTTI .?AVCIFTreeCtrl@@): a resizable tree view (the console's window-tree tool). Each
// node is a CIFButtonTree row (control id 1) laid out 16 px below the previous visible row and
// indented 16 px per level; a click on a row toggles its children and highlights it (yellow, the
// previously selected row back to white). Nodes are added under a parent node by the parent row's
// window id (0: the root) and are identified by their row's window id.
// sizeof 0x3B4 (the factory CreateObject 0x6522B0 allocates 948 bytes). Runtime-class record
// 0xEE97A0 (registered at 0xD6B0D0, deleter 0x64FB90), base CIFWnd.
//
// Primary vtable 0xD9E5EC (CIFWnd's 49 slots); overrides:
//   0 0x6521C0 GetClassMetadataAddress   1 0x6521E0 GetClassMetadataValue   2 0x652290 ~CIFTreeCtrl
//   3 0x64FBD0 GetSharedDispatchMetadata 10 0x650E10 OnCreate              12 0x64FBF0 UpdateChildrenAndOrder
//  13 0x64FC00 DispatchEnabledPhases
// Message map 0xD9E458 (base CIFWnd's 0xD9E6CC, entries 0xEB6980, handlers stored by the dynamic
// initializer 0xD6B100): message 1 (click) of control 1 (a row) MSGSIG 0xC -> OnNodeClick (0x651A20);
// message 5 (WM_SIZE) MSGSIG 0x11 -> OnSize (0x64FC10, empty).
class CIFTreeCtrl : public CIFWnd
{
public:
    enum
    {
        CONTROL_ROW = 1,   // every CIFButtonTree row
        ROW_HEIGHT  = 16,  // row pitch and indent per level
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6521C0): the CIFTreeCtrl runtime-class record (0xEE97A0).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6521E0): the record's +0x0C dword (0xEE97AC, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x652110 (scalar deleting 0x652290 frees through MemCacheFree).
    virtual ~CIFTreeCtrl();
    // slot 3 (0x64FBD0): the CIFTreeCtrl message map (0xD9E458).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x650E10): a resize grip (8 x 8 "icon\icon_default.ddj", 2 px in from the corner) with
    // the size limits 100 x 200 .. 300 x 400. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x64FBF0): nothing (the per-window update is not run).
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x64FC00): nothing (EAX of the original is left as it was; 0 here).
    virtual int DispatchEnabledPhases();

public:
    // 0x6521F0
    CIFTreeCtrl();

    // 0x6522B0: factory create entry of the runtime-class record: MemCacheAlloc(0x3B4) + ctor; NULL
    // when the allocation fails.
    static CIFTreeCtrl* CreateObject();
    // 0x64FB90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTreeCtrl* pObject);

    // --- message-map handlers ---
    // 0x651A20: a row was clicked (the message sender): the previously selected row back to white,
    // the clicked node's children shown / hidden, the row yellow and selected; the rows laid out.
    void OnNodeClick();
    // 0x64FC10: WM_SIZE: nothing.
    void OnSize(int nParam1, int nParam2, int nParam3);

    // 0x651AD0: every row window scheduled for deletion, the node map and the root's children
    // emptied. 1.
    int  ClearNodes();
    // 0x651BD0: the collapsed flag of the node shown by row dwNodeId. 0 when there is no such node.
    int  SetNodeCollapsed(DWORD dwNodeId, BOOL bCollapsed);
    // 0x651F10: a new collapsed row with pszText under the node of row dwParentId (0: the root),
    // sized to its text plus 32 px, appended to the parent's children, then the rows laid out.
    // Returns the new row's window id (the node id), 0 when dwParentId is not a node. nUnused is not
    // read.
    DWORD AddNode(const wchar_t* pszText, DWORD dwParentId, int nUnused);
    // 0x6517D0: the rows laid out from the control's position.
    void UpdateTreeLayout();

private:
    // 0x6516F0 (stdcall free function of the original): the children of pNode laid out from *pPos:
    // one indent right, then each child 16 px further down (unless hidden), shown or hidden, its
    // own children after it (hidden when it is collapsed); the node's visible row count recorded.
    // *pPos ends one indent left again, below the last visible row.
    static void LayoutChildren(SIFTreeNode* pNode, POINT* pPos, BOOL bHidden);

public:
    DWORD                                m_dwSelectedId;  // +0x36C the selected row (window id)
    SIFTreeNode                          m_root;          // +0x370 the invisible root node
    LMap<DWORD, SIFTreeNode*>::Type      m_mapNodes;      // +0x3A8 row window id -> its node

private:
    CIFTreeCtrl(const CIFTreeCtrl&);            // not defined
    CIFTreeCtrl& operator=(const CIFTreeCtrl&); // not defined
};

C_ASSERT(offsetof(CIFTreeCtrl, m_dwSelectedId) == 0x36C);
C_ASSERT(offsetof(CIFTreeCtrl, m_root)         == 0x370);
C_ASSERT(offsetof(CIFTreeCtrl, m_mapNodes)     == 0x3A8);
C_ASSERT(sizeof(CIFTreeCtrl) == 0x3B4);

// 0x00EE97A0: the CIFTreeCtrl runtime-class record (defined in CIFTreeCtrl.cpp).
extern SGWndRuntimeClass g_CIFTreeCtrlRuntimeClass;
