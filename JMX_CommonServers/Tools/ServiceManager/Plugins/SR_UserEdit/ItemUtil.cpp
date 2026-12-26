#include "ItemUtil.h"

#include <commctrl.h>
#include <stdio.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "GameRefData.h"
#include "RefRecords.h"
#include "SR_UserEdit.h"

using namespace ServerFramework;

// 0x10010D00
std::string GetUserEditItemName(DWORD refItemID)
{
    std::string name;
    CGameRefData* data = CGameRefData::GetInstance();
    const RefObjItem* item = data ? data->GetRefObjItem(refItemID) : NULL;
    if (!item)
        return name;
    name = data->GetText(item->NameStrID128.c_str());
    if (!item->TypeID.Bionic && item->TypeID.TypeID1 == 3 && item->TypeID.TypeID2 == 1 &&
        item->Rarity == 2)
        name.append("^2(RARE)^0", 10);
    return name;
}

// 0x10012810. El editor 11 se fija en las peticiones de Guild Item.
BYTE GetUserEditItemEditor(UserEditItemStorage storage)
{
    switch (storage)
    {
    case USER_EDIT_INVENTORY:   return 9;
    case USER_EDIT_AVATAR:      return 19;
    case USER_EDIT_CHEST:       return 10;
    case USER_EDIT_GUILD_CHEST: return 11;
    default:
        SMLog(33554433, "QueryTarget is not valid!(%d)", storage);
        return 9;
    }
}

CMsg* AllocUserEditItemRequest(WORD shardID, BYTE operation, BYTE editor, BYTE method)
{
    const CERT_SHARD* shard = g_pSMArch->FindShard(shardID);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "Cannot find shard information");
        return NULL;
    }
    CMsg* message = g_pSMNet->AllocMsg(0x7203);
    *message << shard->wManagerID << WORD(0x4007) << operation << editor << method;
    return message;
}

// Prefijo común de 0x10011E90 y 0x1001D0E0.
bool ReadUserEditItemUpdate(CMassiveMsg& message, BYTE operation)
{
    BYTE executed;
    message >> executed;
    if (!executed)
    {
        SMLog(SM_LOG_FATAL, "Failed To Execute Query");
        return false;
    }
    if (operation == USER_EDIT_ITEM_ADD)
        return true;
    LONG result;
    BYTE end;
    message >> result >> end;
    if (result == 1)
        return true;
    const char* error = "Unknown Error!";
    if (operation == USER_EDIT_ITEM_GOLD)
    {
        if (result == -1)
            error = "Cannot Find Owner";
        else if (result == -2)
            error = "Failed To Update DB";
    }
    else
    {
        switch (result)
        {
        case -1: error = "Invalid Target Storage"; break;
        case -2: error = "Cannot Find Owner"; break;
        case -3: error = "Cannot Find Item"; break;
        case -4: error = "Item Mismatch"; break;
        case -5: error = "NOT Item"; break;
        case -6: error = "Tried To Assign Magic Option To Non-Equipable Item"; break;
        case -7: error = "Failed To Update DB"; break;
        }
    }
    SMLog(SM_LOG_FATAL, "Failed To Edit Item/Gold: [%d,%s]", result, error);
    return false;
}

namespace
{
    // 0x10010A50 y 0x10010B40.
    const char* DescribeSlot(BYTE slot, UserEditItemStorage storage, char (&number)[64])
    {
        static const char* const Equipment[] =
        {
            "Helm", "Mail", "ShoulderGuard", "Gauntlet", "Pants", "Boots", "Weapon",
            "Shield/Ammo", "Extra", "Earring", "Necklace", "L-Ring", "R-Ring"
        };
        if (storage == USER_EDIT_INVENTORY && slot < _countof(Equipment))
        {
            sprintf_s(number, sizeof(number), "^4%s^0[%d]", Equipment[slot], slot);
            return "^8Equipment^0";
        }
        sprintf_s(number, sizeof(number), "%d", slot);
        if (storage == USER_EDIT_AVATAR)
            return "^9Avatar Inventory^0";
        if (storage == USER_EDIT_INVENTORY)
            return "^9Inventory^0";
        return "^8Chest^0";
    }

