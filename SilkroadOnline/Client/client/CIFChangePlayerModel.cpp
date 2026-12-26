#include "CIFChangePlayerModel.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CIFSliderCtrl.h"
#include "CIFDragableArea.h"                    // g_CIFDragableAreaRuntimeClass
#include "CIFMainPopup.h"                       // GetEquipment
#include "CIFEquipment.h"                       // GetAvatarSlotItem
#include "CSOItem.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "TypeID.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGFXMainFrame.h"                      // g_pMainFrame (the font)
#include "CD3DApplication.h"                    // g_fBackBufferWidth / g_fBackBufferHeight
#include "IObjRenderer.h"
#include "CGlobalObj.h"                         // g_GlobalObj: the renderer, the frame matrices
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CRStateMgr.h"                         // g_RStateMgr
#include "SGFXCamera.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime / g_fElapsedTime
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <math.h>                               // sqrtf

// --- runtime-class record ---
// 0x00EEC788 (registered at 0xD734B0): "CIFChangePlayerModel", sizeof 0xA84, base CIFFrame.
SGWndRuntimeClass g_CIFChangePlayerModelRuntimeClass("CIFChangePlayerModel", CIFChangePlayerModel::CreateObject,
                                                     CIFChangePlayerModel::DestroyObject, &g_CIFFrameRuntimeClass,
                                                     sizeof(CIFChangePlayerModel), 0);

// 0xDCD86C: the CIFChangePlayerModel message map (data; its entries are built by the dynamic initializer).
BEGIN_MSGMAP(CIFChangePlayerModel, CIFWnd)
    MSGMAP_ENTRY(0x809, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFChangePlayerModel::OnMessage809)             // 0x7EDDE0
    MSGMAP_ENTRY(0x1, 0x0, 17, 17, MSGSIG_V, CIFChangePlayerModel::OnApplyClicked)                         // 0x7EDCF0
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V, CIFChangePlayerModel::OnCloseClicked)                         // 0x7EDD30
    MSGMAP_ENTRY(0x1, 0x0, 31, 31, MSGSIG_V, CIFChangePlayerModel::OnSelectType1)                          // 0x7EDEF0
    MSGMAP_ENTRY(0x1, 0x0, 32, 32, MSGSIG_V, CIFChangePlayerModel::OnSelectType0)                          // 0x7EDF10
    MSGMAP_ENTRY(0x1, 0x0, 41, 41, MSGSIG_V, CIFChangePlayerModel::RotatePreviewLeft)                      // 0x7EDD40
    MSGMAP_ENTRY(0x1, 0x0, 42, 42, MSGSIG_V, CIFChangePlayerModel::ResetPreviewRotation)                   // 0x7EDD80
    MSGMAP_ENTRY(0x1, 0x0, 43, 43, MSGSIG_V, CIFChangePlayerModel::RotatePreviewRight)                     // 0x7EDDA0
    MSGMAP_ENTRY(0x2, 0x806B, 33, 33, MSGSIG_V_MESSAGE_HWND, CIFChangePlayerModel::OnPlayerModelChanged)   // 0x7EE620
    MSGMAP_ENTRY(0x2, 0x806B, 34, 34, MSGSIG_V_MESSAGE_HWND, CIFChangePlayerModel::OnBodyScaleChanged)     // 0x7EE3F0
    MSGMAP_ENTRY(0x2, 0x806B, 35, 35, MSGSIG_V_MESSAGE_HWND, CIFChangePlayerModel::OnHeightChanged)        // 0x7EE410
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifchangeplayermodel.txt";
    const char* const s_szSourceFile  = "D:\\vss-od\\Silkroad\\Client\\client\\IFChangePlayerModel.cpp";
    const char* const s_szSliderThumb = "interface\\ifcommon\\com_scroll_button.ddj";
    const char* const s_szSliderInc   = "interface\\ifcommon\\com_right_bigarrow.ddj";
    const char* const s_szSliderDec   = "interface\\ifcommon\\com_left_bigarrow.ddj";

    // The title line and the drag area over the frame's head.
    const int   HEADER_LEFT          = 10;
    const int   TITLE_TOP            = 12;
    const int   TITLE_HEIGHT         = 12;
    const int   HEADER_RIGHT_MARGIN  = 21;
    const int   DRAG_AREA_HEIGHT     = 34;

    const int   SLIDER_TRACK_LENGTH  = 84;
    const int   APPEARANCE_MAX       = 4;      // both nibble sliders: 0 .. 4
    const float ROTATE_RAD_PER_MS    = 0.0015f;
    const int   POS_INFO_VALUE       = 3;      // CIFSliderCtrl's notification: pInfo[3] the value

    // CICUser::GetEquipmentItem slots: 0..5 the armour (only for the own model type), 6 and 7 the
    // weapons (always), 8 (only for the own model type).
    const int   EQUIP_SLOT_LAST      = 8;
    const int   EQUIP_SLOT_WEAPON    = 6;
    const int   AVATAR_SLOT_COUNT    = 5;

    // The preview camera.
    const float CAMERA_LOOK_AT_Y     = 9.0f;
    const float CAMERA_DISTANCE      = 40.0f;
    const float CAMERA_FOV_DEGREES   = 30.0f;

    // The usable models of the countries (SObjectDefinition::byCountry).
    const BYTE  COUNTRY_CHINA        = 0;
    const BYTE  COUNTRY_EUROPE       = 1;

    // The gender of the local player's character record (0 / 1, the model type).
    DWORD LocalModelType()
    {
        return g_pLocalPlayer->m_pCharRecord->dwExt1C4;
    }
}

