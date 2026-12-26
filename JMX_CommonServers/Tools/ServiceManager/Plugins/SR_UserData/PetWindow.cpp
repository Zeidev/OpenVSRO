#include "PetWindow.h"

#include <commctrl.h>
#include <stdio.h>
#include <string>

#include "BSNet/Msg.h"
#include "Common/Framework/MassiveMsg.h"
#include "ServerFramework/GdiUtil.h"
#include "ServerFramework/Win32PopupMenu.h"
#include "Tools/ServiceManager/Framework/SMLog.h"
#include "Tools/ServiceManager/Plugins/Common/PluginUtil.h"
#include "RefDataMgr.h"
#include "UserDataUtil.h"

using namespace ServerFramework;

// Controls of the dialog 109.
enum
{
    PW_QUERY            = 1001,
    PW_CHAR_NAME_INPUT  = 1044,
    PW_SHARD            = 1045,
    PW_PET_LIST         = 1089,
    PW_ITEM_LIST        = 1092,
    PW_COPY             = 1093,
};

// Where a pet of the answer 0x8002 selector 9 is (by its position in the list: the summoned ones
// first, then those of the inventory and of the chest). Initialised data of 64 characters each
// (0x100BDB18, 0x100BDB58, 0x100BDB98).
static char s_szPetLocation[3][64] = { "Summoned", "Inventory", "Chest" };

// 0x10015D40
CPetWindow::CPetWindow()
    : m_hShard(NULL), m_hPetList(NULL), m_hItemList(NULL)
{
}

// 0x10015DD0
CPetWindow::~CPetWindow()
{
}

// 0x10015E20
bool CPetWindow::Create(HINSTANCE hInstance, CWindowBase* pParent)
{
    if (!CWin32Dialog::Create(hInstance, 109, pParent))
        return false;

    InsertMsgHandler(WM_SIZE, &CPetWindow::OnSize);
    InsertMsgHandler(WM_NOTIFY, &CPetWindow::OnNotify);
    InsertCommandHandler(PW_QUERY, &CPetWindow::OnQuery);
    InsertCommandHandler(PW_COPY, &CPetWindow::OnCopy);
    m_hShard = GetItem(PW_SHARD);
    m_hPetList = GetItem(PW_PET_LIST);
    m_hItemList = GetItem(PW_ITEM_LIST);
    AddAnchor(m_hPetList, 0x8F);
    AddAnchor(m_hItemList, 0x4F);
    SendMessageA(m_hPetList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);
    SendMessageA(m_hItemList, LVM_SETEXTENDEDLISTVIEWSTYLE, 0,
                 LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);

    CertShardList* pShards = g_pSMArch->GetShardList();
    for (CertShardList::iterator it = pShards->begin(); it != pShards->end(); ++it)
    {
        ComboBox_AddStringFmtWithData(m_hShard, (*it)->wID, "%s", (*it)->szName);
    }
    ComboBox_SetCurSel(m_hShard, 0);

    ListView_InsertColumnA_2(m_hPetList, 0, "ID", 50, 0);
    ListView_InsertColumnA_2(m_hPetList, 1, "Type", 120, 0);
    ListView_InsertColumnA_2(m_hPetList, 2, "Name", 80, 0);
    ListView_InsertColumnA_2(m_hPetList, 3, "State", 120, 0);
    ListView_InsertColumnA_2(m_hPetList, 4, "Lvl", 50, 0);
    ListView_InsertColumnA_2(m_hPetList, 5, "Exp", 100, 0);
    ListView_InsertColumnA_2(m_hPetList, 6, "HGP", 80, 0);
    ListView_InsertColumnA_2(m_hPetList, 7, "RentEndTime", 150, 0);
    ListView_InsertColumnA_2(m_hPetList, 8, "Location", 80, 0);
    ListView_InsertColumnA_2(m_hItemList, 0, "Slot", 50, 0);
    ListView_InsertColumnA_2(m_hItemList, 1, "ItemName", 200, 0);
    ListView_InsertColumnA_2(m_hItemList, 2, "ItemSerial", 180, 0);
    ListView_InsertColumnA_2(m_hItemList, 3, "Count or Durability", 150, 0);
    ListView_InsertColumnA_2(m_hItemList, 4, "Description", 400, 0);
    return true;
}

