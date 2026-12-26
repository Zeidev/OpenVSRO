#include "CIFApprenticeShipSlot.h"
#include "CIFPlayerMiniInfo.h"                  // the face render target of window 11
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

// --- runtime-class record ---
// 0x00EEAF78: "CIFApprenticeShipSlot", sizeof 0x544, base CIFWnd (deleter 0x6EA530, factory 0x6EA820).
SGWndRuntimeClass g_CIFApprenticeShipSlotRuntimeClass("CIFApprenticeShipSlot",
                                                       CIFApprenticeShipSlot::CreateObject,
                                                       CIFApprenticeShipSlot::DestroyObject,
                                                       &g_CIFWndRuntimeClass,
                                                       sizeof(CIFApprenticeShipSlot), 0);

// 0xDAABF0: the CIFApprenticeShipSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFApprenticeShipSlot, CIFWnd)
    MSGMAP_ENTRY(0x801, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFApprenticeShipSlot::OnDeviceLost)          // 0x6EA670
    MSGMAP_ENTRY(0x802, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFApprenticeShipSlot::OnDeviceReset)         // 0x6EA620
    MSGMAP_ENTRY(0x8077, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFApprenticeShipSlot::OnMessageBoxResult)   // 0x6EA6F0
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CIFApprenticeShipSlot::OnClickAction)                       // 0x6EB0F0
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout     = "resinfo\\ifapprenticeshipslot.txt";
    const char* const s_szFaceFrame  = "interface\\party\\pt_face.ddj";
    const char* const s_szNoFace     = "interface\\party\\pt_no_face.ddj";
    const char* const s_szRankIcon   = "interface\\ifcommon\\com_icon_level_%d.ddj";
    const char* const s_szSourceFile = "IFApprenticeShipSlot.cpp";
    const char* const s_szHeadBone   = "Bip01 Head";

    // STrainingCampMember::byValue44: the member's place in the camp.
    const BYTE  MEMBER_ASSISTANT     = 1;           // an assistant guardian
    const BYTE  MEMBER_STUDENT       = 2;
    const BYTE  STATUS_OFFLINE       = 1;           // STrainingCampMember::byValue74
    // The level (byValue59) from which a member may graduate. The master's button offers it above the
    // level, the member's own button from the level on.
    const BYTE  STUDENT_GRADUATION_LEVEL   = 40;
    const BYTE  ASSISTANT_GRADUATION_LEVEL = 60;

    // The simple message box kinds (the box's "type" parameter).
    const DWORD BOX_FORCE_GRADUATION = 100;         // the master graduates the member
    const DWORD BOX_BAN              = 101;         // the master bans the member
    const DWORD BOX_LEAVE            = 102;         // the member leaves the camp
    const DWORD BOX_GRADUATION       = 103;         // the member graduates
    const int   RESULT_OK            = 1;

    const int   WND_PLAYER_MINI_INFO = 11;          // CGInterface child: CIFPlayerMiniInfo
    const DWORD COLOR_DISABLED       = 0xFF999999;
    const DWORD COLOR_WHITE          = 0xFFFFFFFF;
    const DWORD COLOR_BUTTON         = 0xFFFFF5DA;
    const int   FACE_ANIMATION       = 60;          // the idle animation of the face model
    const float FACE_MODEL_YAW       = 0.1f;
    const int   FACE_UPDATE_TIME     = 50;          // ms the face model advances per redraw

    // The rank titles of the ranks 1 .. 7 (STrainingCampMember::byRank).
    const wchar_t* const s_aszRankTitles[] =
    {
        L"UIIT_STT_TC_FIRST_STUDENT",       // 0xDAAE20
        L"UIIT_STT_TC_STUDENT",             // 0xDAAA2C
        L"UIIT_STT_TC_SECOND_STUDENT",      // 0xDAADE8
        L"UIIT_STT_TC_THIRD_STUDENT",       // 0xDAADB4
        L"UIIT_STT_TC_FIRST_GUARDIAN",      // 0xDAAD7C
        L"UIIT_STT_TC_SECOND_GUARDIAN",     // 0xDAAD44
        L"UIIT_STT_TC_GUARDIAN",            // 0xDAAAC4
    };
    const int RANK_COUNT = sizeof(s_aszRankTitles) / sizeof(s_aszRankTitles[0]);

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

    // The member may graduate: the master's view (above the level) / the member's own (from it on).
    bool CanGraduateAbove(const STrainingCampMember* pMember)
    {
        return (pMember->byValue44 == MEMBER_STUDENT && pMember->byValue59 > STUDENT_GRADUATION_LEVEL)
            || (pMember->byValue44 == MEMBER_ASSISTANT && pMember->byValue59 > ASSISTANT_GRADUATION_LEVEL);
    }
    bool CanGraduateFrom(const STrainingCampMember* pMember)
    {
        return (pMember->byValue44 == MEMBER_STUDENT && pMember->byValue59 >= STUDENT_GRADUATION_LEVEL)
            || (pMember->byValue44 == MEMBER_ASSISTANT && pMember->byValue59 >= ASSISTANT_GRADUATION_LEVEL);
    }
}

