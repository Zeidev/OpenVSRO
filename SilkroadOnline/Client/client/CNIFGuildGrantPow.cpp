#include "CNIFGuildGrantPow.h"
#include "CNIFGuildGrantPowSlot.h"
#include "CNIFGuildWnd.h"
#include "CNIFScrollBar.h"
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SGuildMember.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "MsgStreamBuffer.h"                    // CMsgStreamBuffer
#include "CGame.h"                              // BeginNetRequest / SendNetMessage
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <utility>                              // std::pair
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8690: "CNIFGuildGrantPow", sizeof 0x388, base CNIFWnd (registered at 0xD67870).
SGWndRuntimeClass g_CNIFGuildGrantPowRuntimeClass("CNIFGuildGrantPow", CNIFGuildGrantPow::CreateObject,
                                                  CNIFGuildGrantPow::DestroyObject, &g_CNIFWndRuntimeClass,
                                                  sizeof(CNIFGuildGrantPow), 0);

// 0xD91A14: the CNIFGuildGrantPow message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFGuildGrantPow, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildGrantPow::OnBindControls)   // 0x5A9AE0
    MSGMAP_ENTRY(0x1, 0x0, 151, 151, MSGSIG_V, CNIFGuildGrantPow::OnButtonClicked)               // 0x5AD250
    MSGMAP_ENTRY(0x1, 0x0, 152, 152, MSGSIG_V, CNIFGuildGrantPow::OnButtonClicked)               // 0x5AD250
    MSGMAP_ENTRY(0x2, 0x1, 97, 97, MSGSIG_V_MESSAGE_HWND, CNIFGuildGrantPow::OnScrollChanged)    // 0x5AC9B0
END_MSGMAP()

// 0x5ACBE0
CNIFGuildGrantPow::CNIFGuildGrantPow()   // : CNIFWnd() (0x46C3D0)
{
}

// 0x5AAF00: the containers free themselves; then ~CNIFWnd (0x46C690).
CNIFGuildGrantPow::~CNIFGuildGrantPow()
{
}

// 0x5ACDF0
CNIFGuildGrantPow* CNIFGuildGrantPow::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildGrantPow));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildGrantPow();
}

// 0x5A9A60
void CNIFGuildGrantPow::DestroyObject(CNIFGuildGrantPow* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildGrantPow();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5AAFE0)
void* CNIFGuildGrantPow::GetClassMetadataAddress()
{
    return &g_CNIFGuildGrantPowRuntimeClass;
}

// slot 1 (0x5AB000): the dword at record+0x0C (0xEE869C).
INT_PTR CNIFGuildGrantPow::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildGrantPowRuntimeClass.pParent;
}

// slot 3 (0x5A9AD0)
void* CNIFGuildGrantPow::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildGrantPowMessageMap;
}

// slot 36 (0x5AC9D0): only the low word of nDelta is tested.
int CNIFGuildGrantPow::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshRows();
    return 1;
}

// 0x5A9AE0
int CNIFGuildGrantPow::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    m_pScrollBar->SetPos(0);
    POINT ptAnchor;
    static_cast<CGWnd*>(static_cast<CNIFWnd*>(GetParent())->FindChildById(PARENT_CONTROL_ANCHOR))->GetPosition(&ptAnchor);
    MoveTo(ptAnchor.x, ptAnchor.y);
    SetVisible(0);
    return 0;
}

// 0x5AD250
void CNIFGuildGrantPow::OnButtonClicked()
{
    if ( CGWnd::GetMessageSenderControlId() == CONTROL_APPLY )
        SendChangedRights();
    SetVisible(0);
    static_cast<CNIFGuildWnd*>(GetParent()->GetParent())->ShowMemberButtons(1);
}

// 0x5AC9B0
void CNIFGuildGrantPow::OnScrollChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pScrollBar )
        RefreshRows();
}

// 0x5AC8D0: past the end of the member list the remaining rows are cleared.
void CNIFGuildGrantPow::RefreshRows()
{
    size_t nMember = (size_t)m_pScrollBar->GetPos();
    for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nMember )
    {
        if ( nMember < m_vecMemberIds.size() )
            m_vecSlots.at(nRow)->SetMember(m_vecMemberIds.at(nMember));
        else
            m_vecSlots.at(nRow)->SetMember(0);
    }
}

