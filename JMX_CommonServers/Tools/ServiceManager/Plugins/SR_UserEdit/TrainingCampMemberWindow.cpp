#include "TrainingCampMemberWindow.h"

#include <commctrl.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "DialogControls.h"
#include "SR_UserEdit.h"
#include "TrainingCampMemberHonorPointEditDlg.h"
#include "resource.h"

using namespace ServerFramework;

enum
{
    OP_RELAY_TO_BODY = 0x7203,
    OP_EDIT_CHARACTER = 0x4007,
    EDIT_TRAINING_CAMP_MEMBER = 17,
    EDIT_TRAINING_CAMP_MEMBER_DELETE = 18,
    IDC_SHARDS = IDC_1000,
    IDC_QUERY = IDC_1002,
    IDC_CLEAR = IDC_1003,
    IDC_CHAR_NAME = IDC_1023,
    IDC_MEMBERS = IDC_1088,
    // Columna de MemberName: se dibuja sin código de color.
    MEMBER_COLUMN_NAME_PLAIN = 1,
    MEMBER_CELL_SELECTED = 0xC8FFFF,
    MEMBER_CELL_NORMAL = 0xFFFFFF,
    MENU_MODIFY_HONOR_POINT = 1,
    MENU_DELETE_MEMBER = 2,
    MEMBER_CLASS_MENTOR = 0,
    MEMBER_CLASS_SUB_MENTOR = 1,
    MEMBER_CLASS_APPRENTICE = 2
};

// 0x1002CE40
CTrainingCampMemberWindow::CTrainingCampMemberWindow() : m_shard(0), m_honorPoint(0)
{
}

// 0x1002CF40
CTrainingCampMemberWindow::~CTrainingCampMemberWindow()
{
}

