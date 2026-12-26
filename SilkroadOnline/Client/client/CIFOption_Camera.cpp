#include "CIFOption_Camera.h"
#include "CIFOption.h"                          // g_CIFOptionRuntimeClass (the parent window)
#include "CIFCheckBox.h"
#include "CGInterface.h"                        // g_pCGInterface (the camera mode)
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB078 (registered at 0xD6DF50): "CIFOption_Camera", sizeof 0x7BC, base CIFFrame.
SGWndRuntimeClass g_CIFOption_CameraRuntimeClass("CIFOption_Camera", CIFOption_Camera::CreateObject,
                                                 CIFOption_Camera::DestroyObject, &g_CIFFrameRuntimeClass,
                                                 sizeof(CIFOption_Camera), 0);

// 0xDAB9D8: the CIFOption_Camera message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFOption_Camera, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFOption_Camera::OnKeyUp)   // 0x6EFB10
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFOption_Camera::SelectMode0)                    // 0x6EFB60
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFOption_Camera::SelectMode1)                    // 0x6EFB90
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFOption_Camera::SelectMode2)                    // 0x6EFBC0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifoption_camera.txt";
    const int   KEY_ESCAPE       = 27;
}

// 0x6EF960
CIFOption_Camera::CIFOption_Camera()   // : CIFFrame() (0x8151E0)
{
    // The boxes are set by OnCreate, as in the original.
}

// 0x6EF990 (scalar deleting 0x6EFC80): ~CIFFrame (0x815210).
CIFOption_Camera::~CIFOption_Camera()
{
}

// 0x6EFC10
CIFOption_Camera* CIFOption_Camera::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOption_Camera));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOption_Camera();
}

// 0x6EF930
void CIFOption_Camera::DestroyObject(CIFOption_Camera* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOption_Camera();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6EF980)
void* CIFOption_Camera::GetClassMetadataAddress()
{
    return &g_CIFOption_CameraRuntimeClass;
}

// slot 1 (0x6EFC00): the dword at record+0x0C (0xEEB084).
INT_PTR CIFOption_Camera::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOption_CameraRuntimeClass.pParent;
}

// slot 3 (0x6EF950)
void* CIFOption_Camera::GetSharedDispatchMetadata()
{
    return &g_CIFOption_CameraMessageMap;
}

// slot 10 (0x6EFCA0)
char CIFOption_Camera::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    for ( int i = 0; i < MODE_COUNT; ++i )
        m_apMode[i] = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_MODE_FIRST + i, true));
    return 1;
}

// slot 23 (0x6EF9B0)
int CIFOption_Camera::SetVisible(unsigned char bVisible)
{
    return CIFWnd::SetVisible(bVisible);
}

void CIFOption_Camera::CheckOnly(int nMode)
{
    for ( int i = 0; i < MODE_COUNT; ++i )
        m_apMode[i]->SetChecked(i == nMode ? 1 : 0);
}

// 0x6EF9C0
void CIFOption_Camera::LoadSettings()
{
    for ( int i = 0; i < MODE_COUNT; ++i )
        m_apMode[i]->SetChecked(0);
    const int nMode = g_pCGInterface->GetCameraMode();
    if ( nMode >= 0 && nMode < MODE_COUNT )
        m_apMode[nMode]->SetChecked(1);
}

// 0x6EFA40
void CIFOption_Camera::ResetDefaults()
{
    CheckOnly(0);
    g_pCGInterface->CycleCameraMode(0);
}

// 0x6EFA80
void CIFOption_Camera::ApplySettings()
{
    int nMode = 0;
    if ( m_apMode[1]->IsChecked() )
        nMode = 1;
    else if ( m_apMode[2]->IsChecked() )
        nMode = 2;
    if ( g_pCGInterface->GetCameraMode() != nMode )
        g_pCGInterface->SetCameraMode(nMode);
}

// 0x6EFB10
int CIFOption_Camera::OnKeyUp(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    if ( GetParent()->IsKindOf(&g_CIFOptionRuntimeClass) )
        static_cast<CIFWnd*>(GetParent())->CloseWindow();
    return 1;
}

// 0x6EFB60
void CIFOption_Camera::SelectMode0()
{
    CheckOnly(0);
}

// 0x6EFB90
void CIFOption_Camera::SelectMode1()
{
    CheckOnly(1);
}

// 0x6EFBC0
void CIFOption_Camera::SelectMode2()
{
    CheckOnly(2);
}
