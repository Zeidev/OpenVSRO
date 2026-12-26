#include "SecurityDescriptionWindow.h"

#include <commctrl.h>
#include <string.h>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "Security.h"
#include "resource.h"

using namespace ServerFramework;

// The list columns.
enum
{
    SD_COLUMN_INDEX,
    SD_COLUMN_NAME,
    SD_COLUMN_DESCRIPTION,
};

// Commands of the description list's popup menu.
enum
{
    SD_MENU_ADD_DESC        = 1,
    SD_MENU_DELETE_DESC     = 2,
    SD_MENU_ASSIGN          = 3,
    SD_MENU_EDIT_DESC       = 4,
};

// Commands of the group list's and of the assignment list's popup menus.
enum
{
    SD_MENU_ADD_GROUP       = 1,
    SD_MENU_DELETE_GROUP    = 2,
    SD_MENU_DELETE_ASSIGN   = 1,
};

// The selected item's record of a list.
template <typename T>
static T* ListView_GetSelectedRecord(HWND hList)
{
    return (T*)ListView_GetItemParam(hList, (int)ListView_GetFirstSelectedItem(hList));
}

// 0x10001490
CSecurityDescriptionWindow::CSecurityDescriptionWindow()
{
    memset(m_aHandler, 0, sizeof(m_aHandler));
    m_aHandler[SEC_OP_ADD_DESC_ACK] = &CSecurityDescriptionWindow::OnJobAck;
    m_aHandler[SEC_OP_DELETE_DESC_ACK] = &CSecurityDescriptionWindow::OnJobAck;
    m_aHandler[SEC_OP_ADD_GROUP_ACK] = &CSecurityDescriptionWindow::OnJobAck;
    m_aHandler[SEC_OP_DELETE_GROUP_ACK] = &CSecurityDescriptionWindow::OnJobAck;
    m_aHandler[SEC_OP_ADD_ASSIGN_ACK] = &CSecurityDescriptionWindow::OnJobAck;
    m_aHandler[SEC_OP_DELETE_ASSIGN_ACK] = &CSecurityDescriptionWindow::OnJobAck;
    m_aHandler[SEC_OP_MODIFY_DESC_ACK] = &CSecurityDescriptionWindow::OnJobAck;
    m_aHandler[SEC_OP_SECURITY_DATA] = &CSecurityDescriptionWindow::OnSecurityData;
    m_bJobPending = FALSE;
}

// 0x10001560
CSecurityDescriptionWindow::~CSecurityDescriptionWindow()
{
}

