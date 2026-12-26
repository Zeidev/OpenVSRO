#include "CIFTargetWindowFortressStructure.h"
#include "CIFGauge.h"
#include "CIFButton.h"
#include "CIFMessageBox.h"
#include "CGFontTexture.h"
#include "CGInterface.h"                        // g_pCGInterface simple message boxes
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICGuard.h"                           // GetGuildId
#include "SGuildRecord.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CCharacterDependentData.h"            // g_charDependentData guild roles
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SUIEventInfo.h"
#include "WStringFormat.h"                      // FormatWString
#include "TypeID.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BS_ASSERT_DIALOG
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE7B00 (registered at 0xD65E60): "CIFTargetWindowFortressStructure", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFTargetWindowFortressStructureRuntimeClass("CIFTargetWindowFortressStructure",
                                                                 CIFTargetWindowFortressStructure::CreateObject,
                                                                 CIFTargetWindowFortressStructure::DestroyObject,
                                                                 &g_CIFWndRuntimeClass,
                                                                 sizeof(CIFTargetWindowFortressStructure), 0);

// 0x00D8A29C: the message map (data; its entries are built by the dynamic initializer at 0xD65E71).
BEGIN_MSGMAP(CIFTargetWindowFortressStructure, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFTargetWindowFortressStructure::OnActionButtonClick)                   // 0x565980
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFTargetWindowFortressStructure::OnSimpleMsgBoxResult)   // 0x565F90
END_MSGMAP()

namespace
{
    const int FRAME_WIDTH   = 236;
    const int FRAME_HEIGHT  = 51;
    const int GAUGE_WIDTH   = 195;
    const int GAUGE_HEIGHT  = 4;
    const int NAME_WIDTH    = 177;
    const int NAME_HEIGHT   = 12;

    const char s_szMsgBoxType[] = "simple_msgbox_type";

    // The health of pCharactor as a fill (no guard against a zero maximum).
    float HealthRatio(CICharactor* pCharactor)
    {
        return (float)((double)pCharactor->GetClampedHealth() / (double)pCharactor->m_dwMaxHealth);
    }
}

// 0x564810
CIFTargetWindowFortressStructure::CIFTargetWindowFortressStructure()   // : CIFWnd() (0x654520)
    : m_pName(NULL)
    , m_pHealthGauge(NULL)
    , m_pActionButton(NULL)
    , m_pMsgBox(NULL)
    , m_dwSimpleMsgBoxID(0)
    , m_dwActionId(ACTION_NONE)
{
}

// 0x564870 (scalar deleting 0x564C50): ~CIFWnd (0x653720).
CIFTargetWindowFortressStructure::~CIFTargetWindowFortressStructure()
{
}

// 0x564BA0
CIFTargetWindowFortressStructure* CIFTargetWindowFortressStructure::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFTargetWindowFortressStructure));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFTargetWindowFortressStructure();
}

// 0x5647A0
void CIFTargetWindowFortressStructure::DestroyObject(CIFTargetWindowFortressStructure* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFTargetWindowFortressStructure();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x564860)
void* CIFTargetWindowFortressStructure::GetClassMetadataAddress()
{
    return &g_CIFTargetWindowFortressStructureRuntimeClass;
}

// slot 1 (0x564B90): the dword at record+0x0C (0xEE7B0C).
INT_PTR CIFTargetWindowFortressStructure::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFTargetWindowFortressStructureRuntimeClass.pParent;
}

// slot 3 (0x564800)
void* CIFTargetWindowFortressStructure::GetSharedDispatchMetadata()
{
    return &g_CIFTargetWindowFortressStructureMessageMap;
}

// slot 10 (0x565480)
char CIFTargetWindowFortressStructure::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash("resinfo\\iftw_fortressstructure.txt");
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pName = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pHealthGauge = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HEALTH, true));
    m_pHealthGauge->m_fEaseSpeed = 0.1f;
    m_pActionButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_ACTION, true));
    m_pActionButton->SetPrimaryTextureName(LString("interface\\ifcommon\\com_d_windowclose.ddj"), 0, 0);
    m_pActionButton->SetPressedTexture(LString("interface\\ifcommon\\com_d_windowclose_press.ddj"));
    m_pActionButton->SetVisible(0);
    return 1;
}