// 0x7EE650
CIFChangePlayerModel::CIFChangePlayerModel()   // : CIFFrame() (0x8151E0)
    : m_preview(NULL)
    , m_byAppearance(0)
    , m_fYaw(0.0f)
    , m_nInventorySlot(-1)
    , m_pPreview(NULL)
    , m_nModelIndex(0)
    , m_dwModelId((DWORD)-1)
    , m_byModelType(0)
{
    m_scaleBlend.Restart(1.0f);
    m_heightBlend.Restart(2.0f);
}

// 0x7EE2C0 (scalar deleting 0x7EE430): the model lists, the blends, the preview (~CCObjCharacter
// 0xA615F0), then ~CIFFrame (0x815210). (The original first sets m_nInventorySlot to -1.)
CIFChangePlayerModel::~CIFChangePlayerModel()
{
}

// 0x7EE790
CIFChangePlayerModel* CIFChangePlayerModel::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChangePlayerModel));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChangePlayerModel();
}

// 0x7EDB70
void CIFChangePlayerModel::DestroyObject(CIFChangePlayerModel* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChangePlayerModel();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7EE360)
void* CIFChangePlayerModel::GetClassMetadataAddress()
{
    return &g_CIFChangePlayerModelRuntimeClass;
}

// slot 1 (0x7EE380): the dword at record+0x0C (0xEEC794).
INT_PTR CIFChangePlayerModel::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFChangePlayerModelRuntimeClass.pParent;
}

// slot 3 (0x7EDBA0)
void* CIFChangePlayerModel::GetSharedDispatchMetadata()
{
    return &g_CIFChangePlayerModelMessageMap;
}

