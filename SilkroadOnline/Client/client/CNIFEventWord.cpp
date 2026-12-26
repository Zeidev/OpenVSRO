#include "CNIFEventWord.h"
#include "CIFMainPopup.h"
#include "CIFInventory.h"
#include "CNIFStatic.h"                         // g_CNIFStaticRuntimeClass
#include "CGInterface.h"                        // g_pCGInterface
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CSOItem.h"
#include "Data/CItemData.h"                     // SItemRecord
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // sprintf_s
#include <new>                                  // placement new

// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EE85A8: "CNIFEventWord", sizeof 0x394, base CNIFWnd (registered at 0xD67440).
SGWndRuntimeClass g_CNIFEventWordRuntimeClass("CNIFEventWord", CNIFEventWord::CreateObject,
                                              CNIFEventWord::DestroyObject, &g_CNIFWndRuntimeClass,
                                              sizeof(CNIFEventWord), 0);

// 0xD90FF4: the CNIFEventWord message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CNIFEventWord, CNIFWnd)
    MSGMAP_ENTRY(0x8065, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CNIFEventWord::OnBindControls)   // 0x5A3060
END_MSGMAP()

// --- unported callees ---

// The inventory panel of the main popup.
class CIFMainPopup;

namespace
{
    const char kBoxTexture[]      = "icon\\item\\etc\\event_news_box.ddj";
    const char kLetterTextureFormat[] = "icon\\item\\etc\\event_news_%c.ddj";

    BYTE LetterOf(WORD wCode)   { return (BYTE)(wCode & 0xFF); }
    BYTE PositionOf(WORD wCode) { return (BYTE)(wCode >> 8); }   // 1-based
}

// 0x5A38C0
CNIFEventWord::CNIFEventWord()   // : CNIFWnd() (0x46C3D0)
    : m_by370(0)
{
}

// 0x5A3750: the members free themselves; then ~CNIFWnd (0x46C690).
CNIFEventWord::~CNIFEventWord()
{
}

// 0x5A39B0
CNIFEventWord* CNIFEventWord::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CNIFEventWord));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CNIFEventWord();
}

// 0x59FDE0
void CNIFEventWord::DestroyObject(CNIFEventWord* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CNIFEventWord();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x5A3890)
void* CNIFEventWord::GetClassMetadataAddress()
{
    return &g_CNIFEventWordRuntimeClass;
}

// slot 1 (0x5A38B0): the dword at record+0x0C (0xEE85B4).
INT_PTR CNIFEventWord::GetClassMetadataValue()
{
    return (INT_PTR)g_CNIFEventWordRuntimeClass.pParent;
}

// slot 3 (0x59FE00)
void* CNIFEventWord::GetSharedDispatchMetadata()
{
    return &g_CNIFEventWordMessageMap;
}

// 0x59FE10
void CNIFEventWord::CenterHorizontally()
{
    const int nScreenWidth = GetCurrentDisplayConfig()->nScreenWidth;
    POINT pt;
    GetPosition(&pt);
    SIZE size;
    GetSize(&size);
    MoveToAlias(nScreenWidth / 2 - size.cx / 2, pt.y);   // slot 39
}

// 0x5A28A0
char CNIFEventWord::RefreshLetterCells()
{
    for ( size_t i = 0; i < m_vecCells.size(); ++i )
    {
        m_vecCells[i].pBox->SetPrimaryTextureName(LString(""), 0, 0);
        m_vecCells[i].pLetter->SetPrimaryTextureName(LString(""), 0, 0);
    }
    BYTE bShow = 0;
    if ( !m_vecLetterCodes.empty() )
    {
        for ( size_t i = 0; i < m_vecLetterCodes.size(); ++i )
        {
            const WORD wCode = m_vecLetterCodes[i];
            const SLetterCell& cell = m_vecCells.at(PositionOf(wCode) - 1);
            // The original's checked iterator asserts that the letter has a picture.
            const LString strLetterTexture = m_mapLetterTextures.find((char)LetterOf(wCode))->second;
            cell.pBox->SetPrimaryTextureName(m_strBoxTexture, 0, 0);
            cell.pLetter->SetPrimaryTextureName(strLetterTexture, 0, 0);
        }
        bShow = 1;
    }
    SetVisible(bShow);
    return 0;
}

// 0x5A2D90
void CNIFEventWord::AddLetterCode(WORD wCode)
{
    for ( size_t i = 0; i < m_vecLetterCodes.size(); ++i )
    {
        if ( m_vecLetterCodes[i] == wCode )
            return;
    }
    m_vecLetterCodes.push_back(wCode);
}

// 0x5A2E40
void CNIFEventWord::ClearLetterCodes()
{
    m_vecLetterCodes.clear();
    RefreshLetterCells();
}