// slot 12 (0x564890)
void CIFTargetWindowFortressStructure::UpdateChildrenAndOrder()
{
    if ( !IsVisible() )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(m_dwTargetId);
    if ( !pObject )
        return;
    CICharactor* pCharactor = static_cast<CICharactor*>(pObject);
    m_pHealthGauge->m_fTarget = HealthRatio(pCharactor);
    if ( !pCharactor->m_dwMaxHealth )
        m_pHealthGauge->m_fTarget = 0.0f;
}

// 0x564920
void CIFTargetWindowFortressStructure::CloseMessageBox()
{
    if ( m_dwSimpleMsgBoxID )
    {
        if ( g_pCGInterface->GetSimpleMsgBox(m_dwSimpleMsgBoxID) != m_pMsgBox )
            BS_ASSERT_DIALOG(!"pSimpleMsgBox == m_pMsgBox");       // IFTargetWindowFortressStructure.cpp:203
        g_pCGInterface->CloseSimpleMsgBox(m_dwSimpleMsgBoxID);
        m_dwSimpleMsgBoxID = 0;
        m_pMsgBox = NULL;
    }
    else if ( m_pMsgBox )
    {
        CGWnd::ScheduleWindowDelete(m_pMsgBox);
        m_pMsgBox = NULL;
    }
}

// 0x564CA0
void CIFTargetWindowFortressStructure::SetTargetName(const LWString& strName, DWORD dwColor)
{
    m_pName->FontTexture().SetAllColorSlots(dwColor);
    m_pName->SetText(strName.c_str());
}

// 0x564DF0
void CIFTargetWindowFortressStructure::SetTargetObject(DWORD dwTargetId)
{
    m_dwTargetId = dwTargetId;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(dwTargetId);
    if ( pObject )
    {
        CICharactor* pCharactor = static_cast<CICharactor*>(pObject);
        m_pHealthGauge->m_fTarget = HealthRatio(pCharactor);
        m_pHealthGauge->m_fCurrent = m_pHealthGauge->m_fTarget;
        SetExtentAlias(FRAME_WIDTH, FRAME_HEIGHT);
        m_pHealthGauge->SetVisible(1);
        m_pHealthGauge->SetExtentAlias(GAUGE_WIDTH, GAUGE_HEIGHT);
        m_pName->SetExtentAlias(NAME_WIDTH, NAME_HEIGHT);
    }

    // The object is looked up again; a target that no longer resolves ends here (the original reads
    // through NULL).
    CIGIDObject* pTarget = CIGIDObject::GetGidObject(m_dwTargetId);
    if ( !pTarget )
        return;
    const STypeID type = g_GlobalDataManager.GetTIDFromObjectID(pTarget->m_dwRefObjId);
    const BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
    SGuildRecord* pGuild = g_pLocalPlayer->GetGuild();
    bool bShowAction = false;
    if ( pGuild )
    {
        if ( type.IsTypeId_1_2_4_4() || type.IsTypeId_1_2_4_1() )
        {
            // Outside the war: the owning guild's master or role-4 member.
            if ( !g_GlobalDataManager.IsFortressWarActive(byFortress)
                 && g_GlobalDataManager.GetFortressGuildName(g_pLocalPlayer->QuerySiegeFortress()) == pGuild->strName )
            {
                bShowAction = g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->GetCharName())
                              || g_charDependentData.IsGuildMemberWithRole4(g_pLocalPlayer->GetCharName());
            }
        }
        else if ( type.IsTypeId_1_2_5_6() )
        {
            // During the war: the owning guild's master or role-2 / role-4 member.
            if ( g_GlobalDataManager.IsFortressWarActive(byFortress)
                 && g_GlobalDataManager.GetFortressGuildName(g_pLocalPlayer->QuerySiegeFortress()) == pGuild->strName )
            {
                bShowAction = g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->GetCharName())
                              || g_charDependentData.IsGuildMemberWithRole2(g_pLocalPlayer->GetCharName())
                              || g_charDependentData.IsGuildMemberWithRole4(g_pLocalPlayer->GetCharName());
            }
        }
        else if ( type.IsTypeId_1_2_4_3() )
        {
            // During the war: the master of the guild that summoned the guard.
            if ( g_GlobalDataManager.IsFortressWarActive(byFortress)
                 && g_charDependentData.IsGuildMemberWithRole1(g_pLocalPlayer->GetCharName()) )
            {
                bShowAction = g_pLocalPlayer->GetGuildId() == static_cast<CICGuard*>(pTarget)->GetGuildId();
            }
        }
    }
    m_pActionButton->SetVisible(bShowAction ? 1 : 0);
}

