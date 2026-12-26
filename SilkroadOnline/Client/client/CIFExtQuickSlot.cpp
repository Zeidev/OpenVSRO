#include "CIFExtQuickSlot.h"
#include "CIFExtQuickSlotSlot.h"
#include "CIFExtQuickSlotOption.h"
#include "CIFSlotWithHelp.h"
#include "CNIFUnderMenuBar.h"                   // GetSlot: the linked quick slots
#include "CGInterface.h"                        // g_pCGInterface
#include "CGFXMainFrame.h"                      // g_pMainFrame (the program directory)
#include "SDisplayConfig.h"
#include "CGame.h"                              // GetCurrentDisplayConfig
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // sprintf_s, fopen_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9A28 (registered at 0xD6B950): "CIFExtQuickSlot", sizeof 0x378, base CIFWnd.
SGWndRuntimeClass g_CIFExtQuickSlotRuntimeClass("CIFExtQuickSlot", CIFExtQuickSlot::CreateObject,
                                                CIFExtQuickSlot::DestroyObject, &g_CIFWndRuntimeClass,
                                                sizeof(CIFExtQuickSlot), 0);

// 0x00DA0410: the CIFExtQuickSlot message map (the option button -> ToggleOptions, the expand button
// -> ToggleExpanded; registered by the dynamic initializers 0xD6B960 / 0xD6B985).
BEGIN_MSGMAP(CIFExtQuickSlot, CIFWnd)
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFExtQuickSlot::ToggleOptions)                     // 0x65EEA0
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFExtQuickSlot::SelectHorizontalLayout)            // 0x65F700
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFExtQuickSlot::SelectVerticalLayout)              // 0x65F710
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFExtQuickSlot::ToggleExpanded)                    // 0x65EED0
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifextquickslot.txt";
    const char* const s_szOptionsPath   = "%s\\Setting\\SRExtQSOption.dat";
    const char* const s_szOptionSection = "Option";
    const char* const s_aszLayoutSection[] = { "Type1", "Type2", "Type3", "Type4" };

    const char* const s_szHOpenButton   = "interface\\quick_slot\\qsl_hopen_button.ddj";
    const char* const s_szHCloseButton  = "interface\\quick_slot\\qsl_hclose_button.ddj";
    const char* const s_szVOpenButton   = "interface\\quick_slot\\qsl_vopen_button.ddj";
    const char* const s_szVCloseButton  = "interface\\quick_slot\\qsl_vclose_button.ddj";

    const int   OPTIONS_VERSION         = 1;

    const int   CONTROL_OPTION_PANEL    = 5;     // CIFExtQuickSlotOption
    const int   CONTROL_BACKGROUND      = 10;    // the frame (its size is the bar's)
    const int   CONTROL_FRAME_LAST      = 14;    // the frame parts 10..14; 14 is the expand button
    const int   CONTROL_EXPAND_BUTTON   = 14;
    const int   CONTROL_EXPANDED_PART   = 20;
    const int   CONTROL_CELL_FRAME      = 30;    // the cell frames 30..39
    const int   CONTROL_CELL            = 100;   // the cells 100..109 (CIFExtQuickSlotSlot)
    const int   CELL_COUNT              = 10;
    const int   CELLS_PER_ROW           = 5;
    const int   FIRST_LINKED_QUICKSLOT  = 41;    // the under menu bar's quick slots 41..50

    const int   CELL_PITCH              = 36;    // the cell spacing in a row / column
    const BYTE  ALPHA_TRANSPARENT       = 110;
    const BYTE  ALPHA_OPAQUE            = 0xFF;
}

// 0x65E870
CIFExtQuickSlot::CIFExtQuickSlot()   // : CIFWnd() (0x654520)
{
    m_bVertical     = 0;
    m_bTwoRows      = 0;
    m_bTransparent  = 0;
    m_bSlotsLocked  = 0;
    m_bWindowLocked = 0;
    m_pUnderMenuBar = NULL;
    m_bExpanded     = 1;
    m_byLayout      = LAYOUT_NONE;
}

// 0x65EAD0 (scalar deleting 0x65EAF0)
CIFExtQuickSlot::~CIFExtQuickSlot()
{
    SaveOptions();
    // ~CIFWnd (0x653720) - implicit.
}

// 0x65E940
CIFExtQuickSlot* CIFExtQuickSlot::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFExtQuickSlot));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFExtQuickSlot();
}

