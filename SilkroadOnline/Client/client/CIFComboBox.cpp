#include "CIFComboBox.h"
#include "SIFComboItem.h"
#include "CIFButton.h"                          // the arrow button (g_CIFButtonRuntimeClass)
#include "CIFStretchWnd.h"                      // the background frame (g_CIFStretchWndRuntimeClass)
#include "CIFPopupListCtrl.h"                   // the drop-down list (g_CIFPopupListCtrlRuntimeClass)
#include "CIFListCtrl.h"                        // the drop-down list's rows (control 4 of the popup)
#include "CGFXMainFrame.h"                      // g_pMainFrame: the current process, the default font
#include "CProcess.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE94D8 (registered at 0xD6A640): "CIFComboBox", sizeof 0x39C, base CIFStatic.
SGWndRuntimeClass g_CIFComboBoxRuntimeClass("CIFComboBox", CIFComboBox::CreateObject,
                                            CIFComboBox::DestroyObject, &g_CIFStaticRuntimeClass,
                                            sizeof(CIFComboBox), 0);

// 0xD9AA44: the CIFComboBox message map {base map 0xD9E6CC (CIFWnd's), entries 0xEB5BD8}: control 1
// (the arrow) MSGSIG 0xC: OpenDropDown; control 4 (the drop-down list) code 2 command 0x806D MSGSIG
// 0x26: OnDropDownSelect; then the end entry. The handler pointers are stored by the dynamic initializer
// 0xD6A650; the dispatcher is CObjChild::DispatchMessageToHandlers (0xB92790).
BEGIN_MSGMAP(CIFComboBox, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFComboBox::OpenDropDown)                       // 0x633590
    MSGMAP_ENTRY(0x2, 0x806D, 4, 4, MSGSIG_V_MESSAGE_HWND, CIFComboBox::OnDropDownSelect)   // 0x633840
END_MSGMAP()

namespace
{
    const int ARROW_WIDTH      = 20;   // the arrow button at the right edge
    const int LABEL_INSET      = 5;    // the label starts 5 pixels in ...
    const int LABEL_TRIM       = 10;   // ... and ends 10 pixels before the arrow
    const int DROPDOWN_TOP     = 20;   // the drop-down list starts 20 pixels below the box's top
    const int DROPDOWN_PADDING = 8;    // added to the rows' height
    const int DEFAULT_ROWS     = 5;

    const DWORD BACK_COLOR             = 0xFF000000;   // the background frame's back colour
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

    void DeleteItem(SIFComboItem* pItem)
    {
        delete pItem;   // ~CGFontTexture (0x8B3CD0) of the text, then free
    }
}

// 0x6326B0
CIFComboBox::CIFComboBox()   // : CIFStatic() (0x64D5F0)
{
    m_nVisibleRows = DEFAULT_ROWS;
    m_nSelection = -1;
    m_bReporting = 0;
    m_dwDropDownColor = DEFAULT_DROPDOWN_COLOR;
}

// 0x632EF0 (scalar deleting 0x633570, CTextBoard thunk 0x632760)
CIFComboBox::~CIFComboBox()
{
    for ( LList<SIFComboItem*>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it )
    {
        if ( *it )
            DeleteItem(*it);
    }
    m_listItems.clear();
    // m_listItems, then ~CIFStatic (0x64D690) - implicit.
}

// 0x632780
CIFComboBox* CIFComboBox::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFComboBox));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFComboBox();
}

// 0x632140
void CIFComboBox::DestroyObject(CIFComboBox* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFComboBox();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x632750)
void* CIFComboBox::GetClassMetadataAddress()
{
    return &g_CIFComboBoxRuntimeClass;
}

// slot 1 (0x632770): the dword at record+0x0C (0xEE94E4).
INT_PTR CIFComboBox::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFComboBoxRuntimeClass.pParent;
}

// slot 3 (0x632160)
void* CIFComboBox::GetSharedDispatchMetadata()
{
    return &g_CIFComboBoxMessageMap;
}

// slot 10 (0x6327F0)
char CIFComboBox::OnCreate(int /*nParam*/)
{
    RECT rc;   // {x, y, cx, cy}
    GetRect(&rc);
    rc.left = rc.right - ARROW_WIDTH;
    rc.top = 0;
    rc.right = ARROW_WIDTH;
    CIFButton* pArrow = static_cast<CIFButton*>(CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rc,
                                                                 CONTROL_ARROW, 0));
    pArrow->SetPrimaryTextureName(LString(s_szArrowTexture), 0, 0);

    GetRect(&rc);
    rc.right -= ARROW_WIDTH;
    rc.left = 0;
    rc.top = 0;
    CIFStretchWnd* pBack = static_cast<CIFStretchWnd*>(CGWnd::CreateWnd(this, &g_CIFStretchWndRuntimeClass, &rc,
                                                                        CONTROL_BACK, 0));
    pBack->LoadFrameTextures(LString(s_szFramePrefix));
    pBack->VirtualHook47(0);
    pBack->VirtualHook40();
    pBack->m_dwBackColor = BACK_COLOR;   // inlined setter 0x652DF0

    rc.left += LABEL_INSET;
    rc.right -= LABEL_TRIM;
    CIFStatic* pLabel = static_cast<CIFStatic*>(CGWnd::CreateWnd(this, &g_CIFStaticRuntimeClass, &rc,
                                                                 CONTROL_LABEL, 0));
    pLabel->SetText(L"");
    return 1;
}

