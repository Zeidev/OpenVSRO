#include "CIFButton.h"
#include "SGWndRuntimeClass.h"
#include "CGInterface.h"
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CGEffSoundBody.h"                     // g_pSoundBody (snd_button_click)
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <math.h>                               // sqrt
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EE9828 (registered at 0xD6B240): "CIFButton", sizeof 0x3D4, base CIFStatic.
SGWndRuntimeClass g_CIFButtonRuntimeClass("CIFButton", CIFButton::CreateObject, CIFButton::DestroyObject,
                                          &g_CIFStaticRuntimeClass, sizeof(CIFButton), 0);

// 0xD9E8D0: the CIFButton message map {base map 0xD9E6CC (CIFWnd's), entries 0xEB6B00}: command 0x4007
// (capture changed) -> OnCaptureChanged 0x656060. The entry's handler is stored by a dynamic
// initializer (0xD6B250); the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFButton, CIFWnd)
    MSGMAP_ENTRY(0x4007, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFButton::OnCaptureChanged)   // 0x656060
END_MSGMAP()

// --- the game interface (unported; only its presence matters here) ---

namespace
{
    const char* const s_szIFButtonFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFButton.cpp";

    const DWORD TIMER_REPEAT_DELAY = 1;     // first auto-repeat delay (started on the press)
    const DWORD TIMER_REPEAT       = 2;     // auto-repeat clicks
    const DWORD REPEAT_DELAY_MS    = 1000;
    const DWORD REPEAT_INTERVAL_MS = 50;

    const DWORD TEXT_COLOR_SLOT3 = 0xFFE6E6E6;   // VirtualHook40: font colour slot 3

    const int FONT_STATE_NORMAL   = 0;
    const int FONT_STATE_DISABLED = 3;
}

// 0x656490
CIFButton::CIFButton()   // : CIFStatic() (0x64D5F0)
{
    m_strDisabledName.assign("", (size_t)0);
    m_byState = 0;
    m_by1B8 = 0;
    m_savedPrimaryTexture = NULL;
    m_pPressedTexture = NULL;
    m_pDisabledTexture = NULL;
    m_dwButtonFlags = 0;
    m_nLastMouseX = 0;
    m_nLastMouseY = 0;
    m_bButtonEnabled = 1;
    m_auxCachedTexture = NULL;
}

// 0x656760 (scalar deleting 0x656C30, CTextBoard thunk 0x656570)
CIFButton::~CIFButton()
{
    SetPressedTexture(LString(""));
    if ( g_pCGInterface )
        SetDisabledTexture(LString(""));
    // m_strPressedName / m_strDisabledName, then ~CIFStatic (0x64D690) - implicit.
}

// 0x6566F0
CIFButton* CIFButton::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFButton));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFButton();
}

// 0x655E60
void CIFButton::DestroyObject(CIFButton* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFButton();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x656560)
void* CIFButton::GetClassMetadataAddress()
{
    return &g_CIFButtonRuntimeClass;
}

// slot 1 (0x656580): the dword at record+0x0C (0xEE9834).
INT_PTR CIFButton::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFButtonRuntimeClass.pParent;
}

// slot 3 (0x655E80)
void* CIFButton::GetSharedDispatchMetadata()
{
    return &g_CIFButtonMessageMap;
}

// slot 5 (0x655F40)
void CIFButton::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId == TIMER_REPEAT_DELAY )
    {
        KillTimer(TIMER_REPEAT_DELAY);
        AddTimer(TIMER_REPEAT, REPEAT_INTERVAL_MS);
    }
    else if ( dwTimerId == TIMER_REPEAT )
    {
        BubbleMessage(GetControlId(), 0, NULL, NULL);
    }
}

// slot 10 (0x655E90)
char CIFButton::OnCreate(int nParam)
{
    return CIFStatic::OnCreate(nParam);
}

// slot 12 (0x655F20)
void CIFButton::UpdateChildrenAndOrder()
{
    if ( m_bButtonEnabled )
        CIFStatic::UpdateChildrenAndOrder();
}

// slot 13 (0x655F30)
int CIFButton::DispatchEnabledPhases()
{
    return CIFStatic::DispatchEnabledPhases();
}

