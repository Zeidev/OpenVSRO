#include "CNIFTargetMenu.h"
#include "CIFChatViewer.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CIGIDObject.h"                        // GetGidObject
#include "CICUser.h"                            // g_CICUserRuntimeClass
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SPartyInfo.h"
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE92B8: "CNIFTargetMenu", sizeof 0x7A0, base CNIFFrame (registered at 0xD69C50).
SGWndRuntimeClass g_CNIFTargetMenuRuntimeClass("CNIFTargetMenu", CNIFTargetMenu::CreateObject,
                                               CNIFTargetMenu::DestroyObject, &g_CNIFFrameRuntimeClass,
                                               sizeof(CNIFTargetMenu), 0);

// 0xD98244: the CNIFTargetMenu message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFTargetMenu, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFTargetMenu::OnBindControls)   // 0x60A1E0
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CNIFTargetMenu::OnWhisperClicked)                // 0x60A1F0
    MSGMAP_ENTRY(0x1, 0x0, 15, 15, MSGSIG_V, CNIFTargetMenu::OnExchangeClicked)               // 0x60A280
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CNIFTargetMenu::OnAddFriendClicked)              // 0x60A2D0
    MSGMAP_ENTRY(0x1, 0x0, 16, 16, MSGSIG_V, CNIFTargetMenu::OnPartyClicked)                  // 0x60A330
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CNIFTargetMenu::OnActionClicked)                 // 0x60A3D0
END_MSGMAP()

// --- unported callees ---

namespace
{
    // The selected object when it is another player (a CICUser that is not the local player).
    CIGIDObject* GetSelectedOtherPlayer(DWORD dwSelectedId)
    {
        CIGIDObject* pObject = CIGIDObject::GetGidObject(dwSelectedId);
        if ( !pObject || pObject == g_pLocalPlayer || !pObject->IsKindOf(&g_CICUserRuntimeClass) )
            return NULL;
        return pObject;
    }
}

// 0x60A190
CNIFTargetMenu::CNIFTargetMenu()   // : CNIFFrame() (0x473600)
{
}

// 0x60A1C0: ~CNIFFrame (0x473650).
CNIFTargetMenu::~CNIFTargetMenu()
{
}

// 0x60A420
CNIFTargetMenu* CNIFTargetMenu::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFTargetMenu));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFTargetMenu();
}

// 0x60A160
void CNIFTargetMenu::DestroyObject(CNIFTargetMenu* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFTargetMenu();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x60A1B0)
void* CNIFTargetMenu::GetClassMetadataAddress()
{
    return &g_CNIFTargetMenuRuntimeClass;
}

// slot 1 (0x60A410): the dword at record+0x0C (0xEE92C4).
INT_PTR CNIFTargetMenu::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFTargetMenuRuntimeClass.pParent;
}

// slot 3 (0x60A180)
void* CNIFTargetMenu::GetSharedDispatchMetadata()
{
    return &g_CNIFTargetMenuMessageMap;
}

// 0x60A1F0
void CNIFTargetMenu::OnWhisperClicked()
{
    CIGIDObject* pPlayer = GetSelectedOtherPlayer(g_pCGInterface->GetSelectedObjectId());
    if ( pPlayer )
    {
        CIFChatViewer* pChatViewer = static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer());
        pChatViewer->SetWhisperPrefix(&pPlayer->m_strName);
        pChatViewer->ShowChatViewerControls(1);
        pChatViewer->FocusInput();
    }
    SetVisible(0);
}

// 0x60A280
void CNIFTargetMenu::OnExchangeClicked()
{
    const DWORD dwSelectedId = g_pCGInterface->GetSelectedObjectId();
    if ( GetSelectedOtherPlayer(dwSelectedId) )
        g_InterfaceNetSender.SendExchangeRequest(dwSelectedId);
    SetVisible(0);
}

// 0x60A2D0
void CNIFTargetMenu::OnAddFriendClicked()
{
    CIGIDObject* pPlayer = GetSelectedOtherPlayer(g_pCGInterface->GetSelectedObjectId());
    if ( pPlayer )
        g_InterfaceNetSender.SendFriendRequest(&pPlayer->m_strName);
    SetVisible(0);
}

// 0x60A330
void CNIFTargetMenu::OnPartyClicked()
{
    const DWORD dwSelectedId = g_pCGInterface->GetSelectedObjectId();
    if ( GetSelectedOtherPlayer(dwSelectedId) )
    {
        if ( !g_charDependentData.IsPartyActive() )
            g_InterfaceNetSender.SendPartyCreateRequest(dwSelectedId);
        else if ( g_charDependentData.IsLocalPartyLeader() || g_charDependentData.GetParty()->dw08 == 1 )
            g_InterfaceNetSender.SendPartyInviteRequest(dwSelectedId);
    }
    SetVisible(0);
}

// 0x60A3D0
void CNIFTargetMenu::OnActionClicked()
{
    g_pCGInterface->OnHotkeyCommand(100, HOTKEY_TARGET_ACTION);
    SetVisible(0);
}

// 0x60A4B0 (stdcall in the original, this in ECX)
void CNIFTargetMenu::SetTargetName(LWString strName)
{
    static_cast<CNIFWnd*>(FindChildById(CONTROL_TITLE))->SetText(strName.c_str());
}

// 0x60A1E0
int CNIFTargetMenu::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    return 0;
}
