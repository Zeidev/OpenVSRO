#include "SIFListItem.h"
#include "CGFontTexture.h"

// 0x639000
void SIFListItem::CreateText(INT_PTR nFontHandle, DWORD dwColor, LWString strText, DWORD dwStateColor)
{
    pFont = new CGFontTexture(nFontHandle);
    pFont->SetAllColorSlots(dwColor);
    pFont->SetMaskSlot(5, dwStateColor);
    pFont->SetText(&strText);
}
