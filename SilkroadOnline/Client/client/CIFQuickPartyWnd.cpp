#include "CIFQuickPartyWnd.h"
#include "CIFQuickPartySlot.h"
#include "CIFButton.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CIGIDObject.h"                        // GetGidObject / GetGidObjectByName / GetGidByName
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SPartyInfo.h"
#include "SPartyMember.h"
#include "CGame.h"                              // g_Game, GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "WStringFromQuotedLine.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include "NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)
#include "WStringFormat.h"               // FormatWString (0x653A20)

// --- runtime-class record ---
// 0x00EEAE30: "CIFQuickPartyWnd", sizeof 0x388, base CIFWnd (deleter 0x6D95C0, factory 0x6DB220).
SGWndRuntimeClass g_CIFQuickPartyWndRuntimeClass("CIFQuickPartyWnd", CIFQuickPartyWnd::CreateObject,
                                                 CIFQuickPartyWnd::DestroyObject, &g_CIFWndRuntimeClass,
                                                 sizeof(CIFQuickPartyWnd), 0);

// 0xDA961C: the CIFQuickPartyWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFQuickPartyWnd, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFQuickPartyWnd::OnLockButton)   // 0x6DA9D0
END_MSGMAP()

// --- unported callees ---

// 0x6DA060 / 0x6D9F90 / 0x6D9F10 / 0x6DAD70 / 0x6DAC70: the checked-iterator failures, insert and
// reserve of the slot vector (library).

namespace
{
    const char* const s_szSourceFile  = "IFQuickPartyWnd.cpp";
    const char* const s_szSlotFrame   = "interface\\ifcommon\\window_all.ddj";
    const char* const s_szLockPicture   = "interface\\ifcommon\\quickparty_move_lock.ddj";
    const char* const s_szUnlockPicture = "interface\\ifcommon\\quickparty_move_unlock.ddj";

    const DWORD STYLE_TOOLTIP_HOVER = 0x80;
    const int   SLOT_RESERVE        = 7;        // one slot per other member of a full party
    const int   LOCK_BUTTON_SIZE    = 20;
    const int   LOCK_BUTTON_LIFT    = 7;        // the button sits above the bar's top edge
    const int   MIN_MEMBERS_FOR_LOCK = 3;

    // The layout of the slots: a column of slots, a new one when the next slot would come within 230
    // pixels of the bottom of the screen.
    const int   SLOT_LEFT_MARGIN    = 13;
    const int   COLUMN_WIDTH        = 133;
    const int   SLOT_HEIGHT_BUFFS   = 73;       // a slot that shows the buffs row
    const int   SLOT_HEIGHT_PLAIN   = 56;
    const int   BOTTOM_RESERVE      = 230;

    // The squared distances (to the local player) of the distance overlay levels 1 .. 5.
    const float DISTANCE_SQ_LEVEL1  = 360000.0f;    // 600
    const float DISTANCE_SQ_LEVEL2  = 490000.0f;    // 700
    const float DISTANCE_SQ_LEVEL3  = 640000.0f;    // 800
    const float DISTANCE_SQ_LEVEL4  = 810000.0f;    // 900
    const float DISTANCE_SQ_LEVEL5  = 1000000.0f;   // 1000
    const DWORD PARTY_MODE_DISTANCE = 1;            // SPartyInfo::dw00: the overlay is shown

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The quick party option (SGameOptions::abOption00[8]): the slots show the member's buffs.
    BYTE ShowsPartyBuffs()
    {
        return g_Game.m_gameOptions.abOption00[8];
    }
}

// 0x6DAE00
CIFQuickPartyWnd::CIFQuickPartyWnd()   // : CIFWnd() (0x654520)
    : m_dwTargetGid(0)
    , m_pLockButton(NULL)
    , m_bMoveLocked(0)
{
    RemoveAllSlots();
}

// 0x6D9D50 (scalar deleting 0x6D9E70): the lock button is scheduled for deletion; then the slot
// vector and ~CIFWnd.
CIFQuickPartyWnd::~CIFQuickPartyWnd()
{
    if ( m_pLockButton )
    {
        CGWnd::ScheduleWindowDelete(m_pLockButton);
        m_pLockButton = NULL;
    }
}

// 0x6DB220
CIFQuickPartyWnd* CIFQuickPartyWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuickPartyWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuickPartyWnd();
}

// 0x6D95C0
void CIFQuickPartyWnd::DestroyObject(CIFQuickPartyWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuickPartyWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6D9E10)
void* CIFQuickPartyWnd::GetClassMetadataAddress()
{
    return &g_CIFQuickPartyWndRuntimeClass;
}

