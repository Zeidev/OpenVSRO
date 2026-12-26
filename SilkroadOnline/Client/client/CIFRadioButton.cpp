#include "CIFRadioButton.h"
#include "CIFButton.h"                          // the units' buttons, g_CIFButtonRuntimeClass
#include "CIFStatic.h"                          // the labels and the title, g_CIFStaticRuntimeClass
#include "SGWndRuntimeClass.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame: the default font
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdarg.h>                             // va_list
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE98A8 (registered at 0xD6B330): "CIFRadioButton", sizeof 0x39C, base CIFWnd.
SGWndRuntimeClass g_CIFRadioButtonRuntimeClass("CIFRadioButton", CIFRadioButton::CreateObject,
                                               CIFRadioButton::DestroyObject, &g_CIFWndRuntimeClass,
                                               sizeof(CIFRadioButton), 0);

// 0xD9EE50: the CIFRadioButton message map {base map 0xD9E6CC (CIFWnd's), entries 0xEB6C20}: ten
// entries, command 0 (code 1) of the controls 100..109 (signature 12, void ()) -> OnButtonPressed
// 0x657AD0. The handlers are stored by a dynamic initializer (0xD6B360); the dispatcher is the
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFRadioButton, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 102, 102, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 103, 103, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 104, 104, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 105, 105, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 106, 106, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 107, 107, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 108, 108, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
    MSGMAP_ENTRY(0x1, 0x0, 109, 109, MSGSIG_V, CIFRadioButton::OnButtonPressed)   // 0x657AD0
END_MSGMAP()

namespace
{
    const char* const s_szRadioButtonFile = "D:\\vss-od\\Silkroad\\Client\\client\\IFRadioButton.cpp";

    const char* const s_szUnitOffTexture = "interface\\ifcommon\\com_radiobutton_off.ddj";
    const char* const s_szUnitOnTexture  = "interface\\ifcommon\\com_radiobutton_on.ddj";

    const int   UNIT_BUTTON_SIZE  = 16;           // the button is 16 x 16
    const int   LABEL_TOP_OFFSET  = 3;            // the label sits 3 pixels lower ...
    const int   LABEL_HEIGHT_TRIM = 4;            // ... and 4 pixels shorter than the button
    const DWORD LABEL_COLOR_ENABLED  = 0xFFFFFFFF;
    const DWORD LABEL_COLOR_DISABLED = 0xFF999999;
}

// 0x6576F0
CIFRadioButton::CIFRadioButton()   // : CIFWnd() (0x654520)
{
    m_bReserved36C = 0;
    m_nRadioButtonNum = 0;
    m_ppButtons = NULL;
    m_ppLabels = NULL;
    m_nLabelLayout = 0;
    m_pTitle = NULL;
    m_nSelected = 0;
    m_nUnitSpacing = 30;
    m_nLabelOffsetX = 28;
    m_nLabelWidth = 92;
    m_nOriginX = 21;
    m_nOriginY = 43;
}

// 0x657780 (scalar deleting 0x657AB0, CTextBoard thunk 0x657A20)
CIFRadioButton::~CIFRadioButton()
{
    if ( m_ppButtons )
    {
        delete[] m_ppButtons;
        m_ppButtons = NULL;
    }
    if ( m_ppLabels )
    {
        delete[] m_ppLabels;
        m_ppLabels = NULL;
    }
    // ~CIFWnd (0x653720) - implicit.
}

// 0x657A40
CIFRadioButton* CIFRadioButton::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFRadioButton));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFRadioButton();
}

// 0x6576C0
void CIFRadioButton::DestroyObject(CIFRadioButton* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFRadioButton();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x657770)
void* CIFRadioButton::GetClassMetadataAddress()
{
    return &g_CIFRadioButtonRuntimeClass;
}

// slot 1 (0x657A30): the dword at record+0x0C (0xEE98B4).
INT_PTR CIFRadioButton::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFRadioButtonRuntimeClass.pParent;
}

// slot 3 (0x6576E0)
void* CIFRadioButton::GetSharedDispatchMetadata()
{
    return &g_CIFRadioButtonMessageMap;
}

// slot 10 (0x6577E0)
char CIFRadioButton::OnCreate(int /*nParam*/)
{
    RECT rcTitle = { 40, 8, 91, 12 };   // {x, y, cx, cy}
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcTitle,
                                                         CONTROL_TITLE, 0));
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetVisible(0);
    RECT rcNoMargins = { 0, 0, 0, 0 };
    m_pTitle->SetClientMargins(&rcNoMargins);
    m_bReserved36C = 0;
    return 1;
}

// 0x657890
void CIFRadioButton::SetButtonEnabled(int nIndex, char bEnabled)
{
    if ( nIndex < 0 || nIndex >= m_nRadioButtonNum )
        if ( !BSAssertDialog(112, s_szRadioButtonFile, "nIndex >= 0 && nIndex < m_nRadioButtonNum") )
            __debugbreak();
    m_ppButtons[nIndex]->SetEnabled(bEnabled != 0);
    m_ppLabels[nIndex]->m_fontTexture.SetAllColorSlots(bEnabled ? LABEL_COLOR_ENABLED : LABEL_COLOR_DISABLED);
}

