#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFSlot.h"

class CIFBarWnd;
struct SGWndRuntimeClass;

// CIFTradeInfoWndStoreSlot (RTTI .?AVCIFTradeInfoWndStoreSlot@@): one store row of the trade-info
// window. A CIFSlot covered by a CIFBarWnd (control 1, interface\ifcommon\com_bar01_*.ddj) showing the
// store's text; a selectable row switches to the com_bar01select_ pictures when selected. sizeof 0x378
// (the factory CreateObject 0x5675D0 allocates 888 bytes). Runtime-class record 0xEE7B88 (registered at
// 0xD66040, deleter 0x566F30), base CIFSlot.
//
// Primary vtable 0xD8A774 (CIFSlot's 49 slots); overrides:
//   0 0x567150 GetClassMetadataAddress   1 0x5675C0 GetClassMetadataValue   2 0x567730 ~CIFTradeInfoWndStoreSlot
//  10 0x568AF0 OnCreate
// Secondary (CTextBoard, 0xD8A72C): only slot 0 0x5675B0 (dtor thunk).
class CIFTradeInfoWndStoreSlot : public CIFSlot
{
public:
    // --- CIFSlot slot overrides ---
    // slot 0 (0x567150): the CIFTradeInfoWndStoreSlot runtime-class record (0xEE7B88).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5675C0): the record's +0x0C dword (0xEE7B94, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x567160 (scalar deleting 0x567730 frees through MemCacheFree).
    virtual ~CIFTradeInfoWndStoreSlot();
    // slot 10 (0x568AF0): the bar over the whole slot (control 1). AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x567120
    CIFTradeInfoWndStoreSlot();

    // 0x5675D0: factory create entry of the runtime-class record: MemCacheAlloc(0x378) + ctor; NULL
    // when the allocation fails.
    static CIFTradeInfoWndStoreSlot* CreateObject();
    // 0x566F30: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTradeInfoWndStoreSlot* pObject);

    // 0x567FE0: the row's text (horizontal alignment nAlign, centred vertically) and its value.
    void SetStore(LWString strText, int nAlign, DWORD dwData);
    // 0x568B70: the selected / normal pictures of a selectable row; 0 for a row that is not.
    char SetSelected(bool bSelected);

    enum { CONTROL_BAR = 1 };

public:
    CIFBarWnd* m_pBar;          // +0x36C control 1
    BYTE       m_bSelectable;   // +0x370 SetSelected switches the pictures (ctor 0)
    BYTE       m_ab371[3];      // +0x371
    DWORD      m_dwData;        // +0x374 the value of SetStore

private:
    CIFTradeInfoWndStoreSlot(const CIFTradeInfoWndStoreSlot&);            // not defined
    CIFTradeInfoWndStoreSlot& operator=(const CIFTradeInfoWndStoreSlot&); // not defined
};

C_ASSERT(sizeof(CIFTradeInfoWndStoreSlot) == 0x378);
C_ASSERT(offsetof(CIFTradeInfoWndStoreSlot, m_pBar)        == 0x36C);
C_ASSERT(offsetof(CIFTradeInfoWndStoreSlot, m_bSelectable) == 0x370);
C_ASSERT(offsetof(CIFTradeInfoWndStoreSlot, m_dwData)      == 0x374);

// 0x00EE7B88: the CIFTradeInfoWndStoreSlot runtime-class record (defined in CIFTradeInfoWndStoreSlot.cpp).
extern SGWndRuntimeClass g_CIFTradeInfoWndStoreSlotRuntimeClass;
