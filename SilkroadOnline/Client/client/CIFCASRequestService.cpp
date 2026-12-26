#include "CIFCASRequestService.h"
#include "CIFCASRequestHelp.h"
#include "CIFCASRequestResult.h"
#include "CIFSelectableArea.h"                  // g_CIFSelectableAreaRuntimeClass
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC828 (registered at 0xD73980): "CIFCASRequestService", sizeof 0x7D0, base CIFMainFrame.
SGWndRuntimeClass g_CIFCASRequestServiceRuntimeClass("CIFCASRequestService", CIFCASRequestService::CreateObject,
                                                     CIFCASRequestService::DestroyObject,
                                                     &g_CIFMainFrameRuntimeClass, sizeof(CIFCASRequestService), 0);

// 0xDCE7B0: the CIFCASRequestService message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFCASRequestService, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFCASRequestService::OnTabClicked)   // 0x7F5F10
    MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFCASRequestService::OnTabClicked)   // 0x7F5F10
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifcasrequestservice.txt";
    const char* const s_szTabOn       = "interface\\ifcommon\\com_long_tab_on.ddj";
    const char* const s_szTabOff      = "interface\\ifcommon\\com_long_tab_off.ddj";
    const char* const s_szNoPicture   = "";

    // The tab captions, TAB_* order.
    const wchar_t* const s_aszTabKeys[] =
    {
        L"UIIT_STT_CAS_CUSTOMER_CENTER",
        L"UIIT_STT_CAS_CUSTOMER_CENTER_CONDUCT",
    };

    // The tabs: 72x24 from (21, 38), 75 pixels apart.
    const int TAB_LEFT    = 21;
    const int TAB_TOP     = 38;
    const int TAB_WIDTH   = 72;
    const int TAB_HEIGHT  = 24;
    const int TAB_SPACING = 75;
}

// 0x7F5DD0
CIFCASRequestService::CIFCASRequestService()   // : CIFMainFrame() (0x816F20)
    : m_bySelectedTab(TAB_RESULT)
    , m_pHelpPage(NULL)
{
}

// 0x7F5E10 (scalar deleting 0x7F6010): ~CIFMainFrame (0x816F60).
CIFCASRequestService::~CIFCASRequestService()
{
}

// 0x7F5FA0
CIFCASRequestService* CIFCASRequestService::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCASRequestService));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCASRequestService();
}

// 0x7F5DA0
void CIFCASRequestService::DestroyObject(CIFCASRequestService* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCASRequestService();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7F5E00)
void* CIFCASRequestService::GetClassMetadataAddress()
{
    return &g_CIFCASRequestServiceRuntimeClass;
}

// slot 1 (0x7F5F90): the dword at record+0x0C (0xEEC834).
INT_PTR CIFCASRequestService::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCASRequestServiceRuntimeClass.pParent;
}

// slot 3 (0x7F5DC0)
void* CIFCASRequestService::GetSharedDispatchMetadata()
{
    return &g_CIFCASRequestServiceMessageMap;
}

// slot 10 (0x7F6030)
char CIFCASRequestService::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetText(g_TextStringManager.GetText(L"UIIT_STT_CAS_CUSTOMER_CENTER")->c_str());
    m_pHelpPage = static_cast<CIFCASRequestHelp*>(m_resource.FindValueByKey(CONTROL_HELP_PAGE, true));
    m_pResultPage = static_cast<CIFCASRequestResult*>(m_resource.FindValueByKey(CONTROL_RESULT_PAGE, true));
    m_pHelpPage->SetVisible(0);

    LWString strCaptionKey;
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        m_apTabs[i] = NULL;
        const RECT rcNoMargins = { 0, 0, 0, 0 };
        RECT rc = { TAB_LEFT + i * TAB_SPACING, TAB_TOP, TAB_WIDTH, TAB_HEIGHT };   // {x, y, cx, cy}
        m_apTabs[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rc, CONTROL_FIRST_TAB + i, 0));
        CIFSelectableArea* pTab = m_apTabs[i];
        pTab->SetClientMargins(&rcNoMargins);
        pTab->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pTab->SetFontOption(0);
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(s_szNoPicture));
        pTab->SetLayoutValue1(1);
        pTab->SetLayoutValue2(1);
        strCaptionKey = s_aszTabKeys[i];
        pTab->SetText(g_TextStringManager.GetText(strCaptionKey)->c_str());
        pTab->SetSelected(0);
    }
    SelectTab(TAB_HELP);
    return 1;
}

// slot 43 (0x7F5F70)
char CIFCASRequestService::CloseWindow()
{
    // The original calls the empty stub 0x799010 (nullsub) with 0 here.
    return 1;
}

// 0x7F5E30
void CIFCASRequestService::SelectTab(BYTE byTab)
{
    if ( !m_apTabs[byTab] )
        return;
    // The old page and tab.
    if ( m_bySelectedTab == TAB_HELP )
    {
        m_pHelpPage->SetVisible(0);
        m_apTabs[TAB_HELP]->SetSelected(0);
    }
    else if ( m_bySelectedTab == TAB_RESULT )
    {
        m_pResultPage->SetVisible(0);
        m_apTabs[TAB_RESULT]->SetSelected(0);
    }
    // The new one.
    if ( byTab == TAB_HELP )
    {
        m_pHelpPage->SetVisible(1);
        m_apTabs[TAB_HELP]->SetSelected(1);
    }
    else if ( byTab == TAB_RESULT )
    {
        m_pResultPage->SetVisible(1);
        m_apTabs[TAB_RESULT]->SetSelected(1);
    }
    m_bySelectedTab = byTab;
}

// 0x7F5F10
void CIFCASRequestService::OnTabClicked()
{
    const int nSender = CGWnd::GetMessageSenderId();
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( m_apTabs[i] && nSender == (int)m_apTabs[i]->GetWindowId() )
        {
            SelectTab((BYTE)i);
            return;
        }
    }
}
