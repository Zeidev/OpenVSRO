#include "LoginDlg.h"

#include "resource.h"
#include "SMProcess.h"

using ServerFramework::CWin32Dialog;

// 0x403F50
CLoginDlg::CLoginDlg(HINSTANCE hInstance)
    : CWin32Dialog((UINT_PTR)hInstance, IDD_LOGIN, NULL)
{
}

// 0x404020
CLoginDlg::~CLoginDlg()
{
}

// 0x404110
LRESULT CLoginDlg::OnInitDialog(WPARAM wParam, LPARAM lParam)
{
    CWin32Dialog::OnInitDialog(wParam, lParam);
    SetItemInt(IDC_LOGIN_VERSION, SMC_PROTOCOL_VERSION, true);
    SetChildFonts(11);
    return 0;
}

// 0x404150
LRESULT CLoginDlg::OnOK(WPARAM wParam, LPARAM lParam)
{
    m_strUserID.assign(GetItemText(IDC_LOGIN_ID), 0, std::string::npos);
    m_strPassword.assign(GetItemText(IDC_LOGIN_PASSWORD), 0, std::string::npos);
    m_strSSNumber2.assign(GetItemText(IDC_LOGIN_SSNUMBER2), 0, std::string::npos);
    return CWin32Dialog::OnOK(wParam, lParam);
}