// 0x65E840
void CIFExtQuickSlot::DestroyObject(CIFExtQuickSlot* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFExtQuickSlot();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x65E8C0)
void* CIFExtQuickSlot::GetClassMetadataAddress()
{
    return &g_CIFExtQuickSlotRuntimeClass;
}

// slot 1 (0x65E930): the dword at record+0x0C (0xEE9A34).
INT_PTR CIFExtQuickSlot::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFExtQuickSlotRuntimeClass.pParent;
}

// slot 3 (0x65E860)
void* CIFExtQuickSlot::GetSharedDispatchMetadata()
{
    return &g_CIFExtQuickSlotMessageMap;
}

// 0x65E9B0
void CIFExtQuickSlot::SaveOptions()
{
    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), s_szOptionsPath, g_pMainFrame->m_szProgramDir);
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "wb+");
    if ( !pFile )
        return;
    const int nVersion = OPTIONS_VERSION;
    fwrite(&nVersion, sizeof(nVersion), 1, pFile);
    fwrite(&m_bExpanded, 1, 1, pFile);
    fwrite(&m_bVertical, 1, 1, pFile);
    fwrite(&m_bTwoRows, 1, 1, pFile);
    fwrite(&m_bTransparent, 1, 1, pFile);
    fwrite(&m_bSlotsLocked, 1, 1, pFile);
    fwrite(&m_bWindowLocked, 1, 1, pFile);
    fclose(pFile);
}

// 0x65EB10
void CIFExtQuickSlot::ShowOptions(BYTE bShow)
{
    CIFWnd* pPanel = m_resource.FindValueByKey(CONTROL_OPTION_PANEL, true);
    if ( !bShow )
    {
        if ( pPanel )
        {
            g_pCGInterface->OnWndToggled(pPanel);
            m_resource.DestroyControlsFromLayout(LString(s_szOptionSection));
        }
        return;
    }
    if ( pPanel )
        return;

    m_resource.CreateControlsFromLayout(LString(s_szOptionSection), this);
    CIFExtQuickSlotOption* pOption =
        static_cast<CIFExtQuickSlotOption*>(m_resource.FindValueByKey(CONTROL_OPTION_PANEL, true));
    pOption->SetOptionChecks(m_bTransparent, m_bSlotsLocked, m_bWindowLocked, m_bTwoRows);
    pOption->AddToTopLevelList();
    g_pCGInterface->OnWndToggled(pOption);

    // Beside the bar, on the side with more room: left / right of a vertical bar, above / below a
    // horizontal one. GetRect gives {x, y, cx, cy}.
    RECT rc;
    GetRect(&rc);
    SIZE size;
    if ( m_bVertical )
    {
        if ( rc.left >= GetCurrentDisplayConfig()->nScreenWidth >> 1 )
        {
            pOption->GetSize(&size);
            pOption->MoveTo(rc.left - size.cx, rc.top);
        }
        else
        {
            pOption->MoveTo(rc.left + rc.right, rc.top);
        }
    }
    else if ( rc.top >= GetCurrentDisplayConfig()->nScreenHeight >> 1 )
    {
        pOption->GetSize(&size);
        pOption->MoveTo(rc.left, rc.top - size.cy);
    }
    else
    {
        pOption->MoveTo(rc.left, rc.top + rc.bottom);
    }
}

// 0x65ECD0
void CIFExtQuickSlot::SetExpanded(BYTE bExpanded)
{
    m_bExpanded = bExpanded;
    if ( m_byLayout == LAYOUT_HORIZONTAL || m_byLayout == LAYOUT_HORIZONTAL_TWO_ROWS )
    {
        m_resource.FindValueByKey(CONTROL_EXPAND_BUTTON, true)->SetPrimaryTextureName(
            LString(bExpanded ? s_szHCloseButton : s_szHOpenButton), 0, 0);
    }
    else if ( m_byLayout == LAYOUT_VERTICAL || m_byLayout == LAYOUT_VERTICAL_TWO_ROWS )
    {
        m_resource.FindValueByKey(CONTROL_EXPAND_BUTTON, true)->SetPrimaryTextureName(
            LString(bExpanded ? s_szVCloseButton : s_szVOpenButton), 0, 0);
    }

    if ( m_byLayout == LAYOUT_HORIZONTAL || m_byLayout == LAYOUT_VERTICAL )
    {
        for ( int nCell = 0; nCell < CELL_COUNT; ++nCell )
        {
            m_resource.FindValueByKey(CONTROL_CELL + nCell, true)->SetVisible(m_bExpanded);
            m_resource.FindValueByKey(CONTROL_CELL_FRAME + nCell, true)->SetVisible(m_bExpanded);
        }
    }
    else if ( m_byLayout == LAYOUT_HORIZONTAL_TWO_ROWS || m_byLayout == LAYOUT_VERTICAL_TWO_ROWS )
    {
        for ( int nCell = 0; nCell < CELL_COUNT; ++nCell )
        {
            m_resource.FindValueByKey(CONTROL_CELL + nCell, true)->SetVisible(m_bExpanded);
            if ( nCell < CELLS_PER_ROW )
                m_resource.FindValueByKey(CONTROL_CELL_FRAME + nCell, true)->SetVisible(m_bExpanded);
        }
    }
    m_resource.FindValueByKey(CONTROL_EXPANDED_PART, true)->SetVisible(m_bExpanded);
}