// 0x10017E70
LRESULT CPetWindow::OnSize(WPARAM wParam, LPARAM lParam)
{
    LayoutAnchors();
    return 0;
}

// 0x100160E0: the context menus (NM_RCLICK) and the custom drawing of the cells of the two lists
// (white, or light yellow when the row is selected; some columns in the colour ^2). The result
// of the custom drawing goes to DWL_MSGRESULT.
LRESULT CPetWindow::OnNotify(WPARAM wParam, LPARAM lParam)
{
    NMLVCUSTOMDRAW* pDraw = (NMLVCUSTOMDRAW*)lParam;
    if (wParam == PW_PET_LIST || wParam == PW_ITEM_LIST)
    {
        if (pDraw->nmcd.hdr.code == NM_RCLICK)
        {
            OnContextMenu((int)wParam);
            return 0;
        }
        if (pDraw->nmcd.hdr.code != NM_CUSTOMDRAW)
            return 0;

        if (pDraw->nmcd.dwDrawStage == CDDS_PREPAINT ||
            pDraw->nmcd.dwDrawStage == CDDS_ITEMPREPAINT)
        {
            SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_NOTIFYSUBITEMDRAW);
            return CDRF_NOTIFYSUBITEMDRAW;
        }
        if (pDraw->nmcd.dwDrawStage != (CDDS_SUBITEM | CDDS_ITEMPREPAINT))
        {
            SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_DODEFAULT);
            return 0;
        }

        char szText[260];
        LVITEMA item;
        memset(&item, 0, sizeof(item));
        item.iItem = (int)pDraw->nmcd.dwItemSpec;
        item.iSubItem = pDraw->iSubItem;
        item.mask = LVIF_TEXT | LVIF_STATE | LVIF_PARAM;
        item.pszText = szText;
        item.cchTextMax = 260;
        SendMessageA(pDraw->nmcd.hdr.hwndFrom, LVM_GETITEMA, 0, (LPARAM)&item);

        RECT rc;
        rc.top = item.iSubItem;
        rc.left = LVIR_BOUNDS;
        SendMessageA(pDraw->nmcd.hdr.hwndFrom, LVM_GETSUBITEMRECT, item.iItem, (LPARAM)&rc);
        if (SendMessageA(pDraw->nmcd.hdr.hwndFrom, LVM_GETITEMSTATE, item.iItem, LVIS_SELECTED))
            Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, RGB(255, 255, 200), RGB(255, 255, 200));
        else
            Gdi_DrawRectFillOutline(pDraw->nmcd.hdc, &rc, RGB(255, 255, 255), RGB(255, 255, 255));

        // Pets: ID, Name, State, Lvl... columns 1 (Type), 3 (State), 4 (Lvl) and 7 (RentEndTime)
        // in ^2; inventory: columns 1 (ItemName), 2 (ItemSerial) and 4 (Description).
        const char* pszFormat = "%s";
        if (wParam == PW_PET_LIST)
        {
            switch (pDraw->iSubItem)
            {
            case 1:
            case 3:
            case 4:
            case 7:
                pszFormat = "^2%s";
                break;
            }
        }
        else
        {
            if (pDraw->iSubItem > 0 && (pDraw->iSubItem <= 2 || pDraw->iSubItem == 4))
                pszFormat = "^2%s";
        }
        Gdi_TextOutColoredf(pDraw->nmcd.hdc, rc.left + 5, rc.top, 0, pszFormat, szText);
        SetWindowLongPtrA(m_hWnd, DWLP_MSGRESULT, CDRF_SKIPDEFAULT);
        return CDRF_SKIPDEFAULT;
    }
    return 0;
}

