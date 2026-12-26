#include "CIFApprenticeShip.h"
#include "CIFGuildNotifyContents.h"
#include "CIFPlayerMiniInfo.h"                  // the face render target of window 11
#include "CIFApprenticeShipSlot.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CIFSelectableArea.h"
#include "CIFMessageBox.h"
#include "CBufRender.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCharacterDependentData.h"            // g_charDependentData
#include "STrainingCampInfo.h"
#include "STrainingCampMember.h"
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "MsgStreamBuffer.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CGlobalObj.h"                         // g_GlobalObj
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CRStateMgr.h"                         // g_RStateMgr
#include "IObjRenderer.h"
#include "SGFXCamera.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // D3DLIGHT9
#include <stdio.h>                              // _snprintf_s
#include <string.h>                             // memset, memcpy
#include <new>                                  // placement new
#include "WStringFormat.h"               // FormatWString (0x653A20)
#include "CIFTargetWindow.h"             // the target window (16)

// --- runtime-class record ---
// 0x00EEAF58: "CIFApprenticeShip", sizeof 0x564, base CIFWnd (deleter 0x6E8640, factory 0x6E88A0).
SGWndRuntimeClass g_CIFApprenticeShipRuntimeClass("CIFApprenticeShip", CIFApprenticeShip::CreateObject,
                                                  CIFApprenticeShip::DestroyObject, &g_CIFWndRuntimeClass,
                                                  sizeof(CIFApprenticeShip), 0);

