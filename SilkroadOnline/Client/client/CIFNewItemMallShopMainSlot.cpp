#include "CIFNewItemMallShopMainSlot.h"
#include "CIFNewItemMall.h"
#include "CIFStatic.h"
#include "CGInterface.h"                        // g_pCGInterface->GetNewItemMallWnd
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/MallItemMenuListData.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC688 (registered at 0xD72F90): "CIFNewItemMallShopMainSlot", sizeof 0x38C, base CIFWnd.
SGWndRuntimeClass g_CIFNewItemMallShopMainSlotRuntimeClass("CIFNewItemMallShopMainSlot",
                                                           CIFNewItemMallShopMainSlot::CreateObject,
                                                           CIFNewItemMallShopMainSlot::DestroyObject,
                                                           &g_CIFWndRuntimeClass,
                                                           sizeof(CIFNewItemMallShopMainSlot), 0);

namespace
{
    const char* const s_szLayout     = "resinfo\\ifnewitemmallshopmainslot.txt";
    const char* const s_szTabOn      = "interface\\mall\\mall_item_tab_on.ddj";
    const char* const s_szTab        = "interface\\mall\\mall_item_tab.ddj";
    const char* const s_szDisable    = "_disable";
    const char* const s_szDdj        = ".ddj";

    const int   kFontStateDisabled = 3;

    // The value message's two pointers (the handlers read nothing from them here).
    struct SClickMessage
    {
        int*  pArgument;   // +0x00
        int*  pInfo;       // +0x04
    };
    C_ASSERT(sizeof(SClickMessage) == 8);

    // "name.ddj" -> "name_disable.ddj"
    void ToDisabledPicture(LString* pstrName)
    {
        *pstrName = pstrName->substr(0, pstrName->size() - 4);
        *pstrName = *pstrName + s_szDisable + s_szDdj;
    }
}

// 0x7DFC90
CIFNewItemMallShopMainSlot::CIFNewItemMallShopMainSlot()   // : CIFWnd() (0x654520), m_listSubSlots
    : m_bSelected(0)
    , m_bEnabled(0)
{
    // The controls and m_pMenu are set by OnCreate / SetMenu, as in the original.
}

// 0x7DFB60 (scalar deleting 0x7DFC30)
CIFNewItemMallShopMainSlot::~CIFNewItemMallShopMainSlot()
{
    // m_listSubSlots (cleared, its head freed), then ~CIFWnd (0x653720) - implicit. The buttons are
    // windows of the shop panel and are not deleted here.
}

// 0x7DFD10
CIFNewItemMallShopMainSlot* CIFNewItemMallShopMainSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemMallShopMainSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemMallShopMainSlot();
}

// 0x7DF760
void CIFNewItemMallShopMainSlot::DestroyObject(CIFNewItemMallShopMainSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemMallShopMainSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7DFBA0)
void* CIFNewItemMallShopMainSlot::GetClassMetadataAddress()
{
    return &g_CIFNewItemMallShopMainSlotRuntimeClass;
}

// slot 1 (0x7DFBC0): the dword at record+0x0C (0xEEC694).
INT_PTR CIFNewItemMallShopMainSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemMallShopMainSlotRuntimeClass.pParent;
}

// slot 10 (0x7DFF00)
char CIFNewItemMallShopMainSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pName = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pIcon = m_resource.FindValueByKey(CONTROL_ICON, true);
    SetSelected(0);
    return 1;
}

// slot 17 (0x7DF8D0)
char CIFNewItemMallShopMainSlot::DispatchInputTree(MSG* pMsg)
{
    if ( pMsg->message == WM_LBUTTONDOWN )
    {
        SetCapture();
        return 1;
    }
    if ( pMsg->message != WM_LBUTTONUP || !IsCapture() )
        return 0;
    ReleaseCapture();
    CIFNewItemMall* pMall = static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd());
    if ( m_bEnabled && !pMall->m_dwPendingPurchase )
        NotifyClicked();
    return 1;
}

// 0x7DFD80
void CIFNewItemMallShopMainSlot::SetSelected(BYTE bSelected)
{
    m_bSelected = bSelected;
    SetPrimaryTextureName(LString(bSelected ? s_szTabOn : s_szTab), 0, 0);
}

// 0x7DF890
void CIFNewItemMallShopMainSlot::NotifyClicked()
{
    // The original passes two pointers to uninitialised locals.
    int nArgument = 0;
    int nInfo = 0;
    SClickMessage msg;
    msg.pArgument = &nArgument;
    msg.pInfo = &nInfo;
    s_pMessageSender = NULL;   // a new message chain
    BubbleMessage(GetControlId(), MSG_MAINSLOT_CLICKED, reinterpret_cast<const MSG*>(&msg), NULL);
}

// 0x7DFFF0
void CIFNewItemMallShopMainSlot::SetMenu(BYTE byMenuId, BYTE bEnabled, LString strTab, LString strIcon)
{
    m_pMenu = &g_GlobalDataManager.FindMallItemMenu(byMenuId)->m_Data;   // GetData 0x97FAD0 (inline)
    m_bEnabled = bEnabled;
    m_pName->SetText(g_TextStringManager.GetText(m_pMenu->strColumn4StrID)->c_str());
    if ( strTab.find('.') == LString::npos || strIcon.find('.') == LString::npos )
        return;

    if ( m_bEnabled )
    {
        SetPrimaryTextureName(strTab, 0, 0);
        m_pIcon->SetPrimaryTextureName(strIcon, 0, 0);
        return;
    }
    ToDisabledPicture(&strTab);
    ToDisabledPicture(&strIcon);
    SetPrimaryTextureName(strTab, 0, 0);
    m_pIcon->SetPrimaryTextureName(strIcon, 0, 0);
    m_pName->FontTexture().SelectState(kFontStateDisabled);
}

// 0x7E03D0
void CIFNewItemMallShopMainSlot::AddSubSlot(CIFNewItemMallShopSubSlot* pSubSlot)
{
    if ( pSubSlot )
        m_listSubSlots.push_back(pSubSlot);
}
