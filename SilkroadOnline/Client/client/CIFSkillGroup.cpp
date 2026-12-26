#include "CIFSkillGroup.h"
#include "CIFSkillSlot.h"
#include "CIFSlotWithHelp.h"
#include "CIFStatic.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SMasterySlotTable.h"
#include "Data/SkillGroupData.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEA63C (registered at 0xD6C1D0): "CIFSkillGroup", sizeof 0x388, base CIFWnd.
SGWndRuntimeClass g_CIFSkillGroupRuntimeClass("CIFSkillGroup", CIFSkillGroup::CreateObject,
                                              CIFSkillGroup::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFSkillGroup), 0);

namespace
{
    const char* const s_szLayout       = "resinfo\\ifskill_group.txt";
    const char* const s_szFocusSuffix  = "_focus.ddj";
    const char* const s_szEmptyColumn  = "interface\\skill\\skl_mastery_nothing.ddj";
    const int         COLUMN_STEP      = 36;
    const int         COLUMN_X         = 37;
    const int         COLUMN_Y         = 3;
    const int         SLOT_WIDTH       = 36;
    const int         SLOT_HEIGHT      = 56;
    const int         EMPTY_SIZE       = 32;
    const LString::size_type EXTENSION_LENGTH = 4;   // ".ddj"
}

// 0x69F5B0
CIFSkillGroup::CIFSkillGroup()   // : CIFWnd() (0x654520), the slot map
    : m_dwMasteryId(0)
{
    // The mode, the row and the icon are set by OnCreate / SetSkillGroup.
}

// 0x69F4C0 (scalar deleting 0x69F660, CTextBoard thunk 0x69F590): the slot map (the slots stay with
// the window tree), then ~CIFWnd (0x653720).
CIFSkillGroup::~CIFSkillGroup()
{
}

// 0x69F680
CIFSkillGroup* CIFSkillGroup::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSkillGroup));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSkillGroup();
}

// 0x69D990
void CIFSkillGroup::DestroyObject(CIFSkillGroup* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSkillGroup();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x69F580)
void* CIFSkillGroup::GetClassMetadataAddress()
{
    return &g_CIFSkillGroupRuntimeClass;
}

// slot 1 (0x69F5A0): the dword at record+0x0C (0xEEA648).
INT_PTR CIFSkillGroup::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSkillGroupRuntimeClass.pParent;
}

// slot 10 (0x69DFF0)
char CIFSkillGroup::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pIcon = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_ICON, true));
    m_pIcon->SetSlotKind(ICON_SLOT_KIND);
    m_pIcon->SetFlag64(0);
    SetMode(1);
    return 1;
}

// 0x69EF80
void CIFSkillGroup::SetSkillGroup(WORD wMasteryId, DWORD nRow)
{
    m_dwMasteryId = wMasteryId;
    m_nRow = nRow;

    // The group icon and its focus picture ("<icon>_focus.ddj").
    LString strIcon(g_GlobalDataManager.FindSkillGroupData(wMasteryId, nRow)->GetData()->strIcon, 0,
                    LString::npos);
    m_pIcon->SetPrimaryTextureName(strIcon, 0, 0);
    if ( strIcon.size() > EXTENSION_LENGTH )
    {
        strIcon = strIcon.substr(0, strIcon.size() - EXTENSION_LENGTH);
        strIcon.append(s_szFocusSuffix);
        m_pIcon->SetAuxiliaryTextureName(strIcon);
    }
    m_pIcon->SetHelpText(*g_TextStringManager.GetText(
        g_GlobalDataManager.GetSkillGroupRecord(wMasteryId, nRow)->strDescStrID));

    // A slot per skill line of the row.
    SMasterySlotTable* pTable = g_GlobalDataManager.FindMasterySlotTable(wMasteryId);
    SMasterySlotTable::SlotRow* pRow = pTable->vecRows[nRow];
    int nLastColumn = 0;
    for ( SMasterySlotTable::SlotRow::iterator it = pRow->begin(); it != pRow->end(); ++it )
    {
        const int nColumn = (int)(*it)->dwColumn;
        RECT rcSlot = { COLUMN_STEP * nColumn + COLUMN_X, COLUMN_Y, SLOT_WIDTH, SLOT_HEIGHT };
        CIFSkillSlot* pSlot = static_cast<CIFSkillSlot*>(
            CGWnd::CreateWnd(this, &g_CIFSkillSlotRuntimeClass, &rcSlot, nColumn + CONTROL_SLOT_BASE, 0));
        m_mapSlots.insert(SlotMap::value_type(nColumn, pSlot));
        if ( nColumn > nLastColumn )
            nLastColumn = nColumn;
    }

    // The columns after the last one show the empty picture.
    for ( int nColumn = nLastColumn + 1; nColumn < COLUMN_COUNT; ++nColumn )
    {
        RECT rcEmpty = { COLUMN_STEP * nColumn + COLUMN_X, COLUMN_Y, EMPTY_SIZE, EMPTY_SIZE };
        CIFStatic* pEmpty = static_cast<CIFStatic*>(
            CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rcEmpty, nColumn + CONTROL_SLOT_BASE, 0));
        pEmpty->SetPrimaryTextureName(LString(s_szEmptyColumn), 0, 0);
    }
}
