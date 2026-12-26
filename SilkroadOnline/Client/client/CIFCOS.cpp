#include "CIFCOS.h"
#include "CIFCOSSetup.h"
#include "CIFSelectableArea.h"
#include "CIFCOSInfo.h"
#include "CIFCOSInventory.h"
#include "CGInterface.h"                        // g_pCGInterface->ToggleCOSWnd
#include "CICPlayer.h"                          // g_pLocalPlayer->GetCosDataMgr
#include "CCOSDataMgr.h"                        // SCOSInfo
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC048 (registered at 0xD711D0): "CIFCOS", sizeof 0x7DC, base CIFMainFrame.
SGWndRuntimeClass g_CIFCOSRuntimeClass("CIFCOS", CIFCOS::CreateObject, CIFCOS::DestroyObject,
                                       &g_CIFMainFrameRuntimeClass, sizeof(CIFCOS), 0);

// 0xDBA074: the CIFCOS message map (entries 0xEBE390: tabs 100..102 OnTabClicked), walked by the
// unported dispatcher.
BEGIN_MSGMAP(CIFCOS, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFCOS::OnTabClicked)   // 0x79FF10
    MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFCOS::OnTabClicked)   // 0x79FF10
    MSGMAP_ENTRY(0x1, 0x0, 102, 102, MSGSIG_V, CIFCOS::OnTabClicked)   // 0x79FF10
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout = "resinfo\\ifcos.txt";
    const char* const s_szTabOff = "interface\\ifcommon\\com_long_tab_off.ddj";
    const char* const s_szTabOn  = "interface\\ifcommon\\com_long_tab_on.ddj";

    // The tab captions, by tab.
    const wchar_t* const s_apszTabText[CIFCOS::TAB_COUNT] =
    {
        L"UIIT_STT_COSNEWUI_TABMENU_BASICINFO",
        L"UIIT_STT_COS_INVENTORY",
        L"UIIT_STT_COSNEWUI_TABMENU_TECHNOLOGY"
    };

    // SCOSInfo::byType values that have the inventory / setup pages.
    const BYTE COS_TYPE_TRADE  = 1;
    const BYTE COS_TYPE_PICKUP = 2;
}

// 0x79F7C0: no COS, no page, no tab selected.
CIFCOS::CIFCOS()   // : CIFMainFrame() (0x816F20)
    : m_dwCosId(0),
      m_byCurrentTab(TAB_NONE),
      m_pInfoWnd(NULL),
      m_pInventoryWnd(NULL),
      m_pSetupWnd(NULL)
{
    // m_apTabs is set by OnCreate.
}

// 0x79F810 (scalar deleting 0x79F980, CTextBoard thunk 0x79F8F0): ~CIFMainFrame (0x816F60).
CIFCOS::~CIFCOS()
{
}

// 0x79F910
CIFCOS* CIFCOS::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCOS));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCOS();
}

// 0x79F780
void CIFCOS::DestroyObject(CIFCOS* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCOS();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x79F800)
void* CIFCOS::GetClassMetadataAddress()
{
    return &g_CIFCOSRuntimeClass;
}

// slot 1 (0x79F900): the dword at record+0x0C (0xEEC054).
INT_PTR CIFCOS::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCOSRuntimeClass.pParent;
}

// slot 3 (0x79F7B0)
void* CIFCOS::GetSharedDispatchMetadata()
{
    return &g_CIFCOSMessageMap;
}

// slot 10 (0x79F9A0)
char CIFCOS::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        RECT rcMargins = { 3, 6, 6, 0 };
        RECT rcTab = { 78 * i + 18, 44, 72, 24 };
        m_apTabs[i] = NULL;
        m_apTabs[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB + i, 0));
        m_apTabs[i]->SetClientMargins(&rcMargins);
        m_apTabs[i]->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString());
        m_apTabs[i]->SetLayoutValue1(1);
        m_apTabs[i]->SetLayoutValue2(0);
        m_apTabs[i]->SetText(g_TextStringManager.GetText(LWString(s_apszTabText[i]))->c_str());
        m_apTabs[i]->SetSelected(0);
    }
    m_pInfoWnd = NULL;
    m_pInventoryWnd = NULL;
    m_pSetupWnd = NULL;
    return 1;
}

// slot 43 (0x79F830)
char CIFCOS::CloseWindow()
{
    g_pCGInterface->ToggleCOSWnd(0, 0, 0);
    return 0;
}

// 0x79F870
BYTE CIFCOS::IsInventoryWindowVisible() const
{
    if ( m_pInventoryWnd )
        return m_pInventoryWnd->IsVisible();
    return 0;
}

// 0x79F890
BYTE CIFCOS::IsSetupWindowVisible() const
{
    if ( m_pSetupWnd )
        return m_pSetupWnd->IsVisible();
    return 0;
}

