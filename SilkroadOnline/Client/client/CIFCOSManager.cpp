#include "CIFCOSManager.h"
#include "CIFCOSStatus.h"
#include "CIFCOSCommand.h"
#include "CIFCOS.h"
#include "CIFCOSInfo.h"
#include "CIFPlayerMiniInfo.h"
#include "CNIFUnderMenuBar.h"
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // g_Game (the debug switch), GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCOSDataMgr.h"
#include "SCOSInfo.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_fElapsedTime / g_dwElapsedTime
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EECA94 (registered at 0xD74070): "CIFCOSManager", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFCOSManagerRuntimeClass("CIFCOSManager", CIFCOSManager::CreateObject,
                                              CIFCOSManager::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFCOSManager), 0);

namespace
{
    // SCOSInfo::byType.
    const BYTE  COS_TYPE_RIDING         = 1;
    const BYTE  COS_TYPE_ATTACK_PET     = 3;
    const BYTE  COS_TYPE_MERCENARY      = 4;

    // The status panels: 44 x 56, in a row from (screen width - 172, 2) leftwards.
    const int   STATUS_CX               = 44;
    const int   STATUS_CY               = 56;
    const int   STATUS_RIGHT_MARGIN     = 172;
    const int   STATUS_TOP              = 2;
    const int   STATUS_STEP             = 48;

    const int   WND_PLAYER_MINI_INFO    = 11;
    const int   WND_COS                 = 120;      // CIFCOS (0x799350)
    const DWORD NIF_UNDER_MENU_BAR      = 175;
    const BYTE  COS_WND_TAB_STATUS      = 3;

    // CIFCOSCommand::ExecuteCommand: the toggle action by the COS state.
    const BYTE  COMMAND_TOGGLE_ON       = 4;
    const BYTE  COMMAND_TOGGLE_OFF      = 5;
    const BYTE  COMMAND_ARG_NONE        = 255;

    CCOSDataMgr* CosData()
    {
        return g_pLocalPlayer->GetCosDataMgr();
    }
    bool DebugLog()
    {
        return g_Game.m_settings.bLodDebug != 0;   // the settings accessor 0x4F9CA0 (+0x12F)
    }
    CIFCOS* CosWnd()
    {
        return static_cast<CIFCOS*>(g_pCGInterface->m_windows.FindValueByKey(WND_COS, true));   // 0x799350
    }
    CIFPlayerMiniInfo* PlayerMiniInfo()
    {
        return static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO));
    }
}

// 0x8119F0
CIFCOSManager::CIFCOSManager()   // : CIFWnd() (0x654520)
    : m_bCleared(1)
    , m_nNextControlId(0)
{
}

// 0x811900 (scalar deleting 0x811AA0): the command map and the status list, then ~CIFWnd (0x653720).
CIFCOSManager::~CIFCOSManager()
{
}

// 0x811AC0
CIFCOSManager* CIFCOSManager::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCOSManager));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCOSManager();
}

// deleter of the record (0x80F010, identical-code-folded with CIFOListCtrl::DestroyObject)
void CIFCOSManager::DestroyObject(CIFCOSManager* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCOSManager();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x8119C0)
void* CIFCOSManager::GetClassMetadataAddress()
{
    return &g_CIFCOSManagerRuntimeClass;
}

// slot 1 (0x8119E0): the dword at record+0x0C (0xEECAA0).
INT_PTR CIFCOSManager::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCOSManagerRuntimeClass.pParent;
}

// slot 10 (0x80F050)
char CIFCOSManager::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 12 (0x810560)
void CIFCOSManager::UpdateChildrenAndOrder()
{
    if ( !g_pLocalPlayer )
        return;
    if ( !m_bCleared )
        ClearCOSInterfaces();
    CCOSDataMgr::CosMap& mapCos = CosData()->m_mapCos;
    for ( CCOSDataMgr::CosMap::iterator it = mapCos.begin(); it != mapCos.end(); ++it )
    {
        SCOSInfo* pCos = it->second;
        if ( !pCos || pCos->byType != COS_TYPE_ATTACK_PET )
            continue;
        if ( !pCos->UpdateResourceDecay(g_fElapsedTime, (int)g_dwElapsedTime) )
            continue;
        CIFCOS* pCosWnd = CosWnd();
        DWORD dwShownCosId;
        if ( pCosWnd && *pCosWnd->GetCosId(&dwShownCosId) == pCos->dwCosId && pCosWnd->GetInfoWnd() )
            pCosWnd->GetInfoWnd()->UpdateHunger();
    }
}

