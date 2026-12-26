#include "CNIFFriendWnd.h"
#include "CIFChatViewer.h"
#include "CNIFFriendSlot.h"
#include "CNIFStatic.h"
#include "CNIFScrollBar.h"
#include "CIFMessageBox.h"                      // GetParam / SetParam, g_CIFMessageBoxRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFChatViewer.h"                      // the whisper prefix (OnWhisperClicked)
#include "CCharacterDependentData.h"            // g_charDependentData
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
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8650: "CNIFFriendWnd", sizeof 0x7E0, base CNIFFrame (registered at 0xD676D0).
SGWndRuntimeClass g_CNIFFriendWndRuntimeClass("CNIFFriendWnd", CNIFFriendWnd::CreateObject,
                                              CNIFFriendWnd::DestroyObject, &g_CNIFFrameRuntimeClass,
                                              sizeof(CNIFFriendWnd), 0);

// 0xD9174C: the CNIFFriendWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFFriendWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFFriendWnd::OnBindControls)         // 0x5A9A00
    MSGMAP_ENTRY(0x1, 0x0, 39, 39, MSGSIG_V, CNIFFriendWnd::OnWhisperClicked)                      // 0x5A6350
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CNIFFriendWnd::OnAddFriendClicked)                    // 0x5A7570
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CNIFFriendWnd::OnDeleteFriendClicked)                 // 0x5A76C0
    MSGMAP_ENTRY(0x1, 0x0, 62, 62, MSGSIG_V, CNIFFriendWnd::OnSortByNameClicked)                   // 0x5A99F0
    MSGMAP_ENTRY(0x2, 0x1, 338, 338, MSGSIG_V_MESSAGE_HWND, CNIFFriendWnd::OnScrollChanged)        // 0x5A8DC0
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFFriendWnd::OnAddFriendBoxResult)   // 0x5A7840
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFFriendWnd::OnSimpleMsgBoxResult)   // 0x5A87C0
END_MSGMAP()

// 0x00EF1BC0: the CICUser runtime-class record.
extern SGWndRuntimeClass g_CICUserRuntimeClass;

namespace
{
    const char* const kPlainBarTexture    = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const kSelectedBarTexture = "interface\\ifcommon\\com_bar01select_Left.ddj";

    // 0x504F20 (STypeID::IsTypeId_1_2_3, thiscall on the record's type word): a COS (bionic 1 / 2 / 3).
    bool IsCosRecord(const SCharacterRecord* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 2 && pRecord->GetTID3() == 3;
    }
}

// 0x5A8FC0
CNIFFriendWnd::CNIFFriendWnd()   // : CNIFFrame() (0x473600)
    : m_pAddFriendBox(NULL),
      m_pScrollBar(NULL),
      m_dwSelectedFriendId(0),
      m_bySortMode(0)
{
}

// 0x5A73A0: the containers free themselves; then ~CNIFFrame (0x473650).
CNIFFriendWnd::~CNIFFriendWnd()
{
}

// 0x5A9190
CNIFFriendWnd* CNIFFriendWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFFriendWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFFriendWnd();
}

// 0x5A62B0
void CNIFFriendWnd::DestroyObject(CNIFFriendWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFFriendWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A7480)
void* CNIFFriendWnd::GetClassMetadataAddress()
{
    return &g_CNIFFriendWndRuntimeClass;
}

// slot 1 (0x5A74A0): the dword at record+0x0C (0xEE865C).
INT_PTR CNIFFriendWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFFriendWndRuntimeClass.pParent;
}

// slot 3 (0x5A62F0)
void* CNIFFriendWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFFriendWndMessageMap;
}

// slot 23 (0x5A9A40): the base call is CNIFWnd::SetVisible (0x46D760).
int CNIFFriendWnd::SetVisible(unsigned char bVisible)
{
    if ( bVisible )
        RebuildFriendList();
    return CNIFFrame::SetVisible(bVisible);
}

// slot 36 (0x5A8830): only the low word of nDelta is tested.
int CNIFFriendWnd::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshVisibleFriends();
    SelectFriend(m_dwSelectedFriendId);
    return 1;
}

