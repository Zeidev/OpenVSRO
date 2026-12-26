#include "CIFFortressMap.h"
#include "CIFWorldMap.h"
#include "CIFMessageBox.h"
#include "CIFButton.h"
#include "CIFStatic.h"
#include "CIFHelperBubbleWindow.h"
#include "CMessageBoxManager.h"
#include "CGFontTexture.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CCharacterDependentData.h"            // g_charDependentData (the guild roles)
#include "CICPlayer.h"                          // g_pLocalPlayer / g_dwLocalPlayerGID
#include "SEventZoneRecord.h"
#include "SStructNameRecord.h"
#include "SMapMarker.h"
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIFCheckConfirmWnd.h"
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBD98 (registered at 0xD708D0): "CIFFortressMap", sizeof 0x8D8, base CIFMainFrame.
SGWndRuntimeClass g_CIFFortressMapRuntimeClass("CIFFortressMap", CIFFortressMap::CreateObject,
                                               CIFFortressMap::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                               sizeof(CIFFortressMap), 0);

// 0xDB683C: the CIFFortressMap message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFFortressMap, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 61, 61, MSGSIG_V, CIFFortressMap::OnConstructClicked)                 // 0x75C3B0
    MSGMAP_ENTRY(0x1, 0x0, 62, 62, MSGSIG_V, CIFFortressMap::OnRepairClicked)                    // 0x75C530
    MSGMAP_ENTRY(0x1, 0x0, 63, 63, MSGSIG_V, CIFFortressMap::OnUpgradeClicked)                   // 0x75C750
    MSGMAP_ENTRY(0x8073, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFFortressMap::OnUpgradeTypeSelected) // 0x75C990
    MSGMAP_ENTRY(0x8075, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFFortressMap::OnMessageBoxAnswer)  // 0x75BF70
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout = "resinfo\\iffortressmap.txt";

    const int    MSGBOX_ANSWER_YES      = 1;
    // The repair cost ratio (the structure NPC's repair cost per HP) is clamped to [1, 1e38].
    const double REPAIR_RATIO_MIN       = 1.0;
    const double REPAIR_RATIO_MAX       = 9.9999997e37;
    const DWORD  LIST_LINE_SPACING      = 8;

    // The answer box's own button layout (CIFMessageBox::m_byLayout) of the structure boxes.
    const BYTE   STRUCT_BOX_LAYOUT      = 1;

    // The structure record's values (SStructNameRecord::adwValue00).
    enum
    {
        STRUCT_REF_ID       = 0,    // the structure's NPC (character record)
        STRUCT_MAX_HP       = 2,
        STRUCT_CUR_HP       = 3,
        STRUCT_COUNTER      = 5,
    };

    CIFStatic* Static(CInterfaceResource& resource, int nId)
    {
        return static_cast<CIFStatic*>(resource.FindValueByKey(nId, true));
    }
    void EnableButton(CInterfaceResource& resource, int nId, bool bEnable)
    {
        static_cast<CIFButton*>(resource.FindValueByKey(nId, true))->SetEnabled(bEnable);
    }
    void HideHelperBubble()
    {
        if ( g_pCGInterface->GetHelperBubble() )
            g_pCGInterface->GetHelperBubble()->SetVisible(0);
    }
}

// 0x75D3D0
CIFFortressMap::CIFFortressMap()   // : CIFMainFrame() (0x816F20), m_info (0x565EC0)
    : m_dw7C4(0)
    , m_pWorldMap(NULL)
    , m_dw7CC(0)
    , m_pMessageBox(NULL)
    , m_dwFortressNpcId(0)
{
}

// 0x75D240 (scalar deleting 0x75D340): the option names, m_info (0x565C70), then ~CIFMainFrame
// (0x816F60).
CIFFortressMap::~CIFFortressMap()
{
}

// 0x75D470
CIFFortressMap* CIFFortressMap::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressMap));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressMap();
}

// 0x75BE60
void CIFFortressMap::DestroyObject(CIFFortressMap* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressMap();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x75D280)
void* CIFFortressMap::GetClassMetadataAddress()
{
    return &g_CIFFortressMapRuntimeClass;
}