// slot 10 (0x7EECA0)
char CIFChangePlayerModel::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // The title line and the drag area over the frame's head (x, y, cx, cy).
    const RECT rcNoMargins = { 0, 0, 0, 0 };
    RECT rcWindow;
    GetRect(&rcWindow);
    RECT rc = { HEADER_LEFT, TITLE_TOP, rcWindow.right - HEADER_RIGHT_MARGIN, TITLE_HEIGHT };
    m_pTitle = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc, CONTROL_TITLE, 0));
    m_pTitle->SetClientMargins(&rcNoMargins);
    m_pTitle->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(0);
    m_pTitle->SetText(g_TextStringManager.GetText(L"UIIT_PAG_CHAR_SKIN_CHANGE")->c_str());
    rc.top    = 0;
    rc.bottom = DRAG_AREA_HEIGHT;
    m_pDragArea = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFDragableAreaRuntimeClass, &rc,
                                                        CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetClientMargins(&rcNoMargins);
    m_pDragArea->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    m_pDragArea->SetLayoutValue1(1);
    m_pDragArea->SetLayoutValue2(0);

    m_pName            = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pApplyButton     = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_APPLY, true));
    m_pControl18       = m_resource.FindValueByKey(CONTROL_18, true);
    m_pControl31       = m_resource.FindValueByKey(CONTROL_31, true);
    m_pControl32       = m_resource.FindValueByKey(CONTROL_32, true);
    m_pModelSlider     = static_cast<CIFSliderCtrl*>(m_resource.FindValueByKey(CONTROL_MODEL, true));
    m_pBodyScaleSlider = static_cast<CIFSliderCtrl*>(m_resource.FindValueByKey(CONTROL_BODY_SCALE, true));
    m_pHeightSlider    = static_cast<CIFSliderCtrl*>(m_resource.FindValueByKey(CONTROL_HEIGHT, true));
    m_pRotateButton41  = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_ROTATE_41, true));
    m_pRotateButton43  = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_ROTATE_43, true));
    m_pControl42       = m_resource.FindValueByKey(CONTROL_42, true);
    m_pPreview         = m_resource.FindValueByKey(CONTROL_PREVIEW, true);

    LoadPlayerModels();
    m_pName->SetText(g_pLocalPlayer->GetCharName().c_str());
    m_byAppearance = g_pLocalPlayer->m_byBodyShape;

    m_pModelSlider->CreateTrackImages(LString(s_szSliderDec), LString(s_szSliderInc), LString(s_szSliderThumb));
    m_pBodyScaleSlider->CreateTrackImages(LString(s_szSliderDec), LString(s_szSliderInc), LString(s_szSliderThumb));
    m_pHeightSlider->CreateTrackImages(LString(s_szSliderDec), LString(s_szSliderInc), LString(s_szSliderThumb));
    m_pModelSlider->SetTrackLength(SLIDER_TRACK_LENGTH);
    m_pBodyScaleSlider->SetTrackLength(SLIDER_TRACK_LENGTH);
    m_pHeightSlider->SetTrackLength(SLIDER_TRACK_LENGTH);
    m_pRotateButton41->AddButtonFlags(CIFButton::BUTTON_FLAG_REPEAT);
    m_pRotateButton43->AddButtonFlags(CIFButton::BUTTON_FLAG_REPEAT);

    // A grey directional light along +z.
    ZeroMemory(&m_light, sizeof(m_light));
    m_light.Type = D3DLIGHT_DIRECTIONAL;
    m_light.Diffuse.r = m_light.Diffuse.g = m_light.Diffuse.b = 0.7f;
    m_light.Specular.r = m_light.Specular.g = m_light.Specular.b = 1.0f;
    m_light.Ambient.r = m_light.Ambient.g = m_light.Ambient.b = 0.3f;
    const float fLength = sqrtf(0.0f * 0.0f + 0.0f * 0.0f + 1.0f);   // the normalised (0, 0, 1)
    m_light.Direction.x = 0.0f / fLength;
    m_light.Direction.y = 0.0f / fLength;
    m_light.Direction.z = 1.0f / fLength;
    m_light.Range = 10000.0f;

    // VirtualHook40 loads the model through the slider notification.
    m_dwModelId = (DWORD)-1;
    return 1;
}

// slot 12 (0x7EE0A0)
void CIFChangePlayerModel::UpdateChildrenAndOrder()
{
    if ( m_scaleBlend.m_fDuration != m_scaleBlend.m_fElapsed || m_heightBlend.m_fDuration != m_heightBlend.m_fElapsed )
    {
        m_scaleBlend.Update(g_fElapsedTime);
        m_heightBlend.Update(g_fElapsedTime);
        ICompoundObj* pModel = m_preview.m_pAnim;
        if ( pModel )
        {
            ApplyBodyHeightScales(pModel, m_heightBlend.m_current, 0);
            pModel->SetAnimationSpeed(m_scaleBlend.m_current);   // slot 9: the uniform model scale
        }
    }
    m_preview.SetAnimationBlendTime(1, 0.0f);
}

