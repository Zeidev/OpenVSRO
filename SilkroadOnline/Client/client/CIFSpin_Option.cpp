#include "CIFSpin_Option.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0xEEB118 (registered at 0xD6E310): "CIFSpin_Option", sizeof 0x3AC, base CIFStatic.
SGWndRuntimeClass g_CIFSpin_OptionRuntimeClass("CIFSpin_Option", CIFSpin_Option::CreateObject, CIFSpin_Option::DestroyObject,
                                   &g_CIFStaticRuntimeClass, sizeof(CIFSpin_Option), 0);

// 0xDAC268: the CIFSpin_Option message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFSpin_Option, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 1, 1, MSGSIG_V, CIFSpin_Option::OnClickPrev)   // 0x6F4EF0
    MSGMAP_ENTRY(0x1, 0x0, 2, 2, MSGSIG_V, CIFSpin_Option::OnClickNext)   // 0x6F4F30
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifspin_option.txt";
    const int WIDE_WIDTH        = 176;
    const int NARROW_WIDTH      = 156;
    const int BAR_HEIGHT        = 24;
    const int WIDE_NEXT_X       = 154;
    const int NARROW_NEXT_X     = 133;
    const int BAR_TEXT_LEFT     = 25;
    const int BAR_TEXT_MARGIN_X = 50;
    const int BAR_TEXT_MARGIN_Y = 2;
}

// 0x6F4A80
CIFSpin_Option::CIFSpin_Option()   // : CIFStatic() (0x64D5F0)
{
    m_nFirst        = 0;
    m_nCount        = 0;
    m_nCurrent      = 0;
    m_dwReserved380 = 0;
}

// 0x6F49E0: ~CIFStatic (0x64D690).
CIFSpin_Option::~CIFSpin_Option()
{
}

// 0x6F4D80
CIFSpin_Option* CIFSpin_Option::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFSpin_Option));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFSpin_Option();
}

// 0x6F4870
void CIFSpin_Option::DestroyObject(CIFSpin_Option* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFSpin_Option();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6F4A20)
void* CIFSpin_Option::GetClassMetadataAddress()
{
    return &g_CIFSpin_OptionRuntimeClass;
}

// slot 1 (0x6F4A40): the dword at record+0x0C.
INT_PTR CIFSpin_Option::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFSpin_OptionRuntimeClass.pParent;
}

// slot 3 (0x6F4890)
void* CIFSpin_Option::GetSharedDispatchMetadata()
{
    return &g_CIFSpin_OptionMessageMap;
}

// slot 10 (0x6F4DF0)
char CIFSpin_Option::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pBar        = m_resource.FindValueByKey(CONTROL_BAR, true);
    m_pPrevButton = m_resource.FindValueByKey(CONTROL_PREV, true);
    m_pNextButton = m_resource.FindValueByKey(CONTROL_NEXT, true);
    SetStyle(STYLE_WIDE);
    return 1;
}

// slot 11 (0x6F49D0)
char CIFSpin_Option::OnDestroy()
{
    m_listEntries.clear();
    return 1;
}

// slot 17 (0x6F48A0)
char CIFSpin_Option::DispatchInputTree(MSG* /*pMsg*/)
{
    return 1;
}

// 0x6F4B30
void CIFSpin_Option::SetStyle(int nStyle)
{
    m_nStyle = nStyle;
    RECT rcWindow;   // {x, y, cx, cy}
    if ( nStyle == STYLE_WIDE )
    {
        SetPrimaryTextureName(LString("interface\\option\\opt_selectbar_1.ddj"), 0, 0);
        SetExtentAlias(WIDE_WIDTH, BAR_HEIGHT);
        GetRect(&rcWindow);
        m_pNextButton->MoveTo(rcWindow.left + WIDE_NEXT_X, rcWindow.top + 1);
    }
    else if ( nStyle == STYLE_NARROW )
    {
        SetPrimaryTextureName(LString("interface\\option\\opt_selectbar_2.ddj"), 0, 0);
        SetExtentAlias(NARROW_WIDTH, BAR_HEIGHT);
        GetRect(&rcWindow);
        m_pNextButton->MoveTo(rcWindow.left + NARROW_NEXT_X, rcWindow.top + 1);
    }
    else
    {
        // Another style takes the window's rectangle as well (the original places the bar from an unset
        // stack rectangle).
        GetRect(&rcWindow);
    }
    m_pBar->MoveTo(rcWindow.left + BAR_TEXT_LEFT, rcWindow.top + 1);
    m_pBar->SetExtentAlias(rcWindow.right - BAR_TEXT_MARGIN_X, rcWindow.bottom - BAR_TEXT_MARGIN_Y);
    m_pBar->SetVisible(1);
}

// 0x6F4E80
void CIFSpin_Option::RefreshText()
{
    int nIndex = 0;
    for ( LList<LWString>::Type::iterator it = m_listEntries.begin(); it != m_listEntries.end(); ++it, ++nIndex )
    {
        if ( nIndex == m_nCurrent )
        {
            SetText(it->c_str());
            return;
        }
    }
}

// 0x6F4EF0 (control 1)
void CIFSpin_Option::OnClickPrev()
{
    if ( m_nCurrent <= m_nFirst )
        return;
    --m_nCurrent;
    RefreshText();
    CGWnd::s_pMessageSender = NULL;
    BubbleMessageToParent(GetControlId(), 0, NULL, NULL);
}

// 0x6F4F30 (control 2)
void CIFSpin_Option::OnClickNext()
{
    if ( m_nCurrent >= m_nCount - 1 )
        return;
    ++m_nCurrent;
    RefreshText();
    CGWnd::s_pMessageSender = NULL;
    BubbleMessageToParent(GetControlId(), 0, NULL, NULL);
}
