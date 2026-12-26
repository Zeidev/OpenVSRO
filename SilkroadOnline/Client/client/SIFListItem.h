#pragma once

#include <windows.h>          // BYTE, DWORD
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString / LWString

class CGFontTexture;
class CIFWnd;

// SIFListItem: one row of a CIFListCtrl (the element of its LList at +0x3B4, 68-byte list nodes =
// 8 link bytes + this 60-byte record). A text row owns a heap CGFontTexture with its laid-out text;
// an image row (byType 1) shows a child window instead. Rows whose byId is 0xFF start a group: the
// state of a group (hover / selected) is drawn on its first row and on every row after it up to the
// next group start (CIFListCtrl::SetItemGroupState). The record is copied by value (operator= 0x639360,
// copy constructor 0x6391A0, both memberwise) and destroyed by 0x561DE0 (only the string). Neither the copy nor the destructor
// releases pFont / pWnd: the list control does (DeleteItem / DeleteAllItems).
struct SIFListItem
{
    // 0x561DB0: an empty text row (byId is left unset).
    SIFListItem()
        : byType(TYPE_TEXT), dw04(0), dw08(0), n0C(-1), dwData(0), dwColor(0), pFont(NULL), pWnd(NULL)
    {
    }

    // 0x639000: give the row a heap CGFontTexture with the font nFontHandle, all colour slots
    // dwColor, the state slot 5 colour dwStateColor and the text strText.
    void CreateText(INT_PTR nFontHandle, DWORD dwColor, LWString strText, DWORD dwStateColor);

    enum
    {
        TYPE_TEXT  = 0,
        TYPE_IMAGE = 1,      // pWnd shows the row
        ID_GROUP_START = 0xFF,
    };

    BYTE           byType;      // +0x00 TYPE_TEXT / TYPE_IMAGE
    BYTE           byId;        // +0x01 ID_GROUP_START, or a caller-provided continuation marker
    BYTE           pad02[2];    // +0x02
    DWORD          dw04;        // +0x04 (0; not read by the list control)
    DWORD          dw08;        // +0x08 (0; not read by the list control)
    int            n0C;         // +0x0C (-1; not read by the list control)
    DWORD_PTR          dwData;      // +0x10 the caller's value of the row (GetItemData)
    DWORD          dwColor;     // +0x14 the text colour the row was added with (0: the list's state colours)
    CGFontTexture* pFont;       // +0x18 the laid-out text (owned)
    CIFWnd*        pWnd;        // +0x1C the image window of a TYPE_IMAGE row (owned)
    LString        strImage;    // +0x20 texture name of an image row
};

C_ASSERT(sizeof(SIFListItem) == 0x3C);
C_ASSERT(offsetof(SIFListItem, byId)     == 0x01);
C_ASSERT(offsetof(SIFListItem, n0C)      == 0x0C);
C_ASSERT(offsetof(SIFListItem, dwData)   == 0x10);
C_ASSERT(offsetof(SIFListItem, dwColor)  == 0x14);
C_ASSERT(offsetof(SIFListItem, pFont)    == 0x18);
C_ASSERT(offsetof(SIFListItem, pWnd)     == 0x1C);
C_ASSERT(offsetof(SIFListItem, strImage) == 0x20);
