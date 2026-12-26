#include "CIFFriend.h"
#include "CIFFriendSlot.h"
#include "CIFScrollManager.h"
#include "CIFStatic.h"
#include "CIFMessageBox.h"                      // GetParam / SetParam, g_CIFMessageBoxRuntimeClass
#include "CIFChatViewer.h"                      // SetWhisperPrefix / FocusInput
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData (the friends)
#include "SFriend.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICharactor.h"                        // GetRiderObject
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEB408 (registered at 0xD6EF50): "CIFFriend", sizeof 0x7F4, base CIFFrame.
SGWndRuntimeClass g_CIFFriendRuntimeClass("CIFFriend", CIFFriend::CreateObject, CIFFriend::DestroyObject,
                                          &g_CIFFrameRuntimeClass, sizeof(CIFFriend), 0);

// 0xDB0D6C: the CIFFriend message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFFriend, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CIFFriend::OpenSelectedFriendChat)                   // 0x70D0D0
    MSGMAP_ENTRY(0x1, 0x0, 42, 42, MSGSIG_V, CIFFriend::AddTargetAsFriend)                        // 0x70E510
    MSGMAP_ENTRY(0x1, 0x0, 43, 43, MSGSIG_V, CIFFriend::DeleteSelectedFriend)                     // 0x70E660
    MSGMAP_ENTRY(0x1, 0x0, 22, 22, MSGSIG_V, CIFFriend::OnSortSelected)                           // 0x710F70
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFFriend::OnFriendSelected)                       // 0x7103C0
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFFriend::OnAddFriendDialogResult)   // 0x70E680
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFFriend::OnDeleteConfirmResult)     // 0x70D110
END_MSGMAP()

// 0x00EF1BC0: the CICUser runtime-class record.
extern SGWndRuntimeClass g_CICUserRuntimeClass;

namespace
{
    const char* const s_szLayout      = "resinfo\\iffriend.txt";
    const char* const s_szBarDeselect = "interface\\guild\\gil_bar02_deselect.ddj";

    const RECT  kSlotRect             = { 0, 0, 312, 24 };
    const RECT  kAddDialogRect        = { 0, 0, 306, 151 };
    const int   BUTTON_MASK_SLOT      = 5;
    const DWORD BUTTON_MASK           = 1;
    const int   INSERT_APPEND         = 1;      // CIFScrollManager::InsertItem modes
    const int   INSERT_SORTED         = 2;
    const int   INSERT_AT             = 4;
    const BYTE  MSGBOX_BUTTONS_OK_CANCEL = 1;
    const BYTE  MSGBOX_INPUT_BOX      = 4;

    // 0x504F20 (STypeID::IsTypeId_1_2_3, thiscall on the record's type word): a COS (bionic 1 / 2 / 3).
    bool IsCosRecord(const SCharacterRecord* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2 && pRecord->GetTID3() == 3;
    }

    CIFFriendSlot* CreateSlot(CGWnd* pParent, DWORD dwSlotId)
    {
        CIFFriendSlot* pSlot = static_cast<CIFFriendSlot*>(
            CGWnd::CreateWnd(pParent, &g_CIFFriendSlotRuntimeClass, &kSlotRect, CIFFriend::CONTROL_FIRST_SLOT + dwSlotId, 0));
        pSlot->SetPrimaryTextureName(LString(s_szBarDeselect), 0, 0);
        return pSlot;
    }
}

// 0x710B30
CIFFriend::CIFFriend()   // : CIFFrame() (0x8151E0), the maps, the list
    : m_pCountLabel(NULL)
    , m_dwSelectedFriendId(0)
    , m_bySortMode(0)
    , m_apSortButtons(NULL)
    , m_pList(NULL)
    , m_apCommandButtons(NULL)
    , m_pAddFriendDialog(NULL)
{
    // m_byState is left as it is, as in the original.
}

// 0x710980 (scalar deleting 0x710C10)
CIFFriend::~CIFFriend()
{
    CloseAddFriendDialog();
    // operator new maps to malloc in this CRT.
    if ( m_apSortButtons )
        free(m_apSortButtons);
    if ( m_apCommandButtons )
        free(m_apCommandButtons);
    // The list, the maps, then ~CIFFrame (0x815210) - implicit.
}

// 0x710CA0
CIFFriend* CIFFriend::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFriend));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFriend();
}

// 0x70D010
void CIFFriend::DestroyObject(CIFFriend* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFriend();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x710A90)
void* CIFFriend::GetClassMetadataAddress()
{
    return &g_CIFFriendRuntimeClass;
}

