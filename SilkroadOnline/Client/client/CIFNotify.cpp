#include "CIFNotify.h"
#include "CIFStatic.h"
#include "CGame.h"                               // GetCurrentDisplayConfig
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC208 (registered at 0xD71CD0): "CIFNotify", sizeof 0x7DC, base CIFStretchWnd.
SGWndRuntimeClass g_CIFNotifyRuntimeClass("CIFNotify", CIFNotify::CreateObject, CIFNotify::DestroyObject,
                                   &g_CIFStretchWndRuntimeClass, sizeof(CIFNotify), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifnotify.txt";
    const DWORD INITIAL_TIME     = 1000;   // ms (ctor)
    const DWORD SHOW_TIME        = 7000;   // ms a notice stays up
    const DWORD FADE_TIME        = 2000;   // ms of fading at the end
    const BYTE  FULL_ALPHA       = 255;
    const BYTE  BACKING_ALPHA    = 128;    // the backing's alpha at full text alpha
    const int   TEXT_MASK_SLOT   = 5;
}

// 0x7B3C40
CIFNotify::CIFNotify()   // : CIFStretchWnd() (0x819120)
{
    m_nPosY          = 0;
    m_bActive        = false;
    m_dwRemainingMs  = INITIAL_TIME;
}

// 0x7B3C90: ~CIFStretchWnd (0x8192B0).
CIFNotify::~CIFNotify()
{
}

// 0x7B3D90
CIFNotify* CIFNotify::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNotify));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNotify();
}

// 0x7B3C10
void CIFNotify::DestroyObject(CIFNotify* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNotify();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B3C80)
void* CIFNotify::GetClassMetadataAddress()
{
    return &g_CIFNotifyRuntimeClass;
}

// slot 1 (0x7B3D80): the dword at record+0x0C.
INT_PTR CIFNotify::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNotifyRuntimeClass.pParent;
}

// slot 10 (0x7B3FE0)
char CIFNotify::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pText = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_TEXT, true));
    LoadEdgeTextures(LString("interface\\ifcommon\\com_notice_edge2.ddj"),
                     LString("interface\\ifcommon\\com_notice_edge.ddj"),
                     LString("interface\\ifcommon\\com_notice_edge2.ddj"),
                     LString("interface\\ifcommon\\com_notice_edge.ddj"));
    LoadSharedCornerTexture(LString("interface\\ifcommon\\com_notice_corner.ddj"));
    SetEdgeOrientation(0);
    SetCornerOrientation(0);
    m_pText->FontTexture().AddMaskSlot(TEXT_MASK_SLOT, 2);
    SetActive(false);
    return 1;
}

// slot 12 (0x7B3E20)
void CIFNotify::UpdateChildrenAndOrder()
{
    if ( !m_bActive )
        return;
    if ( m_dwRemainingMs )
    {
        if ( m_dwRemainingMs > g_dwElapsedTime )
            m_dwRemainingMs -= g_dwElapsedTime;
        else
            m_dwRemainingMs = 0;
        if ( m_dwRemainingMs <= FADE_TIME )
            SetAlpha((unsigned char)(FULL_ALPHA * m_dwRemainingMs / FADE_TIME));
        return;
    }
    SetActive(false);
    m_pText->SetVisible(0);
    SetExtentAlias(0, 0);
}

// slot 13 (0x7B3CB0)
int CIFNotify::DispatchEnabledPhases()
{
    if ( !m_bActive )
        return 0;   // the original returns an unset register here
    const BYTE byAlpha = (BYTE)(BACKING_ALPHA - (FULL_ALPHA - m_currentAlpha) / 2);
    DrawFlatBuffered(D3DCOLOR_ARGB(byAlpha, m_byRed, m_byGreen, m_byBlue));
    return CIFStretchWnd::DispatchEnabledPhases();
}

// 0x7B3D10
void CIFNotify::SetTextColor(BYTE byRed, BYTE byGreen, BYTE byBlue)
{
    m_byRed   = byRed;
    m_byGreen = byGreen;
    m_byBlue  = byBlue;
}

// 0x7B3D40
void CIFNotify::SetVerticalPosition(int y)
{
    m_nPosY = y;
}

// 0x7B3D50
void CIFNotify::SetActive(bool bActive)
{
    m_bActive = bActive;
    SetVisible(bActive);
}

// 0x7B3EB0
void CIFNotify::ShowNotification(const LWString* pText)
{
    SetActive(true);
    m_dwRemainingMs = SHOW_TIME;
    m_pText->SetText(pText->c_str());
    const int x = GetCurrentDisplayConfig()->nScreenWidth / 2 - m_pText->FontTexture().GetTextWidth() / 2;
    SetAlpha(FULL_ALPHA);
    MoveTo(x, m_nPosY);
    const int cx = m_pText->FontTexture().GetTextWidth();
    const int cy = m_pText->FontTexture().GetTextHeight();
    SetExtentAlias(cx, cy);
    m_pText->SetExtentAlias(cx, cy);
    SetStretchSize(cx, cy);
    UpdateVerticesAtPosition((float)x, (float)m_nPosY, 1.0f);
    m_pText->SetVisible(1);
}