// slot 17 (0x656160)
char CIFButton::DispatchInputTree(MSG* pMsg)
{
    if ( !m_bButtonEnabled )
        return 1;

    RECT rcWnd;
    GetRect(&rcWnd);   // read but unused

    int x = pMsg->pt.x;
    int y = pMsg->pt.y;
    switch ( pMsg->message )
    {
    case WM_MOUSEMOVE:
        m_nLastMouseX = x;
        m_nLastMouseY = y;
        if ( m_byState & STATE_CAPTURED )
        {
            if ( ContainsPoint(x, y) )
            {
                if ( HasButtonFlags(BUTTON_FLAG_REPEAT) )
                {
                    EnableTimer(TIMER_REPEAT_DELAY);
                    EnableTimer(TIMER_REPEAT);
                }
                if ( !(m_byState & STATE_PRESSED) )
                {
                    m_byState |= STATE_PRESSED;
                    if ( !HasButtonFlags(BUTTON_FLAG_RADIO) )
                        m_currentPrimaryTexture = m_pPressedTexture;
                }
            }
            else
            {
                if ( HasButtonFlags(BUTTON_FLAG_REPEAT) )
                {
                    DisableTimer(TIMER_REPEAT_DELAY);
                    DisableTimer(TIMER_REPEAT);
                }
                if ( m_byState & STATE_PRESSED )
                {
                    m_byState &= ~STATE_PRESSED;
                    if ( !HasButtonFlags(BUTTON_FLAG_RADIO) )
                        m_currentPrimaryTexture = m_savedPrimaryTexture;
                }
            }
            if ( HasButtonFlags(BUTTON_FLAG_NOTIFY_DRAG) )
                BubbleMessage(GetControlId(), 0, NULL, NULL);
        }
        return 0;

    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
        m_nLastMouseX = x;
        m_nLastMouseY = y;
        if ( ContainsPoint(x, y) )
        {
            m_byState |= STATE_CAPTURED | STATE_PRESSED;
            if ( !HasButtonFlags(BUTTON_FLAG_RADIO) )
                m_currentPrimaryTexture = m_pPressedTexture;
            SetCapture();
            if ( HasButtonFlags(BUTTON_FLAG_REPEAT) )
            {
                BubbleMessage(GetControlId(), 0, NULL, NULL);
                AddTimer(TIMER_REPEAT_DELAY, REPEAT_DELAY_MS);
            }
        }
        return 1;

    case WM_LBUTTONUP:
        m_nLastMouseX = x;
        m_nLastMouseY = y;
        if ( !(m_byState & STATE_CAPTURED) )
            return 1;
        m_byState &= ~STATE_CAPTURED;
        if ( HasButtonFlags(BUTTON_FLAG_REPEAT) )
        {
            KillTimer(TIMER_REPEAT_DELAY);
            KillTimer(TIMER_REPEAT);
        }
        if ( m_byState & STATE_PRESSED )
        {
            m_byState &= ~STATE_PRESSED;
            if ( !HasButtonFlags(BUTTON_FLAG_RADIO) )
                m_currentPrimaryTexture = m_savedPrimaryTexture;
            // An auto-repeat button already reported its clicks while held.
            if ( !HasButtonFlags(BUTTON_FLAG_REPEAT) )
            {
                if ( ContainsPoint(x, y) )
                {
                    BubbleMessage(GetControlId(), 0, NULL, NULL);
                    g_pSoundBody->PlayUiSound(L"snd_button_click");
                }
                else if ( HasButtonFlags(BUTTON_FLAG_NOTIFY_DRAG) )
                {
                    BubbleMessage(GetControlId(), 0, NULL, NULL);
                }
            }
        }
        ReleaseCapture();
        return 1;

    default:
        return 1;
    }
}

// slot 19 (0x656430)
void CIFButton::OnWndMessage(const MSG* pMsg)
{
    if ( !(m_byState & STATE_PRESSED) && !HasButtonFlags(BUTTON_FLAG_RADIO) && IsEnabled() )
    {
        void* pTexture = NULL;
        bool bSwap = true;
        if ( pMsg->message == 0x4009 )        // hover enter: the "_focus" picture
            pTexture = m_auxCachedTexture;
        else if ( pMsg->message == 0x400A )   // hover leave: the normal picture
            pTexture = m_savedPrimaryTexture;
        else
            bSwap = false;
        if ( bSwap && pTexture )
            m_currentPrimaryTexture = pTexture;
    }
    CIFStatic::OnWndMessage(pMsg);
}

// slot 23 (0x656040)
int CIFButton::SetVisible(unsigned char bVisible)
{
    m_currentPrimaryTexture = m_savedPrimaryTexture;
    return CIFStatic::SetVisible(bVisible);
}

