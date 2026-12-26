#include "CIFAlchemyBox.h"
#include "CIFSelectableArea.h"
#include "CIFAlchemyProcess.h"
#include "CIFAlchemyReinforce.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class records ---
// 0x00EEB5F0 (registration call 0xD6F680): "CIFAlchemyBox", sizeof 0x390, base CIFWnd.
SGWndRuntimeClass g_CIFAlchemyBoxRuntimeClass("CIFAlchemyBox", CIFAlchemyBox::CreateObject,
                                              CIFAlchemyBox::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFAlchemyBox), 0);

// 0xDB243C: the CIFAlchemyBox message map {base map: CIFWnd's, entries 0xEBC110}: OnCloseClicked
// 0x722410; OnTabClicked 0x7226F0 for both tabs and both lamps (stored by the dynamic initializer
// 0xD6F690); the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFAlchemyBox, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFAlchemyBox::OnCloseClicked)     // 0x722410
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFAlchemyBox::OnTabClicked)   // 0x7226F0
    MSGMAP_ENTRY(0x1, 0x0, 101, 101, MSGSIG_V, CIFAlchemyBox::OnTabClicked)   // 0x7226F0
    MSGMAP_ENTRY(0x1, 0x0, 200, 200, MSGSIG_V, CIFAlchemyBox::OnTabClicked)   // 0x7226F0
    MSGMAP_ENTRY(0x1, 0x0, 201, 201, MSGSIG_V, CIFAlchemyBox::OnTabClicked)   // 0x7226F0
END_MSGMAP()

namespace
{
    const char* const s_szAlchemyBoxLayout = "resinfo\\ifnewalchemybox.txt";
    const char* const s_szWindowPicture    = "interface\\alchemy\\alcm_window_2.ddj";
    const char* const s_szTabOff           = "interface\\alchemy\\alcm_tab_off.ddj";
    const char* const s_szTabOn            = "interface\\alchemy\\alcm_tab_on.ddj";
    const char* const s_szEnchantLampOff   = "interface\\alchemy\\alcm_lamp_enchant_off.ddj";
    const char* const s_szEnchantLampOn    = "interface\\alchemy\\alcm_lamp_enchant_on.ddj";
    const char* const s_szReinforceLampOff = "interface\\alchemy\\alcm_lamp_reinforcement_off.ddj";
    const char* const s_szReinforceLampOn  = "interface\\alchemy\\alcm_lamp_reinforcement_on.ddj";

    const wchar_t* const s_apszTabText[CIFAlchemyBox::TAB_COUNT] =
    {
        L"UIIT_STT_ALCHEMYBOX_MATERIAL_PROCESSING",
        L"UIIT_STT_ALCHEMYBOX_REINFORCE_ATTR",
    };
    const wchar_t* const s_szProcessingCaption      = L"UIIT_STT_ALCHEMYBOX_MATERIAL_PROCESSING_TEXT";
    const wchar_t* const s_szReinforceCaption       = L"UIIT_STT_ALCHEMYBOX_REINFORCE_TEXT";
    const wchar_t* const s_szReinforceAttrCaption   = L"UIIT_STT_ALCHEMYBOX_REINFORCE_ATTR_TEXT";
}

// 0x722320
CIFAlchemyBox::CIFAlchemyBox()   // : CIFWnd() (0x654520)
{
    m_ppTabs     = NULL;
    m_ppTabLamps = NULL;
}

// 0x722360 (scalar deleting 0x7224B0, CTextBoard thunk 0x722420)
CIFAlchemyBox::~CIFAlchemyBox()
{
    // The tables come from operator new, which maps to malloc in this CRT.
    if ( m_ppTabs )
    {
        free(m_ppTabs);
        m_ppTabs = NULL;
    }
    if ( m_ppTabLamps )
    {
        free(m_ppTabLamps);
        m_ppTabLamps = NULL;
    }
    // ~CIFWnd (0x653720) - implicit.
}

// 0x722440
CIFAlchemyBox* CIFAlchemyBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFAlchemyBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFAlchemyBox();
}

// 0x7222E0
void CIFAlchemyBox::DestroyObject(CIFAlchemyBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFAlchemyBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x722350)
void* CIFAlchemyBox::GetClassMetadataAddress()
{
    return &g_CIFAlchemyBoxRuntimeClass;
}

// slot 1 (0x722430): the dword at record+0x0C (0xEEB5FC).
INT_PTR CIFAlchemyBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFAlchemyBoxRuntimeClass.pParent;
}

// slot 3 (0x722310)
void* CIFAlchemyBox::GetSharedDispatchMetadata()
{
    return &g_CIFAlchemyBoxMessageMap;
}

// slot 45 (0x722400)
char CIFAlchemyBox::SetText(const wchar_t* pszText)
{
    return m_pTitle->SetText(pszText);
}

