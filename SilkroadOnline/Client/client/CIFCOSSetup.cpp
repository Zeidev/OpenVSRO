#include "CIFCOSSetup.h"
#include "CIFRadioButton.h"
#include "CIFCheckBox.h"
#include "CIFButton.h"
#include "CICPlayer.h"                          // g_pLocalPlayer, GetCosDataMgr
#include "CCOSDataMgr.h"                        // FindCos, SCOSInfo
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "CTextStringManager.h"                 // g_TextStringManager
#include "BSLib/BSDebug.h"                      // BS_ASSERT_DIALOG
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEC0E8 (registered at 0xD71550): "CIFCOSSetup", sizeof 0x374, base CIFWnd.
SGWndRuntimeClass g_CIFCOSSetupRuntimeClass("CIFCOSSetup", CIFCOSSetup::CreateObject, CIFCOSSetup::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFCOSSetup), 0);

// 0xDBB0E4: the CIFCOSSetup message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFCOSSetup, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFCOSSetup::OnPickupOptionChanged)   // 0x7A83E0
    MSGMAP_ENTRY(0x1, 0x0, 22, 22, MSGSIG_V, CIFCOSSetup::OnPickupOptionChanged)   // 0x7A83E0
    MSGMAP_ENTRY(0x1, 0x0, 25, 25, MSGSIG_V, CIFCOSSetup::OnItemFilterChanged)     // 0x7A84C0
    MSGMAP_ENTRY(0x1, 0x0, 26, 26, MSGSIG_V, CIFCOSSetup::OnItemFilterChanged)     // 0x7A84C0
    MSGMAP_ENTRY(0x1, 0x0, 27, 27, MSGSIG_V, CIFCOSSetup::OnItemFilterChanged)     // 0x7A84C0
    MSGMAP_ENTRY(0x1, 0x0, 40, 40, MSGSIG_V, CIFCOSSetup::ApplySettings)           // 0x7A85C0
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CIFCOSSetup::ResetSettings)           // 0x7A8600
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifcossetup.txt";

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // The layout of one two-button radio group (CreateButtons, horizontal).
    void SetupRadio(CIFRadioButton* pRadio, int nUnitSpacing, int nLabelWidth)
    {
        pRadio->ShowTitle(0);
        pRadio->SetOrigin(0, 0);
        pRadio->SetUnitSpacing(nUnitSpacing);
        pRadio->SetLabelOffset(20);
        pRadio->SetLabelLayout(0);
        pRadio->SetLabelWidth(nLabelWidth);
        pRadio->CreateButtons(2, 1);
    }

    CIFCheckBox* CheckBox(CInterfaceResource& resource, int nId)
    {
        return static_cast<CIFCheckBox*>(resource.FindValueByKey(nId, true));
    }
}

// 0x7A8230
CIFCOSSetup::CIFCOSSetup()   // : CIFWnd() (0x654520)
{
    m_dwCosId = 0;
    m_dwFlags = 0;
}

// 0x7A8270: ~CIFWnd (0x653720).
CIFCOSSetup::~CIFCOSSetup()
{
}

// 0x7A8630
CIFCOSSetup* CIFCOSSetup::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCOSSetup));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCOSSetup();
}

// 0x7A8200
void CIFCOSSetup::DestroyObject(CIFCOSSetup* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCOSSetup();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7A8260)
void* CIFCOSSetup::GetClassMetadataAddress()
{
    return &g_CIFCOSSetupRuntimeClass;
}

// slot 1 (0x7A8620): the dword at record+0x0C.
INT_PTR CIFCOSSetup::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCOSSetupRuntimeClass.pParent;
}

// slot 3 (0x7A8220)
void* CIFCOSSetup::GetSharedDispatchMetadata()
{
    return &g_CIFCOSSetupMessageMap;
}

