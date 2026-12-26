#include "CNIFCollectionThemeSlot.h"
#include "CNIFCollectionWnd.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SCollectionBookTheme.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE81F0 (registered at 0xD66AF0): "CNIFCollectionThemeSlot", sizeof 0x4E8, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFCollectionThemeSlotRuntimeClass("CNIFCollectionThemeSlot",
                                                        CNIFCollectionThemeSlot::CreateObject,
                                                        CNIFCollectionThemeSlot::DestroyObject,
                                                        &g_CNIFBarWndRuntimeClass,
                                                        sizeof(CNIFCollectionThemeSlot), 0);

// 0xD8DE78: the CNIFCollectionThemeSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB0FE0): one
// handler, OnBindControls (0x58E890), stored by the dynamic initializer 0xD66B00; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFCollectionThemeSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFCollectionThemeSlot::OnBindControls)   // 0x58E890
END_MSGMAP()

namespace
{
    enum { CONTROL_THEME_NAME = 1082 };
}

// 0x5893A0
CNIFCollectionThemeSlot::CNIFCollectionThemeSlot()   // : CNIFBarWnd() (0x472480)
    : m_pTheme(NULL)
{
}

// 0x5893E0 (scalar deleting 0x589FC0, CNIFTextBoard thunk 0x589E20)
CNIFCollectionThemeSlot::~CNIFCollectionThemeSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x589F40
CNIFCollectionThemeSlot* CNIFCollectionThemeSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCollectionThemeSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCollectionThemeSlot();
}

// 0x589280
void CNIFCollectionThemeSlot::DestroyObject(CNIFCollectionThemeSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCollectionThemeSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5893D0)
void* CNIFCollectionThemeSlot::GetClassMetadataAddress()
{
    return &g_CNIFCollectionThemeSlotRuntimeClass;
}

// slot 1 (0x589F30): the dword at record+0x0C.
INT_PTR CNIFCollectionThemeSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCollectionThemeSlotRuntimeClass.pParent;
}

// slot 3 (0x589390)
void* CNIFCollectionThemeSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFCollectionThemeSlotMessageMap;
}

// slot 17 (0x58DCC0)
char CNIFCollectionThemeSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_pTheme )
        static_cast<CNIFCollectionWnd*>(GetParent()->GetParent())->SelectThemeSlot(this);
    return 1;
}

// 0x58E890
int CNIFCollectionThemeSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static_cast<CNIFCollectionWnd*>(GetParent()->GetParent())->RegisterThemeSlot(this);
    return 0;
}

// 0x58B790
void CNIFCollectionThemeSlot::SetTheme(const SCollectionBookTheme* pTheme)
{
    m_pTheme = pTheme;
    LWString strName;
    if ( pTheme )
        strName = *g_TextStringManager.GetText(pTheme->str20);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_THEME_NAME))->SetText(strName.c_str());
}