// slot 1 (0x710AB0): the dword at record+0x0C (0xEEB414).
INT_PTR CIFFriend::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFriendRuntimeClass.pParent;
}

// slot 3 (0x70D040)
void* CIFFriend::GetSharedDispatchMetadata()
{
    return &g_CIFFriendMessageMap;
}

// slot 4 (0x70D050)
int CIFFriend::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    if ( nId >= CONTROL_FIRST_SLOT && nId < CONTROL_FIRST_SLOT + MAX_FRIENDS )
        return CONTROL_FIRST_SLOT;
    return -1;
}

// slot 10 (0x711210)
char CIFFriend::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("FriendList"), this);
    m_resource.CreateControlsFromLayout(LString("CommandButton"), this);
    m_pCountLabel = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_COUNT, true));
    m_apSortButtons = static_cast<CIFWnd**>(::operator new(SORT_BUTTON_COUNT * sizeof(CIFWnd*)));
    m_apSortButtons[0] = m_resource.FindValueByKey(CONTROL_SORT_BUTTON, true);
    m_apSortButtons[0]->FontTexture().AddMaskSlot(BUTTON_MASK_SLOT, BUTTON_MASK);
    m_pList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_LIST, true));
    m_pList->SetKeepItemVisibility(1);
    m_pList->SetRowHeight(ROW_HEIGHT);
    m_pList->SetVisibleItemCount(VISIBLE_ROWS);
    m_pList->SetTopOffset(0);
    m_pList->ConfigureMargins(0, 0);
    m_apCommandButtons = static_cast<CIFWnd**>(::operator new(COMMAND_BUTTON_COUNT * sizeof(CIFWnd*)));
    for ( int i = 0; i < COMMAND_BUTTON_COUNT; ++i )
    {
        m_apCommandButtons[i] = m_resource.FindValueByKey(CONTROL_FIRST_COMMAND + i, true);
        m_apCommandButtons[i]->FontTexture().AddMaskSlot(BUTTON_MASK_SLOT, BUTTON_MASK);
    }
    m_dwSelectedFriendId = 0;
    m_bySortMode = 0;
    PopulateFriends();
    return 1;
}

// 0x70D080
void CIFFriend::CloseAddFriendDialog()
{
    if ( m_pAddFriendDialog )
    {
        CGWnd::ScheduleWindowDelete(m_pAddFriendDialog);
        m_pAddFriendDialog = NULL;
    }
}

// 0x70D0D0
void CIFFriend::OpenSelectedFriendChat()
{
    if ( !m_dwSelectedFriendId )
        return;
    SFriend* pFriend = g_charDependentData.FindFriend(m_dwSelectedFriendId);
    if ( !pFriend )
        return;
    CIFChatViewer* pChat = static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer());
    pChat->SetWhisperPrefix(&pFriend->strName);   // CGInterface 0x777D10 (inline)
    static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer())->FocusInput();
}

// 0x70D6F0
void CIFFriend::RefreshFriendCount()
{
    m_pCountLabel->SetTextFormatted(L": %d / %d", (int)m_mapSlotByFriendId.size(), (int)MAX_FRIENDS);
}

// 0x70DE40
void CIFFriend::OpenAddFriendDialog(LWString strName)
{
    CloseAddFriendDialog();
    m_pAddFriendDialog = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(GetParent(), &g_CIFMessageBoxRuntimeClass, &kAddDialogRect, CONTROL_ADD_DIALOG, 0));
    m_pAddFriendDialog->SwitchBoxType(MSGBOX_INPUT_BOX);
    m_pAddFriendDialog->SetInputBoxLayout(MSGBOX_INPUT_BOX);
    m_pAddFriendDialog->SetVisible(1);
    m_pAddFriendDialog->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pAddFriendDialog, 0);
    m_pAddFriendDialog->RequestTailReorder();
    m_pAddFriendDialog->SetInputText(strName);
    m_pAddFriendDialog->SetParam("type", CONTROL_ADD_DIALOG);
}

// 0x70D110
int CIFFriend::OnDeleteConfirmResult(int nBoxId, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(nBoxId));
    if ( pBox )
    {
        if ( pBox->GetParam("type") == MSGBOX_KIND_DELETE && nResult == 1 )
            g_InterfaceNetSender.SendDeleteFriend((DWORD)pBox->GetParam("del_friend_id"));
        g_pCGInterface->CloseSimpleMsgBox(nBoxId);
    }
    return 1;
}