// slot 10 (0x7A86C0)
char CIFCOSSetup::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    CIFRadioButton* pSwitch = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PICKUP_SWITCH, true));
    CIFRadioButton* pOwner  = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PICKUP_OWNER, true));
    SetupRadio(pSwitch, 71, 49);
    pSwitch->SetButtonTexts(Text(L"UIIT_STT_COSNEWUI_PICKUP_SWITCH_ON"), Text(L"UIIT_STT_COSNEWUI_PICKUP_SWITCH_OFF"));
    SetupRadio(pOwner, 168, 102);
    pOwner->SetButtonTexts(Text(L"UIIT_STT_COSNEWUI_PICKUPITEM_ASSORTMENT_SELF"),
                           Text(L"UIIT_STT_COSNEWUI_PICKUPITEM_ASSORTMENT_ALL"));
    return 1;
}

// 0x7A8290
char CIFCOSSetup::SetPet(DWORD dwCosId)
{
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    if ( !pCos )
        return 0;
    BS_ASSERT_DIALOG(pCos->byType == COS_TYPE_CASH_PET);   // "pInfo->IsCashPet()" (inlined 0x99DD80)
    m_dwCosId = dwCosId;
    const DWORD dwFlags = pCos->dwField163A8;
    static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PICKUP_SWITCH, true))
        ->SelectButton((dwFlags & FLAG_PICKUP_ON) == 0);
    static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PICKUP_OWNER, true))
        ->SelectButton((dwFlags >> 6) & 1);
    CIFCheckBox* pFilter1 = CheckBox(m_resource, CONTROL_FILTER_1);
    CIFCheckBox* pFilter2 = CheckBox(m_resource, CONTROL_FILTER_2);
    CIFCheckBox* pFilter3 = CheckBox(m_resource, CONTROL_FILTER_3);
    pFilter1->SetChecked((BYTE)(dwFlags & FLAG_FILTER_1));
    pFilter2->SetChecked((BYTE)((dwFlags >> 1) & 1));
    pFilter3->SetChecked((BYTE)((dwFlags >> 2) & 1));
    m_dwFlags = dwFlags;
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_APPLY, true))->SetEnabled(false);
    return 1;
}

void CIFCOSSetup::UpdateApplyButton(const SCOSInfo* pCos)
{
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_APPLY, true))
        ->SetEnabled(pCos->dwField163A8 != m_dwFlags);
}

// 0x7A83E0 (controls 20 / 22)
void CIFCOSSetup::OnPickupOptionChanged()
{
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwCosId);
    if ( !pCos )
        return;
    const int nSender = CGWnd::GetMessageSenderControlId();
    if ( nSender == CONTROL_PICKUP_SWITCH )
    {
        if ( static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PICKUP_SWITCH, true))->GetSelectedIndex() )
            m_dwFlags &= ~FLAG_PICKUP_ON;
        else
            m_dwFlags |= FLAG_PICKUP_ON;
    }
    else if ( nSender == CONTROL_PICKUP_OWNER )
    {
        if ( static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_PICKUP_OWNER, true))->GetSelectedIndex() == 1 )
            m_dwFlags |= FLAG_PICKUP_ALL;
        else
            m_dwFlags &= ~FLAG_PICKUP_ALL;
    }
    UpdateApplyButton(pCos);
}

// 0x7A84C0 (controls 25 / 26 / 27)
void CIFCOSSetup::OnItemFilterChanged()
{
    const int nSender = CGWnd::GetMessageSenderControlId();
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwCosId);
    if ( !pCos )
        return;
    DWORD dwFlag = 0;
    switch ( nSender )
    {
    case CONTROL_FILTER_1: dwFlag = FLAG_FILTER_1; break;
    case CONTROL_FILTER_2: dwFlag = FLAG_FILTER_2; break;
    case CONTROL_FILTER_3: dwFlag = FLAG_FILTER_3; break;
    }
    if ( dwFlag )
    {
        if ( CheckBox(m_resource, nSender)->IsChecked() )
            m_dwFlags |= dwFlag;
        else
            m_dwFlags &= ~dwFlag;
    }
    UpdateApplyButton(pCos);
}

// 0x7A85C0 (control 40)
void CIFCOSSetup::ApplySettings()
{
    if ( g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwCosId) )
        g_InterfaceNetSender.SendRequest7420(m_dwCosId, SETTINGS_KIND, m_dwFlags);
}

// 0x7A8600 (control 41)
void CIFCOSSetup::ResetSettings()
{
    SetPet(m_dwCosId);
}
