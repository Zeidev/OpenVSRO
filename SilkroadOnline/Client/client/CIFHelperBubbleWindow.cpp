#include "CIFHelperBubbleWindow.h"
#include "CIFPML.h"
#include "CIFTextBox.h"                         // the text lines (control 10)
#include "CGFontTexture.h"                      // MeasureGlyph, the row widths
#include "CControler.h"                         // g_pControler: the cursor position
#include "CGame.h"                              // g_Game.m_settings.dwLanguage, GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new


// --- runtime-class record (built by the unported class-registration code) ---
// 0x00EEBFDC: "CIFHelperBubbleWindow", sizeof 0x7F0, base CIFStretchWnd.
SGWndRuntimeClass g_CIFHelperBubbleWindowRuntimeClass("CIFHelperBubbleWindow",
                                                      CIFHelperBubbleWindow::CreateObject,
                                                      CIFHelperBubbleWindow::DestroyObject,
                                                      &g_CIFStretchWndRuntimeClass,
                                                      sizeof(CIFHelperBubbleWindow), 0);

namespace
{
    const char* const s_szLayout = "resinfo\\ifhelpbubblewindow.txt";

    const unsigned char BUBBLE_ALPHA_CREATE = 0x80;
    const unsigned char BUBBLE_ALPHA_SHOWN  = 196;
    const DWORD         BUBBLE_BACK_COLOR   = 0xB51A2345;   // the flat background (alpha 0xB5)
    const int           ROW_HEIGHT_SINGLE   = 14;
    const int           ROW_HEIGHT_MULTI    = 18;
    const int           PML_WIDTH           = 200;
    const int           PML_WIDTH_WIDE      = 400;          // language 4
    const DWORD         LANGUAGE_WIDE_PML   = 4;

    // A line indented by spaces of the text box font until it covers nWidth pixels (plus one more
    // space), then strText.
    LWString IndentedLine(CIFTextBox* pTextBox, unsigned int nWidth, const LWString& strText)
    {
        LWString strLine(L"");
        const unsigned int nSpaceWidth = pTextBox->FontTexture().MeasureGlyph(0, L' ') >> 16;
        for ( unsigned int nCovered = 0; nCovered < nWidth; nCovered += nSpaceWidth )
            strLine.append(L" ", 1);
        strLine.append(L" ", 1);
        strLine.append(strText, 0, LWString::npos);
        return strLine;
    }
}

// 0x776930
CIFHelperBubbleWindow::CIFHelperBubbleWindow()   // : CIFStretchWnd() (0x819120)
    : m_pPml(NULL), m_nTextWidth(0), m_nTextHeight(0), m_dw7D4(0)
{
}

// 0x776980 (scalar deleting 0x776B90, CTextBoard thunk 0x776B00)
CIFHelperBubbleWindow::~CIFHelperBubbleWindow()
{
    // ~CIFStretchWnd (0x8192B0) - implicit; the children belong to the window tree.
}

// 0x776B20
CIFHelperBubbleWindow* CIFHelperBubbleWindow::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFHelperBubbleWindow));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFHelperBubbleWindow();
}

// 0x776910
void CIFHelperBubbleWindow::DestroyObject(CIFHelperBubbleWindow* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFHelperBubbleWindow();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x776970)
void* CIFHelperBubbleWindow::GetClassMetadataAddress()
{
    return &g_CIFHelperBubbleWindowRuntimeClass;
}

// slot 1 (0x776B10): the dword at record+0x0C (0xEEBFE8).
INT_PTR CIFHelperBubbleWindow::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFHelperBubbleWindowRuntimeClass.pParent;
}

// slot 10 (0x776EA0)
char CIFHelperBubbleWindow::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    SetAlpha(BUBBLE_ALPHA_CREATE);

    m_pTextBox = static_cast<CIFTextBox*>(m_resource.FindValueByKey(CONTROL_TEXT, true));
    m_pTextBox->SetRowHeight(ROW_HEIGHT_MULTI);
    m_pTextBox->SetIgnoreParentAlpha(1);
    m_pTextBox->SetTextBoxInputOption(0);
    m_pTextBox->SetTextBoxSelectionOption(1);

    m_pItemSign1 = m_resource.FindValueByKey(CONTROL_ITEM_SIGN1, true);
    m_pItemSign2 = m_resource.FindValueByKey(CONTROL_ITEM_SIGN2, true);
    m_pDiamond   = m_resource.FindValueByKey(CONTROL_DIAMOND, true);
    m_pItemSign2->SetVisible(0);
    m_pDiamond->SetVisible(0);

    SIZE sizePiece = { 8, 8 };
    SetAllCornerSizes(&sizePiece);
    SetAllEdgeSizes(&sizePiece);
    LoadSharedCornerTexture(LString("interface\\ifcommon\\com_tooltip_corner.ddj"));
    LoadSharedEdgeTexture(LString("interface\\ifcommon\\com_tooltip_edge.ddj"));
    SetCornerOrientation(0);
    SetEdgeOrientation(1);
    return 1;
}

