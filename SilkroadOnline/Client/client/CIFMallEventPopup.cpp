#include "CIFMallEventPopup.h"
#include "CIFItemMall.h"                        // SelectCategory / FindCategoryWindow
#include "CGFontTexture.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC4C8 (registered at 0xD726F0): "CIFMallEventPopup", sizeof 0x4EC, base CIFItemMallShop.
SGWndRuntimeClass g_CIFMallEventPopupRuntimeClass("CIFMallEventPopup", CIFMallEventPopup::CreateObject,
                                                  CIFMallEventPopup::DestroyObject, &g_CIFItemMallShopRuntimeClass,
                                                  sizeof(CIFMallEventPopup), 0);

// 0xDCAF30: the CIFMallEventPopup message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFMallEventPopup, CIFItemMallShop)
    MSGMAP_ENTRY(0x1, 0x0, 62, 62, MSGSIG_V, CIFMallEventPopup::OnOpenEventPopup)    // 0x7D0F70
    MSGMAP_ENTRY(0x1, 0x0, 68, 68, MSGSIG_V, CIFMallEventPopup::OpenEventCategory)   // 0x7D0F90
END_MSGMAP()

namespace
{
    const int   WND_ITEM_MALL          = 50;       // CIFItemMall (0x799600)
    const BYTE  SHOP_TYPE_EVENT        = 12;
    const BYTE  NOTICE_TYPE_ITEMS      = 0;        // SMallNotifyRecord::byType: the item lines
    const BYTE  NOTICE_TYPE_BUTTON     = 1;        //                             the tab button
    const DWORD STYLE_SHADOW           = CGFontTexture::STYLE_SHADOW;
    const DWORD STYLE_SHADOW_BOLD      = CGFontTexture::STYLE_SHADOW | CGFontTexture::STYLE_BOLD;

    // The notice controls and their text styles (OnCreate).
    struct SControlStyle
    {
        int   nControl;
        DWORD dwStyle;
    };
    const SControlStyle s_aControlStyles[] =
    {
        { 62, STYLE_SHADOW }, { 63, STYLE_SHADOW_BOLD }, { 64, STYLE_SHADOW_BOLD },
        { 65, STYLE_SHADOW }, { 66, STYLE_SHADOW }, { 61, STYLE_SHADOW },
    };
    const int   CONTROL_TITLE          = 61;       // drawn three times larger
    // The controls a button notice hides.
    const int   s_anItemControls[]     = { 63, 64, 65, 66, 60, 61, 62 };
}

// 0x7D1110
CIFMallEventPopup::CIFMallEventPopup()   // : CIFItemMallShop() (0x7CE1E0); m_record (0x7BE590)
{
}

// 0x7D0FE0 (scalar deleting 0x7D1040, CTextBoard thunk 0x7D1020): m_record (0x7BDCA0), then
// ~CIFItemMallShop (0x7CDFE0).
CIFMallEventPopup::~CIFMallEventPopup()
{
}

// 0x7D1600
CIFMallEventPopup* CIFMallEventPopup::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFMallEventPopup));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFMallEventPopup();
}

// 0x7D0F30
void CIFMallEventPopup::DestroyObject(CIFMallEventPopup* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFMallEventPopup();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D1010)
void* CIFMallEventPopup::GetClassMetadataAddress()
{
    return &g_CIFMallEventPopupRuntimeClass;
}

// slot 1 (0x7D1030): the dword at record+0x0C (0xEEC4D4).
INT_PTR CIFMallEventPopup::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFMallEventPopupRuntimeClass.pParent;
}

// slot 3 (0x7D0F50)
void* CIFMallEventPopup::GetSharedDispatchMetadata()
{
    return &g_CIFMallEventPopupMessageMap;
}

// slot 11 (0x7D0F60)
char CIFMallEventPopup::OnDestroy()
{
    return 1;
}

// slot 10 (0x7D1180)
char CIFMallEventPopup::OnCreate(int nParam)
{
    CIFItemMallShop::OnCreate(nParam);
    SetShopType(SHOP_TYPE_EVENT);
    m_resource.CreateControlsFromLayout(LString("ShopMallEventPopup"), this);
    CreateDescription();
    for ( int i = 0; i < (int)(sizeof(s_aControlStyles) / sizeof(s_aControlStyles[0])); ++i )
        m_resource.FindValueByKey(s_aControlStyles[i].nControl, true)->FontTexture().SetMaskSlot(
            CGFontTexture::SLOT_ALL, s_aControlStyles[i].dwStyle);
    m_resource.FindValueByKey(CONTROL_TITLE, true)->FontTexture().m_fScale = 3.0f;
    return 1;
}

// 0x7D1290
void CIFMallEventPopup::ApplyEventRecord(const SMallNotifyRecord* pRecord)
{
    m_record = *pRecord;                        // 0x7D1060 (the record's implicit copy)
    if ( m_record.byType == NOTICE_TYPE_ITEMS )
    {
        m_resource.FindValueByKey(CONTROL_PICTURE, true)->SetPrimaryTextureName(m_record.strFrontImage, 0, 0);
        m_resource.FindValueByKey(CONTROL_SELLING_TIME, true)->SetText(m_record.wstrSellingTime.c_str());
        m_resource.FindValueByKey(CONTROL_MAN_ITEM, true)->SetText(m_record.wstrManItemText.c_str());
        m_resource.FindValueByKey(CONTROL_WOMAN_ITEM, true)->SetText(m_record.wstrWomanItemText.c_str());
        m_resource.FindValueByKey(CONTROL_BUTTON, true)->SetVisible(0);
        return;
    }
    if ( m_record.byType != NOTICE_TYPE_BUTTON )
        return;

    m_resource.FindValueByKey(CONTROL_PICTURE, true)->SetPrimaryTextureName(m_record.strFrontImage, 0, 0);
    for ( int i = 0; i < (int)(sizeof(s_anItemControls) / sizeof(s_anItemControls[0])); ++i )
        m_resource.FindValueByKey(s_anItemControls[i], true)->SetVisible(0);
    CIFWnd* pButton = m_resource.FindValueByKey(CONTROL_BUTTON, true);
    pButton->SetPrimaryTextureName(m_record.strButtonImage, 0, 0);
    pButton->MoveTo(m_record.nButtonX, m_record.nButtonY);
    pButton->SetExtentAlias(m_record.nButtonWidth, m_record.nButtonHeight);
    pButton->SetText(g_TextStringManager.GetText(m_record.wstrButtonText)->c_str());
    pButton->SetVisible(1);
}

// 0x7D0F70
void CIFMallEventPopup::OnOpenEventPopup()
{
    CIFItemMall* pMall = static_cast<CIFItemMall*>(g_pCGInterface->m_windows.FindValueByKey(WND_ITEM_MALL, true));
    if ( pMall )
        pMall->SelectCategory(CIFItemMall::CATEGORY_FEATURED);
}

// 0x7D0F90
void CIFMallEventPopup::OpenEventCategory()
{
    CIFItemMall* pMall = static_cast<CIFItemMall*>(GetParent());
    if ( !pMall )
        return;
    pMall->SelectCategory((BYTE)m_record.nMainTabIndex);
    if ( CIFItemMallShop* pShop = static_cast<CIFItemMallShop*>(pMall->FindCategoryWindow(0)) )
        pShop->SelectTab((BYTE)m_record.nSubTabIndex);
}