// slot 1 (0x75D2A0): the dword at record+0x0C (0xEEBDA4).
INT_PTR CIFFortressMap::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFortressMapRuntimeClass.pParent;
}

// slot 3 (0x75BE80)
void* CIFFortressMap::GetSharedDispatchMetadata()
{
    return &g_CIFFortressMapMessageMap;
}

// slot 5 (0x75D360)
void CIFFortressMap::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_STRUCT_COUNTER )
        return;
    LMap<BYTE, SStructNameRecord*>::Type* pStructures = g_GlobalDataManager.GetStructureMap();
    for ( LMap<BYTE, SStructNameRecord*>::Type::iterator it = pStructures->begin(); it != pStructures->end(); ++it )
    {
        if ( it->second->dwValue1C )
            --it->second->dwValue1C;
    }
}

// slot 10 (0x75D4E0)
char CIFFortressMap::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("StructureInfo"), this);
    m_pWorldMap = static_cast<CIFWorldMap*>(m_resource.FindValueByKey(CONTROL_WORLD_MAP, true));

    const LWString strFortress = g_GlobalDataManager.GetGameWorldConfigString((WORD)g_pLocalPlayer->GetAreaId(),
                                                                              LWString(L"REF_SIEGE_FORTRESS"));
    m_info.dwSenderId = g_GlobalDataManager.FindMapCategoryIdByName(strFortress);

    static const wchar_t* const s_apszUpgradeTypes[UPGRADE_TYPE_COUNT] =
    {
        L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_LIGTHNING",
        L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_BLAZE",
        L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_FREEZING",
        L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_DARK",
    };
    for ( int i = 0; i < UPGRADE_TYPE_COUNT; ++i )
        m_vecUpgradeTypeNames.push_back(*g_TextStringManager.GetText(s_apszUpgradeTypes[i]));

    RefreshStructureActions();
    return 1;
}

// slot 23 (0x75BFE0)
int CIFFortressMap::SetVisible(unsigned char bVisible)
{
    HideHelperBubble();
    if ( bVisible )
    {
        AddTimer(TIMER_STRUCT_COUNTER, STRUCT_COUNTER_TICK_MS);
        return CIFMainFrame::SetVisible(bVisible);
    }
    CloseMessageBox();
    KillTimer(TIMER_STRUCT_COUNTER);
    return CIFMainFrame::SetVisible(bVisible);
}

// slot 38 (0x75BE90)
void CIFFortressMap::MoveTo(int x, int y)
{
    POINT ptOld;
    GetPosition(&ptOld);
    CIFMainFrame::MoveTo(x, y);
    m_pWorldMap->UpdateViewport();
    m_pWorldMap->ScrollMap(x - ptOld.x, y - ptOld.y);
    m_pWorldMap->UpdatePlayerMapPosition(0);
}

// slot 39 (0x75C100)
void CIFFortressMap::MoveToAlias(int x, int y)
{
    CIFFortressMap::MoveTo(x, y);
}

// slot 43 (0x75BF00)
char CIFFortressMap::CloseWindow()
{
    CIFMainFrame::CloseWindow();
    g_pCGInterface->ToggleFortressMapWnd(0);
    CloseMessageBox();
    HideHelperBubble();
    KillTimer(TIMER_STRUCT_COUNTER);
    return 0;
}

void CIFFortressMap::CloseMessageBox()
{
    if ( m_pMessageBox )
    {
        g_pCGInterface->ExecuteActionAndClose(m_pMessageBox, 0, NULL);
        m_pMessageBox = NULL;
    }
}

// 0x75C070
void CIFFortressMap::RefreshWorldMap()
{
    m_pWorldMap->OnRegionChanged();
}

