#include "CIFJobRankSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBA74 (registered at 0xD70440): "CIFJobRankSlot", sizeof 0x508, base CIFBarWnd.
SGWndRuntimeClass g_CIFJobRankSlotRuntimeClass("CIFJobRankSlot",
                                               CIFJobRankSlot::CreateObject,
                                               CIFJobRankSlot::DestroyObject,
                                               &g_CIFBarWndRuntimeClass,
                                               sizeof(CIFJobRankSlot), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifjobrankslot.txt";
}

// 0x74D3F0
CIFJobRankSlot::CIFJobRankSlot()   // : CIFBarWnd() (0x8146E0)
{
}

// 0x74D420 (scalar deleting 0x74D570, CTextBoard thunk 0x74D4E0)
CIFJobRankSlot::~CIFJobRankSlot()
{
    // ~CIFBarWnd (0x814B60) - implicit.
}

// 0x74D500
CIFJobRankSlot* CIFJobRankSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFJobRankSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFJobRankSlot();
}

// 0x74D3D0
void CIFJobRankSlot::DestroyObject(CIFJobRankSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFJobRankSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x74D410)
void* CIFJobRankSlot::GetClassMetadataAddress()
{
    return &g_CIFJobRankSlotRuntimeClass;
}

// slot 1 (0x74D4F0): the dword at record+0x0C (0xEEBA80).
INT_PTR CIFJobRankSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFJobRankSlotRuntimeClass.pParent;
}

// slot 10 (0x74D720)
char CIFJobRankSlot::OnCreate(int nParam)
{
    CIFBarWnd::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// 0x74D440
void CIFJobRankSlot::ClearRow()
{
    m_resource.FindValueByKey(CONTROL_RANK, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_PERCENT, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_SECOND, true)->SetText(L"");
}

// 0x74D590
void CIFJobRankSlot::SetRow(BYTE byRank, LWString strName, BYTE byLevel, BYTE byPercent, LWString strSecond)
{
    m_resource.FindValueByKey(CONTROL_RANK, true)->SetText(FormatToStaticWString(L"%d", byRank));
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(FormatToStaticWString(L"%s", strName.c_str()));
    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(FormatToStaticWString(L"%d", byLevel));
    m_resource.FindValueByKey(CONTROL_PERCENT, true)->SetText(FormatToStaticWString(L"%d%%", byPercent));
    m_resource.FindValueByKey(CONTROL_SECOND, true)->SetText(FormatToStaticWString(L"%s", strSecond.c_str()));
}
