#include "CIFFortressMakeItemWndSlot.h"
#include "CIFButton.h"                          // SetEnabled
#include "CSOItem.h"
#include "CIFMessageBox.h"                      // the quantity box
#include "CIFFortressMakeItemWnd.h"             // the forge window's mode
#include "CGInterface.h"                        // g_pCGInterface
#include "CIFSlotWithHelp.h"                    // the icon slot
#include "CGlobalDataManager.h"                 // g_GlobalDataManager.GetItemData
#include "CTextStringManager.h"                 // g_TextStringManager
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEBD78 (registered at 0xD70850): "CIFFortressMakeItemWndSlot", sizeof 0x478, base CIFSlot.
SGWndRuntimeClass g_CIFFortressMakeItemWndSlotRuntimeClass("CIFFortressMakeItemWndSlot",
                                                           CIFFortressMakeItemWndSlot::CreateObject,
                                                           CIFFortressMakeItemWndSlot::DestroyObject,
                                                           &g_CIFSlotRuntimeClass,
                                                           sizeof(CIFFortressMakeItemWndSlot), 0);

// 0xDB66E0: the CIFFortressMakeItemWndSlot message map (filled by a dynamic initializer, walked by
// CObjChild::DispatchMessageToHandlers 0xB92790; its entries were not read for this port).
BEGIN_MSGMAP(CIFFortressMakeItemWndSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFFortressMakeItemWndSlot::OnMakeClicked)   // 0x75B9F0
END_MSGMAP()

namespace
{
    const char* const s_szLayout     = "resinfo\\iffortressmakeitemwndslot.txt";
    const DWORD       SLOT_KIND_ITEM = 0x130;   // the icon slot's window kind
}

// 0x75BD10
CIFFortressMakeItemWndSlot::CIFFortressMakeItemWndSlot()   // : CIFSlot() (0x64D490), m_request (0x565EC0)
{
    m_dwRefItemId = 0;
    m_pName       = NULL;
    m_pIconSlot   = NULL;
    m_pExtraA     = NULL;
    m_pExtraB     = NULL;
    m_pMakeButton = NULL;
    m_pQuantityBox = NULL;
    void* pMemory = MemCacheAlloc(sizeof(CSOItem));
    m_pItem = pMemory ? new (pMemory) CSOItem : NULL;
}

// 0x75BC40 (scalar deleting 0x75BCF0, CTextBoard thunk 0x75BCD0)
CIFFortressMakeItemWndSlot::~CIFFortressMakeItemWndSlot()
{
    if ( m_pItem )
    {
        // The deleting destructor (slot 2, flags 1): ~CSOItem, then MemCacheFree.
        m_pItem->~CSOItem();
        MemCacheFree(m_pItem);
    }
    // m_request (0x565C70), then ~CIFSlot (0x64D4C0) - implicit.
}

// 0x75BDF0
CIFFortressMakeItemWndSlot* CIFFortressMakeItemWndSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFFortressMakeItemWndSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFFortressMakeItemWndSlot();
}

// 0x75B880
void CIFFortressMakeItemWndSlot::DestroyObject(CIFFortressMakeItemWndSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFFortressMakeItemWndSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x75BCC0)
void* CIFFortressMakeItemWndSlot::GetClassMetadataAddress()
{
    return &g_CIFFortressMakeItemWndSlotRuntimeClass;
}

// slot 1 (0x75BCE0): the dword at record+0x0C (0xEEBD84).
INT_PTR CIFFortressMakeItemWndSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFFortressMakeItemWndSlotRuntimeClass.pParent;
}

// slot 3 (0x75B8B0)
void* CIFFortressMakeItemWndSlot::GetSharedDispatchMetadata()
{
    return &g_CIFFortressMakeItemWndSlotMessageMap;
}

