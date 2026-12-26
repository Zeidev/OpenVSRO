#include "CNIFMenuButton.h"
#include "CNIFWnd.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE92F8 (registered at 0xD6A010): "CNIFMenuButton", sizeof 0x3C0, base CNIFButton.
SGWndRuntimeClass g_CNIFMenuButtonRuntimeClass("CNIFMenuButton", CNIFMenuButton::CreateObject,
                                               CNIFMenuButton::DestroyObject, &g_CNIFButtonRuntimeClass,
                                               sizeof(CNIFMenuButton), 0);

// 0xD98380: the CNIFMenuButton message map {base map 0xE15F30 (CNIFButton's), entries 0xEB53B8}:
// message 0x8065 -> OnChildrenCreated (0x60AC20); filled by the dynamic initializer 0xD6A020.
BEGIN_MSGMAP(CNIFMenuButton, CNIFButton)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFMenuButton::OnChildrenCreated)   // 0x60AC20
END_MSGMAP()

// 0x60ABC0
CNIFMenuButton::CNIFMenuButton()   // : CNIFButton() (0x471550)
{
    m_pCaption = NULL;
}

// 0x60AC00 (scalar deleting 0x60B320, CNIFTextBoard thunk 0x60AE00)
CNIFMenuButton::~CNIFMenuButton()
{
    // ~CNIFButton (0x471650) - implicit.
}

// 0x60AF50
CNIFMenuButton* CNIFMenuButton::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFMenuButton));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFMenuButton();
}

// 0x60A550
void CNIFMenuButton::DestroyObject(CNIFMenuButton* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFMenuButton();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x60ABF0)
void* CNIFMenuButton::GetClassMetadataAddress()
{
    return &g_CNIFMenuButtonRuntimeClass;
}

// slot 1 (0x60AF40): the dword at record+0x0C (0xEE9304).
INT_PTR CNIFMenuButton::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFMenuButtonRuntimeClass.pParent;
}

// slot 3 (0x60ABB0)
void* CNIFMenuButton::GetSharedDispatchMetadata()
{
    return &g_CNIFMenuButtonMessageMap;
}

// slot 47 (0x60AC40)
char CNIFMenuButton::SetText(const wchar_t* pszText)
{
    if ( m_pCaption )
        m_pCaption->SetText(pszText);
    return 1;
}

// 0x60AC20
int CNIFMenuButton::OnChildrenCreated(int /*wParam*/, int /*lParam*/)
{
    m_pCaption = static_cast<CNIFWnd*>(FindChildById(CONTROL_CAPTION));
    return 0;
}

// 0x60AC70
int CNIFMenuButton::GetCaptionOverflow()
{
    if ( !m_pCaption )
        return 0;
    SIZE size;
    GetSize(&size);
    const int nTextWidth = m_pCaption->m_font.GetTextWidth();
    if ( size.cx >= nTextWidth )
        return 0;
    return nTextWidth - size.cx;
}
