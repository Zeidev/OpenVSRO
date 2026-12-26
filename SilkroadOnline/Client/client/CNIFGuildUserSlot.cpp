#include "CNIFGuildUserSlot.h"
#include "CNIFGuildWnd.h"
#include "CNIFStatic.h"
#include "CNGFontTexture.h"
#include "CCharacterDependentData.h"            // g_charDependentData, GetKindredIconPath
#include "SGuildMember.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8770 (registered at 0xD67F60): "CNIFGuildUserSlot", sizeof 0x504, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFGuildUserSlotRuntimeClass("CNIFGuildUserSlot", CNIFGuildUserSlot::CreateObject,
                                                  CNIFGuildUserSlot::DestroyObject, &g_CNIFBarWndRuntimeClass,
                                                  sizeof(CNIFGuildUserSlot), 0);

// 0xD92358: the CNIFGuildUserSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB2968): one handler,
// OnBindControls (0x5B9870), stored by the dynamic initializer 0xD67F70; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFGuildUserSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildUserSlot::OnBindControls)   // 0x5B9870
END_MSGMAP()

namespace
{
    // The controls of the six columns, in m_apColumn order; column 1 (control 231) stays visible.
    const int kColumnControl[CNIFGuildUserSlot::COLUMN_COUNT] = { 64, 231, 68, 69, 70, 71 };
    const int kAlwaysVisibleColumn = 1;

    const char* const kPlainBarTexture    = "interface\\ifcommon\\com_bar01_Left.ddj";
    const char* const kSelectedBarTexture = "interface\\ifcommon\\com_bar01select_Left.ddj";
    const char* const kOnlineTexture      = "interface\\guild\\gil_contact_on.ddj";
    const char* const kOfflineTexture     = "interface\\guild\\gil_contact_off.ddj";

    // The text colours of the four text columns: the guild master's gold, the others' white, each
    // with its disabled-state (offline) colour.
    const DWORD kMasterColor         = 0xFFFFB541;
    const DWORD kMasterOfflineColor  = 0xFFA17233;
    const DWORD kMemberColor         = 0xFFFFFFFF;
    const DWORD kMemberOfflineColor  = 0xFF808080;

    // SGuildMember::byStatus.
    enum { MEMBER_ONLINE = 0, MEMBER_OFFLINE = 1 };
    // SGuildMember::byPosition.
    enum { POSITION_MASTER = 0, POSITION_STAFF = 5, POSITION_MEMBER = 10 };
}

// 0x5B3D70
CNIFGuildUserSlot::CNIFGuildUserSlot()   // : CNIFBarWnd() (0x472480)
    : m_dwMemberId(0)
    , m_bSelected(0)
{
    // m_apColumn is set by OnBindControls.
}

// (0x5B3DB0; scalar deleting 0x5B4660, CNIFTextBoard thunk 0x5B4480)
CNIFGuildUserSlot::~CNIFGuildUserSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x5B44B0
CNIFGuildUserSlot* CNIFGuildUserSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildUserSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildUserSlot();
}

// 0x5B3AC0
void CNIFGuildUserSlot::DestroyObject(CNIFGuildUserSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildUserSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5B3DA0)
void* CNIFGuildUserSlot::GetClassMetadataAddress()
{
    return &g_CNIFGuildUserSlotRuntimeClass;
}

// slot 1 (0x5B44A0): the dword at record+0x0C.
INT_PTR CNIFGuildUserSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildUserSlotRuntimeClass.pParent;
}

// slot 3 (0x5B3D60)
void* CNIFGuildUserSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildUserSlotMessageMap;
}

// slot 17 (0x5B8790)
char CNIFGuildUserSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_dwMemberId )
        static_cast<CNIFGuildWnd*>(GetParent()->GetParent())->SelectGuildUser(m_dwMemberId);
    return 1;
}

// 0x5B9870
int CNIFGuildUserSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    for ( int nColumn = 0; nColumn < COLUMN_COUNT; ++nColumn )
        m_apColumn[nColumn] = static_cast<CNIFStatic*>(FindChildById(kColumnControl[nColumn]));
    for ( int nColumn = 0; nColumn < COLUMN_COUNT; ++nColumn )
    {
        if ( nColumn != kAlwaysVisibleColumn )
            m_apColumn[nColumn]->SetVisible(0);
    }
    static_cast<CNIFGuildWnd*>(GetParent()->GetParent())->RegisterUserSlot(this);
    return 0;
}

// 0x5B4A00
void CNIFGuildUserSlot::ShowNameColumn(BYTE byNameColumn)
{
    const SGuildMember* pMember = g_charDependentData.FindGuildMember(m_dwMemberId);
    if ( !pMember )
        return;
    const LWString* pText;
    if ( byNameColumn == CNIFGuildWnd::NAME_COLUMN_NAME )
        pText = &pMember->strName;
    else if ( byNameColumn == CNIFGuildWnd::NAME_COLUMN_NICKNAME )
        pText = &pMember->strNickName;
    else if ( byNameColumn == CNIFGuildWnd::NAME_COLUMN_FORTRESS_TITLE )
        pText = &pMember->strSiegeAuthority;
    else
        return;
    m_apColumn[COLUMN_NAME]->SetText(pText->c_str());
}

