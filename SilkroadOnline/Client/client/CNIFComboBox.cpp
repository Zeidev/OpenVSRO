#include "CNIFComboBox.h"
#include "SNIFComboItem.h"
#include "CNIFButton.h"                         // the arrow button (g_CNIFButtonRuntimeClass)
#include "CNIFStretchWnd.h"                     // the background frame (g_CNIFStretchWndRuntimeClass)
#include "CNIFPopupListCtrl.h"                  // the drop-down list (g_CNIFPopupListCtrlRuntimeClass)
#include "CNIFListCtrl.h"                       // the drop-down list's rows (control 4 of the popup)
#include "CNGFontCharManager.h"                 // g_NGFontCharManager.m_fonts: the entries' font
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x0115E130 (registered at 0xD64CA0): "CNIFComboBox", sizeof 0x390, base CNIFStatic.
SGWndRuntimeClass g_CNIFComboBoxRuntimeClass("CNIFComboBox", CNIFComboBox::CreateObject,
                                             CNIFComboBox::DestroyObject, &g_CNIFStaticRuntimeClass,
                                             sizeof(CNIFComboBox), 0);

// 0xE15EF8: the CNIFComboBox message map {base map 0xE15F38 (CNIFWnd's), entries 0xEE6200}: control 1
// (the arrow), notify code 1 command 0, MSGSIG_V: OpenDropDown; control 4 (the drop-down list), code 2
// command 0x806E, MSGSIG_V_MESSAGE_HWND: OnDropDownSelect; then the end entry. The handler pointers are
// stored by the dynamic initializer 0xD64CB0; the dispatcher is CObjChild::DispatchMessageToHandlers
// (0xB92790).
BEGIN_MSGMAP(CNIFComboBox, CNIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CNIFComboBox::OpenDropDown)                       // 0x486F50
    MSGMAP_ENTRY(0x2, 0x806E, 4, 4, MSGSIG_V_MESSAGE_HWND, CNIFComboBox::OnDropDownSelect)   // 0x487260
END_MSGMAP()

namespace
{
    const int ARROW_WIDTH      = 20;   // the arrow button at the right edge
    const int LABEL_INSET      = 5;    // the label starts 5 pixels in ...
    const int LABEL_TRIM       = 10;   // ... and ends 10 pixels before the arrow
    const int DROPDOWN_TOP     = 20;   // the drop-down list starts 20 pixels below the box's top
    const int DROPDOWN_PADDING = 8;    // added to the rows' height
    const int DEFAULT_ROWS     = 5;

    const DWORD BACK_COLOR             = 0xFF000000;   // the background frame's overlay
    const DWORD DEFAULT_DROPDOWN_COLOR = 0x80000000;

    const char* const s_szArrowTexture = "interface\\ifcommon\\com_qst_downarrow_button.ddj";
    const char* const s_szFramePrefix  = "interface\\ifcommon\\com_blacksquare_";

    // SetCurrentSelection's message data (the CGWnd bubble convention: pInfo[3] is the value).
    struct SSelectionMessage
    {
        int*  pArgument;   // +0x00 (not set)
        int*  pInfo;       // +0x04 pInfo[3] = the selected entry
    };
    C_ASSERT(sizeof(SSelectionMessage) == 8);

    enum { SEL_INFO_DWORDS = 4, SEL_INFO_VALUE = 3 };

    void DeleteItem(SNIFComboItem* pItem)
    {
        delete pItem;   // ~CNGFontTexture (0x475B30) of the text, then free
    }
}

// 0x486A80
CNIFComboBox::CNIFComboBox()   // : CNIFStatic() (0x481F20)
{
    m_nVisibleRows = DEFAULT_ROWS;
    m_nSelection = -1;
    m_bReporting = 0;
    m_dwDropDownColor = DEFAULT_DROPDOWN_COLOR;
}

// 0x486B80 (scalar deleting 0x486B20, CNIFTextBoard thunk 0x4884C0)
CNIFComboBox::~CNIFComboBox()
{
    for ( LList<SNIFComboItem*>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it )
    {
        if ( *it )
            DeleteItem(*it);
    }
    m_listItems.clear();
    // m_listItems, then ~CNIFStatic - implicit.
}

// 0x4869E0
CNIFComboBox* CNIFComboBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFComboBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFComboBox();
}

