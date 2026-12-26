#include "CIFGuildNotifyContents.h"
#include "CIFTextBox.h"
#include "CIFVerticalScroll.h"
#include "CIFApprenticeShip.h"                  // g_CIFApprenticeShipRuntimeClass
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB348 (registration call 0xD6EBC0): "CIFGuildNotifyContents", sizeof 0x7BC, base CIFFrame.
SGWndRuntimeClass g_CIFGuildNotifyContentsRuntimeClass("CIFGuildNotifyContents", CIFGuildNotifyContents::CreateObject,
                                                       CIFGuildNotifyContents::DestroyObject, &g_CIFFrameRuntimeClass,
                                                       sizeof(CIFGuildNotifyContents), 0);

// 0xDB0338: the CIFGuildNotifyContents message map (OnClose 0x70B100, OnScrollMessage 0x70B130), walked by
// the dispatcher.
BEGIN_MSGMAP(CIFGuildNotifyContents, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CIFGuildNotifyContents::OnClose)                        // 0x70B100
    MSGMAP_ENTRY(0x2, 0x1, 5, 5, MSGSIG_V_MESSAGE_HWND, CIFGuildNotifyContents::OnScrollMessage)   // 0x70B130
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifguildnotifycontents.txt";

    const short TRACK_IN_CAMP       = 92;     // the scroll track inside the training camp window
    const short TRACK_STANDALONE    = 75;
    const int   TEXT_ROW_HEIGHT     = 18;
    const int   TEXT_MAX_ROWS       = 100;
    const DWORD TEXT_COLOR          = 0xFFFFFFFF;
}

// 0x70AFC0
CIFGuildNotifyContents::CIFGuildNotifyContents()   // : CIFFrame() (0x8151E0)
{
    // m_pText / m_pScroll / m_pTitle are set by OnCreate.
}

// 0x70AFF0 (scalar deleting 0x70B1F0)
CIFGuildNotifyContents::~CIFGuildNotifyContents()
{
    // ~CIFFrame (0x815210) - implicit.
}

// 0x70B180
CIFGuildNotifyContents* CIFGuildNotifyContents::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildNotifyContents));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildNotifyContents();
}

// 0x70AF90
void CIFGuildNotifyContents::DestroyObject(CIFGuildNotifyContents* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildNotifyContents();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x70AFE0)
void* CIFGuildNotifyContents::GetClassMetadataAddress()
{
    return &g_CIFGuildNotifyContentsRuntimeClass;
}

// slot 1 (0x70B170): the dword at record+0x0C (0xEEB354).
INT_PTR CIFGuildNotifyContents::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildNotifyContentsRuntimeClass.pParent;
}

// slot 3 (0x70AFB0)
void* CIFGuildNotifyContents::GetSharedDispatchMetadata()
{
    return &g_CIFGuildNotifyContentsMessageMap;
}

// slot 10 (0x70B210)
char CIFGuildNotifyContents::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pText   = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TEXT, true));
    m_pTitle  = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pTitle->m_fontTexture.AddMaskSlot(5, 1);

    if ( GetParent()->IsKindOf(&g_CIFApprenticeShipRuntimeClass) )
    {
        // Inside the training camp window: the pieces placed relative to this panel.
        POINT pt;
        GetPosition(&pt);
        m_resource.FindValueByKey(CONTROL_FRAME_1, true)->MoveTo(pt.x + 12, pt.y + 13);
        m_resource.FindValueByKey(CONTROL_FRAME_1, true)->SetExtentAlias(342, 149);
        m_resource.FindValueByKey(CONTROL_FRAME_2, true)->MoveTo(pt.x + 10, pt.y + 8);
        m_resource.FindValueByKey(CONTROL_FRAME_2, true)->SetExtentAlias(344, 180);
        m_resource.FindValueByKey(CONTROL_FRAME_3, true)->MoveTo(pt.x + 10, pt.y + 11);
        m_resource.FindValueByKey(CONTROL_FRAME_3, true)->SetExtentAlias(332, 139);
        m_pScroll->MoveTo(pt.x + 326, pt.y + 28);
        m_pScroll->SetExtentAlias(16, 92);
        m_pScroll->Initialize(TRACK_IN_CAMP, 0, 10, 0);
        m_pTitle->MoveTo(pt.x + 142, pt.y + 168);
        m_pText->MoveTo(pt.x + 23, pt.y + 27);
        m_pText->SetExtentAlias(293, 109);
    }
    m_pText->SetRowHeight(TEXT_ROW_HEIGHT);
    m_pText->m_nMaxItems       = TEXT_MAX_ROWS;
    m_pText->m_nMaxVisibleRows = VISIBLE_ROWS;
    m_pText->SetTextFlag(1);
    return 1;
}

// slot 36 (0x70B010)
int CIFGuildNotifyContents::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        m_pScroll->ScrollBackward(0);
    else if ( nWheel < 0 )
        m_pScroll->ScrollBy(0);
    return 1;
}

// 0x70B050
void CIFGuildNotifyContents::SetNoticeText(const LWString* pText)
{
    m_pText->SetTextColored(*pText, 0, TEXT_COLOR, 1);
    const int nRows = m_pText->GetContentExtent();
    m_pText->m_nMaxItems = nRows;
    const short nTrack = GetParent()->IsKindOf(&g_CIFApprenticeShipRuntimeClass) ? TRACK_IN_CAMP : TRACK_STANDALONE;
    if ( nRows <= VISIBLE_ROWS )
        m_pScroll->Initialize(nTrack, 0, 0, 0);
    else
        m_pScroll->Initialize(nTrack, 0, nRows - VISIBLE_ROWS, 1);
    m_pText->OnScrollPos(0);
}

// 0x70B100
void CIFGuildNotifyContents::OnClose()
{
    if ( GetParent()->IsKindOf(&g_CIFApprenticeShipRuntimeClass) )
        SetVisible(0);
}

// 0x70B130
int CIFGuildNotifyContents::OnScrollMessage(const MSG* pMsg, int /*nParam*/)
{
    CIFTextBox* pText = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TEXT, true));
    if ( pText )
        pText->OnScrollPos((int)pMsg->lParam);   // CLinkedScroll slot 1
    return 0;
}
