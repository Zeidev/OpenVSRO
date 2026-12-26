#include "CIFScrollBar.h"
#include "CIFButton.h"
#include "CLinkedScroll.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EE9928 (registered at 0xD6B610): "CIFScrollBar", sizeof 0x3AC, base CIFWnd.
SGWndRuntimeClass g_CIFScrollBarRuntimeClass("CIFScrollBar", CIFScrollBar::CreateObject,
                                             CIFScrollBar::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFScrollBar), 0);

namespace
{
    // What the handlers of the position message (0x20001) get in place of a MSG: two pointers, to the
    // requested position (SetPos's argument) and to an info block whose fourth dword is the clamped
    // position.
    struct SScrollPosMessage
    {
        int*  pRequestedPos;   // +0x00
        int*  pInfo;           // +0x04 pInfo[3] = the new position
    };
    C_ASSERT(sizeof(SScrollPosMessage) == 8);

    enum { POS_INFO_DWORDS = 6, POS_INFO_POSITION = 3 };
}

// 0x658F40
CIFScrollBar::CIFScrollBar()   // : CIFWnd() (0x654520)
{
    m_pLinkedView = NULL;
    // The rest is set by OnCreate.
}

// 0x658F80 (scalar deleting 0x6593A0, CTextBoard thunk 0x659310)
CIFScrollBar::~CIFScrollBar()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x659330
CIFScrollBar* CIFScrollBar::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFScrollBar));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFScrollBar();
}

// 0x658F20
void CIFScrollBar::DestroyObject(CIFScrollBar* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFScrollBar();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x658F70)
void* CIFScrollBar::GetClassMetadataAddress()
{
    return &g_CIFScrollBarRuntimeClass;
}

// slot 1 (0x659320): the dword at record+0x0C (0xEE9934).
INT_PTR CIFScrollBar::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFScrollBarRuntimeClass.pParent;
}

// slot 10 (0x658FA0)
char CIFScrollBar::OnCreate(int /*nParam*/)
{
    RECT rcWnd;
    GetRect(&rcWnd);   // read but unused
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
    m_by390 = 0;
    return 1;
}

// slot 12 (0x659110)
void CIFScrollBar::UpdateChildrenAndOrder()
{
}

// slot 13 (0x659120)
int CIFScrollBar::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// slot 17 (0x659290)
char CIFScrollBar::DispatchInputTree(MSG* /*pMsg*/)
{
    return 0;
}

// 0x659010
void CIFScrollBar::BindButtons(CIFButton* pDecButton, CIFButton* pIncButton, CIFButton* pThumb)
{
    m_pDecButton = pDecButton;
    m_nDecButtonId = pDecButton->GetControlId();
    m_pIncButton = pIncButton;
    m_nIncButtonId = pIncButton->GetControlId();
    m_pThumb = pThumb;
    m_nThumbId = pThumb->GetControlId();
    m_pDecButton->AddButtonFlags(CIFButton::BUTTON_FLAG_REPEAT);
    m_pIncButton->AddButtonFlags(CIFButton::BUTTON_FLAG_REPEAT);
    m_pThumb->AddButtonFlags(CIFButton::BUTTON_FLAG_NOTIFY_DRAG);

    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    m_nTrackOrigin = m_bHorizontal ? rc.left : rc.top;
}

// 0x659150
void CIFScrollBar::SetPos(int nPos)
{
    m_nPos = nPos;
    if ( nPos < m_nMin )
        m_nPos = m_nMin;
    if ( m_nPos > m_nMax )
        m_nPos = m_nMax;
    if ( m_nRange <= 0 )
        m_wThumbOffset = 0;
    else
        m_wThumbOffset = (unsigned short)((m_nPos - m_nMin) * m_wTrackLength / m_nRange);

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

    if ( m_pLinkedView )
        m_pLinkedView->OnScrollPos(m_nPos);

    int anInfo[POS_INFO_DWORDS];   // only the position is set
    anInfo[POS_INFO_POSITION] = m_nPos;
    SScrollPosMessage msg;
    msg.pRequestedPos = &nPos;
    msg.pInfo = anInfo;
    BubbleMessage(GetControlId(), MSG_POSITION_CHANGED, reinterpret_cast<const MSG*>(&msg), NULL);
}

// 0x6592A0
void CIFScrollBar::SetRange(int nMin, int nMax, int nLineStep)
{
    int nUpper = nMax;
    if ( nMin > nMax )
        nUpper = nMin;
    if ( nLineStep < 0 )
        nLineStep = 0;
    m_nMax = nUpper;
    m_nMin = nMin;
    m_nRange = nUpper - nMin;
    m_nLineStep = nLineStep;
    SetPos(nMin);
}

// 0x65A4E0
void CIFScrollBar::SetRangeKeepStep(int nMin, int nMax)
{
    SetRange(nMin, nMax, m_nLineStep);
}

// 0x65A5C0
void CIFScrollBar::ScrollBy(int nDelta)
{
    if ( !nDelta )
        nDelta = m_nLineStep;
    SetPos(nDelta + m_nPos);
}

// 0x6592F0
int CIFScrollBar::SetLinkedView(CLinkedScroll* pView)
{
    m_pLinkedView = pView;
    if ( pView )
        pView->SyncScrollBar();
    return (int)(INT_PTR)pView;
}

// 0x6593C0
void CIFScrollBar::SetTrackImages(LString strDecButton, LString strIncButton, LString strThumb)
{
    // The buttons' CTextBoard slot 13 (CIFButton::SetPrimaryTextureName derives the state pictures).
    static_cast<CTextBoard*>(m_pDecButton)->SetPrimaryTextureName(strDecButton, 0, 0);
    static_cast<CTextBoard*>(m_pIncButton)->SetPrimaryTextureName(strIncButton, 0, 0);
    if ( !strThumb.empty() )
        static_cast<CTextBoard*>(m_pThumb)->SetPrimaryTextureName(strThumb, 0, 0);
    else
        m_pThumb->SetVisible(0);
}
