#include "CIFButtonPopup.h"
#include "SGWndRuntimeClass.h"
#include "CIFButton.h"                          // g_CIFButtonRuntimeClass, SetPrimaryTextureName
#include "CTextStringManager.h"                 // g_TextStringManager
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE94B8 (registered at 0xD6A5C0): "CIFButtonPopup", sizeof 0x3B4, base CIFStatic.
SGWndRuntimeClass g_CIFButtonPopupRuntimeClass("CIFButtonPopup", CIFButtonPopup::CreateObject,
                                               CIFButtonPopup::DestroyObject, &g_CIFStaticRuntimeClass,
                                               sizeof(CIFButtonPopup), 0);

// 0x00D9A8E4: the CIFButtonPopup message map (one entry, id 100 -> OnPopupItemSelected, filled by
// the static initializer 0xD6A5D0).
BEGIN_MSGMAP(CIFButtonPopup, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFButtonPopup::OnPopupItemSelected)   // 0x6319A0
END_MSGMAP()

namespace
{
    // The picture of every popup button.
    const char s_szButtonTexture[] = "interface\\worldmap\\map\\map_return.ddj";
}

// 0x631FF0
CIFButtonPopup::CIFButtonPopup()
{
    ResetPopupButtons();
}

// 0x631EE0 (scalar deleting 0x6320A0, CTextBoard thunk 0x631FD0)
CIFButtonPopup::~CIFButtonPopup()
{
    ResetPopupButtons();
}

// 0x6320C0
CIFButtonPopup* CIFButtonPopup::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFButtonPopup));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFButtonPopup();
}

// 0x630D50
void CIFButtonPopup::DestroyObject(CIFButtonPopup* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFButtonPopup();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x631FC0)
void* CIFButtonPopup::GetClassMetadataAddress()
{
    return &g_CIFButtonPopupRuntimeClass;
}

// slot 1 (0x631FE0): the dword at record+0x0C (0xEE94C4).
INT_PTR CIFButtonPopup::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFButtonPopupRuntimeClass.pParent;
}

// slot 3 (0x630D70)
void* CIFButtonPopup::GetSharedDispatchMetadata()
{
    return &g_CIFButtonPopupMessageMap;
}

// slot 4 (0x630F30)
int CIFButtonPopup::ReturnMinusOneForArgument(void* pId)
{
    const unsigned int nId = (unsigned int)(UINT_PTR)pId;
    if ( nId < BUTTON_ID_FIRST )
        return 0;
    if ( nId > m_vecButtons.size() + BUTTON_ID_FIRST - 1 )
        return 0;
    m_nSelectedId = (int)nId;
    return BUTTON_ID_FIRST;
}

// slot 10 (0x630D80)
char CIFButtonPopup::OnCreate(int /*nParam*/)
{
    return 1;
}

// 0x631BC0
void CIFButtonPopup::ResetPopupButtons()
{
    m_nNextButtonId = BUTTON_ID_FIRST;
    m_nSelectedId = 0;
    SetRectEmpty(&m_rcContent);
    for ( unsigned int i = 0; i < m_vecButtons.size(); ++i )
        CGWnd::ScheduleWindowDelete(m_vecButtons[i]);
    m_vecButtons.clear();
    m_mapButtonValues.clear();
    SetExtentAlias(m_rcContent.right, m_rcContent.bottom);
}

// 0x631D60
void CIFButtonPopup::AddPopupButton(unsigned short nWidth, unsigned short nHeight, LWString strTextKey,
                                    DWORD dwValue)
{
    // {x, y, cx, cy}: below the buttons so far, one pixel apart.
    const RECT rcButton = { 0, m_rcContent.bottom + 1, nWidth, nHeight };
    if ( m_rcContent.right < (int)nWidth )
        m_rcContent.right = nWidth;
    m_rcContent.bottom += nHeight;

    m_mapButtonValues.insert(LMap<int, DWORD>::Type::value_type(m_nNextButtonId, dwValue));
    CIFButton* pButton = static_cast<CIFButton*>(
        CGWnd::CreateWnd(this, &g_CIFButtonRuntimeClass, &rcButton, m_nNextButtonId++, 0));
    pButton->SetPrimaryTextureName(LString(s_szButtonTexture), 0, 0);
    pButton->SetText(g_TextStringManager.GetText(strTextKey.c_str())->c_str());
    m_vecButtons.push_back(pButton);
    SetExtentAlias(m_rcContent.right, m_rcContent.bottom);
}

// 0x6319A0
int CIFButtonPopup::OnPopupItemSelected()
{
    LMap<int, DWORD>::Type::const_iterator it = m_mapButtonValues.find(m_nSelectedId);
    if ( it == m_mapButtonValues.end() )
        return 0;
    return m_pParent->SendCommandMessage(CMD_ITEM_SELECTED, (int)it->second, 0);
}
