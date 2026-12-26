#include "CIFWhisperBlockingSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB5D0 (registered at 0xD6F650): "CIFWhisperBlockingSlot", sizeof 0x390, base CIFWnd.
SGWndRuntimeClass g_CIFWhisperBlockingSlotRuntimeClass("CIFWhisperBlockingSlot", CIFWhisperBlockingSlot::CreateObject,
                                                       CIFWhisperBlockingSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                       sizeof(CIFWhisperBlockingSlot), 0);

namespace
{
    const char* const s_szLayout      = "resinfo\\ifwhisperblockingslot.txt";
    const char* const s_szRowSelected = "interface\\guild\\gil_bar02_select.ddj";
    const char* const s_szRowNormal   = "interface\\guild\\gil_bar02_deselect.ddj";
    const char* const s_szContactIcon = "interface\\guild\\gil_contact_off.ddj";
    const DWORD CMD_CLICK = 0;
}

// 0x721F10
CIFWhisperBlockingSlot::CIFWhisperBlockingSlot()   // : CIFWnd() (0x654520); the controls are set by OnCreate
{
}

// 0x721F80 (scalar deleting 0x722050): the name, then ~CIFWnd (0x653720).
CIFWhisperBlockingSlot::~CIFWhisperBlockingSlot()
{
}

// 0x721FE0
CIFWhisperBlockingSlot* CIFWhisperBlockingSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFWhisperBlockingSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFWhisperBlockingSlot();
}

// 0x721EA0
void CIFWhisperBlockingSlot::DestroyObject(CIFWhisperBlockingSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFWhisperBlockingSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x721F50)
void* CIFWhisperBlockingSlot::GetClassMetadataAddress()
{
    return &g_CIFWhisperBlockingSlotRuntimeClass;
}

// slot 1 (0x721F70): the dword at record+0x0C (0xEEB5DC).
INT_PTR CIFWhisperBlockingSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFWhisperBlockingSlotRuntimeClass.pParent;
}

// slot 10 (0x722070)
char CIFWhisperBlockingSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pIcon = m_resource.FindValueByKey(CONTROL_ICON, true);
    m_pName = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_resource.FindValueByKey(CONTROL_MARK, true)->SetVisible(0);
    m_pIcon->SetVisible(0);
    return 1;
}

// slot 17 (0x721EC0)
char CIFWhisperBlockingSlot::DispatchInputTree(MSG* pMsg)
{
    // The original tests the name's buffer pointer, which is never NULL.
    if ( pMsg->message == WM_LBUTTONUP )
        BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}

// 0x722110
void CIFWhisperBlockingSlot::SetSelected(bool bSelected)
{
    SetPrimaryTextureName(LString(bSelected ? s_szRowSelected : s_szRowNormal), 0, 0);
}

// 0x722160
void CIFWhisperBlockingSlot::SetBlockedName(LWString strName)
{
    if ( strName.empty() )
        return;
    m_pIcon->SetPrimaryTextureName(LString(s_szContactIcon), 0, 0);
    m_pIcon->SetVisible(1);
    m_pName->SetText(strName.c_str());
    m_strName = strName;
}

// 0x722250
void CIFWhisperBlockingSlot::ClearBlockedName()
{
    if ( m_strName.empty() )
        return;
    m_pIcon->SetPrimaryTextureName(LString(""), 0, 0);
    m_pIcon->SetVisible(0);
    m_pName->SetText(L"");
    m_strName.clear();
}
