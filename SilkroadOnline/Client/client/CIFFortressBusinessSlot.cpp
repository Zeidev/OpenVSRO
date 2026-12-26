#include "CIFFortressBusinessSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBB40 (registered at 0xD706D0): "CIFFortressBusinessSlot", sizeof 0x36C, base CIFSlot.
SGWndRuntimeClass g_CIFFortressBusinessSlotRuntimeClass("CIFFortressBusinessSlot",
                                                        CIFFortressBusinessSlot::CreateObject,
                                                        CIFFortressBusinessSlot::DestroyObject,
                                                        &g_CIFSlotRuntimeClass,
                                                        sizeof(CIFFortressBusinessSlot), 0);

// 0xDB62D8: the CIFFortressBusinessSlot message map (filled by a dynamic initializer, walked by
// CObjChild::DispatchMessageToHandlers 0xB92790; its entries were not read for this port).
BEGIN_MSGMAP(CIFFortressBusinessSlot, CIFWnd)
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\iffortressbusinessslot.txt";
}

// 0x7555E0
CIFFortressBusinessSlot::CIFFortressBusinessSlot()   // : CIFSlot() (0x64D490)
{
}

// 0x755610 (scalar deleting 0x7556C0, CTextBoard thunk 0x755630)
CIFFortressBusinessSlot::~CIFFortressBusinessSlot()
{
    // ~CIFSlot (0x64D4C0) - implicit.
}

// 0x755650
CIFFortressBusinessSlot* CIFFortressBusinessSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressBusinessSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressBusinessSlot();
}

// 0x7555B0
void CIFFortressBusinessSlot::DestroyObject(CIFFortressBusinessSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressBusinessSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x755600)
void* CIFFortressBusinessSlot::GetClassMetadataAddress()
{
    return &g_CIFFortressBusinessSlotRuntimeClass;
}

// slot 1 (0x755640): the dword at record+0x0C (0xEEBB4C).
INT_PTR CIFFortressBusinessSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFortressBusinessSlotRuntimeClass.pParent;
}

// slot 3 (0x7555D0)
void* CIFFortressBusinessSlot::GetSharedDispatchMetadata()
{
    return &g_CIFFortressBusinessSlotMessageMap;
}

// slot 10 (0x7557F0)
char CIFFortressBusinessSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}
