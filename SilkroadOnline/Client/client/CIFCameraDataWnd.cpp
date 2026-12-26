#include "CIFCameraDataWnd.h"
#include "CIFEInputChatBox.h"                 // g_CIFEInputChatBoxRuntimeClass
#include "CIObject.h"
#include "CCameraScenario.h"
#include "CCamerWorkingObject.h"
#include "CEntityManager.h"                     // g_pEntityManager
#include "CGFXMainFrame.h"                      // g_pMainFrame (the game camera)
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "Landscape/MapEngine/SWorld.h"         // g_World (accessor 0x9EDD60 inlined)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // _wtof / _wtol

// --- runtime-class record ---
// 0x00EE7818 (registered at 0xD657E0): "CIFCameraDataWnd", sizeof 0x3A8, base CIFWnd.
SGWndRuntimeClass g_CIFCameraDataWndRuntimeClass("CIFCameraDataWnd",
                                                 CIFCameraDataWnd::CreateObject,
                                                 CIFCameraDataWnd::DestroyObject,
                                                 &g_CIFWndRuntimeClass,
                                                 sizeof(CIFCameraDataWnd), 0);

// 0xD87404: the CIFCameraDataWnd message map (static data of the original).
BEGIN_MSGMAP(CIFCameraDataWnd, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1000, 1000, MSGSIG_V, CIFCameraDataWnd::OnOkClicked)      // 0x536FB0
    MSGMAP_ENTRY(0x1, 0x0, 1001, 1001, MSGSIG_V, CIFCameraDataWnd::OnApplyClicked)   // 0x536450
END_MSGMAP()

// --- unported classes and callees ---

namespace
{
    const char* const s_szLayout     = "resinfo\\ifcameradatawnd.txt";
    const int         RIGHT_OFFSET   = 410;   // OnCreate: the window's distance from the screen's right
    const int         BOTTOM_OFFSET  = 280;   // ... and bottom edges
    const int         FIELD_TEXT_LEN = 64;
    // "'Time'이 이전거와 같음" ("'Time' is the same as before"), CP949.
    const char* const s_szSameTimeError = "'Time'" "\xC0\xCC" " " "\xC0\xCC\xC0\xFC\xB0\xC5\xBF\xCD" " " "\xB0\xB0\xC0\xBD";

    // The control's edit text (the text board's string).
    const wchar_t* FieldText(CIFWnd* pField)
    {
        return pField->m_textString.c_str();
    }
}

// 0x537100
CIFCameraDataWnd::CIFCameraDataWnd()   // : CIFWnd() (0x654520)
{
    m_fTime = 0.0f;
    m_fInTime = 0.0f;
    // The key data is left as it is until SetCameraData; no camera object before OnCreate.
}

// 0x5368A0 (scalar deleting 0x536960)
CIFCameraDataWnd::~CIFCameraDataWnd()
{
    // m_vecControls and ~CIFWnd (0x653720) - implicit.
}

// 0x537200
CIFCameraDataWnd* CIFCameraDataWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFCameraDataWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFCameraDataWnd();
}

// 0x535CA0
void CIFCameraDataWnd::DestroyObject(CIFCameraDataWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFCameraDataWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x536900)
void* CIFCameraDataWnd::GetClassMetadataAddress()
{
    return &g_CIFCameraDataWndRuntimeClass;
}

// slot 1 (0x536920): the dword at record+0x0C (0xEE7824).
INT_PTR CIFCameraDataWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFCameraDataWndRuntimeClass.pParent;
}

// slot 3 (0x535CC0)
void* CIFCameraDataWnd::GetSharedDispatchMetadata()
{
    return &g_CIFCameraDataWndMessageMap;
}

// slot 10 (0x5372E0)
char CIFCameraDataWnd::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // The captioned controls, then the input fields.
    static const struct { int nControl; const wchar_t* pszCaption; } s_aCaptions[] =
    {
        { CONTROL_TITLE,        L"CameraData" },
        { CONTROL_LABEL_INTIME, L"In-Time:" },
        { CONTROL_LABEL_TIME,   L"Time :" },
        { CONTROL_LABEL_REGION, L"Reg  :" },
        { CONTROL_LABEL_POS,    L"Pos  :" },
        { CONTROL_LABEL_ROT,    L"Rot  :" },
        { CONTROL_OK,           L"OK" },
        { CONTROL_APPLY,        L"APPLY" },
    };
    for ( int i = 0; i < sizeof(s_aCaptions) / sizeof(s_aCaptions[0]); ++i )
    {
        CIFWnd* pControl = m_resource.FindValueByKey(s_aCaptions[i].nControl, true);
        pControl->SetText(s_aCaptions[i].pszCaption);
        m_vecControls.push_back(pControl);
    }
    for ( int nField = CONTROL_TIME; nField <= CONTROL_INTIME; ++nField )
        m_vecControls.push_back(m_resource.FindValueByKey(nField, true));

    MoveTo(GetCurrentDisplayConfig()->nScreenWidth - RIGHT_OFFSET,
           GetCurrentDisplayConfig()->nScreenHeight - BOTTOM_OFFSET);

    // The tool camera, at the game camera's region, focus point and angles.
    m_pCameraObject = static_cast<CCamerWorkingObject*>(
        g_pEntityManager->CreateEntity(&g_CCamerWorkingObjectRuntimeClass, NULL));
    WORD wRegionId;
    m_pCameraObject->SetCameraPose(g_World.GetCurrentRegion(&wRegionId), &g_pMainFrame->m_Camera.vLookAt,
                                   &g_pMainFrame->m_Camera.fPitch);
    CloseWindow();
    return 1;
}