// 0x6EA560
CIFApprenticeShipSlot::CIFApprenticeShipSlot()   // : CIFWnd() (0x654520)
    : m_faceModel(NULL)
{
    // The control pointers are set by OnCreate.
    m_pBufRender = new CBufRender();
    m_dwModelId = 0;
    m_pMember = NULL;
    m_bOnline = 0;
}

// 0x6EA920 (scalar deleting 0x6EB570): the face buffer is deleted, the face frame picture taken by
// OnCreate released by name; then the face model and ~CIFWnd.
CIFApprenticeShipSlot::~CIFApprenticeShipSlot()
{
    delete m_pBufRender;
    ReleaseCachedTextureByName(LString(s_szFaceFrame));
}

// 0x6EA820
CIFApprenticeShipSlot* CIFApprenticeShipSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFApprenticeShipSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFApprenticeShipSlot();
}

// 0x6EA530
void CIFApprenticeShipSlot::DestroyObject(CIFApprenticeShipSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFApprenticeShipSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6EA610)
void* CIFApprenticeShipSlot::GetClassMetadataAddress()
{
    return &g_CIFApprenticeShipSlotRuntimeClass;
}

// slot 1 (0x6EA810): the dword at record+0x0C (0xEEAF84).
INT_PTR CIFApprenticeShipSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFApprenticeShipSlotRuntimeClass.pParent;
}

// slot 3 (0x6EA550)
void* CIFApprenticeShipSlot::GetSharedDispatchMetadata()
{
    return &g_CIFApprenticeShipSlotMessageMap;
}

// slot 10 (0x6EB590)
char CIFApprenticeShipSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pBufRender->Create(FACE_TEXTURE_SIZE, FACE_TEXTURE_SIZE);

    m_pName         = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pRank         = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_RANK, true));
    m_pRankIcon     = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_RANK_ICON, true));
    m_pLevelCaption = m_resource.FindValueByKey(CONTROL_LEVEL_CAPTION, true);
    m_pLevel        = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pOfflineMark  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_OFFLINE_MARK, true));

    // The face shows the render buffer, framed by the face picture; hidden until a member is set.
    m_pFace = reinterpret_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_FACE, true));
    m_pFace->SetVisible(0);
    m_pFace->SetTexture(m_pBufRender->m_pTexture);
    m_pFace->m_pSelectedTexture = AcquireCachedTextureByName(LString(s_szFaceFrame));

    m_pActionButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_ACTION, true));
    Clear();
    return 1;
}

// slot 12 (0x6EBB60)
void CIFApprenticeShipSlot::UpdateChildrenAndOrder()
{
    if ( m_bFaceDirty )
        RenderFace();
}

// 0x6EA670 (message 0x801)
int CIFApprenticeShipSlot::OnDeviceLost(int /*wParam*/, int /*lParam*/)
{
    if ( !m_pBufRender->ReleaseResources() )
        if ( !BSAssertDialog(406, s_szSourceFile, "m_pBufRender->Release()") )
            __debugbreak();
    m_resource.FindValueByKey(CONTROL_FACE, true)->ForgetPrimaryTexture();
    if ( m_faceModel.m_pAnim )
        m_faceModel.m_pAnim->ResetResourceAndGeometryBuffers();
    return 1;
}

// 0x6EA620 (message 0x802)
int CIFApprenticeShipSlot::OnDeviceReset(int /*wParam*/, int /*lParam*/)
{
    m_pBufRender->Create(FACE_TEXTURE_SIZE, FACE_TEXTURE_SIZE);
    m_pFace->SetTexture(m_pBufRender->m_pTexture);
    if ( m_faceModel.m_pAnim )
        m_faceModel.m_pAnim->RebuildResourceBuffers();
    m_bFaceDirty = 1;
    return 1;
}

