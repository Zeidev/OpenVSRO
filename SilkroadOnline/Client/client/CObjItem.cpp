#include "CObjItem.h"

#include "Condition_Item.h"                 // the owned condition class (Condition_* batch)
#include "CCObjCharacter.h"                 // the queried character model (equipment slots)
#include "Data/RefShopLookups.h"            // SItemRecord, g_GlobalDataManager (0x93F5F0 item lookup)

typedef CharacterVisualChange::Condition   Condition;
typedef CharacterVisualChange::VisualData  VisualData;

// 0x4E9A50: the base ctor zeroes m_dwID / m_pCondition / m_pVisualData; this installs the CObjItem
// vftable (both compiler-emitted).
CharacterVisualChange::CObjItem::CObjItem()
{
}

// 0x4E9A70 (vftable slot 5)
Condition* CharacterVisualChange::CObjItem::CreateCondition()
{
    return new CharacterVisualChange::Condition_Item;   // 0x4E81F0 ctor, m_value = 1 (null-guarded new)
}

// 0x4EA260 (vftable slot 6)
VisualData* CharacterVisualChange::CObjItem::CreateVisualData()
{
    return new VisualData;   // operator new(0x50) + VisualData() (0x4EA1D0), null-guarded
}

// 0x4E8830 (vftable slot 3): refuse (return 0) only for a weapon-slot item while the character's
// alternate appearance is active; otherwise accept (1).
int CharacterVisualChange::CObjItem::AcceptRequest(const CCObjCharacter* pChar)
{
    if (!pChar)
        return 1;
    UINT nSlot = (UINT)pChar->FindEquipmentSlot(m_dwID);
    if (nSlot >= 9)
        return 1;
    if (nSlot != 6 && nSlot != 7)   // only the two weapon slots matter
        return 1;
    return pChar->IsRiding() == 1 ? 0 : 1;
}

// 0x4E8870 (vftable slot 4): 1 when this item's visual is currently applied on the character, else 0.
int CharacterVisualChange::CObjItem::RejectSecondaryRequest(const CCObjCharacter* pChar)
{
    if (!pChar)
        return 0;
    return pChar->IsEquipVisualChanged(m_dwID) == 1 ? 1 : 0;
}

// 0x4EA960 (vftable slot 2): fill pOut from the item equipped in this object's slot. The zeroing
// prologue leaves pOut cleared on every early-out.
int CharacterVisualChange::CObjItem::BuildVisualOutput(const CCObjCharacter* pChar, VisualOutput* pOut)
{
    pOut->nField10 = 0;
    pOut->byFlag   = 0;
    pOut->nField08 = -1;
    pOut->nField04 = 0;
    pOut->strVisual.erase();   // original assigns an empty range, i.e. clears the string
    pOut->dwID     = 0;

    if (!pChar)
        return 0;

    UINT nSlot = (UINT)pChar->FindEquipmentSlot(m_dwID);
    if (nSlot >= 9)
        return 0;

    SItemRecord* pItem = pChar->GetEquippedItemData(nSlot);
    if (!pItem || pItem->HasModelFile() != TRUE)
        return 0;

    const LString* pName = &pItem->strModelFile;
    if (pItem->strModelFile.empty())
    {
        if (pItem->dwOrgObjID)
            pName = &g_GlobalDataManager.GetItemData(pItem->dwOrgObjID)->strModelFile;
        if (pName->empty())
            return 0;
    }

    pOut->nField10 = reinterpret_cast<INT_PTR>(pItem);                     // header: int (really CItemData*)
    pOut->byFlag   = pChar->GetEquipPlus(nSlot);
    pOut->nField08 = (int)nSlot;
    pOut->strVisual.assign(*pName, 0, LString::npos);
    pOut->dwID     = m_dwID;
    if (nSlot == 6 || nSlot == 7)
        pOut->nField04 = 1;
    return 1;
}
