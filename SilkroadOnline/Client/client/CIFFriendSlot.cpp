#include "CIFFriendSlot.h"
#include "CIFStatic.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (the character records)
#include "CCharacterDependentData.h"            // GetKindredIconPath
#include "Data/CCharacterData.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB428 (registered at 0xD6F070): "CIFFriendSlot", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFFriendSlotRuntimeClass("CIFFriendSlot", CIFFriendSlot::CreateObject,
                                              CIFFriendSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFFriendSlot), 0);

namespace
{
    const char* const s_szLayout      = "resinfo\\iffriendslot.txt";
    const char* const s_szOnline      = "interface\\guild\\gil_contact_on.ddj";
    const char* const s_szOffline     = "interface\\guild\\gil_contact_off.ddj";
    const char* const s_szBarSelect   = "interface\\guild\\gil_bar02_select.ddj";
    const char* const s_szBarDeselect = "interface\\guild\\gil_bar02_deselect.ddj";
    const char* const s_szNoPicture   = "";     // 0xE16204

    const int   KINDRED_ICON_OPTION   = 1;
    const int   NAME_COLOR_SLOT       = 5;
    const DWORD NAME_COLOR_ORANGE     = 0xFFFFB451;
    const DWORD NAME_COLOR_WHITE      = 0xFFFFFFFF;
    const BYTE  STATE_ONLINE          = 0;
    const BYTE  STATE_OFFLINE         = 1;
}

// 0x7113D0
CIFFriendSlot::CIFFriendSlot()   // : CIFWnd() (0x654520)
    : m_dwFriendId(0)
{
    // m_pState and m_pName are set by OnCreate, as in the original.
}

// 0x711410 (scalar deleting 0x711500)
CIFFriendSlot::~CIFFriendSlot()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x711490
CIFFriendSlot* CIFFriendSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFriendSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFriendSlot();
}

// 0x7113B0
void CIFFriendSlot::DestroyObject(CIFFriendSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFriendSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x711400)
void* CIFFriendSlot::GetClassMetadataAddress()
{
    return &g_CIFFriendSlotRuntimeClass;
}

// slot 1 (0x711480): the dword at record+0x0C (0xEEB434).
INT_PTR CIFFriendSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFriendSlotRuntimeClass.pParent;
}

// slot 10 (0x711520)
char CIFFriendSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pState = m_resource.FindValueByKey(CONTROL_STATE, true);
    m_pName = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_resource.FindValueByKey(CONTROL_ICON, true)->SetVisible(0);
    m_pState->SetVisible(0);
    return 1;
}

// slot 17 (0x711430)
char CIFFriendSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONUP && m_dwFriendId )
        BubbleMessage(GetControlId(), 0, NULL, NULL);
    return 1;
}

// 0x7115C0
void CIFFriendSlot::SetOnlineState(BYTE byState)
{
    if ( byState == STATE_ONLINE )
        m_pState->SetPrimaryTextureName(LString(s_szOnline), 0, 0);
    else if ( byState == STATE_OFFLINE )
        m_pState->SetPrimaryTextureName(LString(s_szOffline), 0, 0);
}

// 0x711630
void CIFFriendSlot::SetSelected(BYTE bSelected)
{
    SetPrimaryTextureName(LString(bSelected ? s_szBarSelect : s_szBarDeselect), 0, 0);
}

// 0x711680
void CIFFriendSlot::SetFriend(DWORD dwFriendId, LWString strName, DWORD dwRefObjId, BYTE byState)
{
    CIFWnd* pIcon = m_resource.FindValueByKey(CONTROL_ICON, true);
    pIcon->SetVisible(1);
    LString strIcon(s_szNoPicture);
    CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(dwRefObjId);
    if ( pCharacter )
        strIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, KINDRED_ICON_OPTION);
    pIcon->SetPrimaryTextureName(strIcon, 0, 0);
    // The original sets the orange colour and overwrites it with white at once.
    m_pName->FontTexture().SetColorSlot(NAME_COLOR_SLOT, NAME_COLOR_ORANGE);
    m_pName->FontTexture().SetColorSlot(NAME_COLOR_SLOT, NAME_COLOR_WHITE);
    m_pName->FontTexture().SelectState(0);
    m_dwFriendId = dwFriendId;
    SetOnlineState(byState);
    m_pName->SetText(strName.c_str());
    m_pState->SetVisible(1);
}