// 0x6EA6F0 (message 0x8077)
int CIFApprenticeShipSlot::OnMessageBoxResult(int nBoxId, int nResult)
{
    CIFMessageBox* pBox = static_cast<CIFMessageBox*>(g_pCGInterface->GetSimpleMsgBox(nBoxId));
    if ( !pBox )
        return 1;
    switch ( pBox->GetParam("type") )
    {
    case BOX_FORCE_GRADUATION:
        if ( nResult == RESULT_OK )
            g_InterfaceNetSender.SendTrainingCampForceGraduation(&m_pMember->strName);
        break;
    case BOX_BAN:
        if ( nResult == RESULT_OK )
            g_InterfaceNetSender.SendTrainingCampBan(&m_pMember->strName);
        break;
    case BOX_LEAVE:
        if ( nResult == RESULT_OK )
            g_InterfaceNetSender.SendTrainingCampLeave();
        break;
    case BOX_GRADUATION:
        if ( nResult == RESULT_OK )
            g_InterfaceNetSender.SendTrainingCampGraduate(0);
        break;
    default:
        break;
    }
    g_pCGInterface->CloseSimpleMsgBox(nBoxId);
    return 1;
}

// 0x6EB0F0 (control 18)
void CIFApprenticeShipSlot::OnClickAction()
{
    if ( !HasTrainingCamp() || !m_pMember )
        return;

    const wchar_t* pszTextKey = NULL;
    DWORD dwBoxType = 0;
    bool bFormatName = false;
    if ( IsLocalCampMaster() )
    {
        // The master graduates the member by force (once he may graduate) or bans him.
        bFormatName = true;
        if ( CanGraduateAbove(m_pMember) )
        {
            pszTextKey = L"UIIT_MSG_TC_GRADUATION_COMPULSION";
            dwBoxType  = BOX_FORCE_GRADUATION;
        }
        else
        {
            pszTextKey = L"UIIT_STT_TC_BAN_TRAININGCAMP";
            dwBoxType  = BOX_BAN;
        }
    }
    else
    {
        // The member's own row: graduate (a student through the judge window) or leave the camp.
        if ( !(m_pMember->strName == g_pLocalPlayer->GetCharName()) )   // 0x4E9530
            return;
        if ( m_pMember->byValue44 == MEMBER_STUDENT && m_pMember->byValue59 >= STUDENT_GRADUATION_LEVEL )
        {
            g_pCGInterface->ShowApprenticeshipJudge(1);
            return;
        }
        if ( m_pMember->byValue44 == MEMBER_ASSISTANT && m_pMember->byValue59 >= ASSISTANT_GRADUATION_LEVEL )
        {
            pszTextKey = L"UIIT_STT_TC_GRADUATION";
            dwBoxType  = BOX_GRADUATION;
        }
        else
        {
            pszTextKey = L"UIIT_STT_TC_OUT_TRAININGCAMP";
            dwBoxType  = BOX_LEAVE;
        }
    }

    LWString strText;
    if ( bFormatName )
        FormatWString(&strText, Text(pszTextKey), m_pMember->strName.c_str());
    else
        strText = Text(pszTextKey);
    CIFMessageBox* pBox = g_pCGInterface->CreateSimpleMsgBox(this, strText, LWString(L"UIIT_STT_CONFIRM_BOX"),
                                                             1, NULL);
    pBox->SetLayoutValue1(1);
    pBox->SetLayoutValue2(1);
    pBox->SetParam("type", dwBoxType);
}

