#include "CIFContributionSlot.h"
#include "CIFStatic.h"                          // the number labels (g_CIFStaticRuntimeClass)
#include "SGWndRuntimeClass.h"
#include "CCharacterDependentData.h"            // g_charDependentData (0x00EEEBD8)
#include "SGuildMember.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB4D0 (registered at 0xD6F160): "CIFContributionSlot", sizeof 0x514, base CIFBarWnd.
SGWndRuntimeClass g_CIFContributionSlotRuntimeClass("CIFContributionSlot",
                                                    CIFContributionSlot::CreateObject,
                                                    CIFContributionSlot::DestroyObject,
                                                    &g_CIFBarWndRuntimeClass,
                                                    sizeof(CIFContributionSlot), 0);

namespace
{
    const int CMD_CLICK      = 0;
    const int LABEL_WIDTH    = 103;   // the name label's size ...
    const int LABEL_HEIGHT   = 15;
    const int LABEL_SHIFT_X  = 32;    // ... and its move from the bar's layout position
    const int LABEL_SHIFT_Y  = 6;
    const int ALIGN_CENTRE   = 1;     // text-board layout value: centred
}

// 0x7125B0
CIFContributionSlot::CIFContributionSlot()   // : CIFBarWnd() (0x8146E0)
{
    m_dwMemberId   = 0;
    m_pLevelLabel  = NULL;
    m_pPointsLabel = NULL;
}

// 0x7125F0 (scalar deleting 0x7127A0, CTextBoard thunk 0x712710)
CIFContributionSlot::~CIFContributionSlot()
{
    // ~CIFBarWnd (0x814B60) - implicit.
}

// 0x712730
CIFContributionSlot* CIFContributionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFContributionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFContributionSlot();
}

// 0x712590
void CIFContributionSlot::DestroyObject(CIFContributionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFContributionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7125E0)
void* CIFContributionSlot::GetClassMetadataAddress()
{
    return &g_CIFContributionSlotRuntimeClass;
}

// slot 1 (0x712720): the dword at record+0x0C (0xEEB4DC).
INT_PTR CIFContributionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFContributionSlotRuntimeClass.pParent;
}

// slot 10 (0x712610)
char CIFContributionSlot::OnCreate(int nParam)
{
    CIFBarWnd::OnCreate(nParam);

    m_pLabel->SetExtentAlias(LABEL_WIDTH, LABEL_HEIGHT);
    POINT ptLabel;
    m_pLabel->GetPosition(&ptLabel);
    m_pLabel->MoveTo(ptLabel.x + LABEL_SHIFT_X, ptLabel.y + LABEL_SHIFT_Y);
    m_pLabel->SetLayoutValue1(ALIGN_CENTRE);

    RECT rcLevel = { 185, 6, 34, 15 };    // {x, y, cx, cy}
    m_pLevelLabel = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcLevel,
                                                             CONTROL_LEVEL, 0));
    RECT rcPoints = { 263, 6, 112, 15 };
    m_pPointsLabel = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcPoints,
                                                              CONTROL_POINTS, 0));
    return 1;
}

// slot 29 (0x7126F0)
int CIFContributionSlot::StubReturnZero29(int /*nFlags*/, int /*x*/, int /*y*/)
{
    BubbleMessage(GetControlId(), CMD_CLICK, NULL, NULL);
    return 1;
}

// 0x7127C0
void CIFContributionSlot::SetMember(DWORD dwMemberId)
{
    SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
    if ( !pMember )
        return;
    m_pLabel->SetText(pMember->strName.c_str());
    m_pLevelLabel->SetTextFormatted(L"%d", pMember->dwRank);
    m_pPointsLabel->SetTextFormatted(L"%d", pMember->dwDonatedPoints);
    m_dwMemberId = dwMemberId;
}