// 0xDAA840: the CIFApprenticeShip message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFApprenticeShip, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 48, 48, MSGSIG_V, CIFApprenticeShip::OnClickDissolve)                     // 0x6E8DA0
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFApprenticeShip::OnClickInvite)                       // 0x6E89B0
    MSGMAP_ENTRY(0x1, 0x0, 22, 22, MSGSIG_V, CIFApprenticeShip::OnClickMentorMatch)                  // 0x6E8770
    MSGMAP_ENTRY(0x1, 0x0, 61, 61, MSGSIG_V, CIFApprenticeShip::OnClickNotice)                       // 0x6E9690
    MSGMAP_ENTRY(0x1, 0x0, 62, 62, MSGSIG_V, CIFApprenticeShip::OnClickWriteNotice)                  // 0x6E8A90
    MSGMAP_ENTRY(0x801, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFApprenticeShip::OnDeviceLost)          // 0x6E8780
    MSGMAP_ENTRY(0x802, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFApprenticeShip::OnDeviceReset)         // 0x6E87E0
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFApprenticeShip::OnMessageBoxResult)   // 0x6E8830
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout        = "resinfo\\ifapprenticeship.txt";
    const char* const s_szFaceFrame     = "interface\\party\\pt_face.ddj";
    const char* const s_szNoFace        = "interface\\party\\pt_no_face.ddj";
    const char* const s_szHonorIcon     = "interface\\ifcommon\\com_honor_level_%d.ddj";
    const char* const s_szNoticeOff     = "interface\\guild\\gil_windo02_off.ddj";
    const char* const s_szNoticeOn      = "interface\\guild\\gil_windo02_on.ddj";
    const char* const s_szSourceFile    = "IFApprenticeShip.cpp";
    const char* const s_szHeadBone      = "Bip01 Head";
    const char* const s_szNotifyContents = "NotifyContents";

    // STrainingCampMember::byValue44: the member's place in the camp.
    const BYTE  MEMBER_GUARDIAN      = 0;           // the camp master
    const BYTE  MEMBER_ASSISTANT     = 1;           // an assistant guardian
    const BYTE  MEMBER_STUDENT       = 2;
    const BYTE  RANK_GUARDIAN        = 7;           // STrainingCampMember::byRank
    // STrainingCampMember::byValue74.
    const BYTE  STATUS_ONLINE        = 0;
    const BYTE  STATUS_OFFLINE       = 1;

    // OnMemberUpdate kinds.
    const BYTE  UPDATE_STATUS        = 1;
    const BYTE  UPDATE_LEVEL         = 2;
    const BYTE  UPDATE_VALUE5C       = 3;
    const BYTE  UPDATE_VALUE58       = 6;
    const BYTE  UPDATE_MODEL         = 7;

    const DWORD BOX_DISSOLVE         = 100;         // the simple message box's "type" parameter
    const int   RESULT_OK            = 1;
    const int   MESSAGE_TYPE_ERROR   = 0;           // CGInterface::ShowSystemMessageByType

    const int   WND_TARGET           = 16;          // CGInterface child: the target window
    const int   WND_PLAYER_MINI_INFO = 11;          // CGInterface child: CIFPlayerMiniInfo
    const int   GUILD_NOTIFY_TRAINING_CAMP = 2;     // CGInterface::ToggleGuildNotifyWriteWnd kind
    const DWORD COLOR_DISABLED       = 0xFF999999;
    const DWORD COLOR_BUTTON         = 0xFFFFF5DA;
    const DWORD COLOR_MASTER_NAME    = 0xFFFFE194;
    const int   NOTICE_WIDTH         = 260;         // the notice title is cut to this width
    const int   PORTRAIT_ANIMATION   = 60;          // the idle animation of the portrait model
    const float PORTRAIT_MODEL_YAW   = 0.1f;
    const int   PORTRAIT_UPDATE_TIME = 50;          // ms the portrait model advances per redraw

    // The notice title's client margins (left, top, right, bottom).
    const RECT  s_rcNoticeMargins = { 80, 7, 0, 0 };

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    // A float render-state value as the DWORD the device takes.
    DWORD FloatBits(float fValue)
    {
        DWORD dwBits;
        memcpy(&dwBits, &fValue, sizeof(dwBits));
        return dwBits;
    }

    // inline 0x987140: the local character is in a training camp.
    bool HasTrainingCamp()
    {
        return g_charDependentData.GetTrainingCamp()->byValue20 != 0;
    }

    // inline 0x989D20: the local character is the camp master (the camp carries his name).
    bool IsLocalCampMaster()
    {
        return g_charDependentData.GetTrainingCamp()->strName == g_pLocalPlayer->GetCharName();
    }

    // 0x778120 (inline CGInterface getter): the target window's ref object id (non-zero: a character
    // is selected).
    DWORD GetTargetWndValue()
    {
        return static_cast<CIFTargetWindow*>(
            g_pCGInterface->m_windows.FindValueByKey(WND_TARGET, true))->m_dwRefObjId;
    }

    const wchar_t* const s_szTitleGuardian  = L"UIIT_STT_TC_GUARDIAN";            // 0xDAAAC4
    const wchar_t* const s_szTitleAssistant = L"UIIT_STT_TC_ASSISTANT_GUARDIAN";  // 0xDAAA54
    const wchar_t* const s_szTitleStudent   = L"UIIT_STT_TC_STUDENT";             // 0xDAAA2C

    // The title of an assistant / student (NULL for any other kind).
    const wchar_t* AssistantOrStudentTitle(BYTE byKind)
    {
        if ( byKind == MEMBER_ASSISTANT )
            return s_szTitleAssistant;
        if ( byKind == MEMBER_STUDENT )
            return s_szTitleStudent;
        return NULL;
    }

    // The system message pszMessageKey formatted with the member title pszTitleKey and name (NULL: an empty line).
    void ShowMemberMessage(const wchar_t* pszMessageKey, const wchar_t* pszTitleKey, const wchar_t* pszMemberName)
    {
        LWString strText;
        if ( pszTitleKey )
            FormatWString(&strText, Text(pszMessageKey), Text(pszTitleKey), pszMemberName);
        g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_ERROR, strText.c_str());
    }
}

// 0x6E8690
CIFApprenticeShip::CIFApprenticeShip()   // : CIFWnd() (0x654520)
    : m_portraitModel(NULL)
{
    // The other control pointers are set by OnCreate.
    m_pHonorIcon = NULL;
    m_pMasterName = NULL;
    m_pMasterCaption = NULL;
    m_pMasterLevel = NULL;
    m_pDissolveButton = NULL;
    m_pInviteButton = NULL;
    m_pBufRender = new CBufRender();
    m_dwModelId = 0;
    m_bGuardianConnectShown = 0;
}

