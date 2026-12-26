#include "CNIFServerEvent.h"
#include "CNIFGauge.h"
#include "CNIFStatic.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdio.h>                              // swprintf_s

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEC8E8: "CNIFServerEvent", sizeof 0x360, base CNIFWnd (registered at 0xD73B50).
SGWndRuntimeClass g_CNIFServerEventRuntimeClass("CNIFServerEvent", CNIFServerEvent::CreateObject,
                                                CNIFServerEvent::DestroyObject, &g_CNIFWndRuntimeClass,
                                                sizeof(CNIFServerEvent), 0);

// 0xDCF3E4: the CNIFServerEvent message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFServerEvent, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFServerEvent::OnBindControls)   // 0x7FA790
    MSGMAP_ENTRY(0x1, 0x0, 9, 9, MSGSIG_V, CNIFServerEvent::OnCloseClicked)                    // 0x7FAAA0
END_MSGMAP()

// 0x0115E0B0: the CNIFDragableArea runtime-class record (unported).
extern SGWndRuntimeClass g_CNIFDragableAreaRuntimeClass;

// 0x7FA730
CNIFServerEvent::CNIFServerEvent()   // : CNIFWnd() (0x46C3D0)
    : m_dwMax(0)
{
}

// 0x7FA770: ~CNIFWnd (0x46C690).
CNIFServerEvent::~CNIFServerEvent()
{
}

// 0x7FAAD0
CNIFServerEvent* CNIFServerEvent::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFServerEvent));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFServerEvent();
}

// 0x7FA700
void CNIFServerEvent::DestroyObject(CNIFServerEvent* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFServerEvent();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7FA760)
void* CNIFServerEvent::GetClassMetadataAddress()
{
    return &g_CNIFServerEventRuntimeClass;
}

// slot 1 (0x7FAAC0): the dword at record+0x0C (0xEEC8F4).
INT_PTR CNIFServerEvent::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFServerEventRuntimeClass.pParent;
}

// slot 3 (0x7FA720)
void* CNIFServerEvent::GetSharedDispatchMetadata()
{
    return &g_CNIFServerEventMessageMap;
}

// slot 43 (0x7FAA90)
char CNIFServerEvent::CloseWindow()
{
    CNIFWnd::SetVisible(0);
    return 1;
}

// 0x7FA790
int CNIFServerEvent::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pIcon = static_cast<CNIFWnd*>(FindChildById(CONTROL_ICON));
    m_pProgressText = static_cast<CNIFStatic*>(FindChildById(CONTROL_PROGRESS));
    m_pGauge = static_cast<CNIFGauge*>(FindChildById(CONTROL_GAUGE));
    m_pGauge->m_fBase = 0.0f;
    m_pGauge->m_fCurrent = 0.0f;

    // The drag area covers the window ({0, 0, cx, cy}); the same rectangle is its content margins.
    RECT rc;
    GetRect(&rc);
    rc.left = 0;
    rc.top = 0;
    m_pDragArea = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFDragableAreaRuntimeClass, &rc,
                                                         CONTROL_DRAG_AREA, 0));
    m_pDragArea->SetContentMargins(&rc);
    return 0;
}

// 0x7FAAA0
int CNIFServerEvent::OnCloseClicked()
{
    return SetVisible(0);
}

// 0x7FA830
void CNIFServerEvent::SetEventTooltip(int nEventId)
{
    wchar_t szKey[512];
    swprintf_s(szKey, 512, L"SN_SERVER_EVENT_MISSION_%d", nEventId);
    m_pIcon->SetTooltipText(g_TextStringManager.GetText(szKey));
    m_pIcon->AddStyle(CNIFWnd::STYLE_TOOLTIP);
}

// 0x7FA8B0
void CNIFServerEvent::SetEventProgress(int nEventId, DWORD dwCurrent, DWORD dwMax)
{
    m_dwMax = dwMax;
    const float fCurrent = (float)dwCurrent;
    m_pGauge->m_fCurrent = (float)(fCurrent / (double)dwMax);
    m_pGauge->m_fTarget = (float)(fCurrent / (double)m_dwMax);
    wchar_t szText[128];
    swprintf_s(szText, 128, L"%d/%d", dwCurrent, dwMax);
    m_pProgressText->SetText(szText);
    SetEventTooltip(nEventId);
}

// 0x7FA9B0
void CNIFServerEvent::UpdateProgress(DWORD dwCurrent)
{
    const float fCurrent = (float)dwCurrent;
    m_pGauge->m_fCurrent = (float)(fCurrent / (double)m_dwMax);
    m_pGauge->m_fTarget = (float)(fCurrent / (double)m_dwMax);
    wchar_t szText[128];
    swprintf_s(szText, 128, L"%d/%d", dwCurrent, m_dwMax);
    m_pProgressText->SetText(szText);
}
