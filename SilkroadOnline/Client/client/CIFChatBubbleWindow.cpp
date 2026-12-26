#include "CIFChatBubbleWindow.h"
#include "CIFTextBox.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEBFBC (registered at 0xD71090): "CIFChatBubbleWindow", sizeof 0x38C, base CIFStatic.
SGWndRuntimeClass g_CIFChatBubbleWindowRuntimeClass("CIFChatBubbleWindow", CIFChatBubbleWindow::CreateObject, CIFChatBubbleWindow::DestroyObject,
                                   &g_CIFStaticRuntimeClass, sizeof(CIFChatBubbleWindow), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifchatbubblewindow.txt";
    const DWORD TEXT_COLOR_WHITE = 0xFFFFFFFF;
}

// 0x776520
CIFChatBubbleWindow::CIFChatBubbleWindow()   // : CIFStatic() (0x64D5F0)
{
}

// 0x776550: ~CIFStatic (0x64D690).
CIFChatBubbleWindow::~CIFChatBubbleWindow()
{
}

// 0x7765F0
CIFChatBubbleWindow* CIFChatBubbleWindow::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFChatBubbleWindow));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFChatBubbleWindow();
}

// 0x776500
void CIFChatBubbleWindow::DestroyObject(CIFChatBubbleWindow* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFChatBubbleWindow();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x776540)
void* CIFChatBubbleWindow::GetClassMetadataAddress()
{
    return &g_CIFChatBubbleWindowRuntimeClass;
}

// slot 1 (0x7765E0): the dword at record+0x0C.
INT_PTR CIFChatBubbleWindow::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFChatBubbleWindowRuntimeClass.pParent;
}

// slot 10 (0x776740)
char CIFChatBubbleWindow::OnCreate(int nParam)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetPrimaryTextureName(LString("interface\\conversation\\chatbubblewindow.ddj"), 0, 0);
    m_pText  = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TEXT, true));
    m_pFront = m_resource.FindValueByKey(CONTROL_FRONT, true);
    m_pBack  = m_resource.FindValueByKey(CONTROL_BACK, true);
    m_pFront->SetPrimaryTextureName(LString("interface\\conversation\\chatbubblewindowfront.ddj"), 0, 0);
    m_pBack->SetPrimaryTextureName(LString("interface\\conversation\\chatbubblewindowback.ddj"), 0, 0);
    m_pText->SetVisible(1);
    m_pText->SetTextColored(LWString(L""), 0, TEXT_COLOR_WHITE, 1);
    return CIFStatic::OnCreate(nParam);
}

// slot 12 (0x776680)
void CIFChatBubbleWindow::UpdateChildrenAndOrder()
{
    UpdateLayerPositions();
}

// slot 13 (0x776570)
int CIFChatBubbleWindow::DispatchEnabledPhases()
{
    return CIFWnd::DispatchEnabledPhases();
}

// 0x776580
int CIFChatBubbleWindow::GetTextWidth()
{
    return m_pText->MeasureItemWidths();
}

// 0x776590
void CIFChatBubbleWindow::UpdateLayerPositions()
{
    POINT ptWindow;
    GetPosition(&ptWindow);
    m_pBack->MoveToAlias(ptWindow.x + GetTextWidth(), ptWindow.y);
}
