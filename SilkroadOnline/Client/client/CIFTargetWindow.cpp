#include "CIFTargetWindow.h"
#include "CIFBuffViewer.h"
#include "CIFTargetWindowPlayer.h"
#include "CIFTargetWindowJobPlayer.h"
#include "CIFTargetWindowSpecialMob.h"
#include "CIFTargetWindowCommonEnemy.h"
#include "CIFTargetWindowFortressStructure.h"
#include "CNIFTargetMenu.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CICharactor.h"
#include "CICMonster.h"                         // g_CICMonsterRuntimeClass, m_byRarity / m_byMarker
#include "CICCos.h"                             // g_CICCosRuntimeClass
#include "CICNPC.h"                             // g_CICNPCRuntimeClass
#include "CICUser.h"                            // g_CICUserRuntimeClass
#include "CICATStruct.h"                        // g_CICATStructRuntimeClass
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "TypeID.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA57C (registered at 0xD6C010): "CIFTargetWindow", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFTargetWindowRuntimeClass("CIFTargetWindow",
                                                CIFTargetWindow::CreateObject,
                                                CIFTargetWindow::DestroyObject,
                                                &g_CIFWndRuntimeClass, sizeof(CIFTargetWindow), 0);

// 0x00DA5054: the message map (data; its entry is built by the dynamic initializer at 0xD6C020).
BEGIN_MSGMAP(CIFTargetWindow, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFTargetWindow::OnClose)   // 0x698BE0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\iftargetwindow.txt";

    const char* const s_szIconAnimal = "interface\\targetwindow\\tw_gem_animal.ddj";
    const char* const s_szIconPlayer = "interface\\targetwindow\\tw_gem_player.ddj";
    const char* const s_szIconNormal = "interface\\targetwindow\\tw_gem_normal.ddj";

    // The name colour and the icon of a monster by CGInterface::GetLevelDiffTier of its level.
    struct SLevelDiffLook
    {
        DWORD       dwColor;
        const char* pszIcon;
    };
    const SLevelDiffLook s_levelDiffLooks[] =
    {
        { 0xFF87D2FF, "interface\\targetwindow\\tw_gem_weak2.ddj" },
        { 0xFFA5E0CE, "interface\\targetwindow\\tw_gem_weak1.ddj" },
        { 0xFFFFFFFF, "interface\\targetwindow\\tw_gem_normal.ddj" },
        { 0xFFFFB387, "interface\\targetwindow\\tw_gem_strong1.ddj" },
        { 0xFFFF8787, "interface\\targetwindow\\tw_gem_strong2.ddj" },
    };

    const DWORD NAME_COLOR_DEFAULT = 0xFFFFFFFF;

    // The decoration (control 11) right of the name: its x offset in the window per page kind, its y.
    const int DECORATION_X_CHARACTER = 176;     // then 40 more to the right
    const int DECORATION_SHIFT       = 40;
    const int DECORATION_X_PAGE      = 216;
    const int DECORATION_Y           = 9;

    const int WINDOW_TOP             = 7;

    // The buff viewer: eight icons per row, 23x23 cells of 20x20 icons.
    const int BUFF_COLUMNS           = 8;
    const int BUFF_CELL              = 23;
    const int BUFF_ICON              = 20;

    // The health multiplier of a monster's record HP by its rarity (CICMonster::RARITY_*); 0: the rarity
    // has no page and the health is left alone.
    DWORD RarityHealthFactor(BYTE byRarity)
    {
        switch ( byRarity )
        {
        case 0:
        case CICMonster::RARITY_UNIQUE:
        case CICMonster::RARITY_UNIQUE_EVENT:   return 1;
        case CICMonster::RARITY_CHAMPION:       return 2;
        case CICMonster::RARITY_GIANT:          return 20;
        case 5:                                 return 100;  // titan
        case CICMonster::RARITY_ELITE:          return 4;
        case CICMonster::RARITY_RANK_PREFIX:    return 30;   // strong
        default:                                return 0;
        }
    }

    // The shown name of pObject: its own name, else the text of its record's name key.
    void GetDisplayName(CIGIDObject* pObject, SCharacterRecord* pRecord, LWString* pOut)
    {
        if ( pObject->m_strName.empty() )
            pOut->assign(*g_TextStringManager.GetText(pRecord->strNameStrID), 0, LWString::npos);
        else
            pOut->assign(pObject->m_strName, 0, LWString::npos);
    }
}

