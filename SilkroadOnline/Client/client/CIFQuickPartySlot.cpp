#include "CIFQuickPartySlot.h"
#include "CIFStatic.h"
#include "CIFGauge.h"
#include "CIFSelectableArea.h"
#include "CBufRender.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFPlayerMiniInfo.h"                   // the warning blink clock (window 11)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CICharactor.h"                        // g_CICharactorRuntimeClass, CollectAttachedEffectInfos
#include "CIGIDObject.h"                        // GetGidObjectByName / GetGidByName
#include "CCharacterDependentData.h"            // g_charDependentData, GetKindredIconPath
#include "SPartyInfo.h"
#include "SPartyMember.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/MasteryData.h"                   // CMasteryData / SMasteryRecord
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CGame.h"                              // g_Game (the HP / MP warning options)
#include "CGlobalObj.h"                         // g_GlobalObj
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CRStateMgr.h"                         // g_RStateMgr
#include "IObjRenderer.h"
#include "SGFXCamera.h"
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <d3d9.h>                               // D3DLIGHT9
#include <string.h>                             // memset, memcpy
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAE10: "CIFQuickPartySlot", sizeof 0x584, base CIFWnd (deleter 0x6D7D80, factory 0x6D8290).
SGWndRuntimeClass g_CIFQuickPartySlotRuntimeClass("CIFQuickPartySlot", CIFQuickPartySlot::CreateObject,
                                                  CIFQuickPartySlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                  sizeof(CIFQuickPartySlot), 0);

// 0xDA9314: the CIFQuickPartySlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFQuickPartySlot, CIFWnd)
    MSGMAP_ENTRY(0x809, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFQuickPartySlot::OnMessage809)    // 0x6D7F60
    MSGMAP_ENTRY(0x801, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFQuickPartySlot::OnDeviceLost)    // 0x6D7E60
    MSGMAP_ENTRY(0x802, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFQuickPartySlot::OnDeviceReset)   // 0x6D7ED0
END_MSGMAP()

namespace
{
    const char* const s_szLayout    = "resinfo\\ifquickpartyslot.txt";
    const char* const s_szFaceFrame = "interface\\quickparty\\qpt_face.ddj";
    const char* const s_szSourceFile = "IFQuickPartySlot.cpp";
    const char* const s_szOpenSound  = "prim\\snd\\ui\\uiwinopen.wav";
    const char* const s_szCloseSound = "prim\\snd\\ui\\uiwinclose.wav";
    const char* const s_szHeadBone   = "Bip01 Head";

    // The distance overlay pictures of the levels 1 .. 5.
    const char* const s_aszDistancePictures[CIFQuickPartySlot::DISTANCE_LEVEL_MAX] =
    {
        "interface\\quickparty\\qpt_face_faraway_60.ddj",
        "interface\\quickparty\\qpt_face_faraway_70.ddj",
        "interface\\quickparty\\qpt_face_faraway_80.ddj",
        "interface\\quickparty\\qpt_face_faraway_90.ddj",
        "interface\\quickparty\\qpt_face_faraway_100.ddj",
    };

    const int   WND_PLAYER_MINI_INFO = 11;          // CGInterface child: CIFPlayerMiniInfo
    const DWORD STYLE_TOOLTIP_HOVER  = 0x80;
    const BOOL  KINDRED_ICON_SMALL   = 1;           // GetKindredIconPath option
    const float GAUGE_EASE_SPEED     = 0.1f;
    const float WARNING_RATIO        = 0.3f;        // the warnings blink below 30 %
    const float EMPTY_HEALTH_RATIO   = 0.2f;        // a member without health data
    const int   FACE_ANIMATION       = 60;          // the idle animation of the face model
    const float FACE_MODEL_YAW       = 0.1f;
    const int   FACE_UPDATE_TIME     = 50;          // ms the face model advances per redraw
    const DWORD BUFF_REFRESH_TIME    = 1000;        // ms
    const int   BUFF_ROWS            = 1;
    const int   STATE_ROWS           = 1;
    const int   BUFF_COLUMNS         = 6;
    const int   BUFF_CELL_SIZE       = 15;
    const int   BUFF_ICON_SIZE       = 12;

