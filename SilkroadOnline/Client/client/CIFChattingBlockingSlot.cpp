#include "CIFChattingBlockingSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB590 (registered at 0xD6F530): "CIFChattingBlockingSlot", sizeof 0x390, base CIFWnd.
SGWndRuntimeClass g_CIFChattingBlockingSlotRuntimeClass("CIFChattingBlockingSlot", CIFChattingBlockingSlot::CreateObject,
                                                       CIFChattingBlockingSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                       sizeof(CIFChattingBlockingSlot), 0);

namespace
{
    const char* const s_szLayout      = "resinfo\\ifchattingblockingslot.txt";
    const char* const s_szRowSelected = "interface\\guild\\gil_bar02_select.ddj";
    const char* const s_szRowNormal   = "interface\\guild\\gil_bar02_deselect.ddj";
    const char* const s_szContactIcon = "interface\\guild\\gil_contact_off.ddj";
    const DWORD CMD_CLICK = 0;
}

// 0x71F7D0
CIFChattingBlockingSlot::CIFChattingBlockingSlot()   // : CIFWnd() (0x654520)
{
    m_pName = NULL;
    m_pIcon = NULL;
}

// 0x71F850 (scalar deleting 0x71F920): the name, then ~CIFWnd (0x653720).
CIFChattingBlockingSlot::~CIFChattingBlockingSlot()
{
}

// 0x71F8B0
CIFChattingBlockingSlot* CIFChattingBlockingSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChattingBlockingSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChattingBlockingSlot();
}

// 0x71F760
void CIFChattingBlockingSlot::DestroyObject(CIFChattingBlockingSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChattingBlockingSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x71F820)
void* CIFChattingBlockingSlot::GetClassMetadataAddress()
{
    return &g_CIFChattingBlockingSlotRuntimeClass;
}

// slot 1 (0x71F840): the dword at record+0x0C (0xEEB59C).
INT_PTR CIFChattingBlockingSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFChattingBlockingSlotRuntimeClass.pParent;
}

// slot 10 (0x71F940)
char CIFChattingBlockingSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pIcon = m_resource.FindValueByKey(CONTROL_ICON, true);
    m_pName = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_resource.FindValueByKey(CONTROL_MARK, true)->SetVisible(0);
    m_pIcon->SetVisible(0);
    return 1;
}

// slot 17 (0x71F780)
char CIFChattingBlockingSlot::DispatchInputTree(MSG* pMsg)
{
    // The original tests the name's buffer pointer, which is never NULL.
    if ( pMsg->message == WM_LBUTTONUP )
        BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}

// 0x71FB60
void CIFChattingBlockingSlot::SetSelected(bool bSelected)
{
    SetPrimaryTextureName(LString(bSelected ? s_szRowSelected : s_szRowNormal), 0, 0);
}

// 0x71F9E0
void CIFChattingBlockingSlot::SetBlockedName(LWString strName)
{
    if ( strName.empty() )
        return;
    m_pIcon->SetPrimaryTextureName(LString(s_szContactIcon), 0, 0);
    m_pIcon->SetVisible(1);
    m_pName->SetText(strName.c_str());
    m_strName = strName;
}

// 0x71FAD0
void CIFChattingBlockingSlot::ClearBlockedName()
{
    if ( m_strName.empty() )
        return;
    m_pIcon->SetPrimaryTextureName(LString(""), 0, 0);
    m_pIcon->SetVisible(0);
    m_pName->SetText(L"");
    m_strName.clear();
}