// 0x6EAB30
void CIFApprenticeShipSlot::SetMember(STrainingCampMember* pMember)
{
    m_pMember = pMember;
    if ( pMember->dwValue08 != m_dwModelId )
    {
        LoadFaceModel(pMember->dwValue08);
        m_dwModelId = pMember->dwValue08;
    }

    // Offline: the "no face" picture over the face; online: none.
    if ( pMember->byValue74 == STATUS_OFFLINE )
    {
        if ( !(m_pOfflineMark->m_primaryTextureName == s_szNoFace) )
        {
            m_pOfflineMark->SetPrimaryTextureName(LString(s_szNoFace), 0, 0);
            m_bOnline = 0;
        }
    }
    else
    {
        m_pOfflineMark->SetPrimaryTextureName(LString(""), 0, 0);
        m_bOnline = 1;
    }

    char szRankIcon[256];
    _snprintf_s(szRankIcon, sizeof(szRankIcon), _TRUNCATE, s_szRankIcon, pMember->byRank);
    m_pRankIcon->SetPrimaryTextureName(LString(szRankIcon), 0, 0);
    m_pRankIcon->SetVisible(1);
    m_pName->SetVisible(1);
    m_pName->FontTexture().SetAllColorSlots(COLOR_WHITE);

    // The face shows the slot's own render buffer, except in the local player's row below (the original
    // leaves the player mini info's face in a row that shows another member later).
    m_pFace->SetTexture(m_pBufRender->m_pTexture);

    // The action button: the master bans / graduates every member, a member leaves / graduates himself.
    if ( IsLocalCampMaster() )
    {
        m_pActionButton->SetText(Text(CanGraduateAbove(pMember) ? L"UIIT_CTL_TC_GRADUATION"
                                                                : L"UIIT_CTL_BAN_PARTY"));
        m_pActionButton->FontTexture().SetAllColorSlots(COLOR_BUTTON);
        m_pActionButton->SetVisible(1);
    }
    else if ( HasTrainingCamp() && pMember->strName == g_pLocalPlayer->GetCharName() )
    {
        m_pActionButton->SetText(Text(CanGraduateFrom(pMember) ? L"UIIT_CTL_TC_GRADUATION"
                                                               : L"UIIT_CTL_LEAVE_PARTY"));
        m_pActionButton->FontTexture().SetAllColorSlots(COLOR_BUTTON);
        m_pActionButton->SetVisible(1);
        // The local player's own row shows the face of his player mini info.
        m_pFace->SetTexture(static_cast<CIFPlayerMiniInfo*>(
            g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO))->GetFaceRender()->m_pTexture);
    }
    else
    {
        m_pActionButton->SetVisible(0);
    }

    m_pLevel->SetTextFormatted(L"%d(%d)", pMember->byValue58, pMember->byValue59);
    m_pName->SetLayoutValue1(0);
    m_pName->SetTextFormatted(L"%s", pMember->strName.c_str());
    m_pLevelCaption->SetVisible(1);
    m_pLevel->SetVisible(1);
    m_pFace->SetVisible(1);
    if ( pMember->byRank >= 1 && pMember->byRank <= RANK_COUNT )
    {
        m_pRank->FontTexture().SetAllColorSlots(COLOR_WHITE);
        m_pRank->SetText(Text(s_aszRankTitles[pMember->byRank - 1]));
        m_pRank->SetVisible(1);
    }
}

// 0x6EAA10
void CIFApprenticeShipSlot::Clear()
{
    m_pMember = NULL;
    m_pName->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_pRank->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_pActionButton->FontTexture().SetAllColorSlots(COLOR_DISABLED);
    m_pRankIcon->SetVisible(0);
    m_pName->SetLayoutValue1(1);
    m_pName->SetVisible(0);
    m_pRank->SetVisible(0);
    m_pLevelCaption->SetVisible(0);
    m_pLevel->SetVisible(0);
    m_pActionButton->SetVisible(0);
    m_pFace->SetVisible(0);
    m_pOfflineMark->SetPrimaryTextureName(LString(""), 0, 0);
}

// 0x6EA890
void CIFApprenticeShipSlot::LoadFaceModel(DWORD dwRefObjId)
{
    if ( !dwRefObjId )
        return;
    m_faceModel.ResetAnimationResource();
    m_faceModel.LoadCharacterAnimationResource(dwRefObjId, 1);
    m_faceModel.PlayDefaultAnimation(FACE_ANIMATION, 0, 0, 0, 1.0f, 1.0f);
    D3DXVECTOR3 vOrigin(0.0f, 0.0f, 0.0f);
    m_faceModel.SetModelPosition(&vOrigin);
    m_faceModel.SetModelYaw(FACE_MODEL_YAW);
    SetFaceDirty();
}

// 0x6EB740
void CIFApprenticeShipSlot::RenderFace()
{
    m_bFaceDirty = 0;
    ICompoundObj* pModel = m_faceModel.m_pAnim;
    if ( !pModel )
        return;
    if ( !pModel->AreAllGeometryBuffersReady() )
    {
        // Try again on the next update.
        m_bFaceDirty = 1;
        return;
    }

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

    pModel->Update(FACE_UPDATE_TIME, 1, 0.0f);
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