// 0x8103E0
void CIFCOSManager::ClearCOSInterfaces()
{
    m_bCleared = 1;
    if ( !m_mapCommand.empty() )
    {
        for ( CommandMap::iterator it = m_mapCommand.begin(); it != m_mapCommand.end(); ++it )
            CGWnd::ScheduleWindowDelete(it->second);
        m_mapCommand.clear();
    }
    if ( !m_lstStatus.empty() )
    {
        for ( StatusList::iterator it = m_lstStatus.begin(); it != m_lstStatus.end(); ++it )
        {
            (*it)->ClearPet();
            CGWnd::ScheduleWindowDelete(*it);
        }
        m_lstStatus.clear();
    }
    if ( g_pLocalPlayer )
        CosData()->DeleteAllCos();
    m_nNextControlId = 0;
}

// 0x810660
void CIFCOSManager::ArrangeStatusWindows()
{
    int x = GetCurrentDisplayConfig()->nScreenWidth - STATUS_RIGHT_MARGIN;
    for ( StatusList::iterator it = m_lstStatus.begin(); it != m_lstStatus.end(); ++it, x -= STATUS_STEP )
        (*it)->MoveTo(x, STATUS_TOP);
}

// 0x8106C0
CIFCOSStatus* CIFCOSManager::FindCOSWindowByCOSId(DWORD dwCosId)
{
    for ( StatusList::iterator it = m_lstStatus.begin(); it != m_lstStatus.end(); ++it )
    {
        if ( (*it)->GetCosId() == dwCosId )
            return *it;
    }
    return NULL;
}

// 0x810C90
bool CIFCOSManager::CreateCOSStatusWindow(DWORD dwCosId)
{
    const RECT rc = { 0, 0, STATUS_CX, STATUS_CY };
    CIFCOSStatus* pStatus = static_cast<CIFCOSStatus*>(
        CGWnd::CreateWnd(this, &g_CIFCOSStatusRuntimeClass, &rc, ++m_nNextControlId, 0));
    if ( !pStatus->SetPet(dwCosId) )
    {
        CGWnd::ScheduleWindowDelete(pStatus);
        return false;
    }
    m_lstStatus.push_back(pStatus);
    ArrangeStatusWindows();
    return true;
}

// 0x810D50
void CIFCOSManager::RemoveCOSStatusWindow(DWORD dwCosId)
{
    for ( StatusList::iterator it = m_lstStatus.begin(); it != m_lstStatus.end(); ++it )
    {
        CIFCOSStatus* pStatus = *it;
        if ( pStatus->GetCosId() != dwCosId )
            continue;
        pStatus->ClearPet();
        CGWnd::ScheduleWindowDelete(pStatus);
        m_lstStatus.erase(it);
        ArrangeStatusWindows();
        return;
    }
}

// 0x810DF0
bool CIFCOSManager::CreateCOSControlWindow(DWORD dwCosId)
{
    const RECT rc = { 0, 0, 0, 0 };
    CIFCOSCommand* pCommand = static_cast<CIFCOSCommand*>(
        CGWnd::CreateWnd(this, &g_CIFCOSCommandRuntimeClass, &rc, ++m_nNextControlId, 0));
    if ( !pCommand->SetPet(dwCosId) )
    {
        CGWnd::ScheduleWindowDelete(pCommand);
        return false;
    }
    m_mapCommand.insert(CommandMap::value_type(dwCosId, pCommand));
    return true;
}

// 0x810E80
void CIFCOSManager::RemoveCOSControlWindow(DWORD dwCosId)
{
    CommandMap::iterator it = m_mapCommand.find(dwCosId);
    if ( it == m_mapCommand.end() )
        return;
    CGWnd::ScheduleWindowDelete(it->second);
    m_mapCommand.erase(it);
}

// 0x810EF0
CIFCOSCommand* CIFCOSManager::FindCOSControlWindow(DWORD dwCosId)
{
    CommandMap::iterator it = m_mapCommand.find(dwCosId);
    if ( it == m_mapCommand.end() )
        return NULL;
    return it->second;
}

// 0x810F50
BYTE CIFCOSManager::GetActiveCOSControlState()
{
    CIFCOSCommand* pCommand = FindCOSControlWindow(CosData()->m_dwCurrentCosId);
    return pCommand ? pCommand->m_bExpanded : 0;
}

