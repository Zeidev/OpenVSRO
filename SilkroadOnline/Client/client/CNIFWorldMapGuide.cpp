#include "CNIFWorldMapGuide.h"
#include "CNIFWorldMap.h"
#include "CNIFWorldMapGuideMainSlot.h"
#include "CNIFWorldMapGuideSubSlot.h"
#include "CIFSelectableArea.h"                  // g_CIFSelectableAreaRuntimeClass
#include "CIFScrollManager.h"                   // g_CIFScrollManagerRuntimeClass
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CWorldMapGuideData.h"
#include "SWorldMapGuideSection.h"
#include "WorldMap_LocalInfo.h"
#include "WorldMap_MapInfo.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/SObjectDefinition.h"             // byCountry
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // malloc / free
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE935C: "CNIFWorldMapGuide", sizeof 0xC08, base CNIFFrame (registered at 0xD6A240).
SGWndRuntimeClass g_CNIFWorldMapGuideRuntimeClass("CNIFWorldMapGuide", CNIFWorldMapGuide::CreateObject,
                                                  CNIFWorldMapGuide::DestroyObject, &g_CNIFFrameRuntimeClass,
                                                  sizeof(CNIFWorldMapGuide), 0);

// 0xD99DDC: the CNIFWorldMapGuide message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFWorldMapGuide, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFWorldMapGuide::OnBindControls)     // 0x6290D0
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CNIFWorldMapGuide::OnCategorySelected)              // 0x628E40
    MSGMAP_ENTRY(0x2, 0x806C, 80, 80, MSGSIG_V_MESSAGE_HWND, CNIFWorldMapGuide::OnEntryExpand)     // 0x628850
    MSGMAP_ENTRY(0x2, 0x806D, 80, 80, MSGSIG_V_MESSAGE_HWND, CNIFWorldMapGuide::OnEntrySelected)   // 0x628F10
END_MSGMAP()

namespace
{
    const int   kCategoryIdStep       = 100;   // the control id of a category button: 100 * its kind
    const DWORD kDungeonMapIdFirst    = 2000;  // map ids above are dungeons
    const int   kMapCellSize          = 32;    // the world map's pixels per region
    const DWORD kMonsterAreaColor     = 0x80E9E924;
    const DWORD kLevelFarAbove        = 0xFFFF0000;   // more than 6 levels above the player
    const DWORD kLevelAbove           = 0xFFEF8282;   // 4 .. 6 above
    const DWORD kLevelEven            = 0xFFFFFFFF;   // 0 .. 3 above
    const DWORD kLevelBelow           = 0xFF80C0E5;   // below the player

    // The country column of the local player (0 Chinese, 1 European).
    BYTE LocalPlayerCountry()
    {
        return g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;
    }

    // The auto move of the world map is suspended while the guide moves the map.
    void SuspendAutoMove(CNIFWorldMap* pWorldMap)
    {
        if ( pWorldMap->IsAutoMovePending() )
        {
            pWorldMap->SetAutoMoveSuspended(1);
            pWorldMap->SetAutoMovePending(0);
        }
    }
}

// 0x6293C0
CNIFWorldMapGuide::CNIFWorldMapGuide()   // : CNIFFrame() (0x473600)
    : m_pExpandedSlot(NULL),
      m_pSelectedEntry(NULL),
      m_apCategoryButtons(NULL),
      m_nSelectedCategory(0)
{
    m_rcSlot.left = 0;
    m_rcSlot.top = 0;
    m_rcSlot.right = 248;
    m_rcSlot.bottom = 28;
}

// 0x629230: the category buttons array is freed (CRT free); the containers free themselves; then
// ~CNIFFrame (0x473650).
CNIFWorldMapGuide::~CNIFWorldMapGuide()
{
    if ( m_apCategoryButtons )
    {
        free(m_apCategoryButtons);
        m_apCategoryButtons = NULL;
    }
}

// 0x629530
CNIFWorldMapGuide* CNIFWorldMapGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFWorldMapGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFWorldMapGuide();
}

// 0x625CA0
void CNIFWorldMapGuide::DestroyObject(CNIFWorldMapGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFWorldMapGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x629390)
void* CNIFWorldMapGuide::GetClassMetadataAddress()
{
    return &g_CNIFWorldMapGuideRuntimeClass;
}

// slot 1 (0x6293B0): the dword at record+0x0C (0xEE9368).
INT_PTR CNIFWorldMapGuide::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFWorldMapGuideRuntimeClass.pParent;
}

// slot 3 (0x625CD0)
void* CNIFWorldMapGuide::GetSharedDispatchMetadata()
{
    return &g_CNIFWorldMapGuideMessageMap;
}