// 0x6E8B40 (scalar deleting 0x6E9750): the portrait buffer is deleted, the face frame picture taken
// by OnCreate released by name; then the portrait model and ~CIFWnd.
CIFApprenticeShip::~CIFApprenticeShip()
{
    delete m_pBufRender;
    ReleaseCachedTextureByName(LString(s_szFaceFrame));
}

// 0x6E88A0
CIFApprenticeShip* CIFApprenticeShip::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFApprenticeShip));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFApprenticeShip();
}

// 0x6E8640
void CIFApprenticeShip::DestroyObject(CIFApprenticeShip* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFApprenticeShip();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6E8760)
void* CIFApprenticeShip::GetClassMetadataAddress()
{
    return &g_CIFApprenticeShipRuntimeClass;
}

// slot 1 (0x6E8890): the dword at record+0x0C (0xEEAF64).
INT_PTR CIFApprenticeShip::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFApprenticeShipRuntimeClass.pParent;
}

// slot 3 (0x6E8680)
void* CIFApprenticeShip::GetSharedDispatchMetadata()
{
    return &g_CIFApprenticeShipMessageMap;
}

// slot 10 (0x6E9770)
char CIFApprenticeShip::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("NotifySubBox"), this);
    m_resource.CreateControlsFromLayout(LString(s_szNotifyContents), this);
    m_pBufRender->Create(PORTRAIT_TEXTURE_SIZE, PORTRAIT_TEXTURE_SIZE);

    // The portrait shows the render buffer, framed by the face picture; hidden until a master is shown.
    m_pFace = reinterpret_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_FACE, true));
    m_pFace->SetVisible(0);
    m_pFace->SetTexture(m_pBufRender->m_pTexture);
    m_pFace->m_pSelectedTexture = AcquireCachedTextureByName(LString(s_szFaceFrame));

    m_pDissolveButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_DISSOLVE, true));
    m_pHonorIcon      = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_HONOR_ICON, true));
    m_pGuardianTitle  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GUARDIAN_TITLE, true));
    m_pMasterCaption  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_MASTER_CAPTION, true));
    m_pMasterLevel    = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_MASTER_LEVEL, true));
    m_pMasterName     = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_MASTER_NAME, true));
    m_pInviteButton   = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_INVITE, true));
    // The notice contents stay closed until the notice is clicked.
    m_resource.FindValueByKey(CONTROL_NOTICE_CONTENTS, true)->SetVisible(0);

    m_pDissolveButton->SetText(Text(L"UIIT_STT_PARTY_DISSOLVE"));
    m_pDissolveButton->SetEnabled(false);
    m_pInviteButton->SetEnabled(false);
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_apSlots[i] = static_cast<CIFApprenticeShipSlot*>(m_resource.FindValueByKey(CONTROL_SLOT_FIRST + i, true));
    m_pWriteNoticeButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_WRITE_NOTICE, true));

    // The notice title: a selectable bar (lit picture when selected).
    m_pNotice = reinterpret_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_NOTICE, true));
    m_pNotice->SetStateTextures(LString(s_szNoticeOn), LString(s_szNoticeOff), LString(""));
    m_pNotice->SetAuxiliaryTextureName(LString(s_szNoticeOn));
    m_pNotice->SetSelected(0);
    m_pNotice->SetClientMargins(&s_rcNoticeMargins);

    m_pOfflineMark = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_OFFLINE_MARK, true));
    ClearMembers();
    return 1;
}

// slot 12 (0x6EA510)
void CIFApprenticeShip::UpdateChildrenAndOrder()
{
    if ( IsVisible() )
        RenderPortrait();
}

// 0x6E8DA0 (control 48)
void CIFApprenticeShip::OnClickDissolve()
{
    if ( !IsLocalCampMaster() )
        return;
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(
        this, LWString(Text(L"UIIT_STT_TC_DISSOLUTION")), LWString(L"UIIT_STT_CONFIRM_BOX"), 1, NULL);
    pBox->SetParam("type", BOX_DISSOLVE);
}

