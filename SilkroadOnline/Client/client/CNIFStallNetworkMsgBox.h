#pragma once

#include <stddef.h>           // offsetof
#include "CNIFStallNetwork.h"

struct SGWndRuntimeClass;

// CNIFStallNetworkMsgBox (RTTI .?AVCNIFStallNetworkMsgBox@@, sriflib): the purchase confirmation box
// of the stall network search (NIF 44, res_ui\nifstallnetworkmsgbox.2dt, a child of
// CNIFStallNetwork): the item icon (control 26), its name (20), the quantity (21) and the price (22)
// of CNIFStallNetwork::s_buyEntry; OK sends the purchase through the parent window. It derives from
// CNIFStallNetwork (RTTI base) and so carries the whole search window state unused. sizeof 0x860
// (the factory CreateObject 0x6C79B0 allocates 2144 bytes). Runtime-class record 0xEEAA90
// (registered at 0xD6CB40, deleter 0x6BC530), base CNIFStallNetwork.
//
// Primary vtable 0xDA82C4 (CNIFStallNetwork's layout); overrides:
//   0 0x6C7460 GetClassMetadataAddress   1 0x6C7480 GetClassMetadataValue   2 0x6C7900 ~CNIFStallNetworkMsgBox
//   3 0x6BC790 GetSharedDispatchMetadata 43 0x6BC7F0 CloseWindow
// Secondary (CNIFTextBoard): only slot 0 (dtor thunk 0x6C7470).
// Message map 0xDA8098 (entries stored by the dynamic initializer at 0xD6CB50 ..): OnBindControls
// (0x6BC7A0), OnConfirmClicked (0x6C7D60).
class CNIFStallNetworkMsgBox : public CNIFStallNetwork
{
public:
    // --- CNIFStallNetwork slot overrides ---
    // slot 0 (0x6C7460): the CNIFStallNetworkMsgBox runtime-class record (0xEEAA90).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6C7480): the record's +0x0C dword (0xEEAA9C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6C7440 (scalar deleting 0x6C7900 frees through MemCacheFree).
    virtual ~CNIFStallNetworkMsgBox();
    // slot 3 (0x6BC790): the message map 0xDA8098.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x6BC7F0): hide. 1.
    virtual char CloseWindow();

public:
    // 0x6C78C0
    CNIFStallNetworkMsgBox();

    // 0x6C79B0: factory create entry of the runtime-class record: MemCacheAlloc(0x860) + ctor; NULL
    // when the allocation fails.
    static CNIFStallNetworkMsgBox* CreateObject();
    // 0x6BC530: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFStallNetworkMsgBox* pObject);

    // --- message-map handlers ---
    // 0x6BC800: control 7: close the window (slot 43).
    void OnCloseClicked();
    // 0x6BC7A0: bind the icon and the three texts. 1.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x6C7D60 (inlined into the map entry): OK: the parent window sends the purchase.
    void OnConfirmClicked();

    // 0x6BF370 (CNIFStallNetwork::OnBuyClicked): show CNIFStallNetwork::s_buyEntry.
    void ShowBuyEntry();

private:
    enum
    {
        CONTROL_NAME        = 20,
        CONTROL_QUANTITY    = 21,
        CONTROL_PRICE       = 22,
        CONTROL_ICON        = 26,
    };

public:
    CNIFWnd*    m_pIcon;        // +0x850 control 26
    CNIFStatic* m_pName;        // +0x854 control 20
    CNIFStatic* m_pQuantity;    // +0x858 control 21
    CNIFStatic* m_pPrice;       // +0x85C control 22

private:
    CNIFStallNetworkMsgBox(const CNIFStallNetworkMsgBox&);            // not defined
    CNIFStallNetworkMsgBox& operator=(const CNIFStallNetworkMsgBox&); // not defined
};

C_ASSERT(offsetof(CNIFStallNetworkMsgBox, m_pIcon)  == 0x850);
C_ASSERT(offsetof(CNIFStallNetworkMsgBox, m_pPrice) == 0x85C);
C_ASSERT(sizeof(CNIFStallNetworkMsgBox) == 0x860);

// 0x00EEAA90: the CNIFStallNetworkMsgBox runtime-class record (defined in CNIFStallNetworkMsgBox.cpp).
extern SGWndRuntimeClass g_CNIFStallNetworkMsgBoxRuntimeClass;