// 0x1002CFF0
bool CTrainingCampMemberWindow::Create(HINSTANCE instance, HWND parent)
{
    if (!CWin32Dialog::Create(instance, IDD_TRAINING_CAMP_MEMBER_WINDOW, parent))
        return false;
    m_members = GetItem(IDC_MEMBERS);
    AddAnchor(m_members, 0xF);
    SendMessageA(m_members, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    const UserEditColumn columns[] = {
        { "CampID", 60, 2 }, { "MemberName", 150, 2 },
        { "MemberClass", 150, 2 }, { "HonorPoint", 80, 2 }
    };
    AddUserEditColumns(m_members, columns, _countof(columns));
    InsertMsgHandler(WM_SIZE, &CTrainingCampMemberWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CTrainingCampMemberWindow::OnNotify);
    InsertCommandHandler(IDC_QUERY, &CTrainingCampMemberWindow::OnQuery);
    InsertCommandHandler(IDC_CLEAR, &CTrainingCampMemberWindow::OnClear);
    m_shards = GetItem(IDC_SHARDS);
    FillUserEditShards(m_shards, 0);
    return true;
}

// 0x1002D170
void CTrainingCampMemberWindow::ResetControls()
{
    EnableQuery(true);
}

// 0x1002D180
void CTrainingCampMemberWindow::Destroy()
{
    m_shard = 0;
    m_honorPoint = 0;
    m_rows.clear();
    ListView_DeleteAllItems(m_members);
}

// 0x1002D1E0
void CTrainingCampMemberWindow::AddMemberRow(const TrainingCampMemberRow& member)
{
    std::string memberClass;
    switch (member.memberClass)
    {
    case MEMBER_CLASS_MENTOR: memberClass = "Mentor"; break;
    case MEMBER_CLASS_SUB_MENTOR: memberClass = "SubMentor"; break;
    case MEMBER_CLASS_APPRENTICE: memberClass = "Apprentice"; break;
    default: memberClass = "Unknown"; break;
    }
    const int row = static_cast<int>(ListView_AppendItemText(m_members, "", 0));
    ListView_SetItemTextF(m_members, row, 0, "%d", member.campId);
    ListView_SetItemTextF(m_members, row, 1, "%s", member.name);
    ListView_SetItemTextF(m_members, row, 2, "%s", memberClass.c_str());
    ListView_SetItemTextF(m_members, row, 3, "%d", member.honorPoint);
    m_rows.insert(MemberMap::value_type(member.name, member));
}

// 0x1002D490
void CTrainingCampMemberWindow::OnQueryReply(CMassiveMsg& message)
{
    ListView_DeleteAllItems(m_members);
    // La copia de filas se vac�a con la lista (el binario la conserva y suma las filas nuevas).
    m_rows.clear();
    BYTE hasRow = 0;
    message >> hasRow;
    while (hasRow)
    {
        TrainingCampMemberRow member;
        message >> member;
        AddMemberRow(member);
        message >> hasRow;
    }
    EnableQuery(false);
}

// 0x1002D520: AddMemberRow vuelve a insertar cada fila en el mapa (sin efecto: la clave ya está).
void CTrainingCampMemberWindow::RefreshList()
{
    ListView_DeleteAllItems(m_members);
    for (MemberMap::const_iterator it = m_rows.begin(); it != m_rows.end(); ++it)
    {
        TrainingCampMemberRow member = it->second;
        AddMemberRow(member);
    }
}

// 0x1002D5D0
void CTrainingCampMemberWindow::EnableQuery(bool enabled)
{
    EnableItem(IDC_QUERY, enabled);
    EnableItem(IDC_CHAR_NAME, enabled);
    EnableItem(IDC_SHARDS, enabled);
    EnableItem(IDC_MEMBERS, !enabled);
}

// 0x1002D620
LRESULT CTrainingCampMemberWindow::OnSize(WPARAM, LPARAM)
{
    LayoutAnchors();
    return 0;
}

// 0x1002D630
LRESULT CTrainingCampMemberWindow::OnQuery(WPARAM, LPARAM)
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
    m_character = GetItemText(IDC_CHAR_NAME);
    if (m_character.empty())
    {
        SMLog(SM_LOG_WARNING, "please type Char name");
        return 0;
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(0) << BYTE(EDIT_TRAINING_CAMP_MEMBER) << m_character;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
    return 0;
}

// 0x1002D7C0
LRESULT CTrainingCampMemberWindow::OnClear(WPARAM, LPARAM)
{
    m_honorPoint = 0;
    m_character.clear();
    m_rows.clear();
    ListView_DeleteAllItems(m_members);
    EnableQuery(true);
    return 0;
}

// 0x1002D830: menú contextual y dibujo propio de las celdas de la lista (blanco, amarillo claro
// si está seleccionada); toda columna salvo la 1 admite un código de color en el byte alto del
// dato de la fila.
LRESULT CTrainingCampMemberWindow::OnNotify(WPARAM wParam, LPARAM lParam)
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
    if (draw->iSubItem == MEMBER_COLUMN_NAME_PLAIN)
        Gdi_TextOutColoredf(draw->nmcd.hdc, cell.left + 5, cell.top, 0, "%s", text);
    else
        Gdi_TextOutColoredf(draw->nmcd.hdc, cell.left + 5, cell.top, 0, "^%d%s",
                            static_cast<int>(item.lParam) >> 24, text);
    SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
    return CDRF_SKIPDEFAULT;
}

// 0x1002DA60: sin fila seleccionada el menú queda vacío, pero el nombre y los puntos de honor
// guardados se sustituyen igualmente por los de la fila -1 (vacíos).
void CTrainingCampMemberWindow::OnListContextMenu(int control)
{
    if (m_members != GetItem(control))
        return;
    CWin32Control_PopupMenu menu;
    const int selected = static_cast<int>(ListView_GetFirstSelectedItem(m_members));
    if (selected != -1)
    {
        menu.AppendItemF(MF_STRING, MENU_MODIFY_HONOR_POINT, "Modify this Member HonorPoint");
        menu.AppendItemF(MF_STRING, MENU_DELETE_MEMBER, "Delete This Member");
    }
    const std::string campIdText = ListView_GetItemTextString(m_members, selected, 0);
    const std::string name = ListView_GetItemTextString(m_members, selected, 1);
    const std::string honorPointText = ListView_GetItemTextString(m_members, selected, 3);
    int campId = 0;
    ReadUserEditNumber(campIdText, campId);
    DWORD honorPoint = 0;
    ReadUserEditNumber(honorPointText, honorPoint);
    m_character = name;
    m_honorPoint = honorPoint;
    switch (menu.TrackAtCursor(m_hWnd))
    {
    case MENU_MODIFY_HONOR_POINT:
        EditHonorPoint(name, campId, honorPoint);
        break;
    case MENU_DELETE_MEMBER:
        DeleteMember(name, campId);
        break;
    }
}

