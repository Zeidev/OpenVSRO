#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LString, LVector, LWString
#include "CNIFWnd.h"

struct SGWndRuntimeClass;

// CNIFEventWord (RTTI .?AVCNIFEventWord@@, sriflib): the event word bar of the "collect the letters"
// event: one cell per letter of the event word (CGlobalDataManager's event word data), each a box
// picture and a letter picture; a letter shows when its event item is in the inventory. The event items
// are coded as a WORD: the low byte the letter ('A'..'Z', '0'..'9'), the high byte its 1-based position
// in the word. The bar is shown only while it holds a letter. sizeof 0x394 (factory CreateObject
// 0x5A39B0 allocates 916 bytes). Runtime-class record 0xEE85A8 (registered at 0xD67440), base CNIFWnd.
//
// Primary vtable 0xD9108C (CNIFWnd's layout); overrides:
//   0 0x5A3890 GetClassMetadataAddress   1 0x5A38B0 GetClassMetadataValue
//   2 0x5A3990 ~CNIFEventWord            3 0x59FE00 GetSharedDispatchMetadata
// Message map 0xD90FF4: OnBindControls (0x5A3060, stored by the dynamic initializer 0xD67453).
class CNIFEventWord : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x5A3890): the CNIFEventWord runtime-class record (0xEE85A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x5A38B0): the record's +0x0C dword (0xEE85B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5A3750 (scalar deleting 0x5A3990 frees through MemCacheFree).
    virtual ~CNIFEventWord();
    // slot 3 (0x59FE00): the message map 0xD90FF4.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x5A38C0
    CNIFEventWord();

    // 0x5A39B0: factory create entry of the runtime-class record: MemCacheAlloc(0x394) + ctor; NULL
    // when the allocation fails.
    static CNIFEventWord* CreateObject();
    // 0x59FDE0 (not a function in IDA): deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFEventWord* pObject);

    // 0x5A3060 (message-map handler): the letter pictures of 'A'..'Z' and '0'..'9', then one cell per
    // letter of the event word (controls 5 / 6 are the first, the others are created 20 pixels apart),
    // the bar as wide as its cells; the letters from the inventory; centred. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

    // 0x59FE10 (also CGInterface): centre the bar horizontally on the screen (its y is kept).
    void CenterHorizontally();
    // 0x5A28A0: clear every cell, then show the box and the letter picture of each collected letter in
    // its cell; the bar shows only with a letter. 0.
    char RefreshLetterCells();
    // 0x5A2D90: collect the event item wCode (once).
    void AddLetterCode(WORD wCode);
    // 0x5A2E40: forget the collected letters, refresh.
    void ClearLetterCodes();
    // 0x5A2E90 (also CGInterface and the item packet handlers): collect the event items of the
    // inventory again, refresh.
    void RebuildFromInventory();
    // 0x5A2F10 (the item packet handlers): collect the event item named strCodeName, refresh.
    void AddLetterByCodeName(LWString strCodeName);
    // 0x5A3520: forget the event item wCode, collect the inventory again, refresh.
    void RemoveLetterCode(WORD wCode);
    // 0x5A35B0 (the item packet handlers): forget the event item named strCodeName.
    void RemoveLetterByCodeName(LWString strCodeName);

    // A cell of the bar: the box picture and the letter picture.
    struct SLetterCell
    {
        CNIFWnd* pBox;      // +0x00 control 5, then 6n+1
        CNIFWnd* pLetter;   // +0x04 control 6, then 6n+2
    };

private:
    enum { CONTROL_FIRST_BOX = 5, CONTROL_FIRST_LETTER = 6 };
    enum { CELL_SIZE = 32, CELL_GAP = 20, BAR_MARGIN = 5 };

public:
    LString                         m_strBoxTexture;     // +0x348 "icon\item\etc\event_news_box.ddj"
    LMap<char, LString>::Type       m_mapLetterTextures; // +0x364 letter -> "icon\item\etc\event_news_<letter>.ddj"
    BYTE                            m_by370;             // +0x370 ctor 0, never read
    BYTE                            abyReserved371[3];
    LVector<SLetterCell>::Type      m_vecCells;          // +0x374 the cells, in word order
    LVector<WORD>::Type             m_vecLetterCodes;    // +0x384 the collected event items

private:
    CNIFEventWord(const CNIFEventWord&);            // not defined
    CNIFEventWord& operator=(const CNIFEventWord&); // not defined
};

C_ASSERT(sizeof(CNIFEventWord::SLetterCell) == 8);
C_ASSERT(sizeof(CNIFEventWord) == 0x394);
C_ASSERT(offsetof(CNIFEventWord, m_strBoxTexture)     == 0x348);
C_ASSERT(offsetof(CNIFEventWord, m_mapLetterTextures) == 0x364);
C_ASSERT(offsetof(CNIFEventWord, m_by370)             == 0x370);
C_ASSERT(offsetof(CNIFEventWord, m_vecCells)          == 0x374);
C_ASSERT(offsetof(CNIFEventWord, m_vecLetterCodes)    == 0x384);

// 0x00EE85A8: the CNIFEventWord runtime-class record (defined in CNIFEventWord.cpp).
extern SGWndRuntimeClass g_CNIFEventWordRuntimeClass;
