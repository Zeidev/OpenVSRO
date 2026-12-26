#include "CIFVerticalSpinCtrl.h"
#include "CIFStatic.h"                          // g_CIFStaticRuntimeClass
#include "CIFButton.h"                          // g_CIFButtonRuntimeClass
#include "CIFStretchWnd.h"                      // g_CIFStretchWndRuntimeClass
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE98E8 (registration call 0xD6B550): "CIFVerticalSpinCtrl", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFVerticalSpinCtrlRuntimeClass("CIFVerticalSpinCtrl", CIFVerticalSpinCtrl::CreateObject,
                                                    CIFVerticalSpinCtrl::DestroyObject, &g_CIFWndRuntimeClass,
                                                    sizeof(CIFVerticalSpinCtrl), 0);

// 0xD9F1E0: the CIFVerticalSpinCtrl message map (Decrement 0x658650, Increment 0x658670), walked by the
// dispatcher.
BEGIN_MSGMAP(CIFVerticalSpinCtrl, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFVerticalSpinCtrl::Decrement)   // 0x658650
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CIFVerticalSpinCtrl::Increment)   // 0x658670
END_MSGMAP()

namespace
{
    // What the handlers of the value message (0x2806B) get in place of a MSG, as for CIFSliderCtrl:
    // a pointer to SetValue's argument slot and an info block whose fourth dword is the new value.
    struct SSpinValueMessage
    {
        int*  pArgument;   // +0x00
        int*  pInfo;       // +0x04 pInfo[3] = the new value
    };
    C_ASSERT(sizeof(SSpinValueMessage) == 8);

    enum { VALUE_INFO_DWORDS = 4, VALUE_INFO_VALUE = 3 };

    const char* const s_szFramePath  = "interface\\ifcommon\\com_blacksquare_";
    const char* const s_szUpArrow    = "interface\\underbar\\ub_up_arrow.ddj";
    const char* const s_szDownArrow  = "interface\\underbar\\ub_down_arrow.ddj";

    const float MIN_DIVISOR          = 0.1f;
    const DWORD FRAME_BACK_COLOR     = 0xFF000000;
    const int   KEEP_VALUE_A         = (int)0x80000000;   // SetRange: keep the current value
    const int   KEEP_VALUE_B         = (int)0x80000001;

    // The label formats by decimal count (0xE18B1C "%d", then "%0.1f" .. "%0.4f").
    const wchar_t* const s_apszValueFormats[CIFVerticalSpinCtrl::MAX_DECIMALS + 1] =
    {
        L"%d", L"%0.1f", L"%0.2f", L"%0.3f", L"%0.4f",
    };
}

// 0x6582E0
CIFVerticalSpinCtrl::CIFVerticalSpinCtrl()   // : CIFWnd() (0x654520)
{
    m_fDivisor    = 1.0f;
    m_pValueLabel = NULL;
    m_nMin        = 0;
    m_nValue      = 0;
    m_byDecimals  = 0;
    m_nMax        = 100;
    m_nStep       = 1;
}

// 0x658350 (scalar deleting 0x6585A0)
CIFVerticalSpinCtrl::~CIFVerticalSpinCtrl()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x658530
CIFVerticalSpinCtrl* CIFVerticalSpinCtrl::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFVerticalSpinCtrl));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFVerticalSpinCtrl();
}

// 0x6582B0
void CIFVerticalSpinCtrl::DestroyObject(CIFVerticalSpinCtrl* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFVerticalSpinCtrl();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x658340)
void* CIFVerticalSpinCtrl::GetClassMetadataAddress()
{
    return &g_CIFVerticalSpinCtrlRuntimeClass;
}

// slot 1 (0x658520): the dword at record+0x0C (0xEE98F4).
INT_PTR CIFVerticalSpinCtrl::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFVerticalSpinCtrlRuntimeClass.pParent;
}

// slot 3 (0x6582D0)
void* CIFVerticalSpinCtrl::GetSharedDispatchMetadata()
{
    return &g_CIFVerticalSpinCtrlMessageMap;
}

// secondary slot 5 (0x658370)
int CIFVerticalSpinCtrl::SetLayoutValue1(int value)
{
    if ( m_pValueLabel )
        return m_pValueLabel->SetLayoutValue1(value);
    return 0;   // the original returns an unset register
}

// secondary slot 6 (0x658390)
int CIFVerticalSpinCtrl::SetLayoutValue2(int value)
{
    if ( m_pValueLabel )
        return m_pValueLabel->SetLayoutValue2(value);
    return 0;   // the original returns an unset register
}