// 0x486A50
void CNIFComboBox::DestroyObject(CNIFComboBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFComboBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x4869C0)
void* CNIFComboBox::GetClassMetadataAddress()
{
    return &g_CNIFComboBoxRuntimeClass;
}

// slot 1 (0x4869D0): the dword at record+0x0C (0x115E13C).
INT_PTR CNIFComboBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFComboBoxRuntimeClass.pParent;
}

// slot 3 (0x486A70)
void* CNIFComboBox::GetSharedDispatchMetadata()
{
    return &g_CNIFComboBoxMessageMap;
}

// slot 10 (0x486D30)
char CNIFComboBox::OnCreate(int /*nParam*/)
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    rc.left = rc.right - ARROW_WIDTH;
    rc.top = 0;
    rc.right = ARROW_WIDTH;
    m_pArrowButton = static_cast<CNIFButton*>(CGWnd::CreateWnd(this, &g_CNIFButtonRuntimeClass, &rc,
                                                               CONTROL_ARROW, 0));
    m_pArrowButton->SetPrimaryTextureName(LString(s_szArrowTexture), 0, 0);

    GetRect(&rc);
    rc.right -= ARROW_WIDTH;
    rc.left = 0;
    rc.top = 0;
    m_pBackFrame = static_cast<CNIFStretchWnd*>(CGWnd::CreateWnd(this, &g_CNIFStretchWndRuntimeClass, &rc,
                                                                 CONTROL_BACK, 0));
    LString strFrame(s_szFramePrefix);
    m_pBackFrame->LoadFrameTextures(strFrame);
    m_pBackFrame->VirtualHook49(0);
    m_pBackFrame->VirtualHook40();
    m_pBackFrame->m_dwPreOverlayColor = BACK_COLOR;

    rc.left += LABEL_INSET;
    rc.right -= LABEL_TRIM;
    m_pLabel = static_cast<CNIFStatic*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rc,
                                                         CONTROL_LABEL, 0));
    m_pLabel->SetText(L"");
    return 1;
}

// slot 13 (0x486F40)
int CNIFComboBox::DispatchEnabledPhases()
{
    return CNIFStatic::DispatchEnabledPhases();
}

// slot 21 (0x487A70)
int CNIFComboBox::SetExtentAlias(int cx, int cy)
{
    // CNIFStatic's body inlined: CNIFWnd's resize (CGWndBase, RebuildGeometry, LayoutBorderWindows),
    // then the text re-aligned (slot 42).
    int nResult = CNIFStatic::SetExtentAlias(cx, cy);

    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    m_pArrowButton->MoveTo(rc.left + rc.right - ARROW_WIDTH, rc.top);
    m_pArrowButton->SetExtentAlias(ARROW_WIDTH, rc.bottom);
    m_pArrowButton->SetPrimaryTextureName(LString(s_szArrowTexture), 0, 0);

    GetRect(&rc);
    m_pBackFrame->SetExtentAlias(rc.right - ARROW_WIDTH, rc.bottom);
    m_pLabel->SetExtentAlias(rc.right - ARROW_WIDTH - LABEL_TRIM, rc.bottom);
    return nResult;
}

// secondary slot 5 (0x4878A0)
int CNIFComboBox::SetLayoutValue1(int value)
{
    CNIFTextBoard::SetLayoutValue1(value);
    m_pLabel->SetLayoutValue1(value);
    m_pLabel->OnContentChanged();
    return 0;   // the original returns the label's slot 42 residue
}