// slot 10 (0x75BB60)
char CIFFortressMakeItemWndSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pIconSlot   = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ICON, true));
    m_pName       = m_resource.FindValueByKey(CONTROL_NAME, true);
    m_pMakeButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_MAKE, true));
    m_pExtraA     = m_resource.FindValueByKey(CONTROL_EXTRA_A, true);
    m_pExtraB     = m_resource.FindValueByKey(CONTROL_EXTRA_B, true);
    if ( m_pMakeButton )
        m_pMakeButton->SetVisible(0);
    if ( m_pExtraA )
        m_pExtraA->SetVisible(0);
    if ( m_pExtraB )
        m_pExtraB->SetVisible(0);
    return 1;
}

// 0x75B8C0
char CIFFortressMakeItemWndSlot::CloseQuantityBox()
{
    if ( !m_pQuantityBox )
        return 1;
    if ( m_pQuantityBox->GetControlId() != BOX_ID )
        return 0;
    CGWnd::ScheduleWindowDelete(m_pQuantityBox);
    m_pQuantityBox = NULL;
    return 1;
}

// 0x75B910
char CIFFortressMakeItemWndSlot::OpenQuantityBox(int nType)
{
    if ( m_pQuantityBox && !CloseQuantityBox() )
        return 0;

    RECT rcBox = { 0, 0, 286, 160 };
    m_pQuantityBox = static_cast<CIFMessageBox*>(
        CGWnd::CreateWnd(this, &g_CIFMessageBoxRuntimeClass, &rcBox, BOX_ID, 0));
    m_pQuantityBox->SwitchBoxType(CIFMessageBox::LAYOUT_MAKE_ITEM);
    m_pQuantityBox->m_dwItemRefId = m_dwRefItemId;
    m_pQuantityBox->SetInputBoxLayout(CIFMessageBox::INPUTBOX_MAKE_ITEM);
    if ( nType == BOX_TYPE_SMITH )
        m_pQuantityBox->SetParam("type", BOX_TYPE_SMITH);
    else if ( nType == BOX_TYPE_TRAINING )
        m_pQuantityBox->SetParam("type", BOX_TYPE_TRAINING);
    m_pQuantityBox->SetVisible(1);
    m_pQuantityBox->SetNotifyTarget(this);
    g_pCGInterface->CenterWndOnScreen(m_pQuantityBox, 0);
    return 0;
}

// 0x75B9F0
char CIFFortressMakeItemWndSlot::OnMakeClicked()
{
    const BYTE byMode = static_cast<CIFFortressMakeItemWnd*>(g_pCGInterface->GetWnd304())->m_byMode;
    if ( byMode == CIFFortressMakeItemWnd::MODE_SMITH )
        return OpenQuantityBox(BOX_TYPE_SMITH);
    if ( byMode == CIFFortressMakeItemWnd::MODE_TRAINING )
        return OpenQuantityBox(BOX_TYPE_TRAINING);
    return byMode;
}

// 0x75B900
void CIFFortressMakeItemWndSlot::SetMakeButtonEnabled(bool bEnabled)
{
    m_pMakeButton->SetEnabled(bEnabled);
}

// 0x75BA30
char CIFFortressMakeItemWndSlot::SetItem(DWORD dwRefItemId)
{
    m_dwRefItemId = dwRefItemId;
    if ( !m_pName )
        return 1;

    SItemRecord* pRecord = g_GlobalDataManager.GetItemData(dwRefItemId);
    m_pName->SetText(g_TextStringManager.GetText(pRecord->strNameStrID)->c_str());

    m_pItem->SetRefItemId(pRecord->dwID);
    m_pItem->AddObjectFlags(CSObject::OBJECT_FLAG_ITEM);
    m_pItem->ApplyAllStatRolls(pRecord->wTypeBits);
    m_pItem->SetDurability(m_pItem->GetStats()->nDurability);
    m_pIconSlot->SetSlotObject(m_pItem);

    m_pIconSlot->SetPrimaryTextureName(pRecord->strAssocFileIcon, 0, 0);
    m_pIconSlot->SetSlotKind(SLOT_KIND_ITEM);
    m_pIconSlot->SetFlag64(0);
    if ( m_pMakeButton )
        m_pMakeButton->SetVisible(1);
    return 1;
}