// 0x698A60
CIFTargetWindow::CIFTargetWindow()   // : CIFWnd() (0x654520)
    : m_dwRefObjId(0)
    , m_dwTargetId(0)
    , m_pCommonEnemyPage(NULL)
    , m_pPlayerPage(NULL)
    , m_pJobPlayerPage(NULL)
    , m_pSpecialMobPage(NULL)
    , m_pFortressPage(NULL)
    , m_pBuffViewer(NULL)
{
}

// 0x698AC0 (scalar deleting 0x698CE0): ~CIFWnd (0x653720).
CIFTargetWindow::~CIFTargetWindow()
{
}

// 0x698C70
CIFTargetWindow* CIFTargetWindow::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTargetWindow));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTargetWindow();
}

// 0x698A10
void CIFTargetWindow::DestroyObject(CIFTargetWindow* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTargetWindow();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x698AB0)
void* CIFTargetWindow::GetClassMetadataAddress()
{
    return &g_CIFTargetWindowRuntimeClass;
}

// slot 1 (0x698C60): the dword at record+0x0C (0xEEA588).
INT_PTR CIFTargetWindow::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTargetWindowRuntimeClass.pParent;
}

// slot 3 (0x698A50)
void* CIFTargetWindow::GetSharedDispatchMetadata()
{
    return &g_CIFTargetWindowMessageMap;
}

// slot 10 (0x699080)
char CIFTargetWindow::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pPlayerPage      = static_cast<CIFTargetWindowPlayer*>(m_resource.FindValueByKey(CONTROL_PLAYER, true));
    m_pJobPlayerPage   = static_cast<CIFTargetWindowJobPlayer*>(m_resource.FindValueByKey(CONTROL_JOB_PLAYER, true));
    m_pSpecialMobPage  = static_cast<CIFTargetWindowSpecialMob*>(m_resource.FindValueByKey(CONTROL_SPECIAL_MOB, true));
    m_pCommonEnemyPage = static_cast<CIFTargetWindowCommonEnemy*>(m_resource.FindValueByKey(CONTROL_COMMON_ENEMY, true));
    m_pBuffViewer      = static_cast<CIFBuffViewer*>(m_resource.FindValueByKey(CONTROL_BUFF_VIEWER, true));
    m_pPlayerPage->SetVisible(0);
    m_pJobPlayerPage->SetVisible(0);
    m_pSpecialMobPage->SetVisible(0);
    m_pCommonEnemyPage->SetVisible(0);
    m_pBuffViewer->SetVisible(0);
    m_pFortressPage = static_cast<CIFTargetWindowFortressStructure*>(m_resource.FindValueByKey(CONTROL_FORTRESS_STRUCTURE, true));
    m_pFortressPage->SetVisible(0);
    return 1;
}

// slot 12 (0x698AE0)
void CIFTargetWindow::UpdateChildrenAndOrder()
{
    CIGIDObject* pObject = CIGIDObject::GetGidObject(m_dwTargetId);
    if ( !pObject )
    {
        m_dwRefObjId = 0;
        SetVisible(0);
        return;
    }
    if ( pObject->IsKindOf(&g_CICharactorRuntimeClass) && !pObject->CanDisplay() )
    {
        m_dwRefObjId = 0;
        SetVisible(0);
        g_pCGInterface->SetSelectedTarget(NULL);
    }
}

// slot 23 (0x698B50)
int CIFTargetWindow::SetVisible(unsigned char bVisible)
{
    if ( !bVisible )
    {
        m_pJobPlayerPage->SetVisible(0);
        m_pSpecialMobPage->SetVisible(0);
        m_pCommonEnemyPage->SetVisible(0);
        m_pFortressPage->SetVisible(0);
        m_pBuffViewer->SetVisible(0);
    }
    return CIFWnd::SetVisible(bVisible);
}

