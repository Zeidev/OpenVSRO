#include "CIFGGMainSlot.h"
#include "CIFDropDownButton.h"                    // the expand button (SetExpanded / SetExpandedPicture)
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/GameGuideData.h"                 // CGameGuideData / SGameGuideRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBEC0 (registered at 0xD70CF0): "CIFGGMainSlot", sizeof 0x380, base CIFWnd.
SGWndRuntimeClass g_CIFGGMainSlotRuntimeClass("CIFGGMainSlot",
                                              CIFGGMainSlot::CreateObject,
                                              CIFGGMainSlot::DestroyObject,
                                              &g_CIFWndRuntimeClass,
                                              sizeof(CIFGGMainSlot), 0);

// 0xDB7C0C: the CIFGGMainSlot message map (static data of the original).
BEGIN_MSGMAP(CIFGGMainSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFGGMainSlot::NotifyIndexClicked)   // 0x765EA0
END_MSGMAP()

namespace
{
    const char* const s_szLayout       = "resinfo\\ifggmainslot.txt";
    const char* const s_szRowPicture   = "interface\\guide\\gd_index.ddj";
    const char* const s_szButtonOpen   = "interface\\guide\\gd_index_button_open.ddj";
    const char* const s_szButtonClose  = "interface\\guide\\gd_index_button_close.ddj";

    // The argument block of the row's notification (the menu's handler reads neither).
    struct SIndexClickMessage
    {
        const void* pInfo;
        const void* pArgument;
    };
}

// 0x765D60
CIFGGMainSlot::CIFGGMainSlot()   // : CIFWnd() (0x654520)
{
    m_bExpanded = 0;
    m_dwGuideId = 0;
    m_pRecord = NULL;
}

// 0x765DA0 (scalar deleting 0x765E80)
CIFGGMainSlot::~CIFGGMainSlot()
{
    // ~CIFWnd (0x653720) - implicit.
}

// 0x765E10
CIFGGMainSlot* CIFGGMainSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGGMainSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGGMainSlot();
}

// 0x765D30
void CIFGGMainSlot::DestroyObject(CIFGGMainSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGGMainSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x765D90)
void* CIFGGMainSlot::GetClassMetadataAddress()
{
    return &g_CIFGGMainSlotRuntimeClass;
}

// slot 1 (0x765E00): the dword at record+0x0C (0xEEBECC).
INT_PTR CIFGGMainSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGGMainSlotRuntimeClass.pParent;
}

// slot 3 (0x765D50)
void* CIFGGMainSlot::GetSharedDispatchMetadata()
{
    return &g_CIFGGMainSlotMessageMap;
}

// slot 10 (0x766020)
char CIFGGMainSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    m_pExpandButton = m_resource.FindValueByKey(CONTROL_EXPAND_BUTTON, true);
    static_cast<CIFDropDownButton*>(m_pExpandButton)->SetExpandedPicture(LString(s_szButtonOpen));
    SetExpanded(0);
    return 1;
}

// slot 17 (0x765EE0)
char CIFGGMainSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
    {
        SetCapture();
        return 1;
    }
    if ( pMsg->message == WM_LBUTTONUP && IsCapture() )
    {
        ReleaseCapture();
        NotifyIndexClicked();
        return 1;
    }
    return 0;
}

// 0x765EA0
void CIFGGMainSlot::NotifyIndexClicked()
{
    BYTE byInfo, byArgument;
    SIndexClickMessage msg;
    msg.pInfo = &byInfo;
    msg.pArgument = &byArgument;
    CGWnd::s_pMessageSender = NULL;
    BubbleMessage(GetControlId(), MSG_INDEX_CLICKED, reinterpret_cast<const MSG*>(&msg), NULL);
}

// 0x765F30
void CIFGGMainSlot::SetGuideId(DWORD dwGuideId)
{
    m_dwGuideId = dwGuideId;
    m_pRecord = g_GlobalDataManager.FindGameGuide(dwGuideId)->GetData();
    m_pTitle->SetText(g_TextStringManager.GetText(m_pRecord->strTitleStrID)->c_str());
    SetPrimaryTextureName(LString(s_szRowPicture), 0, 0);
}

// 0x765FC0
void CIFGGMainSlot::SetExpanded(BYTE bExpanded)
{
    m_bExpanded = bExpanded;
    m_pExpandButton->SetPrimaryTextureName(LString(bExpanded ? s_szButtonOpen : s_szButtonClose), 0, 0);
}

// 0x765DE0
void CIFGGMainSlot::SetButtonExpanded(BYTE bExpanded)
{
    static_cast<CIFDropDownButton*>(m_pExpandButton)->SetExpanded(bExpanded);
}
