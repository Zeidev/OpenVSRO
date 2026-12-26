#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFComboBox;

// CIFGhachaSelectWnd (RTTI .?AVCIFGhachaSelectWnd@@, IFGhachaSelectWnd.cpp): the category picker of
// the gacha window (CIFGhaCha, control 600 of its "GhachaSelect" section; layout
// resinfo\ifghachaselectwnd.txt): three drop-down lists, the category (41), the item of the category
// (42) and its class / grade (43), filled from CGlobalDataManager's gacha tree. Entry 0 of each list
// is "select" (or "end" when there is nothing to choose); entry n is the (n-1)th category / item.
// Confirming hands the chosen TypeID and grade to the gacha window. sizeof 0x7E8 (the factory
// CreateObject 0x749F00 allocates 2024 bytes). Runtime-class record 0xEEB9D4 (registered at 0xD70120,
// deleter 0x749CE0), base CIFMainFrame.
//
// Primary vtable 0xDB4B74 (CIFMainFrame's slots); overrides:
//   0 0x749E30 GetClassMetadataAddress   1 0x749E50 GetClassMetadataValue
//   2 0x749E60 ~CIFGhachaSelectWnd       3 0x749D20 GetSharedDispatchMetadata
//   10 0x74A7C0 OnCreate                 43 0x749D60 CloseWindow
// Message map 0xDB4B20 (entries 0xEBCF40, filled at 0xD70150): OnCategoryChanged 0x74A780,
// OnSubcategoryChanged 0x74A180, OnGradeChanged 0x749D30, OnConfirmSelection 0x74A2B0.
class CIFGhachaSelectWnd : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_CATEGORY    = 41,
        CONTROL_SUBCATEGORY = 42,
        CONTROL_GRADE       = 43,
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x749E30): the CIFGhachaSelectWnd runtime-class record (0xEEB9D4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x749E50): the record's +0x0C dword (0xEEB9E0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x749DA0 (scalar deleting 0x749E60 frees through MemCacheFree).
    virtual ~CIFGhachaSelectWnd();
    // slot 3 (0x749D20): the message map 0xDB4B20.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x74A7C0): CIFMainFrame's, the layout, the three lists, the categories. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x749D60): CIFWnd's; the gacha window drops the picker and closes as well. 1.
    virtual char CloseWindow();

public:
    // 0x749E80
    CIFGhachaSelectWnd();

    // 0x749F00: factory create entry of the runtime-class record: MemCacheAlloc(0x7E8) + ctor; NULL
    // when the allocation fails.
    static CIFGhachaSelectWnd* CreateObject();
    // 0x749CE0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGhachaSelectWnd* pObject);

    // 0x749F70: the grade list rebuilt: with bHasGrades the classes 1..n of the chosen item ("select"
    // first), else only "end".
    void PopulateGrades(bool bHasGrades);
    // 0x74A420: the category list filled from the gacha tree (the ids kept in m_vecCategoryIds); all
    // three lists select entry 0.
    void PopulateCategories();
    // 0x74A530: the item list of the chosen category (the ids kept in m_vecItemIds).
    void PopulateSubcategories();

    // --- message-map handlers ---
    // 0x749D30: no grade chosen: entry 0 selected again.
    void OnGradeChanged(int nParam1, int nParam2);
    // 0x74A180: the item changed: the grades of the new item.
    void OnSubcategoryChanged(int nParam1, int nParam2);
    // 0x74A2B0: the chosen TypeID (the item's, or the category's when it has no items) and grade go
    // to the gacha window, which rebuilds and shows itself; the picker is removed.
    void OnConfirmSelection();
    // 0x74A780: the category changed: its items, no grades.
    void OnCategoryChanged(int nParam1, int nParam2);

public:
    CIFComboBox*           m_pCategory;          // +0x7BC control 41
    CIFComboBox*           m_pSubcategory;       // +0x7C0 control 42
    CIFComboBox*           m_pGrade;             // +0x7C4 control 43
    LVector<DWORD>::Type   m_vecCategoryIds;     // +0x7C8 the category of category-list entry n + 1
    LVector<DWORD>::Type   m_vecItemIds;         // +0x7D8 the item of item-list entry n + 1

private:
    CIFGhachaSelectWnd(const CIFGhachaSelectWnd&);            // not defined
    CIFGhachaSelectWnd& operator=(const CIFGhachaSelectWnd&); // not defined
};

C_ASSERT(sizeof(CIFGhachaSelectWnd) == 0x7E8);
C_ASSERT(offsetof(CIFGhachaSelectWnd, m_pCategory)      == 0x7BC);
C_ASSERT(offsetof(CIFGhachaSelectWnd, m_pSubcategory)   == 0x7C0);
C_ASSERT(offsetof(CIFGhachaSelectWnd, m_pGrade)         == 0x7C4);
C_ASSERT(offsetof(CIFGhachaSelectWnd, m_vecCategoryIds) == 0x7C8);
C_ASSERT(offsetof(CIFGhachaSelectWnd, m_vecItemIds)     == 0x7D8);

// 0x00EEB9D4: the CIFGhachaSelectWnd runtime-class record (defined in CIFGhachaSelectWnd.cpp).
extern SGWndRuntimeClass g_CIFGhachaSelectWndRuntimeClass;