// slot 5 (0x6993A0)
void CIFTargetWindow::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_BUFFS )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(m_dwTargetId);
    if ( pObject && pObject->IsKindOf(&g_CICharactorRuntimeClass) )
    {
        if ( m_pBuffViewer->IsVisible() )
        {
            CICharactor* pCharactor = static_cast<CICharactor*>(pObject);
            EffectVector effects;
            pCharactor->CollectAttachedEffectInfos(&effects);
            m_pBuffViewer->SynchronizeBuffs(&effects, pCharactor->m_dwAbnormalMask, pCharactor);
        }
    }
    else
    {
        m_pBuffViewer->ClearBuffViewerEntries();
    }
}

// slot 43 (0x69A300)
char CIFTargetWindow::CloseWindow()
{
    m_dwTargetId = 0;
    SetTarget(m_dwTargetId);
    SetVisible(0);
    GetParent()->SetFocusWindow();
    g_pCGInterface->OnWndToggled(this);
    KillTimer(TIMER_BUFFS);
    return 1;
}

// 0x698BE0
char CIFTargetWindow::OnClose()
{
    return CloseWindow();
}

// 0x699480
void CIFTargetWindow::SetTargetStatusIcons(const EffectVector* pEffects, DWORD dwStateMask, CICharactor* pOwner)
{
    m_pBuffViewer->ClearBuffViewerEntries();
    m_pBuffViewer->SetColumnCount(BUFF_COLUMNS);
    m_pBuffViewer->SetSlotSpacing(BUFF_CELL, BUFF_CELL);
    m_pBuffViewer->SetSlotSize(BUFF_ICON, BUFF_ICON);
    for ( EffectVector::const_iterator it = pEffects->begin(); it != pEffects->end(); ++it )
        m_pBuffViewer->AddSkillBuff(&*it, 0);
    DWORD dwBit = 1;
    for ( int i = 0; i < 32; ++i, dwBit <<= 1 )
    {
        if ( dwBit & dwStateMask )
            m_pBuffViewer->AddAbnormalState(dwBit, 0, pOwner);
    }
    m_pBuffViewer->ArrangeBuffSlots();
}