// 0x5AD140
void CNIFGuildGrantPow::RegisterSlot(CNIFGuildGrantPowSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFGuildGrantPowSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5AC000
void CNIFGuildGrantPow::SetRowsEditable(BYTE bEditable)
{
    for ( size_t i = 0; i < m_vecSlots.size(); ++i )
        m_vecSlots[i]->m_bEditable = bEditable;
}

// 0x5ABF90
BYTE CNIFGuildGrantPow::CountCheckedEntries()
{
    BYTE byCount = 0;
    for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
    {
        if ( g_charDependentData.FindGuildMember(m_vecMemberIds[i])->dwGrantRights & RIGHT_LIMITED )
            ++byCount;
    }
    return byCount;
}

// 0x5AB0F0
void CNIFGuildGrantPow::ShowPageCounterText(BYTE byCount)
{
    wchar_t szText[128];
    swprintf_s(szText, 128, g_TextStringManager.GetText(L"UIIT_MSG_GUILD_UNION_CHAT_TOOLTIP")->c_str(),
               byCount + 1, (int)MAX_LIMITED_HOLDERS);
    const LWString strText(szText);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COUNTER))->AddStyle(STYLE_TOOLTIP);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COUNTER))->SetTooltipText(&strText);
}

// 0x5AC060
DWORD CNIFGuildGrantPow::GetStoredFlagsForId(DWORD dwMemberId)
{
    for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
    {
        if ( m_vecMemberIds[i] == dwMemberId )
            return m_vecRights.at(i);
    }
    return 0;
}

// 0x5AC0E0
void CNIFGuildGrantPow::SetStoredFlagsForId(DWORD dwMemberId, DWORD dwRights)
{
    for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
    {
        if ( m_vecMemberIds[i] == dwMemberId )
        {
            m_vecRights.at(i) = dwRights;
            return;
        }
    }
}

// 0x5AD320
void CNIFGuildGrantPow::RebuildEntryList(const LVector<DWORD>::Type& vecMemberIds)
{
    const LVector<DWORD>::Type vecIds(vecMemberIds);
    m_vecMemberIds.clear();

    LMultiMap<LWString, DWORD>::Type mapByName;
    for ( size_t i = 0; i < vecIds.size(); ++i )
    {
        const DWORD dwMemberId = vecIds[i];
        const LWString& strName = g_charDependentData.FindGuildMember(dwMemberId)->strName;
        if ( !g_charDependentData.IsGuildMaster(strName) )
            mapByName.insert(LMultiMap<LWString, DWORD>::Type::value_type(strName, dwMemberId));
    }
    for ( LMultiMap<LWString, DWORD>::Type::iterator it = mapByName.begin(); it != mapByName.end(); ++it )
        m_vecMemberIds.push_back(it->second);

    m_vecRights.clear();
    for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
        m_vecRights.push_back(g_charDependentData.FindGuildMember(m_vecMemberIds[i])->dwGrantRights);

    const int nOverflow = (int)m_vecMemberIds.size() - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
    RefreshRows();
    ShowPageCounterText(CountCheckedEntries());
}

// 0x5ACE60
void CNIFGuildGrantPow::SendChangedRights()
{
    typedef std::pair<DWORD, DWORD> SRightsChange;   // member id, edited rights
    LVector<SRightsChange>::Type vecChanged;
    for ( size_t i = 0; i < m_vecMemberIds.size(); ++i )
    {
        const DWORD dwMemberId = m_vecMemberIds[i];
        const SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
        if ( m_vecRights.at(i) != pMember->dwGrantRights )
            vecChanged.push_back(SRightsChange(dwMemberId, m_vecRights.at(i)));
    }
    if ( vecChanged.empty() || !BeginNetRequest(OPCODE_GRANT_RIGHTS, FALSE) )
        return;

    CMsgStreamBuffer msg((WORD)OPCODE_GRANT_RIGHTS);
    BYTE byCount = (BYTE)vecChanged.size();
    msg.WriteBytes(&byCount, 1);
    for ( size_t i = 0; i < vecChanged.size(); ++i )
    {
        msg.WriteBytes(&vecChanged[i].first, 4);
        msg.WriteBytes(&vecChanged[i].second, 4);
    }
    SendNetMessage(&msg);
}