    // The mastery icons sit below the face (x, y, cx, cy).
    const RECT  s_rcMastery1 = { -3, 39, 17, 17 };
    const RECT  s_rcMastery2 = { 15, 39, 17, 17 };

    // A float render-state value as the DWORD the device takes.
    DWORD FloatBits(float fValue)
    {
        DWORD dwBits;
        memcpy(&dwBits, &fValue, sizeof(dwBits));
        return dwBits;
    }

    // The fill of a gauge from a value and its maximum (signed, as the member record holds them).
    float Ratio(int nValue, int nMax)
    {
        return (float)((double)nValue / (double)nMax);
    }

    // A UI sound at the local player.
    void PlayUISound(const char* pszFile)
    {
        Vector3 vPos;
        vPos.x = g_pLocalPlayer->m_vWorldPos.x;
        vPos.y = g_pLocalPlayer->m_vWorldPos.y;
        vPos.z = g_pLocalPlayer->m_vWorldPos.z;
        g_pSoundBody->PlayOneShotSound(LString(pszFile), &vPos, 1.0f);   // slot 12
    }
}

// 0x6D8160
CIFQuickPartySlot::CIFQuickPartySlot()   // : CIFWnd() (0x654520)
    : m_faceModel(NULL)
{
    // The control pointers are set by OnCreate.
    m_nSlotNumber = -1;
    m_dwModelId = 0;
    m_dwPlayerId = 0;
    m_pBuffViewer = NULL;
    m_pBufRender = new CBufRender();
    m_bSelected = 0;
    m_bHPWarning = 0;
    m_bMPWarning = 0;
    m_bDead = 0;
    m_byDistanceLevel = 0;
    m_nPartySlotIndex = -1;
}

// 0x6D8300 (scalar deleting 0x6D8870, CTextBoard thunk 0x6D8270): the face buffer is deleted, the
// face frame picture taken by OnCreate released by name; then the face model, the name and ~CIFWnd.
CIFQuickPartySlot::~CIFQuickPartySlot()
{
    delete m_pBufRender;
    ReleaseCachedTextureByName(LString(s_szFaceFrame));
}

// 0x6D8290
CIFQuickPartySlot* CIFQuickPartySlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFQuickPartySlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFQuickPartySlot();
}

// 0x6D7D80
void CIFQuickPartySlot::DestroyObject(CIFQuickPartySlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFQuickPartySlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6D8260)
void* CIFQuickPartySlot::GetClassMetadataAddress()
{
    return &g_CIFQuickPartySlotRuntimeClass;
}

// slot 1 (0x6D8280): the dword at record+0x0C (0xEEAE1C).
INT_PTR CIFQuickPartySlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFQuickPartySlotRuntimeClass.pParent;
}

// slot 3 (0x6D7DA0)
void* CIFQuickPartySlot::GetSharedDispatchMetadata()
{
    return &g_CIFQuickPartySlotMessageMap;
}

// slot 10 (0x6D8890)
char CIFQuickPartySlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // The face shows the render buffer, framed by the face picture.
    m_pBufRender->Create(FACE_TEXTURE_SIZE, FACE_TEXTURE_SIZE);
    m_pFace = reinterpret_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_FACE, true));
    m_pFace->SetTexture(m_pBufRender->m_pTexture);
    m_pFace->m_pSelectedTexture = AcquireCachedTextureByName(LString(s_szFaceFrame));

    m_pDistanceMark = m_resource.FindValueByKey(CONTROL_DISTANCE, true);
    m_pHPGauge      = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_HP, true));
    m_pMPGauge      = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_MP, true));
    m_pName         = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pLeaderMark   = m_resource.FindValueByKey(CONTROL_LEADER, true);
    m_pBuffViewer   = static_cast<CIFBuffViewer*>(m_resource.FindValueByKey(CONTROL_BUFFS, true));
    m_pSelectedFrame = m_resource.FindValueByKey(CONTROL_SELECTED, true);
    m_pSelectedFrame->SetVisible(0);

    // The two mastery icons (tooltips on hover), hidden until a member is set.
    m_pMastery1 = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &s_rcMastery1,
                                                           CONTROL_MASTERY1, 0));
    m_pMastery1->AddStyle(STYLE_TOOLTIP_HOVER);
    m_pMastery1->SetVisible(0);
    m_pMastery2 = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &s_rcMastery2,
                                                           CONTROL_MASTERY2, 0));
    m_pMastery2->AddStyle(STYLE_TOOLTIP_HOVER);
    m_pMastery2->SetVisible(0);

    m_pHPWarning = m_resource.FindValueByKey(CONTROL_HP_WARNING, true);
    m_pMPWarning = m_resource.FindValueByKey(CONTROL_MP_WARNING, true);
    m_pHPGauge->m_fEaseSpeed = GAUGE_EASE_SPEED;
    m_pMPGauge->m_fEaseSpeed = GAUGE_EASE_SPEED;
    SetDistanceLevel(0);
    return 1;
}

