#include "CIFJobContributionRankSlot.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- free text helpers (unported) ---
#include "TextUtil.h"   // FormatInt / FormatInt64Grouped / WStringLessNoCase

// --- runtime-class record ---
// 0x00EEBA34 (registered at 0xD70390): "CIFJobContributionRankSlot", sizeof 0x508, base CIFBarWnd.
SGWndRuntimeClass g_CIFJobContributionRankSlotRuntimeClass("CIFJobContributionRankSlot",
                                                           CIFJobContributionRankSlot::CreateObject,
                                                           CIFJobContributionRankSlot::DestroyObject,
                                                           &g_CIFBarWndRuntimeClass,
                                                           sizeof(CIFJobContributionRankSlot), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifjobcontributionrankslot.txt";
    const int         THOUSANDS  = 3;
}

// 0x74C750
CIFJobContributionRankSlot::CIFJobContributionRankSlot()   // : CIFBarWnd() (0x8146E0)
{
}

// 0x74C780 (scalar deleting 0x74C8B0, CTextBoard thunk 0x74C820)
CIFJobContributionRankSlot::~CIFJobContributionRankSlot()
{
    // ~CIFBarWnd (0x814B60) - implicit.
}

// 0x74C840
CIFJobContributionRankSlot* CIFJobContributionRankSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFJobContributionRankSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFJobContributionRankSlot();
}

// 0x74C730
void CIFJobContributionRankSlot::DestroyObject(CIFJobContributionRankSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFJobContributionRankSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x74C770)
void* CIFJobContributionRankSlot::GetClassMetadataAddress()
{
    return &g_CIFJobContributionRankSlotRuntimeClass;
}

// slot 1 (0x74C830): the dword at record+0x0C (0xEEBA40).
INT_PTR CIFJobContributionRankSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFJobContributionRankSlotRuntimeClass.pParent;
}

// slot 10 (0x74CA40)
char CIFJobContributionRankSlot::OnCreate(int nParam)
{
    CIFBarWnd::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    return 1;
}

// 0x74C7A0
void CIFJobContributionRankSlot::ClearRow()
{
    m_resource.FindValueByKey(CONTROL_RANK, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(L"");
    m_resource.FindValueByKey(CONTROL_POINTS, true)->SetText(L"");
}

// 0x74C8D0
void CIFJobContributionRankSlot::SetRow(BYTE byRank, LWString strName, BYTE byLevel, DWORD dwPoints)
{
    m_resource.FindValueByKey(CONTROL_RANK, true)->SetText(FormatToStaticWString(L"%d", byRank));
    m_resource.FindValueByKey(CONTROL_NAME, true)->SetText(FormatToStaticWString(L"%s", strName.c_str()));
    m_resource.FindValueByKey(CONTROL_LEVEL, true)->SetText(FormatToStaticWString(L"%d", byLevel));
    CIFWnd* pPoints = m_resource.FindValueByKey(CONTROL_POINTS, true);
    LWString strPoints = FormatInt(dwPoints, THOUSANDS, 0);
    pPoints->SetText(FormatToStaticWString(L"%s", strPoints.c_str()));
}