// 0x70E3A0
void CIFFriend::ConfirmDeleteFriend(DWORD dwFriendId)
{
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(GetParent(), LWString(L""),
                                                           LWString(L"UIIT_STT_CONFIRM_BOX"),
                                                           MSGBOX_BUTTONS_OK_CANCEL, this);
    SFriend* pFriend = g_charDependentData.FindFriend(dwFriendId);
    if ( !pBox || !pFriend )
        return;
    wchar_t szText[128];
    swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_FRIEND_IDDELET")->c_str(),
               pFriend->strName.c_str());
    pBox->SetMessageText(LWString(szText), (DWORD)-1, 1);
    pBox->SetParam("type", MSGBOX_KIND_DELETE);
    pBox->SetParam("del_friend_id", dwFriendId);
}

// 0x70E510
void CIFFriend::AddTargetAsFriend()
{
    if ( m_pAddFriendDialog )
        return;
    LWString strName;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(g_pCGInterface->GetSelectedObjectId());
    if ( pObject && pObject != g_pLocalPlayer )
    {
        if ( pObject->IsKindOf(&g_CICUserRuntimeClass) )
        {
            strName = pObject->m_strName;
        }
        else
        {
            CICharactor* pCharactor = static_cast<CICharactor*>(pObject);
            if ( IsCosRecord(g_GlobalDataManager.GetCharacterData(pObject->m_dwRefObjId)) &&
                 pCharactor->GetRiderObject() )
            {
                strName = CIGIDObject::GetGidObject(pCharactor->GetRiderObject()->m_dwGID)->m_strName;
            }
        }
    }
    OpenAddFriendDialog(strName);
}

// 0x70E660
void CIFFriend::DeleteSelectedFriend()
{
    if ( m_dwSelectedFriendId )
        ConfirmDeleteFriend(m_dwSelectedFriendId);
}

// 0x70E680: the type is read from the open dialog, the name from the box that sent the result.
int CIFFriend::OnAddFriendDialogResult(CIFMessageBox* pBox, int nResult)
{
    if ( m_pAddFriendDialog->GetParam("type") == CONTROL_ADD_DIALOG && nResult == 1 )
    {
        // The "string" parameter holds the address of the typed name.
        const LWString strName(reinterpret_cast<const wchar_t*>(pBox->GetParam("string")));
        if ( !strName.empty() && strName != g_pLocalPlayer->GetCharName() )
            g_InterfaceNetSender.SendFriendRequest(&strName);
    }
    CloseAddFriendDialog();
    return 1;
}

// 0x710140
void CIFFriend::RemoveExcessEmptySlots()
{
    if ( m_pList->m_nItemCount <= VISIBLE_ROWS )
        return;
    const int nFriends = (int)m_mapSlotByFriendId.size();
    if ( nFriends > VISIBLE_ROWS )
        return;
    const int nExcess = (int)m_listEmptySlots.size() + nFriends - VISIBLE_ROWS;
    for ( int i = 0; i < nExcess; ++i )
    {
        // The original reads the first entry unchecked.
        CIFFriendSlot* pSlot = m_listEmptySlots.front();
        SlotMap::iterator it = m_mapSlotById.find(pSlot->GetControlId() - CONTROL_FIRST_SLOT);
        m_pList->RemoveItem(pSlot);
        CGWnd::ScheduleWindowDelete(pSlot);
        m_mapSlotById.erase(it);
        m_listEmptySlots.pop_front();
    }
}

// 0x710230
void CIFFriend::SelectFriend(DWORD dwFriendId)
{
    if ( dwFriendId == m_dwSelectedFriendId )
        return;
    for ( SlotMap::iterator it = m_mapSlotByFriendId.begin(); it != m_mapSlotByFriendId.end(); ++it )
    {
        if ( it->first == m_dwSelectedFriendId )
            it->second->SetSelected(0);
        if ( it->first == dwFriendId )
            it->second->SetSelected(1);
    }
    m_dwSelectedFriendId = dwFriendId;
}

// 0x7102E0
CIFFriendSlot* CIFFriend::FindFriendSlot(DWORD dwFriendId)
{
    SlotMap::iterator it = m_mapSlotByFriendId.find(dwFriendId);
    if ( it == m_mapSlotByFriendId.end() )
        return NULL;
    return it->second;
}

// 0x710340
DWORD CIFFriend::FindFreeSlotId()
{
    DWORD dwLast = 0;
    bool bAny = false;
    for ( SlotMap::iterator it = m_mapSlotById.begin(); it != m_mapSlotById.end(); ++it )
    {
        if ( it->first - dwLast > 1 )
            return dwLast + 1;
        dwLast = it->first;
        bAny = true;
    }
    return bAny ? dwLast + 1 : 0;
}