// slot 15 (0x7EE800)
int CIFChangePlayerModel::OnPhaseLast()
{
    RECT rcPreview;   // {x, y, cx, cy}
    m_pPreview->GetRect(&rcPreview);
    if ( rcPreview.left <= 0 || rcPreview.top <= 0 || g_fBackBufferWidth <= (float)(rcPreview.left + rcPreview.right)
         || g_fBackBufferHeight <= (float)(rcPreview.top + rcPreview.bottom) )
        return 0;

    SetClippedViewport(&rcPreview);
    g_RStateMgr.m_pDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 1);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, 0);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    g_RStateMgr.m_pDevice->SetLight(0, &m_light);

    // The preview camera: looking at (0, 9, 0) from 40 units, a 30 degree field of view. (The
    // original also keeps a copy of the angles and "restores" the old field of view into the local
    // camera after drawing; neither has an effect. The frame camera is not restored.)
    SGFXCamera camera;   // 0xBAE0A0
    camera.vLookAt = D3DXVECTOR3(0.0f, CAMERA_LOOK_AT_Y, 0.0f);
    camera.fPitch = 0.0f;
    camera.fYaw = 0.0f;
    camera.fRoll = 0.0f;
    camera.fDistance = CAMERA_DISTANCE;
    camera.fFovDegrees = CAMERA_FOV_DEGREES;
    camera.UpdateMatrices(TRUE);
    g_pCamera->ApplyCameraTransforms(&camera);
    g_GlobalObj.SetViewProjectionMatrices(&camera.matView, &camera.matProj);

    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, 1);
    g_GlobalObj.GetRenderer()->QueueRenderItem(m_preview.m_pAnim, NULL);
    g_GlobalObj.GetRenderer()->ResetAlphaTestState();
    g_GlobalObj.GetRenderer()->RenderQueue();
    g_GlobalObj.GetRenderer()->ResetQueue();
    g_RStateMgr.SetRenderState(D3DRS_LIGHTING, 0);
    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 0);
    g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, 0);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    RestoreFullViewport();

    g_RStateMgr.SetRenderState(D3DRS_ZENABLE, 0);
    g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, 1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
    g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    return 0;
}

// slot 21 (0x7EDC30)
int CIFChangePlayerModel::SetExtentAlias(int cx, int cy)
{
    CIFTileWnd::SetExtentAlias(cx, cy);
    LayoutTitleControls();
    return 0;   // the original returns the last child call's register value
}

// slot 40 (0x7EDFF0)
void CIFChangePlayerModel::VirtualHook40()
{
    const int nModelIndex = m_nModelIndex;
    SelectModelType(LocalModelType() ? 1 : 0);
    const BYTE byAppearance = m_byAppearance;
    m_nModelIndex = nModelIndex;
    m_pModelSlider->SetPos(nModelIndex, TRUE);
    m_pBodyScaleSlider->SetRange(0, APPEARANCE_MAX, 1, FALSE);
    m_pBodyScaleSlider->SetPos(byAppearance & 0xF, TRUE);
    m_pHeightSlider->SetRange(0, APPEARANCE_MAX, 1, FALSE);
    m_pHeightSlider->SetPos(byAppearance >> 4, TRUE);
}

// slot 43 (0x7EDC50)
char CIFChangePlayerModel::CloseWindow()
{
    g_pCGInterface->ShowPlayerModelChange(0, -1);
    return 1;
}

// 0x7EDBB0
void CIFChangePlayerModel::LayoutTitleControls()
{
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    const int nWidth = rcWindow.right - HEADER_RIGHT_MARGIN;
    m_pTitle->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top + TITLE_TOP);
    m_pTitle->SetExtentAlias(nWidth, TITLE_HEIGHT);
    m_pDragArea->MoveTo(rcWindow.left + HEADER_LEFT, rcWindow.top);
    m_pDragArea->SetExtentAlias(nWidth, DRAG_AREA_HEIGHT);
}

// 0x7EDC90
void CIFChangePlayerModel::UpdateApplyButton()
{
    const SCharacterRecord* pRecord = g_pLocalPlayer->m_pCharRecord;
    const bool bUnchanged = (BYTE)(pRecord->dwExt1C4 != 0) == m_byModelType && pRecord->dwID == m_dwModelId
                            && g_pLocalPlayer->m_byBodyShape == m_byAppearance;
    m_pApplyButton->SetEnabled(!bUnchanged);
}