// slot 5 (0x6D8B20)
void CIFQuickPartySlot::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_BUFFS )
        return;
    CIGIDObject* pObject = CIGIDObject::GetGidObjectByName(m_strName);
    if ( pObject && pObject->IsKindOf(&g_CICharactorRuntimeClass) )
    {
        CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
        CIFBuffViewer::EffectVector vecEffects;
        pCharacter->CollectAttachedEffectInfos(&vecEffects);
        m_pBuffViewer->SynchronizeBuffs(&vecEffects, pCharacter->m_dwAbnormalMask, NULL);
    }
    else
    {
        m_pBuffViewer->ClearBuffViewerEntries();
    }
}

// slot 12 (0x6D90E0)
void CIFQuickPartySlot::UpdateChildrenAndOrder()
{
    if ( m_bFaceDirty )
        RenderFace();

    // The player mini info's warning blink clock: every warning blinks in step with it.
    CIFPlayerMiniInfo* pMiniInfo =
        static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO));
    if ( !pMiniInfo )
        return;

    // A warning starts blinking (in step with the player mini info) when its value drops below 30 %.
    if ( m_pHPGauge->m_fTarget >= WARNING_RATIO || m_bDead )
    {
        m_bHPWarning = 0;
        m_pHPWarning->StopAnimationTimers();
    }
    else
    {
        if ( !m_bHPWarning )
            m_bHPWarning = 1;
        m_pHPWarning->SeekAnimationTime(pMiniInfo->m_dwBlinkTime);
    }
    if ( m_pMPGauge->m_fTarget >= WARNING_RATIO || m_bDead )
    {
        m_bMPWarning = 0;
        m_pMPWarning->StopAnimationTimers();
    }
    else
    {
        if ( !m_bMPWarning )
            m_bMPWarning = 1;
        m_pMPWarning->SeekAnimationTime(pMiniInfo->m_dwBlinkTime);
    }

    // Out of range: no warnings. Otherwise a blinking warning is shown when its option is on.
    if ( m_byDistanceLevel == DISTANCE_LEVEL_MAX )
    {
        m_pHPWarning->SetVisible(0);
        m_pMPWarning->SetVisible(0);
        return;
    }
    if ( m_bHPWarning )
        m_pHPWarning->SetVisible(g_Game.m_gameOptions.byOption12);
    if ( m_bMPWarning && m_byDistanceLevel != DISTANCE_LEVEL_MAX )
        m_pMPWarning->SetVisible(g_Game.m_gameOptions.byOption13);
}

// slot 28 (0x6D8420)
char CIFQuickPartySlot::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int nDepth)
{
    PlayUISound(s_szCloseSound);
    return GetParent()->DefaultReject(pSource, (INT_PTR)this, nDepth + 1);
}

// slot 30 (0x6D8500)
int CIFQuickPartySlot::StubReturnZero30(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    LWString strName;
    m_pName->FontTexture().GetText(&strName);
    const DWORD dwGid = CIGIDObject::GetGidByName(strName);
    if ( dwGid )
        g_pCGInterface->SendSelectTargetPacket(dwGid);
    PlayUISound(s_szOpenSound);
    return 1;
}

// 0x6D7F60 (message 0x809)
int CIFQuickPartySlot::OnMessage809(int /*wParam*/, int /*lParam*/)
{
    return 1;
}