// slot 13 (0x776BB0)
int CIFHelperBubbleWindow::DispatchEnabledPhases()
{
    CIFStretchWnd::DispatchEnabledPhases();
    if ( HitTestPoint(g_pControler->m_nMouseX, g_pControler->m_nMouseY) )
        SetVisible(0);
    DrawFlatBuffered(BUBBLE_BACK_COLOR);
    RenderAtPosition(&m_vLastScreenPos, 0xFF);
    return 0;
}

// 0x776A00
char CIFHelperBubbleWindow::ResetBubble()
{
    if ( m_pPml )
        CGWnd::DestroyWnd(m_pPml);
    m_pItemSign1->SetVisible(0);
    m_pItemSign2->SetVisible(0);
    m_pDiamond->SetVisible(0);
    m_pPml = NULL;
    return m_pTextBox->Clear();
}

// 0x7769A0
char CIFHelperBubbleWindow::SetTipText(const LWString& strText, DWORD dwData, DWORD dwColor, DWORD dwMaskValue)
{
    m_pItemSign1->SetVisible(0);
    m_pItemSign2->SetVisible(0);
    m_pDiamond->SetVisible(0);
    return m_pTextBox->SetTextColored(strText, dwData, dwColor, dwMaskValue);
}

// 0x776A60
void CIFHelperBubbleWindow::SetItemSignsVisible(unsigned char bFirst, unsigned char bSecond)
{
    if ( m_pItemSign1 && m_pItemSign2 )
    {
        m_pItemSign1->SetVisible(bFirst);
        m_pItemSign2->SetVisible(bSecond);
    }
}

// 0x776AA0
void CIFHelperBubbleWindow::SetMarksVisible(unsigned char bFirst, unsigned char bSecond, unsigned char bDiamond)
{
    if ( m_pItemSign1 && m_pItemSign2 && m_pDiamond )
    {
        m_pItemSign1->SetVisible(bFirst);
        m_pItemSign2->SetVisible(bSecond);
        m_pDiamond->SetVisible(bDiamond);
    }
}

// 0x776D20
char CIFHelperBubbleWindow::AddTextLine(const LWString& strText, DWORD dwData, DWORD dwColor, char bItemSign,
                                        DWORD dwMaskValue)
{
    if ( !bItemSign )
        return m_pTextBox->AddTextW(strText, dwData, dwColor, dwColor, dwColor, 0, dwMaskValue);

    m_pItemSign1->SetVisible(1);
    m_pDiamond->SetVisible(0);
    SIZE sizeSign;
    m_pItemSign1->GetSize(&sizeSign);
    LWString strLine = IndentedLine(m_pTextBox, (unsigned int)sizeSign.cx, strText);
    return m_pTextBox->AddTextW(strLine, dwData, dwColor, dwColor, dwColor, 0, dwMaskValue);
}

// 0x7771E0
char CIFHelperBubbleWindow::AddDiamondTextLine(const LWString& strText, DWORD dwData, DWORD dwColor, char bDiamond,
                                               DWORD dwMaskValue)
{
    if ( !bDiamond )
        return m_pTextBox->AddTextW(strText, dwData, dwColor, dwColor, dwColor, 0, dwMaskValue);

    m_pDiamond->m_textureFactorColor = dwColor;
    m_pDiamond->SetVisible(1);
    SIZE sizeDiamond;
    m_pDiamond->GetSize(&sizeDiamond);
    LWString strLine = IndentedLine(m_pTextBox, (unsigned int)sizeDiamond.cx, strText);
    ResizeToText();
    // The diamond goes to the height of the line about to be added.
    m_nDiamondOffsetY = m_pTextBox->GetContentExtent() * m_pTextBox->GetRowHeight();
    return m_pTextBox->AddTextW(strLine, dwData, dwColor, dwColor, dwColor, 0, dwMaskValue);
}

