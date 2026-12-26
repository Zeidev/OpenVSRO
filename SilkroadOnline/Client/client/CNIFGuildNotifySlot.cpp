#include "CNIFGuildNotifySlot.h"
#include "CNIFGuildWnd.h"
#include "CNGFontTexture.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8790: "CNIFGuildNotifySlot", sizeof 0x34C, base CNIFSlot (registered at 0xD67FE0).
SGWndRuntimeClass g_CNIFGuildNotifySlotRuntimeClass("CNIFGuildNotifySlot", CNIFGuildNotifySlot::CreateObject,
                                                    CNIFGuildNotifySlot::DestroyObject, &g_CNIFSlotRuntimeClass,
                                                    sizeof(CNIFGuildNotifySlot), 0);

// 0xD92360: the CNIFGuildNotifySlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFGuildNotifySlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFGuildNotifySlot::OnBindControls)   // 0x5B3E40
END_MSGMAP()

namespace
{
    const char* const NOTICE_ON_PICTURE  = "interface\\guild\\gil_windo02_on.ddj";
    const char* const NOTICE_OFF_PICTURE = "interface\\guild\\gil_windo02_off.ddj";
}

// 0x5B3DE0
CNIFGuildNotifySlot::CNIFGuildNotifySlot()   // : CNIFSlot() (0x47F770)
    : m_bChecked(0)
{
}

// 0x5B3E20: ~CNIFSlot (0x47F7C0).
CNIFGuildNotifySlot::~CNIFGuildNotifySlot()
{
}

// 0x5B4530
CNIFGuildNotifySlot* CNIFGuildNotifySlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFGuildNotifySlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFGuildNotifySlot();
}

// 0x5B3AE0
void CNIFGuildNotifySlot::DestroyObject(CNIFGuildNotifySlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFGuildNotifySlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5B3E10)
void* CNIFGuildNotifySlot::GetClassMetadataAddress()
{
    return &g_CNIFGuildNotifySlotRuntimeClass;
}

// slot 1 (0x5B4520): the dword at record+0x0C (0xEE879C).
INT_PTR CNIFGuildNotifySlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFGuildNotifySlotRuntimeClass.pParent;
}

// slot 3 (0x5B3DD0)
void* CNIFGuildNotifySlot::GetSharedDispatchMetadata()
{
    return &g_CNIFGuildNotifySlotMessageMap;
}

void CNIFGuildNotifySlot::ShowStatePicture()
{
    SetPrimaryTextureName(LString(m_bChecked ? NOTICE_ON_PICTURE : NOTICE_OFF_PICTURE), 0, 0);
}

// slot 17 (0x5B7110)
char CNIFGuildNotifySlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
    {
        m_bChecked = !m_bChecked;
        ShowStatePicture();
        static_cast<CNIFGuildWnd*>(GetParent()->GetParent())->ShowGuildNotice(m_bChecked);
    }
    return 1;
}

// 0x5B54C0
void CNIFGuildNotifySlot::SetNoticeTitle(LWString strTitle)
{
    CNIFWnd* pTitle = static_cast<CNIFWnd*>(FindChildById(CONTROL_TITLE));
    pTitle->m_font.SetTruncatedText(strTitle.c_str(), TITLE_MAX_WIDTH, 1, 0);
}

// 0x5B71B0
void CNIFGuildNotifySlot::SetChecked(BYTE bChecked)
{
    m_bChecked = bChecked;
    ShowStatePicture();
}

// 0x5B3E40
int CNIFGuildNotifySlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    return 0;
}
