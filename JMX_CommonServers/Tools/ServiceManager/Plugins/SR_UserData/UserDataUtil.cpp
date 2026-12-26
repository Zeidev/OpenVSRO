#include "UserDataUtil.h"
#include "Common/Framework/MassiveMsg.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "RefDataMgr.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "ServerFramework/Win32PopupMenu.h"

using namespace ServerFramework;


#include <commctrl.h>

#include "BSNet/Msg.h"

const UserDataColumn g_itemColumns[5] =
{
    { "Slot", 50 },
    { "ItemName", 200 },
    { "ItemSerial", 110 },
    { "Count or Durability", 150 },
    { "Description", 400 },
};

// SR_UserData 0x1003C8E0
void UserDataAddComboEntry(HWND combo, LPARAM value, const char* text)
{
    LRESULT row = SendMessageA(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text));
    SendMessageA(combo, CB_SETITEMDATA, row, value);
}

void UserDataFillShards(HWND combo)
{
    const CertShardList& shards = *g_pSMArch->GetShardList();
    for (CertShardList::const_iterator shard = shards.begin(); shard != shards.end(); ++shard)
        UserDataAddComboEntry(combo, (*shard)->wID, (*shard)->szName);
    SendMessageA(combo, CB_SETCURSEL, 0, 0); // 0x1003C9D0
}

// SR_UserData 0x1003C9E0
LPARAM UserDataSelection(HWND combo)
{
    LRESULT row = SendMessageA(combo, CB_GETCURSEL, 0, 0);
    return row == CB_ERR ? 0 : SendMessageA(combo, CB_GETITEMDATA, row, 0);
}

// SR_UserData 0x1003C3A0, column setup. List IDs, styles and anchors are supplied by each page.
HWND UserDataSetupList(ServerFramework::CWin32Dialog& page, int control, BYTE anchor,
                       DWORD style, const UserDataColumn* columns, size_t count)
{
    HWND list = page.GetItem(control);
    SendMessageA(list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, style);
    page.AddAnchor(list, anchor);
    for (size_t index = 0; index < count; ++index)
        ListView_InsertColumnA_2(list, (int)index, columns[index].title, columns[index].width, 0);
    return list;
}

CMsg* UserDataBeginRelay(const CERT_SHARD* shard, WORD opcode)
{
    CMsg* message = g_pSMNet->AllocMsg(UD_RELAY);
    *message << shard->wManagerID << opcode;
    return message;
}

LRESULT UserDataLayout(ServerFramework::CWin32Dialog& page)
{
    page.LayoutAnchors();
    return 0;
}

void UserDataEnableQuery(ServerFramework::CWin32Dialog& page, int input, bool enable,
                         bool withShard)
{
    page.EnableItem(input, enable);
    page.EnableItem(UD_QUERY, enable);
    if (withShard)
        page.EnableItem(UD_SHARD, enable);
}

bool UserDataQueryName(ServerFramework::CWin32Dialog& page, int input, BYTE selector,
                       const char* missing, const char* tooLong)
{
    WORD shardId = (WORD)UserDataSelection(page.GetItem(UD_SHARD));
    const std::string name = page.GetItemText(input);
    if (name.empty() || !shardId)
    {
        SMLog(SM_LOG_WARNING, "%s", missing);
        return false;
    }
    if (tooLong && name.size() > 32)
    {
        SMLog(0x01000000, tooLong, 32);
        return false;
    }

    const CERT_SHARD* shard = g_pSMArch->FindShard(shardId);
    if (!shard)
    {
        SMLog(0x02000000, "Cannot found shard : %d", shardId);
        return false;
    }

    CMsg* message = UserDataBeginRelay(shard, UD_CHARACTER_REQUEST);
    *message << selector << name.c_str();
    if (selector == 7 || selector == 11)
        *message << DWORD(0);
    g_pSMNet->SendMsg(message);
    return true;
}

