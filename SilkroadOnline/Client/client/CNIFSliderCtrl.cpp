#include "CNIFSliderCtrl.h"
#include "CNIFButton.h"
#include "CControler.h"                         // g_pControler: the cursor position
#include "SGWndRuntimeClass.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DTexture9 / D3DSURFACE_DESC
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E150 (registered at 0xD64D10): "CNIFSliderCtrl", sizeof 0x3A8, base CNIFWnd.
SGWndRuntimeClass g_CNIFSliderCtrlRuntimeClass("CNIFSliderCtrl", CNIFSliderCtrl::CreateObject,
                                               CNIFSliderCtrl::DestroyObject, &g_CNIFWndRuntimeClass,
                                               sizeof(CNIFSliderCtrl), 0);

// 0xE15EF0: the CNIFSliderCtrl message map {base map 0xE15F38 (CNIFWnd's), entries 0xEE6278}: command 0
// (code 1, signature 12) of child 10 -> Decrement 0x489680, child 11 -> Increment 0x4896A0, child 12 ->
// UpdateThumbDrag 0x4896C0. The handlers are stored by a dynamic initializer; the dispatcher is the
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFSliderCtrl, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CNIFSliderCtrl::Decrement)         // 0x489680
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CNIFSliderCtrl::Increment)         // 0x4896A0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CNIFSliderCtrl::UpdateThumbDrag)   // 0x4896C0
END_MSGMAP()

namespace
{
    // What the handlers of the value message (0x2806C) get in place of a MSG: two pointers, to a slot
    // holding the range and to an info block whose fourth dword is the clamped value.
    struct SSliderPosMessage
    {
        int*  pArgument;   // +0x00
        int*  pInfo;       // +0x04 pInfo[3] = the new value
    };
    C_ASSERT(sizeof(SSliderPosMessage) == 8);

    enum { POS_INFO_DWORDS = 4, POS_INFO_VALUE = 3 };

    const int BUTTON_SIZE       = 24;   // OnCreate: the buttons start 24 x 24
    const int THUMB_TOP         = 2;    // ... the thumb 2 pixels lower
    const int THUMB_GAP_X       = 1;    // the thumb starts 1 pixel right of the decrement button
    const int THUMB_OFFSET_Y    = 4;    // and 4 pixels below the slider's top

    const char* const s_szDefaultPrevTexture  = "interface\\ifcommon\\com_left_bigarrow.ddj";
    const char* const s_szDefaultNextTexture  = "interface\\ifcommon\\com_right_bigarrow.ddj";
    const char* const s_szDefaultThumbTexture = "interface\\ifcommon\\com_scroll_button.ddj";

    // The picture strName (or strDefault when it does not load; strName then holds that name); its
    // top-level size into *pnWidth / *pnHeight when one loads, else they stay as they are.
    // FALSE when neither the picture nor the default loads (*pnWidth / *pnHeight are left alone).
    bool AcquireButtonPicture(LString& strName, const char* pszDefault, int* pnWidth, int* pnHeight)
    {
        IDirect3DTexture9* pTexture = AcquireCachedTextureByName(strName);
        if ( !pTexture )
        {
            strName.assign(pszDefault);
            pTexture = AcquireCachedTextureByName(strName);
        }
        if ( pTexture )
        {
            D3DSURFACE_DESC desc;
            pTexture->GetLevelDesc(0, &desc);
            *pnWidth = desc.Width;
            *pnHeight = desc.Height;
        }
        return pTexture != NULL;
    }
}

// 0x488590
CNIFSliderCtrl::CNIFSliderCtrl()   // : CNIFWnd() (0x46C3D0)
{
    m_pTrackTexture = NULL;
    m_nPos = 0;
}

// 0x488640 (scalar deleting 0x488620, CNIFTextBoard thunk 0x4897C0)
CNIFSliderCtrl::~CNIFSliderCtrl()
{
    // m_strTrackTextureName, then ~CNIFWnd (0x46C690) - implicit. The track texture is not released.
}

// 0x4884F0
CNIFSliderCtrl* CNIFSliderCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSliderCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSliderCtrl();
}

// 0x488560
void CNIFSliderCtrl::DestroyObject(CNIFSliderCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSliderCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x4884D0)
void* CNIFSliderCtrl::GetClassMetadataAddress()
{
    return &g_CNIFSliderCtrlRuntimeClass;
}

// slot 1 (0x4884E0): the dword at record+0x0C (0x115E15C).
INT_PTR CNIFSliderCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSliderCtrlRuntimeClass.pParent;
}

// slot 3 (0x488580)
void* CNIFSliderCtrl::GetSharedDispatchMetadata()
{
    return &g_CNIFSliderCtrlMessageMap;
}