// 0x1002DC80: no se puede borrar al mentor (si la fila está en la copia).
void CTrainingCampMemberWindow::DeleteMember(const std::string& name, int campId)
{
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    if (!m_shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return;
    }
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "Cannot find shard information");
        return;
    }
    MemberMap::const_iterator it = m_rows.find(name);
    if (it != m_rows.end())
    {
        const TrainingCampMemberRow member = it->second;
        if (member.memberClass == MEMBER_CLASS_MENTOR)
        {
            SMLog(SM_LOG_WARNING, "Cannot Delete TrainingCamp Mentor!!");
            return;
        }
    }
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(1) << BYTE(EDIT_TRAINING_CAMP_MEMBER_DELETE) << campId << name;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
}

// 0x1002DE20
void CTrainingCampMemberWindow::EditHonorPoint(const std::string& name, int campId,
                                               DWORD honorPoint)
{
    CTrainingCampMemberHonorPointEditDlg dialog;
    dialog.m_memberName = name;
    dialog.m_honorPoint = honorPoint;
    dialog.m_hInstance = m_hInstance;
    dialog.m_hParent = m_hParent;
    if (dialog.DoModal() != IDOK)
        return;
    const DWORD newHonorPoint = dialog.GetNewHonorPoint();
    m_shard = static_cast<WORD>(ComboBox_GetCurSelData(m_shards));
    if (!m_shard)
    {
        SMLog(SM_LOG_WARNING, "please select shard");
        return;
    }
    const CERT_SHARD* shard = g_pSMArch->FindShard(m_shard);
    if (!shard)
    {
        SMLog(SM_LOG_WARNING, "Cannot find shard information");
        return;
    }
    m_honorPoint = newHonorPoint;
    CMsg* message = g_pSMNet->AllocMsg(OP_RELAY_TO_BODY);
    *message << shard->wManagerID << WORD(OP_EDIT_CHARACTER)
             << BYTE(1) << BYTE(EDIT_TRAINING_CAMP_MEMBER) << campId << name << newHonorPoint;
    g_pSMNet->SendMsg(message);
    EnableQuery(false);
}

// 0x1002E030
void CTrainingCampMemberWindow::OnUpdateReply(CMassiveMsg& message)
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
        OnHonorPointUpdated();
        return;
    }
    std::string error;
    if (status == -5000)
        error = "Cannot Find Character";
    else if (status == -1)
        error = "Failed To Update DB";
    SMLog(SM_LOG_FATAL, "Failed To Edit TrainingCamp Member Honor Point: [%d,%s]", status,
          error.c_str());
}

// 0x1002E170
void CTrainingCampMemberWindow::OnDeleteReply(CMassiveMsg& message)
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
        OnMemberDeleted();
        return;
    }
    std::string error;
    switch (status)
    {
    case -2000: error = "Cannot Find TrainingCamp"; break;
    case -2001:
    case -2002: error = "Cannot Find TrainingCamp Member"; break;
    case -5000: error = "Cannot Find Character"; break;
    case -2005:
    case -2:
    case -1: error = "Failed To Update DB"; break;
    }
    SMLog(SM_LOG_FATAL, "Failed To Delete TrainingCamp Member: [%d,%s]", status, error.c_str());
}

// 0x1002E2F0
void CTrainingCampMemberWindow::OnHonorPointUpdated()
{
    MemberMap::iterator it = m_rows.find(m_character);
    if (it == m_rows.end())
        return;
    TrainingCampMemberRow member = it->second;
    m_rows.erase(it);
    member.honorPoint = m_honorPoint;
    m_honorPoint = 0;
    m_rows.insert(MemberMap::value_type(m_character, member));
    RefreshList();
}

// 0x1002E440
void CTrainingCampMemberWindow::OnMemberDeleted()
{
    MemberMap::iterator it = m_rows.find(m_character);
    if (it == m_rows.end())
        return;
    m_rows.erase(it);
    RefreshList();
}