// slot 11 (0x535CD0)
char CIFCameraDataWnd::OnDestroy()
{
    if ( m_pCameraObject )
    {
        g_pEntityManager->DestroyEntity(m_pCameraObject);
        m_pCameraObject = NULL;
    }
    return 1;
}

// 0x536FB0
void CIFCameraDataWnd::OnOkClicked()
{
    m_fTime = (float)_wtof(FieldText(m_resource.FindValueByKey(CONTROL_TIME, true)));
    m_fInTime = (float)_wtof(FieldText(m_resource.FindValueByKey(CONTROL_INTIME, true)));
    // (CCamerWorkingObject::AppendCameraKeyframe 0x4E7F00, inlined: its path's AddEntry.)
    if ( !m_pCameraObject->GetScenario()->AddEntry(m_fInTime, m_fTime, &m_wRegionId, &m_vLookAt, m_afTrack) )
    {
        MessageBoxA(NULL, s_szSameTimeError, "Error", 0);
        return;
    }
    CloseWindow();

    // The key data emptied and every input field cleared (code shared at 0x536E50).
    m_fTime = 0.0f;
    m_wRegionId = 0;
    m_vLookAt = D3DXVECTOR3(0.0f, 0.0f, 0.0f);
    for ( int i = 0; i < 4; ++i )
        m_afTrack[i] = 0.0f;
    for ( LVector<CIFWnd*>::Type::iterator it = m_vecControls.begin(); it != m_vecControls.end(); ++it )
    {
        if ( (*it)->IsExactKindOf(&g_CIFEInputChatBoxRuntimeClass) == 1 )
            (*it)->SetText(L"");
    }
}

// 0x536450
void CIFCameraDataWnd::OnApplyClicked()
{
    const BYTE byRegionX = (BYTE)_wtol(FieldText(m_resource.FindValueByKey(CONTROL_REGION_X, true)));
    const BYTE byRegionY = (BYTE)_wtol(FieldText(m_resource.FindValueByKey(CONTROL_REGION_Y, true)));
    m_wRegionId = MAKEWORD(byRegionX, byRegionY);
    m_vLookAt.x = (float)_wtof(FieldText(m_resource.FindValueByKey(CONTROL_POS_X, true)));
    m_vLookAt.y = (float)_wtof(FieldText(m_resource.FindValueByKey(CONTROL_POS_X + 1, true)));
    m_vLookAt.z = (float)_wtof(FieldText(m_resource.FindValueByKey(CONTROL_POS_X + 2, true)));
    m_afTrack[0] = (float)_wtof(FieldText(m_resource.FindValueByKey(CONTROL_PITCH, true)));
    m_afTrack[1] = (float)_wtof(FieldText(m_resource.FindValueByKey(CONTROL_PITCH + 1, true)));
    m_afTrack[2] = (float)_wtof(FieldText(m_resource.FindValueByKey(CONTROL_PITCH + 2, true)));
    m_afTrack[3] = (float)_wtol(FieldText(m_resource.FindValueByKey(CONTROL_DISTANCE, true)));

    SGFXCamera& camera = g_pMainFrame->m_Camera;
    camera.vLookAt = m_vLookAt;
    camera.fPitch = m_afTrack[0];
    camera.fYaw = m_afTrack[1];
    camera.fRoll = m_afTrack[2];
    camera.fDistance = m_afTrack[3];
}

// 0x535EA0
void CIFCameraDataWnd::SetCameraData(const WORD* pwRegionId, const D3DXVECTOR3* pvLookAt, const float* pafTrack)
{
    m_wRegionId = *pwRegionId;
    m_vLookAt = *pvLookAt;
    for ( int i = 0; i < 4; ++i )
        m_afTrack[i] = pafTrack[i];
    m_fTime = m_pCameraObject->GetScenario()->GetLastEntryTime();

    // (The original clears the 66-character buffer before each line: 128 bytes first, then 64.)
    wchar_t szText[FIELD_TEXT_LEN + 2] = { 0 };
    swprintf_s(szText, FIELD_TEXT_LEN, L"%0.1f", m_fTime);
    m_resource.FindValueByKey(CONTROL_TIME, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%0.1f", m_fInTime);
    m_resource.FindValueByKey(CONTROL_INTIME, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%d", LOBYTE(m_wRegionId));
    m_resource.FindValueByKey(CONTROL_REGION_X, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%d", HIBYTE(m_wRegionId));
    m_resource.FindValueByKey(CONTROL_REGION_Y, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%0.2f", m_vLookAt.x);
    m_resource.FindValueByKey(CONTROL_POS_X, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%0.2f", m_vLookAt.y);
    m_resource.FindValueByKey(CONTROL_POS_X + 1, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%0.2f", m_vLookAt.z);
    m_resource.FindValueByKey(CONTROL_POS_X + 2, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%0.3f", m_afTrack[0]);
    m_resource.FindValueByKey(CONTROL_PITCH, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%0.3f", m_afTrack[1]);
    m_resource.FindValueByKey(CONTROL_PITCH + 1, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%0.3f", m_afTrack[2]);
    m_resource.FindValueByKey(CONTROL_PITCH + 2, true)->SetText(szText);
    swprintf_s(szText, FIELD_TEXT_LEN, L"%d", (int)m_afTrack[3]);
    m_resource.FindValueByKey(CONTROL_DISTANCE, true)->SetText(szText);
}
