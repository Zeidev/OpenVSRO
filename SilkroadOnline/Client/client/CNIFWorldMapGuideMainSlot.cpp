#include "CNIFWorldMapGuideMainSlot.h"
#include "CIFDropDownButton.h"                  // the expand button (control 92)
#include "CNIFWorldMapGuideSubSlot.h"
#include "CNIFStatic.h"
#include "CIFWnd.h"                             // the drop-down button (a CIF window)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE937C (registered at 0xD6A310): "CNIFWorldMapGuideMainSlot", sizeof 0x364, base CNIFWnd.
SGWndRuntimeClass g_CNIFWorldMapGuideMainSlotRuntimeClass("CNIFWorldMapGuideMainSlot",
                                                          CNIFWorldMapGuideMainSlot::CreateObject,
                                                          CNIFWorldMapGuideMainSlot::DestroyObject,
                                                          &g_CNIFWndRuntimeClass,
                                                          sizeof(CNIFWorldMapGuideMainSlot), 0);

// 0xD99F3C: the CNIFWorldMapGuideMainSlot message map (no handler of its own).
BEGIN_MSGMAP(CNIFWorldMapGuideMainSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFWorldMapGuideMainSlot::OnBindControls)   // 0x629600
    MSGMAP_ENTRY(0x1, 0x0, 92, 92, MSGSIG_V, CNIFWorldMapGuideMainSlot::NotifyClicked)                   // 0x6297C0
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const kBackground   = "interface\\guide\\gd_long_index_open.ddj";
    const char* const kButtonClosed = "interface\\guide\\gd_index_button_close.ddj";
    const char* const kButtonOpen   = "interface\\guide\\gd_index_button_open.ddj";

    const DWORD kTitleColor = 0xFFEFDAA4;
}

// 0x629910
CNIFWorldMapGuideMainSlot::CNIFWorldMapGuideMainSlot()   // : CNIFWnd() (0x46C3D0)
    : m_pBackground(NULL),
      m_pTitle(NULL),
      m_pButton(NULL),
      m_bExpanded(0)
{
}

// 0x629880: m_listSubSlots (the entries are not deleted here), then ~CNIFWnd (0x46C690).
CNIFWorldMapGuideMainSlot::~CNIFWorldMapGuideMainSlot()
{
}

// 0x6299A0
CNIFWorldMapGuideMainSlot* CNIFWorldMapGuideMainSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFWorldMapGuideMainSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFWorldMapGuideMainSlot();
}

// 0x6295A0
void CNIFWorldMapGuideMainSlot::DestroyObject(CNIFWorldMapGuideMainSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFWorldMapGuideMainSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6298C0)
void* CNIFWorldMapGuideMainSlot::GetClassMetadataAddress()
{
    return &g_CNIFWorldMapGuideMainSlotRuntimeClass;
}

// slot 1 (0x6298E0): the dword at record+0x0C (0xEE9388).
INT_PTR CNIFWorldMapGuideMainSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFWorldMapGuideMainSlotRuntimeClass.pParent;
}

// slot 3 (0x6295E0)
void* CNIFWorldMapGuideMainSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFWorldMapGuideMainSlotMessageMap;
}

// slot 10 (0x6295F0)
char CNIFWorldMapGuideMainSlot::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 17 (0x629800)
char CNIFWorldMapGuideMainSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
    {
        SetCapture();
        return 1;
    }
    if ( pMsg->message == WM_LBUTTONUP && IsCapture() )
    {
        ReleaseCapture();
        NotifyClicked();
        return 1;
    }
    return 0;
}

// 0x6297C0
void CNIFWorldMapGuideMainSlot::NotifyClicked()
{
    CGWnd::s_pMessageSender = NULL;
    // The original passes a two-pointer argument block (two unset stack slots) in place of the MSG.
    DWORD dwArgument = 0;
    const void* aArguments[2] = { &dwArgument, &dwArgument };
    BubbleMessage(GetControlId(), MSG_MAINSLOT_CLICKED, reinterpret_cast<const MSG*>(aArguments), NULL);
}

// 0x629A10
void CNIFWorldMapGuideMainSlot::InitializeContents(LWString strTitleKey)
{
    RECT rcBackground = { 0, 0, 248, 28 };   // {x, y, cx, cy}
    m_pBackground = static_cast<CNIFStatic*>(
        CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcBackground, CONTROL_BACKGROUND, 0));
    m_pBackground->SetPrimaryTextureName(LString(kBackground), 0, 0);

    RECT rcTitle = { 34, 6, 210, 16 };
    m_pTitle = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcTitle, CONTROL_TITLE, 0));
    m_pTitle->m_font.SetAllColorSlots(kTitleColor);
    m_pTitle->m_font.SetMaskSlot(5, m_pTitle->m_font.m_nStyle & ~2u);
    m_pTitle->SetText(g_TextStringManager.GetText(strTitleKey)->c_str());

    RECT rcButton = { 3, 3, 24, 24 };
    m_pButton = static_cast<CIFDropDownButton*>(
        CGWnd::CreateWnd(this, &g_CIFDropDownButtonRuntimeClass, &rcButton, CONTROL_BUTTON, 0));
    m_pButton->SetPrimaryTextureName(LString(kButtonClosed), 0, 0);
    m_pButton->SetExpandedPicture(LString(kButtonOpen));
}

// 0x629C10
void CNIFWorldMapGuideMainSlot::SetExpanded(bool bExpanded)
{
    m_bExpanded = bExpanded;
    m_pButton->SetPrimaryTextureName(LString(bExpanded ? kButtonOpen : kButtonClosed), 0, 0);
}

// 0x629E50
void CNIFWorldMapGuideMainSlot::AddSubSlot(CNIFWorldMapGuideSubSlot* pSubSlot)
{
    if ( pSubSlot )
        m_listSubSlots.push_back(pSubSlot);
}

// 0x629600
int CNIFWorldMapGuideMainSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    return 0;
}
