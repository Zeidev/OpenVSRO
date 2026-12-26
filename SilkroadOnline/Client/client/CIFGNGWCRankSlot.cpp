#include "CIFGNGWCRankSlot.h"
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface->SendSelectTargetPacket
#include "CIGIDObject.h"                        // CIGIDObject::GetGidByName
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE78F8 (registered at 0xD65A70): "CIFGNGWCRankSlot", sizeof 0x3A0, base CIFWnd.
SGWndRuntimeClass g_CIFGNGWCRankSlotRuntimeClass("CIFGNGWCRankSlot", CIFGNGWCRankSlot::CreateObject,
                                                 CIFGNGWCRankSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                 sizeof(CIFGNGWCRankSlot), 0);

// 0xD89390: the CIFGNGWCRankSlot message map (base CIFWnd's 0xD9E6CC, its entry table 0xEE7918 holds
// only the terminator).
BEGIN_MSGMAP(CIFGNGWCRankSlot, CIFWnd)
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifgngwcrankslot.txt";
    const char* const s_szSectionCreate = "Create";
    const int         SCORE_ALIGN_RIGHT = 2;   // the score's text-board layout value 1
}

// 0x55C1F0
CIFGNGWCRankSlot::CIFGNGWCRankSlot()   // : CIFWnd() (0x654520)
{
    // The original zeroes the record's nine dwords after its name was constructed (_Myres 7 is
    // overwritten with 0 again); the rank and the score start at 0.
    m_record.byRank = 0;
    m_record.dwValue = 0;
}

// 0x55C160 (scalar deleting 0x55C250): the record's name, then ~CIFWnd (0x653720).
CIFGNGWCRankSlot::~CIFGNGWCRankSlot()
{
}

// 0x55C270
CIFGNGWCRankSlot* CIFGNGWCRankSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGNGWCRankSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGNGWCRankSlot();
}

// 0x55C080
void CIFGNGWCRankSlot::DestroyObject(CIFGNGWCRankSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGNGWCRankSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x55C1C0)
void* CIFGNGWCRankSlot::GetClassMetadataAddress()
{
    return &g_CIFGNGWCRankSlotRuntimeClass;
}

// slot 1 (0x55C1E0): the dword at record+0x0C (0xEE7904).
INT_PTR CIFGNGWCRankSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGNGWCRankSlotRuntimeClass.pParent;
}

// slot 3 (0x55C0A0)
void* CIFGNGWCRankSlot::GetSharedDispatchMetadata()
{
    return &g_CIFGNGWCRankSlotMessageMap;
}

// slot 10 (0x55C310)
char CIFGNGWCRankSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_pRank  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_RANK, true));
    m_pName  = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pScore = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SCORE, true));
    m_pScore->SetLayoutValue1(SCORE_ALIGN_RIGHT);
    m_pHighlight = m_resource.FindValueByKey(CONTROL_HIGHLIGHT, true);
    m_pHighlight->SetVisible(0);
    return 1;
}

// slot 30 (0x55C0B0)
int CIFGNGWCRankSlot::StubReturnZero30(int /*nFlags*/, int /*x*/, int /*y*/)
{
    const DWORD dwGid = CIGIDObject::GetGidByName(m_record.strName);
    if ( dwGid )
        g_pCGInterface->SendSelectTargetPacket(dwGid);
    return 1;   // the original tail-jumps into a shared `return TRUE` body
}

// 0x55C0E0
void CIFGNGWCRankSlot::SetHighlighted(bool bHighlighted)
{
    m_pHighlight->SetVisible(bHighlighted);
}

// 0x55C0F0
SGuildPositionRecord* CIFGNGWCRankSlot::GetCharacterData()
{
    if ( m_record.strName.empty() )
        return NULL;
    return &m_record;
}
