#include "CNIFSilkRecieveListSlot.h"
#include "CNIFSilkBuyList.h"
#include "CNIFSilkRecieveList.h"
#include "CIFWnd.h"                               // FormatToStaticWString
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC768 (registered at 0xD73440): "CNIFSilkRecieveListSlot", sizeof 0x4E4, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFSilkRecieveListSlotRuntimeClass("CNIFSilkRecieveListSlot",
                                                        CNIFSilkRecieveListSlot::CreateObject,
                                                        CNIFSilkRecieveListSlot::DestroyObject,
                                                        &g_CNIFBarWndRuntimeClass,
                                                        sizeof(CNIFSilkRecieveListSlot), 0);

// 0xDCD4CC: the CNIFSilkRecieveListSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFSilkRecieveListSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFSilkRecieveListSlot::OnBindControls)   // 0x7ED4E0
END_MSGMAP()

// 0x7E9C30
CNIFSilkRecieveListSlot::CNIFSilkRecieveListSlot()   // : CNIFBarWnd() (0x472480)
{
}

// 0x7E9C60: nothing of its own; then ~CNIFBarWnd.
CNIFSilkRecieveListSlot::~CNIFSilkRecieveListSlot()
{
}

// 0x7EA1D0
CNIFSilkRecieveListSlot* CNIFSilkRecieveListSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFSilkRecieveListSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFSilkRecieveListSlot();
}

// 0x7E9B50
void CNIFSilkRecieveListSlot::DestroyObject(CNIFSilkRecieveListSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFSilkRecieveListSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7E9C50)
void* CNIFSilkRecieveListSlot::GetClassMetadataAddress()
{
    return &g_CNIFSilkRecieveListSlotRuntimeClass;
}

// slot 1 (0x7EA1C0): the dword at record+0x0C (0xEEC774).
INT_PTR CNIFSilkRecieveListSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFSilkRecieveListSlotRuntimeClass.pParent;
}

// slot 3 (0x7E9C20)
void* CNIFSilkRecieveListSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFSilkRecieveListSlotMessageMap;
}

// 0x7ED4E0
int CNIFSilkRecieveListSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    if ( GetParent()->IsKindOf(&g_CNIFSilkBuyListRuntimeClass) )
        static_cast<CNIFSilkBuyList*>(GetParent())->RegisterSlot(this);
    else if ( GetParent()->IsKindOf(&g_CNIFSilkRecieveListRuntimeClass) )
        static_cast<CNIFSilkRecieveList*>(GetParent())->RegisterSlot(this);
    return 0;
}

// 0x7E9C80
void CNIFSilkRecieveListSlot::ClearColumns()
{
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_1))->SetText(L"");
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_2))->SetText(L"");
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_3))->SetText(L"");
}

// 0x7EA310
void CNIFSilkRecieveListSlot::SetRow(WORD wNumber, DWORD dwAmount, DWORD dwDate)
{
    const int nYear   = 2000 + (int)(dwDate & 0x3F);
    const int nMonth  = (int)((dwDate >> 6) & 0x0F);
    const int nDay    = (int)((dwDate >> 10) & 0x1F);
    const int nHour   = (int)((dwDate >> 15) & 0x1F);
    const int nMinute = (int)((dwDate >> 20) & 0x3F);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_1))->SetText(FormatToStaticWString(L"%03d", (int)wNumber));
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_2))->SetText(FormatToStaticWString(L"%d", dwAmount));
    static_cast<CNIFWnd*>(FindChildById(CONTROL_COLUMN_3))->SetText(
        FormatToStaticWString(L"%4d/%02d/%02d %02d:%02d", nYear, nMonth, nDay, nHour, nMinute));
}
