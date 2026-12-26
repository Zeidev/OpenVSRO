#include "CIFSetPartyMode.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFStatic.h"
#include "CIFRadioButton.h"
#include "CIFParty.h"
#include "CIFMainPopup.h"                       // GetPartyWnd
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAE50 (registered at 0xD6D400): "CIFSetPartyMode", sizeof 0x7C8, base CIFFrame.
SGWndRuntimeClass g_CIFSetPartyModeRuntimeClass("CIFSetPartyMode", CIFSetPartyMode::CreateObject,
                                                CIFSetPartyMode::DestroyObject, &g_CIFFrameRuntimeClass,
                                                sizeof(CIFSetPartyMode), 0);

// 0xDA9964: the CIFSetPartyMode message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSetPartyMode, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFSetPartyMode::OnExpModeClicked)    // 0x6DB820
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFSetPartyMode::OnItemModeClicked)   // 0x6DB830
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CIFSetPartyMode::OnAutoJoinClicked)   // 0x6DB840
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFSetPartyMode::OnOkButton)          // 0x6DB850
    MSGMAP_ENTRY(0x1, 0x0, 21, 21, MSGSIG_V, CIFSetPartyMode::OnCancelButton)      // 0x6DB880
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout     = "resinfo\\ifsetpartymode.txt";
    const char* const s_szFrameTiles = "interface\\messagebox\\msgbox2_window_";
    const int   HEADER_LEFT         = 10;
    const int   HEADER_RIGHT_MARGIN = 21;
    const int   TITLE_TOP           = 11;
    const int   TITLE_HEIGHT        = 12;
    const int   DRAG_AREA_HEIGHT    = 34;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // A vertical shared / own pair under the title strTitle.
    void CreateModePair(CIFRadioButton* pRadio, const wchar_t* pszTitle, const wchar_t* pszShared,
                        const wchar_t* pszOwn)
    {
        pRadio->ShowTitle(0);
        pRadio->SetOrigin(3, 4);
        pRadio->SetUnitSpacing(20);
        pRadio->SetLabelOffset(20);
        pRadio->SetLabelLayout(1);
        pRadio->SetLabelWidth(100);
        pRadio->CreateButtons(2, 0);
        pRadio->SetTitleText(*g_TextStringManager.GetText(pszTitle));
        pRadio->SetButtonTexts(Text(pszShared), Text(pszOwn));
    }
}

// 0x6DB6A0
CIFSetPartyMode::CIFSetPartyMode()   // : CIFFrame() (0x8151E0)
{
    // The control pointers are set by OnCreate.
}

// 0x6DB6D0 (scalar deleting 0x6DB940): ~CIFFrame (0x815210).
CIFSetPartyMode::~CIFSetPartyMode()
{
}

// 0x6DB8D0
CIFSetPartyMode* CIFSetPartyMode::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSetPartyMode));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSetPartyMode();
}

// 0x6DB670
void CIFSetPartyMode::DestroyObject(CIFSetPartyMode* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSetPartyMode();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6DB6C0)
void* CIFSetPartyMode::GetClassMetadataAddress()
{
    return &g_CIFSetPartyModeRuntimeClass;
}

// slot 1 (0x6DB8C0): the dword at record+0x0C (0xEEAE5C).
INT_PTR CIFSetPartyMode::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSetPartyModeRuntimeClass.pParent;
}

// slot 3 (0x6DB690)
void* CIFSetPartyMode::GetSharedDispatchMetadata()
{
    return &g_CIFSetPartyModeMessageMap;
}

// slot 10 (0x6DB980)
char CIFSetPartyMode::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetPrimaryTextureName(LString(s_szFrameTiles), 0, 0);   // the message-box frame tiles

    const RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int aHitAdjust[4] = { -32, -85, 32, 85 };
    SetHitAdjust(aHitAdjust);

    // The title line and the drag area over the frame's head (x, y, cx, cy).
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    m_pTitle->SetClientMargins(&rcNoMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pTitle->SetText(Text(L"UIIT_STT_CONFIRM_BOX"));

    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);

    m_pExpMode  = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_EXP_MODE, true));
    m_pItemMode = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_ITEM_MODE, true));
    m_pAutoJoin = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_AUTO_JOIN, true));
    CreateModePair(m_pExpMode, L"UIIT_STT_PARTY_EXP_METHOD", L"UIIT_STT_PARTY_EXP_SHARE", L"UIIT_STT_PARTY_EXP_SELF");
    CreateModePair(m_pItemMode, L"UIIT_STT_PARTY_ITEM_METHOD", L"UIIT_STT_PARTY_ITEM_SHARE",
                   L"UIIT_STT_PARTY_ITEM_SELF");
    m_pAutoJoin->SetChecked(1);
    return 1;
}

// slot 21 (0x6DB960)
int CIFSetPartyMode::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    return LayoutHeader();
}

// 0x6DB6F0
int CIFSetPartyMode::LayoutHeader()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int cxHeader = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(cxHeader, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    return m_pDragArea->SetExtentAlias(cxHeader, DRAG_AREA_HEIGHT);
}

// 0x6DB850 (control 20)
void CIFSetPartyMode::OnOkButton()
{
    g_pCGInterface->GetMainPopup()->GetPartyWnd()->SendCommandMessage(CMD_CLOSED, 0, 1);
}

// 0x6DB880 (control 21)
void CIFSetPartyMode::OnCancelButton()
{
    g_pCGInterface->GetMainPopup()->GetPartyWnd()->SendCommandMessage(CMD_CLOSED, 0, 0);
}

// 0x6DB770
void CIFSetPartyMode::SetPartyDistributionModes(int nExpMode, int nItemMode)
{
    m_pExpMode->SelectButton(nExpMode);
    m_pItemMode->SelectButton(nItemMode);
}

// 0x6DB7C0
int CIFSetPartyMode::GetExperienceMode()
{
    return m_pExpMode ? m_pExpMode->GetSelectedIndex() : -1;
}

// 0x6DB7E0
int CIFSetPartyMode::GetItemMode()
{
    return m_pItemMode ? m_pItemMode->GetSelectedIndex() : -1;
}

// 0x6DB800
BYTE CIFSetPartyMode::IsAutoJoinEnabled()
{
    return m_pAutoJoin ? m_pAutoJoin->IsChecked() : 0;
}

// 0x6DB820
void CIFSetPartyMode::OnExpModeClicked()
{
}

// 0x6DB830
void CIFSetPartyMode::OnItemModeClicked()
{
}

// 0x6DB840
void CIFSetPartyMode::OnAutoJoinClicked()
{
}