int UserDataAppendRow(HWND list, LPARAM data)
{
    LVITEMA row = { 0 };
    row.mask = LVIF_TEXT | LVIF_PARAM;
    row.iItem = (int)SendMessageA(list, LVM_GETITEMCOUNT, 0, 0);
    row.pszText = const_cast<char*>("");
    row.lParam = data;
    return (int)SendMessageA(list, LVM_INSERTITEMA, 0, reinterpret_cast<LPARAM>(&row));
}

void UserDataReadItems(HWND list, ServerFramework::CMassiveMsg& message, BYTE selector,
                       std::vector<__int64>& serials)
{
    SendMessageA(list, LVM_DELETEALLITEMS, 0, 0);
    serials.clear();
    // The five columns come from the page set-up only (both original item readers insert them
    // again on every answer).
    if (selector == 7 || selector == 11)
    {
        __int64 gold;
        UserDataRead(message, gold);
        int row = UserDataAppendRow(list);
        ListView_SetItemTextF(list, row, 0, "Gold");
        ListView_SetItemTextF(list, row, 1, "%I64d", gold);
    }

    BYTE count;
    UserDataRead(message, count);
    serials.reserve(count);
    for (unsigned index = 0; index < count; ++index)
    {
        BYTE slot;
        DWORD reference, quantity;
        __int64 serial;
        std::string description;
        // ShardManager WriteItemList (0x469010) emits ID64 before Serial64.
        __int64 itemID;
        UserDataRead(message, slot);
        UserDataRead(message, reference);
        UserDataRead(message, itemID);
        UserDataRead(message, serial);
        UserDataRead(message, quantity);
        UserDataReadText(message, description);
        std::string name;
        CRefDataMgr* refs = GetRefDataMgr();
        RefObjItem* item = NULL;
        if (refs)
        {
            CRefDataMap<RefObjItem>::const_iterator it = refs->m_mapItem.find(reference);
            if (it != refs->m_mapItem.end())
                item = it->second;
        }
        if (!item)
        {
            SMLog(SM_LOG_FATAL, "^2Cannot find item data !!! (Item ID : %d)^0", reference);
            if (selector == 11)
                break;
        }
        else if (item->m_strNameStrID128.empty())
        {
            SMLog(SM_LOG_FATAL, "^2Cannot find item code name !!! (Item ID : %d)^0", reference);
        }
        else
        {
            name = refs->GetText(item->m_strNameStrID128.c_str());
            if (name.empty())
                SMLog(SM_LOG_FATAL, "^2Cannot find item name !!! (Item Code Name : %s)^0",
                      item->m_strNameStrID128.c_str());
            if (item->m_TypeID.Bionic == 0 && item->m_TypeID.TID1 == 3 &&
                item->m_TypeID.TID2 == 1 && item->m_dwRarity == 2)
                name += "^2(RARE)^0";
        }
        serials.push_back(serial);
        int row = UserDataAppendRow(list, reinterpret_cast<LPARAM>(&serials.back()));
        if (selector == 7)
            ListView_SetItemTextF(list, row, 0, "%03d - Slot %02d Page %d",
                                  slot, slot % 30, slot / 30);
        else
            ListView_SetItemTextF(list, row, 0, "%d", slot);
        ListView_SetItemTextF(list, row, 1, "%s", name.c_str());
        ListView_SetItemTextF(list, row, 2, "%I64d", serial);
        ListView_SetItemTextF(list, row, 3, "%d", quantity);
        ListView_SetItemTextF(list, row, 4, "%s", description.c_str());
    }
    SMLog(SM_LOG_NOTIFY, "^4%d exists^0", count);
}

void UserDataReadBytes(ServerFramework::CMassiveMsg& message, void* dst, size_t length)
{
    if (!length)
        return;
    if (message.m_nMode != MASSIVE_MODE_READ || !message.m_pCurMsg)
        throw CMsgException();

    BYTE* output = static_cast<BYTE*>(dst);
    while (length)
    {
        size_t available = message.m_pCurMsg->GetUnreadSize();
        if (!available)
        {
            const size_t next = message.m_nCurrentReadMsg + 1;
            if (next >= message.m_MsgList.size() || !message.m_MsgList[next])
                throw CMsgException();
            available = message.m_MsgList[next]->GetUnreadSize();
            if (!available)
                throw CMsgException();
        }
        const size_t count = length < available ? length : available;
        message.Read(output, (int)count);
        output += count;
        length -= count;
    }
}

