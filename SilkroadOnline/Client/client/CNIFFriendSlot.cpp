#include "CNIFFriendSlot.h"
#include "CNIFStatic.h"
#include "CNIFFriendWnd.h"                      // the row's parent
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (0xEEDF08)
#include "Data/CCharacterData.h"                // CCharacterData::GetRecord (country)
#include "CCharacterDependentData.h"             // g_charDependentData (0xEEEBD8)
#include "SFriend.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8670 (registered at 0xD67810): "CNIFFriendSlot", sizeof 0x4F4, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFFriendSlotRuntimeClass("CNIFFriendSlot", CNIFFriendSlot::CreateObject,
                                               CNIFFriendSlot::DestroyObject, &g_CNIFBarWndRuntimeClass,
                                               sizeof(CNIFFriendSlot), 0);

// 0xD91754: the CNIFFriendSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB1FA0): one handler,
// OnBindControls (0x5A9400), stored by the dynamic initializer 0xD67820; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFFriendSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFFriendSlot::OnBindControls)   // 0x5A9400
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_STATUS_ICON  = 52,
        CONTROL_NAME         = 341,
        CONTROL_KINDRED_ICON = 51,
    };

    enum { FRIEND_ONLINE = 0, FRIEND_OFFLINE = 1 };

    const char* const kEmptyRowTexture  = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const kOnlineTexture    = "interface\\guild\\gil_contact_on.ddj";
    const char* const kOfflineTexture   = "interface\\guild\\gil_contact_off.ddj";
}

// 0x5A63A0
CNIFFriendSlot::CNIFFriendSlot()   // : CNIFBarWnd() (0x472480)
    : m_dwFriendId(0)
{
    // m_pStatusIcon / m_pName / m_pKindredIcon are set by OnBindControls.
}

// 0x5A63E0 (scalar deleting 0x5A6960, CNIFTextBoard thunk 0x5A68D0)
CNIFFriendSlot::~CNIFFriendSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x5A68F0
CNIFFriendSlot* CNIFFriendSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFFriendSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFFriendSlot();
}

// 0x5A62D0
void CNIFFriendSlot::DestroyObject(CNIFFriendSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFFriendSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A63D0)
void* CNIFFriendSlot::GetClassMetadataAddress()
{
    return &g_CNIFFriendSlotRuntimeClass;
}

// slot 1 (0x5A68E0): the dword at record+0x0C.
INT_PTR CNIFFriendSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFFriendSlotRuntimeClass.pParent;
}

// slot 3 (0x5A6390)
void* CNIFFriendSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFFriendSlotMessageMap;
}

// slot 17 (0x5A8880)
char CNIFFriendSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_dwFriendId )
        static_cast<CNIFFriendWnd*>(GetParent())->SelectFriend(m_dwFriendId);
    return 1;
}

// 0x5A9400
int CNIFFriendSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pStatusIcon  = static_cast<CNIFStatic*>(FindChildById(CONTROL_STATUS_ICON));
    m_pName        = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pKindredIcon = static_cast<CNIFStatic*>(FindChildById(CONTROL_KINDRED_ICON));
    static_cast<CNIFFriendWnd*>(GetParent())->RegisterFriendSlot(this);
    return 0;
}

// 0x5A7990
void CNIFFriendSlot::SetFriend(DWORD dwFriendId)
{
    m_dwFriendId = dwFriendId;
    if ( !dwFriendId )
    {
        m_pStatusIcon->SetVisible(0);
        m_pName->SetVisible(0);
        m_pKindredIcon->SetVisible(0);
        SetPrimaryTextureName(LString(kEmptyRowTexture), 0, 0);
        return;
    }

    const SFriend* pFriend = g_charDependentData.FindFriend(dwFriendId);
    if ( pFriend->byStatus == FRIEND_ONLINE )
        m_pStatusIcon->SetPrimaryTextureName(LString(kOnlineTexture), 0, 0);
    else if ( pFriend->byStatus == FRIEND_OFFLINE )
        m_pStatusIcon->SetPrimaryTextureName(LString(kOfflineTexture), 0, 0);

    LString strKindredIcon;
    CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(pFriend->dwRefObjId);
    if ( pCharacter )
        strKindredIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, 1);
    m_pKindredIcon->SetPrimaryTextureName(strKindredIcon, 0, 0);

    m_pName->SetText(pFriend->strName.c_str());
    m_pStatusIcon->SetVisible(1);
    m_pName->SetVisible(1);
    m_pKindredIcon->SetVisible(1);
}
