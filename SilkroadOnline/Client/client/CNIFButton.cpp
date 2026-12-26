#include "CNIFButton.h"
#include "SGWndRuntimeClass.h"
#include "CNInterfaceManager.h"                 // RefreshContainedWindows after a visibility change
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115DEC0 (registered at 0xD645D0): "CNIFButton", sizeof 0x3BC, base CNIFStatic.
SGWndRuntimeClass g_CNIFButtonRuntimeClass("CNIFButton", CNIFButton::CreateObject, CNIFButton::DestroyObject,
                                           &g_CNIFStaticRuntimeClass, sizeof(CNIFButton), 0);

// 0xE15F30: the CNIFButton message map {base map 0xE15F38 (CNIFWnd's), entries 0x115DEE0}. The entry
// table holds only the end entry (all zero; the dynamic initializer 0xD64600 just stores its
// member-pointer fields), so CNIFButton handles no message of its own; the dispatcher
// CObjChild::DispatchMessageToHandlers (0xB92790) goes straight to the base maps.
BEGIN_MSGMAP(CNIFButton, CNIFWnd)
END_MSGMAP()

namespace
{
    const DWORD TIMER_REPEAT_DELAY = 1;     // first auto-repeat delay (started on the press)
    const DWORD TIMER_REPEAT       = 2;     // auto-repeat clicks
    const DWORD REPEAT_DELAY_MS    = 1000;
    const DWORD REPEAT_INTERVAL_MS = 50;

    const unsigned char FONT_STATE_NORMAL   = 0;
    const unsigned char FONT_STATE_DISABLED = 3;

    const UINT MSG_HOVER_ENTER = 0x4009;
    const UINT MSG_HOVER_LEAVE = 0x400A;
}

// 0x471550
CNIFButton::CNIFButton()   // : CNIFStatic() (0x481F20)
{
    m_pPressedTexture = NULL;
    m_pDisabledTexture = NULL;
    m_strDisabledName.assign("", (size_t)0);
    m_strPressedName.assign("", (size_t)0);
    m_byState = 0;
    m_savedPrimaryTexture = NULL;
    m_dwButtonFlags = 0;
    m_nLastMouseX = 0;
    m_nLastMouseY = 0;
    m_bButtonEnabled = 1;
    m_auxCachedTexture = NULL;
}

// 0x471650 (scalar deleting 0x471630, CNIFTextBoard thunk 0x4723B0)
CNIFButton::~CNIFButton()
{
    SetPressedTexture(LString(""));
    SetDisabledTexture(LString(""));
    // m_strPressedName / m_strDisabledName, then ~CNIFStatic (0x481FF0) - implicit.
}

// 0x4714B0
CNIFButton* CNIFButton::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFButton));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFButton();
}

// 0x471520
void CNIFButton::DestroyObject(CNIFButton* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFButton();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x471490)
void* CNIFButton::GetClassMetadataAddress()
{
    return &g_CNIFButtonRuntimeClass;
}

// slot 1 (0x4714A0): the dword at record+0x0C (0x115DECC).
INT_PTR CNIFButton::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFButtonRuntimeClass.pParent;
}

// slot 3 (0x471540)
void* CNIFButton::GetSharedDispatchMetadata()
{
    return &g_CNIFButtonMessageMap;
}

// slot 5 (0x472100)
void CNIFButton::OnTimer(DWORD dwTimerId)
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

// slot 10 (0x4717A0)
char CNIFButton::OnCreate(int /*nParam*/)
{
    return 1;
}

// slot 12 (0x471E20)
void CNIFButton::UpdateChildrenAndOrder()
{
    // The original inlines CNIFWnd's update (the text-board fade by the frame time).
    if ( m_bButtonEnabled )
        CNIFStatic::UpdateChildrenAndOrder();
}

// slot 13 (0x471E50)
int CNIFButton::DispatchEnabledPhases()
{
    return CNIFStatic::DispatchEnabledPhases();
}

// slot 17 (0x471EA0)
char CNIFButton::DispatchInputTree(MSG* pMsg)
{
    if ( !m_bButtonEnabled )
        return 1;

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
            m_currentPrimaryTexture = m_savedPrimaryTexture;
            // An auto-repeat button already reported its clicks while held.
            if ( !HasButtonFlags(BUTTON_FLAG_REPEAT)
                 && (ContainsPoint(x, y) || HasButtonFlags(BUTTON_FLAG_NOTIFY_DRAG)) )
                BubbleMessage(GetControlId(), 0, NULL, NULL);
        }
        ReleaseCapture();
        return 1;

    default:
        return 1;
    }
}

// slot 19 (0x472140)
void CNIFButton::OnWndMessage(const MSG* pMsg)
{
    if ( !(m_byState & STATE_PRESSED) && m_bButtonEnabled )
    {
        void* pTexture = NULL;
        bool bSwap = true;
        if ( pMsg->message == MSG_HOVER_ENTER )        // the "_focus" picture
            pTexture = m_auxCachedTexture;
        else if ( pMsg->message == MSG_HOVER_LEAVE )   // the normal picture
            pTexture = m_savedPrimaryTexture;
        else
            bSwap = false;
        if ( bSwap && pTexture )
            m_currentPrimaryTexture = pTexture;
    }
    CNIFStatic::OnWndMessage(pMsg);
}

// slot 23 (0x4721F0)
int CNIFButton::SetVisible(unsigned char bVisible)
{
    m_currentPrimaryTexture = m_savedPrimaryTexture;
    // The rest is CNIFWnd's SetVisible, inlined.
    return CNIFStatic::SetVisible(bVisible);
}

// secondary slot 13 (0x4717B0)
void CNIFButton::SetPrimaryTextureName(LString strName, int nOption1, int nOption2)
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
                SetAuxTextureByName(strFocus);
            }
        }

        LString strDisabled = strName.substr(0, strName.size() - 4);
        // Longer than the 8-character suffix (as in CIFButton).
        if ( strDisabled.size() > 8 )
        {
            LString strTail = strDisabled.substr(strDisabled.size() - 8, strName.size());
            if ( strTail.compare(0, strTail.size(), "_disable", 8) != 0 )
            {
                strDisabled.append("_disable", 8);
                strDisabled.append(".ddj", 4);
                SetDisabledTexture(strDisabled);
            }
        }
    }

    CNIFTextBoard::SetPrimaryTextureName(strName, nOption1, nOption2);
    m_savedPrimaryTexture = m_currentPrimaryTexture;
}

// 0x471DC0
void CNIFButton::SetEnabled(bool bEnabled)
{
    m_bButtonEnabled = bEnabled;
    if ( bEnabled )
    {
        m_font.SelectState(FONT_STATE_NORMAL);
        m_currentPrimaryTexture = m_savedPrimaryTexture;
    }
    else
    {
        ReleaseCapture();
        m_font.SelectState(FONT_STATE_DISABLED);
        m_currentPrimaryTexture = m_pDisabledTexture;
    }
}

// 0x471C40
void CNIFButton::SetPressedTexture(LString strName)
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

// 0x471D00 (original: this in ESI)
void CNIFButton::SetDisabledTexture(LString strName)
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