// 0x10016480: request 0x4002 {BYTE 9, string name} to the manager of the selected shard; both
// lists are emptied first.
LRESULT CPetWindow::OnQuery(WPARAM wParam, LPARAM lParam)
{
    WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
    std::string strName = GetItemText(PW_CHAR_NAME_INPUT);
    if (strName.size() == 0 || wShardID == 0)
    {
        SMLog(SM_LOG_WARNING, "please type char name or select shard");
        return 0;
    }
    if (strName.size() > 0x20)
    {
        SMLog(SM_LOG_WARNING, "character name is under %d bytes", 0x20);
        return 0;
    }

    SendMessageA(m_hPetList, LVM_DELETEALLITEMS, 0, 0);
    SendMessageA(m_hItemList, LVM_DELETEALLITEMS, 0, 0);
    CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
    CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
    WORD wOpcode = UD_CHARACTER_REQUEST;
    BYTE byKind = 9;
    *pMsg << pShard->wManagerID << wOpcode << byKind << strName.c_str();
    g_pSMNet->SendMsg(pMsg);
    EnableItem(PW_CHAR_NAME_INPUT, false);
    EnableItem(PW_QUERY, false);
    EnableItem(PW_SHARD, false);
    return 0;
}

// 0x10016680: to the clipboard (colour codes stripped), every cell followed by a tab and every
// row by CR LF: without a selected pet, all the pets; with one, that pet, an empty line and the
// inventory list.
LRESULT CPetWindow::OnCopy(WPARAM wParam, LPARAM lParam)
{
    std::string strText;
    int nSelected = (int)ListView_GetFirstSelectedItem(m_hPetList);
    if (nSelected == -1)
    {
        int nItem = (int)ListView_GetFirstItem(m_hPetList);
        while (nItem != -1)
        {
            for (int nColumn = 0; nColumn < 9; ++nColumn)
            {
                strText += ListView_GetItemTextString(m_hPetList, nItem, nColumn);
                strText += "\t";
            }
            strText += "\r\n";
            nItem = (int)SendMessageA(m_hPetList, LVM_GETNEXTITEM, nItem, LVNI_ALL);
        }
    }
    else
    {
        for (int nColumn = 0; nColumn < 9; ++nColumn)
        {
            strText += ListView_GetItemTextString(m_hPetList, nSelected, nColumn);
            strText += "\t";
        }
        strText += "\r\n";
        strText += "\r\n";
        int nItem = (int)ListView_GetFirstItem(m_hItemList);
        while (nItem != -1)
        {
            for (int nColumn = 0; nColumn < 5; ++nColumn)
            {
                strText += ListView_GetItemTextString(m_hItemList, nItem, nColumn);
                strText += "\t";
            }
            strText += "\r\n";
            nItem = (int)SendMessageA(m_hItemList, LVM_GETNEXTITEM, nItem, LVNI_ALL);
        }
    }
    Clipboard_SetTextStripColorCodes(strText.c_str());
    return 0;
}

// 0x10017340. Pets: "Show Detail Information" sends 0x4002 {BYTE 10, string name, DWORD pet ID}
// for the name and shard of the fields (not those of the query that filled the list); the
// controls stay enabled. Inventory: "Copy to ClipBoard Item-SerialNumber" copies the serial.
int CPetWindow::OnContextMenu(int nListID)
{
    if (nListID == PW_PET_LIST)
    {
        int nItem = (int)ListView_GetFirstSelectedItem(m_hPetList);
        if (nItem == -1)
            return 0;
        CWin32Control_PopupMenu menu;
        menu.AppendItemF(0, 1, "Show Detail Information");
        DWORD dwPetID = (DWORD)ListView_GetItemParam(m_hPetList, nItem);
        if (menu.TrackAtCursor(m_hWnd) == 1)
        {
            WORD wShardID = (WORD)ComboBox_GetCurSelData(m_hShard);
            CERT_SHARD* pShard = g_pSMArch->FindShard(wShardID);
            std::string strName = GetItemText(PW_CHAR_NAME_INPUT);
            if (strName.size() == 0 || wShardID == 0)
            {
                SMLog(SM_LOG_WARNING, "please type char name or select shard");
            }
            else if (strName.size() > 0x20)
            {
                SMLog(SM_LOG_WARNING, "character name is under %d bytes", 0x20);
            }
            else
            {
                CMsg* pMsg = g_pSMNet->AllocMsg(UD_RELAY);
                WORD wOpcode = UD_CHARACTER_REQUEST;
                BYTE byKind = 10;
                *pMsg << pShard->wManagerID << wOpcode << byKind << strName.c_str() << dwPetID;
                g_pSMNet->SendMsg(pMsg);
            }
        }
    }
    else if (nListID == PW_ITEM_LIST)
    {
        int nItem = (int)ListView_GetFirstSelectedItem(m_hItemList);
        if (nItem != -1)
        {
            CWin32Control_PopupMenu menu;
            menu.AppendItemF(0, 1, "Copy to ClipBoard Item-SerialNumber");
            if (menu.TrackAtCursor(m_hWnd) == 1)
            {
                std::string strSerial = ListView_GetItemTextString(m_hItemList, nItem, 2);
                Clipboard_SetTextStripColorCodes(strSerial.c_str());
            }
        }
    }
    return 0;
}