// 0x75C130
void CIFFortressMap::RefreshStructureActions()
{
    bool bAllowed = false;
    if ( m_pWorldMap->m_pSelectedMarker && m_pWorldMap->m_pSelectedMarker->dwID )
    {
        m_info.dwFieldB8 = m_pWorldMap->m_pSelectedMarker->dwID;
        bAllowed = g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->GetCharName())
                || g_charDependentData.IsGuildMemberWithRole4(g_pLocalPlayer->GetCharName());
    }
    if ( !bAllowed )
    {
        EnableButton(m_resource, CONTROL_CONSTRUCT, false);
        EnableButton(m_resource, CONTROL_REPAIR, false);
        EnableButton(m_resource, CONTROL_UPGRADE, false);
        return;
    }

    EnableButton(m_resource, CONTROL_REPAIR, true);
    EnableButton(m_resource, CONTROL_UPGRADE, true);
    const SEventZoneRecord* pZone = g_GlobalDataManager.FindEventZone(m_info.dwFieldB8);
    const SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)pZone->dwID);
    if ( pZone->strZoneType == L"DEFENSIVE_POSITION" )
    {
        // A defensive position is built first: built, it repairs / upgrades; not built, it constructs.
        EnableButton(m_resource, CONTROL_CONSTRUCT, true);
        bool bBuilt = false;
        if ( pStruct->byValue18 )
        {
            EnableButton(m_resource, CONTROL_CONSTRUCT, false);
            EnableButton(m_resource, CONTROL_UPGRADE, true);
            bBuilt = true;
        }
        else
        {
            EnableButton(m_resource, CONTROL_UPGRADE, false);
        }
        EnableButton(m_resource, CONTROL_REPAIR, bBuilt);
    }
    else
    {
        EnableButton(m_resource, CONTROL_CONSTRUCT, false);
    }

    if ( pStruct->adwValue00[STRUCT_MAX_HP] == pStruct->adwValue00[STRUCT_CUR_HP] )
    {
        // Full HP: nothing to repair; the upgrade needs a next level.
        EnableButton(m_resource, CONTROL_REPAIR, false);
        if ( g_GlobalDataManager.ResolveStructUpgrade(pStruct->adwValue00[STRUCT_REF_ID], -1) )
            return;
    }
    EnableButton(m_resource, CONTROL_UPGRADE, false);
}

// 0x75CB60
void CIFFortressMap::RefreshSelectedInfo()
{
    m_resource.FindValueByKey(CONTROL_OPTION_FRAME, true)->SetVisible(1);
    if ( !m_pWorldMap->m_pSelectedMarker )
    {
        m_resource.FindValueByKey(CONTROL_STRUCT_NAME, true)->SetText(L"");
        m_resource.FindValueByKey(CONTROL_STRUCT_STATE, true)->SetText(L"");
        m_resource.FindValueByKey(CONTROL_STRUCT_RANK, true)->SetText(L"");
        m_resource.FindValueByKey(CONTROL_STRUCT_HP, true)->SetText(L"");
        m_resource.FindValueByKey(CONTROL_STRUCT_COUNTER, true)->SetText(L"");
        m_resource.FindValueByKey(CONTROL_STRUCT_OPTION, true)->SetText(L"");
        RefreshStructureActions();
        return;
    }

    m_info.byField98 = 0;
    const SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)m_pWorldMap->m_pSelectedMarker->dwID);
    const DWORD dwNextLevel = g_GlobalDataManager.ResolveStructUpgrade(pStruct->adwValue00[STRUCT_REF_ID], -1);
    LWString strName = *g_TextStringManager.GetText(pStruct->strNameKey);
    if ( !dwNextLevel )
        strName.append(*g_TextStringManager.GetText(L"UIIT_STT_FORT_BATTLEAIDE_UPGRADE_MAX"));
    m_resource.FindValueByKey(CONTROL_STRUCT_NAME, true)->SetText(strName.c_str());

    // The state: intact, damaged or destroyed (only a built structure with a counter has one).
    const int nCurHP = (int)pStruct->adwValue00[STRUCT_CUR_HP];
    CIFWnd* pState = m_resource.FindValueByKey(CONTROL_STRUCT_STATE, true);
    if ( nCurHP > 0 && pStruct->adwValue00[STRUCT_MAX_HP] == (DWORD)nCurHP )
        pState->SetText(g_TextStringManager.GetText(L"UIIT_STT_FORT_BATTLEAIDE_STRUCTSTATUS_01")->c_str());
    else if ( !pStruct->byValue18 || !pStruct->adwValue00[STRUCT_COUNTER] )
        pState->SetText(L"");
    else if ( nCurHP > 0 )
        pState->SetText(g_TextStringManager.GetText(L"UIIT_STT_FORT_BATTLEAIDE_STRUCTSTATUS_02")->c_str());
    else
        pState->SetText(g_TextStringManager.GetText(L"UIIT_STT_FORT_BATTLEAIDE_STRUCTSTATUS_03")->c_str());

    Static(m_resource, CONTROL_STRUCT_RANK)->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_STT_RANK")->c_str(),
                                                              pStruct->byValue18);
    Static(m_resource, CONTROL_STRUCT_HP)->SetTextFormatted(L"%d/%d", pStruct->adwValue00[STRUCT_CUR_HP],
                                                            pStruct->adwValue00[STRUCT_MAX_HP]);
    Static(m_resource, CONTROL_STRUCT_COUNTER)->SetTextFormatted(L"%d", pStruct->adwValue00[STRUCT_COUNTER]);

    // The option text wraps at the option control's width.
    CIFWnd* pOption = m_resource.FindValueByKey(CONTROL_STRUCT_OPTION, true);
    RECT rcOption;   // {x, y, cx, cy}
    pOption->GetRect(&rcOption);
    pOption->FontTexture().SetMaxWidth(rcOption.right);
    pOption->FontTexture().SetLineSpacing(LIST_LINE_SPACING);
    if ( !pStruct->strText40.empty() )
    {
        m_resource.FindValueByKey(CONTROL_OPTION_FRAME, true)->SetVisible(1);
        pOption->SetVisible(1);
        pOption->SetText(g_TextStringManager.GetText(pStruct->strText40)->c_str());
    }
    else
    {
        m_resource.FindValueByKey(CONTROL_OPTION_FRAME, true)->SetVisible(0);
        pOption->SetVisible(0);
    }
    m_pWorldMap->EnableRefreshTimer(true);
    RefreshStructureActions();
}