    // 0x10010DF0
    std::string DescribeItem(const UserEditItemRecord& record, const RefObjItem* item)
    {
        std::string description;
        char field[160];
        if (record.creator[0])
        {
            sprintf_s(field, sizeof(field), "[ ^1Creator^0: %.64s ] ", record.creator);
            description = field;
        }
        if (!item)
        {
            SMLog(SM_LOG_WARNING, "RefItem was not found!");
            return description;
        }
        if (!item->TypeID.Bionic && item->TypeID.TypeID1 == 3 && item->TypeID.TypeID2 == 1
            && record.enhancement)
        {
            sprintf_s(field, sizeof(field), "[ ^1OptLvl^0: %d ] ", record.enhancement);
            description += field;
        }
        if (record.variance)
        {
            sprintf_s(field, sizeof(field), "[ ^1Var^0: %I64d ] ", record.variance);
            description += field;
        }
        if (record.magicCount)
        {
            description += "[ ^1MagOpt^0: ";
            for (size_t index = 0; index < record.magicCount && index < _countof(record.magic); ++index)
            {
                if (index)
                    description += ", ";
                sprintf_s(field, sizeof(field), "%d", static_cast<WORD>(record.magic[index].id));
                description += field;
            }
            description += " ]";
        }
        return description;
    }
}

UserEditItemList::UserEditItemList() : m_list(NULL)
{
}

void UserEditItemList::Attach(HWND list)
{
    m_list = list;
}

void UserEditItemList::Clear()
{
    ListView_DeleteAllItems(m_list);
    m_records.clear();
}

// 0x10011D60 y 0x1001CFD0.
void UserEditItemList::Load(CMassiveMsg& message, UserEditItemStorage storage)
{
    Clear();
    BYTE hasRow;
    message >> hasRow;
    while (hasRow)
    {
        UserEditItemRecord record;
        message >> record;
        m_records.insert(Records::value_type(record.slot, record));
        AppendRow(record, storage);
        message >> hasRow;
    }
}

// 0x100119F0 y 0x1001CBF0.
void UserEditItemList::AppendRow(const UserEditItemRecord& record, UserEditItemStorage storage)
{
    const int row = static_cast<int>(ListView_AppendItemText(m_list, "", record.slot));
    ListView_SetItemTextF(m_list, row, 0, "%.128s", record.owner);
    if (record.slot == 255)
    {
        ListView_SetItemTextF(m_list, row, 1, "%s", "^9Gold^0");
        for (int column = 2; column <= 5; ++column)
            ListView_SetItemTextF(m_list, row, column, "%s", "-");
        ListView_SetItemTextF(m_list, row, 6, "%I64d", record.id);
        ListView_SetItemTextF(m_list, row, 7, "%s", "-");
        return;
    }
    char slotNumber[64];
    const char* slotType = DescribeSlot(record.slot, storage, slotNumber);
    ListView_SetItemTextF(m_list, row, 1, "%s", slotType);
    ListView_SetItemTextF(m_list, row, 2, "%s", slotNumber);
    ListView_SetItemTextF(m_list, row, 3, "%I64d", record.id);
    ListView_SetItemTextF(m_list, row, 4, "%s", GetUserEditItemName(record.refItemID).c_str());
    CGameRefData* data = CGameRefData::GetInstance();
    const RefObjItem* item = data ? data->GetRefObjItem(record.refItemID) : NULL;
    int column = 5;
    if (storage == USER_EDIT_GUILD_CHEST)
        ListView_SetItemTextF(m_list, row, column++, "%s", item ? item->NameStrID128.c_str() : "");
    ListView_SetItemTextF(m_list, row, column++, "%d", record.countOrDurability);
    ListView_SetItemTextF(m_list, row, column++, "%I64d", record.serial);
    ListView_SetItemTextF(m_list, row, column, "%s", DescribeItem(record, item).c_str());
}

BYTE UserEditItemList::ReadSlot(int index) const
{
    LVITEMA item = {0};
    item.mask = LVIF_PARAM;
    item.iItem = index;
    SendMessageA(m_list, LVM_GETITEMA, 0, reinterpret_cast<LPARAM>(&item));
    return static_cast<BYTE>(item.lParam);
}

const UserEditItemRecord* UserEditItemList::Selected() const
{
    const int selected = static_cast<int>(ListView_GetFirstSelectedItem(m_list));
    if (selected == -1)
        return NULL;
    const Records::const_iterator record = m_records.find(ReadSlot(selected));
    return record == m_records.end() ? NULL : &record->second;
}

