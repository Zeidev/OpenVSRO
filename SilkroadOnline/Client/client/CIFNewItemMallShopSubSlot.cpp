#include "CIFNewItemMallShopSubSlot.h"
#include "CIFNewItemMall.h"
#include "CIFStatic.h"
#include "CGFontTexture.h"                      // SLOT_ALL / STYLE_BOLD
#include "CGInterface.h"                        // g_pCGInterface->GetNewItemMallWnd
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CRefShopTabData.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC6C8 (registered at 0xD73050): "CIFNewItemMallShopSubSlot", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFNewItemMallShopSubSlotRuntimeClass("CIFNewItemMallShopSubSlot",
                                                          CIFNewItemMallShopSubSlot::CreateObject,
                                                          CIFNewItemMallShopSubSlot::DestroyObject,
                                                          &g_CIFWndRuntimeClass,
                                                          sizeof(CIFNewItemMallShopSubSlot), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifnewitemmallshopsubslot.txt";
    const char* const s_szButton = "interface\\mall\\mall_item_sub_button.ddj";

    const DWORD kHighlightColor = 0xFFFFFF00;
    const DWORD kNormalColor    = 0xFFFFFFFF;
    const int   kLabelIndent    = 43;
    const int   kLabelWidth     = 93;
    const int   kLabelHeight    = 15;

    // The value message's two pointers (the handlers read nothing from them here).
    struct SClickMessage
    {
        int*  pArgument;   // +0x00
        int*  pInfo;       // +0x04
    };
    C_ASSERT(sizeof(SClickMessage) == 8);
}

// 0x7E60E0
CIFNewItemMallShopSubSlot::CIFNewItemMallShopSubSlot()   // : CIFWnd() (0x654520)
    : m_nColumnPageId(0)
{
    // m_pLabel (OnCreate) and m_pShopTab (SetShopTab) are left unset, as in the original.
}

// 0x7E6120 (scalar deleting 0x7E6240): ~CIFWnd (0x653720).
CIFNewItemMallShopSubSlot::~CIFNewItemMallShopSubSlot()
{
}

// 0x7E61D0
CIFNewItemMallShopSubSlot* CIFNewItemMallShopSubSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFNewItemMallShopSubSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFNewItemMallShopSubSlot();
}

// 0x7E60C0
void CIFNewItemMallShopSubSlot::DestroyObject(CIFNewItemMallShopSubSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFNewItemMallShopSubSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7E6110)
void* CIFNewItemMallShopSubSlot::GetClassMetadataAddress()
{
    return &g_CIFNewItemMallShopSubSlotRuntimeClass;
}

// slot 1 (0x7E61C0): the dword at record+0x0C (0xEEC6D4).
INT_PTR CIFNewItemMallShopSubSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFNewItemMallShopSubSlotRuntimeClass.pParent;
}

// slot 10 (0x7E62D0)
char CIFNewItemMallShopSubSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pLabel = static_cast<CIFStatic*>(m_resource.FindValueByKey(CONTROL_LABEL, true));
    return 1;
}

// slot 30 (0x7E6260)
int CIFNewItemMallShopSubSlot::StubReturnZero30(int /*arg1*/, int /*arg2*/, int /*arg3*/)
{
    if ( static_cast<CIFNewItemMall*>(g_pCGInterface->GetNewItemMallWnd())->m_dwPendingPurchase )
        return 0;
    SetHighlighted(1);
    // The original passes two pointers to uninitialised locals and does not start a new chain.
    int nArgument = 0;
    int nInfo = 0;
    SClickMessage msg;
    msg.pArgument = &nArgument;
    msg.pInfo = &nInfo;
    BubbleMessage(GetControlId(), MSG_SUBSLOT_CLICKED, reinterpret_cast<const MSG*>(&msg), NULL);
    return 1;
}

// 0x7E6140
void CIFNewItemMallShopSubSlot::SetHighlighted(BYTE bHighlight)
{
    CGFontTexture& font = m_pLabel->FontTexture();
    if ( bHighlight )
    {
        font.SetAllColorSlots(kHighlightColor);
        font.SetMaskSlot(CGFontTexture::SLOT_ALL, CGFontTexture::STYLE_BOLD);
    }
    else
    {
        font.SetAllColorSlots(kNormalColor);
        font.SetMaskSlot(CGFontTexture::SLOT_ALL, font.m_nStyle & ~CGFontTexture::STYLE_BOLD);
    }
}

// 0x7E6330
void CIFNewItemMallShopSubSlot::SetShopTab(DWORD dwTabId, BYTE bButton)
{
    m_pShopTab = g_GlobalDataManager.GetRefShopTabRecord(dwTabId);
    SetPrimaryTextureName(LString(bButton ? s_szButton : ""), 0, 0);
    POINT ptThis;
    GetPosition(&ptThis);
    POINT ptLabel;
    m_pLabel->GetPosition(&ptLabel);
    m_pLabel->MoveTo(ptThis.x + kLabelIndent, ptLabel.y);
    m_pLabel->SetExtentAlias(kLabelWidth, kLabelHeight);
    m_pLabel->SetText(g_TextStringManager.GetText(m_pShopTab->strNameStrID)->c_str());
}

// 0x7E6420
void CIFNewItemMallShopSubSlot::SetSpecialText(LWString strTextKey)
{
    SetPrimaryTextureName(LString(""), 0, 0);
    POINT ptThis;
    GetPosition(&ptThis);
    POINT ptLabel;
    m_pLabel->GetPosition(&ptLabel);
    m_pLabel->MoveTo(ptThis.x + kLabelIndent, ptLabel.y);
    m_pLabel->SetExtentAlias(kLabelWidth, kLabelHeight);
    m_pLabel->SetText(g_TextStringManager.GetText(strTextKey)->c_str());
}
