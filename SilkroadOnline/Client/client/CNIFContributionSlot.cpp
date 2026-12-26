#include "CNIFContributionSlot.h"
#include "CNIFStatic.h"
#include "CNIFGuildWar.h"                       // the row's parent
#include "CCharacterDependentData.h"             // g_charDependentData (0xEEEBD8)
#include "SGuildMember.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE8730 (registered at 0xD67C70): "CNIFContributionSlot", sizeof 0x4F0, base CNIFBarWnd.
SGWndRuntimeClass g_CNIFContributionSlotRuntimeClass("CNIFContributionSlot", CNIFContributionSlot::CreateObject,
                                                     CNIFContributionSlot::DestroyObject,
                                                     &g_CNIFBarWndRuntimeClass, sizeof(CNIFContributionSlot), 0);

// 0xD91E1C: the CNIFContributionSlot message map (base CNIFWnd's 0xE15F38, entries 0xEB2508): one
// handler, OnBindControls (0x5B2FE0), stored by the dynamic initializer 0xD67C80; the dispatcher is
// CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CNIFContributionSlot, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFContributionSlot::OnBindControls)   // 0x5B2FE0
END_MSGMAP()

namespace
{
    enum
    {
        CONTROL_NAME     = 503,
        CONTROL_VALUE_3C = 504,
        CONTROL_VALUE_30 = 505,
    };

    const wchar_t* const kNumberFormat = L"%d";   // 0xE18B1C
}

// 0x5AD8D0
CNIFContributionSlot::CNIFContributionSlot()   // : CNIFBarWnd() (0x472480)
{
    // The three columns are set by OnBindControls.
}

// 0x5AD900 (scalar deleting 0x5AE250, CNIFTextBoard thunk 0x5AE100)
CNIFContributionSlot::~CNIFContributionSlot()
{
    // ~CNIFBarWnd (0x472540) - implicit.
}

// 0x5AE1B0
CNIFContributionSlot* CNIFContributionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFContributionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFContributionSlot();
}

// 0x5AD750
void CNIFContributionSlot::DestroyObject(CNIFContributionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFContributionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5AD8F0)
void* CNIFContributionSlot::GetClassMetadataAddress()
{
    return &g_CNIFContributionSlotRuntimeClass;
}

// slot 1 (0x5AE1A0): the dword at record+0x0C.
INT_PTR CNIFContributionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFContributionSlotRuntimeClass.pParent;
}

// slot 3 (0x5AD8C0)
void* CNIFContributionSlot::GetSharedDispatchMetadata()
{
    return &g_CNIFContributionSlotMessageMap;
}

// 0x5B2FE0
int CNIFContributionSlot::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pName    = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pLevel = static_cast<CNIFStatic*>(FindChildById(CONTROL_VALUE_3C));
    m_pDonatedPoints = static_cast<CNIFStatic*>(FindChildById(CONTROL_VALUE_30));
    m_pName->SetVisible(0);
    m_pLevel->SetVisible(0);
    m_pDonatedPoints->SetVisible(0);
    static_cast<CNIFGuildWar*>(GetParent())->RegisterContributionSlot(this);
    return 0;
}

// 0x5AE590
void CNIFContributionSlot::SetMember(DWORD dwMemberId)
{
    if ( !dwMemberId )
    {
        m_pName->SetVisible(0);
        m_pLevel->SetVisible(0);
        m_pDonatedPoints->SetVisible(0);
        return;
    }

    const SGuildMember* pMember = g_charDependentData.FindGuildMember(dwMemberId);
    m_pName->SetText(pMember->strName.c_str());
    m_pLevel->SetTextFormatted(kNumberFormat, pMember->dwRank);
    m_pDonatedPoints->SetTextFormatted(kNumberFormat, pMember->dwDonatedPoints);
    m_pName->SetVisible(1);
    m_pLevel->SetVisible(1);
    m_pDonatedPoints->SetVisible(1);
}