// 0x6D7E60 (message 0x801)
int CIFQuickPartySlot::OnDeviceLost(int /*wParam*/, int /*lParam*/)
{
    if ( !m_pBufRender->ReleaseResources() )
        if ( !BSAssertDialog(410, s_szSourceFile, "m_pBufRender->Release()") )
            __debugbreak();
    m_resource.FindValueByKey(CONTROL_FACE, true)->ForgetPrimaryTexture();
    if ( m_faceModel.m_pAnim )
        m_faceModel.m_pAnim->ResetResourceAndGeometryBuffers();
    return 1;
}

// 0x6D7ED0 (message 0x802)
int CIFQuickPartySlot::OnDeviceReset(int /*wParam*/, int /*lParam*/)
{
    m_pBufRender->Create(FACE_TEXTURE_SIZE, FACE_TEXTURE_SIZE);
    m_pFace->SetTexture(m_pBufRender->m_pTexture);
    if ( m_faceModel.m_pAnim )
        m_faceModel.m_pAnim->RebuildResourceBuffers();
    m_bFaceDirty = 1;
    return 1;
}

// 0x6D9250
void CIFQuickPartySlot::SetMember(int nPartySlotIndex, BYTE bShowBuffs)
{
    m_nPartySlotIndex = nPartySlotIndex;
    SPartyMember* pMember = g_charDependentData.FindPartyPlayerByIndex(nPartySlotIndex);
    SCharacterRecord* pRecord = g_GlobalDataManager.GetCharacterData(pMember->dwModelId);
    m_resource.FindValueByKey(CONTROL_KINDRED, true)->SetPrimaryTextureName(
        GetKindredIconPath(pRecord->byCountry, KINDRED_ICON_SMALL), 0, 0);
    m_pName->SetText(pMember->strName.c_str());

    // HP: a living member without health data shows 20 %. Both fills jump to the new value.
    float fHealth;
    if ( pMember->bDead || pMember->nHealth )
        fHealth = Ratio(pMember->nHealth, pMember->nMaxHealth);
    else
        fHealth = EMPTY_HEALTH_RATIO;
    m_pHPGauge->m_fTarget  = fHealth;
    m_pHPGauge->m_fCurrent = fHealth;
    m_pMPGauge->m_fTarget  = Ratio(pMember->nMana, pMember->nMaxMana);
    m_pMPGauge->m_fCurrent = Ratio(pMember->nMana, pMember->nMaxMana);

    m_dwPlayerId = pMember->dwPlayerId;
    m_strName.assign(pMember->strName, 0, LWString::npos);
    if ( pMember->dwModelId != m_dwModelId )
    {
        LoadFaceModel(pMember->dwModelId);
        m_dwModelId = pMember->dwModelId;
    }

    // The mastery icons. SPartyMember::dwState1 / dwState2 hold the member's two masteries.
    CMasteryData* pMastery1 = g_GlobalDataManager.FindMasteryData(pMember->dwState1);
    CMasteryData* pMastery2 = g_GlobalDataManager.FindMasteryData(pMember->dwState2);
    if ( pMastery1 )
    {
        m_pMastery1->SetPrimaryTextureName(pMastery1->GetData()->strIcon, 0, 0);
        m_pMastery1->SetTooltipText(g_TextStringManager.GetText(pMastery1->GetData()->strNameCode));
        m_pMastery1->SetVisible(1);
    }
    else
    {
        m_pMastery1->SetVisible(0);   // the original hides the second icon here
    }
    BYTE bShowMastery2 = 0;
    if ( pMastery2 )
    {
        m_pMastery2->SetPrimaryTextureName(pMastery2->GetData()->strIcon, 0, 0);
        m_pMastery2->SetTooltipText(g_TextStringManager.GetText(pMastery2->GetData()->strNameCode));
        bShowMastery2 = 1;
    }
    m_pMastery2->SetVisible(bShowMastery2);

    if ( bShowBuffs )
    {
        // The buffs of a member in sight, refreshed every second.
        CIGIDObject* pObject = CIGIDObject::GetGidObjectByName(pMember->strName);
        if ( pObject && pObject->IsKindOf(&g_CICharactorRuntimeClass) )
        {
            CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
            CIFBuffViewer::EffectVector vecEffects;
            pCharacter->CollectAttachedEffectInfos(&vecEffects);
            ShowBuffs(&vecEffects, pCharacter->m_dwAbnormalMask);
            AddTimer(TIMER_BUFFS, BUFF_REFRESH_TIME);
        }
    }
    else
    {
        m_pBuffViewer->ClearBuffViewerEntries();
        KillTimer(TIMER_BUFFS);
    }
}