// 0x100015B0
bool CSecurityDescriptionWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, IDD_SECURITY_DESCRIPTION, pParent))
        return false;
    m_hDescList = GetItem(IDC_SD_DESC_LIST);
    m_hGroupList = GetItem(IDC_SD_GROUP_LIST);
    m_hAssignList = GetItem(IDC_SD_ASSIGN_LIST);
    AddAnchor(GetItem(IDC_SD_GROUP_LABEL), 0x05);
    AddAnchor(GetItem(IDC_SD_ASSIGN_LABEL), 0x15);
    AddAnchor(GetItem(IDC_SD_DESC_LABEL), 0x15);
    AddAnchor(m_hGroupList, 0x2F);
    AddAnchor(m_hAssignList, 0x3F);
    AddAnchor(m_hDescList, 0x1F);
    SendMessageA(m_hDescList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    SendMessageA(m_hGroupList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    SendMessageA(m_hAssignList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT);
    ListView_InsertColumnA_2(m_hDescList, SD_COLUMN_INDEX, "Index", 50, 0);
    ListView_InsertColumnA_2(m_hDescList, SD_COLUMN_NAME, "Name", 150, 0);
    ListView_InsertColumnA_2(m_hDescList, SD_COLUMN_DESCRIPTION, "Description", 200, 0);
    ListView_InsertColumnA_2(m_hAssignList, 0, "Description", 160, 0);
    ListView_InsertColumnA_2(m_hGroupList, SD_COLUMN_INDEX, "Index", 50, 0);
    ListView_InsertColumnA_2(m_hGroupList, SD_COLUMN_NAME, "Name", 120, 0);
    ListView_InsertColumnA_2(m_hGroupList, SD_COLUMN_DESCRIPTION, "Description", 150, 0);
    InsertMsgHandler(WM_NOTIFY, &CSecurityDescriptionWindow::OnNotify);
    InsertMsgHandler(WM_SIZE, &CSecurityDescriptionWindow::OnSize);
    FillDescriptionList();
    FillGroupList();
    return true;
}

// 0x10001AA0
bool CSecurityDescriptionWindow::OnMsg(CMsg* pMsg, CMassiveMsg* pMassive)
{
    if (pMsg)
    {
        PFN_SEC_DESC_HANDLER pfnHandler = m_aHandler[pMsg->GetOpcode()];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(pMsg, NULL);
        return true;
    }
    if (pMassive)
    {
        PFN_SEC_DESC_HANDLER pfnHandler = m_aHandler[pMassive->m_wOpcode];
        if (!pfnHandler)
            return false;
        (this->*pfnHandler)(NULL, pMassive);
    }
    return true;
}

// 0x100017B0
void CSecurityDescriptionWindow::FillDescriptionList()
{
    SendMessageA(m_hDescList, LVM_DELETEALLITEMS, 0, 0);
    CertDataSettingList* pDescs = g_pSMArch->GetSecurityDescList();
    for (CertDataSettingList::iterator it = pDescs->begin(); it != pDescs->end(); ++it)
        AddDescriptionRow(*it);
}

// 0x10001820
void CSecurityDescriptionWindow::FillGroupList()
{
    SendMessageA(m_hGroupList, LVM_DELETEALLITEMS, 0, 0);
    CertDataGroupList* pGroups = g_pSMArch->GetSecurityGroupList();
    for (CertDataGroupList::iterator it = pGroups->begin(); it != pGroups->end(); ++it)
        AddGroupRow(*it);
}

// 0x10001890
void CSecurityDescriptionWindow::FillAssignList(const CERT_DATA_GROUP* pGroup)
{
    SendMessageA(m_hAssignList, LVM_DELETEALLITEMS, 0, 0);
    CertDataGroupIPList* pAssigns = g_pSMArch->GetSecurityGroupAssignList();
    CertDataSettingList* pDescs = g_pSMArch->GetSecurityDescList();
    for (CertDataGroupIPList::iterator it = pAssigns->begin(); it != pAssigns->end(); ++it)
    {
        CERT_DATA_GROUP_IP* pAssign = *it;
        if (pAssign->byGroupID != pGroup->byID)
            continue;
        CertDataSettingList::iterator itDesc = pDescs->begin();
        for (; itDesc != pDescs->end(); ++itDesc)
        {
            if ((*itDesc)->dwValue == pAssign->dwIP)
                break;
        }
        const CERT_DATA_SETTING* pDesc = itDesc != pDescs->end() ? *itDesc : NULL;
        if (!pDesc)
        {
            SMLog(SM_LOG_FATAL, "cannot find security description [%d]", pAssign->dwIP);
            continue;
        }
        AddAssignRow(pAssign, pDesc);
    }
}

// 0x10001990
void CSecurityDescriptionWindow::AddDescriptionRow(CERT_DATA_SETTING* pDesc)
{
    int nItem = (int)ListView_AppendItemText(m_hDescList, pDesc->szName,
                                             (LPARAM)pDesc);
    ListView_SetItemTextF(m_hDescList, nItem, SD_COLUMN_INDEX, "%d", pDesc->dwValue);
    // The texts go through "%s" (the binary passes them as the format).
    ListView_SetItemTextF(m_hDescList, nItem, SD_COLUMN_NAME, "%s", pDesc->szName);
    ListView_SetItemTextF(m_hDescList, nItem, SD_COLUMN_DESCRIPTION, "%s", pDesc->szDesc);
}

// 0x10001A00
void CSecurityDescriptionWindow::AddGroupRow(CERT_DATA_GROUP* pGroup)
{
    int nItem = (int)ListView_AppendItemText(m_hGroupList, pGroup->szName,
                                             (LPARAM)pGroup);
    ListView_SetItemTextF(m_hGroupList, nItem, SD_COLUMN_INDEX, "%d", pGroup->byID);
    // The texts go through "%s" (the binary passes them as the format).
    ListView_SetItemTextF(m_hGroupList, nItem, SD_COLUMN_NAME, "%s", pGroup->szName);
    ListView_SetItemTextF(m_hGroupList, nItem, SD_COLUMN_DESCRIPTION,
                          "%s", pGroup->szDesc);
}

// 0x10001A70: the item data is the assignment.
void CSecurityDescriptionWindow::AddAssignRow(CERT_DATA_GROUP_IP* pAssign,
                                              const CERT_DATA_SETTING* pDesc)
{
    int nItem = (int)ListView_AppendItemText(m_hAssignList, pDesc->szName,
                                             (LPARAM)pAssign);
    // The texts go through "%s" (the binary passes them as the format).
    ListView_SetItemTextF(m_hAssignList, nItem, 0, "%s", pDesc->szName);
}

// 0x10001C00: right click on a list opens its menu; a change in the group list shows the
// group's descriptions.
LRESULT CSecurityDescriptionWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    const NMHDR* pHdr = (const NMHDR*)lParam;
    switch (wParam)
    {
    case IDC_SD_DESC_LIST:
        if (pHdr->code == NM_RCLICK)
        {
            OnDescriptionMenu();
            return 0;
        }
        break;
    case IDC_SD_ASSIGN_LIST:
        if (pHdr->code == NM_RCLICK)
        {
            OnAssignMenu();
            return 0;
        }
        break;
    case IDC_SD_GROUP_LIST:
        if (pHdr->code == NM_RCLICK)
        {
            OnGroupMenu();
            return 0;
        }
        if (pHdr->code == LVN_ITEMCHANGED)
            OnGroupChanged();
        break;
    }
    return 0;
}