// 0x5B6B40
void CNIFGuildUserSlot::SetMember(DWORD dwMemberId, BYTE byNameColumn)
{
    m_dwMemberId = dwMemberId;
    if ( !dwMemberId )
    {
        m_apColumn[COLUMN_STATUS_ICON]->SetVisible(0);
        m_apColumn[COLUMN_NAME]->SetVisible(0);
        m_apColumn[COLUMN_LEVEL]->SetVisible(0);
        m_apColumn[COLUMN_POSITION]->SetVisible(0);
        m_apColumn[COLUMN_POINTS]->SetVisible(0);
        m_apColumn[COLUMN_KINDRED_ICON]->SetVisible(0);
        SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
        return;
    }

    const SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
    const bool  bMaster        = (pMember->byPosition == POSITION_MASTER);
    const DWORD dwColor        = bMaster ? kMasterColor : kMemberColor;
    const DWORD dwOfflineColor = bMaster ? kMasterOfflineColor : kMemberOfflineColor;
    m_apColumn[COLUMN_NAME]->m_font.SetColorSlot(CNGFontTexture::SLOT_ALL, dwColor);
    m_apColumn[COLUMN_LEVEL]->m_font.SetColorSlot(CNGFontTexture::SLOT_ALL, dwColor);
    m_apColumn[COLUMN_POINTS]->m_font.SetColorSlot(CNGFontTexture::SLOT_ALL, dwColor);
    m_apColumn[COLUMN_POSITION]->m_font.SetColorSlot(CNGFontTexture::SLOT_ALL, dwColor);
    m_apColumn[COLUMN_NAME]->m_font.SetColorSlot(CNGFontTexture::SLOT_DISABLED, dwOfflineColor);
    m_apColumn[COLUMN_LEVEL]->m_font.SetColorSlot(CNGFontTexture::SLOT_DISABLED, dwOfflineColor);
    m_apColumn[COLUMN_POSITION]->m_font.SetColorSlot(CNGFontTexture::SLOT_DISABLED, dwOfflineColor);
    m_apColumn[COLUMN_POINTS]->m_font.SetColorSlot(CNGFontTexture::SLOT_DISABLED, dwOfflineColor);

    // Online the text columns take their normal state, offline the disabled one; another status
    // changes neither the icon nor the state.
    int nTextState = -1;
    if ( pMember->byStatus == MEMBER_ONLINE )
    {
        m_apColumn[COLUMN_STATUS_ICON]->SetPrimaryTextureName(LString(kOnlineTexture), 0, 0);
        nTextState = CNGFontTexture::SLOT_NORMAL;
    }
    else if ( pMember->byStatus == MEMBER_OFFLINE )
    {
        m_apColumn[COLUMN_STATUS_ICON]->SetPrimaryTextureName(LString(kOfflineTexture), 0, 0);
        nTextState = CNGFontTexture::SLOT_DISABLED;
    }
    if ( nTextState >= 0 )
    {
        m_apColumn[COLUMN_NAME]->m_font.SelectState(nTextState);
        m_apColumn[COLUMN_LEVEL]->m_font.SelectState(nTextState);
        m_apColumn[COLUMN_POINTS]->m_font.SelectState(nTextState);
        m_apColumn[COLUMN_POSITION]->m_font.SelectState(nTextState);
    }

    LString strKindredIcon;
    CCharacterData* pCharacter = g_GlobalDataManager.FindCharacterDataOnDemand(pMember->dwRefObjId);
    if ( pCharacter )
        strKindredIcon = GetKindredIconPath(pCharacter->GetRecord()->byCountry, 1);
    m_apColumn[COLUMN_KINDRED_ICON]->SetVisible(1);
    m_apColumn[COLUMN_KINDRED_ICON]->SetPrimaryTextureName(strKindredIcon, 0, 0);

    ShowNameColumn(byNameColumn);
    m_apColumn[COLUMN_LEVEL]->SetTextFormatted(L"%d", pMember->byLevel);
    const wchar_t* pszPositionKey = NULL;
    if ( pMember->byPosition == POSITION_MASTER )
        pszPositionKey = L"UIIT_STT_LEADER";
    else if ( pMember->byPosition == POSITION_STAFF )
        pszPositionKey = L"UIIT_STT_GUILD_STAFF";
    else if ( pMember->byPosition == POSITION_MEMBER )
        pszPositionKey = L"UIIT_STT_GUILDSMAN";
    if ( pszPositionKey )
        m_apColumn[COLUMN_POSITION]->SetText(g_TextStringManager.GetText(pszPositionKey)->c_str());
    m_apColumn[COLUMN_POINTS]->SetTextFormatted(L"%d", pMember->dw28);

    m_apColumn[COLUMN_STATUS_ICON]->SetVisible(1);
    m_apColumn[COLUMN_NAME]->SetVisible(1);
    m_apColumn[COLUMN_LEVEL]->SetVisible(1);
    m_apColumn[COLUMN_POSITION]->SetVisible(1);
    m_apColumn[COLUMN_POINTS]->SetVisible(1);
    m_apColumn[COLUMN_KINDRED_ICON]->SetVisible(1);
}

// 0x5B7090
void CNIFGuildUserSlot::SetSelected(DWORD dwSelectedId)
{
    if ( dwSelectedId && m_dwMemberId == dwSelectedId )
    {
        m_bSelected = 1;
        SetPrimaryTextureName(LString(kSelectedBarTexture), 0, 0);
    }
    else
    {
        m_bSelected = 0;
        SetPrimaryTextureName(LString(kPlainBarTexture), 0, 0);
    }
}
