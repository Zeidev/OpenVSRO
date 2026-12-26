#include "CNIFMiniConfirm.h"
#include "CNIFTextBox.h"
#include "CNIFStatic.h"
#include "CNGFontTexture.h"
#include "CIFSlotWithHelp.h"
#include "CSOItem.h"
#include "Data/CItemData.h"                     // SItemRecord
#include <stdio.h>                              // swprintf_s
#include "CIFSlotWithHelpEx.h"
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE8548: "CNIFMiniConfirm", sizeof 0x7B4, base CNIFMainFrame (registered at 0xD67210).
SGWndRuntimeClass g_CNIFMiniConfirmRuntimeClass("CNIFMiniConfirm", CNIFMiniConfirm::CreateObject,
                                                CNIFMiniConfirm::DestroyObject, &g_CNIFMainFrameRuntimeClass,
                                                sizeof(CNIFMiniConfirm), 0);

// 0xD8ED04: the CNIFMiniConfirm message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFMiniConfirm, CNIFMainFrame)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFMiniConfirm::OnBindControls)   // 0x592840
    MSGMAP_ENTRY(0x1, 0x0, 3, 3, MSGSIG_V, CNIFMiniConfirm::OnOkClicked)                       // 0x591760
    MSGMAP_ENTRY(0x1, 0x0, 4, 4, MSGSIG_V, CNIFMiniConfirm::OnCancelClicked)                   // 0x591780
END_MSGMAP()

namespace
{
    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }

    const DWORD kNoticeColor = 0xFF000000;
}

// 0x5916E0
CNIFMiniConfirm::CNIFMiniConfirm()   // : CNIFMainFrame() (0x4799C0)
    : m_pSlot(NULL),
      m_pOwner(NULL)
{
}

// 0x591720: ~CNIFMainFrame (0x479A30).
CNIFMiniConfirm::~CNIFMiniConfirm()
{
}

// 0x591FD0
CNIFMiniConfirm* CNIFMiniConfirm::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFMiniConfirm));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFMiniConfirm();
}

// 0x591290
void CNIFMiniConfirm::DestroyObject(CNIFMiniConfirm* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFMiniConfirm();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x591710)
void* CNIFMiniConfirm::GetClassMetadataAddress()
{
    return &g_CNIFMiniConfirmRuntimeClass;
}

// slot 1 (0x591FC0): the dword at record+0x0C (0xEE8554).
INT_PTR CNIFMiniConfirm::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFMiniConfirmRuntimeClass.pParent;
}

// slot 3 (0x5916D0)
void* CNIFMiniConfirm::GetSharedDispatchMetadata()
{
    return &g_CNIFMiniConfirmMessageMap;
}

// slot 43 (0x591740): the result goes to the owner pane (0x591743: mov ecx, [this+0x7A8]).
char CNIFMiniConfirm::CloseWindow()
{
    m_pOwner->SendCommandMessage(CMD_MSGBOX_RESULT, (INT_PTR)this, 0);
    return 1;
}

// 0x591760
void CNIFMiniConfirm::OnOkClicked()
{
    m_pOwner->SendCommandMessage(CMD_MSGBOX_RESULT, (INT_PTR)this, 1);
}

// 0x591780
void CNIFMiniConfirm::OnCancelClicked()
{
    m_pOwner->SendCommandMessage(CMD_MSGBOX_RESULT, (INT_PTR)this, 0);
}

// 0x592840
int CNIFMiniConfirm::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_pTitle->SetLayoutValue1(1);
    m_pTitle->SetLayoutValue2(1);
    static_cast<CNIFWnd*>(FindChildById(CONTROL_CANCEL))->SetText(Text(L"UIIT_CTL_ALCHEMYBOX_BUTTON_DISMANTLING_CANCEL"));
    m_pSlot = static_cast<CIFSlotWithHelpEx*>(FindChildById(CONTROL_ITEM_SLOT))->m_pSlot;
    m_pSlot->ClearSlot();
    m_pSlot->SetFlag64(0);
    m_pSlot->SetSlotKind(SLOT_KIND_ALCHEMY);
    m_pNotice = static_cast<CNIFTextBox*>(FindChildById(CONTROL_NOTICE));
    m_pNotice->m_font.SetAllColorSlots(kNoticeColor);
    m_pNotice->SetLayoutValue1(1);
    m_pNotice->SetLayoutValue2(1);
    return 1;
}

// 0x592940
void CNIFMiniConfirm::SetMode(BYTE byMode)
{
    m_byMode = byMode;
    const wchar_t* pszNotice;
    if ( byMode == MODE_DISMANTLING )
    {
        m_pTitle->SetText(Text(L"UIIT_PAG_ALCHEMYBOX_TITLE_DISMANTLING"));
        static_cast<CNIFWnd*>(FindChildById(CONTROL_OK))->SetText(Text(L"UIIT_CTL_ALCHEMYBOX_BUTTON_DISMANTLING_OK"));
        pszNotice = L"UIIT_STT_ALCHEMYBOX_NOTICE_DISMANTLING";
    }
    else if ( byMode == MODE_REINFORCE )
    {
        m_pTitle->SetText(Text(L"UIIT_PAG_ALCHEMYBOX_TITLE_REINFORCE"));
        static_cast<CNIFWnd*>(FindChildById(CONTROL_OK))->SetText(Text(L"UIIT_CTL_ALCHEMYBOX_BUTTON_STRENGTHENING"));
        pszNotice = L"UIIT_STT_SPECIAL_ENCHANT_WARNING";
    }
    else
    {
        return;
    }
    m_pNotice->AddTextW(*g_TextStringManager.GetText(pszNotice), 0, (DWORD)-1, (DWORD)-1, (DWORD)-1, 0, 0);
}

// 0x59EFA0
void CNIFMiniConfirm::ShowAlchemyItem(CIFSlotWithHelp* pSource)
{
    CSOItem* pSourceItem = pSource->GetSlotObject();
    CSOItem item;
    item = *pSourceItem;
    item.SetQuantity(pSourceItem->GetOverlapCount());
    item.SetRefItemId(pSourceItem->GetRefItemId());

    m_pSlot->SetSlotObject(pSourceItem);
    m_pSlot->m_slotItem = item;
    m_pSlot->m_slotItem.SetRefItemId(item.GetRefItemId());
    m_pSlot->SetSourceSlot(pSource->GetSourceIndex());
    m_pSlot->SetTooltipText(&pSource->m_wstrTooltip);
    m_pSlot->SetPrimaryTextureName(pSource->m_primaryTextureName, 0, 0);
    m_pSlot->SetSubKind(pSource->GetSlotKind());
    m_pSlot->SetHelpTarget(pSource->GetHelpTargetId());
    m_pSlot->SetHelpKind(pSource->GetHelpKind());

    wchar_t szName[256];
    swprintf_s(szName, 256, L"%s + %d",
               g_TextStringManager.GetText(m_pSlot->m_slotItem.GetRefObjData()->strNameStrID)->c_str(),
               m_pSlot->m_slotItem.GetOptLevel());
    LWString strName(szName);
    m_pNotice->Clear();
    m_pNotice->AddTextW(strName, 0, (DWORD)-1, (DWORD)-1, (DWORD)-1, 0, 2);
}
