#include "GuildMemberNickWindow.h"

#include <commctrl.h>
#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "NickEditDlg.h"
#include "SR_UserEdit.h"
#include "resource.h"

using namespace ServerFramework;

enum
{
    OP_RELAY_TO_BODY = 0x7203,
    OP_EDIT_CHARACTER = 0x4007,
    EDIT_GUILD_MEMBER_NICK = 13,
    IDC_SHARDS = IDC_1000,
    IDC_QUERY = IDC_1002,
    IDC_CLEAR = IDC_1003,
    IDC_GUILD_NAME = IDC_1087,
    IDC_MEMBERS = IDC_1088,
    // Columna de CharName: se dibuja sin código de color.
    MEMBER_COLUMN_CHAR_NAME_PLAIN = 1,
    MEMBER_CELL_SELECTED = 0xC8FFFF,
    MEMBER_CELL_NORMAL = 0xFFFFFF,
    MENU_MODIFY_NICK = 1
};

// Fila de la respuesta de consulta (selector 13 de CCharDataSelector: 81 bytes).
struct GuildMemberNickRow
{
    char charName[64];
    char nickName[17];
};
C_ASSERT(sizeof(GuildMemberNickRow) == 81);

// 0x1001EB30
CGuildMemberNickWindow::CGuildMemberNickWindow() : m_shard(0)
{
}

// 0x1001EC60
CGuildMemberNickWindow::~CGuildMemberNickWindow()
{
}

// 0x1001ED70
bool CGuildMemberNickWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_GUILD_MEMBER_NICK_WINDOW, parent))
        return false;
    m_members = GetItem(IDC_MEMBERS);
    AddAnchor(m_members, 0xF);
    SendMessageA(m_members, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    const UserEditColumn columns[] = { { "CharName", 200, 2 }, { "NickName", 200, 2 } };
    AddUserEditColumns(m_members, columns, _countof(columns));
    InsertMsgHandler(WM_SIZE, &CGuildMemberNickWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CGuildMemberNickWindow::OnNotify);
    InsertCommandHandler(IDC_QUERY, &CGuildMemberNickWindow::OnQuery);
    InsertCommandHandler(IDC_CLEAR, &CGuildMemberNickWindow::OnClear);
    m_shards = GetItem(IDC_SHARDS);
    FillUserEditShards(m_shards, 0);
    return true;
}

// 0x1001EEC0
void CGuildMemberNickWindow::ResetControls()
{
    EnableQuery(true);
}

// 0x1001EED0
void CGuildMemberNickWindow::Destroy()
{
    m_shard = 0;
    m_guild.clear();
    m_nicknames.clear();
    ListView_DeleteAllItems(m_members);
}

// 0x1001EF30
void CGuildMemberNickWindow::OnQueryReply(CMassiveMsg& message)
{
    ListView_DeleteAllItems(m_members);
    // La copia de filas se vac�a con la lista (el binario la conserva y suma las filas nuevas).
    m_nicknames.clear();
    BYTE hasRow = 0;
    message >> hasRow;
    while (hasRow)
    {
        GuildMemberNickRow member;
        message.Read(&member, sizeof(member));
        const int row = static_cast<int>(ListView_AppendItemText(m_members, "", 0));
        ListView_SetItemTextF(m_members, row, 0, "%s", member.charName);
        ListView_SetItemTextF(m_members, row, 1, "%s", member.nickName);
        m_nicknames.insert(MemberNickMap::value_type(member.charName, member.nickName));
        message >> hasRow;
    }
    EnableQuery(false);
}

// 0x1001F180
void CGuildMemberNickWindow::OnUpdateReply(CMassiveMsg& message)
{
    BYTE executed = 0;
    message >> executed;
    if (!executed)
    {
        SMLog(SM_LOG_FATAL, "Failed To Execute Query");
        return;
    }
    LONG status = 0;
    BYTE end = 0;
    message >> status >> end;
    if (status == 1)
    {
        OnNickUpdated();
        return;
    }
    std::string error;
    switch (status)
    {
    case -3: error = "Failed To Update DB"; break;
    case -2: error = "Cannot Find Character"; break;
    case -1: error = "Cannot Find Guild"; break;
    }
    SMLog(SM_LOG_FATAL, "Failed To Edit Guild Member Nick: [%d,%s]", status, error.c_str());
}

// 0x1001F2D0
void CGuildMemberNickWindow::RefreshList()
{
    ListView_DeleteAllItems(m_members);
    for (MemberNickMap::const_iterator it = m_nicknames.begin(); it != m_nicknames.end(); ++it)
    {
        std::string character = it->first;
        std::string nickname = it->second;
        const int row = static_cast<int>(ListView_AppendItemText(m_members, "", 0));
        // Los textos de los std::string van a "%s" (el binario pasa los objetos por valor).
        ListView_SetItemTextF(m_members, row, 0, "%s", character.c_str());
        ListView_SetItemTextF(m_members, row, 1, "%s", nickname.c_str());
    }
}

// 0x1001F4B0
void CGuildMemberNickWindow::OnNickUpdated()
{
    MemberNickMap::iterator it = m_nicknames.find(m_character);
    if (it != m_nicknames.end())
        m_nicknames.erase(it);
    m_nicknames.insert(MemberNickMap::value_type(m_character, m_nickname));
    RefreshList();
}

// 0x1001F580
void CGuildMemberNickWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_QUERY, enabled);
    EnableItem(IDC_GUILD_NAME, enabled);
    EnableItem(IDC_SHARDS, enabled);
    EnableItem(IDC_MEMBERS, !enabled);
}

