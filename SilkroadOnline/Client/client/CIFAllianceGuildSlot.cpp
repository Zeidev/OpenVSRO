#include "CIFAllianceGuildSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB3C8 (registered at 0xD6EEF0): "CIFAllianceGuildSlot", sizeof 0x518, base CIFBarWnd.
SGWndRuntimeClass g_CIFAllianceGuildSlotRuntimeClass("CIFAllianceGuildSlot",
                                                     CIFAllianceGuildSlot::CreateObject,
                                                     CIFAllianceGuildSlot::DestroyObject,
                                                     &g_CIFBarWndRuntimeClass,
                                                     sizeof(CIFAllianceGuildSlot), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifallianceguildslot.txt";
    const int         CMD_CLICK  = 0;
}

// 0x70C8F0
CIFAllianceGuildSlot::CIFAllianceGuildSlot()   // : CIFBarWnd() (0x8146E0)
{
    m_dwGuildId = 0;
}

// 0x70C930 (scalar deleting 0x70CA20, CTextBoard thunk 0x70C990)
CIFAllianceGuildSlot::~CIFAllianceGuildSlot()
{
    // ~CIFBarWnd (0x814B60) - implicit.
}

// 0x70C9B0
CIFAllianceGuildSlot* CIFAllianceGuildSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFAllianceGuildSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFAllianceGuildSlot();
}

// 0x70C8D0
void CIFAllianceGuildSlot::DestroyObject(CIFAllianceGuildSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFAllianceGuildSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x70C920)
void* CIFAllianceGuildSlot::GetClassMetadataAddress()
{
    return &g_CIFAllianceGuildSlotRuntimeClass;
}

// slot 1 (0x70C9A0): the dword at record+0x0C (0xEEB3D4).
INT_PTR CIFAllianceGuildSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFAllianceGuildSlotRuntimeClass.pParent;
}

// slot 10 (0x70CBE0)
char CIFAllianceGuildSlot::OnCreate(int nParam)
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

// slot 17 (0x70C950)
char CIFAllianceGuildSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONUP && m_dwGuildId )
        BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}
