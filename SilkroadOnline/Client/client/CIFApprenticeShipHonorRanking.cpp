#include "CIFApprenticeShipHonorRanking.h"
#include "CIFApprenticeShipHonorSlot.h"
#include "CIFSpinButtonCtrl.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CCharacterDependentData.h"            // g_charDependentData
#include "SInvitation.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC968 (registered at 0xD73CB0): "CIFApprenticeShipHonorRanking", sizeof 0x7E8, base CIFMainFrame.
SGWndRuntimeClass g_CIFApprenticeShipHonorRankingRuntimeClass("CIFApprenticeShipHonorRanking",
                                                              CIFApprenticeShipHonorRanking::CreateObject,
                                                              CIFApprenticeShipHonorRanking::DestroyObject,
                                                              &g_CIFMainFrameRuntimeClass,
                                                              sizeof(CIFApprenticeShipHonorRanking), 0);

// 0xDD083C: the CIFApprenticeShipHonorRanking message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFApprenticeShipHonorRanking, CIFMainFrame)
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CIFApprenticeShipHonorRanking::OnPageChanged)   // 0x807E20
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CIFApprenticeShipHonorRanking::OnClickClose)    // 0x8074B0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifapprenticeshiphonorranking.txt";
}

// 0x807430
CIFApprenticeShipHonorRanking::CIFApprenticeShipHonorRanking()   // : CIFMainFrame() (0x816F20)
{
    // The rows are set by OnCreate.
    m_pPageSpin = NULL;
}

// 0x807470 (scalar deleting 0x807620)
CIFApprenticeShipHonorRanking::~CIFApprenticeShipHonorRanking()
{
}

// 0x8075B0
CIFApprenticeShipHonorRanking* CIFApprenticeShipHonorRanking::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFApprenticeShipHonorRanking));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFApprenticeShipHonorRanking();
}

// 0x807400
void CIFApprenticeShipHonorRanking::DestroyObject(CIFApprenticeShipHonorRanking* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFApprenticeShipHonorRanking();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x807460)
void* CIFApprenticeShipHonorRanking::GetClassMetadataAddress()
{
    return &g_CIFApprenticeShipHonorRankingRuntimeClass;
}

// slot 1 (0x8075A0): the dword at record+0x0C (0xEEC974).
INT_PTR CIFApprenticeShipHonorRanking::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFApprenticeShipHonorRankingRuntimeClass.pParent;
}

// slot 3 (0x807420)
void* CIFApprenticeShipHonorRanking::GetSharedDispatchMetadata()
{
    return &g_CIFApprenticeShipHonorRankingMessageMap;
}

// slot 10 (0x8079C0)
char CIFApprenticeShipHonorRanking::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("RankingListBtn"), this);
    m_resource.CreateControlsFromLayout(LString("RankingSlotList"), this);
    m_pPageSpin = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_PAGE, true));
    for ( int i = 0; i < ROW_COUNT; ++i )
        m_apRows[i] = static_cast<CIFApprenticeShipHonorSlot*>(m_resource.FindValueByKey(CONTROL_ROW_FIRST + i, true));
    return 1;
}

// slot 43 (0x807490)
char CIFApprenticeShipHonorRanking::CloseWindow()
{
    g_charDependentData.ClearInvitations();
    g_pCGInterface->ToggleApprenticeShipHonorRankWnd(0);
    return 0;
}

// 0x807E20 (control 4)
void CIFApprenticeShipHonorRanking::OnPageChanged()
{
    if ( m_pPageSpin )
        RefreshPage();
}

// 0x8074B0 (control 3)
char CIFApprenticeShipHonorRanking::OnClickClose()
{
    return CloseWindow();
}

// 0x807E30
void CIFApprenticeShipHonorRanking::RefreshRanking()
{
    LList<SInvitation*>::Type listRanking;
    g_charDependentData.CopyInvitations(listRanking);
    const int nEntries = (int)listRanking.size();
    int nPages = nEntries / ROW_COUNT;
    if ( nPages <= 0 )
        nPages = 1;
    else if ( nEntries % ROW_COUNT > 0 )
        ++nPages;
    m_pPageSpin->SetMaximum(nPages - 1);
    m_pPageSpin->SetValue(0);
    if ( nEntries )
        RefreshPage();
}

// 0x807BE0
void CIFApprenticeShipHonorRanking::RefreshPage()
{
    LList<SInvitation*>::Type listRanking;
    g_charDependentData.CopyInvitations(listRanking);

    // Skip the earlier pages; a page past the list's end leaves the rows as they are.
    LList<SInvitation*>::Type::iterator it = listRanking.begin();
    const int nSkip = ROW_COUNT * m_pPageSpin->GetValue();
    for ( int i = 0; i < nSkip; ++i )
    {
        if ( it == listRanking.end() )
            return;
        ++it;
    }

    int nRow = 0;
    for ( ; it != listRanking.end() && nRow < ROW_COUNT; ++it, ++nRow )
    {
        const SInvitation* pEntry = *it;
        m_apRows[nRow]->SetRow((BYTE)pEntry->dwValue00, pEntry->byValue04, pEntry->strName, pEntry->byValue24,
                               pEntry->byValue25, pEntry->dwValue28, pEntry->strText);
    }
    for ( ; nRow < ROW_COUNT; ++nRow )
        m_apRows[nRow]->ClearRow();
}