// 0x1001F5D0
LRESULT CGuildMemberNickWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x1001F5E0
LRESULT CGuildMemberNickWindow::OnQuery(WPARAM, LPARAM)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    if (!m_shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    // Un shard desconocido se rechaza (el binario usa el NULL).
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return 0;
    }
    m_guild = GetItemText(IDC_GUILD_NAME);
    if (m_guild.empty())
    {
        SMLog(SM_LOG_WARNING, "please type guild name");
        return 0;
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(0) << BYTE(EDIT_GUILD_MEMBER_NICK) << m_guild;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
    return 0;
}

// 0x1001F770
LRESULT CGuildMemberNickWindow::OnClear(WPARAM, LPARAM)
{
    m_guild.clear();
    m_nickname.clear();
    m_character.clear();
    m_nicknames.clear();
    ListView_DeleteAllItems(m_members);
    EnableQuery(true);
    return 0;
}

// 0x1001F800: menú contextual y dibujo propio de las celdas de la lista (blanco, amarillo claro
// si está seleccionada); toda columna salvo la 1 admite un código de color en el byte alto del
// dato de la fila.
LRESULT CGuildMemberNickWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    if (wParam != IDC_MEMBERS)
        return 0;
    NMHDR* header = reinterpret_cast<NMHDR*>(lParam);
    if (header->code == NM_RCLICK)
    {
        OnListContextMenu(IDC_MEMBERS);
        return 0;
    }
    if (header->code != NM_CUSTOMDRAW)
        return 0;

    NMLVCUSTOMDRAW* draw = reinterpret_cast<NMLVCUSTOMDRAW*>(lParam);
    const DWORD stage = draw->nmcd.dwDrawStage;
    if (stage == CDDS_PREPAINT)
    {
        SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_NOTIFYSUBITEMDRAW);
        return CDRF_NOTIFYSUBITEMDRAW;
    }
    if (stage == CDDS_ITEMPREPAINT)
    {
        SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_NOTIFYSUBITEMDRAW);
        return CDRF_NOTIFYSUBITEMDRAW;
    }
    if (stage != (CDDS_ITEMPREPAINT | CDDS_SUBITEM))
    {
        SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_DODEFAULT);
        return 0;
    }

    char text[260];
    LVITEMA item;
    item.mask = LVIF_TEXT | LVIF_STATE | LVIF_PARAM;
    item.iItem = static_cast<int>(draw->nmcd.dwItemSpec);
    item.iSubItem = draw->iSubItem;
    item.state = 0;
    item.stateMask = 0;
    item.pszText = text;
    item.cchTextMax = sizeof(text);
    item.iImage = 0;
    item.lParam = 0;
    item.iIndent = 0;
    SendMessageA(header->hwndFrom, LVM_GETITEMA, 0, reinterpret_cast<LPARAM>(&item));

    RECT cell;
    cell.left = LVIR_BOUNDS;
    cell.top = item.iSubItem;
    SendMessageA(header->hwndFrom, LVM_GETSUBITEMRECT, item.iItem,
                 reinterpret_cast<LPARAM>(&cell));
    if (SendMessageA(header->hwndFrom, LVM_GETITEMSTATE, item.iItem, LVIS_SELECTED))
        Gdi_DrawRectFillOutline(draw->nmcd.hdc, &cell, MEMBER_CELL_SELECTED, MEMBER_CELL_SELECTED);
    else
        Gdi_DrawRectFillOutline(draw->nmcd.hdc, &cell, MEMBER_CELL_NORMAL, MEMBER_CELL_NORMAL);
    if (draw->iSubItem == MEMBER_COLUMN_CHAR_NAME_PLAIN)
        Gdi_TextOutColoredf(draw->nmcd.hdc, cell.left + 5, cell.top, 0, "%s", text);
    else
        Gdi_TextOutColoredf(draw->nmcd.hdc, cell.left + 5, cell.top, 0, "^%d%s",
                            static_cast<int>(item.lParam) >> 24, text);
    SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
    return CDRF_SKIPDEFAULT;
}

// 0x1001FA30
void CGuildMemberNickWindow::OnListContextMenu(int control)
{
    if (m_members != GetItem(control))
        return;
    CWin32Control_PopupMenu menu;
    const int selected = static_cast<int>(ListView_GetFirstSelectedItem(m_members));
    if (selected != -1)
        menu.AppendItemF(MF_STRING, MENU_MODIFY_NICK, "Modify Selected Member Nick");
    const std::string character = ListView_GetItemTextString(m_members, selected, 0);
    const std::string nickname = ListView_GetItemTextString(m_members, selected, 1);
    if (menu.TrackAtCursor(m_hWnd) == MENU_MODIFY_NICK)
        EditNick(nickname, character);
}

// 0x1001FB80
void CGuildMemberNickWindow::EditNick(const std::string& nickname, const std::string& character)
{
    CNickEditDlg dialog;
    dialog.m_character = character;
    dialog.m_oldNickname = nickname;
    dialog.m_hInstance = m_hInstance;
    dialog.m_hParent = m_hParent;
    if (dialog.DoModal() != IDOK)
        return;
    m_nickname = dialog.GetNewNickname();
    m_character = character;
    // Un shard desconocido se rechaza (el binario usa el NULL).
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return;
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(1) << BYTE(EDIT_GUILD_MEMBER_NICK) << m_guild << m_character << m_nickname;
    g_pSMNet->SendMsg(message);
}