// 0x486F50
void CNIFComboBox::OpenDropDown()
{
    LString strFrame(s_szFramePrefix);

    RECT rc;   // {x, y, cx, cy}: the box's width, under its top line
    GetRect(&rc);
    rc.left = 0;
    rc.top = DROPDOWN_TOP;
    rc.bottom = 0;
    CNIFPopup* pPopup = static_cast<CNIFPopup*>(CGWnd::CreateWnd(this, &g_CNIFPopupListCtrlRuntimeClass, &rc,
                                                                 CONTROL_DROPDOWN, 0));
    pPopup->AddToTopLevelList();
    // +0x7A0 of the pop-up holds the opener's window id (CNIFPopupListCtrl reads it back through
    // CGWnd::GetWindowById).
    pPopup->SetPopupOwner(GetWindowId());
    pPopup->LoadFrameTextures(strFrame);
    pPopup->VirtualHook49(0);
    pPopup->VirtualHook40();
    pPopup->m_dwPreOverlayColor = m_dwDropDownColor;

    CNIFListCtrl* pList = static_cast<CNIFListCtrl*>(pPopup->GetChildById(CONTROL_DROPDOWN));
    SIZE size;
    pPopup->GetSize(&size);
    size.cy = pList->m_nRowHeight * m_nVisibleRows + DROPDOWN_PADDING;
    pList->SetLayoutValue1(m_layoutValue1);
    pList->m_nMaxVisibleRows = m_nVisibleRows;

    // 0x4870B3..0x4871E7 walks the entries backwards, inserting each row at zero.
    for ( LList<SNIFComboItem*>::Type::reverse_iterator it = m_listItems.rbegin(); it != m_listItems.rend(); ++it )
    {
        LWString strText;
        (*it)->font.GetText(&strText);
        // Every entry goes in at row 0, as in the original.
        pList->AddItem(0, LWString(strText.c_str()), 0, 0);
    }

    pPopup->SetExtent(size.cx, size.cy);
}

// 0x487260
void CNIFComboBox::OnDropDownSelect(const int* pInfo, const void* /*pArgument*/)
{
    const int nRow = pInfo[SEL_INFO_VALUE];
    s_pMessageSender = NULL;
    SetCurrentSelection(nRow);
}

// 0x487280
int CNIFComboBox::SetMaxVisibleItems(int nRows)
{
    if ( nRows < 1 )
        nRows = 1;
    m_nVisibleRows = nRows;
    return nRows;
}

// 0x4872B0
int CNIFComboBox::SetCurrentSelection(int nIndex)
{
    SetSelection(nIndex);   // the original inlines it (s_pMessageSender cleared too)
    if ( !m_bReporting )
    {
        int anInfo[SEL_INFO_DWORDS];   // only the value is set
        anInfo[SEL_INFO_VALUE] = m_nSelection;
        int nArgument;
        SSelectionMessage msg;
        msg.pArgument = &nArgument;
        msg.pInfo = anInfo;
        m_bReporting = 1;
        BubbleMessage(GetControlId(), MSG_SELECTION_CHANGED, reinterpret_cast<const MSG*>(&msg), NULL);
        m_bReporting = 0;
    }
    return m_nSelection;
}

// 0x4878F0
int CNIFComboBox::SetSelection(int nIndex)
{
    s_pMessageSender = NULL;
    if ( nIndex >= (int)m_listItems.size() || nIndex < 0 )
    {
        m_pLabel->SetText(L"");
        nIndex = -1;
    }
    int nEntry = 0;
    for ( LList<SNIFComboItem*>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it, ++nEntry )
    {
        if ( nEntry == nIndex )
        {
            LWString strText;
            (*it)->font.GetText(&strText);
            m_pLabel->SetText(strText.c_str());
            break;
        }
    }
    m_nSelection = nIndex;
    return nIndex;
}

// 0x487480
int CNIFComboBox::InsertItem(int nIndex, const wchar_t* pszText)
{
    LList<SNIFComboItem*>::Type::iterator itWhere = m_listItems.begin();
    int nEntry = 0;
    while ( itWhere != m_listItems.end() && nEntry != nIndex )
    {
        ++itWhere;
        ++nEntry;
    }

    SNIFComboItem* pItem = new SNIFComboItem();
    LWString strText(pszText);
    pItem->font.SetFont(g_NGFontCharManager.m_fonts[0]);   // checked access, as in the original
    pItem->font.SetText(strText.c_str());
    m_listItems.insert(itWhere, pItem);
    return nEntry;
}

// 0x487680
int CNIFComboBox::AppendItem(const wchar_t* pszText)
{
    return InsertItem((int)m_listItems.size(), pszText);
}

// 0x4876A0
int CNIFComboBox::RemoveItem(int nIndex)
{
    int nEntry = 0;
    for ( LList<SNIFComboItem*>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it, ++nEntry )
    {
        if ( nEntry == nIndex )
        {
            if ( *it )
                DeleteItem(*it);
            m_listItems.erase(it);
            return nEntry;
        }
    }
    return nEntry;
}

// 0x4877B0
void CNIFComboBox::ClearItems()
{
    for ( LList<SNIFComboItem*>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it )
    {
        if ( *it )
            DeleteItem(*it);
    }
    m_listItems.clear();
}