// 0x657970
void CIFRadioButton::CheckUnitCount(int nCount, int /*nUnused*/)
{
    if ( nCount <= 0 )
        if ( !BSAssertDialog(224, s_szRadioButtonFile, "The Number of Radio Button Unit is f than 1") )
            __debugbreak();
}

// 0x6579A0
int CIFRadioButton::ShowTitle(unsigned char bVisible)
{
    return m_pTitle->SetVisible(bVisible);
}

// 0x6579B0
void CIFRadioButton::SelectButton(int nIndex)
{
    if ( !m_ppButtons[nIndex]->IsEnabled() )
        return;
    for ( int i = 0; i < m_nRadioButtonNum; ++i )
        m_ppButtons[i]->SetRadioSelected(i == nIndex);
    m_nSelected = nIndex;
}

// 0x657AD0
void CIFRadioButton::OnButtonPressed()
{
    int nSenderId = CGWnd::GetMessageSenderId();
    if ( !m_nRadioButtonNum )
        if ( !BSAssertDialog(85, s_szRadioButtonFile, "m_nRadioButtonNum <= 0 , But WHAT button is pressed?") )
            __debugbreak();

    int nPressed = 0;
    for ( ; nPressed < m_nRadioButtonNum; ++nPressed )
    {
        if ( (int)m_ppButtons[nPressed]->GetWindowId() == nSenderId )
            break;
    }
    if ( nPressed >= m_nRadioButtonNum )
        return;

    for ( int i = 0; i < m_nRadioButtonNum; ++i )
        m_ppButtons[i]->SetRadioSelected(i == nPressed);
    m_nSelected = nPressed;
    CGWnd::s_pMessageSender = NULL;
    BubbleMessage(GetControlId(), 0, NULL, NULL);
}

// 0x657BA0 (cdecl: this is the first stack argument)
void CIFRadioButton::SetButtonTexts(const wchar_t* pszFirst, ...)
{
    CheckUnitCount(m_nRadioButtonNum, 0);
    m_ppLabels[0]->SetText(pszFirst);
    va_list args;
    va_start(args, pszFirst);
    for ( int i = 1; i < m_nRadioButtonNum; ++i )
        m_ppLabels[i]->SetText(va_arg(args, const wchar_t*));
    va_end(args);
}

// 0x657C10
char CIFRadioButton::SetTitleText(const LWString& strTitle)
{
    return m_pTitle->SetText(strTitle.c_str());
}

// 0x657C40
void CIFRadioButton::CreateButtons(int nCount, char bHorizontal)
{
    CheckUnitCount(nCount, 0);
    if ( m_ppButtons )
    {
        for ( int i = 0; i < m_nRadioButtonNum; ++i )
        {
            CGWnd::ScheduleWindowDelete(m_ppButtons[i]);
            CGWnd::ScheduleWindowDelete(m_ppLabels[i]);
        }
        delete[] m_ppButtons;
        m_ppButtons = NULL;
        delete[] m_ppLabels;
        m_ppLabels = NULL;
    }

    m_nRadioButtonNum = nCount;
    m_ppButtons = new CIFButton*[m_nRadioButtonNum];
    m_ppLabels = new CIFStatic*[m_nRadioButtonNum];

    for ( int i = 0; i < m_nRadioButtonNum; ++i )
    {
        RECT rc;   // {x, y, cx, cy}
        if ( bHorizontal )
        {
            rc.left = m_nOriginX + i * m_nUnitSpacing;
            rc.top = m_nOriginY;
        }
        else
        {
            rc.left = m_nOriginX;
            rc.top = m_nOriginY + i * m_nUnitSpacing;
        }
        rc.right = UNIT_BUTTON_SIZE;
        rc.bottom = UNIT_BUTTON_SIZE;

        CIFButton* pButton = static_cast<CIFButton*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rc,
                                                                       CONTROL_FIRST_UNIT + i, 0));
        m_ppButtons[i] = pButton;
        pButton->SetPrimaryTextureName(LString(s_szUnitOffTexture), 0, 0);
        pButton->SetPressedTexture(LString(s_szUnitOnTexture));
        pButton->SetDisabledTexture(LString(s_szUnitOffTexture));
        pButton->AddButtonFlags(CIFButton::BUTTON_FLAG_ROUND);
        pButton->AddButtonFlags(CIFButton::BUTTON_FLAG_RADIO);
        m_ppButtons[i]->SetRadioSelected(i == 0);

        rc.left += m_nLabelOffsetX;
        rc.top += LABEL_TOP_OFFSET;
        rc.right = m_nLabelWidth;
        rc.bottom -= LABEL_HEIGHT_TRIM;
        m_ppLabels[i] = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc,
                                                                  CONTROL_FIRST_LABEL + i, 0));
        m_ppLabels[i]->SetLayoutValue1(m_nLabelLayout);
        RECT rcNoMargins = { 0, 0, 0, 0 };
        m_ppLabels[i]->SetClientMargins(&rcNoMargins);
    }
}