// 0x6E89B0 (control 20)
void CIFApprenticeShip::OnClickInvite()
{
    if ( GetTargetWndValue() && IsLocalCampMaster() )
        g_InterfaceNetSender.SendTrainingCampProposal(0);
}

// inline 0x6E8770 (control 22)
void CIFApprenticeShip::OnClickMentorMatch()
{
    g_pCGInterface->ToggleMentorMatchWnd(1);
}

// 0x6E9690 (control 61)
void CIFApprenticeShip::OnClickNotice()
{
    if ( !HasTrainingCamp() )
        return;
    STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();
    if ( pCamp->strText38.empty() )
        return;
    if ( m_resource.FindValueByKey(CONTROL_NOTICE_CONTENTS, true) )
    {
        m_resource.DestroyControlsFromLayout(LString(s_szNotifyContents));
    }
    else
    {
        m_resource.CreateControlsFromLayout(LString(s_szNotifyContents), this);
        static_cast<CIFGuildNotifyContents*>(m_resource.FindValueByKey(CONTROL_NOTICE_CONTENTS, true))->SetNoticeText(
                                             &g_charDependentData.GetTrainingCamp()->strText54);
    }
}

// 0x6E8A90 (control 62)
void CIFApprenticeShip::OnClickWriteNotice()
{
    if ( IsLocalCampMaster() )
        g_pCGInterface->ToggleGuildNotifyWriteWnd(1, GUILD_NOTIFY_TRAINING_CAMP);
}

// 0x6E8780 (message 0x801)
int CIFApprenticeShip::OnDeviceLost(int /*wParam*/, int /*lParam*/)
{
    if ( !m_pBufRender->ReleaseResources() )
        if ( !BSAssertDialog(495, s_szSourceFile, "m_pBufRender->Release()") )
            __debugbreak();
    m_resource.FindValueByKey(CONTROL_FACE, true)->ForgetPrimaryTexture();
    return 1;
}

// 0x6E87E0 (message 0x802)
int CIFApprenticeShip::OnDeviceReset(int /*wParam*/, int /*lParam*/)
{
    m_pBufRender->Create(PORTRAIT_TEXTURE_SIZE, PORTRAIT_TEXTURE_SIZE);
    m_pFace->SetTexture(m_pBufRender->m_pTexture);
    if ( m_portraitModel.m_pAnim )
        m_portraitModel.m_pAnim->RebuildResourceBuffers();
    return 1;
}

// 0x6E8830 (message 0x8077)
int CIFApprenticeShip::OnMessageBoxResult(int nBoxId, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(nBoxId));
    if ( !pBox )
        return 1;
    if ( pBox->GetParam("type") == BOX_DISSOLVE && nResult == RESULT_OK )
        g_InterfaceNetSender.SendTrainingCampDissolve();
    g_pCGInterface->CloseSimpleMsgBox(nBoxId);
    return 1;
}

// 0x6E8C30
void CIFApprenticeShip::ClearMembers()
{
    static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_MENTOR_MATCH, true))->SetEnabled(true);
    m_pWriteNoticeButton->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_pInviteButton->SetEnabled(false);
    m_pWriteNoticeButton->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_pWriteNoticeButton->SetEnabled(false);
    m_pDissolveButton->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    // RefreshMembers aligns the master's name (0x398), this resets the caption next to it (0x39C).
    m_pMasterCaption->SetLayoutValue1(1);
    m_pMasterCaption->SetVisible(0);
    m_pMasterLevel->SetVisible(0);
    m_pHonorIcon->SetVisible(0);
    m_pGuardianTitle->SetVisible(0);
    m_pMasterName->SetVisible(0);
    m_pNotice->SetText(L"");
    m_pNotice->SetSelected(0);
    m_pFace->SetVisible(0);
    m_pOfflineMark->SetPrimaryTextureName(LString(""), 0, 0);
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_apSlots[i]->Clear();
}

