#include "client/ClientNet.h"                 // winsock2.h before windows.h (CInterfaceNetSender.h)
#include "CIFDelayInfo.h"
#include "CIFDelayGaugeBoard.h"
#include "CIFGauge.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CQuestData.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CSkillData.h"                    // CSkillData / SSkillRecord
#include "CInterfaceNetSender.h"            // g_InterfaceNetSender
#include "SGWndRuntimeClass.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class records ---
// 0x00EEC1C8 (registered at 0xD71B80): "CIFDelayInfo", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFDelayInfoRuntimeClass("CIFDelayInfo", CIFDelayInfo::CreateObject,
                                             CIFDelayInfo::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFDelayInfo), 0);

// 0xDBCC08: the CIFDelayInfo message map {base map: CIFWnd's, entries 0xEBF008}: its one entry ->
// CancelDelay 0x7B1A10 (stored by the dynamic initializer 0xD71BB0); the dispatcher is the unported
// 0xB92790.
BEGIN_MSGMAP(CIFDelayInfo, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFDelayInfo::CancelDelay)   // 0x7B1A10
END_MSGMAP()

namespace
{
    const char* const s_szDelayInfoLayout = "resinfo\\ifdelayinfo.txt";

    const char* const s_szGaugeReturn     = "interface\\ifcommon\\com_casting_gauge_return.ddj";
    const char* const s_szGaugeCollection = "interface\\ifcommon\\com_casting_gauge_collection.ddj";

    const wchar_t* const s_szQuestNamePrefix = L"SN_";                              // 0xD99E08
    const wchar_t* const s_szGuildRecallText = L"UIIT_MSG_GUILD_RECALL_MESSAGE";    // 0xDBCD38

    const DWORD TARGETING_DELAY_MS = 5000;
    const int   WND_DELAY_GAUGE    = 40;       // CGInterface window: CIFDelayGaugeBoard (0x7994D0)

    CIFDelayGaugeBoard* DelayGaugeBoard()
    {
        return static_cast<CIFDelayGaugeBoard*>(g_pCGInterface->m_windows.FindValueByKey(WND_DELAY_GAUGE, true));
    }
}

// 0x7B1900
CIFDelayInfo::CIFDelayInfo()   // : CIFWnd() (0x654520)
{
    m_byKind = 0;
    m_dwArg  = 0;
    // m_dwRemaining / m_dwDuration / the controls are set by OnCreate / SetupByType.
}

// 0x7B1940 (scalar deleting 0x7B1B50)
CIFDelayInfo::~CIFDelayInfo()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x7B1AE0
CIFDelayInfo* CIFDelayInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFDelayInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFDelayInfo();
}

// 0x7B18D0
void CIFDelayInfo::DestroyObject(CIFDelayInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFDelayInfo();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7B1930)
void* CIFDelayInfo::GetClassMetadataAddress()
{
    return &g_CIFDelayInfoRuntimeClass;
}

// slot 1 (0x7B1AD0): the dword at record+0x0C (0xEEC1D4).
INT_PTR CIFDelayInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFDelayInfoRuntimeClass.pParent;
}

// slot 3 (0x7B18F0)
void* CIFDelayInfo::GetSharedDispatchMetadata()
{
    return &g_CIFDelayInfoMessageMap;
}

// slot 10 (0x7B1B70)
char CIFDelayInfo::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szDelayInfoLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pGauge   = static_cast<CIFGauge*>(m_resource.FindValueByKey(CONTROL_GAUGE, true));
    m_pCancel  = m_resource.FindValueByKey(CONTROL_CANCEL, true);
    m_pCaption = m_resource.FindValueByKey(CONTROL_CAPTION, true);
    return 1;
}

// slot 12 (0x7B1960)
void CIFDelayInfo::UpdateChildrenAndOrder()
{
    if ( !m_dwRemaining )
        return;
    if ( m_dwRemaining > g_dwElapsedTime )
    {
        m_dwRemaining -= g_dwElapsedTime;
    }
    else
    {
        m_dwRemaining = 0;
        DelayGaugeBoard()->OnDelayExpired(m_byKind);
    }
    float fFill = (float)((double)(m_dwDuration - m_dwRemaining) / (double)m_dwDuration);
    m_pGauge->m_fTarget  = fFill;
    m_pGauge->m_fCurrent = m_pGauge->m_fTarget;
}

// 0x7B1A10
void CIFDelayInfo::CancelDelay()
{
    g_InterfaceNetSender.SendCastingCancel(m_byKind, m_dwArg);
    if ( m_byKind != DELAY_TARGETING && m_byKind != DELAY_SILK_MALL )
        return;
    DelayGaugeBoard()->RemoveDelay(m_byKind);
    g_pCGInterface->ClearTargetHighlights();
    g_pCGInterface->SetTargetingMode(0);
    g_pCGInterface->m_nTargetingContext = -1;   // inline 0x7792B0
}

// 0x7B1BF0
void CIFDelayInfo::SetupByType(BYTE byKind, DWORD dwArg, DWORD dwSeconds)
{
    m_byKind = byKind;
    m_dwArg  = dwArg;

    switch ( byKind )
    {
    case DELAY_TELEPORT_ITEM:
    {
        m_pGauge->SetPrimaryTextureName(LString(s_szGaugeReturn), 0, 0);
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwArg);
        m_pCaption->SetText(g_TextStringManager.GetText(pItem->strNameStrID)->c_str());
        SetDuration(pItem->adwParamType[0]);
        break;
    }
    case DELAY_OPERATION:
    {
        m_pGauge->SetPrimaryTextureName(LString(s_szGaugeCollection), 0, 0);
        // The quest record (GetQuestRecord) starts at the quest's id; its code name follows.
        LWString strKey = s_szQuestNamePrefix + g_GlobalDataManager.FindQuest(dwArg)->m_strCodeName;
        m_pCaption->SetText(g_TextStringManager.GetText(strKey)->c_str());
        SetDuration(1000 * dwSeconds);
        break;
    }
    case DELAY_GUILD_RECALL:
        m_pGauge->SetPrimaryTextureName(LString(s_szGaugeReturn), 0, 0);
        m_pCaption->SetText(g_TextStringManager.GetText(s_szGuildRecallText)->c_str());
        SetDuration(1000 * dwSeconds);
        break;
    case DELAY_TARGETING:
    {
        m_pGauge->SetPrimaryTextureName(LString(s_szGaugeReturn), 0, 0);
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwArg);
        m_pCaption->SetText(g_TextStringManager.GetText(pItem->strNameStrID)->c_str());
        SetDuration(TARGETING_DELAY_MS);
        break;
    }
    case DELAY_SILK_MALL:
    {
        m_pGauge->SetPrimaryTextureName(LString(s_szGaugeReturn), 0, 0);
        SItemRecord* pItem = g_GlobalDataManager.GetItemData(dwArg);
        m_pCaption->SetText(g_TextStringManager.GetText(pItem->strNameStrID)->c_str());
        // The duration: the third param of the skill the item's first reference links.
        // 0x7B1BF0 (case 4): the original dereferences begin() through the checked iterator; an
        // empty list throws std::out_of_range. at(0) reproduces that throw deterministically.
        CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(pItem->pSpecialItemRefs->at(0).dwLinkedId);
        SetDuration(pSkill->GetRecord()->anParam[2]);
        break;
    }
    default:
        return;
    }

    // The gauge starts empty with the whole delay to run.
    m_dwRemaining = m_dwDuration;
    m_pGauge->m_fCurrent = 0.0f;
    m_pGauge->m_fTarget  = 0.0f;
}
