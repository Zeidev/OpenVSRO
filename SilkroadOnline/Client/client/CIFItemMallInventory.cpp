#include "CIFItemMallInventory.h"
#include "CIFInventory.h"
#include "CIFMainPopup.h"
#include "CIFButton.h"
#include "CIFSpinButtonCtrl.h"
#include "CIFSlotWithHelp.h"
#include "CIFSelectableArea.h"
#include "CIFItemMallTrunkExpandBar.h"
#include "CSOItem.h"
#include "Data/CItemData.h"                     // SItemRecord::strAssocFileIcon
#include "CGInterface.h"                        // g_pCGInterface->GetMainPopup
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEC508 (registered at 0xD72810): "CIFItemMallInventory", sizeof 0x3A0, base CIFWnd.
SGWndRuntimeClass g_CIFItemMallInventoryRuntimeClass("CIFItemMallInventory",
                                                     CIFItemMallInventory::CreateObject,
                                                     CIFItemMallInventory::DestroyObject,
                                                     &g_CIFWndRuntimeClass,
                                                     sizeof(CIFItemMallInventory), 0);

// 0xDCB1D0: the CIFItemMallInventory message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFItemMallInventory, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFItemMallInventory::RefreshSelectedPage)   // 0x7D2540
END_MSGMAP()

namespace
{
    const char* const s_szLayout          = "resinfo\\ifitemmallinventory.txt";
    const char* const s_szBlockedSlot     = "interface\\pet\\pt_block.ddj";
    const char* const s_szExpandIcon      = "interface\\mall\\mall_inven_icon.ddj";
    const char* const s_szExpandIconOff   = "interface\\mall\\mall_inven_icon_disable.ddj";
    const char* const s_szTabOff          = "interface\\ifcommon\\com_tab_off.ddj";
    const char* const s_szTabOn           = "interface\\ifcommon\\com_tab_on.ddj";

    enum
    {
        CONTROL_EXPAND_BUTTON  = 11,
        CONTROL_PAGE_SPIN      = 12,
        CONTROL_EXPAND_BAR     = 51,     // 51 .. 53
        EXPAND_BAR_COUNT       = 3,
        CONTROL_TAB_BASE       = 80,     // the page tabs 80 ..
        CONTROL_SLOT_BASE      = 100,    // the slot windows 100 ..
        SLOTS_PER_PAGE         = 32,
        SLOTS_PER_ROW          = 4
    };
}

// 0x7D2560
CIFItemMallInventory::CIFItemMallInventory()   // : CIFWnd() (0x654520)
{
    m_pExpandButton = NULL;
    m_ppExpandBars = NULL;
    m_byCurrentPage = 0;
}

// 0x7D2690 (scalar deleting 0x7D27B0): the vectors are freed, then ~CIFWnd (0x653720).
CIFItemMallInventory::~CIFItemMallInventory()
{
    if ( m_ppExpandBars )
    {
        // operator new (malloc in this CRT) in OnCreate, freed with free.
        free(m_ppExpandBars);
        m_ppExpandBars = NULL;
    }
}

// 0x7D2620
CIFItemMallInventory* CIFItemMallInventory::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFItemMallInventory));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFItemMallInventory();
}

// 0x7D22A0
void CIFItemMallInventory::DestroyObject(CIFItemMallInventory* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFItemMallInventory();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x7D25F0)
void* CIFItemMallInventory::GetClassMetadataAddress()
{
    return &g_CIFItemMallInventoryRuntimeClass;
}

// slot 1 (0x7D2610): the dword at record+0x0C (0xEEC514).
INT_PTR CIFItemMallInventory::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFItemMallInventoryRuntimeClass.pParent;
}

// slot 3 (0x7D22C0)
void* CIFItemMallInventory::GetSharedDispatchMetadata()
{
    return &g_CIFItemMallInventoryMessageMap;
}

// slot 4 (0x7D22D0)
int CIFItemMallInventory::ReturnMinusOneForArgument(void* pId)
{
    const unsigned int nId = (unsigned int)(UINT_PTR)pId;
    const unsigned int nTabs = (unsigned int)m_vecTabs.size();
    if ( nId < CONTROL_TAB_BASE || nId >= nTabs + CONTROL_TAB_BASE )
        return -1;
    for ( unsigned int i = 0; i < nTabs; ++i )
    {
        if ( nId == i + CONTROL_TAB_BASE )
            return CONTROL_TAB_BASE;
    }
    return -1;
}