// 0x79FC20
void CIFCOS::ShowInfoWindow(BYTE bShow)
{
    if ( !bShow )
    {
        m_pInfoWnd->SetVisible(0);
        return;
    }
    if ( m_pInfoWnd )
    {
        m_pInfoWnd->SetVisible(1);
        if ( m_pInfoWnd->GetCosId() == m_dwCosId )
            return;
    }
    else
    {
        m_resource.CreateControlsFromLayout(LString("COSInfoWnd"), this);
        m_pInfoWnd = static_cast<CIFCOSInfo*>(m_resource.FindValueByKey(CONTROL_INFO, true));
    }
    m_pInfoWnd->SetPet(m_dwCosId);
}

// 0x79FCD0
void CIFCOS::ShowInventoryWindow(BYTE bShow)
{
    if ( bShow )
    {
        m_resource.CreateControlsFromLayout(LString("COSInventoryWnd"), this);
        m_pInventoryWnd = static_cast<CIFCOSInventory*>(m_resource.FindValueByKey(CONTROL_INVENTORY, true));
        m_pInventoryWnd->SetPet(m_dwCosId);
    }
    else
    {
        if ( m_pInventoryWnd )
            m_resource.DestroyControlsFromLayout(LString("COSInventoryWnd"));
        m_pInventoryWnd = NULL;
    }
}

// 0x79FD80
void CIFCOS::ShowSetupWindow(BYTE bShow)
{
    if ( !bShow )
    {
        m_pSetupWnd->SetVisible(0);
        return;
    }
    if ( m_pSetupWnd )
    {
        m_pSetupWnd->SetVisible(1);
    }
    else
    {
        m_resource.CreateControlsFromLayout(LString("COSSetupWnd"), this);
        m_pSetupWnd = m_resource.FindValueByKey(CONTROL_SETUP, true);
    }
    static_cast<CIFCOSSetup*>(m_pSetupWnd)->SetPet(m_dwCosId);
}

// 0x79FE10
void CIFCOS::SelectTab(BYTE nTab)
{
    // Leave the current tab (none at first).
    switch ( m_byCurrentTab )
    {
    case TAB_INFO:
        ShowInfoWindow(0);
        m_apTabs[m_byCurrentTab]->SetSelected(0);
        break;
    case TAB_INVENTORY:
        ShowInventoryWindow(0);
        m_apTabs[m_byCurrentTab]->SetSelected(0);
        break;
    case TAB_SETUP:
        ShowSetupWindow(0);
        m_apTabs[m_byCurrentTab]->SetSelected(0);
        break;
    }

    // The "disabled" byte is read only for a tab in the array (the original reads it for TAB_NONE too,
    // the info page pointer stored after the array).
    if ( nTab < TAB_COUNT && m_apTabs[nTab]->IsDisabled() )
        nTab = TAB_INFO;
    switch ( nTab )
    {
    case TAB_INFO:
        ShowInfoWindow(1);
        m_apTabs[TAB_INFO]->SetSelected(1);
        m_byCurrentTab = TAB_INFO;
        break;
    case TAB_INVENTORY:
        ShowInventoryWindow(1);
        m_apTabs[TAB_INVENTORY]->SetSelected(1);
        m_byCurrentTab = nTab;
        break;
    case TAB_SETUP:
        ShowSetupWindow(1);
        m_apTabs[TAB_SETUP]->SetSelected(1);
        m_byCurrentTab = nTab;
        break;
    }
}

// 0x79FF50
void CIFCOS::SetCosId(DWORD dwCosId, BYTE nTab)
{
    m_dwCosId = dwCosId;
    LWString strName;
    BYTE bHasInventory = 0;
    BYTE bHasSetup = 0;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    if ( pCos )
    {
        strName.assign(pCos->strName, 0, LWString::npos);
        if ( pCos->byType == COS_TYPE_TRADE )
        {
            bHasInventory = 1;
        }
        else if ( pCos->byType == COS_TYPE_PICKUP )
        {
            bHasInventory = 1;
            bHasSetup = 1;
        }
    }
    // An unnamed COS shows the generic title.
    if ( strName.empty() )
        SetText(g_TextStringManager.GetText(L"UIIT_STT_COSNEWUI_TITLE")->c_str());
    else
        SetText(strName.c_str());

    m_apTabs[TAB_INFO]->SetSelected(0);
    m_apTabs[TAB_INVENTORY]->SetSelected(0);
    m_apTabs[TAB_SETUP]->SetSelected(0);
    m_apTabs[TAB_INVENTORY]->SetDisabled(bHasInventory ? 0 : 1);
    m_apTabs[TAB_SETUP]->SetDisabled(bHasSetup ? 0 : 1);
    if ( nTab == TAB_NONE )
        nTab = m_byCurrentTab;
    SelectTab(nTab);
}

// 0x79FF10
void CIFCOS::OnTabClicked()
{
    const int nSender = GetMessageSenderId();
    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        if ( nSender == (int)m_apTabs[i]->GetWindowId() )
        {
            SelectTab((BYTE)i);
            return;
        }
    }
}
