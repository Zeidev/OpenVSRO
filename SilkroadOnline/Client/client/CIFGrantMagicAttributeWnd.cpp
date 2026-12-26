#include "CIFGrantMagicAttributeWnd.h"
#include "CIFGrantMagicAttributeSlot.h"
#include "CIFSlotWithHelp.h"
#include "CIFScrollManager.h"
#include "CIFMainPopup.h"                       // GetInventory
#include "CIFInventory.h"
#include "CSOItem.h"
#include "Data/CItemData.h"                     // SItemRecord (wTypeBits, byExt534)
#include "Data/MagicOptionData.h"               // SMagicOptionRecord
#include "TypeID.h"
#include "SMagicAttributeText.h"                // FormatAvatarAttributeDescription
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CInterfaceNetSender.h"                // g_InterfaceNetSender
#include "CGInterface.h"                        // g_pCGInterface
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <wchar.h>                              // wcslen
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEC9E8 (registered at 0xD73E50): "CIFGrantMagicAttributeWnd", sizeof 0x7DC, base CIFMainFrame.
SGWndRuntimeClass g_CIFGrantMagicAttributeWndRuntimeClass("CIFGrantMagicAttributeWnd",
                                                          CIFGrantMagicAttributeWnd::CreateObject,
                                                          CIFGrantMagicAttributeWnd::DestroyObject,
                                                          &g_CIFMainFrameRuntimeClass,
                                                          sizeof(CIFGrantMagicAttributeWnd), 0);

// 0x00DD0F3C: the CIFGrantMagicAttributeWnd message map (Escape -> OnKeyDown, the cancel button ->
// OnCancel, the grant button -> RequestAttributeGrant, the attribute slots -> OnAttributeSelected;
// registered by the dynamic initializer 0xD73E60).
BEGIN_MSGMAP(CIFGrantMagicAttributeWnd, CIFMainFrame)
    MSGMAP_ENTRY(0x102, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFGrantMagicAttributeWnd::OnKeyDown) // 0x808CC0
    MSGMAP_ENTRY(0x1, 0x0, 5, 5, MSGSIG_V, CIFGrantMagicAttributeWnd::RequestAttributeGrant)     // 0x80A8C0
    MSGMAP_ENTRY(0x1, 0x0, 6, 6, MSGSIG_V, CIFGrantMagicAttributeWnd::OnCancel)                  // 0x808CB0
    MSGMAP_ENTRY(0x1, 0x0, 60, 60, MSGSIG_V, CIFGrantMagicAttributeWnd::OnAttributeSelected)     // 0x80A810
END_MSGMAP()

namespace
{
    const char* const s_szLayout     = "resinfo\\ifgrantmagicattributewnd.txt";
    const char* const s_szRowBar     = "interface\\guild\\gil_bar02_deselect.ddj";

    const int   CONTROL_ITEM_SLOT    = 8;      // CIFSlotWithHelp
    const int   CONTROL_DESCRIPTION  = 9;
    const int   CONTROL_SCROLL       = 32;     // CIFScrollManager
    const int   CONTROL_ROW_BAR      = 40;     // the row bars 40..44
    const int   ROW_BAR_COUNT        = 5;
    const int   CONTROL_ATTRIBUTE    = 60;     // the attribute slots 60..79
    const int   ATTRIBUTE_SLOT_COUNT = 20;
    const int   NONE                 = -1;

    const DWORD SLOT_KIND_GRANT      = 156;    // the item slot's kind (this window's id)
    const DWORD SLOT_KIND_INVENTORY  = 70;     // a slot of the inventory

    const int   SCROLL_ROW_HEIGHT    = 23;
    const int   SCROLL_VISIBLE_ROWS  = 5;
    const RECT  s_rcAttributeSlot    = { 0, 0, 215, 24 };

    const int   KEY_ESCAPE           = 27;

    // The avatar parts (TypeID4 of the item).
    const BYTE  AVATAR_HAT           = 1;
    const BYTE  AVATAR_DRESS         = 2;
    const BYTE  AVATAR_ATTACHMENT    = 3;

    const wchar_t* Text(const wchar_t* pszKey)
    {
        return g_TextStringManager.GetText(pszKey)->c_str();
    }
}

// 0x80AC40
CIFGrantMagicAttributeWnd::CIFGrantMagicAttributeWnd()   // : CIFMainFrame() (0x816F20)
{
    // m_slots constructed by the member; the other fields are set by OnCreate.
}

// 0x80AB70 (scalar deleting 0x80ACD0)
CIFGrantMagicAttributeWnd::~CIFGrantMagicAttributeWnd()
{
    // m_slots destroyed by the member; ~CIFMainFrame (0x816F60) - implicit.
}

// 0x80ACF0
CIFGrantMagicAttributeWnd* CIFGrantMagicAttributeWnd::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFGrantMagicAttributeWnd));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFGrantMagicAttributeWnd();
}