// slot 10 (0x7D27D0): CIFWnd's OnCreate is not called.
char CIFItemMallInventory::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_resource.CreateControlsFromLayout(LString("ExpandInven"), this);

    m_pExpandButton = static_cast<CIFButton*>(m_resource.FindValueByKey(CONTROL_EXPAND_BUTTON, true));
    m_pExpandButton->SetEnabled(false);
    m_pInventory = g_pCGInterface->GetMainPopup()->GetInventory();

    // operator new (malloc in this CRT); freed with free in the destructor.
    m_ppExpandBars = static_cast<CIFItemMallTrunkExpandBar**>(::operator new(EXPAND_BAR_COUNT * sizeof(CIFItemMallTrunkExpandBar*)));
    for ( int i = 0; i < EXPAND_BAR_COUNT; ++i )
    {
        m_ppExpandBars[i] = static_cast<CIFItemMallTrunkExpandBar*>(m_resource.FindValueByKey(CONTROL_EXPAND_BAR + i, true));
        m_ppExpandBars[i]->SetIconTextures(LString(s_szExpandIcon), LString(s_szExpandIconOff));
        m_ppExpandBars[i]->SetExpanded(0, 0);
    }
    m_ppExpandBars[0]->SetExpanded(1, 32);

    m_pPageSpin = static_cast<CIFSpinButtonCtrl*>(m_resource.FindValueByKey(CONTROL_PAGE_SPIN, true));
    m_pPageSpin->SetMaximum((BYTE)m_pInventory->GetTabCount() - 1);

    const BYTE bySlotCount = (BYTE)m_pInventory->GetSlotCount();
    const BYTE byItemCount = m_pInventory->GetItemListSize();
    int nColumn = 0;
    int nRow = 0;
    for ( int nSlot = 0; nSlot < bySlotCount; ++nSlot )
    {
        if ( nSlot % SLOTS_PER_PAGE == 0 )
        {
            nColumn = 0;
            nRow = 0;
        }
        RECT rcSlot;
        rcSlot.left   = 36 * nColumn + 17;
        rcSlot.top    = 36 * nRow + 19;
        rcSlot.right  = 32;      // width
        rcSlot.bottom = 32;      // height
        CIFSlotWithHelp* pSlot = static_cast<CIFSlotWithHelp*>(
            CGWnd::CreateWnd(this, &g_CIFSlotWithHelpRuntimeClass, &rcSlot, CONTROL_SLOT_BASE + nSlot, 0));
        RECT rcMargins = { 0, 0, 0, 0 };
        pSlot->SetClientMargins(&rcMargins);
        pSlot->SetHelpTarget(nSlot);
        pSlot->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_ITEM_51);
        pSlot->m_bSlotEnabled = 1;               // 0x666810
        pSlot->m_nSourceIndex = nSlot;           // 0x6667D0
        m_vecSlots.push_back(pSlot);

        if ( nSlot < byItemCount )
        {
            SetInventorySlot(nSlot, m_pInventory->GetItemAt(nSlot));
        }
        else
        {
            pSlot->SetPrimaryTextureName(LString(s_szBlockedSlot), 0, 0);
            pSlot->SetEnabled(0);
        }
        if ( ++nColumn == SLOTS_PER_ROW )
        {
            ++nRow;
            nColumn = 0;
        }
    }
    ShowInventoryPage(0);
    return 1;
}

// 0x7D2340
void CIFItemMallInventory::ShowInventoryPage(BYTE byPage)
{
    const unsigned int nFirst = SLOTS_PER_PAGE * byPage;
    for ( unsigned int i = 0; i < m_vecSlots.size(); ++i )
    {
        if ( i < nFirst || i >= nFirst + SLOTS_PER_PAGE )
            m_vecSlots.at(i)->SetVisible(0);
        else
            m_vecSlots.at(i)->SetVisible(1);
    }
}