// slot 10 (0x722770)
char CIFAlchemyBox::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szAlchemyBoxLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pReinforce = static_cast<CIFAlchemyReinforce*>(m_resource.FindValueByKey(CONTROL_REINFORCE, true));
    m_pProcess   = static_cast<CIFAlchemyProcess*>(m_resource.FindValueByKey(CONTROL_PROCESS, true));

    m_ppTabs     = static_cast<CIFSelectableArea**>(::operator new(TAB_COUNT * sizeof(CIFSelectableArea*)));
    m_ppTabLamps = static_cast<CIFSelectableArea**>(::operator new(TAB_COUNT * sizeof(CIFSelectableArea*)));

    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        RECT rcMargins = { 26, 8, 0, 0 };
        RECT rcTab = { 86 * i + 18, 49, 80, 24 };   // {x, y, cx, cy}
        m_ppTabs[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB + i, 0));
        RECT rcLamp = { 0, 0, 20, 24 };
        m_ppTabLamps[i] = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(m_ppTabs[i], &g_CIFSelectableAreaRuntimeClass, &rcLamp, CONTROL_TAB_LAMP + i, 0));

        m_ppTabs[i]->SetClientMargins(&rcMargins);
        m_ppTabs[i]->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        m_ppTabs[i]->SetFontOption(0);
        m_ppTabs[i]->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString(""));
        m_ppTabs[i]->SetLayoutValue1(0);
        m_ppTabs[i]->SetLayoutValue2(0);
        m_ppTabs[i]->SetText(g_TextStringManager.GetText(LWString(s_apszTabText[i]))->c_str());
        m_ppTabs[i]->SetSelected(0);
    }

    m_ppTabLamps[TAB_MATERIAL_PROCESSING]->SetStateTextures(LString(s_szEnchantLampOn), LString(s_szEnchantLampOff),
                                                            LString(""));
    m_ppTabLamps[TAB_REINFORCE]->SetStateTextures(LString(s_szReinforceLampOn), LString(s_szReinforceLampOff),
                                                  LString(""));
    m_ppTabLamps[TAB_MATERIAL_PROCESSING]->SetSelected(0);
    m_ppTabLamps[TAB_REINFORCE]->SetSelected(0);

    m_pTitle    = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pControl1 = m_resource.FindValueByKey(CONTROL_1, true);
    m_pControl2 = m_resource.FindValueByKey(CONTROL_2, true);
    SelectTab(TAB_MATERIAL_PROCESSING);
    g_pCGInterface->ShowInventoryPanel();
    return 1;
}

// slot 23 (0x7226C0)
int CIFAlchemyBox::SetVisible(unsigned char bVisible)
{
    int nResult = CIFWnd::SetVisible(bVisible);
    if ( bVisible )
        SelectTab(m_byTab);
    return nResult;
}

// 0x7224D0
void CIFAlchemyBox::SelectTab(BYTE byTab)
{
    SetPrimaryTextureName(LString(s_szWindowPicture), 0, 0);
    bool bSameTab = (m_byTab == byTab);
    if ( !bSameTab )
        m_byTab = byTab;

    CIFWnd* pCaption = m_resource.FindValueByKey(CONTROL_CAPTION, true);
    switch ( byTab )
    {
    case TAB_MATERIAL_PROCESSING:
        pCaption->SetText(g_TextStringManager.GetText(s_szProcessingCaption)->c_str());
        pCaption->SetLayoutValue2(1);
        m_pReinforce->SetVisible(0);
        m_pReinforce->CancelReinforcement(true);
        m_pProcess->SetVisible(1);
        m_ppTabs[TAB_MATERIAL_PROCESSING]->SetSelected(1);
        m_ppTabLamps[TAB_MATERIAL_PROCESSING]->SetSelected(1);
        break;

    case TAB_REINFORCE:
        // The first caption is replaced at once by the second.
        pCaption->SetText(g_TextStringManager.GetText(s_szReinforceCaption)->c_str());
        m_pReinforce->SetVisible(1);
        pCaption->SetText(g_TextStringManager.GetText(s_szReinforceAttrCaption)->c_str());
        pCaption->SetLayoutValue2(1);
        m_ppTabs[TAB_REINFORCE]->SetSelected(1);
        m_ppTabLamps[TAB_REINFORCE]->SetSelected(1);
        if ( !bSameTab )
        {
            if ( m_pProcess->m_bProcessing )
                m_pProcess->ResetProcess();
            m_pProcess->SetVisible(0);
        }
        break;
    }
}

// 0x722410
void CIFAlchemyBox::OnCloseClicked()
{
    CloseWindow();
}

// 0x7226F0
void CIFAlchemyBox::OnTabClicked()
{
    DWORD dwSenderId = GetMessageSenderId();
    int nTab = 0;
    for ( ; nTab < TAB_COUNT; ++nTab )
    {
        if ( dwSenderId == m_ppTabs[nTab]->GetWindowId() || dwSenderId == m_ppTabLamps[nTab]->GetWindowId() )
            break;
    }
    if ( nTab >= TAB_COUNT )
        return;

    for ( int i = 0; i < TAB_COUNT; ++i )
    {
        m_ppTabs[i]->SetSelected(0);
        m_ppTabLamps[i]->SetSelected(0);
    }
    SelectTab((BYTE)nTab);
}