// 0x6E8ED0
void CIFApprenticeShip::OnMemberUpdate(DWORD dwMemberId, BYTE byUpdateType, CMsgStreamBuffer* pMsg)
{
    STrainingCampMember* pMember = g_charDependentData.FindTrainingCampMemberByKey(dwMemberId);
    if ( !pMember && !BSAssertDialog(345, s_szSourceFile, "Illigal ApprenticeShip Member : %d", dwMemberId) )
        __debugbreak();

    switch ( byUpdateType )
    {
    case UPDATE_STATUS:
    {
        BYTE byStatus;
        *pMsg >> byStatus;
        pMember->byValue74 = byStatus;
        if ( byStatus == STATUS_OFFLINE )
        {
            // Another member went offline: "<kind> ... disconnected".
            if ( g_pLocalPlayer->GetCharName() != pMember->strName )      // 0x592E00
            {
                const wchar_t* pszTitle = pMember->byValue44 == MEMBER_GUARDIAN
                                        ? s_szTitleGuardian : AssistantOrStudentTitle(pMember->byValue44);
                ShowMemberMessage(L"UIIT_MSG_TC_DISCONNECT2", pszTitle, pMember->strName.c_str());
            }
            if ( pMember->byValue44 == MEMBER_GUARDIAN )
                m_bGuardianConnectShown = 0;
        }
        else if ( byStatus == STATUS_ONLINE )
        {
            if ( g_pLocalPlayer->GetCharName() == pMember->strName )       // 0x4E9530
            {
                // The local character came online: the camp notice.
                STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();
                if ( !pCamp->strText38.empty() )
                {
                    LWString strText;
                    FormatWString(&strText, Text(L"UIIT_STT_TC_COMMON_KNOW"), pCamp->strText38.c_str());
                    g_pCGInterface->ShowSystemMessageByType(MESSAGE_TYPE_ERROR, strText.c_str());
                }
                return;
            }
            if ( pMember->byValue44 != MEMBER_GUARDIAN )
            {
                // An assistant / student came online: announced when his row still shows him offline.
                for ( int i = 0; i < SLOT_COUNT; ++i )
                {
                    CIFApprenticeShipSlot* pSlot = m_apSlots[i];
                    STrainingCampMember* pShown = pSlot->GetMember();
                    if ( !pShown || pShown->dwMemberId != dwMemberId || pSlot->IsOnline() )
                        continue;
                    // The title of the row's member: any other kind gives an empty line.
                    ShowMemberMessage(L"UIIT_MSG_TC_CONNECT2", AssistantOrStudentTitle(pShown->byValue44),
                                      pMember->strName.c_str());
                }
                return;
            }
            // The master: announced once per connection.
            if ( !m_bGuardianConnectShown )
                ShowMemberMessage(L"UIIT_MSG_TC_CONNECT2", s_szTitleGuardian, pMember->strName.c_str());
            m_bGuardianConnectShown = 1;
        }
        break;
    }
    case UPDATE_LEVEL:
    {
        BYTE byLevel;
        *pMsg >> byLevel;
        pMember->byValue59 = byLevel;
        g_charDependentData.ComputeRankFromValue(pMember);
        break;
    }
    case UPDATE_VALUE5C:
    {
        DWORD dwValue;
        *pMsg >> dwValue;
        pMember->dwValue5C = dwValue;
        break;
    }
    case UPDATE_VALUE58:
    {
        BYTE byValue;
        *pMsg >> byValue;
        pMember->byValue58 = byValue;
        break;
    }
    case UPDATE_MODEL:
    {
        DWORD dwModelId;
        *pMsg >> dwModelId;
        pMember->dwValue08 = dwModelId;
        g_charDependentData.ComputeRankFromValue(pMember);
        break;
    }
    default:
        break;
    }
}

