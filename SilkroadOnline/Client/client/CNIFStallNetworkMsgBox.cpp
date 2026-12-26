#include "CNIFStallNetworkMsgBox.h"
#include "CNIFStatic.h"
#include "Data/CItemData.h"                     // SItemRecord::strAssocFileIcon
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEAA90 (registered at 0xD6CB40): "CNIFStallNetworkMsgBox", sizeof 0x860, base CNIFStallNetwork.
SGWndRuntimeClass g_CNIFStallNetworkMsgBoxRuntimeClass("CNIFStallNetworkMsgBox", CNIFStallNetworkMsgBox::CreateObject,
                                                       CNIFStallNetworkMsgBox::DestroyObject,
                                                       &g_CNIFStallNetworkRuntimeClass,
                                                       sizeof(CNIFStallNetworkMsgBox), 0);

// 0xDA8098: the CNIFStallNetworkMsgBox message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFStallNetworkMsgBox, CNIFStallNetwork)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFStallNetworkMsgBox::OnBindControls)   // 0x6BC7A0
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CNIFStallNetworkMsgBox::OnConfirmClicked)                  // 0x6C7D60
    MSGMAP_ENTRY(0x1, 0x0, 7, 7, MSGSIG_V, CNIFStallNetworkMsgBox::OnCloseClicked)                    // 0x6BC800
END_MSGMAP()

// 0x6C78C0
CNIFStallNetworkMsgBox::CNIFStallNetworkMsgBox()   // : CNIFStallNetwork() (0x6C7790)
    : m_pIcon(NULL)
    , m_pName(NULL)
    , m_pQuantity(NULL)
    , m_pPrice(NULL)
{
}

// 0x6C7440: ~CNIFStallNetwork (0x6C7260).
CNIFStallNetworkMsgBox::~CNIFStallNetworkMsgBox()
{
}

// 0x6C79B0
CNIFStallNetworkMsgBox* CNIFStallNetworkMsgBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFStallNetworkMsgBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFStallNetworkMsgBox();
}

// 0x6BC530
void CNIFStallNetworkMsgBox::DestroyObject(CNIFStallNetworkMsgBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFStallNetworkMsgBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6C7460)
void* CNIFStallNetworkMsgBox::GetClassMetadataAddress()
{
    return &g_CNIFStallNetworkMsgBoxRuntimeClass;
}

// slot 1 (0x6C7480): the dword at record+0x0C (0xEEAA9C).
INT_PTR CNIFStallNetworkMsgBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFStallNetworkMsgBoxRuntimeClass.pParent;
}

// slot 3 (0x6BC790)
void* CNIFStallNetworkMsgBox::GetSharedDispatchMetadata()
{
    return &g_CNIFStallNetworkMsgBoxMessageMap;
}

// slot 43 (0x6BC7F0)
char CNIFStallNetworkMsgBox::CloseWindow()
{
    SetVisible(0);
    return 1;
}

// 0x6BC7A0
int CNIFStallNetworkMsgBox::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pIcon     = static_cast<CNIFWnd*>(FindChildById(CONTROL_ICON));
    m_pName     = static_cast<CNIFStatic*>(FindChildById(CONTROL_NAME));
    m_pQuantity = static_cast<CNIFStatic*>(FindChildById(CONTROL_QUANTITY));
    m_pPrice    = static_cast<CNIFStatic*>(FindChildById(CONTROL_PRICE));
    return 1;
}

// 0x6C7D60
void CNIFStallNetworkMsgBox::OnConfirmClicked()
{
    static_cast<CNIFStallNetwork*>(GetParent())->SendBuyRequest();
}

// 0x6BF370
void CNIFStallNetworkMsgBox::ShowBuyEntry()
{
    SStallNetworkEntry& entry = CNIFStallNetwork::s_buyEntry;
    m_pIcon->SetPrimaryTextureName(entry.item.GetRefObjData()->strAssocFileIcon, 0, 0);
    m_pName->SetText(entry.strItemName.c_str());
    wchar_t szText[256];
    swprintf_s(szText, 256, L"%d", entry.wQuantity);
    m_pQuantity->SetText(szText);
    m_pPrice->SetTextFormatted(L"%I64d", entry.n64Price);
}

// 0x6BC800
void CNIFStallNetworkMsgBox::OnCloseClicked()
{
    CloseWindow();
}