// 0x810FD0
BYTE CIFCOSManager::SetActiveCOS(DWORD dwCosId)
{
    CCOSDataMgr* pCosData = CosData();
    const DWORD dwPreviousId = pCosData->m_dwCurrentCosId;
    if ( dwPreviousId == dwCosId )
        return 1;
    if ( !pCosData->FindCos(dwCosId) )
        return 0;
    pCosData->m_dwCurrentCosId = dwCosId;
    if ( FindCOSControlWindow(dwCosId) )
        FindCOSControlWindow(dwCosId)->RefreshCommandTooltips();

    // The new active panel shows its details frame, the previous one hides it.
    int nChanged = 0;
    for ( StatusList::iterator it = m_lstStatus.begin(); it != m_lstStatus.end(); ++it )
    {
        CIFCOSStatus* pStatus = *it;
        if ( pStatus->GetCosId() == dwCosId )
        {
            pStatus->SetDetailsVisible(true);
            if ( !dwPreviousId )
                break;
        }
        else if ( pStatus->GetCosId() == dwPreviousId )
        {
            pStatus->SetDetailsVisible(false);
        }
        else
        {
            continue;
        }
        if ( ++nChanged == 2 )
            break;
    }

    if ( FindCOSControlWindow(dwPreviousId) )
        FindCOSControlWindow(dwPreviousId)->SetCommandBarVisible(0);
    if ( FindCOSControlWindow(dwCosId) )
        FindCOSControlWindow(dwCosId)->SetCommandBarVisible(1);
    if ( CosWnd() )
        CosWnd()->SetCosId(dwCosId, COS_WND_TAB_STATUS);
    return 1;
}

// 0x811130
BYTE CIFCOSManager::SelectCOSByType(BYTE byType)
{
    CCOSDataMgr* pCosData = CosData();
    SCOSInfo* pActive = pCosData->FindCos(pCosData->m_dwCurrentCosId);
    if ( !pActive )
        return 0;
    if ( pActive->byType == byType )
        return 1;
    if ( pCosData->m_mapCos.size() > 1 )
    {
        for ( CCOSDataMgr::CosMap::iterator it = pCosData->m_mapCos.begin(); it != pCosData->m_mapCos.end(); ++it )
        {
            if ( it->second && it->second->byType == byType )
                return SetActiveCOS(it->second->dwCosId);
        }
    }
    return 0;
}

// 0x811200
void CIFCOSManager::SelectNextCOS()
{
    CCOSDataMgr* pCosData = CosData();
    if ( pCosData->m_mapCos.size() <= 1 )
        return;
    const DWORD dwActiveId = pCosData->m_dwCurrentCosId;
    for ( StatusList::iterator it = m_lstStatus.begin(); it != m_lstStatus.end(); ++it )
    {
        if ( (*it)->GetCosId() != dwActiveId )
            continue;
        ++it;
        if ( it == m_lstStatus.end() )
            it = m_lstStatus.begin();
        SetActiveCOS((*it)->GetCosId());
        return;
    }
}

// 0x811310
void CIFCOSManager::RelayToActiveCOSControl(BYTE byCommand, BYTE byArg)
{
    CIFCOSCommand* pCommand = FindCOSControlWindow(CosData()->m_dwCurrentCosId);
    if ( pCommand )
        pCommand->ExecuteCommand(byCommand, byArg);
}

// 0x811350
void CIFCOSManager::ToggleActiveCOSAction()
{
    CCOSDataMgr* pCosData = CosData();
    CIFCOSCommand* pCommand = FindCOSControlWindow(pCosData->m_dwCurrentCosId);
    SCOSInfo* pCos = pCosData->FindCos(pCosData->m_dwCurrentCosId);
    if ( !pCos || !pCommand )
        return;
    pCommand->ExecuteCommand(pCos->IsStateTwoOrThree() ? COMMAND_TOGGLE_ON : COMMAND_TOGGLE_OFF, COMMAND_ARG_NONE);
}

// 0x8113D0
void CIFCOSManager::RelayFlagToActiveCOSControl(BYTE byCommand)
{
    CIFCOSCommand* pCommand = FindCOSControlWindow(CosData()->m_dwCurrentCosId);
    if ( pCommand )
        pCommand->RefreshCommandButtons(byCommand);
}