// 0x6E9B00
void CIFApprenticeShip::RefreshMembers()
{
    for ( int i = 0; i < SLOT_COUNT; ++i )
        m_apSlots[i]->Clear();
    if ( !HasTrainingCamp() )
    {
        ClearMembers();
        return;
    }
    STrainingCampInfo* pCamp = g_charDependentData.GetTrainingCamp();

    // The master's buttons; his portrait is the face of his player mini info.
    if ( IsLocalCampMaster() )
    {
        CIFButton* apButtons[] = { m_pDissolveButton, m_pInviteButton, m_pWriteNoticeButton };
        for ( int i = 0; i < (int)(sizeof(apButtons) / sizeof(apButtons[0])); ++i )
        {
            apButtons[i]->SetVisible(1);
            apButtons[i]->SetEnabled(true);
            apButtons[i]->FontTexture().SetAllColorSlots(COLOR_BUTTON);
        }
        m_pFace->SetTexture(static_cast<CIFPlayerMiniInfo*>(
            g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO))->GetFaceRender()->m_pTexture);
    }

    // The notice title (cut to the bar) and the open notice contents.
    if ( !pCamp->strText38.empty() )
        m_pNotice->FontTexture().SetTruncatedText(pCamp->strText38.c_str(), NOTICE_WIDTH, 1);
    else
        m_pNotice->SetText(Text(L"UIIT_MSG_GUILD_COMMON_NOTEXIST"));
    m_pNotice->RebuildGeometry();
    if ( CIFWnd* pContents = m_resource.FindValueByKey(CONTROL_NOTICE_CONTENTS, true) )
        static_cast<CIFGuildNotifyContents*>(pContents)->SetNoticeText(&pCamp->strText54);

    // The master (the member carrying the camp's name).
    if ( STrainingCampMember* pGuardian = g_charDependentData.FindTrainingCampMemberByName(pCamp->strName) )
    {
        m_pMasterName->SetTextFormatted(L"%s", pGuardian->strName.c_str());
        m_pMasterName->FontTexture().SetAllColorSlots(COLOR_MASTER_NAME);
        m_pMasterName->SetLayoutValue1(0);
        m_pMasterName->SetVisible(1);

        char szHonorIcon[256];
        _snprintf_s(szHonorIcon, sizeof(szHonorIcon), _TRUNCATE, s_szHonorIcon, pCamp->byValue34);
        m_pHonorIcon->SetPrimaryTextureName(LString(szHonorIcon), 0, 0);
        m_pHonorIcon->SetVisible(1);
        if ( pGuardian->byRank == RANK_GUARDIAN )
        {
            m_pGuardianTitle->SetText(Text(L"UIIT_STT_TC_GUARDIAN"));
            m_pGuardianTitle->SetVisible(1);
        }
        m_pMasterCaption->SetVisible(1);
        m_pMasterLevel->SetTextFormatted(L"%d(%d)", pGuardian->byValue58, pGuardian->byValue59);
        m_pMasterLevel->SetVisible(1);

        if ( m_dwModelId != pGuardian->dwValue08 )
        {
            LoadPortraitModel(pGuardian->dwValue08);
            m_dwModelId = pGuardian->dwValue08;
            m_pFace->SetTexture(m_pBufRender->m_pTexture);
        }
        m_pFace->SetVisible(1);

        if ( pGuardian->byValue74 == STATUS_OFFLINE )
        {
            if ( !(m_pOfflineMark->m_primaryTextureName == s_szNoFace) )
                m_pOfflineMark->SetPrimaryTextureName(LString(s_szNoFace), 0, 0);
        }
        else
        {
            m_pOfflineMark->SetPrimaryTextureName(LString(""), 0, 0);
        }
    }

    // The rows: the assistant guardians in the first two, the students from the third on.
    int nAssistants = 0;
    int nStudents = 0;
    LMap<DWORD, STrainingCampMember*>::Type& mapMembers = g_charDependentData.GetTrainingCamp()->mapMembers;
    for ( LMap<DWORD, STrainingCampMember*>::Type::iterator it = mapMembers.begin(); it != mapMembers.end(); ++it )
    {
        STrainingCampMember* pMember = it->second;
        if ( !pMember )
            continue;
        if ( pMember->byValue44 == MEMBER_ASSISTANT )
        {
            if ( nAssistants >= ASSISTANT_SLOT_COUNT
                 && !BSAssertDialog(294, s_szSourceFile, "SubMentor is Over than 2") )
                __debugbreak();
            m_apSlots[nAssistants]->SetMember(pMember);
            ++nAssistants;
        }
        else if ( pMember->byValue44 == MEMBER_STUDENT )
        {
            // A student past the last row is left out (the original tests the assistant count and
            // places a sixth student past m_apSlots).
            if ( ASSISTANT_SLOT_COUNT + nStudents >= SLOT_COUNT )
            {
                if ( !BSAssertDialog(301, s_szSourceFile, "ApprenticeShip is Over than 5") )
                    __debugbreak();
                continue;
            }
            m_apSlots[ASSISTANT_SLOT_COUNT + nStudents]->SetMember(pMember);
            ++nStudents;
        }
    }
}

