#include "CIFGameGuide.h"
#include "CIFPML.h"
#include "CIFGGMenu.h"
#include "CIFVerticalScroll.h"
#include "CIFTextBox.h"
#include "CGInterface.h"                        // g_pCGInterface (ToggleGameGuideWnd)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBEA0 (registered at 0xD70C70): "CIFGameGuide", sizeof 0x7D0, base CIFMainFrame.
SGWndRuntimeClass g_CIFGameGuideRuntimeClass("CIFGameGuide",
                                             CIFGameGuide::CreateObject,
                                             CIFGameGuide::DestroyObject,
                                             &g_CIFMainFrameRuntimeClass,
                                             sizeof(CIFGameGuide), 0);

// 0xDB7A54: the CIFGameGuide message map (static data of the original).
BEGIN_MSGMAP(CIFGameGuide, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFGameGuide::ToggleSidePanel)   // 0x765C70
END_MSGMAP()

// --- unported callees ---

namespace
{
    // SetSidePanelState: the event category of the menu and the window's position.
    const int GUIDE_POSITION_EVENT_CATEGORY = 1;
    const int GUIDE_POSITION_X = 30;
    const int GUIDE_POSITION_Y = 80;
    const char* const s_szLayout          = "resinfo\\ifgameguide.txt";
    const char* const s_szScrollThumb     = "interface\\guide\\gd_scroll_button.ddj";
    const char* const s_szScrollDown      = "interface\\guide\\gd_scroll_down.ddj";
    const char* const s_szScrollUp        = "interface\\guide\\gd_scroll_up.ddj";
    const char* const s_szSideButtonOpen  = "interface\\ifcommon\\com_side_button.ddj";
    const char* const s_szSideButtonShut  = "interface\\ifcommon\\com_side02_button.ddj";
    const short CREATE_TRACK_LENGTH   = 270;   // the scroll bar's track (OnCreate)
    const short START_TRACK_LENGTH    = 254;   // ... and after ShowStartPage
    const int   START_TEXT_ROW_HEIGHT = 14;
    const DWORD START_TEXT1_COLOR     = 0xFF2C0F01;
    const DWORD START_TEXT2_COLOR     = 0xFFE24A00;
    const DWORD START_TEXT2_MASK      = 2;
    const int   CONTENT_WIDTH         = 290;   // SetQuestLayout: the content's size and place
    const int   CONTENT_HEIGHT_QUEST  = 273;
    const int   CONTENT_HEIGHT_OTHER  = 303;
    const int   CONTENT_X             = 53;
    const int   CONTENT_Y_QUEST       = 116;
    const int   CONTENT_Y_OTHER       = 96;
}

// 0x765520
CIFGameGuide::CIFGameGuide()   // : CIFMainFrame() (0x816F20)
{
    // The control pointers are set by OnCreate.
}

// 0x765550 (scalar deleting 0x765860)
CIFGameGuide::~CIFGameGuide()
{
    // ~CIFMainFrame (0x816F60) - implicit.
}

// 0x7657F0
CIFGameGuide* CIFGameGuide::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGameGuide));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGameGuide();
}

// 0x7654F0
void CIFGameGuide::DestroyObject(CIFGameGuide* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGameGuide();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x765540)
void* CIFGameGuide::GetClassMetadataAddress()
{
    return &g_CIFGameGuideRuntimeClass;
}

// slot 1 (0x7657E0): the dword at record+0x0C (0xEEBEAC).
INT_PTR CIFGameGuide::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGameGuideRuntimeClass.pParent;
}

// slot 3 (0x765510)
void* CIFGameGuide::GetSharedDispatchMetadata()
{
    return &g_CIFGameGuideMessageMap;
}

// slot 10 (0x765920)
char CIFGameGuide::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pMenu = static_cast<CIFGGMenu*>(m_resource.FindValueByKey(CONTROL_MENU, true));
    m_pSideButton = m_resource.FindValueByKey(CONTROL_SIDE_BUTTON, true);
    m_pContent = m_resource.FindValueByKey(CONTROL_CONTENT, true);
    static_cast<CIFPML*>(m_pContent)->SetQuotedMarkupUnescaping(1);
    m_pScroll = static_cast<CIFVerticalScroll*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScroll->SetPrimaryTextureName(LString(""), 0, 0);
    m_pScroll->Initialize(CREATE_TRACK_LENGTH, 0, 0, 0);
    m_pScroll->SetTrackImages(LString(s_szScrollUp), LString(s_szScrollDown), LString(s_szScrollThumb));

    CIFTextBox* pText1 = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_START_TEXT1, true));
    CIFTextBox* pText2 = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_START_TEXT2, true));
    pText1->SetRowHeight(START_TEXT_ROW_HEIGHT);
    pText2->SetRowHeight(START_TEXT_ROW_HEIGHT);
    pText1->SetTextColored(*g_TextStringManager.GetText(L"UIIT_STT_GAMEGUIDE_START_1"), 0, START_TEXT1_COLOR, 0);
    pText2->SetTextColored(*g_TextStringManager.GetText(L"UIIT_STT_GAMEGUIDE_START_2"), 0, START_TEXT2_COLOR,
                           START_TEXT2_MASK);
    ShowStartPage(1);
    return 1;
}