// 0x10002440
LRESULT CSecurityDescriptionWindow::OnSize(WPARAM /*wParam*/, LPARAM /*lParam*/)
{
    LayoutAnchors();
    return 0;
}

// 0x10001C80
LRESULT CSecurityDescriptionWindow::OnDescriptionMenu()
{
    CWin32Control_PopupMenu menu;
    menu.AppendItemF(0, SD_MENU_ADD_DESC, "Add SecurityDesciprtion");
    CERT_DATA_SETTING* pDesc = NULL;
    CERT_DATA_GROUP* pGroup = NULL;
    if (SendMessageA(m_hDescList, LVM_GETSELECTEDCOUNT, 0, 0))
    {
        pDesc = ListView_GetSelectedRecord<CERT_DATA_SETTING>(m_hDescList);
        menu.AppendItemF(0, SD_MENU_DELETE_DESC, "Delete [%s]", pDesc->szName);
        menu.AppendItemF(0, SD_MENU_EDIT_DESC, "Edit Description [%s]",
                         pDesc->szName);
        if (SendMessageA(m_hGroupList, LVM_GETSELECTEDCOUNT, 0, 0))
        {
            menu.AppendSeparator();
            pGroup = ListView_GetSelectedRecord<CERT_DATA_GROUP>(m_hGroupList);
            menu.AppendItemF(0, SD_MENU_ASSIGN, "Assign [%s] ==> [%s]",
                             pDesc->szName, pGroup->szName);
        }
    }

    switch (menu.TrackAtCursor(m_hWnd))
    {
    case SD_MENU_ADD_DESC:
    {
        CWin32PropertyDialog dlg((UINT_PTR)m_hInstance, IDD_ADD_SECURITY_DESCRIPTION, this);
        if (dlg.DoModal() != IDOK)
            break;
        // The name must not be taken (case-insensitive).
        CertDataSettingList* pDescs = g_pSMArch->GetSecurityDescList();
        for (CertDataSettingList::iterator it = pDescs->begin(); it != pDescs->end(); ++it)
        {
            if (!_stricmp((*it)->szName, dlg.GetFieldText(IDC_NAME)))
            {
                SMLog(SM_LOG_WARNING, "cannot add security description : ^2same name exists");
                return 0;
            }
        }
        if (m_bJobPending)
        {
            SMLog(SM_LOG_WARNING, "antoher operation is in progress : ^2wait response");
            break;
        }
        CMsg* pMsg = g_pSMNet->AllocMsg(SEC_OP_ADD_DESC_REQ);
        const char* pszText = dlg.GetFieldText(IDC_DESCRIPTION);
        const char* pszName = dlg.GetFieldText(IDC_NAME);
        *pMsg << pszName;
        *pMsg << pszText;
        g_pSMNet->SendMsg(pMsg);
        m_bJobPending = TRUE;
        break;
    }
    case SD_MENU_DELETE_DESC:
    {
        if (MessageBoxA(NULL, "are you sure?", "warnnig", MB_YESNO | MB_ICONQUESTION) != IDYES)
            break;
        // Not while a group has the description.
        CertDataGroupIPList* pAssigns = g_pSMArch->GetSecurityGroupAssignList();
        for (CertDataGroupIPList::iterator it = pAssigns->begin(); it != pAssigns->end(); ++it)
        {
            if ((*it)->dwIP == pDesc->dwValue)
            {
                // An unknown group shows an empty name (the binary reads NULL + 1).
                CERT_DATA_GROUP* pOwner = g_pSMArch->FindSecurityGroup((*it)->byGroupID);
                SMLog(SM_LOG_WARNING,
                      "cannot delete security description : ^2description is assigned by "
                      "security group [^4%s^2]",
                      pOwner ? (const char*)pOwner + 1 : "");
                return 0;
            }
        }
        if (m_bJobPending)
        {
            SMLog(SM_LOG_WARNING, "antoher operation is in progress : ^2wait response");
            break;
        }
        CMsg* pMsg = g_pSMNet->AllocMsg(SEC_OP_DELETE_DESC_REQ);
        pMsg->WriteBytes(&pDesc->dwValue, 4);
        g_pSMNet->SendMsg(pMsg);
        m_bJobPending = TRUE;
        break;
    }
    case SD_MENU_ASSIGN:
    {
        if (g_pSMArch->IsSecurityGroupAllowed(pGroup->byID, pDesc->dwValue))
        {
            SMLog(SM_LOG_WARNING,
                  "cannot append security description : ^2description already assigned");
            break;
        }
        if (m_bJobPending)
        {
            SMLog(SM_LOG_WARNING, "antoher operation is in progress : ^2wait response");
            break;
        }
        CMsg* pMsg = g_pSMNet->AllocMsg(SEC_OP_ADD_ASSIGN_REQ);
        pMsg->WriteBytes(&pGroup->byID, 1);
        pMsg->WriteBytes(&pDesc->dwValue, 4);
        g_pSMNet->SendMsg(pMsg);
        m_bJobPending = TRUE;
        m_nGroupSelection = (int)ListView_GetFirstSelectedItem(m_hGroupList);
        break;
    }
    case SD_MENU_EDIT_DESC:
    {
        // Only the description can change; the name is shown disabled.
        CWin32PropertyDialog dlg((UINT_PTR)m_hInstance, IDD_ADD_SECURITY_DESCRIPTION, this);
        dlg.QueueControlText(IDC_NAME, pDesc->szName, TRUE);
        dlg.QueueControlText(IDC_DESCRIPTION, pDesc->szDesc, FALSE);
        if (dlg.DoModal() != IDOK)
            break;
        // The pending job is not checked here.
        CMsg* pMsg = g_pSMNet->AllocMsg(SEC_OP_MODIFY_DESC_REQ);
        pMsg->WriteBytes(&pDesc->dwValue, 4);
        *pMsg << dlg.GetFieldText(IDC_DESCRIPTION);
        g_pSMNet->SendMsg(pMsg);
        m_bJobPending = TRUE;
        break;
    }
    }
    return 0;
}

