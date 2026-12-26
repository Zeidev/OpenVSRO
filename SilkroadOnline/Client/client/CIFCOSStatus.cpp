#include "CIFCOSStatus.h"
#include "CIFCOSManager.h"
#include "CIFMessageBox.h"
#include "CIFSlotWithHelp.h"
#include "CIFGauge.h"
#include "CIFEdit.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCOSDataMgr.h"
#include "SCOSInfo.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC108 (registered at 0xD71670): "CIFCOSStatus", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFCOSStatusRuntimeClass("CIFCOSStatus", CIFCOSStatus::CreateObject, CIFCOSStatus::DestroyObject,
                                             &g_CIFWndRuntimeClass, sizeof(CIFCOSStatus), 0);

// 0xDBB3C4: the CIFCOSStatus message map (data; its entry is built by the dynamic initializer).
BEGIN_MSGMAP(CIFCOSStatus, CIFWnd)
    MSGMAP_ENTRY(0x8074, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFCOSStatus::OnMessageBoxResult)    // 0x7A8C40
    MSGMAP_ENTRY(0x1, 0x0, 215, 215, MSGSIG_V, CIFCOSStatus::OnRequest70C7Clicked)               // 0x7A8AE0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifcosstatus.txt";

    // The COS types (SCOSInfo::byType) with their own panel.
    const BYTE  COS_TYPE_ATTACK_PET     = 3;    // the hunger gauge
    const BYTE  COS_TYPE_PICK_PET       = 4;    // no gauges

    const double HUNGER_FULL            = 10000.0;

    // The panel pieces per COS kind.
    const int   ATTACK_FRAME_CX = 44, ATTACK_FRAME_CY = 68, ATTACK_OUTLINE_CX = 68, ATTACK_OUTLINE_CY = 86;
    const int   OTHER_FRAME_CX  = 44, OTHER_FRAME_CY  = 56, OTHER_OUTLINE_CX  = 65, OTHER_OUTLINE_CY  = 75;
    const char* const s_szAttackFrame   = "interface\\animal\\am_cos_window.ddj";
    const char* const s_szOtherFrame    = "interface\\animal\\am_window.ddj";
    const char* const s_szAttackOutline = "icon\\etc\\cos_outline_1.ddj";
    const char* const s_szOtherOutline  = "icon\\etc\\cos_outline_2.ddj";

    // The details box.
    const int   DETAILS_BOX_CX          = 308;
    const int   DETAILS_BOX_CY          = 148;
    const BYTE  DETAILS_BOX_LAYOUT      = 3;
    const int   DETAILS_BOX_TYPE        = 9;
    const int   DETAILS_BOX_INPUT_MODE  = 2;
    const DWORD DETAILS_EDIT_STYLES[2]  = { 33, 2 };
    const BYTE  INTERFACE_FLAG_PET_SALE = 11;   // CGInterface::m_set4FC
    const int   MSGBOX_ANSWER_YES       = 1;
    const BYTE  ACTIVE_COS_NONE         = 0;
    const BYTE  RELAY_ARG_NONE          = 255;

    const DWORD ICON_SLOT_KIND          = 39;

    float HpRatio(const SCOSInfo* pCos, const SCharacterRecord* pRecord)
    {
        return (float)((double)pCos->dwField08 / (double)(int)pRecord->dwExt1C8);
    }
}

// 0x7A8880
CIFCOSStatus::CIFCOSStatus()   // : CIFWnd() (0x654520)
    : m_pMessageBox(NULL)
    , m_bShowDetails(0)
    , m_dwCosId(0)
    , m_pIcon(NULL)
    , m_pHPGauge(NULL)
    , m_pHungerGauge(NULL)
    , m_pFrame(NULL)
    , m_pDetailsFrame(NULL)
{
}

// 0x7A88E0 (scalar deleting 0x7A8C20): ~CIFWnd (0x653720).
CIFCOSStatus::~CIFCOSStatus()
{
}

// 0x7A8BB0
CIFCOSStatus* CIFCOSStatus::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCOSStatus));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCOSStatus();
}

// 0x7A8850
void CIFCOSStatus::DestroyObject(CIFCOSStatus* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCOSStatus();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7A88D0)
void* CIFCOSStatus::GetClassMetadataAddress()
{
    return &g_CIFCOSStatusRuntimeClass;
}

// slot 1 (0x7A8BA0): the dword at record+0x0C (0xEEC114).
INT_PTR CIFCOSStatus::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCOSStatusRuntimeClass.pParent;
}