// 0x808C30
void CIFGrantMagicAttributeWnd::DestroyObject(CIFGrantMagicAttributeWnd* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFGrantMagicAttributeWnd();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x80AC10)
void* CIFGrantMagicAttributeWnd::GetClassMetadataAddress()
{
    return &g_CIFGrantMagicAttributeWndRuntimeClass;
}

// slot 1 (0x80AC30): the dword at record+0x0C (0xEEC9F4).
INT_PTR CIFGrantMagicAttributeWnd::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFGrantMagicAttributeWndRuntimeClass.pParent;
}

// slot 3 (0x808C50)
void* CIFGrantMagicAttributeWnd::GetSharedDispatchMetadata()
{
    return &g_CIFGrantMagicAttributeWndMessageMap;
}

// slot 4 (0x808C60)
int CIFGrantMagicAttributeWnd::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int nSlot = 0; nSlot < ATTRIBUTE_SLOT_COUNT; ++nSlot )
    {
        if ( nId == CONTROL_ATTRIBUTE + nSlot )
            return CONTROL_ATTRIBUTE;
    }
    return -1;
}

// slot 43 (0x808C90)
char CIFGrantMagicAttributeWnd::CloseWindow()
{
    g_pCGInterface->ToggleGrantMagicAttributeWnd(0);
    g_pCGInterface->SendNpcCloseRequest();
    return 0;
}

// 0x808CB0
char CIFGrantMagicAttributeWnd::OnCancel()
{
    return CloseWindow();
}

// 0x808CC0
int CIFGrantMagicAttributeWnd::OnKeyDown(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    OnCancel();
    return 1;
}

// 0x8092F0
void CIFGrantMagicAttributeWnd::RefreshItemDescription()
{
    LWString strDescription;
    SItemRecord* pRecord = m_pItem->GetRefObjData();
    const int nFreePlaces = (int)pRecord->byExt534 - (int)m_pItem->GetPositiveParamNum();

    // Empty for a TypeID4 other than 1..3 (uninitialised in the original).
    wchar_t szLine[128] = { 0 };
    const BYTE byPart = STypeID(m_pItem->GetRefObjData()->wTypeBits).GetTID4();
    if ( byPart == AVATAR_HAT )
        swprintf_s(szLine, 128, L"%s - ", Text(L"UIIT_STT_SILKMALL_HAT"));
    else if ( byPart == AVATAR_DRESS )
        swprintf_s(szLine, 128, L"%s - ", Text(L"UIIT_STT_SILKMALL_DRESS"));
    else if ( byPart == AVATAR_ATTACHMENT )
        swprintf_s(szLine, 128, L"%s - ", Text(L"UIIT_STT_SILKMALL_ATTACH"));
    strDescription.assign(szLine, wcslen(szLine));

    const wchar_t* pszUnit = Text(L"UIIT_STT_UNIT");
    swprintf_s(szLine, 128, L"%s: %d%s", Text(L"UIIT_STT_AVATAR_MAGICOPTION_ADD_COUNT"), nFreePlaces, pszUnit);
    strDescription.append(szLine, wcslen(szLine));
    m_pDescription->SetText(strDescription.c_str());
}

// 0x809C10
void CIFGrantMagicAttributeWnd::ClearAttributeSlots()
{
    m_pScroll->ClearItemList();
    for ( AttributeSlotMap::iterator it = m_slots.begin(); it != m_slots.end(); ++it )
        CGWnd::ScheduleWindowDelete(it->second);
    m_slots.clear();
}

// slot 10 (0x80A190)
char CIFGrantMagicAttributeWnd::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("OptionList"), this);

    m_pItemSlot = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ITEM_SLOT, true));
    m_pItemSlot->SetSlotKind(SLOT_KIND_GRANT);
    m_pItemSlot->m_bSlotEnabled = 1;
    m_pItemSlot->SetSlotObject(NULL);

    m_pDescription = m_resource.FindValueByKey(CONTROL_DESCRIPTION, true);
    m_pDescription->SetText(L"");

    m_pScroll = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_SCROLL, true));
    m_pScroll->SetKeepItemVisibility(1);
    ClearAttributeSlots();
    m_pScroll->SetRowHeight(SCROLL_ROW_HEIGHT);
    m_pScroll->SetVisibleItemCount(SCROLL_VISIBLE_ROWS);
    m_pScroll->SetTopOffset(0);
    m_pScroll->ConfigureMargins(0, 0);

    for ( int nRow = 0; nRow < ROW_BAR_COUNT; ++nRow )
        m_resource.FindValueByKey(CONTROL_ROW_BAR + nRow, true)->SetPrimaryTextureName(LString(s_szRowBar), 0, 0);
    m_nSelectedId = NONE;
    return 1;
}