// slot 4 (0x625CE0)
int CNIFWorldMapGuide::ReturnMinusOneForArgument(void* pId)
{
    const DWORD dwId = (DWORD)(UINT_PTR)pId;
    if ( dwId >= 100 && dwId < 1000 )
        return MAP_ID_CATEGORY;
    if ( dwId >= 1000 && dwId < 30000 )
        return MAP_ID_SLOT;
    return -1;
}

// slot 10 (0x625D20)
char CNIFWorldMapGuide::OnCreate(int nParam)
{
    CNIFFrame::OnCreate(nParam);
    return 1;
}

// 0x627540
void CNIFWorldMapGuide::ClearGuideEntries()
{
    m_pScrollManager->ClearItemList();
    for ( WndList::iterator it = m_listEntries.begin(); it != m_listEntries.end(); ++it )
        CGWnd::ScheduleWindowDelete(*it);
    m_listEntries.clear();
    m_mapEntriesById.clear();
    m_listExpanded.clear();
    m_pSelectedEntry = NULL;
}

// 0x627670
void CNIFWorldMapGuide::CollapseExpandedEntries()
{
    for ( SubSlotList::iterator it = m_listExpanded.begin(); it != m_listExpanded.end(); ++it )
    {
        CNIFWorldMapGuideSubSlot* pEntry = *it;
        // The scroll manager's list holds any CGWnd (typed CIFWnd* there).
        m_pScrollManager->RemoveItem(reinterpret_cast<CIFWnd*>(pEntry));
        pEntry->SetVisible(0);
    }
    m_listExpanded.clear();
    if ( m_pSelectedEntry )
        m_pSelectedEntry->SetSelected(false);
}

// 0x6279A0
void CNIFWorldMapGuide::CreateCategoryButtons()
{
    LVector<SWorldMapGuideSection*>::Type& sections = g_GlobalDataManager.m_vecGuideSections;
    m_nCategoryCount = (int)sections.size();
    // operator new in the original (malloc in this CRT); the destructor frees it with free.
    m_apCategoryButtons = static_cast<CIFSelectableArea**>(malloc(sizeof(CIFSelectableArea*) * m_nCategoryCount));

    int nIndex = 0;
    for ( LVector<SWorldMapGuideSection*>::Type::iterator it = sections.begin(); it != sections.end(); ++it, ++nIndex )
    {
        const SWorldMapGuideSection* pSection = *it;
        const int nControlId = kCategoryIdStep * pSection->nKind;
        RECT rcMargins = { 0, 10, 0, 5 };
        RECT rcButton = { 60 * nIndex + 20, 8, 56, 24 };
        CIFSelectableArea* pButton = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcButton, nControlId, 0));
        m_apCategoryButtons[nIndex] = pButton;
        pButton->SetClientMargins(&rcMargins);
        pButton->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pButton->SetFontOption(0);
        m_apCategoryButtons[nIndex] = static_cast<CIFSelectableArea*>(GetChildById(nControlId));
        if ( !pSection->strText.empty() )
        {
            m_apCategoryButtons[nIndex]->SetTooltipText(g_TextStringManager.GetText(pSection->strText));
            m_apCategoryButtons[nIndex]->AddStyle(CIFWnd::STYLE_TOOLTIP);
        }

        // "<name>.ddj" selected; "<name without its last 6 characters>off.ddj" unselected.
        LString strSelected(pSection->strCodeName);
        LString strNormal(strSelected);
        LString strOff;
        if ( strSelected.find('.', 0) != LString::npos )
        {
            strOff = strSelected.substr(0, strSelected.size() - 6);
            strOff = strOff + "off" + ".ddj";
        }
        m_apCategoryButtons[nIndex]->SetStateTextures(strNormal, strOff, LString(""));
        m_apCategoryButtons[nIndex]->SetSelected(nIndex == 0 ? 1 : 0);
    }
}

