#include "CIFTradeInfoWndQuotationSlot.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include <stdio.h>                              // swprintf_s
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7BA8 (registered at 0xD66070): "CIFTradeInfoWndQuotationSlot", sizeof 0x36C, base CIFSlot.
SGWndRuntimeClass g_CIFTradeInfoWndQuotationSlotRuntimeClass("CIFTradeInfoWndQuotationSlot",
                                                             CIFTradeInfoWndQuotationSlot::CreateObject,
                                                             CIFTradeInfoWndQuotationSlot::DestroyObject,
                                                             &g_CIFSlotRuntimeClass,
                                                             sizeof(CIFTradeInfoWndQuotationSlot), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\iftradeinfoquotationslot.txt";
}

// 0x567180
CIFTradeInfoWndQuotationSlot::CIFTradeInfoWndQuotationSlot()   // : CIFSlot() (0x64D490)
{
}

// 0x5671B0 (scalar deleting 0x567750, CTextBoard thunk 0x5675A0)
CIFTradeInfoWndQuotationSlot::~CIFTradeInfoWndQuotationSlot()
{
    // ~CIFSlot (0x64D4C0) - implicit.
}

// 0x567650
CIFTradeInfoWndQuotationSlot* CIFTradeInfoWndQuotationSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTradeInfoWndQuotationSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTradeInfoWndQuotationSlot();
}

// 0x566F70
void CIFTradeInfoWndQuotationSlot::DestroyObject(CIFTradeInfoWndQuotationSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTradeInfoWndQuotationSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5671A0)
void* CIFTradeInfoWndQuotationSlot::GetClassMetadataAddress()
{
    return &g_CIFTradeInfoWndQuotationSlotRuntimeClass;
}

// slot 1 (0x567640): the dword at record+0x0C (0xEE7BB4).
INT_PTR CIFTradeInfoWndQuotationSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTradeInfoWndQuotationSlotRuntimeClass.pParent;
}

// slot 10 (0x568BE0)
char CIFTradeInfoWndQuotationSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// 0x568080
void CIFTradeInfoWndQuotationSlot::SetQuotation(LWString strItemNameKey, LWString strStoreTitle, WORD wPriceRate)
{
    m_resource.FindValueByKey(CONTROL_ITEM, true)->SetText(g_TextStringManager.GetText(strItemNameKey.c_str())->c_str());
    m_resource.FindValueByKey(CONTROL_STORE, true)->SetText(strStoreTitle.c_str());
    wchar_t szRate[128];
    swprintf_s(szRate, 128, L"%d%%", wPriceRate);
    m_resource.FindValueByKey(CONTROL_RATE, true)->SetText(szRate);
}
