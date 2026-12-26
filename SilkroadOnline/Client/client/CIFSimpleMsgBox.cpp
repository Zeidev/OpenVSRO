#include "CIFSimpleMsgBox.h"
#include "CIFStatic.h"
#include "CIFTextBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEE7AC0 (registered at 0xD65D00): "CIFSimpleMsgBox", sizeof 0x7DC, base CIFMainFrame.
SGWndRuntimeClass g_CIFSimpleMsgBoxRuntimeClass("CIFSimpleMsgBox", CIFSimpleMsgBox::CreateObject, CIFSimpleMsgBox::DestroyObject,
                                   &g_CIFMainFrameRuntimeClass, sizeof(CIFSimpleMsgBox), 0);

// 0xD89E2C: the CIFSimpleMsgBox message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSimpleMsgBox, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 18, 18, MSGSIG_V_ID, CIFSimpleMsgBox::SendResultCommand)   // 0x561A70
    MSGMAP_ENTRY(0x1, 0x0, 19, 19, MSGSIG_V_ID, CIFSimpleMsgBox::SendResultCommand)   // 0x561A70
END_MSGMAP()

namespace
{
    const int TEXT_LEFT     = 10;
    const int TEXT_TOP      = 36;
    const int TEXT_MARGIN_X = 20;
    const int TEXT_MARGIN_Y = 45;
}

// 0x561FA0
CIFSimpleMsgBox::CIFSimpleMsgBox()   // : CIFMainFrame() (0x816F20)
{
    m_pTextBox = NULL;
}

// 0x561E70: ~CIFMainFrame (0x816F60).
CIFSimpleMsgBox::~CIFSimpleMsgBox()
{
}

// 0x562020
CIFSimpleMsgBox* CIFSimpleMsgBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSimpleMsgBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSimpleMsgBox();
}

// 0x5619E0
void CIFSimpleMsgBox::DestroyObject(CIFSimpleMsgBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSimpleMsgBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x561EB0)
void* CIFSimpleMsgBox::GetClassMetadataAddress()
{
    return &g_CIFSimpleMsgBoxRuntimeClass;
}

// slot 1 (0x561ED0): the dword at record+0x0C.
INT_PTR CIFSimpleMsgBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSimpleMsgBoxRuntimeClass.pParent;
}

// slot 3 (0x561A60)
void* CIFSimpleMsgBox::GetSharedDispatchMetadata()
{
    return &g_CIFSimpleMsgBoxMessageMap;
}

// slot 10 (0x562280)
char CIFSimpleMsgBox::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_listButtons.clear();
    SetPrimaryTextureName(LString("interface\\messagebox\\msgbox2_window_"), 0, 0);

    SIZE size;
    GetSize(&size);
    POINT ptWindow;
    GetPosition(&ptWindow);
    const RECT rcText = { ptWindow.x + TEXT_LEFT, ptWindow.y + TEXT_TOP, size.cx - TEXT_MARGIN_X,
                          size.cy - TEXT_MARGIN_Y };   // x, y, cx, cy
    // The background gets the text rectangle (the original creates it from an uninitialised stack
    // rectangle; the text rectangle above is built in another slot).
    m_pBackground = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcText,
                                                             CONTROL_BACKGROUND, 0));
    m_pBackground->SetPrimaryTextureName(LString("interface\\ifcommon\\bg_tile\\com_bg_tile_k.ddj"), 0, 0);
    m_pTextBox = static_cast<CIFTextBox*>(CGWnd::CreateWnd(this, &g_CIFTextBoxRuntimeClass, &rcText,
                                                           CONTROL_TEXT, 0));
    return 1;
}

// slot 43 (0x561A90)
char CIFSimpleMsgBox::CloseWindow()
{
    GetParent()->SendCommandMessage(CMD_RESULT, (INT_PTR)this, CONTROL_BUTTON_2);
    return 1;
}

// 0x561A70 (controls 18 / 19)
void CIFSimpleMsgBox::SendResultCommand(UINT nId)
{
    GetParent()->SendCommandMessage(CMD_RESULT, (INT_PTR)this, nId);
}