// slot 10 (0x4886E0)
char CNIFSliderCtrl::OnCreate(int /*nParam*/)
{
    RECT rcSlider;
    GetRect(&rcSlider);   // read but unused
    m_nThumbBase = 0;
    m_nMin = 0;
    m_nRange = 0;
    m_nStep = 0;
    m_nPos = 0;
    m_pDecButton = NULL;
    m_pIncButton = NULL;
    m_pThumb = NULL;
    m_nTrackLength = 0;
    m_nThumbOffset = 0;
    m_bHorizontal = 1;
    m_by36C = 0;

    RECT rc = { 0, 0, BUTTON_SIZE, BUTTON_SIZE };   // {x, y, cx, cy}
    m_pDecButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc,
                                                              CONTROL_DECREMENT, 0));
    m_pIncButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc,
                                                              CONTROL_INCREMENT, 0));
    rc.top = THUMB_TOP;
    m_pThumb = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc,
                                                          CONTROL_THUMB, 0));
    m_pDecButton->AddButtonFlags(CNIFButton::BUTTON_FLAG_REPEAT);
    m_pIncButton->AddButtonFlags(CNIFButton::BUTTON_FLAG_REPEAT);
    m_pThumb->AddButtonFlags(CNIFButton::BUTTON_FLAG_NOTIFY_DRAG);
    return 1;
}

// slot 13 (0x489490)
int CNIFSliderCtrl::DispatchEnabledPhases()
{
    return CNIFWnd::DispatchEnabledPhases();
}

// slot 21 (0x489000)
int CNIFSliderCtrl::SetExtentAlias(int cx, int cy)
{
    CGWndBase::SetExtentAlias(cx, cy);
    RebuildGeometry();
    LayoutBorderWindows();

    POINT ptSlider;
    GetPosition(&ptSlider);
    SIZE sizeInc;
    m_pIncButton->GetSize(&sizeInc);
    SIZE sizeSlider;
    GetSize(&sizeSlider);
    m_pIncButton->MoveTo(ptSlider.x - sizeInc.cx + sizeSlider.cx, ptSlider.y);
    return 0;   // the original returns MoveTo's EAX residue
}

// secondary slot 9 (0x489670)
unsigned char CNIFSliderCtrl::SetAlpha(unsigned char byAlpha)
{
    m_currentAlpha = byAlpha;
    return byAlpha;
}

// secondary slot 13 (0x488800)
void CNIFSliderCtrl::SetPrimaryTextureName(LString strName, int nOption1, int nOption2)
{
    if ( strName.size() > 4 )
    {
        LString strBase = strName.substr(0, strName.size() - 4);
        LString strBaseCopy;   // built but not used by the original
        strBaseCopy.assign(strBase, 0, LString::npos);
        LString strPrev = strBase + "_prev.ddj";
        LString strNext = strBase + "_next.ddj";
        LString strThumb = strBase + "_thumb.ddj";

        // A button whose picture does not load keeps its size (the original sizes it with an
        // uninitialised or the previous picture's width / height).
        int nWidth = 0;
        int nHeight = 0;

        bool bLoaded = AcquireButtonPicture(strPrev, s_szDefaultPrevTexture, &nWidth, &nHeight);
        m_pDecButton->SetPrimaryTextureName(LString(strPrev.c_str()), 0, 0);
        if ( bLoaded )
            m_pDecButton->SetExtentAlias(nWidth, nHeight);

        bLoaded = AcquireButtonPicture(strNext, s_szDefaultNextTexture, &nWidth, &nHeight);
        POINT ptInc;
        GetPosition(&ptInc);
        SIZE sizeSlider;
        GetSize(&sizeSlider);
        ptInc.x += sizeSlider.cx - nWidth;
        m_pIncButton->SetPrimaryTextureName(LString(strNext.c_str()), 0, 0);
        m_pIncButton->MoveTo(ptInc.x, ptInc.y);
        if ( bLoaded )
            m_pIncButton->SetExtentAlias(nWidth, nHeight);

        bLoaded = AcquireButtonPicture(strThumb, s_szDefaultThumbTexture, &nWidth, &nHeight);
        m_pThumb->SetPrimaryTextureName(LString(strThumb.c_str()), 0, 0);
        if ( bLoaded )
            m_pThumb->SetExtentAlias(nWidth, nHeight);
        SIZE sizeDec;
        m_pDecButton->GetSize(&sizeDec);
        POINT ptDec;
        m_pDecButton->GetPosition(&ptDec);
        POINT ptSlider;
        GetPosition(&ptSlider);
        m_pThumb->MoveTo(ptDec.x + sizeDec.cx + THUMB_GAP_X, ptSlider.y + THUMB_OFFSET_Y);

        POINT ptThumb;
        m_pThumb->GetPosition(&ptThumb);
        GetPosition(&ptSlider);
        if ( m_bHorizontal )
            m_nThumbBase = ptThumb.x - ptSlider.x;
        else
            m_nThumbBase = ptThumb.y - ptSlider.y;
    }

    CNIFTextBoard::SetPrimaryTextureName(strName, nOption1, nOption2);
    m_savedPrimaryTexture = m_currentPrimaryTexture;
}