// slot 28 (0x80A320)
char CIFGrantMagicAttributeWnd::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int /*nDepth*/)
{
    CIFSlotWithHelp* pSourceSlot = static_cast<CIFSlotWithHelp*>(pSource);
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    if ( pSourceSlot->GetSlotKind() != SLOT_KIND_INVENTORY )
        return 1;

    m_pItem = pInventory->GetItemAt(pSourceSlot->GetSourceIndex());
    const STypeID type(m_pItem->GetRefObjData()->wTypeBits);
    if ( !(type.IsItem() && type.GetTID2() == 1 && type.GetTID3() == 13 && !type.IsTypeId_3_1_13_4()) )
    {
        g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_STT_AVATAR_MAGICOPTION_ONLY_AVATAR"));
        return 1;
    }

    m_nSelectedId = NONE;
    ClearAttributeSlots();
    m_pItemSlot->SetFlag64(1);
    m_pItemSlot->m_bSlotEnabled = 1;
    m_pItemSlot->SetSlotObject(m_pItem);
    m_pItemSlot->SetSourceSlot(pSourceSlot->GetSourceIndex());
    RefreshItemDescription();

    // One slot per attribute the item's kind may still get.
    CSOItem::CategoryOptionVec& vecOptions = *m_pItem->GetCategoryOptions();
    int nRow = 0;
    for ( CSOItem::CategoryOptionVec::iterator it = vecOptions.begin(); it != vecOptions.end(); ++it, ++nRow )
    {
        CIFGrantMagicAttributeSlot* pSlot = static_cast<CIFGrantMagicAttributeSlot*>(
            CGWnd::CreateWnd(this, &g_CIFGrantMagicAttributeSlotRuntimeClass, &s_rcAttributeSlot,
                             CONTROL_ATTRIBUTE + nRow, 0));
        const SMagicOptionRecord* pOption = *it;

        // The upper bound of the value: the last non-zero half word of Param2..Param4 (high word first).
        WORD wMax = 0;
        for ( int nParam = 1; nParam < 4; ++nParam )
        {
            const DWORD dwParam = (DWORD)pOption->anParam[nParam];
            if ( !HIWORD(dwParam) )
                break;
            wMax = HIWORD(dwParam);
            if ( !LOWORD(dwParam) )
                break;
            wMax = LOWORD(dwParam);
        }
        const LWString strText = FormatAvatarAttributeDescription(pOption->strMOptName128, wMax,
                                                                  HIWORD((DWORD)pOption->anParam[1]),
                                                                  (DWORD)pOption->anParam[2], false);
        pSlot->SetAttributeText(strText, pOption->strMOptName128);

        if ( nRow >= SCROLL_VISIBLE_ROWS )
            m_pScroll->InsertItem(pSlot, 1, 0);
        else
            m_pScroll->InsertItem(pSlot, 4, nRow);
        m_slots.insert(AttributeSlotMap::value_type(CONTROL_ATTRIBUTE + nRow, pSlot));
    }
    return 1;
}

// 0x80A6A0
void CIFGrantMagicAttributeWnd::OnItemRemoved(CGWnd* pSlot)
{
    if ( pSlot == m_pItemSlot )
    {
        m_pItemSlot->ClearSlot();
        m_pItemSlot->SetFlag64(0);
        ClearAttributeSlots();
    }
    m_pDescription->SetText(L"");
}

// 0x80A6F0
void CIFGrantMagicAttributeWnd::OnAttributeRemoved(DWORD dwRefItemId)
{
    if ( dwRefItemId == m_pItem->GetRefItemId() )
    {
        AttributeSlotMap::iterator it = m_slots.find(m_nSelectedId);
        if ( it != m_slots.end() )
        {
            CIFGrantMagicAttributeSlot* pSlot = it->second;
            pSlot->SetAttributeText(LWString(L""), LWString(L""));
            CGWnd::ScheduleWindowDelete(pSlot);
            m_pScroll->RemoveItem(pSlot);
            m_slots.erase(it);
            m_nSelectedId = NONE;
        }
    }
    RefreshItemDescription();
}

// 0x80A810
void CIFGrantMagicAttributeWnd::OnAttributeSelected()
{
    m_nSelectedId = CGWnd::GetMessageSenderControlId();
    for ( AttributeSlotMap::iterator it = m_slots.begin(); it != m_slots.end(); ++it )
        it->second->SetSelected(false);
    AttributeSlotMap::iterator itSelected = m_slots.find(m_nSelectedId);
    if ( itSelected != m_slots.end() )
        itSelected->second->SetSelected(true);
}

// 0x80A8C0
void CIFGrantMagicAttributeWnd::RequestAttributeGrant()
{
    if ( !m_pItemSlot )
        return;
    const BYTE bySlot = (BYTE)m_pItemSlot->GetSourceSlot();
    if ( !m_pItem || m_nSelectedId == NONE )
        return;
    if ( m_pItem->GetPositiveParamNum() >= m_pItem->GetRefObjData()->byExt534 )
    {
        g_pCGInterface->ShowSystemMessageByType(0, Text(L"UIIT_MSG_AVATAR_MAGICOPTION_ADD_ERORR"));
        return;
    }
    AttributeSlotMap::iterator it = m_slots.find(m_nSelectedId);
    if ( it != m_slots.end() )
    {
        LWString strCode;
        it->second->GetAttributeCode(&strCode);
        g_InterfaceNetSender.SendGrantMagicAttribute(bySlot, &strCode);
    }
}
