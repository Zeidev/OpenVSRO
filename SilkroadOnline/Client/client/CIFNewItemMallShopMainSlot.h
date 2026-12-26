#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
struct SMallItemMenuListRecord;
class CIFStatic;
class CIFNewItemMallShopSubSlot;

// CIFNewItemMallShopMainSlot (RTTI .?AVCIFNewItemMallShopMainSlot@@, IFNewItemMall.cpp): a main category
// tab of the new item mall's category list (layout resinfo\ifnewitemmallshopmainslot.txt): the name
// (control 600) and the icon (601) of an item mall menu row, the tab picture (selected or not, a
// "_disable" picture for a menu that cannot be used), and the sub-category buttons listed under it. A
// click (left button down and up on it) tells the parents (message 0x2806C). sizeof 0x38C (the factory
// CreateObject 0x7DFD10 allocates 908 bytes). Runtime-class record 0xEEC688 (registered at 0xD72F90,
// deleter 0x7DF760), base CIFWnd. No message map of its own.
//
// Primary vtable 0xDCCBF4 (CIFWnd's 49 slots); overrides:
//   0 0x7DFBA0 GetClassMetadataAddress   1 0x7DFBC0 GetClassMetadataValue   2 0x7DFC30 ~CIFNewItemMallShopMainSlot
//  10 0x7DFF00 OnCreate                 17 0x7DF8D0 DispatchInputTree
// Secondary (CTextBoard, 0xDCCBAC).
class CIFNewItemMallShopMainSlot : public CIFWnd
{
public:
    typedef LList<CIFNewItemMallShopSubSlot*>::Type SubSlotList;

    enum
    {
        CONTROL_NAME         = 600,
        CONTROL_ICON         = 601,
        MSG_MAINSLOT_CLICKED = 0x2806C,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7DFBA0): the CIFNewItemMallShopMainSlot runtime-class record (0xEEC688).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7DFBC0): the record's +0x0C dword (0xEEC694, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7DFB60 (scalar deleting 0x7DFC30 frees through MemCacheFree).
    virtual ~CIFNewItemMallShopMainSlot();
    // slot 10 (0x7DFF00): the layout, the name and the icon; not selected. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x7DF8D0): left button down takes the capture; up on the captured tab releases it and,
    // for a usable menu without a pending purchase, tells the parents. 0 for other messages.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x7DFC90
    CIFNewItemMallShopMainSlot();

    // 0x7DFD10: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemMallShopMainSlot* CreateObject();
    // 0x7DF760: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemMallShopMainSlot* pObject);

    // 0x7DF780 (inline)
    BYTE IsSelected() const { return m_bSelected; }
    // 0x7DFD80: the selected or the plain tab picture.
    void SetSelected(BYTE bSelected);
    // 0x7DF890: tell the parents this tab was clicked (0x2806C, a new message chain).
    void NotifyClicked();
    // 0x7DFFF0: show the menu row byMenuId: its name; with two picture names (a '.' in each) the tab
    // picture strTab and the icon strIcon, for a menu that cannot be used (bEnabled 0) their
    // "_disable" pictures and the name greyed out (font state 3).
    void SetMenu(BYTE byMenuId, BYTE bEnabled, LString strTab, LString strIcon);
    // 0x7E03D0: pSubSlot (not NULL) is listed under this tab.
    void AddSubSlot(CIFNewItemMallShopSubSlot* pSubSlot);

public:
    SubSlotList                 m_listSubSlots;     // +0x36C the sub-category buttons
    int                         m_nColumnPageId;    // +0x378 the shop panel's column page of this tab
    BYTE                        m_bSelected;        // +0x37C
    BYTE                        m_byPad37D;         // +0x37D
    BYTE                        m_bEnabled;         // +0x37E SetMenu's bEnabled
    BYTE                        m_byPad37F;         // +0x37F
    CIFStatic*                  m_pName;            // +0x380 control 600
    CIFWnd*                     m_pIcon;            // +0x384 control 601
    SMallItemMenuListRecord*    m_pMenu;            // +0x388 SetMenu's row

private:
    CIFNewItemMallShopMainSlot(const CIFNewItemMallShopMainSlot&);            // not defined
    CIFNewItemMallShopMainSlot& operator=(const CIFNewItemMallShopMainSlot&); // not defined
};

C_ASSERT(sizeof(CIFNewItemMallShopMainSlot) == 0x38C);
C_ASSERT(offsetof(CIFNewItemMallShopMainSlot, m_listSubSlots) == 0x36C);
C_ASSERT(offsetof(CIFNewItemMallShopMainSlot, m_bSelected)    == 0x37C);
C_ASSERT(offsetof(CIFNewItemMallShopMainSlot, m_bEnabled)     == 0x37E);
C_ASSERT(offsetof(CIFNewItemMallShopMainSlot, m_pName)        == 0x380);
C_ASSERT(offsetof(CIFNewItemMallShopMainSlot, m_pMenu)        == 0x388);

// 0x00EEC688: the CIFNewItemMallShopMainSlot runtime-class record (defined in CIFNewItemMallShopMainSlot.cpp).
extern SGWndRuntimeClass g_CIFNewItemMallShopMainSlotRuntimeClass;
