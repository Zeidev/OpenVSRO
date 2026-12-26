#include "CNIFMultiLetter.h"
#include "CNIFMultiLetterSlot.h"
#include "CNIFScrollBar.h"
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SGuildMember.h"
#include "SAllianceGuild.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE88B0: "CNIFMultiLetter", sizeof 0x394, base CNIFWnd (registered at 0xD686B0).
SGWndRuntimeClass g_CNIFMultiLetterRuntimeClass("CNIFMultiLetter", CNIFMultiLetter::CreateObject,
                                                CNIFMultiLetter::DestroyObject, &g_CNIFWndRuntimeClass,
                                                sizeof(CNIFMultiLetter), 0);

// 0xD94244: the CNIFMultiLetter message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFMultiLetter, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFMultiLetter::OnBindControls)    // 0x5C9080
    MSGMAP_ENTRY(0x2, 0x1, 117, 117, MSGSIG_V_MESSAGE_HWND, CNIFMultiLetter::OnScrollChanged)   // 0x5CB5B0
    MSGMAP_ENTRY(0x1, 0x0, 115, 115, MSGSIG_V, CNIFMultiLetter::ToggleSelectAll)                // 0x5CB620
END_MSGMAP()

// 0x5CBB50
CNIFMultiLetter::CNIFMultiLetter()   // : CNIFWnd() (0x46C3D0)
    : m_byListKind(LIST_GUILD_MEMBERS),
      m_bSelectAll(0)
{
}

// 0x5CB280: the containers free themselves; then ~CNIFWnd (0x46C690).
CNIFMultiLetter::~CNIFMultiLetter()
{
}

// 0x5CBDA0
CNIFMultiLetter* CNIFMultiLetter::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFMultiLetter));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFMultiLetter();
}

// 0x5C9030
void CNIFMultiLetter::DestroyObject(CNIFMultiLetter* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFMultiLetter();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5CB340)
void* CNIFMultiLetter::GetClassMetadataAddress()
{
    return &g_CNIFMultiLetterRuntimeClass;
}

// slot 1 (0x5CB360): the dword at record+0x0C (0xEE88BC).
INT_PTR CNIFMultiLetter::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFMultiLetterRuntimeClass.pParent;
}

// slot 3 (0x5C9070)
void* CNIFMultiLetter::GetSharedDispatchMetadata()
{
    return &g_CNIFMultiLetterMessageMap;
}

// slot 36 (0x5CB5D0): only the low word of nDelta is tested; no wheel movement still refreshes.
int CNIFMultiLetter::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScrollBar->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScrollBar->ScrollForward(0);
    RefreshVisibleSlots();
    return 1;
}

// 0x5C9080
int CNIFMultiLetter::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pScrollBar = static_cast<CNIFScrollBar*>(FindChildById(CONTROL_SCROLL_BAR));
    m_pScrollBar->SetPos(0);
    POINT ptParent;
    GetParent()->GetPosition(&ptParent);
    MoveToAlias(ptParent.x + 17, ptParent.y + 32);
    SetVisible(0);
    return 0;
}

// 0x5CB5B0
void CNIFMultiLetter::OnScrollChanged(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( m_pScrollBar )
        RefreshVisibleSlots();
}

// 0x5CB620
void CNIFMultiLetter::ToggleSelectAll()
{
    m_bSelectAll = !m_bSelectAll;
    for ( size_t i = 0; i < m_vecRecipients.size(); ++i )
        m_vecRecipients[i].bSelected = m_bSelectAll;
    RefreshVisibleSlots();
}

// 0x5CB370: rows past the end of the recipients are cleared (id 0).
void CNIFMultiLetter::RefreshVisibleSlots()
{
    size_t nRecipient = (size_t)m_pScrollBar->m_nPos;
    if ( m_byListKind == LIST_GUILD_MEMBERS )
    {
        for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nRecipient )
        {
            if ( nRecipient < m_vecRecipients.size() )
            {
                const SMultiLetterRecipient& recipient = m_vecRecipients[nRecipient];
                m_vecSlots.at(nRow)->SetGuildMember(recipient.dwId, recipient.bSelected);
            }
            else
            {
                m_vecSlots.at(nRow)->SetGuildMember(0, 0);
            }
        }
    }
    else if ( m_byListKind == LIST_ALLIANCE_GUILDS )
    {
        for ( size_t nRow = 0; nRow < m_vecSlots.size(); ++nRow, ++nRecipient )
        {
            if ( nRecipient < m_vecRecipients.size() )
            {
                const SMultiLetterRecipient& recipient = m_vecRecipients[nRecipient];
                m_vecSlots.at(nRow)->SetAllianceGuild(recipient.dwId, recipient.bSelected);
            }
            else
            {
                m_vecSlots.at(nRow)->SetAllianceGuild(0, 0);
            }
        }
    }
}