// 0x811410
void CIFCOSManager::RefreshCOSControls()
{
    if ( !g_pLocalPlayer )
        return;
    for ( StatusList::iterator it = m_lstStatus.begin(); it != m_lstStatus.end(); ++it )
    {
        CIFCOSCommand* pCommand = FindCOSControlWindow((*it)->GetCosId());
        if ( pCommand )
            pCommand->ArrangeCommandButtons();
    }
}

// 0x811500
void CIFCOSManager::AddCOS(CMsgStreamBuffer* pMsg)
{
    CCOSDataMgr* pCosData = CosData();
    DWORD dwCosId;
    pCosData->ReadCosInfo(&dwCosId, pMsg);
    if ( m_lstStatus.empty() )
        SetVisible(1);

    SCOSInfo* pCos = pCosData->FindCos(dwCosId);
    if ( pCos && pCos->byType == COS_TYPE_MERCENARY )
    {
        // Only the first mercenary gets panels.
        if ( DebugLog() )
            g_pCGInterface->ShowSystemMessageFormat(0, L"--> Create Mercenary Interface %d", dwCosId);
        if ( pCosData->CountCosByType(COS_TYPE_MERCENARY) > 1 )
            return;
        pCosData->m_dwField14 = dwCosId;
    }

    if ( !CreateCOSStatusWindow(dwCosId) || !CreateCOSControlWindow(dwCosId) )
    {
        if ( DebugLog() )
            g_pCGInterface->ShowSystemMessageFormat(0, L"--> Failed COS Interface %d", dwCosId);
        return;
    }
    SetActiveCOS(dwCosId);
    if ( pCosData->FindCos(dwCosId)->byType == COS_TYPE_ATTACK_PET )
        PlayerMiniInfo()->ShowPetMiniInfo(1, dwCosId);
    if ( DebugLog() )
    {
        g_pCGInterface->ShowSystemMessageFormat(0, L"--> Create COS Interface %d", dwCosId);
        g_pCGInterface->ShowSystemMessageFormat(0, IsVisible() ? L"--> this Show" : L"--> this Hide");
        g_pCGInterface->ShowSystemMessageFormat(0, m_lstStatus.back()->IsVisible() ? L"--> COSStatus Show"
                                                                                   : L"--> COSStatus Hide");
    }
}

// 0x8116F0
void CIFCOSManager::RemoveCOS(DWORD dwCosId)
{
    CCOSDataMgr* pCosData = CosData();
    SCOSInfo* pCos = pCosData->FindCos(dwCosId);
    if ( !pCos )
    {
        pCosData->DeleteCos(dwCosId);
        return;
    }
    if ( pCos->byType == COS_TYPE_ATTACK_PET )
        PlayerMiniInfo()->ShowPetMiniInfo(0, 0);
    else if ( pCos->byType == COS_TYPE_RIDING )
        g_pLocalPlayer->m_byUnknown50E = 0;   // inline setter 0x9C7A70
    if ( DebugLog() )
        g_pCGInterface->ShowSystemMessageFormat(0, L"--> Delete COS Interface %d", dwCosId);

    if ( pCos->byType == COS_TYPE_MERCENARY )
    {
        // The mercenaries share the panels of the first one (CCOSDataMgr::m_dwField14).
        if ( pCosData->CountCosByType(COS_TYPE_MERCENARY) > 1 )
        {
            pCosData->DeleteCos(dwCosId);
            return;
        }
        pCosData->DeleteCos(dwCosId);
        const DWORD dwPanelCosId = pCosData->m_dwField14;
        RemoveCOSStatusWindow(dwPanelCosId);
        RemoveCOSControlWindow(dwPanelCosId);
    }
    else
    {
        RemoveCOSStatusWindow(dwCosId);
        RemoveCOSControlWindow(dwCosId);
        pCosData->DeleteCos(dwCosId);
    }

    if ( !pCosData->m_mapCos.empty() )
    {
        if ( !m_lstStatus.empty() )
            SetActiveCOS(m_lstStatus.front()->GetCosId());
        return;
    }
    ClearCOSInterfaces();
    SetVisible(0);
    pCosData->m_dwCurrentCosId = 0;   // inline 0x99DE30
    static_cast<CNIFUnderMenuBar*>(g_NInterfaceResource.GetInterface(NIF_UNDER_MENU_BAR))->RefreshSkillShortcuts();
}