// 0x6E8910
void CIFApprenticeShip::LoadPortraitModel(DWORD dwRefObjId)
{
    if ( !dwRefObjId )
        return;
    m_portraitModel.ResetAnimationResource();
    m_portraitModel.LoadCharacterAnimationResource(dwRefObjId, 1);
    m_portraitModel.PlayDefaultAnimation(PORTRAIT_ANIMATION, 0, 0, 0, 1.0f, 1.0f);
    D3DXVECTOR3 vOrigin(0.0f, 0.0f, 0.0f);
    m_portraitModel.SetModelPosition(&vOrigin);
    m_portraitModel.SetModelYaw(PORTRAIT_MODEL_YAW);
}

// 0x6EA0C0 (the same render as CIFApprenticeShipSlot::RenderFace, without the buffer-ready check)
void CIFApprenticeShip::RenderPortrait()
{
    ICompoundObj* pModel = m_portraitModel.m_pAnim;
    if ( !pModel )
        return;

    // The game camera, re-aimed at the head from 6.5 units, 30 degrees wide.
    SGFXCamera camera = *g_pCamera->GetCamera();
    const D3DXMATRIX* pHead = static_cast<const D3DXMATRIX*>(pModel->FindNodeTransform(LString(s_szHeadBone)));
    if ( pHead )
    {
        camera.vLookAt.x = pHead->_41;
        camera.vLookAt.y = pHead->_42 + 1.0f;
        camera.vLookAt.z = pHead->_43;
    }
    camera.fPitch      = 0.0f;
    camera.fYaw        = 0.2f;
    camera.fRoll       = 0.0f;
    camera.fDistance   = 6.5f;
    camera.fFovDegrees = 30.0f;

    if ( !m_pBufRender->BeginRendering(0) )
        return;
    camera.UpdateMatrices(TRUE);
    g_pCamera->ApplyCameraTransforms(&camera);
    g_GlobalObj.SetViewProjectionMatrices(&camera.matView, &camera.matProj);

    // A grey directional light straight into the screen.
    D3DLIGHT9 light;
    memset(&light, 0, sizeof(light));
    light.Type = D3DLIGHT_DIRECTIONAL;
    light.Diffuse.r  = light.Diffuse.g  = light.Diffuse.b  = 0.7f;
    light.Specular.r = light.Specular.g = light.Specular.b = 0.58f;
    light.Ambient.r  = light.Ambient.g  = light.Ambient.b  = 0.3f;
    light.Direction.x = 0.0f;
    light.Direction.y = 0.0f;
    light.Direction.z = 1.0f;
    light.Range = 1000.0f;
    g_RStateMgr.SetRenderState(D3DRS_FOGSTART, FloatBits(1000.0f));
    g_RStateMgr.SetRenderState(D3DRS_FOGEND, FloatBits(1000.0f));
    g_RStateMgr.m_pDevice->SetLight(0, &light);
    g_RStateMgr.LightEnable(0, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);

    pModel->Update(PORTRAIT_UPDATE_TIME, 1, 0.0f);
    g_GlobalObj.GetRenderer()->QueueRenderItem(pModel, NULL);
    g_GlobalObj.GetRenderer()->ResetAlphaTestState();
    g_GlobalObj.GetRenderer()->RenderQueue();
    g_GlobalObj.GetRenderer()->ResetQueue();

    g_RStateMgr.LightEnable(0, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
    m_pBufRender->EndRendering();
}
