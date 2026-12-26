#include "CIFDropDownButton.h"
#include <new>                                  // placement new
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include "SGWndRuntimeClass.h"

// 0x00EE9888 (registered at 0xD6B320): "CIFDropDownButton", sizeof 0x42C, base CIFButton.
SGWndRuntimeClass g_CIFDropDownButtonRuntimeClass("CIFDropDownButton", CIFDropDownButton::CreateObject,
                                                  CIFDropDownButton::DestroyObject, &g_CIFButtonRuntimeClass,
                                                  sizeof(CIFDropDownButton), 0);

// 0x6572C0
CIFDropDownButton::CIFDropDownButton()   // : CIFButton(); the three pictures empty
{
    m_bExpanded = 0;
}

// 0x657350
CIFDropDownButton* CIFDropDownButton::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFDropDownButton));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFDropDownButton();
}

// 0x6571C0
void CIFDropDownButton::DestroyObject(CIFDropDownButton* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFDropDownButton();
        MemCacheFree(pObject);
    }
}

// slot 2 real destructor body (0x657570): the expanded picture set to "" (0x657420), the pictures
// freed, then ~CIFButton.
CIFDropDownButton::~CIFDropDownButton()
{
    SetExpandedPicture(LString(""));
}

// slot 0 (0x657320)
void* CIFDropDownButton::GetClassMetadataAddress()
{
    return &g_CIFDropDownButtonRuntimeClass;
}

// slot 1 (0x657340): the dword at record+0x0C (0x00EE9894).
INT_PTR CIFDropDownButton::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFDropDownButtonRuntimeClass.pParent;
}

// slot 17 (0x6571E0)
char CIFDropDownButton::DispatchInputTree(MSG* pMsg)
{
    RECT rcWnd;
    GetRect(&rcWnd);   // read but unused
    if ( pMsg->message == WM_LBUTTONDOWN )
    {
        m_byState |= STATE_CAPTURED | STATE_PRESSED;
        m_currentPrimaryTexture = m_pPressedTexture;
        SetCapture();
        return 1;
    }
    if ( pMsg->message != WM_LBUTTONUP )
        return 0;
    if ( !(m_byState & STATE_CAPTURED) )
        return 1;
    m_byState &= ~STATE_CAPTURED;
    if ( m_byState & STATE_PRESSED )
    {
        m_bExpanded ^= 1;
        m_byState &= ~STATE_PRESSED;
        m_currentPrimaryTexture = m_savedPrimaryTexture;
        BubbleMessage(GetControlId(), 0, NULL, NULL);
    }
    ReleaseCapture();
    return 1;
}

// CTextBoard slot 13 (0x657490)
void CIFDropDownButton::SetPrimaryTextureName(LString strName, int nOption1, int nOption2)
{
    CIFButton::SetPrimaryTextureName(strName, nOption1, nOption2);
    if ( strName.compare(0, strName.size(), m_strExpandedPicture.c_str()) != 0 )
        m_strCollapsedPicture.assign(strName, 0, LString::npos);
}

// 0x6573C0
void CIFDropDownButton::SetExpanded(BYTE bExpanded)
{
    m_bExpanded = bExpanded;
    LString strPicture;
    strPicture.assign(bExpanded ? m_strExpandedPicture : m_strCollapsedPicture, 0, LString::npos);
    SetPrimaryTextureName(strPicture, 0, 0);   // CTextBoard slot 13 (this override)
}

// 0x657420
void CIFDropDownButton::SetExpandedPicture(LString strPicture)
{
    m_strExpandedPicture.assign(strPicture, 0, LString::npos);
}
