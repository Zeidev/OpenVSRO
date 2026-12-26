#include "CIFPartySlot.h"
#include "CIFPlayerMiniInfo.h"                  // the face render target of window 11
#include "CIFStatic.h"
#include "CIFGauge.h"
#include "CIFSelectableArea.h"
#include "CBufRender.h"
#include "CIFQuickPartyWnd.h"
#include "CIFQuickPartySlot.h"
#include "CGInterface.h"                        // g_pCGInterface, GetQuickPartyWnd
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData, GetKindredIconPath
#include "SPartyInfo.h"
#include "SPartyMember.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEADF0 (registered at 0xD6D230): "CIFPartySlot", sizeof 0x39C, base CIFWnd.
SGWndRuntimeClass g_CIFPartySlotRuntimeClass("CIFPartySlot", CIFPartySlot::CreateObject,
                                             CIFPartySlot::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFPartySlot), 0);

// 0xDA917C: the CIFPartySlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFPartySlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CIFPartySlot::OnBanButton)   // 0x6D74F0
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout   = "resinfo\\ifpartyslot.txt";
    const char* const s_szFacePic  = "interface\\party\\pt_face.ddj";
    const int   WND_PLAYER_MINI_INFO = 11;          // CGInterface child: CIFPlayerMiniInfo
    const DWORD COLOR_GREY        = 0xFF999999;
    const DWORD COLOR_WHITE       = 0xFFFFFFFF;
    const DWORD COLOR_BUTTON      = 0xFFFFF5DA;
    const int   ALIGN_LEFT        = 0;              // CTextBoard::SetLayoutValue1
    const int   ALIGN_CENTRE      = 1;
    const BOOL  KINDRED_ICON_SMALL = 1;             // GetKindredIconPath option

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The fill of a gauge from a value and its maximum (signed, as the member record holds them).
    float Ratio(int nValue, int nMax)
    {
        return (float)((double)nValue / (double)nMax);
    }
}

// 0x6D72A0
CIFPartySlot::CIFPartySlot()   // : CIFWnd() (0x654520)
    : m_byReserved36C(0)
    , m_dwPlayerId(0)
    , m_dwModelId(0)
    , m_bLocalPlayer(0)
{
    // The control pointers are set by OnCreate.
}

// 0x6D7B20 (scalar deleting 0x6D7D60, CTextBoard thunk 0x6D7460): the face picture taken by OnCreate
// is released by name, then ~CIFWnd (0x653720).
CIFPartySlot::~CIFPartySlot()
{
    ReleaseCachedTextureByName(LString(s_szFacePic));
}

// 0x6D7480
CIFPartySlot* CIFPartySlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFPartySlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFPartySlot();
}

// 0x6D7270
void CIFPartySlot::DestroyObject(CIFPartySlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFPartySlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6D72E0)
void* CIFPartySlot::GetClassMetadataAddress()
{
    return &g_CIFPartySlotRuntimeClass;
}

// slot 1 (0x6D7470): the dword at record+0x0C (0xEEADFC).
INT_PTR CIFPartySlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFPartySlotRuntimeClass.pParent;
}

// slot 3 (0x6D7290)
void* CIFPartySlot::GetSharedDispatchMetadata()
{
    return &g_CIFPartySlotMessageMap;
}

// slot 10 (0x6D7BE0)
char CIFPartySlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pName      = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pGuildName = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GUILD, true));
    m_pFrame     = m_resource.FindValueByKey(CONTROL_FRAME, true);
    m_pLevel     = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pHPGauge   = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP, true));
    m_pMPGauge   = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_MP, true));
    m_pFace      = reinterpret_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_FACE, true));
    m_pFace->m_pSelectedTexture = AcquireCachedTextureByName(LString(s_szFacePic));
    m_pBanButton = m_resource.FindValueByKey(CONTROL_BAN, true);
    Reset();
    return 1;
}

// slot 12 (0x6D72F0)
void CIFPartySlot::UpdateChildrenAndOrder()
{
    CICPlayer* pPlayer = g_pLocalPlayer;
    if ( !pPlayer )
        return;
    if ( m_bLocalPlayer )
    {
        // The unsigned values convert as unsigned (the original's 2^32 fix-up).
        const DWORD dwMaxHealth = pPlayer->m_dwMaxHealth;
        DWORD dwHealth = pPlayer->GetClampedHealth();
        if ( dwHealth >= dwMaxHealth )
            dwHealth = pPlayer->m_dwMaxHealth;
        m_pHPGauge->m_fTarget = (float)dwHealth / (float)pPlayer->m_dwMaxHealth;

        DWORD dwMana = pPlayer->m_dwMana;
        const DWORD dwMaxMana = pPlayer->m_dwMaxMana;
        if ( dwMana >= dwMaxMana )
            dwMana = dwMaxMana;
        m_pMPGauge->m_fTarget = (float)dwMana / (float)dwMaxMana;
    }
    if ( m_dwPlayerId && g_pLocalPlayer->GetAccountId() )
        UpdateFace(m_dwPlayerId);
}

// The face picture of one row (shared tail of slot 12 and SetMember).
void CIFPartySlot::UpdateFace(DWORD dwPlayerId)
{
    if ( dwPlayerId == g_pLocalPlayer->GetAccountId() )
    {
        CBufRender* pRender = static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO))
                                  ->GetFaceRender();
        m_pFace->SetTexture(pRender->m_pTexture);
        return;
    }
    CIFQuickPartySlot* pQuickSlot = g_pCGInterface->GetQuickPartyWnd()->FindSlotByPlayerId(dwPlayerId);
    if ( pQuickSlot && pQuickSlot->GetBufRender() )
        m_pFace->SetTexture(pQuickSlot->GetBufRender()->m_pTexture);
}

