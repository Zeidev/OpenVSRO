#include "CIFOption_Quit.h"
#include "CIFButton.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame
#include "CGEffSoundBody.h"                     // g_pSoundBody
#include "CPSQuit.h"                            // g_CPSQuitRuntimeClass
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB0D8 (registered at 0xD6E170): "CIFOption_Quit", sizeof 0x36C, base CIFWnd.
SGWndRuntimeClass g_CIFOption_QuitRuntimeClass("CIFOption_Quit", CIFOption_Quit::CreateObject,
                                               CIFOption_Quit::DestroyObject, &g_CIFWndRuntimeClass,
                                               sizeof(CIFOption_Quit), 0);

// 0xDABEDC: the CIFOption_Quit message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFOption_Quit, CIFWnd)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFOption_Quit::OnKeyUp)   // 0x6F2A90
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFOption_Quit::OnQuit)                         // 0x6F2AB0
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFOption_Quit::OnDisabledButtonClicked)        // 0x6F2AD0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFOption_Quit::OnCancel)                       // 0x6F2AE0
END_MSGMAP()

namespace
{
    const char* const s_szLayout         = "resinfo\\ifoption_quit.txt";
    const char* const s_szDisabledButton = "interface\\option\\option_bigbtn_disable.ddj";
    const int   KEY_ESCAPE               = 27;
    const DWORD kDisabledTextColor       = 0xFF808080;
}

// 0x6F2A10
CIFOption_Quit::CIFOption_Quit()   // : CIFWnd() (0x654520)
{
}

// 0x6F2A40 (scalar deleting 0x6F2B80): ~CIFWnd (0x653720).
CIFOption_Quit::~CIFOption_Quit()
{
}

// 0x6F2B10
CIFOption_Quit* CIFOption_Quit::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOption_Quit));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOption_Quit();
}

// 0x6F29E0
void CIFOption_Quit::DestroyObject(CIFOption_Quit* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOption_Quit();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6F2A30)
void* CIFOption_Quit::GetClassMetadataAddress()
{
    return &g_CIFOption_QuitRuntimeClass;
}

// slot 1 (0x6F2B00): the dword at record+0x0C (0xEEB0E4).
INT_PTR CIFOption_Quit::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOption_QuitRuntimeClass.pParent;
}

// slot 3 (0x6F2A00)
void* CIFOption_Quit::GetSharedDispatchMetadata()
{
    return &g_CIFOption_QuitMessageMap;
}

// slot 10 (0x6F2BA0)
char CIFOption_Quit::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    static_cast<CIFButton*>(GetChildById(CONTROL_DISABLED_BUTTON))->SetDisabledTexture(LString(s_szDisabledButton));
    static_cast<CIFButton*>(GetChildById(CONTROL_DISABLED_BUTTON))->SetEnabled(false);
    static_cast<CIFButton*>(GetChildById(CONTROL_DISABLED_BUTTON))->FontTexture().SetAllColorSlots(kDisabledTextColor);
    return 1;
}

// slot 23 (0x6F2A60)
int CIFOption_Quit::SetVisible(unsigned char bVisible)
{
    const int nResult = CIFWnd::SetVisible(bVisible);
    if ( bVisible )
        return g_pSoundBody->PlayUiSound(L"snd_error");
    return nResult;
}

// 0x6F2A90
int CIFOption_Quit::OnKeyUp(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    SetVisible(0);
    return 1;
}

// 0x6F2AB0
void CIFOption_Quit::OnQuit()
{
    g_pMainFrame->SetNextProcess(&g_CPSQuitRuntimeClass);
}

// 0x6F2AE0
void CIFOption_Quit::OnCancel()
{
    SetVisible(0);
}

// 0x6F2AD0
void CIFOption_Quit::OnDisabledButtonClicked()
{
}