// 0x7EDEB0
void CIFChangePlayerModel::SelectModelType(BYTE byType)
{
    m_byModelType = byType;
    m_pModelSlider->SetRange(1, (int)m_avecModelIds[byType].size(), 1, TRUE);
}

// 0x7EE1B0
void CIFChangePlayerModel::SetAppearance(BYTE byAppearance)
{
    if ( m_byAppearance == 0xFF )
    {
        m_preview.SetBodyShape(byAppearance, 0);
        m_byAppearance = byAppearance;
        return;
    }
    // Presets 5..15 are preset 0, as CCObjCharacter::SetBodyShape.
    const int nPreset = byAppearance & 0xF;
    const float fScale = CCObjCharacter::s_afBodyScales[nPreset < CCObjCharacter::BODY_SHAPE_COUNT ? nPreset : 0];
    m_scaleBlend.SetTargetDefault(fScale);
    m_heightBlend.SetTargetDefault((float)(byAppearance >> 4));
    m_byAppearance = byAppearance;
}

// 0x7EE390
void CIFChangePlayerModel::SetBodyScale(int nScale)
{
    m_byAppearance = (BYTE)((m_byAppearance & 0xF0) | (nScale & 0xF));
    SetAppearance(m_byAppearance);
}

// 0x7EE3C0
void CIFChangePlayerModel::SetHeightLevel(int nLevel)
{
    m_byAppearance = (BYTE)((m_byAppearance & 0xF) | (nLevel << 4));
    SetAppearance(m_byAppearance);
}

// 0x7EE450
void CIFChangePlayerModel::SelectPlayerModel(int nIndex)
{
    const ModelIdVector& vecIds = m_avecModelIds[m_byModelType];
    if ( nIndex > (int)vecIds.size() )
        nIndex = (int)vecIds.size();
    const DWORD dwModelId = nIndex ? vecIds.at(nIndex - 1) : 0;
    if ( m_dwModelId == dwModelId )
        return;

    m_nModelIndex = nIndex;
    m_dwModelId = dwModelId;
    m_preview.LoadCharacterAnimationResource(dwModelId, 1);
    const D3DXVECTOR3 vOrigin(0.0f, 0.0f, 0.0f);
    m_preview.SetModelPosition(&vOrigin);

    // The local player's equipment: the armour only on a model of his own type.
    const BYTE bOwnType = LocalModelType() == 1 ? 1 : 0;
    for ( int nSlot = EQUIP_SLOT_LAST; nSlot >= 0; --nSlot )
    {
        if ( !g_pLocalPlayer->GetEquipmentItem(nSlot) )
            continue;
        if ( (nSlot >= EQUIP_SLOT_WEAPON || bOwnType == m_byModelType) && (nSlot != EQUIP_SLOT_LAST || bOwnType == m_byModelType) )
            m_preview.SetEquipVisual(nSlot, g_pLocalPlayer->GetEquipmentItem(nSlot), 0, 0);
    }
    // The avatar items.
    CIFEquipment* pEquipment = g_pCGInterface->GetMainPopup()->GetEquipment();
    if ( pEquipment )
    {
        for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        {
            CSOItem* pItem = pEquipment->GetAvatarSlotItem(i);
            if ( pItem->m_bValid )
                m_preview.AddItemVisuals(pItem->GetRefItemId());
        }
    }
    if ( bOwnType != m_byModelType )
        m_preview.ResetEquipment();
    m_preview.RefreshAnimation();
    SetAppearance(m_byAppearance);
    m_preview.PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);
    m_preview.m_pAnim->Update(1, 1, 0.0f);
}