// slot 3 (0x7A8870)
void* CIFCOSStatus::GetSharedDispatchMetadata()
{
    return &g_CIFCOSStatusMessageMap;
}

// slot 10 (0x7A8C60)
char CIFCOSStatus::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pHPGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP_GAUGE, true));
    m_pHungerGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HUNGER_GAUGE, true));
    m_pIcon = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ICON, true));
    m_pIcon->m_bConsumeMouse = 0;
    m_pIcon->SetSlotKind(ICON_SLOT_KIND);
    m_pIcon->m_nSourceIndex = 0;
    m_pIcon->SetHelpTarget(0);
    m_pIcon->SetFlag64(0);
    m_pFrame = m_resource.FindValueByKey(CONTROL_FRAME, true);
    m_pFrame->m_bConsumeMouse = 0;
    m_pDetailsFrame = m_resource.FindValueByKey(CONTROL_DETAILS_FRAME, true);
    m_pDetailsFrame->m_bConsumeMouse = 0;
    m_pDetailsFrame->SetVisible(m_bShowDetails);
    return 1;
}

// slot 12 (0x7A8900)
void CIFCOSStatus::UpdateChildrenAndOrder()
{
    if ( !IsVisible() || !g_pLocalPlayer )
        return;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwCosId);
    if ( !pCos )
        return;
    if ( pCos->byType == COS_TYPE_ATTACK_PET )
        m_pHungerGauge->m_fTarget = (float)((double)pCos->wHunger / HUNGER_FULL);
    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataOnDemand(pCos->dwRefId);
    if ( pData && pData->GetRecord()->dwExt1C8 )
        m_pHPGauge->m_fTarget = HpRatio(pCos, pData->GetRecord());
}

// slot 29 (0x7A8B50)
int CIFCOSStatus::StubReturnZero29(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    if ( g_pLocalPlayer )
    {
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->SetActiveCOS(m_dwCosId);
        g_pCGInterface->OnTargetChanged(m_dwCosId);
    }
    return 1;
}

// slot 33 (0x7A8AF0)
int CIFCOSStatus::StubReturnZero33(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    if ( g_pLocalPlayer )
    {
        static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->SetActiveCOS(m_dwCosId);
        g_pCGInterface->OnTargetChanged(m_dwCosId);
    }
    static_cast<CIFCOSManager*>(g_pCGInterface->GetCosManagerWnd())->RelayToActiveCOSControl(ACTIVE_COS_NONE, RELAY_ARG_NONE);
    return 1;
}

// 0x7A89D0
void CIFCOSStatus::CreateMessageBox()
{
    if ( m_pMessageBox )
    {
        CGWnd::ScheduleWindowDelete(m_pMessageBox);
        m_pMessageBox = NULL;
    }
    const RECT rcBox = { 0, 0, DETAILS_BOX_CX, DETAILS_BOX_CY };
    m_pMessageBox = static_cast<CIFMessageBox*>(CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox, 0, 0));
    m_pMessageBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pMessageBox, 0);
}

// 0x7A8A60
void CIFCOSStatus::CloseMessageBox()
{
    if ( m_pMessageBox )
    {
        CGWnd::ScheduleWindowDelete(m_pMessageBox);
        m_pMessageBox = NULL;
    }
}

// 0x7A8A90
void CIFCOSStatus::ClearPet()
{
    m_dwCosId = 0;
    SetVisible(0);
}

// 0x7A8AC0
void CIFCOSStatus::SetDetailsVisible(bool bVisible)
{
    m_bShowDetails = bVisible;
    m_pDetailsFrame->SetVisible(m_bShowDetails);
}

// 0x7A8AE0
void CIFCOSStatus::OnRequest70C7Clicked()
{
    g_InterfaceNetSender.SendNpcRequest70C7();
}

