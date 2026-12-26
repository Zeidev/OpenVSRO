#include "CNIFGuildNotifyView.h"
#include "CNIFEdit.h"
#include "CNIFGuildWnd.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE86D0: "CNIFGuildNotifyView", sizeof 0x790, base CNIFFrame (registered at 0xD67A60).
SGWndRuntimeClass g_CNIFGuildNotifyViewRuntimeClass("CNIFGuildNotifyView", CNIFGuildNotifyView::CreateObject,
                                                    CNIFGuildNotifyView::DestroyObject, &g_CNIFFrameRuntimeClass,
                                                    sizeof(CNIFGuildNotifyView), 0);

// 0xD91A24: the CNIFGuildNotifyView message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFGuildNotifyView, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildNotifyView::OnBindControls)   // 0x5A9D00
    MSGMAP_ENTRY(0x1, 0x0, 153, 153, MSGSIG_V, CNIFGuildNotifyView::OnCloseClicked)                // 0x5A9D90
END_MSGMAP()

// 0x5A9CB0
CNIFGuildNotifyView::CNIFGuildNotifyView()   // : CNIFFrame() (0x473600)
{
}

// 0x5A9CE0: ~CNIFFrame (0x473650).
CNIFGuildNotifyView::~CNIFGuildNotifyView()
{
}

// 0x5AA2B0
CNIFGuildNotifyView* CNIFGuildNotifyView::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildNotifyView));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildNotifyView();
}

// 0x5A9AB0
void CNIFGuildNotifyView::DestroyObject(CNIFGuildNotifyView* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildNotifyView();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A9CD0)
void* CNIFGuildNotifyView::GetClassMetadataAddress()
{
    return &g_CNIFGuildNotifyViewRuntimeClass;
}

// slot 1 (0x5AA2A0): the dword at record+0x0C (0xEE86DC).
INT_PTR CNIFGuildNotifyView::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildNotifyViewRuntimeClass.pParent;
}

// slot 3 (0x5A9CA0)
void* CNIFGuildNotifyView::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildNotifyViewMessageMap;
}

// 0x5A9D00
int CNIFGuildNotifyView::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pNotice = static_cast<CNIFEdit*>(FindChildById(CONTROL_NOTICE));
    m_pNotice->AddEditStyle(CNIFEdit::EDIT_STYLE_READ_ONLY | CNIFEdit::EDIT_STYLE_MULTILINE |
                            CNIFEdit::EDIT_STYLE_NOTIFY_KEYS);
    m_pNotice->SetMaxLength(NOTICE_MAX_LENGTH);
    RECT rcNotice;
    m_pNotice->GetRect(&rcNotice);
    m_pNotice->SetWidth(rcNotice.right);   // GetRect: right holds the width
    m_pNotice->SetLayoutValue1(0);
    m_pNotice->SetLayoutValue2(0);
    return 0;
}

// 0x5A9D90
void CNIFGuildNotifyView::OnCloseClicked()
{
    static_cast<CNIFGuildWnd*>(GetParent()->GetParent())->SetGuildNotificationChecked(0);
    SetVisible(0);
}

// 0x5AAD40
void CNIFGuildNotifyView::SetNoticeText(LWString strText)
{
    m_pNotice->SetText(strText.c_str());
}