// 0x699540
void CIFTargetWindow::SetTarget(DWORD dwTargetId)
{
    m_dwTargetId = dwTargetId;
    m_pPlayerPage->SetVisible(0);
    m_pJobPlayerPage->SetVisible(0);
    m_pSpecialMobPage->SetVisible(0);
    m_pCommonEnemyPage->SetVisible(0);
    m_pFortressPage->SetVisible(0);
    m_pBuffViewer->SetVisible(0);

    CIGIDObject* pObject = CIGIDObject::GetGidObject(dwTargetId);
    if ( !pObject )
    {
        m_dwRefObjId = 0;
        return;
    }
    SetVisible(1);
    // The original asks IsKindOf(CICharactor) here and drops the answer (a compiled-out assert).
    CICharactor* pCharactor = static_cast<CICharactor*>(pObject);
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pObject->m_dwRefObjId);
    m_dwRefObjId = pRecord->dwID;
    if ( pCharactor != g_pLocalPlayer )
        pCharactor->SetMaxHealth(pRecord->dwExt1C8);

    RECT rcWindow;
    GetRect(&rcWindow);
    m_resource.FindValueByKey(CONTROL_DECORATION, true)->MoveTo(rcWindow.left + DECORATION_X_CHARACTER,
                                                                 rcWindow.top + DECORATION_Y);
    m_resource.FindValueByKey(CONTROL_DECORATION, true)->TranslateSubtree(DECORATION_SHIFT, 0);

    // The rect {x, y, cx, cy} of the page that was filled.
    // An object of none of the kinds below leaves it empty (unset in the original).
    RECT rcPage = { 0, 0, 0, 0 };
    bool bShowBuffs = false;

    if ( pObject->IsKindOf(&g_CICMonsterRuntimeClass) )
    {
        CICMonster* pMonster = static_cast<CICMonster*>(pObject);
        // The name colour and icon of the level difference (both unset for a tier outside 0..4).
        DWORD dwColor = 0;
        LString strIcon;
        const int nTier = CGInterface::GetLevelDiffTier((BYTE)pRecord->dwExt1C0);
        if ( nTier >= 0 && nTier < (int)(sizeof(s_levelDiffLooks) / sizeof(s_levelDiffLooks[0])) )
        {
            dwColor = s_levelDiffLooks[nTier].dwColor;
            strIcon = s_levelDiffLooks[nTier].pszIcon;
        }
        LWString strName;
        GetDisplayName(pObject, pRecord, &strName);

        const BYTE byRarity = pMonster->m_byRarity;
        const DWORD dwFactor = RarityHealthFactor(byRarity);
        if ( dwFactor )
        {
            if ( byRarity == CICMonster::RARITY_RANK_PREFIX )
            {
                // "<strong> <name>" (UIIT_STT_MOB_STRONG, 0xDA51E4).
                LWString strRank(g_TextStringManager.GetText(L"UIIT_STT_MOB_STRONG")->c_str());
                strName = strRank + L" " + strName;
            }
            // A normal party monster keeps its health here; it is scaled below.
            if ( !(byRarity == 0 && pMonster->m_byMarker == CICMonster::MARKER_ICON) )
                pMonster->SetMaxHealth(dwFactor * pRecord->dwExt1C8);
            m_pSpecialMobPage->SetVisible(1);
            m_pSpecialMobPage->SetTargetObject(dwTargetId);
            m_pSpecialMobPage->SetTargetName(strName, dwColor);
            m_pSpecialMobPage->SetIconTexture(strIcon);
            m_pSpecialMobPage->GetRect(&rcPage);
        }
        // A party monster has ten times the health.
        if ( pMonster->m_byMarker == CICMonster::MARKER_ICON )
            pMonster->SetMaxHealth(10 * pMonster->m_dwMaxHealth);
        bShowBuffs = true;
    }
    else if ( pObject->IsKindOf(&g_CICCosRuntimeClass) )
    {
        g_pCGInterface->m_dwSubstituteRefObjId = m_dwRefObjId;     // inline 0x778DF0
        LWString strName;
        GetDisplayName(pObject, pRecord, &strName);
        m_pCommonEnemyPage->SetVisible(1);
        m_pCommonEnemyPage->SetTarget(dwTargetId);
        m_pCommonEnemyPage->SetTargetName(strName, NAME_COLOR_DEFAULT);
        m_pCommonEnemyPage->SetIconTexture(LString(s_szIconAnimal));
        m_pCommonEnemyPage->GetRect(&rcPage);
        bShowBuffs = true;
    }
    else if ( pObject->IsKindOf(&g_CICNPCRuntimeClass) )
    {
        const STypeID type = g_GlobalDataManager.GetTIDFromObjectID(pObject->m_dwRefObjId);
        const LWString& strText = *g_TextStringManager.GetText(pRecord->strNameStrID);
        DWORD dwAction = CIFTargetWindowFortressStructure::ACTION_NONE;
        if ( type.IsTypeId_1_2_4_4() || type.IsTypeId_1_2_4_1() )
            dwAction = CIFTargetWindowFortressStructure::ACTION_DELETE_STRUCTURE;
        else if ( type.IsTypeId_1_2_4_3() )
            dwAction = CIFTargetWindowFortressStructure::ACTION_DISMISS_SUMMONED;
        if ( dwAction != CIFTargetWindowFortressStructure::ACTION_NONE )
        {
            // A guard-type fortress structure.
            m_pFortressPage->SetVisible(1);
            m_pFortressPage->SetActionId(dwAction);
            m_pFortressPage->SetTargetObject(dwTargetId);
            m_pFortressPage->SetTargetName(strText, NAME_COLOR_DEFAULT);
            m_pFortressPage->SetIconTexture(LString(s_szIconPlayer));
            m_resource.FindValueByKey(CONTROL_DECORATION, true)->MoveTo(rcWindow.left + DECORATION_X_PAGE,
                                                                         rcWindow.top + DECORATION_Y);
            m_pFortressPage->GetRect(&rcPage);
        }
        else
        {
            m_pCommonEnemyPage->SetVisible(1);
            m_pCommonEnemyPage->SetTarget(dwTargetId);
            m_pCommonEnemyPage->SetTargetName(strText, NAME_COLOR_DEFAULT);
            m_pCommonEnemyPage->SetIconTexture(LString(s_szIconPlayer));
            m_resource.FindValueByKey(CONTROL_DECORATION, true)->MoveTo(rcWindow.left + DECORATION_X_PAGE,
                                                                         rcWindow.top + DECORATION_Y);
            m_pCommonEnemyPage->GetRect(&rcPage);
        }
    }
    else if ( pObject->IsKindOf(&g_CICUserRuntimeClass) )
    {
        if ( pCharactor->GetObjectKind() == CICharactor::KIND_DEFAULT )
        {
            m_pPlayerPage->SetVisible(1);
            m_pPlayerPage->SetTarget(dwTargetId);
            m_pPlayerPage->GetRect(&rcPage);
        }
        else
        {
            m_pJobPlayerPage->SetVisible(1);
            m_pJobPlayerPage->SetTarget(dwTargetId);
            m_pJobPlayerPage->GetRect(&rcPage);
        }
        // The open target menu takes the player's name.
        const DWORD NIF_TARGET_MENU = 174;
        CNIFWnd* pMenu = g_NInterfaceResource.GetInterface(NIF_TARGET_MENU);
        if ( pMenu && pMenu->IsVisible() )
            static_cast<CNIFTargetMenu*>(g_NInterfaceResource.GetInterface(NIF_TARGET_MENU))->SetTargetName(pObject->m_strName);
        bShowBuffs = true;
    }
    else if ( pObject->IsKindOf(&g_CICATStructRuntimeClass) )
    {
        LWString strName;
        GetDisplayName(pObject, pRecord, &strName);
        const STypeID type = g_GlobalDataManager.GetTIDFromObjectID(pObject->m_dwRefObjId);
        if ( type.IsTypeId_1_2_5_6() || type.IsTypeId_1_2_4_3() )
        {
            // A structure (2: may be deleted during the war) or a summoned guard (3).
            m_pFortressPage->SetVisible(1);
            m_pFortressPage->SetActionId(type.IsTypeId_1_2_5_6()
                                         ? CIFTargetWindowFortressStructure::ACTION_DELETE_STRUCTURE_2
                                         : CIFTargetWindowFortressStructure::ACTION_DISMISS_SUMMONED);
            m_pFortressPage->SetTargetObject(dwTargetId);
            m_pFortressPage->SetTargetName(strName, NAME_COLOR_DEFAULT);
            m_pFortressPage->SetIconTexture(LString(s_szIconNormal));
            m_resource.FindValueByKey(CONTROL_DECORATION, true)->MoveTo(rcWindow.left + DECORATION_X_PAGE,
                                                                         rcWindow.top + DECORATION_Y);
            m_pFortressPage->GetRect(&rcPage);
        }
        else
        {
            m_pCommonEnemyPage->SetVisible(1);
            m_pCommonEnemyPage->SetTarget(dwTargetId);
            m_pCommonEnemyPage->SetTargetName(strName, NAME_COLOR_DEFAULT);
            m_pCommonEnemyPage->SetIconTexture(LString(s_szIconNormal));
            m_pCommonEnemyPage->GetRect(&rcPage);
        }
    }

    // Centred at the top of the screen.
    const int nLeft = (GetCurrentDisplayConfig()->nScreenWidth - rcPage.right) >> 1;
    MoveTo(nLeft, WINDOW_TOP);
    if ( bShowBuffs )
    {
        // The buff viewer right under the page, refreshed every second.
        if ( !m_pBuffViewer->IsVisible() )
            m_pBuffViewer->SetVisible(1);
        m_pBuffViewer->MoveTo(nLeft, rcPage.bottom + rcPage.top + 1);
        EffectVector effects;
        pCharactor->CollectAttachedEffectInfos(&effects);
        SetTargetStatusIcons(&effects, pCharactor->m_dwAbnormalMask, pCharactor);
        AddTimer(TIMER_BUFFS, BUFF_REFRESH_MS);
    }
    else
    {
        KillTimer(TIMER_BUFFS);
    }
    SetVisible(g_pCGInterface->m_bHideStatusBars ? 0 : 1);
}