// 0x777390
char CIFHelperBubbleWindow::SetPmlText(const LWString& strText)
{
    if ( m_pPml )
        CGWnd::DestroyWnd(m_pPml);
    m_pPml = NULL;

    RECT rcPml = { 0, 0, PML_WIDTH, 0 };
    if ( g_Game.m_settings.dwLanguage == LANGUAGE_WIDE_PML )
        rcPml.right = PML_WIDTH_WIDE;
    m_pPml = static_cast<CIFWnd*>(CGWnd::CreateWnd(this, &g_CIFPMLRuntimeClass, &rcPml, CONTROL_PML, 0));

    // Below the text lines.
    const int nLinesHeight = m_pTextBox->GetContentExtent() * m_pTextBox->GetRowHeight();
    POINT pos;
    m_pPml->GetPosition(&pos);
    m_pPml->MoveTo(pos.x, pos.y + nLinesHeight);
    m_pPml->SetLayoutValue1(0);
    m_pPml->SetLayoutValue2(0);
    m_pPml->SetText(strText.c_str());
    static_cast<CIFPML*>(m_pPml)->FitToText();

    // Blank lines covering the PML text's height.
    SIZE sizePml;
    m_pPml->GetSize(&sizePml);
    int nBlankLines = (sizePml.cy - 1 + m_pTextBox->GetRowHeight()) / m_pTextBox->GetRowHeight();
    if ( nBlankLines > 0 )
    {
        LWString strBlank(L" ");
        do
        {
            AddTextLine(strBlank, 0, 0, 0, 1);
            --nBlankLines;
        }
        while ( nBlankLines );
    }
    ResizeToText();
    return 1;
}

// 0x777020
void CIFHelperBubbleWindow::ResizeToText()
{
    m_nTextWidth = 0;
    int nLines = 0;
    LList<SIFListItem>::Type* pRows = m_pTextBox->GetItems();
    for ( LList<SIFListItem>::Type::iterator it = pRows->begin(); it != pRows->end(); ++it, ++nLines )
    {
        const int nWidth = it->pFont->GetTextWidth();
        if ( nWidth > m_nTextWidth )
            m_nTextWidth = nWidth;
    }
    if ( m_pPml )
    {
        SIZE sizePml;
        m_pPml->GetSize(&sizePml);
        if ( m_nTextWidth <= sizePml.cx )
            m_nTextWidth = sizePml.cx;
    }

    m_pTextBox->SetRowHeight(nLines == 1 ? ROW_HEIGHT_SINGLE : ROW_HEIGHT_MULTI);
    m_nTextHeight = nLines * m_pTextBox->GetRowHeight();

    RECT rcText, rcBubble;
    m_pTextBox->GetRect(&rcText);   // read but unused
    GetRect(&rcBubble);             // read but unused
    POINT pos;
    GetPosition(&pos);

    // The original scales the height by 100.0 / 100.0 (dbl_E1B7D8) on the FPU.
    const int nBoxHeight = (int)((double)(nLines * m_pTextBox->GetRowHeight()) / 100.0 * 100.0);
    m_pTextBox->SetExtentAlias(m_nTextWidth, nBoxHeight);
    SetExtentAlias(m_nTextWidth, m_nTextHeight);
    SetStretchSize(m_nTextWidth, m_nTextHeight);

    m_pItemSign1->MoveToAlias(pos.x, pos.y);
    m_pDiamond->MoveTo(pos.x, pos.y + m_nDiamondOffsetY);
    m_nDiamondOffsetY = 0;
}

// 0x776C00
void CIFHelperBubbleWindow::PositionNear(const RECT* pTarget, DWORD dwAnchor)
{
    // pTarget is {x, y, cx, cy} (CGWnd::GetRect).
    int x, y;
    if ( dwAnchor == ANCHOR_ABOVE )
    {
        SetAlpha(BUBBLE_ALPHA_SHOWN);
        x = pTarget->left;
        y = pTarget->top - 40;
    }
    else
    {
        SetAlpha(BUBBLE_ALPHA_SHOWN);
        if ( m_nTextWidth + pTarget->right + pTarget->left + 20 <= GetCurrentDisplayConfig()->nScreenWidth )
            x = pTarget->left + pTarget->right + 8;
        else
            x = pTarget->left - m_nTextWidth - 8;
        y = pTarget->top + 8;
        if ( y + m_nTextHeight >= GetCurrentDisplayConfig()->nScreenHeight - 15 )
            y = GetCurrentDisplayConfig()->nScreenHeight - m_nTextHeight - 15;
    }
    MoveTo(x, y);

    D3DXVECTOR3 vCenter((float)(x + m_nTextWidth / 2), (float)(y + m_nTextHeight / 2), 1.0f);
    SetCenteredPosition(&vCenter);
    m_vLastScreenPos = vCenter;
}
