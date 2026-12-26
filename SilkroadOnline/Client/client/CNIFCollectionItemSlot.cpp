#include "CNIFCollectionItemSlot.h"
#include "CNIFCollectionWnd.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8210: "CNIFCollectionItemSlot", sizeof 0x838, base CNIFSlot (registered at 0xD66B70).
SGWndRuntimeClass g_CNIFCollectionItemSlotRuntimeClass("CNIFCollectionItemSlot",
                                                       CNIFCollectionItemSlot::CreateObject,
                                                       CNIFCollectionItemSlot::DestroyObject,
                                                       &g_CNIFSlotRuntimeClass,
                                                       sizeof(CNIFCollectionItemSlot), 0);

// 0xD8DE80: the CNIFCollectionItemSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFCollectionItemSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFCollectionItemSlot::OnBindControls)   // 0x58E8B0
END_MSGMAP()

namespace
{
    // The effect texture is a strip of 128-pixel frames, 1664 pixels wide; a frame covers the top
    // 0.65625 of its height.
    const float HIGHLIGHT_STRIP_WIDTH  = 1664.0f;
    const float HIGHLIGHT_FRAME_WIDTH  = 128.0f;
    const float HIGHLIGHT_FRAME_BOTTOM = 0.65625f;
}

// 0x589FE0
CNIFCollectionItemSlot::CNIFCollectionItemSlot()   // : CNIFSlot() (0x47F770)
    : m_pPicture(NULL),
      m_pEffect(NULL),
      m_nHighlightFrame(0),
      m_pItem(NULL)
{
}

// 0x589410: ~CNIFSlot (0x47F7C0).
CNIFCollectionItemSlot::~CNIFCollectionItemSlot()
{
}

// 0x58A430
CNIFCollectionItemSlot* CNIFCollectionItemSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFCollectionItemSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFCollectionItemSlot();
}

// 0x5892B0
void CNIFCollectionItemSlot::DestroyObject(CNIFCollectionItemSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFCollectionItemSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x589430)
void* CNIFCollectionItemSlot::GetClassMetadataAddress()
{
    return &g_CNIFCollectionItemSlotRuntimeClass;
}

// slot 1 (0x589FB0): the dword at record+0x0C (0xEE821C).
INT_PTR CNIFCollectionItemSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFCollectionItemSlotRuntimeClass.pParent;
}

// slot 3 (0x589400)
void* CNIFCollectionItemSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFCollectionItemSlotMessageMap;
}

void CNIFCollectionItemSlot::ShowHighlightFrame(int nFrame)
{
    const SIFVertex* pQuad = m_aHighlightFrames[nFrame];
    m_pEffect->SetUVRect(pQuad[0].u, pQuad[0].v, pQuad[1].u, pQuad[1].v,
                         pQuad[2].u, pQuad[2].v, pQuad[3].u, pQuad[3].v);
}

// slot 5 (0x589480)
void CNIFCollectionItemSlot::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_HIGHLIGHT )
        return;
    if ( m_nHighlightFrame >= HIGHLIGHT_FRAME_COUNT )
    {
        m_nHighlightFrame = 0;
        m_pEffect->SetVisible(0);
        KillTimer(TIMER_HIGHLIGHT);
    }
    else
    {
        ShowHighlightFrame(m_nHighlightFrame);
        ++m_nHighlightFrame;
    }
}

// slot 17 (0x589520)
char CNIFCollectionItemSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN && m_pItem )
        static_cast<CNIFCollectionWnd*>(GetParent()->GetParent())->ShowItemStory(m_pItem);
    return 1;
}

// 0x589460
void CNIFCollectionItemSlot::StartHighlightAnimation()
{
    m_pEffect->SetVisible(1);
    AddTimer(TIMER_HIGHLIGHT, HIGHLIGHT_FRAME_MS);
}

// 0x58B6D0
void CNIFCollectionItemSlot::SetPicture(const LString& strTexture, const LWString& strTooltipKey)
{
    m_pPicture->SetPrimaryTextureName(strTexture, 0, 0);
    const LWString* pTooltip;
    if ( !strTooltipKey.empty() )
    {
        m_pPicture->AddStyle(CNIFWnd::STYLE_TOOLTIP);
        pTooltip = g_TextStringManager.GetText(strTooltipKey);
    }
    else
    {
        m_pPicture->RemoveStyle(CNIFWnd::STYLE_TOOLTIP);
        pTooltip = &strTooltipKey;
    }
    m_pPicture->SetTooltipText(pTooltip);
    m_pEffect->SetVisible(0);
}

// 0x58E8B0
int CNIFCollectionItemSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    static_cast<CNIFCollectionWnd*>(GetParent()->GetParent())->RegisterItemSlot(this);
    m_pPicture = static_cast<CNIFWnd*>(FindChildById(CONTROL_PICTURE));
    m_pEffect  = static_cast<CNIFWnd*>(FindChildById(CONTROL_EFFECT));
    static_cast<CNIFWnd*>(FindChildById(CONTROL_MOUSE_PASS))->m_bConsumeMouse = 0;

    // All 13 frames are cut (the original cuts 12 and plays 13).
    for ( int nFrame = 0; nFrame < HIGHLIGHT_FRAME_COUNT; ++nFrame )
    {
        const float uLeft  = (float)nFrame * HIGHLIGHT_FRAME_WIDTH / HIGHLIGHT_STRIP_WIDTH;
        const float uRight = (float)(nFrame + 1) * HIGHLIGHT_FRAME_WIDTH / HIGHLIGHT_STRIP_WIDTH;
        SIFVertex* pQuad = m_aHighlightFrames[nFrame];
        pQuad[0].u = uLeft;   pQuad[0].v = 0.0f;
        pQuad[1].u = uRight;  pQuad[1].v = 0.0f;
        pQuad[2].u = uRight;  pQuad[2].v = HIGHLIGHT_FRAME_BOTTOM;
        pQuad[3].u = uLeft;   pQuad[3].v = HIGHLIGHT_FRAME_BOTTOM;
    }
    ShowHighlightFrame(0);
    m_pEffect->SetPrimaryTextureName(LString("interface\\ifcommon\\com_collection_effect.ddj"), 0, 0);
    m_pEffect->SetVisible(0);
    return 0;
}