// slot 40 (0x655EA0)
void CIFButton::VirtualHook40()
{
    m_fontTexture.SetColorSlot(3, TEXT_COLOR_SLOT3);
}

// slot 44 (0x6560B0)
bool CIFButton::ContainsPoint(int x, int y)
{
    if ( !CIFStatic::ContainsPoint(x, y) )
        return false;
    if ( !HasButtonFlags(BUTTON_FLAG_ROUND) )
        return true;

    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    double dx = (double)(x - (rc.right / 2 + rc.left));
    int    dy = y - (rc.top + rc.bottom / 2);
    float  fDistSq = (float)(dx * dx + (double)(dy * dy));
    float  fDist = (float)sqrt(fDistSq);
    return (int)fDist <= rc.right / 2;
}

// secondary slot 13 (0x656880)
void CIFButton::SetPrimaryTextureName(LString strName, int nOption1, int nOption2)
{
    if ( strName.size() > 4 )
    {
        // "<base>.ddj" -> "<base>_press.ddj" unless the base already ends with the suffix.
        LString strPressed = strName.substr(0, strName.size() - 4);
        if ( strPressed.size() > 6 )
        {
            LString strTail = strPressed.substr(strPressed.size() - 6, strName.size());
            if ( strTail.compare(0, strTail.size(), "_press", 6) != 0 )
            {
                strPressed.append("_press", 6);
                strPressed.append(".ddj", 4);
                SetPressedTexture(strPressed);
            }
        }

        LString strFocus = strName.substr(0, strName.size() - 4);
        if ( strFocus.size() > 6 )
        {
            LString strTail = strFocus.substr(strFocus.size() - 6, strName.size());
            if ( strTail.compare(0, strTail.size(), "_focus", 6) != 0 )
            {
                strFocus.append("_focus", 6);
                strFocus.append(".ddj", 4);
                SetAuxiliaryTextureName(strFocus);
            }
        }

        if ( g_pCGInterface )
        {
            LString strDisabled = strName.substr(0, strName.size() - 4);
            // The base must be longer than the 8-character suffix (the original tests > 6, and substr
            // throws for a base of 7 characters).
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
    }

    CTextBoard::SetPrimaryTextureName(strName, nOption1, nOption2);
    m_savedPrimaryTexture = m_currentPrimaryTexture;
}

// 0x656060
int CIFButton::OnCaptureChanged(int bCaptured, int /*lParam*/)
{
    if ( !bCaptured && (m_byState & STATE_CAPTURED) )
    {
        m_byState &= ~STATE_CAPTURED;
        if ( m_byState & STATE_PRESSED )
        {
            m_byState &= ~STATE_PRESSED;
            if ( !HasButtonFlags(BUTTON_FLAG_RADIO) )
                m_currentPrimaryTexture = m_savedPrimaryTexture;
        }
    }
    return 1;
}

// 0x655EC0
void CIFButton::SetEnabled(bool bEnabled)
{
    m_bButtonEnabled = bEnabled;
    if ( bEnabled )
    {
        m_fontTexture.SelectState(FONT_STATE_NORMAL);
        m_currentPrimaryTexture = m_savedPrimaryTexture;
    }
    else
    {
        ReleaseCapture();
        m_fontTexture.SelectState(FONT_STATE_DISABLED);
        m_currentPrimaryTexture = m_pDisabledTexture;
    }
}

// 0x655FE0
void CIFButton::SetRadioSelected(bool bSelected)
{
    if ( !HasButtonFlags(BUTTON_FLAG_RADIO)
         && !BSAssertDialog(414, s_szIFButtonFile, "This Functions Must be called at Radio Button") )
        __debugbreak();
    if ( bSelected )
        m_currentPrimaryTexture = m_pPressedTexture;
    else
        m_currentPrimaryTexture = m_savedPrimaryTexture;
}

// 0x656590
void CIFButton::SetPressedTexture(LString strName)
{
    if ( m_pPressedTexture )
        ReleaseCachedTextureByName(m_strPressedName);
    if ( !strName.empty() )
    {
        m_pPressedTexture = AcquireCachedTextureByName(strName);
        m_strPressedName.assign(strName, 0, LString::npos);
    }
    else
    {
        m_pPressedTexture = NULL;
    }
}

// 0x656640
void CIFButton::SetDisabledTexture(LString strName)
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
