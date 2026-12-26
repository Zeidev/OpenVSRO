#include "CIFQuestSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAEF8 (registered at 0xD6D7A0): "CIFQuestSlot", sizeof 0x36C, base CIFWnd.
SGWndRuntimeClass g_CIFQuestSlotRuntimeClass("CIFQuestSlot", CIFQuestSlot::CreateObject, CIFQuestSlot::DestroyObject,
                                             &g_CIFWndRuntimeClass, sizeof(CIFQuestSlot), 0);

// 0x6E52D0
CIFQuestSlot::CIFQuestSlot()   // : CIFWnd() (0x654520)
{
}

// 0x6E5300: ~CIFWnd (0x653720).
CIFQuestSlot::~CIFQuestSlot()
{
}

// 0x6E53D0
CIFQuestSlot* CIFQuestSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuestSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuestSlot();
}

// 0x6E5120
void CIFQuestSlot::DestroyObject(CIFQuestSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuestSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6E52F0)
void* CIFQuestSlot::GetClassMetadataAddress()
{
    return &g_CIFQuestSlotRuntimeClass;
}

// slot 1 (0x6E53C0): the dword at record+0x0C (0xEEAF04).
INT_PTR CIFQuestSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuestSlotRuntimeClass.pParent;
}

// slot 10 (0x6E59C0)
char CIFQuestSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\ifquestslot.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}