// 0x627EC0
void CNIFWorldMapGuide::BuildGuideIndexes()
{
    typedef LHashMap<LWString, CWorldMapGuideData*>::Type GuideHash;

    GuideHash& areas = g_GlobalDataManager.m_hashAreaGuide;
    for ( GuideHash::iterator it = areas.begin(); it != areas.end(); ++it )
    {
        CWorldMapGuideData* pGuide = it->second;
        const BYTE byCountry = LocalPlayerCountry();
        if ( byCountry == 1 )
            m_mapLocations.insert(GuideByKey::value_type(pGuide->m_area.nB, pGuide));
        else if ( byCountry == 0 )
            m_mapLocations.insert(GuideByKey::value_type(pGuide->m_area.nA, pGuide));
    }

    GuideHash& monsters = g_GlobalDataManager.m_hashMonsterGuide;
    for ( GuideHash::iterator it = monsters.begin(); it != monsters.end(); ++it )
    {
        CWorldMapGuideData* pGuide = it->second;
        const BYTE byCountry = LocalPlayerCountry();
        if ( byCountry == 1 )
            m_mapHunting.insert(GuideByKey::value_type(pGuide->m_monster.nB, pGuide));
        else if ( byCountry == 0 )
            m_mapHunting.insert(GuideByKey::value_type(pGuide->m_monster.nA, pGuide));
    }
}

// 0x628070
void CNIFWorldMapGuide::CreateLocationEntries()
{
    for ( GuideByKey::iterator it = m_mapLocations.begin(); it != m_mapLocations.end(); ++it )
    {
        const DWORD dwControlId = it->first;
        const SAreaGuide& area = it->second->m_area;
        LWString strName(area.strText);
        if ( !area.bSub )
        {
            m_pCurrentMainSlot = static_cast<CNIFWorldMapGuideMainSlot*>(
                CGWnd::CreateWnd(this, &g_CNIFWorldMapGuideMainSlotRuntimeClass, &m_rcSlot, dwControlId, 0));
            m_pScrollManager->InsertItem(reinterpret_cast<CIFWnd*>(m_pCurrentMainSlot), 1, 0);
            m_pCurrentMainSlot->InitializeContents(strName);
            m_mapEntriesById.insert(WndById::value_type(dwControlId, m_pCurrentMainSlot));
            m_listEntries.push_back(m_pCurrentMainSlot);
        }
        else
        {
            m_pCurrentSubSlot = static_cast<CNIFWorldMapGuideSubSlot*>(
                CGWnd::CreateWnd(this, &g_CNIFWorldMapGuideSubSlotRuntimeClass, &m_rcSlot, dwControlId, 0));
            m_pCurrentSubSlot->InitializeContents(LWString(g_TextStringManager.GetText(strName)->c_str()), 0xFFFFFFFF);
            m_pCurrentSubSlot->SetVisible(0);
            m_pCurrentMainSlot->AddSubSlot(m_pCurrentSubSlot);
            m_mapEntriesById.insert(WndById::value_type(dwControlId, m_pCurrentSubSlot));
            m_listEntries.push_back(m_pCurrentSubSlot);
        }
    }
}

// 0x628360
void CNIFWorldMapGuide::CreateHuntingEntries()
{
    for ( GuideByKey::iterator it = m_mapHunting.begin(); it != m_mapHunting.end(); ++it )
    {
        const DWORD dwControlId = it->first;
        const SMonsterGuide& monster = it->second->m_monster;
        if ( !monster.bSub )
        {
            m_pCurrentMainSlot = static_cast<CNIFWorldMapGuideMainSlot*>(
                CGWnd::CreateWnd(this, &g_CNIFWorldMapGuideMainSlotRuntimeClass, &m_rcSlot, dwControlId, 0));
            m_pScrollManager->InsertItem(reinterpret_cast<CIFWnd*>(m_pCurrentMainSlot), 1, 0);
            m_pCurrentMainSlot->InitializeContents(monster.strText);
            m_mapEntriesById.insert(WndById::value_type(dwControlId, m_pCurrentMainSlot));
            m_listEntries.push_back(m_pCurrentMainSlot);
            continue;
        }

        m_pCurrentSubSlot = static_cast<CNIFWorldMapGuideSubSlot*>(
            CGWnd::CreateWnd(this, &g_CNIFWorldMapGuideSubSlotRuntimeClass, &m_rcSlot, dwControlId, 0));
        const LWString strKey = LWString(L"SN_") + monster.strName;
        const wchar_t* pszName = g_TextStringManager.GetText(strKey)->c_str();
        const wchar_t* pszLevel = g_TextStringManager.GetText(L"UIIT_STT_LEVEL_LV")->c_str();
        wchar_t szText[256];
        swprintf_s(szText, 256, L"%s%d %s", pszLevel, (int)monster.dwObjectParam, pszName);

        // The level of the monster against the local player's.
        const int nPlayerLevel = g_pLocalPlayer->m_byLevel;
        const DWORD dwMonsterLevel = monster.dwObjectParam;
        if ( (DWORD)(nPlayerLevel + 6) < dwMonsterLevel )
            m_pCurrentSubSlot->InitializeContents(LWString(szText), kLevelFarAbove);
        else if ( (DWORD)(nPlayerLevel + 3) < dwMonsterLevel )
            m_pCurrentSubSlot->InitializeContents(LWString(szText), kLevelAbove);
        else if ( nPlayerLevel <= (int)dwMonsterLevel )
            m_pCurrentSubSlot->InitializeContents(LWString(szText), kLevelEven);
        else if ( (DWORD)(nPlayerLevel - 1) >= dwMonsterLevel )
            m_pCurrentSubSlot->InitializeContents(LWString(szText), kLevelBelow);

        m_pCurrentSubSlot->SetVisible(0);
        m_pCurrentMainSlot->AddSubSlot(m_pCurrentSubSlot);
        m_mapEntriesById.insert(WndById::value_type(dwControlId, m_pCurrentSubSlot));
        m_listEntries.push_back(m_pCurrentSubSlot);
    }
}