// The original's length-prefixed text reader is at 0x1000F5D0.
void UserDataReadText(ServerFramework::CMassiveMsg& message, std::string& text)
{
    WORD length;
    UserDataRead(message, length);
    text.resize(length);
    if (length)
        UserDataReadBytes(message, &text[0], length);
}

// 0x10013A30 / 0x10010380
static void ShowItemHistory(ServerFramework::CWin32Dialog& page, HWND list)
{
    const int row = (int)ServerFramework::ListView_GetFirstSelectedItem(list);
    if (row < 0)
        return;
    const __int64* selected = reinterpret_cast<const __int64*>(ListView_GetItemParam(list, row));
    if (!selected)
        return;
    char serial[32];
    sprintf_s(serial, sizeof(serial), "%I64d", *selected);

    CWin32Control_PopupMenu menu;
    menu.AppendItemF(0, 1, "Show History by Serial");
    // Only the chosen command queries (the original menus ignore it and query on a close too).
    if (menu.TrackAtCursor(page.m_hWnd) != 1)
        return;

    WORD shardId = (WORD)UserDataSelection(page.GetItem(UD_SHARD));
    const CERT_SHARD* shard = g_pSMArch->FindShard(shardId);
    if (!shard)
        return;
    CMsg* request = UserDataBeginRelay(shard, UD_ITEM_LOG_REQUEST);
    const std::string empty;
    *request << BYTE(4) << BYTE(0) << std::string("SMC") << empty << empty
             << std::string(serial) << DWORD(50);
    g_pSMNet->SendMsg(request);
}

// 0x10013830 / 0x10010150
LRESULT UserDataItemNotification(ServerFramework::CWin32Dialog& page, HWND list, LPARAM notification)
{
    if (!notification)
        return 0;
    const NMHDR& header = *reinterpret_cast<const NMHDR*>(notification);
    if (header.hwndFrom != list)
        return 0;
    if (header.code == NM_RCLICK)
        ShowItemHistory(page, list);
    if (header.code != NM_CUSTOMDRAW)
        return 0;

    const NMLVCUSTOMDRAW& draw = *reinterpret_cast<const NMLVCUSTOMDRAW*>(notification);
    DWORD result = CDRF_DODEFAULT;
    switch (draw.nmcd.dwDrawStage)
    {
    case CDDS_PREPAINT:
    case CDDS_ITEMPREPAINT:
        result = CDRF_NOTIFYSUBITEMDRAW;
        break;
    case CDDS_ITEMPREPAINT | CDDS_SUBITEM:
    {
        RECT rect;
        rect.top = draw.iSubItem;
        rect.left = LVIR_BOUNDS;
        const int row = (int)draw.nmcd.dwItemSpec;
        if (SendMessageA(list, LVM_GETSUBITEMRECT, row, reinterpret_cast<LPARAM>(&rect)))
        {
            const COLORREF background = SendMessageA(list, LVM_GETITEMSTATE, row, LVIS_SELECTED)
                ? RGB(255, 255, 200) : RGB(255, 255, 255);
            ServerFramework::Gdi_DrawRectFillOutline(draw.nmcd.hdc, &rect, background, background);
            const std::string text = ServerFramework::ListView_GetItemTextString(list, row, draw.iSubItem);
            ServerFramework::Gdi_TextOutColoredf(draw.nmcd.hdc, rect.left + 5, rect.top, 0,
                                                  "%s", text.c_str());
            result = CDRF_SKIPDEFAULT;
        }
        break;
    }
    }
    SetWindowLongPtrA(page.m_hWnd, DWLP_MSGRESULT, result);
    return result;
}
