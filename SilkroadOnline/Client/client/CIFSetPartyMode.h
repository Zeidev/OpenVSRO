#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"
#include "CIFCheckBox.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFRadioButton;

// CIFSetPartyMode (RTTI .?AVCIFSetPartyMode@@, IFSetPartyMode.cpp): the party settings dialog of the
// party panel (resinfo\ifsetpartymode.txt): the experience and item distribution (shared / own radio
// pairs, controls 13 / 14) and the auto-accept check box (17); OK / cancel report command 200 (wParam
// 1 / 0) to the party panel, which reads the choice back. sizeof 0x7C8 (the factory CreateObject
// 0x6DB8D0 allocates 1992 bytes). Runtime-class record 0xEEAE50 (deleter 0x6DB670, registered at
// 0xD6D400), base CIFFrame.
//
// Primary vtable 0xDA99BC (CIFFrame's slots); overrides:
//   0 0x6DB6C0 GetClassMetadataAddress   1 0x6DB8C0 GetClassMetadataValue   2 0x6DB940 ~CIFSetPartyMode
//   3 0x6DB690 GetSharedDispatchMetadata 10 0x6DB980 OnCreate             21 0x6DB960 SetExtentAlias
// Message map 0xDA9964 (entries 0xEB9550, filled by the dynamic initializer 0xD6D410): controls 13, 14
// and 17 -> empty handlers (0x6DB820 / 0x6DB830 / 0x6DB840), 20 -> OnOkButton (0x6DB850), 21 ->
// OnCancelButton (0x6DB880).
class CIFSetPartyMode : public CIFFrame
{
public:
    enum
    {
        CONTROL_EXP_MODE  = 13,     // CIFRadioButton: shared / own
        CONTROL_ITEM_MODE = 14,     // CIFRadioButton: shared / own
        CONTROL_AUTO_JOIN = 17,     // CIFCheckBox
        CONTROL_OK        = 20,
        CONTROL_CANCEL    = 21,
        CONTROL_TITLE     = 51,     // created by OnCreate
        CONTROL_DRAG_AREA = 52,
        CMD_CLOSED        = 200,    // the command reported to the party panel (wParam 0 / lParam 1: OK)
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x6DB6C0): the CIFSetPartyMode runtime-class record (0xEEAE50).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6DB8C0): the record's +0x0C dword (0xEEAE5C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6DB6D0 (scalar deleting 0x6DB940 frees through MemCacheFree).
    virtual ~CIFSetPartyMode();
    // slot 3 (0x6DB690): the message map 0xDA9964.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6DB980): CIFFrame's create, the layout, the message-box frame, the title and the drag
    // area, the two radio pairs and the auto-accept box (checked). AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x6DB960): CIFTileWnd's resize, then the title and the drag area follow the width.
    virtual int SetExtentAlias(int cx, int cy);

public:
    // 0x6DB6A0
    CIFSetPartyMode();

    // 0x6DB8D0: factory create entry of the runtime-class record: MemCacheAlloc(0x7C8) + ctor; NULL
    // when the allocation fails.
    static CIFSetPartyMode* CreateObject();
    // 0x6DB670: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFSetPartyMode* pObject);

    // --- message-map handlers ---
    // 0x6DB820: the exp mode (13): an empty handler.
    void OnExpModeClicked();
    // 0x6DB830: the item mode (14): an empty handler.
    void OnItemModeClicked();
    // 0x6DB840: the auto join box (17): an empty handler.
    void OnAutoJoinClicked();
    // 0x6DB850 (control 20): the party panel gets command 200 (0, 1).
    void OnOkButton();
    // 0x6DB880 (control 21): the party panel gets command 200 (0, 0).
    void OnCancelButton();

    // 0x6DB770: the selected experience / item modes (0 shared, 1 own).
    void SetPartyDistributionModes(int nExpMode, int nItemMode);
    // 0x6DB7B0: the auto-accept box checked or not.
    void SetAutoJoin(DWORD bAutoJoin)           { m_pAutoJoin->SetChecked((BYTE)bAutoJoin); }
    // 0x6DB7C0 / 0x6DB7E0: the selected experience / item mode, -1 without the radio control.
    int  GetExperienceMode();
    int  GetItemMode();
    // 0x6DB800: the auto-accept box is checked (0 without the box).
    BYTE IsAutoJoinEnabled();

private:
    // 0x6DB6F0: the title and the drag area span the width (less 21 pixels).
    int  LayoutHeader();

public:
    CIFRadioButton* m_pExpMode;     // +0x7B0 control 13
    CIFRadioButton* m_pItemMode;    // +0x7B4 control 14
    CIFCheckBox*    m_pAutoJoin;    // +0x7B8 control 17
    DWORD           m_dw7BC;        // +0x7BC (not touched by the class)
    CIFStatic*      m_pTitle;       // +0x7C0 control 51
    CIFWnd*         m_pDragArea;    // +0x7C4 control 52 (a CIFDragableArea)

private:
    CIFSetPartyMode(const CIFSetPartyMode&);            // not defined
    CIFSetPartyMode& operator=(const CIFSetPartyMode&); // not defined
};

C_ASSERT(sizeof(CIFSetPartyMode) == 0x7C8);
C_ASSERT(offsetof(CIFSetPartyMode, m_pExpMode)  == 0x7B0);
C_ASSERT(offsetof(CIFSetPartyMode, m_pAutoJoin) == 0x7B8);
C_ASSERT(offsetof(CIFSetPartyMode, m_pTitle)    == 0x7C0);
C_ASSERT(offsetof(CIFSetPartyMode, m_pDragArea) == 0x7C4);

// 0x00EEAE50: the CIFSetPartyMode runtime-class record (defined in CIFSetPartyMode.cpp).
extern SGWndRuntimeClass g_CIFSetPartyModeRuntimeClass;
