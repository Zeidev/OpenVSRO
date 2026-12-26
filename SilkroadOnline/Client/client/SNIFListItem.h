#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

class CNGFontTexture;
struct SNGFont;

// SNIFListItem: one row of a CNIFListCtrl (sriflib; the NIF twin of SIFListItem without the image row
// fields). No RTTI; name ours. 0x1C bytes (the list nodes are 36 bytes). The list owns the text
// (deleted with the row).
struct SNIFListItem
{
    SNIFListItem()
        : byType(0), byId(ID_GROUP_START), dw04(0), dw08(0), n0C(-1), dwData(0), dwColor(0), pFont(NULL)
    {
        pad02[0] = 0;
        pad02[1] = 0;
    }

    // 0x483130 (dwColor in ESI): give the row a heap CNGFontTexture with the window's font
    // pWindowFont, all colour slots dwColor, the style word dwStateFlags (slot 5 = all) and the
    // text strText.
    void CreateText(SNGFont* pWindowFont, DWORD dwColor, LWString strText, DWORD dwStateFlags);

    enum
    {
        ID_GROUP_START = 0xFF,
    };

    BYTE            byType;      // +0x00 0 (text; not read by the list control)
    BYTE            byId;        // +0x01 ID_GROUP_START, or the row index an append gave it
    BYTE            pad02[2];    // +0x02
    DWORD           dw04;        // +0x04 (0; not read by the list control)
    DWORD           dw08;        // +0x08 (0; not read by the list control)
    int             n0C;         // +0x0C (-1; not read by the list control)
    DWORD_PTR           dwData;      // +0x10 the caller's value of the row (GetItemData); -1 rows do not
                                 //       notify a release
    DWORD           dwColor;     // +0x14 the text colour the row was added with (0: the list's state colours)
    CNGFontTexture* pFont;       // +0x18 the laid-out text (owned)
};

C_ASSERT(sizeof(SNIFListItem) == 0x1C);
C_ASSERT(offsetof(SNIFListItem, byId)    == 0x01);
C_ASSERT(offsetof(SNIFListItem, n0C)     == 0x0C);
C_ASSERT(offsetof(SNIFListItem, dwData)  == 0x10);
C_ASSERT(offsetof(SNIFListItem, dwColor) == 0x14);
C_ASSERT(offsetof(SNIFListItem, pFont)   == 0x18);
