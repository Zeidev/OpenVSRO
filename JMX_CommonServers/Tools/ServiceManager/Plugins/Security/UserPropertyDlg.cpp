#include "UserPropertyDlg.h"

#include <string.h>
#include <string>

#include "BSNet/security/MD5.h"
#include "ServerFramework/GdiUtil.h"
#include "Security.h"
#include "SecurityDescriptionWindow.h"
#include "resource.h"

using namespace ServerFramework;

// 0x10003DE0
CUserPropertyDlg::CUserPropertyDlg(CWindowBase* pParent, HINSTANCE hInstance, BYTE byMode,
                                   SEC_SMC_USER* pUser)
    : CWin32Dialog((UINT_PTR)hInstance, IDD_USER_PROPERTY, pParent)
{
    memset(&m_NewUser, 0, sizeof(m_NewUser));
    if (pUser)
        m_pUser = pUser;
    else
        m_pUser = &m_NewUser;
    m_byMode = byMode;
}

// 0x10003E90
CUserPropertyDlg::~CUserPropertyDlg()
{
}

// Inlined in OnInitDialog: selects the group's name in the combo box.
static void SelectGroup(HWND hCombo, BYTE byGroupID)
{
    // An unknown group selects nothing (the binary reads NULL + 1).
    CERT_DATA_GROUP* pGroup = g_pSMArch->FindSecurityGroup(byGroupID);
    LRESULT nItem = pGroup ? SendMessageA(hCombo, CB_FINDSTRINGEXACT, (WPARAM)-1,
                                          (LPARAM)((const char*)pGroup + 1))
                           : CB_ERR;
    SendMessageA(hCombo, CB_SETCURSEL, nItem, 0);
}

// 0x10003EE0
LRESULT CUserPropertyDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    m_hPrimaryGroup = GetItem(IDC_UP_PRIMARY_GROUP);
    m_hContentGroup = GetItem(IDC_UP_CONTENT_GROUP);
    CertDataGroupList* pGroups = g_pSMArch->GetSecurityGroupList();
    for (CertDataGroupList::iterator it = pGroups->begin(); it != pGroups->end(); ++it)
    {
        CERT_DATA_GROUP* pGroup = *it;
        // The texts go through "%s" (the binary passes them as the format).
        ComboBox_AddStringFmtWithData(m_hPrimaryGroup, pGroup->byID,
                                      "%s", pGroup->szName);
        ComboBox_AddStringFmtWithData(m_hContentGroup, pGroup->byID,
                                      "%s", pGroup->szName);
    }

    switch (m_byMode)
    {
    case UP_MODE_CHANGE_GROUP:
        SetItemText(IDC_UP_USER_ID, m_pUser->szUserID);
        SetItemText(IDC_NAME, m_pUser->szName);
        SetItemText(IDC_UP_ORGANIZATION, m_pUser->szOrganization);
        SetItemText(IDC_UP_ROLE, m_pUser->szRole);
        SetItemText(IDC_UP_GRANTED_IP, m_pUser->szGrantedIP);
        EnableItem(IDC_UP_USER_ID, false);
        EnableItem(IDC_NAME, false);
        EnableItem(IDC_UP_ORGANIZATION, false);
        EnableItem(IDC_UP_ROLE, false);
        EnableItem(IDC_UP_GRANTED_IP, false);
        EnableItem(IDC_UP_SSNUMBER1, false);
        EnableItem(IDC_UP_SSNUMBER2, false);
        EnableItem(IDC_UP_RETYPE_PASSWORD, false);
        EnableItem(IDC_UP_PASSWORD, false);
        break;
    case UP_MODE_CHANGE_PASSWORD:
        // The second part of the SS number stays enabled.
        SetItemText(IDC_UP_USER_ID, m_pUser->szUserID);
        SetItemText(IDC_NAME, m_pUser->szName);
        SetItemText(IDC_UP_ORGANIZATION, m_pUser->szOrganization);
        SetItemText(IDC_UP_ROLE, m_pUser->szRole);
        SetItemText(IDC_UP_GRANTED_IP, m_pUser->szGrantedIP);
        EnableItem(IDC_UP_USER_ID, false);
        EnableItem(IDC_NAME, false);
        EnableItem(IDC_UP_ORGANIZATION, false);
        EnableItem(IDC_UP_ROLE, false);
        EnableItem(IDC_UP_GRANTED_IP, false);
        EnableItem(IDC_UP_SSNUMBER1, false);
        EnableItem(IDC_UP_PRIMARY_GROUP, false);
        EnableItem(IDC_UP_CONTENT_GROUP, false);
        break;
    default:
        return 0;
    }
    SelectGroup(m_hPrimaryGroup, m_pUser->byPrimaryGroup);
    SelectGroup(m_hContentGroup, m_pUser->byContentGroup);
    return 0;
}