// 0x65EEA0 (message-map handler)
void CIFExtQuickSlot::ToggleOptions()
{
    ShowOptions(m_resource.FindValueByKey(CONTROL_OPTION_PANEL, true) ? 0 : 1);
}

// 0x65EED0 (message-map handler)
void CIFExtQuickSlot::ToggleExpanded()
{
    SetExpanded(m_bExpanded == 0);
}

// 0x65EEF0
void CIFExtQuickSlot::ClearLinkedSlotTextures()
{
    for ( int nCell = 0; nCell < CELL_COUNT; ++nCell )
    {
        CIFExtQuickSlotSlot* pCell =
            static_cast<CIFExtQuickSlotSlot*>(m_resource.FindValueByKey(CONTROL_CELL + nCell, true));
        pCell->GetLinkedSlot()->SetSlotObject(NULL);
        pCell->GetLinkedSlot()->SetPrimaryTextureName(LString(""), 0, 0);
    }
}

// 0x65EF70
void CIFExtQuickSlot::RebuildSlotLayout()
{
    // The layout the options ask for (anything but 0 / 1 in the flags falls back to the first).
    BYTE byLayout = LAYOUT_HORIZONTAL;
    if ( !m_bVertical )
    {
        if ( m_bTwoRows == 1 )
            byLayout = LAYOUT_HORIZONTAL_TWO_ROWS;
    }
    else if ( m_bVertical == 1 )
    {
        if ( !m_bTwoRows )
            byLayout = LAYOUT_VERTICAL;
        else if ( m_bTwoRows == 1 )
            byLayout = LAYOUT_VERTICAL_TWO_ROWS;
    }

    if ( byLayout == m_byLayout )
    {
        for ( int nCell = 0; nCell < CELL_COUNT; ++nCell )
            static_cast<CIFExtQuickSlotSlot*>(m_resource.FindValueByKey(CONTROL_CELL + nCell, true))
                ->SetLinkedSlot(m_pUnderMenuBar->GetSlot(FIRST_LINKED_QUICKSLOT + nCell));
        return;
    }

    // The old layout's controls go, the new layout's are created and the bar takes its size.
    if ( m_byLayout <= LAYOUT_VERTICAL_TWO_ROWS )
        m_resource.DestroyControlsFromLayout(LString(s_aszLayoutSection[m_byLayout]));
    m_resource.CreateControlsFromLayout(LString(s_aszLayoutSection[byLayout]), this);
    SIZE size;
    m_resource.FindValueByKey(CONTROL_BACKGROUND, true)->GetSize(&size);
    SetExtentAlias(size.cx, size.cy);
    m_byLayout = byLayout;

    POINT pt;
    GetPosition(&pt);
    for ( int nCell = 0; nCell < CELL_COUNT; ++nCell )
    {
        CIFExtQuickSlotSlot* pCell =
            static_cast<CIFExtQuickSlotSlot*>(m_resource.FindValueByKey(CONTROL_CELL + nCell, true));
        pCell->SetLinkedSlot(m_pUnderMenuBar->GetSlot(FIRST_LINKED_QUICKSLOT + nCell));
        const int nOffset = CELL_PITCH * nCell;
        switch ( m_byLayout )
        {
        case LAYOUT_HORIZONTAL:
            pCell->MoveTo(pt.x + nOffset + 43, pt.y + 4);
            break;
        case LAYOUT_HORIZONTAL_TWO_ROWS:
            if ( nCell >= CELLS_PER_ROW )
                pCell->MoveTo(pt.x + nOffset - 149, pt.y + 40);
            else
                pCell->MoveTo(pt.x + nOffset + 31, pt.y + 4);
            break;
        case LAYOUT_VERTICAL:
            pCell->MoveTo(pt.x + 5, pt.y + nOffset + 43);
            break;
        case LAYOUT_VERTICAL_TWO_ROWS:
            if ( nCell >= CELLS_PER_ROW )
                pCell->MoveTo(pt.x + 41, pt.y + nOffset - 149);
            else
                pCell->MoveTo(pt.x + 5, pt.y + nOffset + 31);
            break;
        }
    }
    SetExpanded(m_bExpanded);
}

