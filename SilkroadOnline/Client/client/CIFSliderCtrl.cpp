#include "CIFSliderCtrl.h"
#include "CIFButton.h"
#include "CControler.h"                         // g_pControler: the cursor position
#include "SGWndRuntimeClass.h"
#include "CGInterface.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // IDirect3DTexture9 / D3DSURFACE_DESC
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EE9948 (registered at 0xD6B640): "CIFSliderCtrl", sizeof 0x3CC, base CIFWnd.
SGWndRuntimeClass g_CIFSliderCtrlRuntimeClass("CIFSliderCtrl", CIFSliderCtrl::CreateObject,
                                              CIFSliderCtrl::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFSliderCtrl), 0);

// 0xD9F640: the CIFSliderCtrl message map {base map 0xD9E6CC (CIFWnd's), entries 0xEB7008}: command 1
// (a button click) from child 1 -> Decrement 0x659A50, child 2 -> Increment 0x659A70, child 3 ->
// UpdateThumbDrag 0x659A90. The handlers are stored by a dynamic initializer (0xD6B650); the
// dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFSliderCtrl, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFSliderCtrl::Decrement)         // 0x659A50
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFSliderCtrl::Increment)         // 0x659A70
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CIFSliderCtrl::UpdateThumbDrag)   // 0x659A90
END_MSGMAP()

// --- the game interface (unported; only its presence matters here) ---

namespace
{
    // What the handlers of the value message (0x2806B) get in place of a MSG: two pointers, to SetPos's
    // argument slot (the requested value, or value - min once the thumb offset was computed) and to an
    // info block whose fourth dword is the clamped value.
    struct SSliderPosMessage
    {
        int*  pArgument;   // +0x00
        int*  pInfo;       // +0x04 pInfo[3] = the new value
    };
    C_ASSERT(sizeof(SSliderPosMessage) == 8);

    enum { POS_INFO_DWORDS = 4, POS_INFO_VALUE = 3 };

    const char* const s_szSliderLayout = "resinfo\\ifsliderctrl.txt";

    // A child button takes the size of its texture's top level.
    void SizeButtonToTexture(CIFButton* pButton)
    {
        IDirect3DTexture9* pTexture = static_cast<IDirect3DTexture9*>(pButton->m_currentPrimaryTexture);
        D3DSURFACE_DESC desc;
        pTexture->GetLevelDesc(0, &desc);
        pButton->SetExtentAlias(desc.Width, desc.Height);
    }

    // A child button's picture, or hidden without one (CIFButton's CTextBoard slot 13).
    void SetButtonImage(CIFButton* pButton, const LString& strName)
    {
        if ( !strName.empty() )
            static_cast<CTextBoard*>(pButton)->SetPrimaryTextureName(strName, 0, 0);
        else
            pButton->SetVisible(0);
    }
}

// 0x659B90
CIFSliderCtrl::CIFSliderCtrl()   // : CIFWnd() (0x654520)
{
    // m_strDisabledName self-constructs.
    m_pDisabledTexture = NULL;
    m_nPos = 0;
    // The rest is set by OnCreate.
}

// 0x659C00 (scalar deleting 0x659CD0, CTextBoard thunk 0x659BE0)
CIFSliderCtrl::~CIFSliderCtrl()
{
    // m_strDisabledName, then ~CIFWnd (0x653720) - implicit. The disabled texture is not released.
}

// 0x659C60
CIFSliderCtrl* CIFSliderCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSliderCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSliderCtrl();
}

// 0x659530
void CIFSliderCtrl::DestroyObject(CIFSliderCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSliderCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x659BD0)
void* CIFSliderCtrl::GetClassMetadataAddress()
{
    return &g_CIFSliderCtrlRuntimeClass;
}

// slot 1 (0x659BF0): the dword at record+0x0C (0xEE9954).
INT_PTR CIFSliderCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSliderCtrlRuntimeClass.pParent;
}

// slot 3 (0x659550)
void* CIFSliderCtrl::GetSharedDispatchMetadata()
{
    return &g_CIFSliderCtrlMessageMap;
}

// slot 4 (0x659560)
int CIFSliderCtrl::ReturnMinusOneForArgument(void* pId)
{
    int nId = (int)(INT_PTR)pId;
    if ( nId == m_nDecButtonId )
        return ROLE_DECREMENT;
    if ( nId == m_nIncButtonId )
        return ROLE_INCREMENT;
    return nId == m_nThumbId ? ROLE_THUMB : ROLE_NONE;
}

// slot 10 (0x6595A0)
char CIFSliderCtrl::OnCreate(int /*nParam*/)
{
    RECT rcWnd;
    GetRect(&rcWnd);   // read but unused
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
    m_by390 = 0;
    m_bHorizontal = 1;
    return 1;
}

// slot 13 (0x659860)
int CIFSliderCtrl::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// secondary slot 9 (0x659890)
unsigned char CIFSliderCtrl::SetAlpha(unsigned char byAlpha)
{
    return CTextBoard::SetAlpha(byAlpha);
}

// secondary slot 13 (0x65A0F0)
void CIFSliderCtrl::SetPrimaryTextureName(LString strName, int nOption1, int nOption2)
{
    if ( strName.size() > 4 && g_pCGInterface )
    {
        LString strDisabled = strName.substr(0, strName.size() - 4);
        // Longer than the 8-character suffix (as in CIFButton).
        if ( strDisabled.size() > 8 )
        {
            LString strTail = strDisabled.substr(strDisabled.size() - 8, strName.size());
            if ( !(strTail == "_disable") )
            {
                strDisabled.append("_disable");
                strDisabled.append(".ddj");
                SetDisabledTexture(strDisabled);
            }
        }
    }
    CTextBoard::SetPrimaryTextureName(strName, nOption1, nOption2);
    m_savedPrimaryTexture = m_currentPrimaryTexture;
}

