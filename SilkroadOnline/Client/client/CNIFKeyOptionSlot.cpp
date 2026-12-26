#include "CNIFKeyOptionSlot.h"
#include "CNIFOption.h"
#include "CNIFStatic.h"
#include "SKeyOptionEntry.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEB018: "CNIFKeyOptionSlot", sizeof 0x358, base CNIFSlot (registered at 0xD6DC90).
SGWndRuntimeClass g_CNIFKeyOptionSlotRuntimeClass("CNIFKeyOptionSlot", CNIFKeyOptionSlot::CreateObject,
                                                  CNIFKeyOptionSlot::DestroyObject, &g_CNIFSlotRuntimeClass,
                                                  sizeof(CNIFKeyOptionSlot), 0);

// 0xDAB3C4: the CNIFKeyOptionSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFKeyOptionSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFKeyOptionSlot::OnBindControls)   // 0x6ED7C0
END_MSGMAP()

namespace
{
    const char kSelectedKeyTexture[] = "interface\\option\\opt_key_select.ddj";

    CNIFOption* GetOptionWnd(CGWnd* pSlot)
    {
        return static_cast<CNIFOption*>(pSlot->GetParent()->GetParent()->GetParent());
    }

    // The fixed names of 0x6ED9E0, by virtual key (0xBA..0xDE: the OEM punctuation keys).
    struct SKeyName { DWORD dwVirtualKey; const wchar_t* pszName; };
    const SKeyName kKeyNames[] =
    {
        { 0,             L" " },
        { VK_BACK,       L"\x2190" },
        { VK_TAB,        L"Tab" },
        { VK_RETURN,     L"Enter" },
        { VK_SHIFT,      L"Shift" },
        { VK_CONTROL,    L"Ctrl" },
        { VK_MENU,       L"Alt" },
        { VK_CAPITAL,    L"C/L" },
        { VK_SPACE,      L"Space" },
        { VK_PRIOR,      L"PgUp" },
        { VK_NEXT,       L"PgDn" },
        { VK_END,        L"End" },
        { VK_HOME,       L"Home" },
        { VK_LEFT,       L"\x2190" },
        { VK_UP,         L"\x2191" },
        { VK_RIGHT,      L"\x2192" },
        { VK_DOWN,       L"\x2193" },
        { VK_INSERT,     L"Ins" },
        { VK_DELETE,     L"Del" },
        { VK_F1,         L"F1" },
        { VK_F2,         L"F2" },
        { VK_F3,         L"F3" },
        { VK_F4,         L"F4" },
        { VK_F5,         L"F5" },
        { VK_F6,         L"F6" },
        { VK_F7,         L"F7" },
        { VK_F8,         L"F8" },
        { VK_F9,         L"F9" },
        { VK_F10,        L"F10" },
        { VK_F11,        L"F11" },
        { VK_F12,        L"F12" },
        { 0xBA,         L";" },
        { 0xBB,         L"=" },
        { 0xBC,         L"," },
        { 0xBD,         L"-" },
        { 0xBE,         L"." },
        { 0xBF,         L"/" },
        { 0xC0,         L"`" },
        { 0xDB,         L"[" },
        { 0xDC,         L"\\" },
        { 0xDD,         L"]" },
        { 0xDE,         L"'" },
    };
}

// 0x6ED760
CNIFKeyOptionSlot::CNIFKeyOptionSlot()   // : CNIFSlot() (0x47F770)
    : m_bSelected(0),
      m_pEntry(NULL)
{
    // m_pKey / m_pName are set by OnBindControls.
}

// 0x6ED7A0: ~CNIFSlot (0x47F7C0).
CNIFKeyOptionSlot::~CNIFKeyOptionSlot()
{
}

// 0x6ED930
CNIFKeyOptionSlot* CNIFKeyOptionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFKeyOptionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFKeyOptionSlot();
}

// 0x6ED670
void CNIFKeyOptionSlot::DestroyObject(CNIFKeyOptionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFKeyOptionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6ED790)
void* CNIFKeyOptionSlot::GetClassMetadataAddress()
{
    return &g_CNIFKeyOptionSlotRuntimeClass;
}

// slot 1 (0x6ED920): the dword at record+0x0C (0xEEB024).
INT_PTR CNIFKeyOptionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFKeyOptionSlotRuntimeClass.pParent;
}

// slot 3 (0x6ED750)
void* CNIFKeyOptionSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFKeyOptionSlotMessageMap;
}

// slot 17 (0x6ED820)
char CNIFKeyOptionSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
        GetOptionWnd(this)->SelectHotkey(this);
    return 1;
}

// 0x6ED7C0
int CNIFKeyOptionSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pKey  = static_cast<CNIFStatic*>(FindChildById(CONTROL_KEY));
    m_pName = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    GetOptionWnd(this)->AddHotkeyOptionSlot(this);
    SetVisible(0);
    return 0;
}

// 0x6ED9E0
void CNIFKeyOptionSlot::SetVirtualKeyLabel(CNIFWnd* pLabel, DWORD dwVirtualKey)
{
    for ( size_t i = 0; i < sizeof(kKeyNames) / sizeof(kKeyNames[0]); ++i )
    {
        if ( kKeyNames[i].dwVirtualKey == dwVirtualKey )
        {
            pLabel->SetText(kKeyNames[i].pszName);
            return;
        }
    }
    // Any other key shows the character of its low byte.
    const wchar_t szKey[2] = { (wchar_t)(BYTE)dwVirtualKey, 0 };
    const LWString strKey(szKey);
    pLabel->SetText(strKey.c_str());
}

// 0x6EE0C0: the entry is not checked (the option window only selects shown rows).
void CNIFKeyOptionSlot::SetSelected(DWORD bSelected)
{
    m_bSelected = bSelected;
    m_pEntry->dwSelected = bSelected;
    m_pKey->SetPrimaryTextureName(LString(m_bSelected ? kSelectedKeyTexture : ""), 0, 0);
}

// 0x6EE130
void CNIFKeyOptionSlot::RefreshKeyBinding()
{
    if ( !m_pEntry )
        return;
    SetVirtualKeyLabel(static_cast<CNIFWnd*>(FindChildById(CONTROL_KEY)), m_pEntry->dwVirtualKey);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_NAME))->SetText(m_pEntry->strName.c_str());
    SetSelected(m_pEntry->dwSelected);
}

// 0x6EE1E0
void CNIFKeyOptionSlot::SetBindingData(SKeyOptionEntry* pEntry)
{
    m_pEntry = pEntry;
    if ( !pEntry )
    {
        SetVisible(0);
        return;
    }
    SetVirtualKeyLabel(static_cast<CNIFWnd*>(FindChildById(CONTROL_KEY)), pEntry->dwVirtualKey);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_NAME))->SetText(pEntry->strName.c_str());
    SetVisible(1);
}