// slot 41 (0x765660)
void CIFGameGuide::RebuildGeometry()
{
    CIFTileWnd::RebuildGeometry();
    m_pMenu->RebuildGeometry();
}

// slot 43 (0x765680)
char CIFGameGuide::CloseWindow()
{
    g_pCGInterface->ToggleGameGuideWnd(0);
    return 0;
}

// 0x765C70
void CIFGameGuide::ToggleSidePanel()
{
    SetSidePanelVisible(!m_pMenu->IsVisible());
}

// 0x765B40
void CIFGameGuide::SetSidePanelVisible(BYTE bShow)
{
    RECT rc;
    GetRect(&rc);
    m_pMenu->SetVisible(bShow);
    m_resource.FindValueByKey(CONTROL_SIDE_PANEL, true)->MoveTo(bShow ? rc.left - 221 : rc.left - 19, rc.top + 45);
    m_resource.FindValueByKey(CONTROL_SIDE_BUTTON, true)->MoveTo(bShow ? rc.left - 217 : rc.left - 15, rc.top + 183);
    m_resource.FindValueByKey(CONTROL_SIDE_BUTTON, true)
        ->SetPrimaryTextureName(LString(bShow ? s_szSideButtonOpen : s_szSideButtonShut), 0, 0);
}

// 0x765C90
void CIFGameGuide::SetSidePanelState(DWORD dwEvent, BYTE bShow)
{
    if ( IsVisible() )
    {
        if ( m_pMenu->GetSelectedCategory() == GUIDE_POSITION_EVENT_CATEGORY )
        {
            if ( !bShow || !dwEvent )
            {
                m_pMenu->AddEventGuideSlot(dwEvent);
                MoveTo(GUIDE_POSITION_X, GUIDE_POSITION_Y);
                return;
            }
        }
        else if ( !dwEvent )
        {
            MoveTo(GUIDE_POSITION_X, GUIDE_POSITION_Y);
            return;
        }
        m_pMenu->SelectCategory(GUIDE_POSITION_EVENT_CATEGORY);
        m_pMenu->SelectEventGuide(dwEvent);
    }
    else if ( dwEvent )
    {
        m_pMenu->SelectCategory(GUIDE_POSITION_EVENT_CATEGORY);
        m_pMenu->SelectEventGuide(dwEvent);
        SetSidePanelVisible(0);
    }
    MoveTo(GUIDE_POSITION_X, GUIDE_POSITION_Y);   // slot 38
}

// 0x765570
void CIFGameGuide::ShowStartPage(BYTE bShow)
{
    m_pContent->SetText(NULL);
    m_pScroll->Initialize(START_TRACK_LENGTH, 0, 0, 0);
    if ( bShow && m_pMenu->GetSelectedCategory() == CIFGGMenu::CATEGORY_EVENT )
    {
        m_resource.FindValueByKey(CONTROL_START_ICON, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_START_TEXT2, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_START_TEXT1, true)->SetVisible(0);
        m_pMenu->SelectEventGuide(1);
        return;
    }
    m_resource.FindValueByKey(CONTROL_START_ICON, true)->SetVisible(bShow);
    m_resource.FindValueByKey(CONTROL_START_TEXT2, true)->SetVisible(bShow);
    m_resource.FindValueByKey(CONTROL_START_TEXT1, true)->SetVisible(bShow);
}

// 0x765690
void CIFGameGuide::SetGuideContent(const wchar_t* pszText)
{
    m_pContent->SetText(pszText);
    m_pScroll->SetPos(0);
    static_cast<CIFPML*>(m_pContent)->SetScrollBar(m_pScroll);     // CLinkedScroll slot 0
}

// 0x7656E0
void CIFGameGuide::ShowEventGuide(DWORD nEventId)
{
    SetVisible(1);
    if ( nEventId )
        m_pMenu->SelectEventGuide(nEventId);
}

// 0x765710
void CIFGameGuide::SetQuestLayout(BYTE bQuest)
{
    POINT pt;
    GetPosition(&pt);
    CIFWnd* pDescription = m_resource.FindValueByKey(CONTROL_DESCRIPTION, true);
    pDescription->SetVisible(bQuest ? 1 : 0);
    m_pContent->SetExtentAlias(CONTENT_WIDTH, bQuest ? CONTENT_HEIGHT_QUEST : CONTENT_HEIGHT_OTHER);
    m_pContent->MoveTo(pt.x + CONTENT_X, pt.y + (bQuest ? CONTENT_Y_QUEST : CONTENT_Y_OTHER));
    m_resource.FindValueByKey(CONTROL_DESCRIPTION, true)->SetText(L"");
}

// 0x765880
void CIFGameGuide::SetGuideDescription(LWString strDescription)
{
    m_resource.FindValueByKey(CONTROL_DESCRIPTION, true)->SetText(strDescription.c_str());
    m_resource.FindValueByKey(CONTROL_DESCRIPTION, true)->FontTexture().AddMaskSlot(CGFontTexture::SLOT_ALL,
                                                                                    CGFontTexture::STYLE_BOLD);
}