// 0x100021A0: adding or deleting a security group is refused.
LRESULT CSecurityDescriptionWindow::OnGroupMenu()
{
    CWin32Control_PopupMenu menu;
    menu.AppendItemF(0, SD_MENU_ADD_GROUP, "Add Group");
    if (SendMessageA(m_hGroupList, LVM_GETSELECTEDCOUNT, 0, 0))
        menu.AppendItemF(0, SD_MENU_DELETE_GROUP, "Delete Group");
    switch (menu.TrackAtCursor(m_hWnd))
    {
    case SD_MENU_ADD_GROUP:
    case SD_MENU_DELETE_GROUP:
        MessageBoxA(NULL,
                    "this operation is blocked\n\nask to server developer for manual oeration",
                    "warnning", MB_ICONEXCLAMATION);
        break;
    }
    return 0;
}

// 0x10002270: only when the list has rows.
LRESULT CSecurityDescriptionWindow::OnAssignMenu()
{
    if (SendMessageA(m_hGroupList, LVM_GETITEMCOUNT, 0, 0) <= 0)
        return 0;
    CWin32Control_PopupMenu menu;
    CERT_DATA_GROUP_IP* pAssign = NULL;
    if (SendMessageA(m_hAssignList, LVM_GETSELECTEDCOUNT, 0, 0))
    {
        pAssign = ListView_GetSelectedRecord<CERT_DATA_GROUP_IP>(m_hAssignList);
        menu.AppendItemF(0, SD_MENU_DELETE_ASSIGN, "Delete Assign");
    }
    if (menu.TrackAtCursor(m_hWnd) == SD_MENU_DELETE_ASSIGN
        && MessageBoxA(NULL, "are you sure?", "warnnig", MB_YESNO | MB_ICONQUESTION) == IDYES)
    {
        if (m_bJobPending)
        {
            SMLog(SM_LOG_WARNING, "antoher operation is in progress : ^2wait response");
        }
        else
        {
            CMsg* pMsg = g_pSMNet->AllocMsg(SEC_OP_DELETE_ASSIGN_REQ);
            pMsg->WriteBytes(&pAssign->byGroupID, 1);
            pMsg->WriteBytes(&pAssign->dwIP, 4);
            g_pSMNet->SendMsg(pMsg);
            m_bJobPending = TRUE;
            m_nGroupSelection = (int)ListView_GetFirstSelectedItem(m_hGroupList);
        }
    }
    return 0;
}