// 0x6D8630
void CIFQuickPartySlot::Clear()
{
    m_pName->SetText(L"");
    m_pHPGauge->m_fTarget  = 0.0f;
    m_pMPGauge->m_fTarget  = 0.0f;
    m_pHPGauge->m_fCurrent = 0.0f;
    m_pMPGauge->m_fCurrent = 0.0f;
    m_dwPlayerId = 0;
    m_strName.assign(L"", (size_t)0);
    m_dwModelId = 0;
    m_pMastery1->SetVisible(0);   // the original hides the second icon twice
    m_pMastery2->SetVisible(0);
}

// 0x6D7DB0
void CIFQuickPartySlot::RefreshVitals()
{
    SPartyMember* pMember = g_charDependentData.FindPartyPlayerByIndex(m_nPartySlotIndex);
    m_bDead = pMember->bDead;
    m_pHPGauge->m_fTarget = Ratio(pMember->nHealth, pMember->nMaxHealth);
    m_pMPGauge->m_fTarget = Ratio(pMember->nMana, pMember->nMaxMana);
    m_pLeaderMark->SetVisible(g_charDependentData.GetParty()->dwLeaderId == m_dwPlayerId);
}

// 0x6D86E0
void CIFQuickPartySlot::SetDistanceLevel(BYTE byLevel)
{
    m_byDistanceLevel = byLevel;
    if ( byLevel > DISTANCE_LEVEL_MAX )
        return;
    if ( byLevel == 0 )
    {
        // In range: the overlay picture is dropped (when there is one).
        if ( !m_pDistanceMark->m_primaryTextureName.empty() )
            m_pDistanceMark->SetPrimaryTextureName(LString(""), 0, 0);
        return;
    }
    const char* pszPicture = s_aszDistancePictures[byLevel - 1];
    if ( !(m_pDistanceMark->m_primaryTextureName == pszPicture) )
        m_pDistanceMark->SetPrimaryTextureName(LString(pszPicture), 0, 0);
}

// 0x6D7F70
void CIFQuickPartySlot::SetSelected(BYTE bSelected)
{
    m_bSelected = bSelected;
    m_pSelectedFrame->SetVisible(bSelected);
}

// 0x6D80D0
void CIFQuickPartySlot::LoadFaceModel(DWORD dwRefObjId)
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

// 0x6D8BF0
void CIFQuickPartySlot::RenderFace()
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

// 0x6D9010
void CIFQuickPartySlot::ShowBuffs(const CIFBuffViewer::EffectVector* pEffects, DWORD dwStateMask)
{
    m_pBuffViewer->ClearBuffViewerEntries();
    m_pBuffViewer->SetRowLimits(BUFF_ROWS, STATE_ROWS);
    m_pBuffViewer->SetColumnCount(BUFF_COLUMNS);
    m_pBuffViewer->SetSlotSpacing(BUFF_CELL_SIZE, BUFF_CELL_SIZE);
    m_pBuffViewer->SetSlotSize(BUFF_ICON_SIZE, BUFF_ICON_SIZE);
    for ( CIFBuffViewer::EffectVector::const_iterator it = pEffects->begin(); it != pEffects->end(); ++it )
        m_pBuffViewer->AddSkillBuff(&*it, 0);
    // Every set abnormal-state bit, lowest first.
    DWORD dwBit = 1;
    for ( int i = 0; i < 32; ++i, dwBit <<= 1 )
    {
        if ( dwBit & dwStateMask )
            m_pBuffViewer->AddAbnormalState(dwBit, 0, NULL);
    }
    m_pBuffViewer->ArrangeBuffSlots();
}
