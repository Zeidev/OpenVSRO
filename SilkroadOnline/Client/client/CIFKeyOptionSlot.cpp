#include "CIFKeyOptionSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAFF8 (registered at 0xD6DC60): "CIFKeyOptionSlot", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFKeyOptionSlotRuntimeClass("CIFKeyOptionSlot", CIFKeyOptionSlot::CreateObject,
                                                 CIFKeyOptionSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                 sizeof(CIFKeyOptionSlot), 0);

namespace
{
    const char* const s_szLayout    = "resinfo\\ifkeyoptionslot.txt";
    const char* const s_szKeySelect = "interface\\option\\opt_key_select.ddj";
    const char* const s_szNoPicture = "";
}

// 0x6ED690
CIFKeyOptionSlot::CIFKeyOptionSlot()   // : CIFWnd() (0x654520)
    : m_bSelected(0)
{
}

// 0x6ED6D0 (scalar deleting 0x6ED9A0): ~CIFWnd (0x653720).
CIFKeyOptionSlot::~CIFKeyOptionSlot()
{
}

// 0x6ED8B0
CIFKeyOptionSlot* CIFKeyOptionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFKeyOptionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFKeyOptionSlot();
}

// 0x6ED650
void CIFKeyOptionSlot::DestroyObject(CIFKeyOptionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFKeyOptionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6ED6C0)
void* CIFKeyOptionSlot::GetClassMetadataAddress()
{
    return &g_CIFKeyOptionSlotRuntimeClass;
}

// slot 1 (0x6ED8A0): the dword at record+0x0C (0xEEB004).
INT_PTR CIFKeyOptionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFKeyOptionSlotRuntimeClass.pParent;
}

// slot 10 (0x6EDFF0)
char CIFKeyOptionSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pKey = m_resource.FindValueByKey(CONTROL_KEY, true);
    m_pAction = m_resource.FindValueByKey(CONTROL_ACTION, true);
    return 1;
}

// slot 17 (0x6ED6F0)
char CIFKeyOptionSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
        BubbleMessage(GetControlId(), 0, NULL, NULL);
    return 1;
}

// 0x6EE060
void CIFKeyOptionSlot::SetSelected(BYTE bSelected)
{
    m_bSelected = bSelected;
    m_pKey->SetPrimaryTextureName(LString(bSelected ? s_szKeySelect : s_szNoPicture), 0, 0);
}
