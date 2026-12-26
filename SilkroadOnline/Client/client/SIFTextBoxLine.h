#pragma once

#include <windows.h>          // DWORD
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString

// SIFTextBoxLine: one text a CIFTextBox keeps (the element of its LList at +0x3D4, 60-byte list nodes =
// 8 link bytes + this 0x34-byte record). The box shows each record as one or more wrapped rows of its
// CIFListCtrl base; the records stay so that the rows can be rebuilt (RefreshStoredText) after the box
// changes. Copied by value (the copy constructor 0x64E8E0 is the memberwise one).
struct SIFTextBoxLine
{
    LWString strText;          // +0x00 the text (may hold line breaks: '\n', "\\n")
    DWORD_PTR    dwData;           // +0x1C the value of its rows (SIFListItem::dwData)
    DWORD    dwColor;          // +0x20 the text colour: the rows' colour slot 0 and their CreateText colour
    DWORD    dwMaskValue;      // +0x24 the state slot 5 value of the rows (CGFontTexture::SetMaskSlot 5)
    DWORD    dwHoverColor;     // +0x28 the rows' colour slot 1
    DWORD    dwSelectedColor;  // +0x2C the rows' colour slot 2
    DWORD    dw30;             // +0x30 stored, not read by the box
};

C_ASSERT(sizeof(SIFTextBoxLine) == 0x34);
C_ASSERT(offsetof(SIFTextBoxLine, dwData)          == 0x1C);
C_ASSERT(offsetof(SIFTextBoxLine, dwColor)         == 0x20);
C_ASSERT(offsetof(SIFTextBoxLine, dwMaskValue)     == 0x24);
C_ASSERT(offsetof(SIFTextBoxLine, dwHoverColor)    == 0x28);
C_ASSERT(offsetof(SIFTextBoxLine, dwSelectedColor) == 0x2C);
C_ASSERT(offsetof(SIFTextBoxLine, dw30)            == 0x30);
