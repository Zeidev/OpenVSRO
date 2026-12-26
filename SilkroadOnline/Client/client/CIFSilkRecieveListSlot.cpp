#include "CIFSilkRecieveListSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC5C8 (registered at 0xD72AC0): "CIFSilkRecieveListSlot", sizeof 0x508, base CIFBarWnd.
SGWndRuntimeClass g_CIFSilkRecieveListSlotRuntimeClass("CIFSilkRecieveListSlot",
                                                       CIFSilkRecieveListSlot::CreateObject,
                                                       CIFSilkRecieveListSlot::DestroyObject,
                                                       &g_CIFBarWndRuntimeClass,
                                                       sizeof(CIFSilkRecieveListSlot), 0);

namespace
{
    const char* const s_szLayout     = "resinfo\\ifsilkrecievelistslot.txt";
    const int         ALIGN_CENTRE   = 1;      // text-board layout value: centred
    const int         YEAR_BASE      = 2000;   // the packed year counts from 2000
}

// 0x7D6950
CIFSilkRecieveListSlot::CIFSilkRecieveListSlot()   // : CIFBarWnd() (0x8146E0)
{
}

// 0x7D6980 (scalar deleting 0x7D6AF0, CTextBoard thunk 0x7D6A00)
CIFSilkRecieveListSlot::~CIFSilkRecieveListSlot()
{
    // ~CIFBarWnd (0x814B60) - implicit.
}

// 0x7D6A80
CIFSilkRecieveListSlot* CIFSilkRecieveListSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSilkRecieveListSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSilkRecieveListSlot();
}

// 0x7D6930
void CIFSilkRecieveListSlot::DestroyObject(CIFSilkRecieveListSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSilkRecieveListSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D6970)
void* CIFSilkRecieveListSlot::GetClassMetadataAddress()
{
    return &g_CIFSilkRecieveListSlotRuntimeClass;
}

// slot 1 (0x7D6A70): the dword at record+0x0C (0xEEC5D4).
INT_PTR CIFSilkRecieveListSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSilkRecieveListSlotRuntimeClass.pParent;
}

// slot 10 (0x7D6C70)
char CIFSilkRecieveListSlot::OnCreate(int nParam)
{
    CIFBarWnd::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// 0x7D69A0
void CIFSilkRecieveListSlot::ClearRow()
{
    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_SILK, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_TIME, true)->SetText(L"");
}

// 0x7D6B10
void CIFSilkRecieveListSlot::SetRow(WORD wNumber, DWORD dwSilk, DWORD dwPackedTime)
{
    const int nYear   = (dwPackedTime & 0x3F) + YEAR_BASE;
    const int nMonth  = (dwPackedTime >> 6) & 0x0F;
    const int nDay    = (dwPackedTime >> 10) & 0x1F;
    const int nHour   = (dwPackedTime >> 15) & 0x1F;
    const int nMinute = (dwPackedTime >> 20) & 0x3F;

    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetLayoutValue1(ALIGN_CENTRE);
    m_resource.FindValueByKey(CONTROL_SILK, true)->SetLayoutValue1(ALIGN_CENTRE);
    m_resource.FindValueByKey(CONTROL_TIME, true)->SetLayoutValue1(ALIGN_CENTRE);

    m_resource.FindValueByKey(CONTROL_NUMBER, true)->SetText(FormatToStaticWString(L"%03d", wNumber));
    m_resource.FindValueByKey(CONTROL_SILK, true)->SetText(FormatToStaticWString(L"%d", dwSilk));
    m_resource.FindValueByKey(CONTROL_TIME, true)->SetText(
        FormatToStaticWString(L"%4d/%02d/%02d %02d:%02d", nYear, nMonth, nDay, nHour, nMinute));
}
