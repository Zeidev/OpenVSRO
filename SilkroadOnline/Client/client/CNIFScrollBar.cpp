#include "CNIFScrollBar.h"
#include "CNIFButton.h"
#include "CNLinkedScroll.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115DF68 (registered at 0xD646E0): "CNIFScrollBar", sizeof 0x388, base CNIFWnd.
SGWndRuntimeClass g_CNIFScrollBarRuntimeClass("CNIFScrollBar", CNIFScrollBar::CreateObject,
                                              CNIFScrollBar::DestroyObject, &g_CNIFWndRuntimeClass,
                                              sizeof(CNIFScrollBar), 0);

namespace
{
    // What the handlers of the position message (0x20001) get in place of a MSG: two pointers, to an
    // unset stack slot and to an info block whose fourth dword is the clamped position.
    struct SScrollPosMessage
    {
        int*  pUnused;   // +0x00 points at an uninitialised local of the original
        int*  pInfo;     // +0x04 pInfo[3] = the new position
    };
    C_ASSERT(sizeof(SScrollPosMessage) == 8);

    enum { POS_INFO_DWORDS = 6, POS_INFO_POSITION = 3 };
}

// (inlined into 0x478690)
CNIFScrollBar::CNIFScrollBar()   // : CNIFWnd() (0x46C3D0)
{
    m_pLinkedScroll = NULL;
    // The rest is set by OnCreate.
}

// 0x4787A0 (scalar deleting 0x478770, CNIFTextBoard thunk 0x478CC0)
CNIFScrollBar::~CNIFScrollBar()
{
    // ~CNIFWnd (0x46C690) - implicit.
}

// 0x478690
CNIFScrollBar* CNIFScrollBar::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFScrollBar));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFScrollBar();
}

// 0x478720
void CNIFScrollBar::DestroyObject(CNIFScrollBar* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFScrollBar();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x478670)
void* CNIFScrollBar::GetClassMetadataAddress()
{
    return &g_CNIFScrollBarRuntimeClass;
}

// slot 1 (0x478680): the dword at record+0x0C (0x115DF74).
INT_PTR CNIFScrollBar::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFScrollBarRuntimeClass.pParent;
}

// slot 10 (0x4787C0)
char CNIFScrollBar::OnCreate(int /*nParam*/)
{
    RECT rcBar;
    GetRect(&rcBar);   // read but unused
    m_nTrackOrigin = 0;
    m_nMin = 0;
    m_nRange = 0;
    m_nLineStep = 1;
    m_nPos = 0;
    m_pDecButton = NULL;
    m_pIncButton = NULL;
    m_pThumb = NULL;
    m_wTrackLength = 0;
    m_wThumbOffset = 0;
    m_bHorizontal = 1;
    m_by36C = 0;
    return 1;
}

// slot 12 (0x478920)
void CNIFScrollBar::UpdateChildrenAndOrder()
{
}

// slot 13 (0x478930)
int CNIFScrollBar::DispatchEnabledPhases()
{
    return CNIFWnd::DispatchEnabledPhases();
}

// slot 17 (0x478AA0)
char CNIFScrollBar::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// 0x478830
void CNIFScrollBar::SetButtons(CNIFButton* pDecButton, CNIFButton* pIncButton, CNIFButton* pThumb)
{
    m_pDecButton = pDecButton;
    m_nDecButtonId = pDecButton->GetControlId();
    m_pIncButton = pIncButton;
    m_nIncButtonId = pIncButton->GetControlId();
    m_pThumb = pThumb;
    m_nThumbId = pThumb->GetControlId();
    m_pDecButton->AddButtonFlags(CNIFButton::BUTTON_FLAG_REPEAT);
    m_pIncButton->AddButtonFlags(CNIFButton::BUTTON_FLAG_REPEAT);
    m_pThumb->AddButtonFlags(CNIFButton::BUTTON_FLAG_NOTIFY_DRAG);

    RECT rcThumb;   // {x, y, cx, cy}
    m_pThumb->GetRect(&rcThumb);
    m_nTrackOrigin = m_bHorizontal ? rcThumb.left : rcThumb.top;
}

// 0x478960
void CNIFScrollBar::SetPos(int nPos)
{
    m_nPos = nPos;
    if ( nPos < m_nMin )
        m_nPos = m_nMin;
    if ( m_nPos > m_nMax )
        m_nPos = m_nMax;
    if ( m_nRange <= 0 )
        m_wThumbOffset = 0;
    else
        m_wThumbOffset = (unsigned short)(m_wTrackLength * (m_nPos - m_nMin) / m_nRange);

    // The thumb keeps its other coordinate and moves along the track.
    POINT ptThumb;
    m_pThumb->GetPosition(&ptThumb);
    POINT ptBar;
    GetPosition(&ptBar);
    if ( m_bHorizontal )
    {
        m_nTrackOrigin = ptBar.x;
        ptThumb.x = ptBar.x + m_wThumbOffset;
    }
    else
    {
        m_nTrackOrigin = ptBar.y;
        ptThumb.y = ptBar.y + m_wThumbOffset;
    }
    m_pThumb->MoveToAlias(ptThumb.x, ptThumb.y);

    if ( m_pLinkedScroll )
        m_pLinkedScroll->OnScrollPos(m_nPos);

    int nUnused;                   // the original points the message at an unset local
    int anInfo[POS_INFO_DWORDS];   // only the position is set
    anInfo[POS_INFO_POSITION] = m_nPos;
    SScrollPosMessage msg;
    msg.pUnused = &nUnused;
    msg.pInfo = anInfo;
    BubbleMessage(GetControlId(), MSG_POSITION_CHANGED, reinterpret_cast<const MSG*>(&msg), NULL);
}

// 0x478AB0
void CNIFScrollBar::SetRange(int nMin, int nMax, int nLineStep)
{
    int nUpper = nMax;
    if ( nMin > nMax )
        nUpper = nMin;
    int nStep = nLineStep;
    if ( nLineStep < 0 )
        nStep = 0;
    m_nMax = nUpper;
    m_nMin = nMin;
    m_nRange = nUpper - nMin;
    m_nLineStep = nStep;
    SetPos(nMin);
}

// 0x4794D0
void CNIFScrollBar::ScrollBackward(int nLines)
{
    int nDelta = nLines;
    if ( !nLines )
        nDelta = m_nLineStep;
    SetPos(m_nPos - nDelta);
}

// 0x4794F0
void CNIFScrollBar::ScrollForward(int nLines)
{
    int nDelta = nLines;
    if ( !nLines )
        nDelta = m_nLineStep;
    SetPos(nDelta + m_nPos);
}
