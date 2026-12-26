#include "CIFGuildMasterElectionSlot.h"
#include "CIFStatic.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEB2E8 (registered at 0xD6EA10): "CIFGuildMasterElectionSlot", sizeof 0x380, base CIFWnd.
SGWndRuntimeClass g_CIFGuildMasterElectionSlotRuntimeClass("CIFGuildMasterElectionSlot", CIFGuildMasterElectionSlot::CreateObject, CIFGuildMasterElectionSlot::DestroyObject,
                                   &g_CIFWndRuntimeClass, sizeof(CIFGuildMasterElectionSlot), 0);

// 0xDAFEB0: the CIFGuildMasterElectionSlot message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFGuildMasterElectionSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFGuildMasterElectionSlot::OnSelectionClick)   // 0x7098A0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifguildmasterelectionslot.txt";
}

// 0x709720
CIFGuildMasterElectionSlot::CIFGuildMasterElectionSlot()   // : CIFWnd() (0x654520)
{
    m_pCheckBox     = NULL;
    m_pName         = NULL;
    m_pVotes        = NULL;
    m_dwCandidateId = 0;
}

// 0x709770: ~CIFWnd (0x653720).
CIFGuildMasterElectionSlot::~CIFGuildMasterElectionSlot()
{
}

// 0x709810
CIFGuildMasterElectionSlot* CIFGuildMasterElectionSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGuildMasterElectionSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGuildMasterElectionSlot();
}

// 0x7096F0
void CIFGuildMasterElectionSlot::DestroyObject(CIFGuildMasterElectionSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGuildMasterElectionSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x709760)
void* CIFGuildMasterElectionSlot::GetClassMetadataAddress()
{
    return &g_CIFGuildMasterElectionSlotRuntimeClass;
}

// slot 1 (0x709800): the dword at record+0x0C.
INT_PTR CIFGuildMasterElectionSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGuildMasterElectionSlotRuntimeClass.pParent;
}

// slot 3 (0x709710)
void* CIFGuildMasterElectionSlot::GetSharedDispatchMetadata()
{
    return &g_CIFGuildMasterElectionSlotMessageMap;
}

// slot 10 (0x709990)
char CIFGuildMasterElectionSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pName     = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pVotes    = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_VOTES, true));
    m_pCheckBox = static_cast<CIFCheckBox*>(m_resource.FindValueByKey(CONTROL_CHECK_BOX, true));
    m_pCheckBox->SetCheckImage(LString("interface\\ifcommon\\com_checkbutton02_on.ddj"));
    m_dwCandidateId = 0;
    return 1;
}

// 0x7097C0
void CIFGuildMasterElectionSlot::SetVoteCount(int nVotes)
{
    m_pVotes->SetTextFormatted(L"%d", nVotes);
}

// 0x7098A0 (control 10)
void CIFGuildMasterElectionSlot::OnSelectionClick()
{
    CGWnd::s_pMessageSender = NULL;
    BubbleMessage(GetControlId(), 0, NULL, NULL);
}

// 0x7098D0
void CIFGuildMasterElectionSlot::SetCandidateData(DWORD dwCandidateId, LWString strName, BYTE byVotes)
{
    m_dwCandidateId = dwCandidateId;
    m_nVotes = byVotes;
    m_pCheckBox->SetChecked(0);
    m_pName->SetText(strName.c_str());
    m_pVotes->SetTextFormatted(L"%d", (int)byVotes);
}