// slot 10 (0x658740)
char CIFVerticalSpinCtrl::OnCreate(int /*nParam*/)
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int nFieldWidth = rcWindow.right - BUTTON_WIDTH;

    RECT rcFrame = { 0, 0, nFieldWidth, rcWindow.bottom };
    CIFStretchWnd* pFrame = static_cast<CIFStretchWnd*>(
        CGWnd::CreateWnd(this, &g_CIFStretchWndRuntimeClass, &rcFrame, 0, 0));
    pFrame->LoadFrameTextures(LString(s_szFramePath));
    pFrame->VirtualHook47(0);
    pFrame->m_dwBackColor = FRAME_BACK_COLOR;   // inline 0x652DF0

    RECT rcButton = { nFieldWidth, 1, BUTTON_WIDTH, BUTTON_HEIGHT };
    CIFWnd* pUp = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rcButton, CONTROL_UP, 0));
    pUp->SetPrimaryTextureName(LString(s_szUpArrow), 0, 0);
    rcButton.top = rcWindow.bottom - BUTTON_HEIGHT;
    CIFWnd* pDown = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rcButton, CONTROL_DOWN, 0));
    pDown->SetPrimaryTextureName(LString(s_szDownArrow), 0, 0);

    RECT rcValue = { 6, 3, nFieldWidth - 6, rcWindow.bottom - 6 };
    m_pValueLabel = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcValue, CONTROL_VALUE, 0));
    m_pValueLabel->SetLayoutValue2(1);
    RefreshValueLabel();
    return 1;
}

// slot 36 (0x658690)
int CIFVerticalSpinCtrl::OnMouseWheel(int /*nKeys*/, int nDelta, int /*x*/, int /*y*/)
{
    const short nWheel = (short)nDelta;
    if ( nWheel > 0 )
        Decrement();
    else if ( nWheel < 0 )
        Increment();
    return 1;
}

// 0x6583B0
void CIFVerticalSpinCtrl::SetDisplayFormat(float fDivisor, BYTE byDecimals)
{
    m_fDivisor   = fDivisor < MIN_DIVISOR ? MIN_DIVISOR : fDivisor;
    m_byDecimals = byDecimals >= MAX_DECIMALS ? (BYTE)MAX_DECIMALS : byDecimals;
}

// 0x6583F0
void CIFVerticalSpinCtrl::RefreshValueLabel()
{
    if ( !m_pValueLabel || m_byDecimals > MAX_DECIMALS )
        return;
    const float fShown = (float)m_nValue / m_fDivisor;
    // "%d" takes an int (the original passes the double for every format).
    if ( m_byDecimals == 0 )
        m_pValueLabel->SetText(FormatToStaticWString(s_apszValueFormats[0], (int)fShown));
    else
        m_pValueLabel->SetText(FormatToStaticWString(s_apszValueFormats[m_byDecimals], (double)fShown));
}

// 0x6585C0
void CIFVerticalSpinCtrl::SetValue(int nValue, BOOL bNotify)
{
    int nArgument = nValue;   // the argument slot the message points at
    m_nValue = nValue;
    if ( nValue < m_nMin )
        m_nValue = m_nMin;
    if ( m_nValue > m_nMax )
        m_nValue = m_nMax;
    RefreshValueLabel();
    if ( bNotify )
    {
        int anInfo[VALUE_INFO_DWORDS];   // only the value is set
        anInfo[VALUE_INFO_VALUE] = m_nValue;
        SSpinValueMessage msg;
        msg.pArgument = &nArgument;
        msg.pInfo = anInfo;
        s_pMessageSender = NULL;   // this window starts a new message chain
        BubbleMessage(GetControlId(), MSG_VALUE_CHANGED, reinterpret_cast<const MSG*>(&msg), NULL);
    }
}

// 0x6586C0
void CIFVerticalSpinCtrl::SetRange(int nFirst, int nSecond, int nStep, int nValue)
{
    if ( nFirst >= nSecond )
    {
        m_nMin = nSecond;
        m_nMax = nFirst;
    }
    else
    {
        m_nMin = nFirst;
        m_nMax = nSecond;
    }
    m_nStep = nStep;
    if ( nValue != KEEP_VALUE_A && nValue != KEEP_VALUE_B )
        m_nValue = nValue;
    // The clamp uses the arguments in their given order.
    if ( m_nValue < nFirst )
        m_nValue = nFirst;
    if ( m_nValue > nSecond )
        m_nValue = nSecond;
    SetValue(m_nValue, 0);
}

// 0x658650
void CIFVerticalSpinCtrl::Decrement()
{
    SetValue(m_nValue - m_nStep, 1);
}

// 0x658670
void CIFVerticalSpinCtrl::Increment()
{
    SetValue(m_nValue + m_nStep, 1);
}