// Inlined in OnOK: the hex digits of the text's MD5 into a 32-byte field.
static void CopyMD5(char* pszField, const char* pszText)
{
    CMD5 md5;
    md5.Compute(pszText);
    memcpy(pszField, md5.GetHexDigest(), 32);
}

// Inlined in OnOK: the security group selected in the combo box; false when none is selected
// or the console does not know the group.
static bool GetSelectedGroup(HWND hCombo, BYTE* pbyGroupID)
{
    LRESULT nItem = ComboBox_GetCurSel(hCombo);
    if (nItem == CB_ERR)
        return false;
    BYTE byGroupID = (BYTE)SendMessageA(hCombo, CB_GETITEMDATA, nItem, 0);
    if (!g_pSMArch->FindSecurityGroup(byGroupID))
        return false;
    *pbyGroupID = byGroupID;
    return true;
}

// 0x10004270
LRESULT CUserPropertyDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    std::string strText;
    std::string strRetype;

    strText = GetItemText(IDC_UP_USER_ID);
    if (strText.size() > 127 || strText.empty())
        goto Invalid;
    strcpy_s(m_pUser->szUserID, sizeof(m_pUser->szUserID), strText.c_str());

    if (m_byMode == UP_MODE_CHANGE_PASSWORD || m_byMode == UP_MODE_ADD)
    {
        strText = GetItemText(IDC_UP_PASSWORD);
        if (strText.size() > 31 || strText.empty())
            goto Invalid;
        CopyMD5(m_pUser->szPasswordMD5, strText.c_str());
        strText = GetItemText(IDC_UP_PASSWORD);
        strRetype = GetItemText(IDC_UP_RETYPE_PASSWORD);
        if (strRetype.size() > 31 || strRetype.empty())
            goto Invalid;
        if (strText != strRetype)
        {
            MessageBoxA(m_hWnd, "password and retyped password is different", "warnning",
                        MB_ICONEXCLAMATION);
            return 0;
        }
        strText = GetItemText(IDC_UP_SSNUMBER2);
        if (strText.size() > 31 || strText.empty())
            goto Invalid;
        CopyMD5(m_pUser->szSSNumber2MD5, strText.c_str());
    }

    if (m_byMode == UP_MODE_ADD)
    {
        strText = GetItemText(IDC_NAME);
        if (strText.size() > 15 || strText.empty())
            goto Invalid;
        strncpy_s(m_pUser->szName, sizeof(m_pUser->szName), strText.c_str(), _TRUNCATE);
        strText = GetItemText(IDC_UP_SSNUMBER1);
        if (strText.size() > 31 || strText.empty())
            goto Invalid;
        CopyMD5(m_pUser->szSSNumber1MD5, strText.c_str());
        strText = GetItemText(IDC_UP_SSNUMBER2);
        if (strText.size() > 31 || strText.empty())
            goto Invalid;
        CopyMD5(m_pUser->szSSNumber2MD5, strText.c_str());
        strText = GetItemText(IDC_UP_ORGANIZATION);
        if (strText.size() > 127 || strText.empty())
            goto Invalid;
        // One byte more than the field (the text is shorter).
        strncpy_s(m_pUser->szOrganization, sizeof(m_pUser->szOrganization) + 1, strText.c_str(),
                  _TRUNCATE);
        strText = GetItemText(IDC_UP_ROLE);
        if (strText.size() > 127 || strText.empty())
            goto Invalid;
        strncpy_s(m_pUser->szRole, sizeof(m_pUser->szRole), strText.c_str(), _TRUNCATE);
    }

    if (m_byMode == UP_MODE_ADD || m_byMode == UP_MODE_CHANGE_GROUP)
    {
        BYTE byGroupID;
        if (!GetSelectedGroup(m_hPrimaryGroup, &byGroupID))
            goto Invalid;
        m_pUser->byPrimaryGroup = byGroupID;
        if (!GetSelectedGroup(m_hContentGroup, &byGroupID))
            goto Invalid;
        m_pUser->byContentGroup = byGroupID;
    }
    return CWin32Dialog::OnOK(wParam, lParam);

Invalid:
    MessageBoxA(m_hWnd,
                "error at some field (empty or text size exceeded)\n\n please input all field",
                "warnning", MB_ICONEXCLAMATION);
    return 0;
}
