#pragma once

#include <windows.h>
#include "CIFItemMallShop.h"

struct SGWndRuntimeClass;

// CIFItemMallMain (RTTI .?AVCIFItemMallMain@@): the start page of the old item mall (layout section
// "ShopMain", shop kind 9): the intro text in the description and the explanation (control 53); no
// goods, tabs or pages. No own members: sizeof 0x428 (the factory CreateObject 0x7CB140 allocates 1064
// bytes). Runtime-class record 0xEEC408 (registered at 0xD724B0, deleter 0x7CB080), base
// CIFItemMallShop.
//
// Primary vtable 0xDCA3C4 (CIFItemMallShop's 55 slots); overrides:
//   0 0x7CB0D0 GetClassMetadataAddress   1 0x7CB130 GetClassMetadataValue   2 0x7CB1B0 ~CIFItemMallMain
//  10 0x7CB1D0 OnCreate                 17 0x7CB110 DispatchInputTree      49 0x7CB0E0 HasShopItems
// Secondary (CTextBoard): only the destructor thunk (0x7CB120). The message map is CIFItemMallShop's.
class CIFItemMallMain : public CIFItemMallShop
{
public:
    enum
    {
        SHOP_TYPE           = 9,
        CONTROL_EXPLAIN     = 53,
    };

    // --- CIFItemMallShop slot overrides ---
    // slot 0 (0x7CB0D0): the CIFItemMallMain runtime-class record (0xEEC408).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7CB130): the record's +0x0C dword (0xEEC414, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7CB0F0 (scalar deleting 0x7CB1B0 frees through MemCacheFree).
    virtual ~CIFItemMallMain();
    // slot 10 (0x7CB1D0): CIFItemMallShop's create, the shop kind, the "ShopMain" layout, the
    // description (light-yellow text) with the intro, the explanation. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x7CB110): every input message is taken (AL=1); it is not routed to the CIFWnd button
    // hooks.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 49 (0x7CB0E0): the start page always counts as having goods.
    virtual BYTE HasShopItems();

public:
    // 0x7CB0A0
    CIFItemMallMain();

    // 0x7CB140: factory create entry of the runtime-class record: MemCacheAlloc(0x428) + ctor; NULL
    // when the allocation fails.
    static CIFItemMallMain* CreateObject();
    // 0x7CB080: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFItemMallMain* pObject);

private:
    CIFItemMallMain(const CIFItemMallMain&);            // not defined
    CIFItemMallMain& operator=(const CIFItemMallMain&); // not defined
};

C_ASSERT(sizeof(CIFItemMallMain) == 0x428);

// 0xEEC408: the CIFItemMallMain runtime-class record (defined in CIFItemMallMain.cpp).
extern SGWndRuntimeClass g_CIFItemMallMainRuntimeClass;
