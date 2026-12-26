#include "CIFGuildMasterLeaveSlot.h"
#include "CIFCheckBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB328 (registration call 0xD6EB40): "CIFGuildMasterLeaveSlot", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFGuildMasterLeaveSlotRuntimeClass("CIFGuildMasterLeaveSlot", CIFGuildMasterLeaveSlot::CreateObject,
                                                        CIFGuildMasterLeaveSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                        sizeof(CIFGuildMasterLeaveSlot), 0);

// 0xDB01E0: the CIFGuildMasterLeaveSlot message map (OnSelectionClick 0x70AE20), walked by the
// dispatcher.
BEGIN_MSGMAP(CIFGuildMasterLeaveSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFGuildMasterLeaveSlot::OnSelectionClick)   // 0x70AE20
END_MSGMAP()

namespace
{
    const char* const s_szSlotLayout   = "resinfo\\ifguildmasterleaveslot.txt";
    const char* const s_szCheckPicture = "interface\\ifcommon\\com_checkbutton02_on.ddj";
}

// 0x70ACD0
CIFGuildMasterLeaveSlot::CIFGuildMasterLeaveSlot()   // : CIFWnd() (0x654520)
{
    m_pCheck     = NULL;
    m_pName      = NULL;
    m_dwMemberId = 0;
}

// 0x70AD10 (scalar deleting 0x70AE00, CTextBoard thunk 0x70AD70)
CIFGuildMasterLeaveSlot::~CIFGuildMasterLeaveSlot()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x70AD90
CIFGuildMasterLeaveSlot* CIFGuildMasterLeaveSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildMasterLeaveSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildMasterLeaveSlot();
}

// 0x70ACA0
void CIFGuildMasterLeaveSlot::DestroyObject(CIFGuildMasterLeaveSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildMasterLeaveSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x70AD00)
void* CIFGuildMasterLeaveSlot::GetClassMetadataAddress()
{
    return &g_CIFGuildMasterLeaveSlotRuntimeClass;
}

// slot 1 (0x70AD80): the dword at record+0x0C (0xEEB334).
INT_PTR CIFGuildMasterLeaveSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildMasterLeaveSlotRuntimeClass.pParent;
}

// slot 3 (0x70ACC0)
void* CIFGuildMasterLeaveSlot::GetSharedDispatchMetadata()
{
    return &g_CIFGuildMasterLeaveSlotMessageMap;
}

// slot 10 (0x70AEE0)
char CIFGuildMasterLeaveSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szSlotLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pName  = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pCheck = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_CHECK, true));
    m_pCheck->SetCheckImage(LString(s_szCheckPicture));
    m_dwMemberId = 0;
    return 1;
}

// 0x70AD30
BYTE CIFGuildMasterLeaveSlot::IsSelected() const
{
    return m_pCheck->IsChecked();
}

// 0x70AD40
void CIFGuildMasterLeaveSlot::SetSelected(BYTE bSelected)
{
    m_pCheck->SetChecked(bSelected);
}

// 0x70AD60
const wchar_t* CIFGuildMasterLeaveSlot::GetMemberName()
{
    return m_pName->GetText();
}

// 0x70AE50
void CIFGuildMasterLeaveSlot::SetMemberData(DWORD dwMemberId, LWString strName)
{
    m_dwMemberId = dwMemberId;
    m_pCheck->SetChecked(0);
    m_pName->SetText(strName.c_str());
}

// 0x70AE20
void CIFGuildMasterLeaveSlot::OnSelectionClick()
{
    CGWnd::s_pMessageSender = NULL;
    BubbleMessage(GetControlId(), 0, NULL, NULL);
}