// 0x7103C0
void CIFFriend::OnFriendSelected()
{
    SlotMap::iterator it = m_mapSlotById.find(CGWnd::GetMessageSenderControlId() - CONTROL_FIRST_SLOT);
    if ( it != m_mapSlotById.end() )
        SelectFriend(it->second->m_dwFriendId);
}

// 0x710540
void CIFFriend::AddFriendSlot(DWORD dwFriendId)
{
    SFriend* pFriend = g_charDependentData.FindFriend(dwFriendId);
    if ( !pFriend )
        return;
    const DWORD dwSlotId = FindFreeSlotId();
    // The original creates the friend rows under this window (the padding rows under the list).
    CIFFriendSlot* pSlot = CreateSlot(this, dwSlotId);
    const int nFriends = (int)m_mapSlotByFriendId.size();
    if ( nFriends >= VISIBLE_ROWS )
        m_pList->InsertItem(pSlot, INSERT_APPEND, 0);
    else
        m_pList->InsertItem(pSlot, INSERT_AT, nFriends);
    pSlot->SetFriend(pFriend->dwFriendId, pFriend->strName, pFriend->dwRefObjId, pFriend->byStatus);
    m_mapSlotById.insert(SlotMap::value_type(dwSlotId, pSlot));
    m_mapSlotByFriendId.insert(SlotMap::value_type(dwFriendId, pSlot));
    RemoveExcessEmptySlots();
    RefreshFriendCount();
}

// 0x710690
void CIFFriend::FillEmptySlots()
{
    const int nShown = m_pList->m_nItemCount;
    for ( int i = nShown; i < VISIBLE_ROWS; ++i )
    {
        const DWORD dwSlotId = FindFreeSlotId();
        CIFFriendSlot* pSlot = CreateSlot(m_pList, dwSlotId);
        m_pList->InsertItem(pSlot, INSERT_APPEND, 0);
        m_mapSlotById.insert(SlotMap::value_type(dwSlotId, pSlot));
        m_listEmptySlots.push_back(pSlot);
    }
}

// 0x710D10
void CIFFriend::SortFriends(char nMode)
{
    if ( nMode == -1 )
        nMode = (char)m_bySortMode;
    m_pList->ClearItemList();
    if ( !m_mapSlotByFriendId.empty() && !nMode )
    {
        // By name: the rows into the list in name order.
        LMap<LWString, CIFFriendSlot*>::Type mapByName;
        for ( SlotMap::iterator it = m_mapSlotByFriendId.begin(); it != m_mapSlotByFriendId.end(); ++it )
        {
            const LWString strName = g_charDependentData.FindFriend(it->first)->strName;
            mapByName.insert(LMap<LWString, CIFFriendSlot*>::Type::value_type(strName, it->second));
        }
        for ( LMap<LWString, CIFFriendSlot*>::Type::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
            m_pList->InsertItem(it->second, INSERT_SORTED, 0);
    }
    m_bySortMode = (BYTE)nMode;
}

// 0x710F70
void CIFFriend::OnSortSelected()
{
    const int nSender = CGWnd::GetMessageSenderId();
    for ( int i = 0; i < SORT_BUTTON_COUNT; ++i )
    {
        if ( nSender == (int)m_apSortButtons[i]->GetWindowId() )
        {
            SortFriends((char)i);
            return;
        }
    }
}

// 0x710FB0
void CIFFriend::PopulateFriends()
{
    m_pList->ClearItemList();
    LMap<DWORD, SFriend*>::Type mapFriends;
    g_charDependentData.CopyFriends(mapFriends);
    for ( LMap<DWORD, SFriend*>::Type::iterator it = mapFriends.begin(); it != mapFriends.end(); ++it )
        AddFriendSlot(it->first);
    SortFriends((char)m_bySortMode);
    FillEmptySlots();
    RefreshFriendCount();
}

// 0x7110F0
void CIFFriend::RefreshFriends()
{
    for ( SlotMap::iterator it = m_mapSlotById.begin(); it != m_mapSlotById.end(); ++it )
        CGWnd::DestroyWnd(it->second);
    m_mapSlotByFriendId.clear();
    m_mapSlotById.clear();
    m_listEmptySlots.clear();       // the padding rows are destroyed too (the original keeps them)
    m_dwSelectedFriendId = 0;
    PopulateFriends();
}
