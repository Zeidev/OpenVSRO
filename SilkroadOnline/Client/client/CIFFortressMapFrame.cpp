#include "CIFFortressMapFrame.h"
#include "CIFFrame.h"                           // g_CIFFrameRuntimeClass
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface->GetHelperBubble
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGlobalDataManager.h"                 // g_GlobalDataManager: the fortress of the area, its guild
#include "CCharacterDependentData.h"            // g_charDependentData: the local player's guild
#include "CIFFortressMap.h"                    // the parent fortress window: RefreshSelectedInfo (0x75CB60)
#include "SGuildInfo.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEBDB8: "CIFFortressMapFrame", sizeof 0x99DC (registered at 0xD709C0 under CIFFrame's record).
SGWndRuntimeClass g_CIFFortressMapFrameRuntimeClass("CIFFortressMapFrame", CIFFortressMapFrame::CreateObject,
                                                    CIFFortressMapFrame::DestroyObject, &g_CIFFrameRuntimeClass,
                                                    sizeof(CIFFortressMapFrame), 0);

// 0xDB6B8C: the CIFFortressMapFrame message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFFortressMapFrame, CIFWnd)
END_MSGMAP()


// 0x75E940
CIFFortressMapFrame::CIFFortressMapFrame()   // : CIFWorldMap() (0x690400)
    : m_pLastSelection(NULL)
{
    m_byEffectFrameU = 0;
    m_byEffectFrameV = 0;
    m_bShowMarkers9860 = 1;
}

// 0x75E870: the map frees itself; then ~CIFWorldMap (0x692560).
CIFFortressMapFrame::~CIFFortressMapFrame()
{
}

// 0x75EA00
CIFFortressMapFrame* CIFFortressMapFrame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressMapFrame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressMapFrame();
}

// 0x75D760
void CIFFortressMapFrame::DestroyObject(CIFFortressMapFrame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressMapFrame();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x75E910)
void* CIFFortressMapFrame::GetClassMetadataAddress()
{
    return &g_CIFFortressMapFrameRuntimeClass;
}

// slot 1 (0x75E930): the dword at record+0x0C (0xEEBDC4).
INT_PTR CIFFortressMapFrame::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFortressMapFrameRuntimeClass.pParent;
}

// slot 3 (0x75D780)
void* CIFFortressMapFrame::GetSharedDispatchMetadata()
{
    return &g_CIFFortressMapFrameMessageMap;
}

// slot 10 (0x75DD50)
char CIFFortressMapFrame::OnCreate(int nParam)
{
    CIFWorldMap::OnCreate(nParam);
    m_pTitle->SetVisible(0);
    m_pDragArea->SetVisible(0);
    m_pCloseButton->SetVisible(0);
    m_b7D6 = 0;
    m_bAutoMovePending = 0;
    m_pHelperBubble = g_pCGInterface->GetHelperBubble();
    m_resource.FindValueByKey(CONTROL_HIDDEN_A, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_HIDDEN_B, true)->SetVisible(0);
    m_resource.FindValueByKey(CONTROL_HIDDEN_C, true)->SetVisible(0);
    m_bUnionHoldsFortress = 0;

    // The guild that holds the fortress of the player's area (REF_SIEGE_FORTRESS of the world config)
    // against the local player's guild.
    const WORD wWorldId = static_cast<BYTE>(g_pLocalPlayer->GetAreaId());
    const LWString strFortressCode = g_GlobalDataManager.GetGameWorldConfigString(wWorldId,
                                                                                LWString(L"REF_SIEGE_FORTRESS"));
    const BYTE byFortressId = static_cast<BYTE>(g_GlobalDataManager.FindMapCategoryIdByName(strFortressCode));
    const LWString strFortressGuild = g_GlobalDataManager.GetFortressGuildName(byFortressId);
    const LWString strMyGuild = g_charDependentData.GetGuild()->strName;
    if ( strMyGuild.compare(strFortressGuild) == 0 )
    {
        m_bUnionHoldsFortress = 1;
        m_bShowSelectedMarker = 1;
    }
    return 1;
}

// slot 12 (0x75D7A0)
void CIFFortressMapFrame::UpdateChildrenAndOrder()
{
    CIFWorldMap::UpdateChildrenAndOrder();
    m_resource.FindValueByKey(CONTROL_HIDDEN_A, true)->SetVisible(0);
}

// slot 13 (0x75D810)
int CIFFortressMapFrame::DispatchEnabledPhases()
{
    UpdatePlayerMapPosition(0);
    return CIFWorldMap::DispatchEnabledPhases();
}

// slot 17 (0x75D890)
char CIFFortressMapFrame::DispatchInputTree(MSG* pMsg)
{
    CIFWorldMap::DispatchInputTree(pMsg);
    if ( m_pSelectedMarker != m_pLastSelection )
    {
        static_cast<CIFFortressMap*>(GetParent())->RefreshSelectedInfo();   // 0x75CB60: the fortress window (the frame's parent)
        m_pLastSelection = m_pSelectedMarker;
    }
    return 1;
}

// slot 23 (0x75D7D0)
int CIFFortressMapFrame::SetVisible(unsigned char bVisible)
{
    const int nResult = CIFWorldMap::SetVisible(bVisible);
    if ( !bVisible )
        EnableRefreshTimer(false);
    else if ( m_bShowSelectedMarker )
        EnableRefreshTimer(true);
    return nResult;
}

// slot 50 (0x75D840)
void CIFFortressMapFrame::UpdateViewport()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    if ( m_nSizeMode == SIZE_LARGE )
    {
        m_rcViewport.left = rcWindow.left + 3;
        m_rcViewport.top = rcWindow.top + 2;
        m_rcViewport.right = 608;
        m_rcViewport.bottom = 386;
    }
}