// 0x100023F0
LRESULT CSecurityDescriptionWindow::OnGroupChanged()
{
    if (SendMessageA(m_hGroupList, LVM_GETSELECTEDCOUNT, 0, 0))
        FillAssignList(ListView_GetSelectedRecord<CERT_DATA_GROUP>(m_hGroupList));
    return 0;
}

// 0x10001AE0
void CSecurityDescriptionWindow::OnJobAck(CMsg* pMsg, CMassiveMsg* /*pMassive*/)
{
    m_bJobPending = FALSE;
    BYTE byResult;
    // Left as it is when the result is neither 1 nor 2 (the original prints what is in its
    // stack slot).
    BYTE byError = 0;
    *pMsg >> byResult;
    if (byResult == 2)
        *pMsg >> byError;
    const char* pszJob;
    switch (pMsg->GetOpcode())
    {
    case SEC_OP_ADD_DESC_ACK:       pszJob = "Add SecurityDescription";                 break;
    case SEC_OP_DELETE_DESC_ACK:    pszJob = "Delete SecurityDescription";              break;
    case SEC_OP_ADD_GROUP_ACK:      pszJob = "Add SecurityDescriptionGroup";            break;
    case SEC_OP_DELETE_GROUP_ACK:   pszJob = "Delete SecurityDescriptionGroup";         break;
    case SEC_OP_ADD_ASSIGN_ACK:     pszJob = "Add SecurityDescriptionGroupAssign";      break;
    case SEC_OP_DELETE_ASSIGN_ACK:  pszJob = "Delete SecurityDescriptionGroupAssign";   break;
    case SEC_OP_MODIFY_DESC_ACK:    pszJob = "Modify SecurityDescription";              break;
    // Not reachable: the table has only the opcodes above.
    default:                        pszJob = "";                                        break;
    }
    if (byResult == 1)
        SMLog(SM_LOG_NOTIFY, "job success [^4%s^0]", pszJob);
    else
        SMLog(SM_LOG_FATAL, "^2job failed [^4%s^2] : ^4%d", pszJob, byError);
}

// 0x10002450: the lists again from the console's architecture (it read 0x3306 first); the
// assignment list is emptied and the selection mark of the group list goes back to the group of
// the last assignment job.
void CSecurityDescriptionWindow::OnSecurityData(CMsg* /*pMsg*/, CMassiveMsg* /*pMassive*/)
{
    SendMessageA(m_hAssignList, LVM_DELETEALLITEMS, 0, 0);
    FillDescriptionList();
    FillGroupList();
    SMLog(SM_LOG_NOTIFY, "security description data ^4refreshed");
    SendMessageA(m_hGroupList, LVM_SETSELECTIONMARK, 0, m_nGroupSelection);
}
