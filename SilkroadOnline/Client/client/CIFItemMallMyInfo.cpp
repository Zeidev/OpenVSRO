#include "CIFItemMallMyInfo.h"
#include "CIFSelectableArea.h"
#include "CIFStatic.h"
#include "CIFButton.h"
#include "CIFPlayerMiniInfo.h"                  // the face render
#include "CBufRender.h"
#include "CGInterface.h"                        // g_pCGInterface: the balances
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CGame.h"                              // g_Game.m_settings
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <shellapi.h>                           // ShellExecuteW
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC328 (registration call 0xD72180): "CIFItemMallMyInfo", sizeof 0x39C, base CIFWnd.
SGWndRuntimeClass g_CIFItemMallMyInfoRuntimeClass("CIFItemMallMyInfo", CIFItemMallMyInfo::CreateObject,
                                                  CIFItemMallMyInfo::DestroyObject, &g_CIFWndRuntimeClass,
                                                  sizeof(CIFItemMallMyInfo), 0);

// 0xDC9334: the CIFItemMallMyInfo message map, walked by the dispatcher.
BEGIN_MSGMAP(CIFItemMallMyInfo, CIFWnd)
    MSGMAP_ENTRY(0x801, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFItemMallMyInfo::ResetChildOnEvent)   // 0x7C21B0
    MSGMAP_ENTRY(0x802, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFItemMallMyInfo::MarkPortraitDirty)   // 0x7C21D0
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CIFItemMallMyInfo::OnBuySilkClicked)                    // 0x7C24A0
    MSGMAP_ENTRY(0x1, 0x0, 9, 9, MSGSIG_V, CIFItemMallMyInfo::OnCouponExchangeClicked)             // 0x7C24B0
END_MSGMAP()

namespace
{
    const char* const s_szLayout      = "resinfo\\ifitemmallmyinfo.txt";
    const char* const s_szFacePicture = "interface\\playerminiinfo\\pmi_face.ddj";

    const int   WND_PLAYER_MINI_INFO  = 11;     // CGInterface child: CIFPlayerMiniInfo
    const DWORD LANGUAGE_NO_GIFT_SILK = 4;      // SClientSettings::dwLanguage without gift silk
    const int   LINE_SHIFT            = -20;    // the lines below the gift silk move up
    const size_t MIN_LINK_LENGTH      = 5;      // a shorter link text disables its button

    const wchar_t* const s_szNumberFormat  = L"%d";                  // 0xE18B1C
    const wchar_t* const s_szLevelFormat   = L"UIIT_STT_LV_LEVEL";   // 0xD8C838
    const wchar_t* const s_szBuySilkLink   = L"UIIT_STT_SILKMALL_BUY_SILK_LINK";
    const wchar_t* const s_szCouponLink    = L"UIIT_STT_SILKMALL_COUPON_EXCHANGE_LINK";

    CBufRender* PlayerFaceRender(CGWnd* pMiniInfo)
    {
        return static_cast<CIFPlayerMiniInfo*>(pMiniInfo)->GetFaceRender();
    }

    // The page of the link text pszLinkKey in Internet Explorer.
    void OpenLinkInBrowser(const wchar_t* pszLinkKey)
    {
        wchar_t szFile[260];
        wchar_t szParameters[260];
        swprintf_s(szFile, 260, L"IEXPLORE.EXE");
        swprintf_s(szParameters, 260, L"http://%s", g_TextStringManager.GetText(pszLinkKey)->c_str());
        ShellExecuteW(NULL, L"open", szFile, szParameters, NULL, SW_SHOWNORMAL);
    }
}

// 0x7C2140
CIFItemMallMyInfo::CIFItemMallMyInfo()   // : CIFWnd() (0x654520)
{
    m_pPortrait       = NULL;
    m_pName           = NULL;
    m_pLevel          = NULL;
    m_pSilk           = NULL;
    m_pGiftSilk       = NULL;
    m_pSilkPoint      = NULL;
    m_pBuySilk        = NULL;
    m_pCouponExchange = NULL;
    m_bPortraitDirty  = 0;
}

// 0x7C2580 (scalar deleting 0x7C2960)
CIFItemMallMyInfo::~CIFItemMallMyInfo()
{
    ReleaseCachedTextureByName(LString(s_szFacePicture));
    // ~CIFWnd (0x653720) - implicit.
}

// 0x7C22A0
CIFItemMallMyInfo* CIFItemMallMyInfo::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallMyInfo));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallMyInfo();
}

// 0x7C2110
void CIFItemMallMyInfo::DestroyObject(CIFItemMallMyInfo* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallMyInfo();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7C21A0)
void* CIFItemMallMyInfo::GetClassMetadataAddress()
{
    return &g_CIFItemMallMyInfoRuntimeClass;
}

// slot 1 (0x7C2290): the dword at record+0x0C (0xEEC334).
INT_PTR CIFItemMallMyInfo::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallMyInfoRuntimeClass.pParent;
}

// slot 3 (0x7C2130)
void* CIFItemMallMyInfo::GetSharedDispatchMetadata()
{
    return &g_CIFItemMallMyInfoMessageMap;
}