// 0x75D740
void CIFFortressMap::OnFortressInfoReceived(const SUIEventInfo* pInfo)
{
    m_dwFortressNpcId = pInfo->dwField00;
    m_info = *pInfo;   // operator= 0x644790
}

void CIFFortressMap::ShowStructureBox(int nMsgType)
{
    m_pMessageBox = g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(this, nMsgType, 0, g_dwLocalPlayerGID,
                                                                            LWString(L""));
    if ( !m_pMessageBox )
        return;
    const SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)m_info.dwFieldB8);
    const SCharacterRecord* pNpc = g_GlobalDataManager.GetCharacterData(pStruct->adwValue00[STRUCT_REF_ID]);
    const LWString strName = *g_TextStringManager.GetText(pStruct->strNameKey);
    m_pMessageBox->SetFortressActionMessage(strName, (int)pNpc->adwExt264[0], (int)pNpc->adwExt264[1]);
    m_pMessageBox->AddToTopLevelList();
}

// 0x75C3B0
void CIFFortressMap::OnConstructClicked()
{
    m_info.byType = UI_EVENT_STRUCT_BUILD;
    if ( !m_pWorldMap->m_pSelectedMarker || !m_pWorldMap->m_pSelectedMarker->dwID )
        return;
    m_info.dwFieldB8 = m_pWorldMap->m_pSelectedMarker->dwID;
    ShowStructureBox(CIFMessageBox::MSGBOX_FORT_STRUCTURE);
}

