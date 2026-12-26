#include "CNIFFortressMapFrame.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "CIFFortressMap.h"
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE85C8: "CNIFFortressMapFrame", sizeof 0x22A08 (registered at 0xD674C0 under CNIFFrame's record).
SGWndRuntimeClass g_CNIFFortressMapFrameRuntimeClass("CNIFFortressMapFrame", CNIFFortressMapFrame::CreateObject,
                                                     CNIFFortressMapFrame::DestroyObject, &g_CNIFFrameRuntimeClass,
                                                     sizeof(CNIFFortressMapFrame), 0);

// 0xD91174: the CNIFFortressMapFrame message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFFortressMapFrame, CNIFWnd)
END_MSGMAP()

// 0x5A4BE0
CNIFFortressMapFrame::CNIFFortressMapFrame()   // : CNIFWorldMap() (0x620C80)
    : m_pLastSelection(NULL)
{
    m_byEffectFrameU = 0;
    m_byEffectFrameV = 0;
    m_bShowMarkers9840 = 1;
}

// 0x5A4B10: the map frees itself; then ~CNIFWorldMap (0x621ED0).
CNIFFortressMapFrame::~CNIFFortressMapFrame()
{
}

// 0x5A4CA0
CNIFFortressMapFrame* CNIFFortressMapFrame::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFFortressMapFrame));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFFortressMapFrame();
}

// 0x5A3A20
void CNIFFortressMapFrame::DestroyObject(CNIFFortressMapFrame* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFFortressMapFrame();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A4BB0)
void* CNIFFortressMapFrame::GetClassMetadataAddress()
{
    return &g_CNIFFortressMapFrameRuntimeClass;
}

// slot 1 (0x5A4BD0): the dword at record+0x0C (0xEE85D4).
INT_PTR CNIFFortressMapFrame::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFFortressMapFrameRuntimeClass.pParent;
}

// slot 3 (0x5A3A40)
void* CNIFFortressMapFrame::GetSharedDispatchMetadata()
{
    return &g_CNIFFortressMapFrameMessageMap;
}

// slot 10 (0x5A3A50)
char CNIFFortressMapFrame::OnCreate(int nParam)
{
    CNIFWorldMap::OnCreate(nParam);
    return 1;
}

// slot 12 (0x5A3A70)
void CNIFFortressMapFrame::UpdateChildrenAndOrder()
{
    CNIFWorldMap::UpdateChildrenAndOrder();
    static_cast<CNIFWnd*>(FindChildById(CONTROL_HIDDEN))->SetVisible(0);
}

// slot 13 (0x5A3AD0)
int CNIFFortressMapFrame::DispatchEnabledPhases()
{
    UpdatePlayerMapPosition(0);
    return CNIFWorldMap::DispatchEnabledPhases();
}

// slot 17 (0x5A3B50)
char CNIFFortressMapFrame::DispatchInputTree(MSG* pMsg)
{
    CNIFWorldMap::DispatchInputTree(pMsg);
    if ( m_pSelectedMarker != m_pLastSelection )
    {
        static_cast<CIFFortressMap*>(GetParent())->RefreshSelectedInfo();
        m_pLastSelection = m_pSelectedMarker;
    }
    return 1;
}

// slot 23 (0x5A3A90)
int CNIFFortressMapFrame::SetVisible(unsigned char bVisible)
{
    const int nResult = CNIFWorldMap::SetVisible(bVisible);
    if ( !bVisible )
        SetRefreshTimerEnabled(0);
    else if ( m_bShowSelectedMarker )
        SetRefreshTimerEnabled(1);
    return nResult;
}

// slot 51 (0x5A3B00)
void CNIFFortressMapFrame::UpdateViewport()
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