// slot 10 (0x7C2640)
char CIFItemMallMyInfo::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    CGWnd* pMiniInfo = g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO);
    m_pPortrait = static_cast<CIFSelectableArea*>(m_resource.FindValueByKey(CONTROL_PORTRAIT, true));
    m_pPortrait->SetPrimaryTexturePointer(PlayerFaceRender(pMiniInfo)->m_pTexture);
    m_pPortrait->m_pSelectedTexture = AcquireCachedTextureByName(LString(s_szFacePicture));

    m_pName      = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_NAME, true));
    m_pLevel     = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LEVEL, true));
    m_pSilk      = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SILK, true));
    m_pGiftSilk  = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_GIFT_SILK, true));
    m_pSilkPoint = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_SILK_POINT, true));
    if ( g_Game.m_settings.dwLanguage == LANGUAGE_NO_GIFT_SILK )
    {
        // No gift silk: its line hidden, the lines below one line up.
        m_pGiftSilk->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_21, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_GIFT_SILK_LABEL, true)->SetVisible(0);
        m_resource.FindValueByKey(CONTROL_16, true)->SetVisible(0);
        m_pSilkPoint->TranslateSubtree(0, LINE_SHIFT);
        m_resource.FindValueByKey(CONTROL_22, true)->TranslateSubtree(0, LINE_SHIFT);
        m_resource.FindValueByKey(CONTROL_19, true)->TranslateSubtree(0, LINE_SHIFT);
        m_resource.FindValueByKey(CONTROL_17, true)->TranslateSubtree(0, LINE_SHIFT);
    }

    m_pBuySilk        = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_BUY_SILK, true));
    m_pCouponExchange = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_COUPON_EXCHANGE, true));
    m_resource.FindValueByKey(CONTROL_5, true)->SetVisible(0);
    if ( g_TextStringManager.GetText(s_szBuySilkLink)->size() < MIN_LINK_LENGTH )
        m_pBuySilk->SetEnabled(false);
    if ( g_TextStringManager.GetText(s_szCouponLink)->size() < MIN_LINK_LENGTH )
        m_pCouponExchange->SetEnabled(false);

    m_pName->SetText(g_pLocalPlayer->GetCharName().c_str());
    RefreshCurrencyBalances();
    RefreshPlayerLevel();
    return 1;
}

// slot 12 (0x7C24C0)
void CIFItemMallMyInfo::UpdateChildrenAndOrder()
{
    if ( m_bPortraitDirty )
    {
        CGWnd* pMiniInfo = g_pCGInterface->GetChildById(WND_PLAYER_MINI_INFO);
        if ( pMiniInfo && PlayerFaceRender(pMiniInfo)->m_pTexture )
        {
            m_bPortraitDirty = 0;
            m_pPortrait->SetPrimaryTexturePointer(PlayerFaceRender(pMiniInfo)->m_pTexture);
        }
    }
    if ( m_dwSilk != g_pCGInterface->m_dw4AC || m_dwGiftSilk != g_pCGInterface->m_dw4B0
         || m_dwSilkPoint != g_pCGInterface->m_dw4B4 )
        RefreshCurrencyBalances();
    if ( m_byLevel != g_pLocalPlayer->m_byLevel )
        RefreshPlayerLevel();
}

// 0x7C21E0
void CIFItemMallMyInfo::RefreshCurrencyBalances()
{
    m_dwSilk      = g_pCGInterface->m_dw4AC;    // inline 0x778E20
    m_dwGiftSilk  = g_pCGInterface->m_dw4B0;    // inline 0x778E30
    m_dwSilkPoint = g_pCGInterface->m_dw4B4;    // inline 0x778E40
    m_pSilk->SetTextFormatted(s_szNumberFormat, m_dwSilk);
    m_pGiftSilk->SetTextFormatted(s_szNumberFormat, m_dwGiftSilk);
    m_pSilkPoint->SetTextFormatted(s_szNumberFormat, m_dwSilkPoint);
}

// 0x7C2450
void CIFItemMallMyInfo::RefreshPlayerLevel()
{
    m_byLevel = g_pLocalPlayer->m_byLevel;
    m_pLevel->SetTextFormatted(g_TextStringManager.GetText(s_szLevelFormat)->c_str(), m_byLevel);
}

// 0x7C21B0
int CIFItemMallMyInfo::ResetChildOnEvent(int /*wParam*/, int /*lParam*/)
{
    m_pPortrait->ForgetPrimaryTexture();
    return 1;
}

// 0x7C21D0
int CIFItemMallMyInfo::MarkPortraitDirty(int /*wParam*/, int /*lParam*/)
{
    m_bPortraitDirty = 1;
    return 1;
}

// 0x7C2310
void CIFItemMallMyInfo::OpenSilkBuyPage()
{
    OpenLinkInBrowser(s_szBuySilkLink);
}

// 0x7C23B0
void CIFItemMallMyInfo::OpenCouponExchangePage()
{
    OpenLinkInBrowser(s_szCouponLink);
}

// 0x7C24A0
void CIFItemMallMyInfo::OnBuySilkClicked()
{
    OpenSilkBuyPage();
}

// 0x7C24B0
void CIFItemMallMyInfo::OnCouponExchangeClicked()
{
    OpenCouponExchangePage();
}