// 0x6D74F0 (control 18)
void CIFPartySlot::OnBanButton()
{
    CGWnd::s_pMessageSender = NULL;
    BubbleMessage(GetControlId(), 0, NULL, NULL);
}

// 0x6D7520
void CIFPartySlot::Reset()
{
    m_pFace->SetVisible(0);
    m_pName->FontTexture().SetAllColorSlots(COLOR_GREY);
    m_pGuildName->FontTexture().SetAllColorSlots(COLOR_GREY);
    m_pBanButton->FontTexture().SetAllColorSlots(COLOR_GREY);
    m_resource.FindValueByKey(CONTROL_KINDRED, true)->SetVisible(0);
    m_pName->SetLayoutValue1(ALIGN_CENTRE);
    m_pName->SetVisible(0);
    m_pGuildName->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_BACKGROUND, true)->SetVisible(0);
    m_pBanButton->SetText(Text(L"UIIT_CTL_BAN_PARTY"));
    m_pHPGauge->SetVisible(0);
    m_pMPGauge->SetVisible(0);
    m_pFrame->SetVisible(0);
    m_pLevel->SetVisible(0);
    m_pBanButton->SetVisible(0);
    m_dwPlayerId = 0;
    m_dwModelId = 0;
    m_bLocalPlayer = 0;
}

// 0x6D7680
void CIFPartySlot::SetMember(const SPartyMember* pMember)
{
    SPartyInfo* pParty = g_charDependentData.GetParty();
    // SPartyInfo::dw18 is the local player's own member id.
    if ( pMember->dwPlayerId == pParty->dw18 )
    {
        m_bLocalPlayer = 1;
    }
    else
    {
        m_pHPGauge->m_fTarget = Ratio(pMember->nHealth, pMember->nMaxHealth);
        m_pMPGauge->m_fTarget = Ratio(pMember->nMana, pMember->nMaxMana);
        m_pHPGauge->m_fCurrent = m_pHPGauge->m_fTarget;
        m_pMPGauge->m_fCurrent = m_pMPGauge->m_fTarget;
        m_bLocalPlayer = 0;
    }
    // The leader's face is shown by the panel's head, not by a row.
    if ( pMember->dwPlayerId != g_charDependentData.GetParty()->dwLeaderId )
        UpdateFace(pMember->dwPlayerId);

    m_dwPlayerId = pMember->dwPlayerId;
    m_dwModelId = pMember->dwModelId;
    CIFWnd* pKindred = m_resource.FindValueByKey(CONTROL_KINDRED, true);
    pKindred->SetVisible(1);
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(m_dwModelId);
    m_resource.FindValueByKey(CONTROL_KINDRED, true)->SetPrimaryTextureName(
        GetKindredIconPath(pRecord->byCountry, KINDRED_ICON_SMALL), 0, 0);
    m_pName->SetVisible(1);
    m_pGuildName->SetVisible(1);
    m_resource.FindValueByKey(CONTROL_BACKGROUND, true)->SetVisible(1);
    m_pName->FontTexture().SetAllColorSlots(COLOR_WHITE);

    // The leader bans any row; a member only leaves through the own row.
    unsigned char bShowButton;
    if ( g_charDependentData.IsLocalPartyLeader() )
    {
        m_pBanButton->SetText(Text(L"UIIT_CTL_BAN_PARTY"));
        m_pBanButton->FontTexture().SetAllColorSlots(COLOR_BUTTON);
        bShowButton = 1;
    }
    else if ( pMember->dwPlayerId == g_charDependentData.GetParty()->dw18 )
    {
        m_pBanButton->SetText(Text(L"UIIT_CTL_LEAVE_PARTY"));
        m_pBanButton->FontTexture().SetAllColorSlots(COLOR_BUTTON);
        bShowButton = 1;
    }
    else
    {
        m_pBanButton->FontTexture().SetAllColorSlots(COLOR_GREY);
        m_pBanButton->SetText(Text(L"UIIT_CTL_LEAVE_PARTY"));
        bShowButton = 0;
    }
    m_pBanButton->SetVisible(bShowButton);

    m_pLevel->SetTextFormatted(L"%d", pMember->dwLevel);
    m_pName->SetLayoutValue1(ALIGN_LEFT);
    // SPartyInfo::by0C marks a party-match party: the names carry a "*".
    if ( g_charDependentData.GetParty()->by0C )
        m_pName->SetTextFormatted(L"*%s", pMember->strName.c_str());
    else
        m_pName->SetTextFormatted(L"%s", pMember->strName.c_str());

    bool bGuild = false;
    if ( !g_charDependentData.GetParty()->by0C )
    {
        if ( g_pLocalPlayer->GetAccountId() == pMember->dwPlayerId )
        {
            if ( !g_charDependentData.GetGuild()->strName.empty() )
            {
                m_pGuildName->FontTexture().SetAllColorSlots(COLOR_WHITE);
                m_pGuildName->SetTextFormatted(L"%s", g_charDependentData.GetGuild()->strName.c_str());
                bGuild = true;
            }
        }
        else if ( !pMember->strGuildName.empty() )
        {
            m_pGuildName->FontTexture().SetAllColorSlots(COLOR_WHITE);
            m_pGuildName->SetTextFormatted(L"%s", pMember->strGuildName.c_str());
            bGuild = true;
        }
    }
    if ( !bGuild )
    {
        m_pGuildName->FontTexture().SetAllColorSlots(COLOR_GREY);
        m_pGuildName->SetText(Text(L"UIIT_STT_NO_GUILD"));
    }

    m_pHPGauge->SetVisible(1);
    m_pMPGauge->SetVisible(1);
    m_pFrame->SetVisible(1);
    m_pLevel->SetVisible(1);
    m_pFace->SetVisible(1);
}