// 0x65F390
void CIFExtQuickSlot::ApplyOptions()
{
    RebuildSlotLayout();

    const BYTE byAlpha = m_bTransparent ? ALPHA_TRANSPARENT : ALPHA_OPAQUE;
    for ( int nId = CONTROL_BACKGROUND; nId <= CONTROL_FRAME_LAST; ++nId )
        m_resource.FindValueByKey(nId, true)->SetAlpha(byAlpha);
    if ( m_bExpanded )
    {
        m_resource.FindValueByKey(CONTROL_EXPANDED_PART, true)->SetAlpha(byAlpha);
        if ( m_byLayout == LAYOUT_HORIZONTAL || m_byLayout == LAYOUT_VERTICAL )
        {
            for ( int nCell = 0; nCell < CELL_COUNT; ++nCell )
            {
                m_resource.FindValueByKey(CONTROL_CELL + nCell, true)->SetAlpha(byAlpha);
                m_resource.FindValueByKey(CONTROL_CELL_FRAME + nCell, true)->SetAlpha(byAlpha);
            }
        }
        else if ( m_byLayout == LAYOUT_HORIZONTAL_TWO_ROWS || m_byLayout == LAYOUT_VERTICAL_TWO_ROWS )
        {
            for ( int nCell = 0; nCell < CELL_COUNT; ++nCell )
            {
                m_resource.FindValueByKey(CONTROL_CELL + nCell, true)->SetAlpha(byAlpha);
                if ( nCell < CELLS_PER_ROW )
                    m_resource.FindValueByKey(CONTROL_CELL_FRAME + nCell, true)->SetAlpha(byAlpha);
            }
        }
    }

    for ( int nCell = 0; nCell < CELL_COUNT; ++nCell )
        m_resource.FindValueByKey(CONTROL_CELL + nCell, true)->SetFlag64(m_bSlotsLocked == 0);
    m_resource.FindValueByKey(CONTROL_BACKGROUND, true)->SetEnabled(m_bWindowLocked == 0);
}

// 0x65F580
void CIFExtQuickSlot::LoadOptions()
{
    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), s_szOptionsPath, g_pMainFrame->m_szProgramDir);
    FILE* pFile = NULL;
    fopen_s(&pFile, szPath, "rb");
    if ( pFile )
    {
        int nVersion = 0;
        fread(&nVersion, sizeof(nVersion), 1, pFile);
        if ( nVersion == OPTIONS_VERSION )
        {
            BYTE bVertical, bTwoRows, bTransparent, bSlotsLocked, bWindowLocked;
            fread(&m_bExpanded, 1, 1, pFile);
            fread(&bVertical, 1, 1, pFile);
            fread(&bTwoRows, 1, 1, pFile);
            fread(&bTransparent, 1, 1, pFile);
            fread(&bSlotsLocked, 1, 1, pFile);
            fread(&bWindowLocked, 1, 1, pFile);
            SetVerticalLayout(bVertical);
            SetTwoRowLayout(bTwoRows);
            SetTransparentBackground(bTransparent);
            SetSlotInteractionLocked(bSlotsLocked);
            SetWindowMovementLocked(bWindowLocked);
        }
        fclose(pFile);
    }
    else
    {
        m_bExpanded = 1;
        SetVerticalLayout(1);
        SetTransparentBackground(1);
        SetSlotInteractionLocked(0);
        SetWindowMovementLocked(0);
        SetTwoRowLayout(1);
    }
    ApplyOptions();
}

// 0x65F700 (message-map handler)
void CIFExtQuickSlot::SelectHorizontalLayout()
{
    SetVerticalLayout(0);
    ApplyOptions();
}

// 0x65F710 (message-map handler)
void CIFExtQuickSlot::SelectVerticalLayout()
{
    SetVerticalLayout(1);
    ApplyOptions();
}

// slot 10 (0x65F720)
char CIFExtQuickSlot::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_pUnderMenuBar = g_pCGInterface->GetUnderMenuBar();
    LoadOptions();
    return 1;
}