// 0x5CB540
void CNIFMultiLetter::SetRecipientSelected(DWORD dwId, unsigned char bSelected)
{
    for ( size_t i = 0; i < m_vecRecipients.size(); ++i )
    {
        if ( m_vecRecipients[i].dwId == dwId )
        {
            m_vecRecipients.at(i).bSelected = bSelected;
            return;
        }
    }
}

// 0x5CBF10
void CNIFMultiLetter::RegisterSlot(CNIFMultiLetterSlot* pSlot)
{
    m_listSlots.push_front(pSlot);
    m_vecSlots.clear();
    for ( LList<CNIFMultiLetterSlot*>::Type::iterator it = m_listSlots.begin(); it != m_listSlots.end(); ++it )
        m_vecSlots.push_back(*it);
}

// 0x5CC1E0
void CNIFMultiLetter::SetListMode(BYTE byListKind)
{
    m_byListKind = byListKind;
    m_vecRecipients.clear();

    if ( byListKind == LIST_GUILD_MEMBERS )
    {
        static_cast<CNIFWnd*>(FindChildById(CONTROL_CAPTION))
            ->SetText(g_TextStringManager.GetText(L"UIIT_MSG_LETTERERR_GUILD")->c_str());
        LMap<DWORD, SGuildMember*>::Type mapMembers;
        g_charDependentData.CopyGuildMembers(mapMembers);
        for ( LMap<DWORD, SGuildMember*>::Type::iterator it = mapMembers.begin(); it != mapMembers.end(); ++it )
        {
            SMultiLetterRecipient recipient = { it->second->dwMemberId, 0 };
            m_vecRecipients.push_back(recipient);
        }
    }
    else if ( byListKind == LIST_ALLIANCE_GUILDS )
    {
        static_cast<CNIFWnd*>(FindChildById(CONTROL_CAPTION))
            ->SetText(g_TextStringManager.GetText(L"UIIT_STT_GUILD_RESPECT_ALLY_NAME")->c_str());
        LMap<DWORD, SAllianceGuild*>::Type& mapAlliance = g_charDependentData.GetGuild()->mapAllianceGuilds;
        for ( LMap<DWORD, SAllianceGuild*>::Type::iterator it = mapAlliance.begin(); it != mapAlliance.end(); ++it )
        {
            SMultiLetterRecipient recipient = { it->second->dwGuildId, 0 };
            m_vecRecipients.push_back(recipient);
        }
    }

    const int nOverflow = (int)m_vecRecipients.size() - (int)m_vecSlots.size();
    m_pScrollBar->SetRange(0, nOverflow > 0 ? nOverflow : 0, 1);
    RefreshVisibleSlots();
}

// 0x5CC0A0
LVector<LWString>::Type* CNIFMultiLetter::CollectSelectedNames(BYTE byNameKind)
{
    m_vecSelectedNames.clear();
    for ( size_t i = 0; i < m_vecRecipients.size(); ++i )
    {
        const SMultiLetterRecipient& recipient = m_vecRecipients[i];
        if ( !recipient.bSelected )
            continue;
        if ( byNameKind == NAMES_GUILD_MEMBERS )
            m_vecSelectedNames.push_back(g_charDependentData.FindGuildMember(recipient.dwId)->strName);
        else if ( byNameKind == NAMES_ALLIANCE_MASTERS )
            m_vecSelectedNames.push_back(g_charDependentData.FindAllianceGuild(recipient.dwId)->strMasterName);
    }
    return &m_vecSelectedNames;
}

// 0x5CC1A0
int CNIFMultiLetter::CountSelectedNames(BYTE byNameKind)
{
    return (int)CollectSelectedNames(byNameKind)->size();
}
