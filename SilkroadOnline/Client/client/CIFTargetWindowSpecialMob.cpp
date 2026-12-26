#include "CIFTargetWindowSpecialMob.h"
#include "CIFGauge.h"
#include "CGFontTexture.h"
#include "CICMonster.h"                         // m_byRarity / m_byMarker
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s

// --- runtime-class record ---
// 0x00EEA5FC (registered at 0xD6C120): "CIFTargetWindowSpecialMob", sizeof 0x37C, base CIFWnd.
SGWndRuntimeClass g_CIFTargetWindowSpecialMobRuntimeClass("CIFTargetWindowSpecialMob",
                                                          CIFTargetWindowSpecialMob::CreateObject,
                                                          CIFTargetWindowSpecialMob::DestroyObject,
                                                          &g_CIFWndRuntimeClass, sizeof(CIFTargetWindowSpecialMob), 0);

namespace
{
    const int GAUGE_WIDTH  = 208;
    const int GAUGE_HEIGHT = 4;

    // The health of pCharactor as a fill (no guard against a zero maximum).
    float HealthRatio(CICharactor* pCharactor)
    {
        return (float)((double)pCharactor->GetClampedHealth() / (double)pCharactor->m_dwMaxHealth);
    }

    // The rarity icon and the text key of the rarity label, by CICMonster::m_byRarity.
    struct SRarityLook
    {
        BYTE            byRarity;
        const char*     pszIcon;
        const wchar_t*  pszTextKey;
    };

    const SRarityLook s_rarityLooks[] =
    {
        { 0, "interface\\targetwindow\\tw_icon_normal.ddj",   L"UIIT_CTL_WARENETWORK_DETAIL_NORMAL" }, // 0xD967F0
        { 1, "interface\\targetwindow\\tw_icon_champion.ddj", L"UIIT_STT_MOB_CHAMPION" },              // 0xDA5A4C
        { 3, "interface\\targetwindow\\tw_icon_unique.ddj",   L"UIIT_STT_MOB_UNIQUE" },                // 0xDA59F8
        { 8, "interface\\targetwindow\\tw_icon_unique.ddj",   L"UIIT_STT_MOB_UNIQUE" },
        { 4, "interface\\targetwindow\\tw_icon_giant.ddj",    L"UIIT_STT_MOB_GIANT" },                 // 0xDA59A4
        { 5, "interface\\targetwindow\\tw_icon_titan.ddj",    L"UIIT_STT_MOB_TITAN" },                 // 0xDA5950
        { 6, "interface\\targetwindow\\tw_icon_elite.ddj",    L"UIIT_STT_MOB_ELITE" },                 // 0xDA58FC
        { 7, "interface\\targetwindow\\tw_icon_normal.ddj",   L"UIIT_STT_MOB_STRONG" },                // 0xDA51E4
    };

    const SRarityLook* FindRarityLook(BYTE byRarity)
    {
        for ( size_t i = 0; i < sizeof(s_rarityLooks) / sizeof(s_rarityLooks[0]); ++i )
        {
            if ( s_rarityLooks[i].byRarity == byRarity )
                return &s_rarityLooks[i];
        }
        return NULL;
    }
}

// 0x69B1F0
CIFTargetWindowSpecialMob::CIFTargetWindowSpecialMob()   // : CIFWnd() (0x654520)
{
}

// 0x69B220 (scalar deleting 0x69B360): ~CIFWnd (0x653720).
CIFTargetWindowSpecialMob::~CIFTargetWindowSpecialMob()
{
}

// 0x69B2F0
CIFTargetWindowSpecialMob* CIFTargetWindowSpecialMob::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTargetWindowSpecialMob));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTargetWindowSpecialMob();
}

// 0x69B1D0
void CIFTargetWindowSpecialMob::DestroyObject(CIFTargetWindowSpecialMob* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTargetWindowSpecialMob();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x69B210)
void* CIFTargetWindowSpecialMob::GetClassMetadataAddress()
{
    return &g_CIFTargetWindowSpecialMobRuntimeClass;
}

// slot 1 (0x69B2E0): the dword at record+0x0C (0xEEA608).
INT_PTR CIFTargetWindowSpecialMob::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTargetWindowSpecialMobRuntimeClass.pParent;
}