// 0x7D23D0
void CIFItemMallInventory::SetInventorySlot(int nSlot, CSOItem* pItem)
{
    if ( nSlot >= (int)m_vecSlots.size() )
        return;
    if ( pItem->m_bValid )
    {
        // The item's icon; GetRefObjData is not checked for NULL.
        m_vecSlots.at(nSlot)->SetPrimaryTextureName(LString(pItem->GetRefObjData()->strAssocFileIcon), 0, 0);
        m_vecSlots.at(nSlot)->SetSlotObject(pItem);
    }
    else
    {
        m_vecSlots.at(nSlot)->SetPrimaryTextureName(LString(), 0, 0);
        m_vecSlots.at(nSlot)->SetSlotObject(NULL);
    }
}

// 0x7D2540
void CIFItemMallInventory::RefreshSelectedPage()
{
    ShowInventoryPage((BYTE)m_pPageSpin->GetValue());
}

// 0x7D2B60
void CIFItemMallInventory::RefreshInventoryCapacity()
{
    const BYTE byTabCount = (BYTE)m_pInventory->GetTabCount();
    for ( unsigned int nTab = (unsigned int)m_vecTabs.size(); (int)nTab < byTabCount; ++nTab )
    {
        RECT rcTab = { (LONG)(62 * nTab + 7), -22, 60, 24 };
        CIFSelectableArea* pTab = static_cast<CIFSelectableArea*>(
            CGWnd::CreateWnd(this, &g_CIFSelectableAreaRuntimeClass, &rcTab, CONTROL_TAB_BASE + nTab, 0));
        RECT rcMargins = { 0, 0, 0, 0 };
        pTab->SetClientMargins(&rcMargins);
        pTab->SetFontHandle(g_pMainFrame->GetFontHandle(0));
        pTab->SetFontOption(0);
        pTab->SetStateTextures(LString(s_szTabOn), LString(s_szTabOff), LString());
        LWString strKey;
        if ( nTab != 0 )
        {
            strKey.assign(L"UIIT_STT_INVENTORY_EXTENSION_TEB", 32);
            pTab->SetSelected(0);
        }
        else
        {
            strKey.assign(L"UIIT_CTL_BELOINGING", 19);
            pTab->SetSelected(1);
        }
        pTab->SetLayoutValue1(1);
        pTab->SetLayoutValue2(1);
        pTab->SetText(g_TextStringManager.GetText(strKey)->c_str());
        m_vecTabs.push_back(pTab);
    }

    const BYTE bySlotCount = (BYTE)m_pInventory->GetSlotCount();
    const BYTE byItemCount = m_pInventory->GetItemListSize();
    int nColumn = 0;
    int nRow = 0;
    for ( int nSlot = 0; nSlot < bySlotCount; ++nSlot )
    {
        if ( (nSlot & (SLOTS_PER_PAGE - 1)) == 0 )
        {
            nColumn = 0;
            nRow = 0;
        }
        CIFSlotWithHelp* pSlot;
        if ( nSlot < (int)m_vecSlots.size() )
        {
            pSlot = m_vecSlots[nSlot];
        }
        else
        {
            RECT rcSlot;
            rcSlot.left   = 36 * nColumn + 17;
            rcSlot.top    = 36 * nRow + 27;
            rcSlot.right  = 32;      // width
            rcSlot.bottom = 32;      // height
            pSlot = static_cast<CIFSlotWithHelp*>(
                CGWnd::CreateWnd(this, &g_CIFSlotWithHelpRuntimeClass, &rcSlot, CONTROL_SLOT_BASE + nSlot, 0));
            RECT rcMargins = { 0, 0, 0, 0 };
            pSlot->SetClientMargins(&rcMargins);
            pSlot->SetHelpTarget(nSlot);
            pSlot->SetSlotKind(CIFSlotWithHelp::SLOT_KIND_ITEM_51);
            pSlot->m_bSlotEnabled = 1;               // 0x666810
            pSlot->m_nSourceIndex = nSlot;           // 0x6667D0
            m_vecSlots.push_back(pSlot);
        }

        if ( nSlot < byItemCount )
        {
            SetInventorySlot(nSlot, m_pInventory->GetItemAt(nSlot));
        }
        else
        {
            pSlot->SetPrimaryTextureName(LString(s_szBlockedSlot), 0, 0);
            pSlot->SetEnabled(0);
        }
        if ( ++nColumn == SLOTS_PER_ROW )
        {
            nColumn = 0;
            ++nRow;
        }
    }
    ShowInventoryPage(m_byCurrentPage);
}