// 0x75C530
void CIFFortressMap::OnRepairClicked()
{
    m_info.byType = UI_EVENT_STRUCT_REPAIR;
    if ( !m_pWorldMap->m_pSelectedMarker || !m_pWorldMap->m_pSelectedMarker->dwID )
        return;
    m_info.dwFieldB8 = m_pWorldMap->m_pSelectedMarker->dwID;
    m_pMessageBox = g_pCGInterface->GetMessageBoxManager()->CreateMessageBox(this, CIFMessageBox::MSGBOX_FORT_AIDE_REPAIR,
                                                                            0, g_dwLocalPlayerGID, LWString(L""));
    if ( !m_pMessageBox )
        return;

    // The cost: the missing HP at the NPC's repair cost per max HP (ratio clamped to [1, 1e38]); a
    // destroyed structure counts as 1 HP and adds the revive cost.
    const SStructNameRecord* pStruct = g_GlobalDataManager.FindStructure((BYTE)m_info.dwFieldB8);
    const int nMaxHP = (int)pStruct->adwValue00[STRUCT_MAX_HP];
    int nCurHP = (int)pStruct->adwValue00[STRUCT_CUR_HP];
    const SCharacterRecord* pNpc = g_GlobalDataManager.GetCharacterData(pStruct->adwValue00[STRUCT_REF_ID]);
    int nBaseCost = 0;
    if ( !nCurHP )
    {
        nBaseCost = (int)pNpc->dwCostRevive;
        nCurHP = 1;
    }
    const int nMissingHP = nMaxHP - nCurHP;
    if ( nMissingHP <= 0 )
        nBaseCost = 0;
    double dRatio = (double)pNpc->dwCostRepair / (double)nMaxHP;
    if ( dRatio < REPAIR_RATIO_MIN )
        dRatio = REPAIR_RATIO_MIN;
    else if ( dRatio >= REPAIR_RATIO_MAX )
        dRatio = REPAIR_RATIO_MAX;
    const int nCost = (int)(__int64)((double)nMissingHP * dRatio) + nBaseCost;

    const LWString strName = *g_TextStringManager.GetText(pStruct->strNameKey);
    m_pMessageBox->SetFortressActionMessage(strName, nCost, 0);
    m_pMessageBox->AddToTopLevelList();
}

// 0x75C750
void CIFFortressMap::OnUpgradeClicked()
{
    m_info.byType = UI_EVENT_STRUCT_BUILD;
    if ( !m_pWorldMap->m_pSelectedMarker || !m_pWorldMap->m_pSelectedMarker->dwID )
        return;
    m_info.dwFieldB8 = m_pWorldMap->m_pSelectedMarker->dwID;
    const SEventZoneRecord* pZone = g_GlobalDataManager.FindEventZone(m_info.dwFieldB8);
    if ( pZone->strZoneType.compare(0, pZone->strZoneType.size(), L"GUARD_TOWER", 11) != 0
      || g_GlobalDataManager.FindStructure((BYTE)m_info.dwFieldB8)->byValue18 != 1 )
    {
        m_info.byField98 = 0;
        ShowStructureBox(CIFMessageBox::MSGBOX_FORT_STRUCTURE2);
        return;
    }
    // A guard tower of rank 1 chooses its upgrade type (OnUpgradeTypeSelected).
    g_pCGInterface->ShowCheckConfirm(1);
    static_cast<CIFCheckConfirmWnd*>(g_pCGInterface->GetCheckConfirmWindow())->SetCaption(LWString(g_TextStringManager.GetText(L"UIIT_PAG_FORT_BATTLEAIDE_UPGRADETYPE")->c_str()));
    static_cast<CIFCheckConfirmWnd*>(g_pCGInterface->GetCheckConfirmWindow())->SetOptions(&m_vecUpgradeTypeNames);
}

// 0x75C990
int CIFFortressMap::OnUpgradeTypeSelected(int nType, int /*nParam2*/)
{
    if ( nType >= 0 && nType < UPGRADE_TYPE_COUNT )
        m_info.byField98 = (BYTE)nType;
    ShowStructureBox(CIFMessageBox::MSGBOX_FORT_STRUCTURE2);
    g_pCGInterface->ShowCheckConfirm(0);
    m_dw7CC = 0;
    return 0;
}

// 0x75BF70
int CIFFortressMap::OnMessageBoxAnswer(int /*nParam1*/, int nAnswer)
{
    if ( m_pMessageBox->m_byLayout == STRUCT_BOX_LAYOUT
      && m_pMessageBox->m_nMsgType >= CIFMessageBox::MSGBOX_FORT_AIDE_REPAIR
      && m_pMessageBox->m_nMsgType <= CIFMessageBox::MSGBOX_FORT_STRUCTURE2
      && nAnswer == MSGBOX_ANSWER_YES )
    {
        g_InterfaceNetSender.SendUIEvent(&m_info);
    }
    CloseMessageBox();
    return 1;
}