// 0x488F40
void CNIFSliderCtrl::SetTrackTexture(LString strName)
{
    if ( m_pTrackTexture )
        ReleaseCachedTextureByName(m_strTrackTextureName);
    if ( !strName.empty() )
    {
        m_pTrackTexture = AcquireCachedTextureByName(strName);
        m_strTrackTextureName.assign(strName, 0, LString::npos);
    }
    else
    {
        m_pTrackTexture = NULL;
    }
}

// 0x4894C0
void CNIFSliderCtrl::SetPos(int nPos, BOOL bNotify)
{
    m_nPos = nPos;
    if ( nPos < m_nMin )
        m_nPos = m_nMin;
    if ( m_nPos > m_nMax )
        m_nPos = m_nMax;
    int nRange = m_nRange;   // the message's first pointer points at this copy
    if ( nRange <= 0 )
        m_nThumbOffset = 0;
    else
        m_nThumbOffset = (int)((double)(m_nPos - m_nMin) * (double)m_nTrackLength / (double)nRange);

    POINT ptThumb;
    m_pThumb->GetPosition(&ptThumb);
    POINT ptSlider;
    GetPosition(&ptSlider);
    if ( m_bHorizontal )
        ptThumb.x = ptSlider.x + m_nThumbBase + m_nThumbOffset;
    else
        ptThumb.y = m_nThumbOffset + m_nThumbBase + ptSlider.y;
    m_pThumb->MoveToAlias(ptThumb.x, ptThumb.y);

    if ( bNotify )
    {
        int anInfo[POS_INFO_DWORDS];   // only the value is set
        anInfo[POS_INFO_VALUE] = m_nPos;
        SSliderPosMessage msg;
        msg.pArgument = &nRange;
        msg.pInfo = anInfo;
        s_pMessageSender = NULL;   // this window starts a new message chain
        BubbleMessage(GetControlId(), MSG_VALUE_CHANGED, reinterpret_cast<const MSG*>(&msg), NULL);
    }
}

// 0x489600
void CNIFSliderCtrl::SetRange(int nFirst, int nSecond, int nStep, BOOL bNotify)
{
    if ( nFirst >= nSecond )
    {
        m_nMin = nSecond;
        m_nMax = nFirst;
        m_nRange = nFirst - nSecond;
    }
    else
    {
        m_nMin = nFirst;
        m_nMax = nSecond;
        m_nRange = nSecond - nFirst;
    }
    m_nStep = nStep;
    // As CIFSliderCtrl: the value is clamped with the arguments in their given order (SetPos clamps
    // it into [min, max] again).
    if ( m_nPos < nFirst )
        m_nPos = nFirst;
    if ( m_nPos > nSecond )
        m_nPos = nSecond;
    SetPos(m_nPos, bNotify);
}

// 0x489680
void CNIFSliderCtrl::Decrement()
{
    SetPos(m_nPos - m_nStep, TRUE);
}

// 0x4896A0
void CNIFSliderCtrl::Increment()
{
    SetPos(m_nStep + m_nPos, TRUE);
}

// 0x4896C0
void CNIFSliderCtrl::UpdateThumbDrag()
{
    int nMouseY = g_pControler->m_nMouseY;
    int nMouseX = g_pControler->m_nMouseX;
    RECT rcSlider;   // {x, y, cx, cy}
    GetRect(&rcSlider);
    RECT rcThumb;
    m_pThumb->GetRect(&rcThumb);

    // The thumb centre follows the cursor, kept on the track.
    int nStart;
    int nTarget;
    if ( m_bHorizontal )
    {
        nStart = rcSlider.left + m_nThumbBase;
        nTarget = nMouseX - rcThumb.right / 2;
    }
    else
    {
        nStart = rcSlider.top + m_nThumbBase;
        nTarget = nMouseY - rcThumb.bottom / 2;
    }
    if ( nTarget <= nStart )
        nTarget = nStart;
    if ( nTarget > nStart + m_nTrackLength )
        nTarget = nStart + m_nTrackLength;
    m_nThumbOffset = nTarget - nStart;
    if ( m_bHorizontal )
        rcThumb.left = nTarget;
    else
        rcThumb.top = nTarget;
    m_pThumb->MoveTo(rcThumb.left, rcThumb.top);

    // Not in the original (fix): the rounded step count is truncated before it is multiplied back, so the
    // value snaps to the step.
    float fStep = (float)m_nStep;
    float fSteps = (float)((double)m_nThumbOffset / (double)m_nTrackLength * (double)m_nRange / fStep + 0.5);
    SetPos((int)(fStep * (int)fSteps + (double)m_nMin), TRUE);
}