// slot 1 (0x6D9E30): the dword at record+0x0C (0xEEAE3C).
INT_PTR CIFQuickPartyWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuickPartyWndRuntimeClass.pParent;
}

// slot 3 (0x6D95F0)
void* CIFQuickPartyWnd::GetSharedDispatchMetadata()
{
    return &g_CIFQuickPartyWndMessageMap;
}

// slot 10 (0x6DB290)
char CIFQuickPartyWnd::OnCreate(int /*nParam*/)
{
    m_vecSlots.reserve(SLOT_RESERVE);
    RefreshQuickPartySlots();

    // The lock button above the bar's corner (x, y, cx, cy).
    RECT rcButton = { 0, 0, LOCK_BUTTON_SIZE, LOCK_BUTTON_SIZE };
    RECT rcWindow;
    GetRect(&rcWindow);
    m_pLockButton = static_cast<CIFButton*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rcButton,
                                                             CONTROL_LOCK_BUTTON, 0));
    m_pLockButton->SetPrimaryTextureName(LString(s_szLockPicture), 0, 0);
    m_pLockButton->MoveTo(0, rcWindow.top - LOCK_BUTTON_LIFT);
    m_pLockButton->SetVisible(0);
    m_pLockButton->AddStyle(STYLE_TOOLTIP_HOVER);
    m_bMoveLocked = 0;
    RefreshLockButton();
    return 1;
}

