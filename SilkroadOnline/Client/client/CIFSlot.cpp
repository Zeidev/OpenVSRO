#include "CIFSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9700 (registered at 0xD6AFB0): "CIFSlot", sizeof 0x36C, base CIFWnd.
SGWndRuntimeClass g_CIFSlotRuntimeClass("CIFSlot", CIFSlot::CreateObject, CIFSlot::DestroyObject,
                                        &g_CIFWndRuntimeClass, sizeof(CIFSlot), 0);

// 0x64D490
CIFSlot::CIFSlot()   // : CIFWnd() (0x654520)
{
}

// 0x64D4C0 (scalar deleting 0x64D5B0, CTextBoard thunk 0x64D520)
CIFSlot::~CIFSlot()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x64D540
CIFSlot* CIFSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSlot();
}

// 0x64D470
void CIFSlot::DestroyObject(CIFSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x64D4B0)
void* CIFSlot::GetClassMetadataAddress()
{
    return &g_CIFSlotRuntimeClass;
}

// slot 1 (0x64D530): the dword at record+0x0C (0xEE970C).
INT_PTR CIFSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSlotRuntimeClass.pParent;
}

// slot 29 (0x64D4E0)
int CIFSlot::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}

// slot 31 (0x64D500)
int CIFSlot::StubReturnZero31(int /*nFlags*/, int /*x*/, int /*y*/)
{
    BubbleMessage(GetControlId(), CMD_DOUBLE_CLICK, NULL, NULL);
    return 1;
}