// 0x7EEB30
void CIFChangePlayerModel::LoadPlayerModels()
{
    const BYTE byCountry = g_pLocalPlayer->GetEffectiveReferenceData()->byCountry;
    const LList<DWORD>::Type* pList;
    if ( byCountry == COUNTRY_CHINA )
        pList = &g_GlobalDataManager.m_listUsableResObj;           // inline 0x8CB850
    else if ( byCountry == COUNTRY_EUROPE )
        pList = &g_GlobalDataManager.m_listUsableResObjEurope;     // inline 0x8CB870
    else
    {
        // "My character is neither European nor Chinese.. -.- (m_byCountry : %d)"
        if ( !BSAssertDialog(317, s_szSourceFile,
                             "\xb3\xbb \xc4\xb3\xb8\xaf\xc5\xcd\xb0\xa1 \xc0\xaf\xb7\xb4\xb5\xb5 \xc1\xdf\xb1\xb9\xb5\xb5 "
                             "\xbe\xc6\xb4\xcf\xb4\xd9..\xa4\xd1.\xa4\xd1 (m_byCountry : %d)",
                             g_pLocalPlayer->GetEffectiveReferenceData()->byCountry) )
            __debugbreak();
        return;
    }

    for ( LList<DWORD>::Type::const_iterator it = pList->begin(); it != pList->end(); ++it )
    {
        const DWORD dwRefObjId = *it;
        const SCharacterRecord* pRecord = static_cast<SCharacterRecord*>(g_GlobalDataManager.FindObjectRecordById(dwRefObjId));
        const STypeID type = g_GlobalDataManager.GetTIDFromObjectID(dwRefObjId);
        // A character (bionic, TypeID1 1).
        if ( !type.Bionic() || type.GetTID1() != 1 )
            continue;
        ModelIdVector& vecIds = m_avecModelIds[pRecord->dwExt1C4 ? 1 : 0];
        vecIds.push_back(dwRefObjId);
        if ( g_pLocalPlayer->m_pCharRecord->dwID == dwRefObjId )
        {
            m_nModelIndex = (int)m_avecModelIds[pRecord->dwExt1C4 ? 1 : 0].size();
            m_dwModelId = dwRefObjId;
        }
    }
}

// 0x7EDCF0
void CIFChangePlayerModel::OnApplyClicked()
{
    if ( g_pCGInterface->SendUseItemPacket(GetInventorySlot(), (int)m_dwModelId, m_byAppearance) )
        CloseWindow();
}

// 0x7EDD40
void CIFChangePlayerModel::RotatePreviewLeft()
{
    m_fYaw = m_fYaw - (float)((double)g_dwElapsedTime * ROTATE_RAD_PER_MS);
    m_preview.SetModelYaw(m_fYaw);
}

// 0x7EDD80
void CIFChangePlayerModel::ResetPreviewRotation()
{
    m_fYaw = 0.0f;
    m_preview.SetModelYaw(0.0f);
}

// 0x7EDDA0
void CIFChangePlayerModel::RotatePreviewRight()
{
    m_fYaw = (float)((double)g_dwElapsedTime * ROTATE_RAD_PER_MS + m_fYaw);
    m_preview.SetModelYaw(m_fYaw);
}

// 0x7EDF10
void CIFChangePlayerModel::OnSelectType0()
{
    SelectModelType(0);
    UpdateApplyButton();
}

// 0x7EDEF0
void CIFChangePlayerModel::OnSelectType1()
{
    SelectModelType(1);
    UpdateApplyButton();
}

// 0x7EE620
void CIFChangePlayerModel::OnPlayerModelChanged(const int* pInfo, int /*nArgument*/)
{
    const int nIndex = pInfo[POS_INFO_VALUE];
    m_nModelIndex = nIndex;
    SelectPlayerModel(nIndex);
    UpdateApplyButton();
}

// 0x7EE3F0
void CIFChangePlayerModel::OnBodyScaleChanged(const int* pInfo, int /*nArgument*/)
{
    SetBodyScale((BYTE)pInfo[POS_INFO_VALUE]);
    UpdateApplyButton();
}

// 0x7EE410
void CIFChangePlayerModel::OnHeightChanged(const int* pInfo, int /*nArgument*/)
{
    SetHeightLevel((BYTE)pInfo[POS_INFO_VALUE]);
    UpdateApplyButton();
}

// 0x7EDDE0
int CIFChangePlayerModel::OnMessage809(int /*wParam*/, int /*lParam*/)
{
    return 1;
}

// 0x7EDD30
void CIFChangePlayerModel::OnCloseClicked()
{
    CloseWindow();
}