// 0x5A2E90
void CNIFEventWord::RebuildFromInventory()
{
    CIFInventory* pInventory = g_pCGInterface->GetMainPopup()->GetInventory();
    const int nSlotCount = pInventory->GetItemListSize();
    ClearLetterCodes();
    for ( int nSlot = 0; nSlot < nSlotCount; ++nSlot )
    {
        CSOItem* pItem = pInventory->GetItemAt(nSlot);
        if ( !pItem || !pItem->m_bValid )
            continue;
        const WORD wCode = g_GlobalDataManager.FindEventWordCode(&pItem->GetRefObjData()->strCodeName);
        if ( wCode )
            AddLetterCode(wCode);
    }
    RefreshLetterCells();
}

// 0x5A2F10
void CNIFEventWord::AddLetterByCodeName(LWString strCodeName)
{
    const WORD wCode = g_GlobalDataManager.FindEventWordCode(&strCodeName);
    if ( wCode )
    {
        AddLetterCode(wCode);
        RefreshLetterCells();
    }
}

// 0x5A3060
int CNIFEventWord::OnBindControls(const int* /*pInfo*/, const void* /*pArgument*/)
{
    m_bConsumeMouse = 0;
    m_strBoxTexture = kBoxTexture;
    char szPath[260];
    for ( char chLetter = 'A'; chLetter <= 'Z'; ++chLetter )
    {
        sprintf_s(szPath, 256, kLetterTextureFormat, chLetter - 'A' + 'a');
        m_mapLetterTextures.insert(LMap<char, LString>::Type::value_type(chLetter, LString(szPath)));
    }
    for ( char chDigit = '0'; chDigit <= '9'; ++chDigit )
    {
        sprintf_s(szPath, 256, kLetterTextureFormat, chDigit);
        m_mapLetterTextures.insert(LMap<char, LString>::Type::value_type(chDigit, LString(szPath)));
    }

    const BYTE byLength = g_GlobalDataManager.GetEventWordCount();
    if ( !byLength )
        return 0;

    SLetterCell cell;
    cell.pBox    = static_cast<CNIFWnd*>(FindChildById(CONTROL_FIRST_BOX));
    cell.pLetter = static_cast<CNIFWnd*>(FindChildById(CONTROL_FIRST_LETTER));
    m_vecCells.push_back(cell);
    // Each further cell is placed CELL_GAP pixels right of the previous cell's letter picture.
    for ( BYTE byCell = 0; byCell < byLength - 1; ++byCell )
    {
        RECT rcCell = { 0, 0, CELL_SIZE, CELL_SIZE };
        cell.pBox    = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcCell, 6 * byCell + 1, 0));
        cell.pLetter = static_cast<CNIFWnd*>(CGWnd::CreateWnd(this, &g_CNIFStaticRuntimeClass, &rcCell, 6 * byCell + 2, 0));
        CNIFWnd* pPrevious = m_vecCells.at(byCell).pLetter;
        POINT ptPrevious;
        pPrevious->GetPosition(&ptPrevious);
        SIZE sizePrevious;
        pPrevious->GetSize(&sizePrevious);
        const int x = ptPrevious.x + sizePrevious.cx + CELL_GAP;
        cell.pBox->MoveToAlias(x, ptPrevious.y);
        cell.pLetter->MoveToAlias(x, ptPrevious.y);
        m_vecCells.push_back(cell);
    }

    // The bar reaches BAR_MARGIN pixels past the last letter picture.
    CNIFWnd* pLast = m_vecCells.at(byLength - 1).pLetter;
    POINT ptLast;
    pLast->GetPosition(&ptLast);
    SIZE sizeBar;
    GetSize(&sizeBar);
    POINT ptBar;
    GetPosition(&ptBar);
    SIZE sizeLast;
    pLast->GetSize(&sizeLast);
    SetExtentAlias(ptLast.x - ptBar.x + sizeLast.cx + BAR_MARGIN, sizeBar.cy);
    RebuildFromInventory();
    RefreshLetterCells();
    CenterHorizontally();
    return 0;
}

// 0x5A3520
void CNIFEventWord::RemoveLetterCode(WORD wCode)
{
    for ( LVector<WORD>::Type::iterator it = m_vecLetterCodes.begin(); it != m_vecLetterCodes.end(); ++it )
    {
        if ( *it == wCode )
        {
            m_vecLetterCodes.erase(it);
            break;
        }
    }
    RebuildFromInventory();
    RefreshLetterCells();
}

// 0x5A35B0
void CNIFEventWord::RemoveLetterByCodeName(LWString strCodeName)
{
    const WORD wCode = g_GlobalDataManager.FindEventWordCode(&strCodeName);
    if ( wCode )
        RemoveLetterCode(wCode);
}
