#include "CNIFCommunityWnd.h"
#include "CNIFGuildWnd.h"
#include "CNIFLetter.h"
#include "CNIFTabButton.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8270: "CNIFCommunityWnd", sizeof 0x348, base CNIFWnd (registered at 0xD66CF0).
SGWndRuntimeClass g_CNIFCommunityWndRuntimeClass("CNIFCommunityWnd", CNIFCommunityWnd::CreateObject,
                                                 CNIFCommunityWnd::DestroyObject, &g_CNIFWndRuntimeClass,
                                                 sizeof(CNIFCommunityWnd), 0);

// 0xD8E548: the CNIFCommunityWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFCommunityWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFCommunityWnd::OnBindControls)   // 0x58EC70
    MSGMAP_ENTRY(0x1, 0x0, 74, 74, MSGSIG_V, CNIFCommunityWnd::OnTabSelected)                   // 0x58EF20
END_MSGMAP()

// 0x58EBF0
CNIFCommunityWnd::CNIFCommunityWnd()   // : CNIFWnd() (0x46C3D0)
{
}

// 0x58EC20: ~CNIFWnd (0x46C690).
CNIFCommunityWnd::~CNIFCommunityWnd()
{
}

// 0x58EF60
CNIFCommunityWnd* CNIFCommunityWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCommunityWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCommunityWnd();
}

// 0x58EBC0
void CNIFCommunityWnd::DestroyObject(CNIFCommunityWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCommunityWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x58EC10)
void* CNIFCommunityWnd::GetClassMetadataAddress()
{
    return &g_CNIFCommunityWndRuntimeClass;
}

// slot 1 (0x58EF50): the dword at record+0x0C (0xEE827C).
INT_PTR CNIFCommunityWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCommunityWndRuntimeClass.pParent;
}

// slot 3 (0x58EBE0)
void* CNIFCommunityWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFCommunityWndMessageMap;
}

// slot 23 (0x58EC40)
int CNIFCommunityWnd::SetVisible(unsigned char bVisible)
{
    static_cast<CNIFGuildWnd*>(GetParent())->ShowGuildPages(bVisible == 0);
    return CNIFWnd::SetVisible(bVisible);
}

// 0x58EC70
int CNIFCommunityWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    CNIFWnd* pBlockPage  = g_NInterfaceResource.LoadInterfaceFile("res_ui\\cumunity_cut.2dt", this, false);
    CNIFWnd* pLetterPage = g_NInterfaceResource.LoadInterfaceFile("res_ui\\cumunity_note.2dt", this, false);
    POINT pt;
    static_cast<CNIFWnd*>(FindChildById(CONTROL_PAGE_ANCHOR))->GetPosition(&pt);
    pBlockPage->MoveTo(pt.x, pt.y);
    pLetterPage->MoveTo(pt.x, pt.y);

    CNIFTabButton* pTabFriend = static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_FRIEND));
    CNIFTabButton* pTabBlock  = static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_BLOCK));
    CNIFTabButton* pTabLetter = static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_LETTER));
    pTabFriend->SetActive(1);
    pTabBlock->SetActive(0);
    pTabLetter->SetActive(0);
    pTabFriend->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pTabBlock->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pTabLetter->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pTabFriend->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_FRIEND"));
    pTabBlock->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_BLOCKMAN_BLOCK"));
    pTabLetter->SetTooltipText(g_TextStringManager.GetText(L"UIIT_CTL_LETTER"));

    CNIFWnd* pSaveServer = static_cast<CNIFWnd*>(pBlockPage->FindChildById(CONTROL_SAVE_SERVER));
    CNIFWnd* pSavePc     = static_cast<CNIFWnd*>(pBlockPage->FindChildById(CONTROL_SAVE_PC));
    pSaveServer->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pSavePc->SetStyle(CNIFWnd::STYLE_TOOLTIP);
    pSaveServer->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_SERVER"));
    pSavePc->SetTooltipText(g_TextStringManager.GetText(L"UIIT_STT_CHATING_SHUT_SAVE_PC"));

    POINT ptParent;
    GetParent()->GetPosition(&ptParent);
    MoveTo(ptParent.x, ptParent.y);
    return 0;
}

// 0x58EEC0
void CNIFCommunityWnd::OpenCommunityTab(BYTE byTab)
{
    g_NInterfaceResource.GetInterface(NIF_GUILD)->SetVisible(1);
    if ( byTab == TAB_LETTER )
    {
        static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_FRIEND))->SetActive(0);
        static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_BLOCK))->SetActive(0);
        static_cast<CNIFTabButton*>(FindChildById(CONTROL_TAB_LETTER))->SetActive(1);
    }
}

// 0x58EF20
void CNIFCommunityWnd::OnTabSelected()
{
    if ( CGWnd::GetMessageSenderControlId() == CONTROL_TAB_LETTER )
        static_cast<CNIFLetter*>(FindChildById(CONTROL_LETTER))->SetComposeMode(0);   // 0x58EEA0 (inline)
}
