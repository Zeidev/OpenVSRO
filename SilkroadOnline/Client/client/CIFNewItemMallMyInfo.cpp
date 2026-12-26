#include "CIFNewItemMallMyInfo.h"
#include "ItemMallLinks.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CGInterface.h"                        // g_pCGInterface (the silk values)
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGame.h"                              // g_Game.m_settings
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC648 (registered at 0xD72E80): "CIFNewItemMallMyInfo", sizeof 0x398, base CIFWnd.
SGWndRuntimeClass g_CIFNewItemMallMyInfoRuntimeClass("CIFNewItemMallMyInfo", CIFNewItemMallMyInfo::CreateObject,
                                                     CIFNewItemMallMyInfo::DestroyObject, &g_CIFWndRuntimeClass,
                                                     sizeof(CIFNewItemMallMyInfo), 0);

// 0xDCC720: the CIFNewItemMallMyInfo message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFNewItemMallMyInfo, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 212, 212, MSGSIG_V, CIFNewItemMallMyInfo::OnBuySilkLinkClicked)   // 0x7DD680
    MSGMAP_ENTRY(0x1, 0x0, 211, 211, MSGSIG_V, CIFNewItemMallMyInfo::OnCouponLinkClicked)    // 0x7DD690
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifnewitemmallmyinfo.txt";
}

// 0x7DD320
CIFNewItemMallMyInfo::CIFNewItemMallMyInfo()   // : CIFWnd() (0x654520)
    : m_pName(NULL)
    , m_pLevel(NULL)
    , m_pSilk(NULL)
    , m_pGiftSilk(NULL)
    , m_pSilkPoints(NULL)
    , m_pBuySilkLink(NULL)
    , m_pCouponLink(NULL)
{
    // The silk values and the level are taken by OnCreate, as in the original.
}

// 0x7DD380 (scalar deleting 0x7DD4D0): ~CIFWnd (0x653720).
CIFNewItemMallMyInfo::~CIFNewItemMallMyInfo()
{
}

// 0x7DD460
CIFNewItemMallMyInfo* CIFNewItemMallMyInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemMallMyInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemMallMyInfo();
}

// 0x7DD2F0
void CIFNewItemMallMyInfo::DestroyObject(CIFNewItemMallMyInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemMallMyInfo();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7DD370)
void* CIFNewItemMallMyInfo::GetClassMetadataAddress()
{
    return &g_CIFNewItemMallMyInfoRuntimeClass;
}

// slot 1 (0x7DD450): the dword at record+0x0C (0xEEC654).
INT_PTR CIFNewItemMallMyInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemMallMyInfoRuntimeClass.pParent;
}

// slot 3 (0x7DD310)
void* CIFNewItemMallMyInfo::GetSharedDispatchMetadata()
{
    return &g_CIFNewItemMallMyInfoMessageMap;
}

// slot 10 (0x7DD710)
char CIFNewItemMallMyInfo::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    g_pCGInterface->GetChildById(CHILD_FOCUS);   // the original looks the window up and drops it
    m_pName = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pLevel = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pSilk = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SILK, true));
    m_pGiftSilk = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GIFT_SILK, true));
    m_pSilkPoints = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_POINTS, true));
    if ( g_Game.m_settings.dwLanguage == LANGUAGE_NO_POINTS )
    {
        m_pSilkPoints->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_POINT_ICON, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_POINT_CAPTION_1, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_POINT_CAPTION_2, true)->SetVisible(0);
    }
    m_pBuySilkLink = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_BUY_SILK_LINK, true));
    m_pCouponLink = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_COUPON_LINK, true));
    m_resource.FindValueByKey(CONTROL_HIDDEN_213, true)->SetVisible(0);
    if ( g_TextStringManager.GetText(L"UIIT_STT_SILKMALL_BUY_SILK_LINK")->size() < MIN_LINK_TEXT_LENGTH )
        m_pBuySilkLink->SetEnabled(false);
    if ( g_TextStringManager.GetText(L"UIIT_STT_SILKMALL_COUPON_EXCHANGE_LINK")->size() < MIN_LINK_TEXT_LENGTH )
        m_pCouponLink->SetEnabled(false);
    m_pName->SetText(g_pLocalPlayer->GetCharName().c_str());
    RefreshSilk();
    RefreshLevel();
    return 1;
}

// slot 12 (0x7DD6A0)
void CIFNewItemMallMyInfo::UpdateChildrenAndOrder()
{
    if ( m_dwSilk != g_pCGInterface->m_dw4AC || m_dwGiftSilk != g_pCGInterface->m_dw4B0
         || m_dwSilkPoints != g_pCGInterface->m_dw4B4 )
        RefreshSilk();
    if ( m_byLevel != g_pLocalPlayer->m_byLevel )
        RefreshLevel();
}

// 0x7DD3A0
void CIFNewItemMallMyInfo::RefreshSilk()
{
    // The silk, the gift silk and the silk points of the account (inline getters 0x778E20 / 30 / 40).
    m_dwSilk = g_pCGInterface->m_dw4AC;
    m_dwGiftSilk = g_pCGInterface->m_dw4B0;
    m_dwSilkPoints = g_pCGInterface->m_dw4B4;
    m_pSilk->SetTextFormatted(L"%d", m_dwSilk);
    m_pGiftSilk->SetTextFormatted(L"%d", m_dwGiftSilk);
    m_pSilkPoints->SetTextFormatted(L"%d", m_dwSilkPoints);
}

// 0x7DD630
void CIFNewItemMallMyInfo::RefreshLevel()
{
    m_byLevel = g_pLocalPlayer->m_byLevel;
    m_pLevel->SetTextFormatted(g_TextStringManager.GetText(L"UIIT_STT_LV_LEVEL")->c_str(), (int)m_byLevel);
}

// 0x7DD680
void CIFNewItemMallMyInfo::OnBuySilkLinkClicked()
{
    OpenBuySilkPage();
}

// 0x7DD690
void CIFNewItemMallMyInfo::OnCouponLinkClicked()
{
    OpenCouponExchangePage();
}