// 0x5A9A00
int CNIFFriendWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_bConsumeMouse = TRUE;
    m_pCount        = static_cast<CNIFStatic*>(FindChildById(CONTROL_COUNT));
    m_pScrollBar    = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    RebuildFriendList();
    return 0;
}

// 0x5A7570: the preset is the selected object's name when it is a user other than us; for another
// object with a COS record and a rider, the rider's name; else empty. Nothing while the box is open.
void CNIFFriendWnd::OnAddFriendClicked()
{
    if ( m_pAddFriendBox )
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
    ShowAddFriendBox(strName);
}

// 0x5A76C0: "UIIT_MSG_FRIEND_IDDELET" with the friend's name in a confirmation box of kind 1 owned by
// this window; the box carries type 82 and the friend id. The original's receiver is GetParent()
// (0xB8F4F0); the text is set afterwards.
void CNIFFriendWnd::OnDeleteFriendClicked()
{
    const DWORD dwFriendId = m_dwSelectedFriendId;
    if ( !dwFriendId )
        return;

    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(GetParent(), LWString(L""),
                                                           LWString(L"UIIT_STT_CONFIRM_BOX"), 1, this);
    SFriend* pFriend = g_charDependentData.FindFriend(dwFriendId);
    if ( !pBox || !pFriend )
        return;

    wchar_t szText[128];
    swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_FRIEND_IDDELET")->c_str(),
               pFriend->strName.c_str());
    pBox->SetMessageText(LWString(szText), (DWORD)-1, 1);
    pBox->SetParam("type", MSGBOX_KIND_DELETE_FRIEND);
    pBox->SetParam("del_friend_id", dwFriendId);
}

// 0x5A7840: the type is read from the open box, the name from the box that sent the result.
int CNIFFriendWnd::OnAddFriendBoxResult(CIFMessageBox* pBox, int nResult)
{
    if ( m_pAddFriendBox->GetParam("type") == MSGBOX_KIND_ADD_FRIEND && nResult == 1 )
    {
        // The "string" parameter holds the address of the typed name.
        const LWString strName(reinterpret_cast<const wchar_t*>(pBox->GetParam("string")));
        if ( !strName.empty() && strName != g_pLocalPlayer->GetCharName() )
            g_InterfaceNetSender.SendFriendRequest(&strName);
    }
    DestroyAddFriendBox();
    return 1;
}

// 0x5A87C0
int CNIFFriendWnd::OnSimpleMsgBoxResult(DWORD wParam, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox((BYTE)wParam));
    if ( pBox )
    {
        if ( pBox->GetParam("type") == MSGBOX_KIND_DELETE_FRIEND && nResult == 1 )
        {
            g_InterfaceNetSender.SendDeleteFriend((DWORD)pBox->GetParam("del_friend_id"));
            SelectFriend(0);
        }
        g_pCGInterface->CloseSimpleMsgBox((BYTE)wParam);
    }
    return 1;
}

// 0x5A6320
void CNIFFriendWnd::DestroyAddFriendBox()
{
    if ( m_pAddFriendBox )
    {
        CGWnd::ScheduleWindowDelete(m_pAddFriendBox);
        m_pAddFriendBox = NULL;
    }
}

// 0x5A7160: a 306 x 151 CIFMessageBox (control 81) under this window's parent, centred, on top,
// notifying this window.
void CNIFFriendWnd::ShowAddFriendBox(LWString strName)
{
    DestroyAddFriendBox();
    RECT rcBox = { 0, 0, 306, 151 };
    m_pAddFriendBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(GetParent(), &g_CIFMessageBoxRuntimeClass, &rcBox, MSGBOX_KIND_ADD_FRIEND, 0));
    m_pAddFriendBox->SwitchBoxType(4);
    m_pAddFriendBox->SetInputBoxLayout(4);
    m_pAddFriendBox->SetVisible(1);
    m_pAddFriendBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pAddFriendBox, 0);
    m_pAddFriendBox->RequestTailReorder();
    m_pAddFriendBox->SetInputText(strName);
    m_pAddFriendBox->SetParam("type", MSGBOX_KIND_ADD_FRIEND);
    m_pAddFriendBox->AddToTopLevelList();
}