// 0x7A8D70
char CIFCOSStatus::SetPet(DWORD dwCosId)
{
    if ( !g_pLocalPlayer )
        return 0;
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(dwCosId);
    if ( !pCos )
        return 0;
    m_dwCosId = dwCosId;

    if ( pCos->byType == COS_TYPE_ATTACK_PET )
    {
        m_pFrame->SetExtentAlias(ATTACK_FRAME_CX, ATTACK_FRAME_CY);
        m_pFrame->SetPrimaryTextureName(LString(s_szAttackFrame), 0, 0);
        m_pDetailsFrame->SetExtentAlias(ATTACK_OUTLINE_CX, ATTACK_OUTLINE_CY);
        m_pDetailsFrame->SetPrimaryTextureName(LString(s_szAttackOutline), 0, 0);
        m_pHungerGauge->SetVisible(1);
        m_pHungerGauge->m_fTarget = (float)((double)pCos->wHunger / HUNGER_FULL);
        m_pHungerGauge->m_fCurrent = m_pHungerGauge->m_fTarget;
    }
    else
    {
        m_pFrame->SetExtentAlias(OTHER_FRAME_CX, OTHER_FRAME_CY);
        m_pFrame->SetPrimaryTextureName(LString(s_szOtherFrame), 0, 0);
        m_pDetailsFrame->SetExtentAlias(OTHER_OUTLINE_CX, OTHER_OUTLINE_CY);
        m_pDetailsFrame->SetPrimaryTextureName(LString(s_szOtherOutline), 0, 0);
        m_pHungerGauge->SetVisible(0);
        if ( pCos->byType == COS_TYPE_PICK_PET )
            m_pHPGauge->SetVisible(0);
    }

    CCharacterData* pData = g_GlobalDataManager.FindCharacterDataOnDemand(pCos->dwRefId);
    if ( pData )
    {
        m_pIcon->SetPrimaryTextureName(pData->GetRecord()->strAssocFileIcon, 0, 0);
        if ( pData->GetRecord()->dwExt1C8 )
        {
            m_pHPGauge->m_fTarget = HpRatio(pCos, pData->GetRecord());
            m_pHPGauge->m_fCurrent = HpRatio(pCos, pData->GetRecord());
        }
    }
    if ( pCos->byType == COS_TYPE_PICK_PET )
    {
        // The original reads the record again without a NULL check.
        pData = g_GlobalDataManager.FindCharacterDataOnDemand(pCos->dwRefId);
        m_pIcon->SetPrimaryTextureName(pData->GetRecord()->strAssocFileIcon, 0, 0);
    }
    SetVisible(1);
    m_pIcon->SetAlpha(255);
    return 1;
}

// 0x7A90F0
void CIFCOSStatus::ShowPetDetails()
{
    SCOSInfo* pCos = g_pLocalPlayer->GetCosDataMgr()->FindCos(m_dwCosId);
    if ( !pCos )
        return;
    if ( g_pCGInterface->m_set4FC.find(INTERFACE_FLAG_PET_SALE) == g_pCGInterface->m_set4FC.end() )
        return;
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pCos->dwRefId);
    if ( !pRecord )
        return;

    CreateMessageBox();
    m_pMessageBox->SwitchBoxType(DETAILS_BOX_LAYOUT);
    RECT rcBox;   // {x, y, cx, cy}
    m_pMessageBox->GetRect(&rcBox);
    m_pMessageBox->MoveTo((GetCurrentDisplayConfig()->nScreenWidth - rcBox.right) / 2,
                          (GetCurrentDisplayConfig()->nScreenHeight - rcBox.bottom) / 2);
    RequestTailReorder();
    g_pCGInterface->RaiseOverlayWindows();
    m_pMessageBox->SetAlpha(255);
    m_pMessageBox->SetMessageType(DETAILS_BOX_TYPE);
    m_pMessageBox->SetInputMode(DETAILS_BOX_INPUT_MODE);
    m_pMessageBox->m_pStoreCaption->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());
    m_pMessageBox->m_pQuantityFrame->SetVisible(0);
    m_pMessageBox->m_pQuantityEdit->SetFocusWindow();
    // The sell price as "%d" (the original passes the 64-bit value; the low dword is printed).
    wchar_t szPrice[256];
    swprintf_s(szPrice, 256, L"%d", (DWORD)pRecord->qwSellPrice);
    m_pMessageBox->m_pQuantityEdit->SetText(szPrice);
    m_pMessageBox->m_pQuantityEdit->SetHighlighted(1);
    m_pMessageBox->m_pQuantityEdit->AddEditStyle(DETAILS_EDIT_STYLES[0]);
    m_pMessageBox->m_pQuantityEdit->AddEditStyle(DETAILS_EDIT_STYLES[1]);
    m_pMessageBox->m_pStoreIcon->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
}

// 0x7A8C40
int CIFCOSStatus::OnMessageBoxResult(int /*nParam1*/, int nAnswer)
{
    if ( nAnswer == MSGBOX_ANSWER_YES )
        g_InterfaceNetSender.SendNpcRequest70C7();   // 0x7A8AE0 (inline forwarder)
    CloseMessageBox();
    return 1;
}
