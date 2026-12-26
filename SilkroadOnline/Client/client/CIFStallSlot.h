#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFSlotWithHelp;
class CIFStatic;
class CIFButton;
class CSOItem;

// CIFStallSlot (RTTI .?AVCIFStallSlot@@): one row of a stall window (CIFStall): the item slot (control
// 1, slot kind 33), the item name (2), the quantity "<n> <unit>" (3), the price "<gold> <gold unit>" in
// the gold amount colour (4) and the price change button (5) from resinfo\ifstallslot.txt, on the
// stl_slot_02 (filled) / stl_slot_05 (empty) background. Keeps the inventory slot the item came from,
// its price and quantity. sizeof 0x3A0 (the factory CreateObject 0x6CB790 allocates 928 bytes).
// Runtime-class record 0xEEAD50 (registered at 0xD6CEA0, deleter 0x6CB520), base CIFWnd.
//
// Primary vtable 0xDA880C (CIFWnd's 49 slots); overrides:
//   0 0x6CB590 GetClassMetadataAddress   1 0x6CB780 GetClassMetadataValue   2 0x6CB800 ~CIFStallSlot
//   3 0x6CB540 GetSharedDispatchMetadata 10 0x6CB9C0 OnCreate             28 0x6CB5C0 DefaultReject
// Secondary (CTextBoard, 0xDA87C4): only slot 0 (dtor thunk 0x6CB770).
// Message map 0xDA87B4 (dynamic initializer after 0xD6CEA0): OnPriceButtonClicked (0x6CB820).
class CIFStallSlot : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x6CB590): the CIFStallSlot runtime-class record (0xEEAD50).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6CB780): the record's +0x0C dword (0xEEAD5C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6CB5A0 (scalar deleting 0x6CB800 frees through MemCacheFree).
    virtual ~CIFStallSlot();
    // slot 3 (0x6CB540): the message map 0xDA87B4.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6CB9C0): the layout and its five controls (CIFWnd's own OnCreate is not called);
    // the item slot gets kind 33, the price button its tooltip. AL=1.
    virtual char OnCreate(int nParam);
    // slot 28 (0x6CB5C0): an item dropped here is passed to the parent with this row and one more
    // depth.
    virtual char DefaultReject(CGWnd* pSource, INT_PTR arg2, int nDepth);

