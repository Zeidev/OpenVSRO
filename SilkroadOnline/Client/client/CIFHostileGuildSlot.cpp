#include "CIFHostileGuildSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB3E8 (registered at 0xD6EF20): "CIFHostileGuildSlot", sizeof 0x518, base CIFBarWnd.
SGWndRuntimeClass g_CIFHostileGuildSlotRuntimeClass("CIFHostileGuildSlot",
                                                    CIFHostileGuildSlot::CreateObject,
                                                    CIFHostileGuildSlot::DestroyObject,
                                                    &g_CIFBarWndRuntimeClass,
                                                    sizeof(CIFHostileGuildSlot), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifallianceguildslot.txt";
    const int         CMD_CLICK  = 0;
}

// 0x70CCF0
CIFHostileGuildSlot::CIFHostileGuildSlot()   // : CIFBarWnd() (0x8146E0)
{
    m_dwGuildId = 0;
}

// 0x70CD30 (scalar deleting 0x70CE20, CTextBoard thunk 0x70CD90)
CIFHostileGuildSlot::~CIFHostileGuildSlot()
{
    // ~CIFBarWnd (0x814B60) - implicit.
}

// 0x70CDB0
CIFHostileGuildSlot* CIFHostileGuildSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFHostileGuildSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFHostileGuildSlot();
}

// 0x70CCD0
void CIFHostileGuildSlot::DestroyObject(CIFHostileGuildSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFHostileGuildSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x70CD20)
void* CIFHostileGuildSlot::GetClassMetadataAddress()
{
    return &g_CIFHostileGuildSlotRuntimeClass;
}

// slot 1 (0x70CDA0): the dword at record+0x0C (0xEEB3F4).
INT_PTR CIFHostileGuildSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFHostileGuildSlotRuntimeClass.pParent;
}

// slot 10 (0x70CF20)
char CIFHostileGuildSlot::OnCreate(int nParam)
{
    CIFBarWnd::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pMark = m_resource.FindValueByKey(CONTROL_MARK, true);
    m_pName = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pInfo = m_resource.FindValueByKey(CONTROL_INFO, true);
    m_pMark->SetVisible(0);
    return 1;
}

// slot 17 (0x70CD50)
char CIFHostileGuildSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONUP && m_dwGuildId )
        BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}
