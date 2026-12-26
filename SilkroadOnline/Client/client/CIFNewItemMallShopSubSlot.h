#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
struct SRefShopTabData;
class CIFStatic;

// CIFNewItemMallShopSubSlot (RTTI .?AVCIFNewItemMallShopSubSlot@@, IFNewItemMall.cpp): a sub-category
// button of the new item mall's category list (layout resinfo\ifnewitemmallshopsubslot.txt): a label
// (control 700) with a shop tab's name, highlighted (yellow, bold) when picked; a click tells the
// parents (message 0x2806D). Listed under its CIFNewItemMallShopMainSlot. sizeof 0x378 (the factory
// CreateObject 0x7E61D0 allocates 888 bytes). Runtime-class record 0xEEC6C8 (registered at 0xD73050,
// deleter 0x7E60C0), base CIFWnd. No message map of its own.
//
// Primary vtable 0xDCD09C (CIFWnd's 49 slots); overrides:
//   0 0x7E6110 GetClassMetadataAddress   1 0x7E61C0 GetClassMetadataValue   2 0x7E6240 ~CIFNewItemMallShopSubSlot
//  10 0x7E62D0 OnCreate                 30 0x7E6260 StubReturnZero30 (the click)
// Secondary (CTextBoard, 0xDCD054).
class CIFNewItemMallShopSubSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_LABEL       = 700,
        MSG_SUBSLOT_CLICKED = 0x2806D,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7E6110): the CIFNewItemMallShopSubSlot runtime-class record (0xEEC6C8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7E61C0): the record's +0x0C dword (0xEEC6D4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7E6120 (scalar deleting 0x7E6240 frees through MemCacheFree).
    virtual ~CIFNewItemMallShopSubSlot();
    // slot 10 (0x7E62D0): the layout and the label. AL=1.
    virtual char OnCreate(int nParam);
    // slot 30 (0x7E6260): a click: without a pending purchase the button lights up and tells its
    // parents (0x2806D, its control id). 1 when handled.
    virtual int StubReturnZero30(int arg1, int arg2, int arg3);

public:
    // 0x7E60E0
    CIFNewItemMallShopSubSlot();

    // 0x7E61D0: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFNewItemMallShopSubSlot* CreateObject();
    // 0x7E60C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFNewItemMallShopSubSlot* pObject);

    // 0x7E6140: the label yellow and bold, or white with the label's own style without bold.
    void SetHighlighted(BYTE bHighlight);
    // 0x7E6330: the shop tab dwTabId: its name on the label (43 pixels in, 93 x 15), the button
    // picture with bButton, else none.
    void SetShopTab(DWORD dwTabId, BYTE bButton);
    // 0x7E6420: a special list (no shop tab): the text of strTextKey on the label, no picture.
    void SetSpecialText(LWString strTextKey);

public:
    int                 m_nColumnPageId;    // +0x36C the shop panel's column page of this button (ctor 0)
    CIFStatic*          m_pLabel;       // +0x370 control 700
    SRefShopTabData*    m_pShopTab;     // +0x374 SetShopTab

private:
    CIFNewItemMallShopSubSlot(const CIFNewItemMallShopSubSlot&);            // not defined
    CIFNewItemMallShopSubSlot& operator=(const CIFNewItemMallShopSubSlot&); // not defined
};

C_ASSERT(sizeof(CIFNewItemMallShopSubSlot) == 0x378);
C_ASSERT(offsetof(CIFNewItemMallShopSubSlot, m_pLabel)   == 0x370);
C_ASSERT(offsetof(CIFNewItemMallShopSubSlot, m_pShopTab) == 0x374);

// 0x00EEC6C8: the CIFNewItemMallShopSubSlot runtime-class record (defined in CIFNewItemMallShopSubSlot.cpp).
extern SGWndRuntimeClass g_CIFNewItemMallShopSubSlotRuntimeClass;