// 0x659A50
void CIFSliderCtrl::Decrement()
{
    SetPos(m_nPos - m_nStep, TRUE);
}

// 0x659A70
void CIFSliderCtrl::Increment()
{
    SetPos(m_nStep + m_nPos, TRUE);
}

// 0x659A90
void CIFSliderCtrl::UpdateThumbDrag()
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

// 0x659620
void CIFSliderCtrl::BindSliderControls(CIFButton* pDecButton, CIFButton* pIncButton, CIFButton* pThumb)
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

    POINT ptThumb;
    m_pThumb->GetPosition(&ptThumb);
    POINT ptSlider;
    GetPosition(&ptSlider);
    m_nThumbBase = m_bHorizontal ? ptThumb.x - ptSlider.x : ptThumb.y - ptSlider.y;
}

// 0x6596F0
void CIFSliderCtrl::PositionTrackChildren(int nDecX, int nDecY, int nIncX, int nIncY, int nThumbX, int nThumbY)
{
    POINT ptSlider;
    GetPosition(&ptSlider);
    m_pDecButton->MoveToAlias(ptSlider.x + nDecX, ptSlider.y + nDecY);
    m_pIncButton->MoveToAlias(ptSlider.x + nIncX, ptSlider.y + nIncY);
    m_pThumb->MoveToAlias(ptSlider.x + nThumbX, ptSlider.y + nThumbY);

    POINT ptThumb;
    m_pThumb->GetPosition(&ptThumb);
    GetPosition(&ptSlider);
    m_nThumbBase = m_bHorizontal ? ptThumb.x - ptSlider.x : ptThumb.y - ptSlider.y;
}

// 0x6597D0
void CIFSliderCtrl::SetEnabled(bool bEnabled)
{
    if ( (m_bEnabled != 0) == bEnabled )
        return;
    CGWnd::SetEnabled(bEnabled);
    m_pDecButton->SetVisible(bEnabled);
    m_pIncButton->SetVisible(bEnabled);
    m_pThumb->SetVisible(bEnabled);
    if ( bEnabled )
        m_currentPrimaryTexture = m_savedPrimaryTexture;
    else
        m_currentPrimaryTexture = m_pDisabledTexture;
}

// 0x6598A0
void CIFSliderCtrl::SetPos(int nPos, BOOL bNotify)
{
    int nArgument = nPos;   // the argument slot the message points at
    m_nPos = nPos;
    if ( nPos < m_nMin )
        m_nPos = m_nMin;
    if ( m_nPos > m_nMax )
        m_nPos = m_nMax;
    if ( m_nRange <= 0 )
    {
        m_nThumbOffset = 0;
    }
    else
    {
        nArgument = m_nPos - m_nMin;
        m_nThumbOffset = (int)((double)nArgument * (double)m_nTrackLength / (double)m_nRange);
    }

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
        msg.pArgument = &nArgument;
        msg.pInfo = anInfo;
        s_pMessageSender = NULL;   // this window starts a new message chain
        BubbleMessage(GetControlId(), MSG_VALUE_CHANGED, reinterpret_cast<const MSG*>(&msg), NULL);
    }
}

// 0x6599E0
void CIFSliderCtrl::SetRange(int nFirst, int nSecond, int nStep, BOOL bNotify)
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
    if ( m_nPos < nFirst )
        m_nPos = nFirst;
    if ( m_nPos > nSecond )
        m_nPos = nSecond;
    SetPos(m_nPos, bNotify);
}

// 0x659CF0
void CIFSliderCtrl::SetDisabledTexture(LString strName)
{
    if ( m_pDisabledTexture )
        ReleaseCachedTextureByName(m_strDisabledName);
    if ( !strName.empty() )
    {
        m_pDisabledTexture = AcquireCachedTextureByName(strName);
        m_strDisabledName.assign(strName, 0, LString::npos);
    }
    else
    {
        m_pDisabledTexture = NULL;
    }
}

// 0x659DA0
void CIFSliderCtrl::CreateTrackImages(LString strDecButton, LString strIncButton, LString strThumb)
{
    m_resource.SetResourceNameAndHash(s_szSliderLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pDecButton = static_cast<CIFButton*>(m_resource.FindValueByKey(ROLE_DECREMENT, true));
    m_pIncButton = static_cast<CIFButton*>(m_resource.FindValueByKey(ROLE_INCREMENT, true));
    m_pThumb = static_cast<CIFButton*>(m_resource.FindValueByKey(ROLE_THUMB, true));

    SetButtonImage(m_pDecButton, strDecButton);
    SetButtonImage(m_pIncButton, strIncButton);
    SetButtonImage(m_pThumb, strThumb);

    SizeButtonToTexture(m_pDecButton);
    SizeButtonToTexture(m_pIncButton);
    SizeButtonToTexture(m_pThumb);

    m_nDecButtonId = m_pDecButton->GetControlId();
    m_nIncButtonId = m_pIncButton->GetControlId();
    m_nThumbId = m_pThumb->GetControlId();
    m_pDecButton->AddButtonFlags(CIFButton::BUTTON_FLAG_REPEAT);
    m_pIncButton->AddButtonFlags(CIFButton::BUTTON_FLAG_REPEAT);
    m_pThumb->AddButtonFlags(CIFButton::BUTTON_FLAG_NOTIFY_DRAG);

    POINT ptThumb;
    m_pThumb->GetPosition(&ptThumb);
    POINT ptSlider;
    GetPosition(&ptSlider);
    m_nThumbBase = m_bHorizontal ? ptThumb.x - ptSlider.x : ptThumb.y - ptSlider.y;
}
