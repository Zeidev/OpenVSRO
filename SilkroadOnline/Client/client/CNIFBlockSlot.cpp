#include "CNIFBlockSlot.h"
#include "CNIFBlockWnd.h"
#include "CNIFStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8170 (registered at 0xD66800): "CNIFBlockSlot", sizeof 0x508, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFBlockSlotRuntimeClass("CNIFBlockSlot", CNIFBlockSlot::CreateObject,
                                              CNIFBlockSlot::DestroyObject, &g_CNIFBarWndRuntimeClass,
                                              sizeof(CNIFBlockSlot), 0);

// 0xD8D6DC: the CNIFBlockSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB0BD8): one handler,
// OnBindControls (0x588320), stored by the dynamic initializer 0xD66810; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFBlockSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBlockSlot::OnBindControls)   // 0x588320
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_ICON = 46,
        CONTROL_NAME = 400,
    };

    const char* const kIconTexture = "interface\\guild\\gil_contact_off.ddj";
}

// 0x585CE0
CNIFBlockSlot::CNIFBlockSlot()   // : CNIFBarWnd() (0x472480); m_strName empty
{
    // m_pIcon / m_pName are set by OnBindControls.
}

// 0x585D50 (scalar deleting 0x585EF0, CNIFTextBoard thunk 0x585D30)
CNIFBlockSlot::~CNIFBlockSlot()
{
    // m_strName, then ~CNIFBarWnd (0x472540) - implicit.
}

// 0x585E60
CNIFBlockSlot* CNIFBlockSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBlockSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBlockSlot();
}

// 0x5852D0
void CNIFBlockSlot::DestroyObject(CNIFBlockSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBlockSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x585D20)
void* CNIFBlockSlot::GetClassMetadataAddress()
{
    return &g_CNIFBlockSlotRuntimeClass;
}

// slot 1 (0x585D40): the dword at record+0x0C.
INT_PTR CNIFBlockSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFBlockSlotRuntimeClass.pParent;
}

// slot 3 (0x585330)
void* CNIFBlockSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFBlockSlotMessageMap;
}

// slot 17 (0x587300)
char CNIFBlockSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && !m_strName.empty() )
        static_cast<CNIFBlockWnd*>(GetParent())->SetSelectedSlot(this);
    return 1;
}

// 0x588320
int CNIFBlockSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pIcon = static_cast<CNIFStatic*>(FindChildById(CONTROL_ICON));
    m_pName = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pIcon->SetPrimaryTextureName(LString(kIconTexture), 0, 0);
    static_cast<CNIFBlockWnd*>(GetParent())->RegisterSlot(this);
    return 0;
}

// 0x585F50
LWString CNIFBlockSlot::GetBlockedName() const
{
    return m_strName;
}

// 0x586130
void CNIFBlockSlot::SetBlockedName(const LWString& strName)
{
    m_strName = strName;
    if ( !m_strName.empty() )
    {
        m_pName->SetText(m_strName.c_str());
        m_pName->SetVisible(1);
        m_pIcon->SetVisible(1);
    }
    else
    {
        m_pIcon->SetVisible(0);
        m_pName->SetVisible(0);
    }
}
