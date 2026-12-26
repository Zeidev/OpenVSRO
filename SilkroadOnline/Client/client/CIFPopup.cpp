#include "CIFPopup.h"
#include "CIFListCtrl.h"                        // the list child of OnListScrollMessage
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE9658: "CIFPopup", sizeof 0x7CC, base CIFStretchWnd.
SGWndRuntimeClass g_CIFPopupRuntimeClass("CIFPopup", CIFPopup::CreateObject, CIFPopup::DestroyObject,
                                         &g_CIFStretchWndRuntimeClass, sizeof(CIFPopup), 0);

// 0xD9DAD4: the CIFPopup message map {base CIFWnd's, entries 0xEE9678 (.bss)}: only the end entry (its
// null handler stored by the dynamic initializer 0xD6AE50). OnListScrollMessage (0x64C6E0) is an entry
// of the derived CIFPopupListCtrl's map.
BEGIN_MSGMAP(CIFPopup, CIFWnd)
END_MSGMAP()

// 0x64C400
CIFPopup::CIFPopup()   // : CIFStretchWnd() (0x819120)
    : m_bDispatching(FALSE)
{
}

// Inlined into the scalar deleting destructor 0x64C560 (CTextBoard thunk 0x64C4D0)
CIFPopup::~CIFPopup()
{
    // ~CIFStretchWnd (0x8192B0) - implicit.
}

// 0x64C4F0
CIFPopup* CIFPopup::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPopup));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPopup();
}

// 0x64C3D0
void CIFPopup::DestroyObject(CIFPopup* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPopup();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x64C430)
void* CIFPopup::GetClassMetadataAddress()
{
    return &g_CIFPopupRuntimeClass;
}

// slot 1 (0x64C4E0): the dword at record+0x0C (0xEE9664).
INT_PTR CIFPopup::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPopupRuntimeClass.pParent;
}

// slot 3 (0x64C3F0)
void* CIFPopup::GetSharedDispatchMetadata()
{
    return &g_CIFPopupMessageMap;
}

// slot 10 (0x64C450)
char CIFPopup::OnCreate(int /*nParam*/)
{
    SetCapture();
    return 1;
}

// slot 12 (0x64C490)
void CIFPopup::UpdateChildrenAndOrder()
{
    if ( !IsCapture() && !HasCaptureInChildren() )
        SetCapture();
}

// slot 17 (0x64C460)
char CIFPopup::DispatchInputTree(MSG* pMsg)
{
    if ( !m_bDispatching )
    {
        m_bDispatching = TRUE;
        CGWndBase::DispatchInputTree(pMsg);
        m_bDispatching = FALSE;
    }
    return 1;
}

// 0x64C6E0
int CIFPopup::OnListScrollMessage(const MSG* pMsg, int /*nParam*/)
{
    CIFListCtrl* pList = static_cast<CIFListCtrl*>(GetChildById(CONTROL_LIST));   // inlined 0x64C6C0
    pList->OnScrollPos((int)pMsg->lParam);
    return 0;
}
