#pragma once

#include <windows.h>
#include "BSLib/PoolStl.h"    // LWString
#include "CIFSlot.h"

struct SGWndRuntimeClass;

// CIFTradeInfoWndQuotationSlot (RTTI .?AVCIFTradeInfoWndQuotationSlot@@): one quotation row of the
// trade-info window; its children come from the layout resinfo\iftradeinfoquotationslot.txt (section
// "Create"). No own members: sizeof 0x36C (the factory CreateObject 0x567650 allocates 876 bytes).
// Runtime-class record 0xEE7BA8 (registered at 0xD66070, deleter 0x566F70), base CIFSlot.
//
// Primary vtable 0xD8A884 (CIFSlot's 49 slots); overrides:
//   0 0x5671A0 GetClassMetadataAddress   1 0x567640 GetClassMetadataValue
//   2 0x567750 ~CIFTradeInfoWndQuotationSlot   10 0x568BE0 OnCreate
// Secondary (CTextBoard, 0xD8A83C): only slot 0 0x5675A0 (dtor thunk).
class CIFTradeInfoWndQuotationSlot : public CIFSlot
{
public:
    // --- CIFSlot slot overrides ---
    // slot 0 (0x5671A0): the CIFTradeInfoWndQuotationSlot runtime-class record (0xEE7BA8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x567640): the record's +0x0C dword (0xEE7BB4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5671B0 (scalar deleting 0x567750 frees through MemCacheFree).
    virtual ~CIFTradeInfoWndQuotationSlot();
    // slot 10 (0x568BE0): the layout's children. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x567180
    CIFTradeInfoWndQuotationSlot();

    // 0x567650: factory create entry of the runtime-class record: MemCacheAlloc(0x36C) + ctor; NULL
    // when the allocation fails.
    static CIFTradeInfoWndQuotationSlot* CreateObject();
    // 0x566F70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFTradeInfoWndQuotationSlot* pObject);

    // 0x568080: the item name (text key strItemNameKey, control 11), the store title (control 12) and
    // the price rate "%d%%" (control 13).
    void SetQuotation(LWString strItemNameKey, LWString strStoreTitle, WORD wPriceRate);

    enum { CONTROL_ITEM = 11, CONTROL_STORE = 12, CONTROL_RATE = 13 };

private:
    CIFTradeInfoWndQuotationSlot(const CIFTradeInfoWndQuotationSlot&);            // not defined
    CIFTradeInfoWndQuotationSlot& operator=(const CIFTradeInfoWndQuotationSlot&); // not defined
};

C_ASSERT(sizeof(CIFTradeInfoWndQuotationSlot) == 0x36C);

// 0x00EE7BA8: the CIFTradeInfoWndQuotationSlot runtime-class record (defined in
// CIFTradeInfoWndQuotationSlot.cpp).
extern SGWndRuntimeClass g_CIFTradeInfoWndQuotationSlotRuntimeClass;
