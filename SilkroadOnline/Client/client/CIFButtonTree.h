#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFButton.h"

struct SIFTreeNode;
struct SGWndRuntimeClass;

// CIFButtonTree (RTTI .?AVCIFButtonTree@@): one row of a CIFTreeCtrl. A CIFButton (control id 1 under
// the tree) that owns the tree node it shows (SIFTreeNode, allocated in the constructor) and draws
// the tree's connector lines next to its text: the stem to the row and, for a node with children,
// the expander box and the branch line down along its visible child rows.
// sizeof 0x3D8 (the factory CreateObject 0x6509B0 allocates 984 bytes). Runtime-class record
// 0xEE9780 (registered at 0xD6B0C0, deleter 0x64FBB0), base CIFButton.
//
// Primary vtable 0xD9E4B4 (CIFButton's 52 slots); overrides:
//   0 0x650830 GetClassMetadataAddress   1 0x650850 GetClassMetadataValue   2 0x650990 ~CIFButtonTree
//   3 0x64FBE0 GetSharedDispatchMetadata 13 0x64FF90 DispatchEnabledPhases
// Secondary (CTextBoard): only slot 0 0x650840 (dtor thunk).
// Message map 0xD9E460 (base CIFButton's 0xD9E8D0, entries 0xEE97C0): no entries of its own.
class CIFButtonTree : public CIFButton
{
public:
    // --- CIFButton slot overrides ---
    // slot 0 (0x650830): the CIFButtonTree runtime-class record (0xEE9780).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x650850): the record's +0x0C dword (0xEE978C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6507F0 (scalar deleting 0x650990 frees through MemCacheFree).
    virtual ~CIFButtonTree();
    // slot 3 (0x64FBE0): the CIFButtonTree message map (0xD9E460).
    virtual void* GetSharedDispatchMetadata();
    // slot 13 (0x64FF90, code outside any IDA function): CIFButton's, then the connector lines (2D
    // screen lines in 0xFF20FF20): the stem from the expander (or, without children, from its middle)
    // to the text, and with children the 6 x 6 expander box with its vertical bar and the branch
    // line down along the node's visible rows.
    virtual int DispatchEnabledPhases();

public:
    // 0x650900
    CIFButtonTree();

    // 0x6509B0: factory create entry of the runtime-class record: MemCacheAlloc(0x3D8) + ctor; NULL
    // when the allocation fails.
    static CIFButtonTree* CreateObject();
    // 0x64FBB0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFButtonTree* pObject);

    // The node this row shows (owned).
    SIFTreeNode* GetNode() const { return m_pNode; }

public:
    SIFTreeNode* m_pNode;   // +0x3D4 the node (operator new in the ctor, deleted in the dtor)

private:
    CIFButtonTree(const CIFButtonTree&);            // not defined
    CIFButtonTree& operator=(const CIFButtonTree&); // not defined
};

C_ASSERT(sizeof(CIFButtonTree) == 0x3D8);
C_ASSERT(offsetof(CIFButtonTree, m_pNode) == 0x3D4);

// 0x00EE9780: the CIFButtonTree runtime-class record (defined in CIFButtonTree.cpp).
extern SGWndRuntimeClass g_CIFButtonTreeRuntimeClass;