// slot 10 (0x69B410)
char CIFTargetWindowSpecialMob::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\iftw_specialmob.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pName = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pRarityLabel = m_resource.FindValueByKey(CONTROL_RARITY, true);
    m_pHealthGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HEALTH, true));
    m_pHealthGauge->m_fEaseSpeed = 0.1f;
    m_pHealthGauge->SetExtentAlias(GAUGE_WIDTH, GAUGE_HEIGHT);
    return 1;
}

// slot 12 (0x69B240)
void CIFTargetWindowSpecialMob::UpdateChildrenAndOrder()
{
    if ( !IsVisible() )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(m_dwTargetId);
    if ( !pObject )
        return;
    CICharactor* pCharactor = static_cast<CICharactor*>(pObject);
    m_pHealthGauge->m_fTarget = HealthRatio(pCharactor);
    if ( !pCharactor->m_dwMaxHealth )
        m_pHealthGauge->m_fTarget = 0.0f;
}

// 0x69B4C0
void CIFTargetWindowSpecialMob::SetTargetObject(DWORD dwTargetId)
{
    m_dwTargetId = dwTargetId;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pObject )
        return;
    CICMonster* pMonster = static_cast<CICMonster*>(pObject);

    // The rarity icon and the label under the frame's top-left corner.
    RECT rcFrame;
    GetRect(&rcFrame);
    CIFWnd* pRarityIcon = m_resource.FindValueByKey(CONTROL_RARITY_ICON, true);
    pRarityIcon->MoveTo(rcFrame.left + 85, rcFrame.top + 54);
    m_pRarityLabel->MoveTo(rcFrame.left + 105, rcFrame.top + 56);

    LWString strRarity;
    const SRarityLook* pLook = FindRarityLook(pMonster->m_byRarity);
    if ( pLook )
    {
        m_resource.FindValueByKey(CONTROL_RARITY_ICON, true)->SetPrimaryTextureName(LString(pLook->pszIcon), 0, 0);
        m_pRarityLabel->FontTexture().SetAllColorSlots(0xFFFFFFFF);
        strRarity.assign(*g_TextStringManager.GetText(pLook->pszTextKey), 0, LWString::npos);
    }

    m_pHealthGauge->m_fTarget = HealthRatio(pMonster);
    m_pHealthGauge->m_fCurrent = m_pHealthGauge->m_fTarget;

    if ( pMonster->m_byMarker == CICMonster::MARKER_ICON )
    {
        // A party monster: the suffix after the rarity, the label centred under the frame and the
        // rarity icon 20 pixels left of it.
        LWString strSuffix;
        strSuffix.assign(*g_TextStringManager.GetText(L"UIIT_STT_PARTYMOB_TARGET"), 0, LWString::npos); // 0xDA58C8
        strRarity.append(strSuffix, 0, LWString::npos);
        if ( pMonster->m_byRarity )
        {
            GetRect(&rcFrame);
            m_pRarityLabel->SetText(strRarity.c_str());
            const int nLeft = rcFrame.right / 2 - m_pRarityLabel->FontTexture().GetTextWidth() / 2;
            if ( m_resource.FindValueByKey(CONTROL_RARITY_ICON, true)->IsVisible() )
                m_pRarityLabel->MoveTo(rcFrame.left + nLeft + 10, rcFrame.top + 56);
            else
                m_pRarityLabel->MoveTo(rcFrame.left + nLeft, rcFrame.top + 56);
            POINT ptLabel;
            m_pRarityLabel->GetPosition(&ptLabel);
            m_resource.FindValueByKey(CONTROL_RARITY_ICON, true)->MoveToAlias(ptLabel.x, ptLabel.y);
            m_resource.FindValueByKey(CONTROL_RARITY_ICON, true)->TranslateSubtree(-20, 0);
        }
    }

    // "Lv %d" (0xDA58BC) of the character record.
    wchar_t szLevel[16] = { 0 };
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pObject->m_dwRefObjId);
    swprintf_s(szLevel, 16, L"Lv %d", pRecord->dwExt1C0);
    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(szLevel);
    m_pRarityLabel->SetText(strRarity.c_str());
    SetVisible(1);
}

// 0x69B380
void CIFTargetWindowSpecialMob::SetTargetName(const LWString& strName, DWORD dwColor)
{
    m_pName->FontTexture().SetAllColorSlots(dwColor);
    m_pName->SetText(strName.c_str());
}

// 0x69B3C0
void CIFTargetWindowSpecialMob::SetIconTexture(const LString& strIcon)
{
    m_resource.FindValueByKey(CONTROL_ICON, true)->SetPrimaryTextureName(strIcon, 0, 0);
}