// 0x5653E0
void CIFTargetWindowFortressStructure::SetIconTexture(const LString& strIcon)
{
    m_resource.FindValueByKey(CONTROL_ICON, true)->SetPrimaryTextureName(strIcon, 0, 0);
}

// 0x565590
CIFMessageBox* CIFTargetWindowFortressStructure::ShowSimpleMsgBox(BYTE byType)
{
    LWString strText;
    if ( m_pMsgBox )
        CloseMessageBox();
    // The original also reads the target's type here (GetTIDFromObjectID) and does not use it.
    if ( byType == MSGBOX_DELETE_STRUCTURE || byType == MSGBOX_DELETE_STRUCTURE_2
         || byType == MSGBOX_DISMISS_SUMMONED )
    {
        LWString strFormatted;
        if ( byType == MSGBOX_DISMISS_SUMMONED )
            FormatWString(&strFormatted,
                          g_TextStringManager.GetText(L"UIIT_MSG_FORT_SUMMONMON_DISMISS_WINDOW")->c_str());
        else
            FormatWString(&strFormatted,
                          g_TextStringManager.GetText(L"UIIT_MSG_FORT_STRUCTURE_DELETE_WINDOW")->c_str(),
                          m_pName->GetText());
        strText.assign(strFormatted, 0, LWString::npos);
        m_pMsgBox = g_pCGInterface->CreateSimpleMsgBox(this, strText, LWString(L"UIIT_STT_CONFIRM_BOX"), 1, NULL); // 0xD89140
        m_pMsgBox->SetTextBoxLayout(1, 1);
    }
    if ( m_pMsgBox )
    {
        m_pMsgBox->SetParam(s_szMsgBoxType, byType);
        m_dwSimpleMsgBoxID = m_pMsgBox->m_dwPayloadWndId;
    }
    return m_pMsgBox;
}

// 0x565980
void CIFTargetWindowFortressStructure::OnActionButtonClick()
{
    if ( m_dwActionId == ACTION_DELETE_STRUCTURE )
        ShowSimpleMsgBox(MSGBOX_DELETE_STRUCTURE);
    else if ( m_dwActionId == ACTION_DELETE_STRUCTURE_2 )
        ShowSimpleMsgBox(MSGBOX_DELETE_STRUCTURE_2);
    else if ( m_dwActionId == ACTION_DISMISS_SUMMONED )
        ShowSimpleMsgBox(MSGBOX_DISMISS_SUMMONED);
}

// 0x565F90
char CIFTargetWindowFortressStructure::OnSimpleMsgBoxResult(DWORD dwBoxId, int nResult)
{
    if ( dwBoxId != m_dwSimpleMsgBoxID )
        BS_ASSERT_DIALOG(!"wParam == m_dwSimpleMsgBoxID");             // IFTargetWindowFortressStructure.cpp:153
    CIFMessageBox* pMsgBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(dwBoxId));
    if ( pMsgBox != m_pMsgBox )
        BS_ASSERT_DIALOG(!"pMsgBox == m_pMsgBox");                    // IFTargetWindowFortressStructure.cpp:155
    if ( nResult == 1 )
    {
        SUIEventInfo info;
        const BYTE byFortress = g_pLocalPlayer->QuerySiegeFortress();
        bool bSend = true;
        switch ( pMsgBox->GetParam(s_szMsgBoxType) )
        {
        case MSGBOX_DELETE_STRUCTURE:
        case MSGBOX_DISMISS_SUMMONED:
            info.byType = REQUEST_REMOVE_STRUCTURE;
            break;
        case MSGBOX_DELETE_STRUCTURE_2:
            info.byType = REQUEST_REMOVE_STRUCTURE_2;
            break;
        default:
            bSend = false;
            break;
        }
        if ( bSend )
        {
            info.dwTargetId = m_dwTargetId;
            info.dwSenderId = byFortress;
            g_InterfaceNetSender.SendUIEvent(&info);
        }
    }
    CloseMessageBox();
    return 1;
}
