#include "CNIFBattleArenaRankWnd.h"
#include "CNIFStatic.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE80D0: "CNIFBattleArenaRankWnd", sizeof 0x404, base CNIFWnd (registered at 0xD66430).
SGWndRuntimeClass g_CNIFBattleArenaRankWndRuntimeClass("CNIFBattleArenaRankWnd", CNIFBattleArenaRankWnd::CreateObject,
                                                       CNIFBattleArenaRankWnd::DestroyObject, &g_CNIFWndRuntimeClass,
                                                       sizeof(CNIFBattleArenaRankWnd), 0);

// 0xD8CD14: the CNIFBattleArenaRankWnd message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFBattleArenaRankWnd, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFBattleArenaRankWnd::OnBindControls)   // 0x582D50
END_MSGMAP()

namespace
{
    const char kRedDragonTexture[] = "interface\\guild\\gil_red_dregon.ddj";
    const char kBlueTigerTexture[] = "interface\\guild\\gil_blue_tiger.ddj";
}

// 0x582EC0: the five lines are constructed (0x582DC0 each).
CNIFBattleArenaRankWnd::CNIFBattleArenaRankWnd()   // : CNIFWnd() (0x46C3D0)
{
}

// 0x582E10: the lines are destroyed (0x582DE0 each); then ~CNIFWnd (0x46C690).
CNIFBattleArenaRankWnd::~CNIFBattleArenaRankWnd()
{
}

// 0x582F60
CNIFBattleArenaRankWnd* CNIFBattleArenaRankWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFBattleArenaRankWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFBattleArenaRankWnd();
}

// 0x582CF0
void CNIFBattleArenaRankWnd::DestroyObject(CNIFBattleArenaRankWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFBattleArenaRankWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x582E90)
void* CNIFBattleArenaRankWnd::GetClassMetadataAddress()
{
    return &g_CNIFBattleArenaRankWndRuntimeClass;
}

// slot 1 (0x582EB0): the dword at record+0x0C (0xEE80DC).
INT_PTR CNIFBattleArenaRankWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFBattleArenaRankWndRuntimeClass.pParent;
}

// slot 3 (0x582D10)
void* CNIFBattleArenaRankWnd::GetSharedDispatchMetadata()
{
    return &g_CNIFBattleArenaRankWndMessageMap;
}

// slot 38 (0x582D20)
void CNIFBattleArenaRankWnd::MoveTo(int /*x*/, int /*y*/)
{
    CNIFWnd::MoveTo(GetCurrentDisplayConfig()->nScreenWidth - RIGHT_MARGIN, TOP);
}

// 0x582D50
int CNIFBattleArenaRankWnd::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    MoveTo(0, 0);
    m_bConsumeMouse = 0;
    for ( int nRow = 0; nRow < RANK_COUNT; ++nRow )
    {
        CNIFWnd* pRow = static_cast<CNIFWnd*>(FindChildById(CONTROL_FIRST_ROW + nRow));
        if ( pRow )
            pRow->m_bConsumeMouse = 0;
    }
    return 0;
}

// 0x582FD0
void CNIFBattleArenaRankWnd::SetRankEntry(BYTE byIndex, BYTE byTeam, DWORD dwPoints, const LWString& strName)
{
    if ( byIndex >= RANK_COUNT )
        return;
    SArenaRankEntry& entry = m_aEntries[byIndex];
    entry.byTeam   = byTeam;
    entry.dwPoints = dwPoints;
    entry.strName  = strName;
}

// 0x583010: a missing control also ends the refresh.
void CNIFBattleArenaRankWnd::RefreshRankEntries()
{
    for ( int nRow = 0; nRow < RANK_COUNT; ++nRow )
    {
        const SArenaRankEntry& entry = m_aEntries[nRow];
        if ( !entry.dwPoints )
            return;
        CNIFWnd* pRow = static_cast<CNIFWnd*>(FindChildById(CONTROL_FIRST_ROW + nRow));
        CNIFStatic* pPlace = static_cast<CNIFStatic*>(pRow->FindChildById(CONTROL_PLACE));
        if ( !pPlace )
            return;
        pPlace->SetTextFormatted(L"%d.", nRow + 1);
        CNIFWnd* pEmblem = static_cast<CNIFWnd*>(
            static_cast<CNIFWnd*>(FindChildById(CONTROL_FIRST_ROW + nRow))->FindChildById(CONTROL_EMBLEM));
        if ( !pEmblem )
            return;
        pEmblem->SetPrimaryTextureName(
            LString(entry.byTeam == TEAM_RED_DRAGON ? kRedDragonTexture : kBlueTigerTexture), 0, 0);
        CNIFWnd* pName = static_cast<CNIFWnd*>(
            static_cast<CNIFWnd*>(FindChildById(CONTROL_FIRST_ROW + nRow))->FindChildById(CONTROL_NAME));
        if ( !pName )
            return;
        pName->SetText(entry.strName.c_str());
        CNIFStatic* pPoints = static_cast<CNIFStatic*>(
            static_cast<CNIFWnd*>(FindChildById(CONTROL_FIRST_ROW + nRow))->FindChildById(CONTROL_POINTS));
        if ( !pPoints )
            return;
        pPoints->SetTextFormatted(L"%d", entry.dwPoints);
    }
}