// 0x628850
void CNIFWorldMapGuide::OnEntryExpand(const int* /*pInfo*/, const void* /*pArgument*/)
{
    const DWORD dwControlId = CGWnd::GetMessageSenderControlId();
    const LString strUnused(" ");   // built and dropped by the original
    WndById::iterator found = m_mapEntriesById.find(dwControlId);
    if ( found == m_mapEntriesById.end() )
        return;

    CNIFWorldMapGuideMainSlot* pSlot = static_cast<CNIFWorldMapGuideMainSlot*>(found->second);
    if ( pSlot->IsExpanded() )
    {
        CollapseExpandedEntries();
        pSlot->SetExpanded(false);
    }
    else
    {
        CollapseExpandedEntries();
        if ( m_pExpandedSlot )
            m_pExpandedSlot->SetExpanded(false);
        pSlot->SetExpanded(true);
        // The entries go into the scroll manager one after the other behind the main slot.
        CGWnd* pPrevious = pSlot;
        for ( LList<CNIFWorldMapGuideSubSlot*>::Type::iterator it = pSlot->m_listSubSlots.begin();
              it != pSlot->m_listSubSlots.end(); ++it )
        {
            CNIFWorldMapGuideSubSlot* pEntry = *it;
            pEntry->SetVisible(1);
            m_pScrollManager->InsertItem(reinterpret_cast<CIFWnd*>(pEntry), 6, pPrevious->GetControlId());
            m_listExpanded.push_back(pEntry);
            pPrevious = pEntry;
        }
    }
    m_pExpandedSlot = pSlot;
}

// 0x628A20
void CNIFWorldMapGuide::FocusLocationOnMap(DWORD dwEntryId)
{
    CNIFWorldMap* pWorldMap = static_cast<CNIFWorldMap*>(GetParent());
    SuspendAutoMove(pWorldMap);

    GuideByKey::iterator found = m_mapLocations.find(dwEntryId);
    if ( found == m_mapLocations.end() )
        return;
    const SAreaGuide& area = found->second->m_area;

    if ( area.nD == 0 )
    {
        // A whole map: show it.
        const DWORD dwMapId = (DWORD)area.nE;
        if ( dwMapId > kDungeonMapIdFirst )
            pWorldMap->SelectDungeonMap(dwMapId);
        else
            pWorldMap->SelectMap(1, dwMapId);
        pWorldMap->UpdatePlayerMapPosition(0);
        return;
    }
    if ( area.nD != 1 )
        return;

    // A place of worldmap_localinfo.txt: its map, scrolled to the place.
    typedef LMap<DWORD, CWorldMap_LocalInfo*>::Type LocalInfoMap;
    LocalInfoMap& places = g_GlobalDataManager.m_mapWorldMapLocalInfo;
    for ( LocalInfoMap::iterator it = places.begin(); it != places.end(); ++it )
    {
        SWorldMapLocalData* pPlace = it->second->GetData();
        if ( pPlace->nID != area.nE )
            continue;

        int x = pPlace->anPlacement[4];
        int y = pPlace->anPlacement[5];
        const DWORD dwMapId = (DWORD)pPlace->anPlacement[1];
        if ( dwMapId > kDungeonMapIdFirst )
        {
            pWorldMap->SelectDungeonMap(dwMapId);
            pWorldMap->UpdateDungeonGeometry();
        }
        else if ( dwMapId > 0 )
        {
            pWorldMap->SelectMap(1, dwMapId);
            pWorldMap->UpdateMapGeometry();
        }
        else
        {
            // The world overview: the place's region relative to the world map's top left region.
            pWorldMap->SelectMap(0, dwMapId);
            pWorldMap->UpdateMapGeometry();
            const SWorldMapMapData* pWorld =
                &g_GlobalDataManager.FindWorldMapInfo(0)->m_Data;   // GetData 0x96F4E0
            x += kMapCellSize * (pPlace->anPlacement[2] - pWorld->nRegionLeft);
            y += kMapCellSize * (pWorld->nRegionTop - pPlace->anPlacement[3]);
        }

        const int nSizeMode = pWorldMap->GetSizeMode();
        if ( nSizeMode == CNIFWorldMap::SIZE_LARGE )
        {
            x = 304 - x;
            y = 176 - y;
        }
        else if ( nSizeMode == CNIFWorldMap::SIZE_SMALL )
        {
            x = 104 - x;
            y = 104 - y;
        }
        pWorldMap->ScrollMap(x, y);
        pWorldMap->UpdatePlayerMapPosition(0);
    }
}