// slot 12 (0x6DB380)
void CIFQuickPartyWnd::UpdateChildrenAndOrder()
{
    if ( !g_pLocalPlayer )
        return;

    // The selected target's slot is framed while the target exists.
    if ( CIGIDObject::GetGidObject(m_dwTargetGid) )
    {
        SelectTargetSlot(m_dwTargetGid);
    }
    else
    {
        m_dwTargetGid = 0;
        ClearSelection();
    }

    // The distance overlay of each slot: from the member's character when it is in sight, else from
    // the last position the party reported.
    for ( SlotVector::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
    {
        CIFQuickPartySlot* pSlot = *it;
        SPartyMember* pInfo = g_charDependentData.FindPartyPlayerByName(*pSlot->GetName());
        if ( !pInfo || g_pLocalPlayer->GetAccountId() == pInfo->dwPlayerId )
            if ( !BSAssertDialog(95, s_szSourceFile, "pInfo && g_pMyPlayerObj->GetMyJID() != pInfo->m_dwJID") )
                __debugbreak();

        WORD wRegionId;
        float afPos[3] = { 0.0f, 0.0f, 0.0f };
        if ( CIGIDObject* pObject = CIGIDObject::GetGidObjectByName(pInfo->strName) )
        {
            afPos[0] = pObject->m_vLocalPos.x;
            afPos[1] = pObject->m_vLocalPos.y;
            afPos[2] = pObject->m_vLocalPos.z;
            wRegionId = pObject->m_wRegionId;
        }
        else
        {
            afPos[0] = pInfo->fPosX;
            afPos[2] = pInfo->fPosZ;
            wRegionId = pInfo->wRegionId;
        }
        const float fDistanceSq = ComputeRegionDistanceSquared(&g_pLocalPlayer->m_wRegionId,
                                                               &g_pLocalPlayer->m_vLocalPos.x,
                                                               &wRegionId, afPos, NULL);
        BYTE byLevel = 0;
        if ( g_charDependentData.GetParty()->dw00 == PARTY_MODE_DISTANCE )
        {
            if ( fDistanceSq >= DISTANCE_SQ_LEVEL5 )
                byLevel = 5;
            else if ( fDistanceSq >= DISTANCE_SQ_LEVEL4 )
                byLevel = 4;
            else if ( fDistanceSq >= DISTANCE_SQ_LEVEL3 )
                byLevel = 3;
            else if ( fDistanceSq >= DISTANCE_SQ_LEVEL2 )
                byLevel = 2;
            else
                byLevel = (fDistanceSq >= DISTANCE_SQ_LEVEL1) ? 1 : 0;
        }
        pSlot->SetDistanceLevel(byLevel);
    }

    // The lock button is offered from three members on; below that the bar unlocks.
    if ( g_charDependentData.GetParty()->nMemberCount >= MIN_MEMBERS_FOR_LOCK )
    {
        m_pLockButton->SetVisible(1);
        return;
    }
    m_bMoveLocked = 0;
    RefreshLockButton();
    m_pLockButton->SetVisible(0);
}

// slot 17 (0x6D9600)
char CIFQuickPartyWnd::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// slot 28 (0x6DB5E0)
char CIFQuickPartyWnd::DefaultReject(CGWnd* pSource, INT_PTR arg2, int /*nDepth*/)
{
    // arg2 is the window pSource was dropped on.
    CGWnd* pTarget = reinterpret_cast<CGWnd*>(arg2);
    if ( !pTarget || pSource == pTarget )
        return 1;
    if ( !pSource->GetParent() || !pTarget->GetParent() )
        return 1;
    if ( !pSource->GetParent()->IsKindOf(&g_CIFQuickPartyWndRuntimeClass)
         || !pTarget->GetParent()->IsKindOf(&g_CIFQuickPartyWndRuntimeClass) )
        return 1;
    g_charDependentData.SwapPartyMemberSlots(static_cast<CIFQuickPartySlot*>(pSource)->GetPlayerId(),
                                             static_cast<CIFQuickPartySlot*>(pTarget)->GetPlayerId());
    RefreshQuickPartySlots();
    return 1;
}

// 0x6DA9D0 (control 10)
void CIFQuickPartyWnd::OnLockButton()
{
    m_bMoveLocked = !m_bMoveLocked;
    for ( SlotVector::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
        (*it)->SetFlag64(m_bMoveLocked);
    RefreshLockButton();
}

// 0x6DAE90
void CIFQuickPartyWnd::RefreshQuickPartySlots()
{
    if ( !g_charDependentData.IsPartyActive() )
    {
        // 0xDA98CC (CP949): "there are party players but it is not PartyMode. (%d)".
        if ( g_charDependentData.GetParty()->nMemberCount )
            if ( !BSAssertDialog(254, s_szSourceFile,
                                 "\xc6\xc4\xc6\xbc \xc7\xc3\xb7\xb9\xc0\xcc\xbe\xee\xb0\xa1 \xc0\xd6\xb4\xc2\xb5\xa5 PartyMode\xb0\xa1 \xbe\xc6\xb4\xcf\xb4\xd9. (%d)",
                                 g_charDependentData.GetParty()->nMemberCount) )
                __debugbreak();
        RemoveAllSlots();
        return;
    }

    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    // The local player's own slot index (the result is not used).
    g_charDependentData.FindPartyMemberIndexByName(g_pLocalPlayer->m_strName);

    const int nMembers = g_charDependentData.GetParty()->nMemberCount;
    SlotVector::iterator it = m_vecSlots.begin();
    int nColumnX = 0;
    int nOffsetY = 0;
    for ( int nIndex = 0; nIndex < nMembers; ++nIndex )
    {
        SPartyMember* pMember = g_charDependentData.FindPartyPlayerByIndex(nIndex);
        if ( pMember->strName == g_pLocalPlayer->m_strName )
            continue;   // no slot for the local player

        if ( it == m_vecSlots.end() )
            it = m_vecSlots.insert(it, CreateSlot((int)m_vecSlots.size() + 1));
        CIFQuickPartySlot* pSlot = *it;

        if ( GetCurrentDisplayConfig()->nScreenHeight - rcWindow.top - nOffsetY - SLOT_HEIGHT_BUFFS < BOTTOM_RESERVE )
        {
            nColumnX += COLUMN_WIDTH;
            nOffsetY = 0;
        }
        const int x = rcWindow.left + nColumnX + SLOT_LEFT_MARGIN;
        const int y = rcWindow.top + nOffsetY;
        pSlot->Clear();
        pSlot->MoveTo(x, y);
        pSlot->SetMember(nIndex, ShowsPartyBuffs());
        pSlot->RefreshVitals();
        pSlot->SetFlag64(m_bMoveLocked);
        ++it;
        nOffsetY += ShowsPartyBuffs() ? SLOT_HEIGHT_BUFFS : SLOT_HEIGHT_PLAIN;
    }

    // The slots left over are deleted.
    while ( it != m_vecSlots.end() )
    {
        CGWnd::ScheduleWindowDelete(*it);
        it = m_vecSlots.erase(it);
    }

    if ( m_pLockButton )
        m_pLockButton->SetVisible(!m_vecSlots.empty());
}

// 0x6DAA50
void CIFQuickPartyWnd::RemoveAllSlots()
{
    for ( SlotVector::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
        CGWnd::ScheduleWindowDelete(*it);
    m_vecSlots.clear();
    if ( m_pLockButton )
        m_pLockButton->SetVisible(0);
}

// 0x6DAB10
CIFQuickPartySlot* CIFQuickPartyWnd::FindSlotByPlayerId(DWORD dwPlayerId)
{
    for ( SlotVector::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
    {
        if ( (*it)->GetPlayerId() == dwPlayerId )
            return *it;
    }
    return NULL;
}

// 0x6DA850
CIFQuickPartySlot* CIFQuickPartyWnd::GetSlotAt(int nIndex)
{
    if ( (int)m_vecSlots.size() <= nIndex )
        return NULL;
    return m_vecSlots[nIndex];
}

// 0x6DAB90
void CIFQuickPartyWnd::SelectSlotByPlayerId(DWORD dwPlayerId)
{
    for ( SlotVector::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
        (*it)->SetSelected(dwPlayerId == (*it)->GetPlayerId());
}

// 0x6DAC10
void CIFQuickPartyWnd::ClearSelection()
{
    for ( SlotVector::iterator it = m_vecSlots.begin(); it != m_vecSlots.end(); ++it )
        (*it)->SetSelected(0);
}

// 0x6DB1A0
void CIFQuickPartyWnd::SelectTargetSlot(DWORD dwGid)
{
    const int nMembers = g_charDependentData.GetParty()->nMemberCount;
    bool bNotFound = true;
    if ( dwGid )
    {
        for ( int nIndex = 0; nIndex < nMembers; ++nIndex )
        {
            SPartyMember* pMember = g_charDependentData.FindPartyPlayerByIndex(nIndex);
            if ( CIGIDObject::GetGidByName(pMember->strName) == dwGid )
            {
                SelectSlotByPlayerId(pMember->dwPlayerId);
                bNotFound = false;
            }
        }
    }
    if ( bNotFound )
        ClearSelection();
}

// 0x6DA450
void CIFQuickPartyWnd::SetMoveLocked(BYTE bLocked)
{
    m_bMoveLocked = bLocked;
    RefreshLockButton();
}

// 0x6DA110
CIFQuickPartySlot* CIFQuickPartyWnd::CreateSlot(int nSlotNumber)
{
    RECT rcSlot = { 0, 0, SLOT_WIDTH, SLOT_HEIGHT };   // {x, y, cx, cy}
    CIFQuickPartySlot* pSlot = static_cast<CIFQuickPartySlot*>(
        CGWnd::CreateWnd(this, &g_CIFQuickPartySlotRuntimeClass, &rcSlot, nSlotNumber, 0));
    // The original stores the slot number before the NULL test.
    pSlot->SetSlotNumber(nSlotNumber - 1);
    if ( !pSlot )
        return NULL;
    // The slot background: one cell of the shared window atlas.
    pSlot->SetPrimaryTextureName(LString(s_szSlotFrame), 0, 0);
    const float fLeft   = 741.0f / 1024.0f;
    const float fRight  = 863.0f / 1024.0f;
    const float fTop    = 142.0f / 1024.0f;
    const float fBottom = 222.0f / 1024.0f;
    pSlot->SetUVRect(fLeft, fTop, fRight, fTop, fRight, fBottom, fLeft, fBottom);
    return pSlot;
}

// 0x6DA210
void CIFQuickPartyWnd::RefreshLockButton()
{
    // "<move help>\n<state: lock / unlock>" (the tooltip's own line break markup).
    LWString strTooltip;
    strTooltip.assign(WStringFromQuotedLine(Text(L"UIIT_STT_QUICKPARTY_MOVE")), 0, LWString::npos);
    strTooltip.append(L"\\n", 2);
    if ( !m_pLockButton )
        return;

    LWString strState;
    if ( !m_bMoveLocked )
    {
        m_pLockButton->SetPrimaryTextureName(LString(s_szLockPicture), 0, 0);
        FormatWString(&strState, Text(L"UIIT_STT_QUICKPARTY_MOVE_STATE"), Text(L"UIIT_STT_QUICKPARTY_MOVE_LOCK"));
    }
    else
    {
        m_pLockButton->SetPrimaryTextureName(LString(s_szUnlockPicture), 0, 0);
        FormatWString(&strState, Text(L"UIIT_STT_QUICKPARTY_MOVE_STATE"), Text(L"UIIT_STT_QUICKPARTY_MOVE_UNLOCK"));
    }
    strTooltip.append(strState, 0, LWString::npos);
    m_pLockButton->SetTooltipText(&strTooltip);
}