const UserEditItemRecord* UserEditItemList::First() const
{
    return m_records.empty() ? NULL : &m_records.begin()->second;
}

// 0x10012300 y 0x1001D540.
bool UserEditItemList::AddReply(CMassiveMsg& message, UserEditItemRecord record,
                               UserEditItemStorage storage)
{
    LONG slot;
    message >> slot >> record.id >> record.serial;
    if (slot < 0)
    {
        const char* error = "Unknown Error!";
        switch (slot)
        {
        case -1: error = "Invalid Target Storage"; break;
        case -2: error = "Cannot Find Owner"; break;
        case -3: error = "Inventory/Chest Is Full"; break;
        case -4: error = "Unknown DB Error"; break;
        case -5: error = "NOT Item"; break;
        case -6: error = "Tried To Assign Magic Option To Non-Equipable Item"; break;
        case -7: error = "Failed To Alloc New Item"; break;
        case -8: error = "Failed To Update _Items"; break;
        case -9: error = "Failed To Update _Inventory/_Chest"; break;
        }
        SMLog(SM_LOG_FATAL, "Failed To Add Item: %s", error);
        return false;
    }
    record.slot = static_cast<BYTE>(slot);
    m_records.insert(Records::value_type(record.slot, record));
    ListView_DeleteAllItems(m_list);
    int index = 0;
    int selected = -1;
    for (Records::const_iterator it = m_records.begin(); it != m_records.end(); ++it, ++index)
    {
        AppendRow(it->second, storage);
        if (it->first == record.slot)
            selected = index;
    }
    if (selected >= 0)
        ListView_SetItemState(m_list, selected, LVIS_FOCUSED | LVIS_SELECTED,
                              LVIS_FOCUSED | LVIS_SELECTED);
    return true;
}

// 0x10012170 y 0x1001D3C0.
void UserEditItemList::Remove(BYTE slot)
{
    int row = -1;
    while ((row = ListView_GetNextItem(m_list, row, LVNI_ALL)) != -1)
    {
        if (ReadSlot(row) != slot)
            continue;
        m_records.erase(slot);
        ListView_DeleteItem(m_list, row);
        return;
    }
}

void UserEditItemList::Replace(const UserEditItemRecord& record, UserEditItemStorage storage)
{
    Remove(record.slot);
    m_records.insert(Records::value_type(record.slot, record));
    AppendRow(record, storage);
}

// Dibujo de 0x10012B30 y 0x1001DCF0.
LRESULT UserEditItemList::Draw(HWND dialog, LPARAM data) const
{
    const NMLVCUSTOMDRAW* draw = reinterpret_cast<const NMLVCUSTOMDRAW*>(data);
    LRESULT result = CDRF_DODEFAULT;
    switch (draw->nmcd.dwDrawStage)
    {
    case CDDS_PREPAINT:
    case CDDS_ITEMPREPAINT:
        result = CDRF_NOTIFYITEMDRAW;
        break;
    case CDDS_ITEMPREPAINT | CDDS_SUBITEM:
    {
        char text[260] = "";
        LVITEMA item = {0};
        item.mask = LVIF_TEXT | LVIF_PARAM | LVIF_IMAGE;
        item.iItem = static_cast<int>(draw->nmcd.dwItemSpec);
        item.iSubItem = draw->iSubItem;
        item.pszText = text;
        item.cchTextMax = sizeof(text);
        SendMessageA(m_list, LVM_GETITEMA, 0, reinterpret_cast<LPARAM>(&item));
        RECT cell;
        if (ListView_GetSubItemRect(m_list, item.iItem, item.iSubItem, LVIR_BOUNDS, &cell))
        {
            const COLORREF color = ListView_GetItemState(m_list, item.iItem, LVIS_SELECTED)
                                   ? 13172735 : 0xFFFFFF;
            Gdi_DrawRectFillOutline(draw->nmcd.hdc, &cell, color, color);
            if (item.iSubItem == 1)
                Gdi_TextOutColoredf(draw->nmcd.hdc, cell.left + 5, cell.top, 0, "%s", text);
            else
                Gdi_TextOutColoredf(draw->nmcd.hdc, cell.left + 5, cell.top, 0,
                                    "^%d%s", static_cast<int>(item.lParam) >> 24, text);
        }
        result = CDRF_SKIPDEFAULT;
        break;
    }
    }
    SetWindowLongPtrA(dialog, DWLP_MSGRESULT, result);
    return result;
}