// 0x5A8700
void CNIFFriendWnd::SelectFriend(DWORD dwFriendId)
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        CNIFFriendSlot* pSlot = m_vecSlots[i];
        if ( dwFriendId && pSlot->GetFriendId() == dwFriendId )
            pSlot->SetPrimaryTextureName(LString(kSelectedBarTexture), 0, 0);
        else
            pSlot->SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    }
    m_dwSelectedFriendId = dwFriendId;
}

// 0x5A92B0
void CNIFFriendWnd::RegisterFriendSlot(CNIFFriendSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFFriendSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5A86A0
void CNIFFriendWnd::RefreshFriendRow(DWORD dwFriendId)
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
    {
        if ( m_vecSlots[i]->GetFriendId() == dwFriendId )
        {
            m_vecSlots[i]->SetFriend(dwFriendId);
            return;
        }
    }
}

// 0x5A85C0: past the end of the friend list the remaining rows are cleared. The bound tested is
// m_vecFriendIds' size, the id read is m_vecSortedFriendIds' (the same length after SortFriends).
void CNIFFriendWnd::RefreshVisibleFriends()
{
    size_t nFriend = (size_t)m_pScrollBar->m_nPos;
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nFriend )
    {
        if ( nFriend < m_vecFriendIds.size() )
            m_vecSlots.at(nRow)->SetFriend(m_vecSortedFriendIds.at(nFriend));
        else
            m_vecSlots.at(nRow)->SetFriend(0);
    }
}

// 0x5A94F0
void CNIFFriendWnd::SortFriends(BYTE bySortMode)
{
    m_vecSortedFriendIds.clear();
    if ( bySortMode == SORT_BY_NAME )
    {
        LMultiMap<LWString, DWORD>::Type mapByName;
        for ( size_t i = 0; i < m_vecFriendIds.size(); ++i )
        {
            const DWORD dwFriendId = m_vecFriendIds[i];
            mapByName.insert(LMultiMap<LWString, DWORD>::Type::value_type(
                g_charDependentData.FindFriend(dwFriendId)->strName, dwFriendId));
        }
        for ( LMultiMap<LWString, DWORD>::Type::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
            m_vecSortedFriendIds.push_back(it->second);
    }
    else
    {
        m_vecSortedFriendIds = m_vecFriendIds;
    }
    m_bySortMode = bySortMode;
    RefreshVisibleFriends();
    SelectFriend(m_dwSelectedFriendId);
}

// 0x5A97B0
void CNIFFriendWnd::RebuildFriendList()
{
    // Not bound yet (the community window activates the friend tab from its own OnBindControls,
    // before this window's CMD_LAYOUT_LOADED arrives); OnBindControls rebuilds the list.
    if ( !m_pScrollBar )   // the ctor clears it (m_pCount is not initialised)
        return;
    LMap<DWORD, SFriend*>::Type mapFriends;
    g_charDependentData.CopyFriends(mapFriends);
    m_vecFriendIds.clear();
    for ( LMap<DWORD, SFriend*>::Type::iterator it = mapFriends.begin(); it != mapFriends.end(); ++it )
        m_vecFriendIds.push_back(it->first);
    SortFriends(m_bySortMode);

    const int nOverflow = (int)m_vecFriendIds.size() - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
    m_pCount->SetTextFormatted(L": %d / %d", (int)m_vecFriendIds.size(), (int)MAX_FRIENDS);
}

// 0x5A6350
void CNIFFriendWnd::OnWhisperClicked()
{
    if ( !m_dwSelectedFriendId )
        return;
    SFriend* pFriend = g_charDependentData.FindFriend(m_dwSelectedFriendId);
    if ( !pFriend )
        return;
    // inline 0x777D10: the chat viewer takes the whisper target.
    static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer())->SetWhisperPrefix(&pFriend->strName);
    static_cast<CIFChatViewer*>(g_pCGInterface->GetChatViewer())->FocusInput();
}

// 0x5A99F0
void CNIFFriendWnd::OnSortByNameClicked()
{
    SortFriends(1);
}

// 0x5A8DC0
void CNIFFriendWnd::OnScrollChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( !m_pScrollBar )
        return;
    RefreshVisibleFriends();
    SelectFriend(m_dwSelectedFriendId);
}