// 0x100175E0. The inventory list is emptied for any selector (and the pet list for 9).
// Selector 9: WORD summoned, WORD inventory, WORD chest (counts, in this order in the rows), then
// per pet DWORD pet ID, DWORD character RefObjID, string name, BYTE state (bit 0 alive, bit 1
// summoned), BYTE level, INT64 exp, WORD HGP, string rent end time.
// Selector 10: BYTE count, then per item BYTE slot, DWORD RefItemID, INT64 ID, INT64 serial, DWORD count or
// durability, string description.
void CPetWindow::ReadPetData(CMassiveMsg* pMassive, BYTE byKind)
{
    EnableQuery();
    SendMessageA(m_hItemList, LVM_DELETEALLITEMS, 0, 0);
    if (byKind == 9)
    {
        SendMessageA(m_hPetList, LVM_DELETEALLITEMS, 0, 0);
        WORD wSummoned = 0;
        WORD wInventory = 0;
        WORD wChest = 0;
        UserDataReadBytes(*pMassive, &wSummoned, 2);
        UserDataReadBytes(*pMassive, &wInventory, 2);
        UserDataReadBytes(*pMassive, &wChest, 2);
        DWORD dwCount = wInventory + wSummoned + wChest;
        // The state text is reset for every row (the binary keeps the previous row's text when
        // bit 0 is clear).
        char szState[1024] = { 0 };
        char szType[128];
        for (DWORD i = 0; i < dwCount; ++i)
        {
            DWORD dwPetID = 0;
            DWORD dwRefObjID = 0;
            std::string strName("N/A");
            BYTE byState = 0;
            BYTE byLevel = 0;
            __int64 nExp = 0;
            WORD wHGP = 0;
            std::string strRentEndTime("N/A");
            UserDataReadBytes(*pMassive, &dwPetID, 4);
            UserDataReadBytes(*pMassive, &dwRefObjID, 4);
            sprintf_s(szType, 0x80, "%s,(%d)", "Unknown", dwRefObjID);
            CRefDataMgr* pMgr = GetRefDataMgr();
            if (!pMgr)
                return;
            CRefDataMap<RefObjChar>::iterator it = pMgr->m_mapChar.find(dwRefObjID);
            if (it != pMgr->m_mapChar.end())
            {
                RefObjChar* pChar = it->second;
                if (pChar)
                {
                    _snprintf_s(szType, sizeof(szType), _TRUNCATE, "%s", pChar->m_strObjName128.c_str());
                }
            }
            UserDataReadText(*pMassive, strName);
            UserDataReadBytes(*pMassive, &byState, 1);
            UserDataReadBytes(*pMassive, &byLevel, 1);
            UserDataReadBytes(*pMassive, &nExp, 8);
            UserDataReadBytes(*pMassive, &wHGP, 2);
            UserDataReadText(*pMassive, strRentEndTime);
            szState[0] = 0;
            if (byState)
            {
                if (byState & 1)
                    sprintf_s(szState, 0x400, "alive");
                if (byState & 2)
                    strcat_s(szState, sizeof(szState), " & summoned");
            }
            else
            {
                sprintf_s(szState, 0x400, "dead");
            }

            int nItem = (int)ListView_AppendItemText(m_hPetList, "", dwPetID);
            ListView_SetItemTextF(m_hPetList, nItem, 0, "%d", dwPetID);
            ListView_SetItemTextF(m_hPetList, nItem, 1, "[%s]", szType);
            ListView_SetItemTextF(m_hPetList, nItem, 2, "%s", strName.c_str());
            ListView_SetItemTextF(m_hPetList, nItem, 3, "%s", szState);
            ListView_SetItemTextF(m_hPetList, nItem, 4, "%d", byLevel);
            // The whole 64-bit exp (the original's "%ld" shows its low 32 bits).
            ListView_SetItemTextF(m_hPetList, nItem, 5, "%I64d", nExp);
            ListView_SetItemTextF(m_hPetList, nItem, 6, "%d", wHGP);
            ListView_SetItemTextF(m_hPetList, nItem, 7, "%s", strRentEndTime.c_str());
            const char* pszLocation;
            if (i < wSummoned)
                pszLocation = s_szPetLocation[0];
            else if (i < (DWORD)(wInventory + wSummoned))
                pszLocation = s_szPetLocation[1];
            else
                pszLocation = s_szPetLocation[2];
            ListView_SetItemTextF(m_hPetList, nItem, 8, "%s", pszLocation);
        }
    }
    else if (byKind == 10)
    {
        std::string strItemName;
        std::string strCodeName;
        std::string strDesc;
        DWORD dwRefItemID = 0;
        __int64 nItemID = 0;
        __int64 nSerial = 0;
        DWORD dwCount;
        BYTE byItemCount;
        UserDataReadBytes(*pMassive, &byItemCount, 1);
        if (!byItemCount)
            SMLog(SM_LOG_NOTIFY, "No Detail Information exists..");
        int nItemCount = byItemCount;
        for (int i = 0; i < nItemCount; ++i)
        {
            strItemName.erase();
            strCodeName.erase();
            strDesc.erase();
            BYTE bySlot;
            UserDataReadBytes(*pMassive, &bySlot, 1);
            UserDataReadBytes(*pMassive, &dwRefItemID, 4);
            UserDataReadBytes(*pMassive, &nItemID, 8);
            UserDataReadBytes(*pMassive, &nSerial, 8);
            UserDataReadBytes(*pMassive, &dwCount, 4);
            UserDataReadText(*pMassive, strDesc);

            CRefDataMgr* pMgr = GetRefDataMgr();
            if (!pMgr)
                return;
            CRefDataMap<RefObjItem>::iterator it = pMgr->m_mapItem.find(dwRefItemID);
            RefObjItem* pItem = NULL;
            if (it != pMgr->m_mapItem.end())
                pItem = it->second;
            if (!pItem)
            {
                SMLog(SM_LOG_FATAL, "^2Cannot find item data !!! (Item ID : %d)^0", dwRefItemID);
            }
            else
            {
                strCodeName = pItem->m_strNameStrID128;
                if (strCodeName.size() == 0)
                {
                    SMLog(SM_LOG_FATAL, "^2Cannot find item code name !!! (Item ID : %d)^0",
                          dwRefItemID);
                }
                else
                {
                    strItemName = pMgr->GetText(strCodeName.c_str());
                    if (strItemName.size() == 0)
                    {
                        SMLog(SM_LOG_FATAL, "^2Cannot find item name !!! (Item Code Name : %s)^0",
                              strCodeName.c_str());
                        strItemName = strCodeName;
                    }
                    if (pItem->m_TypeID.Bionic == 0 && pItem->m_TypeID.TID1 == 3 &&
                        pItem->m_TypeID.TID2 == 1 && pItem->m_dwRarity == 2)
                        strItemName += "^2(RARE)^0";
                }
            }

            int nItem = (int)ListView_AppendItemText(m_hItemList, "", (LPARAM)(DWORD)nSerial);
            ListView_SetItemTextF(m_hItemList, nItem, 0, "%d", bySlot);
            ListView_SetItemTextF(m_hItemList, nItem, 1, "%s", strItemName.c_str());
            ListView_SetItemTextF(m_hItemList, nItem, 2, "%I64d", nSerial);
            ListView_SetItemTextF(m_hItemList, nItem, 3, "%d", dwCount);
            ListView_SetItemTextF(m_hItemList, nItem, 4, "%s", strDesc.c_str());
        }
    }
    else
    {
        SMLog(SM_LOG_WARNING, "^2Unknow Pet Information Type!! [%d]", byKind);
    }
}

// 0x10017E80
void CPetWindow::EnableQuery()
{
    EnableItem(PW_CHAR_NAME_INPUT, true);
    EnableItem(PW_QUERY, true);
    EnableItem(PW_SHARD, true);
}