// 0x628D30
void CNIFWorldMapGuide::FocusHuntingAreaOnMap(DWORD dwEntryId)
{
    CNIFWorldMap* pWorldMap = static_cast<CNIFWorldMap*>(GetParent());
    SuspendAutoMove(pWorldMap);
    GuideByKey::iterator found = m_mapHunting.find(dwEntryId);
    if ( found == m_mapHunting.end() )
        return;
    pWorldMap->AddMonsterAreaOverlay(found->second, 0, kMonsterAreaColor);
}

// 0x628E10
void CNIFWorldMapGuide::SelectCategory(int nMode)
{
    ClearGuideEntries();
    if ( nMode == CATEGORY_LOCAL )
        CreateLocationEntries();
    else if ( nMode == CATEGORY_HUNTING )
        CreateHuntingEntries();
}

// 0x628E40
void CNIFWorldMapGuide::OnCategorySelected()
{
    const DWORD dwSenderId = (DWORD)CGWnd::GetMessageSenderId();
    for ( int nIndex = 0; nIndex < m_nCategoryCount; ++nIndex )
    {
        if ( m_apCategoryButtons[nIndex]->GetWindowId() != dwSenderId )
            continue;
        if ( m_nSelectedCategory != nIndex )
        {
            m_apCategoryButtons[m_nSelectedCategory]->SetSelected(0);
            m_apCategoryButtons[nIndex]->SetSelected(1);
            m_nSelectedCategory = nIndex;
            SelectCategory(nIndex + CATEGORY_LOCAL);
        }
        return;
    }
}

// 0x628EC0
void CNIFWorldMapGuide::ResetCategory()
{
    for ( int nIndex = 0; nIndex < m_nCategoryCount; ++nIndex )
        m_apCategoryButtons[nIndex]->SetSelected(0);
    m_nSelectedCategory = 0;
    m_apCategoryButtons[0]->SetSelected(1);
    SelectCategory(CATEGORY_LOCAL);
}

// 0x628F10
void CNIFWorldMapGuide::OnEntrySelected(const int* /*pInfo*/, const void* /*pArgument*/)
{
    const DWORD dwControlId = CGWnd::GetMessageSenderControlId();
    const LString strUnused(" ");   // built and dropped by the original
    WndById::iterator found = m_mapEntriesById.find(dwControlId);
    if ( found == m_mapEntriesById.end() )
        return;

    CNIFWorldMapGuideSubSlot* pEntry = static_cast<CNIFWorldMapGuideSubSlot*>(found->second);
    if ( m_pSelectedEntry )
    {
        if ( m_pSelectedEntry == pEntry )
            return;
        m_pSelectedEntry->SetSelected(false);
    }
    else if ( !pEntry )
    {
        return;
    }
    if ( m_nSelectedCategory )
        FocusHuntingAreaOnMap(dwControlId);
    else
        FocusLocationOnMap(dwControlId);
    m_pSelectedEntry = pEntry;
}

// 0x6290D0
int CNIFWorldMapGuide::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    RECT rcList = { 10, 32, 280, 258 };
    m_pScrollManager = static_cast<CIFScrollManager*>(
        CGWnd::CreateWnd(this, &g_CIFScrollManagerRuntimeClass, &rcList, CONTROL_SCROLL_MANAGER, 0));
    m_pScrollManager->SetKeepItemVisibility(0);
    m_pScrollManager->SetRowHeight(30);
    m_pScrollManager->SetVisibleItemCount(8);
    m_pScrollManager->SetTopOffset(3);
    m_pScrollManager->ConfigureMargins(7, 8);
    BuildGuideIndexes();
    SelectCategory(m_nSelectedCategory + CATEGORY_LOCAL);
    CreateCategoryButtons();
    return 0;
}
