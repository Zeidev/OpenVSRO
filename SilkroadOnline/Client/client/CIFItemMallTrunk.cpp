#include "CIFItemMallTrunk.h"
#include "CIFItemMallInventory.h"
#include "CIFItemMallStorageRoom.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC548 (registered at 0xD72920): "CIFItemMallTrunk", sizeof 0x374, base CIFWnd.
SGWndRuntimeClass g_CIFItemMallTrunkRuntimeClass("CIFItemMallTrunk", CIFItemMallTrunk::CreateObject, CIFItemMallTrunk::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFItemMallTrunk), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifitemmalltrunk.txt";
}

// 0x7D33F0
CIFItemMallTrunk::CIFItemMallTrunk()   // : CIFWnd() (0x654520)
{
    m_pInventory = NULL;
    m_pStorage   = NULL;
}

// 0x7D3430: ~CIFWnd (0x653720).
CIFItemMallTrunk::~CIFItemMallTrunk()
{
}

// 0x7D3490
CIFItemMallTrunk* CIFItemMallTrunk::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallTrunk));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallTrunk();
}

// 0x7D33D0
void CIFItemMallTrunk::DestroyObject(CIFItemMallTrunk* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallTrunk();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D3420)
void* CIFItemMallTrunk::GetClassMetadataAddress()
{
    return &g_CIFItemMallTrunkRuntimeClass;
}

// slot 1 (0x7D3480): the dword at record+0x0C.
INT_PTR CIFItemMallTrunk::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallTrunkRuntimeClass.pParent;
}

// slot 10 (0x7D3520)
char CIFItemMallTrunk::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("Inventory"), this);
    m_resource.CreateControlsFromLayout(LString("StorageRoom"), this);
    m_pInventory = static_cast<CIFItemMallInventory*>(m_resource.FindValueByKey(CONTROL_INVENTORY, true));
    m_pStorage   = static_cast<CIFItemMallStorageRoom*>(m_resource.FindValueByKey(CONTROL_STORAGE, true));
    m_pInventory->SetVisible(1);
    m_pStorage->SetVisible(0);
    return 1;
}