public:
    // 0x6CB550
    CIFStallSlot();

    // 0x6CB790: factory create entry of the runtime-class record: MemCacheAlloc(0x3A0) + ctor; NULL
    // when the allocation fails.
    static CIFStallSlot* CreateObject();
    // 0x6CB520: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStallSlot* pObject);

    // 0x6CB5F0 / 0x6CB600 (inlined)
    void  SetHasItem(BYTE bHasItem)          { m_bHasItem = bHasItem; }
    BYTE  HasItem() const                    { return m_bHasItem; }
    // 0x6CB640 (inlined): the item slot (control 1).
    CIFSlotWithHelp* GetItemSlot() const     { return m_pItemSlot; }
    // 0x6CB650 / 0x6CB660 (inlined): the inventory slot of the item (0xFF: none).
    BYTE  GetInventorySlot() const           { return m_byInventorySlot; }
    BYTE  SetInventorySlot(BYTE bySlot)      { m_byInventorySlot = bySlot; return bySlot; }
    // 0x6CB670 / 0x6CB680 (inlined)
    __int64 GetPrice() const                 { return m_n64Price; }
    DWORD GetQuantity() const                { return m_dwQuantity; }
    // 0x6CB6B0 (shared empty function, `ret 4`): called by the stall on every row; no effect.
    void  SetOwnerMode(BYTE /*bOwner*/)      { }

    // 0x6CB690 (stall 0x6B97C0): the item id shown, 0 without an item.
    DWORD GetItemRefId() const;
    // 0x6CB6C0 (stall OnCreate): the row number nIndex, also the item slot's source index.
    void  SetSlotIndex(int nIndex);
    // 0x6CB6E0: the price button: 0 shown and disabled (no tooltip), 1 shown and enabled (tooltip),
    // 2 hidden.
    void  SetButtonState(BYTE byState);
    // 0x6CB610 (stall 0x6B9BE0): take over the item of the inventory slot pSource (its slot number).
    void  TakeItemFromSlot(CIFSlotWithHelp* pSource);
    // 0x6CB850: nQuantity, shown "<n> <unit>".
    void  SetQuantity(DWORD dwQuantity);
    // 0x6CB8A0: n64Price, shown grouped "<gold> <gold unit>" in the gold amount colour.
    void  SetPrice(__int64 n64Price);
    // 0x6CBB20: the controls for the item shown (name red when it cannot be repaired) or empty.
    void  RefreshDisplay();
    // 0x6CBD40: no item, slot, price or quantity; the button hidden.
    void  Clear();
    // 0x6CBE70 (stall 0x6BC3A0): copy the item, slot, price and quantity of pOther.
    void  CopyFrom(CIFStallSlot* pOther);
    // 0x6CBEC0: show a copy of pItem; the background and the button follow whether it is an item.
    void  SetItem(const CSOItem* pItem);

    // --- message-map handler ---
    // 0x6CB820: the price button: the parent is told (with this control id, no sender).
    void  OnPriceButtonClicked();

    enum
    {
        CONTROL_ITEM     = 1,
        CONTROL_NAME     = 2,
        CONTROL_QUANTITY = 3,
        CONTROL_PRICE    = 4,
        CONTROL_BUTTON   = 5
    };
    enum { BUTTON_DISABLED = 0, BUTTON_ENABLED = 1, BUTTON_HIDDEN = 2 };

public:
    int                 m_nSlotIndex;          // +0x36C the row number (SetSlotIndex)
    BYTE                m_bHasItem;            // +0x370
    BYTE                abyReserved371[3];
    CIFSlotWithHelp*    m_pItemSlot;           // +0x374 control 1
    CIFStatic*          m_pName;               // +0x378 control 2
    CIFStatic*          m_pQuantityText;       // +0x37C control 3
    CIFStatic*          m_pPriceText;          // +0x380 control 4
    CIFButton*          m_pPriceButton;        // +0x384 control 5
    BYTE                m_byInventorySlot;     // +0x388
    BYTE                abyReserved389[7];
    __int64             m_n64Price;            // +0x390
    DWORD               m_dwQuantity;          // +0x398
    DWORD               m_dwReserved39C;       // +0x39C

private:
    CIFStallSlot(const CIFStallSlot&);            // not defined
    CIFStallSlot& operator=(const CIFStallSlot&); // not defined
};

C_ASSERT(sizeof(CIFStallSlot) == 0x3A0);
C_ASSERT(offsetof(CIFStallSlot, m_nSlotIndex)      == 0x36C);
C_ASSERT(offsetof(CIFStallSlot, m_bHasItem)        == 0x370);
C_ASSERT(offsetof(CIFStallSlot, m_pItemSlot)       == 0x374);
C_ASSERT(offsetof(CIFStallSlot, m_pName)           == 0x378);
C_ASSERT(offsetof(CIFStallSlot, m_pQuantityText)   == 0x37C);
C_ASSERT(offsetof(CIFStallSlot, m_pPriceText)      == 0x380);
C_ASSERT(offsetof(CIFStallSlot, m_pPriceButton)    == 0x384);
C_ASSERT(offsetof(CIFStallSlot, m_byInventorySlot) == 0x388);
C_ASSERT(offsetof(CIFStallSlot, m_n64Price)        == 0x390);
C_ASSERT(offsetof(CIFStallSlot, m_dwQuantity)      == 0x398);

// 0x00EEAD50: the CIFStallSlot runtime-class record (defined in CIFStallSlot.cpp).
extern SGWndRuntimeClass g_CIFStallSlotRuntimeClass;