// slot 13 (0x632180)
int CIFComboBox::DispatchEnabledPhases()
{
    return CIFStatic::DispatchEnabledPhases();
}

// slot 15 (0x632190)
int CIFComboBox::OnPhaseLast()
{
    return 0;   // the original is a bare `retn` (EAX undefined)
}

// secondary slot 5 (0x6321E0)
int CIFComboBox::SetLayoutValue1(int value)
{
    CTextBoard::SetLayoutValue1(value);
    CIFStatic* pLabel = static_cast<CIFStatic*>(GetChildById(CONTROL_LABEL));
    pLabel->SetLayoutValue1(value);
    pLabel->OnContentChanged();
    return 0;   // the original returns the label's slot 42 residue
}

// 0x633590
void CIFComboBox::OpenDropDown()
{
    LString strFrame(s_szFramePrefix);

    RECT rc;   // {x, y, cx, cy}: the box's place and width, under its top line, in the current process
    GetRect(&rc);
    rc.top += DROPDOWN_TOP;
    rc.bottom = 0;
    CIFPopup* pPopup = static_cast<CIFPopup*>(CGWnd::CreateWnd(g_pMainFrame->m_pProcess,
                                                               &g_CIFPopupListCtrlRuntimeClass, &rc,
                                                               CONTROL_DROPDOWN, 0));
    pPopup->AddToTopLevelList();
    pPopup->SetOwnerId(GetWindowId());
    pPopup->LoadFrameTextures(strFrame);
    pPopup->VirtualHook47(0);
    pPopup->VirtualHook40();
    pPopup->m_dwBackColor = m_dwDropDownColor;   // inlined setter 0x652DF0

    CIFListCtrl* pList = static_cast<CIFListCtrl*>(pPopup->GetChildById(CIFPopup::CONTROL_LIST));
    SIZE size;
    pPopup->GetSize(&size);
    size.cy = m_nVisibleRows * pList->GetRowHeight() + DROPDOWN_PADDING;
    pList->SetLayoutValue1(m_layoutValue1);
    pList->m_nMaxVisibleRows = m_nVisibleRows;

    // 0x6336E4..0x6337CA walks the source list backwards, inserting each row at zero.
    for ( LList<SIFComboItem*>::Type::reverse_iterator it = m_listItems.rbegin(); it != m_listItems.rend(); ++it )
    {
        LWString strText;
        (*it)->font.GetText(&strText);
        // Every entry goes in at row 0, as in the original.
        pList->AddItem(0, LWString(strText.c_str()), 0, 0);
    }

    pPopup->SetExtent(size.cx, size.cy);
}

// 0x633840
void CIFComboBox::OnDropDownSelect(const int* pInfo, const void* /*pArgument*/)
{
    s_pMessageSender = NULL;
    SetCurrentSelection(pInfo[SEL_INFO_VALUE]);
}

// 0x6321A0
int CIFComboBox::SetMaxVisibleItems(int nRows)
{
    if ( nRows < 1 )
        nRows = 1;
    m_nVisibleRows = nRows;
    return nRows;
}

// 0x633020
int CIFComboBox::SetCurrentSelection(int nIndex)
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

// 0x6333A0
int CIFComboBox::SetSelection(int nIndex)
{
    s_pMessageSender = NULL;
    CIFStatic* pLabel = static_cast<CIFStatic*>(GetChildById(CONTROL_LABEL));
    if ( nIndex >= (int)m_listItems.size() || nIndex < 0 )
    {
        pLabel->SetText(L"");
        nIndex = -1;
    }
    int nEntry = 0;
    for ( LList<SIFComboItem*>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it, ++nEntry )
    {
        if ( nEntry == nIndex )
        {
            LWString strText;
            (*it)->font.GetText(&strText);
            pLabel->SetText(strText.c_str());
            break;
        }
    }
    m_nSelection = nIndex;
    return nIndex;
}

// 0x6331D0
int CIFComboBox::InsertItem(int nIndex, const wchar_t* pszText)
{
    LList<SIFComboItem*>::Type::iterator itWhere = m_listItems.begin();
    int nEntry = 0;
    while ( itWhere != m_listItems.end() && nEntry != nIndex )
    {
        ++itWhere;
        ++nEntry;
    }

    SIFComboItem* pItem = new SIFComboItem();
    LWString strText(pszText);
    pItem->font.SetFontHandle(g_pMainFrame->GetFontHandle(0));
    pItem->font.SetText(&strText);
    m_listItems.insert(itWhere, pItem);
    return nEntry;
}

// 0x633380
int CIFComboBox::AppendItem(const wchar_t* pszText)
{
    return InsertItem((int)m_listItems.size(), pszText);
}

// 0x633860
int CIFComboBox::RemoveItem(int nIndex)
{
    int nEntry = 0;
    for ( LList<SIFComboItem*>::Type::iterator it = m_listItems.begin(); it != m_listItems.end(); ++it, ++nEntry )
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
