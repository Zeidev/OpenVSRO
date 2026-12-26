#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFJobAlias (RTTI .?AVCIFJobAlias@@; IFJobAlias.cpp): the job alias window an NPC opens (interface
// window 63, CGInterface::ToggleJobAliasWnd; layout resinfo\ifjobalias.txt, section "AliasModify" added
// in the modify mode). The typed alias (edit 13, 12 characters) is checked with the server first
// (button 20, request 0x70E3 kind 0; the answer calls OnAliasValidated), then confirmed in a simple
// message box (button 30) and sent (kind 1). Mode 0 creates the alias, mode 1 changes it for a price
// (50000 x the level). sizeof 0x7E4 (the factory CreateObject 0x74ABF0 allocates 2020 bytes).
// Runtime-class record 0xEEB9F4 (registered at 0xD70220, deleter 0x74A950), base CIFFrame.
//
// Primary vtable 0xDB4CC4 (CIFTileWnd's 50 slots); overrides:
//   0 0x74AB60 GetClassMetadataAddress   1 0x74AB80 GetClassMetadataValue   2 0x74AC60 ~CIFJobAlias
//   3 0x74A970 GetSharedDispatchMetadata 10 0x74B4B0 OnCreate              21 0x74AAE0 SetExtentAlias
//  43 0x74A980 CloseWindow
// Message map 0xDB4C70: OnCancel 0x74AAD0, OnValidateAlias 0x74AE10, OnAliasTextChanged 0x74AFE0,
// OnConfirmAlias 0x74B110, OnConfirmationResult 0x74AC80.
class CIFJobAlias : public CIFFrame
{
public:
    enum
    {
        MODE_CREATE = 0,
        MODE_MODIFY = 1,
    };
    enum
    {
        CONTROL_BODY        = 5,
        CONTROL_ALIAS_EDIT  = 13,   // CIFEdit
        CONTROL_VALIDATE    = 20,   // CIFButton
        CONTROL_CONFIRM     = 30,   // CIFButton
        CONTROL_CANCEL      = 31,   // CIFButton
        CONTROL_PRICE       = 43,   // the modify price (section "AliasModify")
        CONTROL_TITLE       = 50,   // created by OnCreate
        CONTROL_DRAG_AREA   = 51,   // created by OnCreate
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x74AB60): the CIFJobAlias runtime-class record (0xEEB9F4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x74AB80): the record's +0x0C dword (0xEEBA00, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x74AB90 (scalar deleting 0x74AC60 frees through MemCacheFree).
    virtual ~CIFJobAlias();
    // slot 3 (0x74A970): the message map 0xDB4C70.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x74B4B0): CIFFrame::OnCreate, the layout, the title and drag area, the alias edit with
    // the focus. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x74AAE0): CIFTileWnd's resize, then the children follow.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 43 (0x74A980): the interface closes the window. 1.
    virtual char CloseWindow();

public:
    // 0x74AB00
    CIFJobAlias();

    // 0x74ABF0: factory create entry of the runtime-class record: MemCacheAlloc(0x7E4) + ctor; NULL
    // when the allocation fails.
    static CIFJobAlias* CreateObject();
    // 0x74A950: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFJobAlias* pObject);

    // 0x74A9A0: the title, the drag area and the confirm / cancel buttons for the window rect.
    void  UpdateLayout();
    // 0x74AD60: the server accepted strAlias: confirming is possible now.
    void  OnAliasValidated(LWString strAlias);
    // 0x74B6C0: mode byMode (MODE_*) for the NPC dwNpcId; the alias starts empty.
    void  SetMode(BYTE byMode, DWORD dwNpcId);

    // --- message-map handlers ---
    // 0x74AAD0: CloseWindow.
    char  OnCancel();
    // 0x74AE10: a new alias of 2..12 narrow characters that passes the name filter goes to the server
    // for the check; a filtered one is reported.
    void  OnValidateAlias();
    // 0x74AFE0: the typed text differs from the checked alias: it must be checked again.
    void  OnAliasTextChanged();
    // 0x74B110: the confirmation box (create / modify text). 0 for an unknown mode.
    char  OnConfirmAlias();
    // 0x74AC80: "yes" in the confirmation box sends the checked alias and closes the window; the box
    // closes. 1.
    int   OnConfirmationResult(DWORD dwBoxId, int nAnswer);

public:
    BYTE        m_byMode;               // +0x7B0 MODE_*
    BYTE        m_ab7B1[3];             // +0x7B1
    DWORD       m_dwNpcId;              // +0x7B4 the NPC of the requests
    BYTE        m_bValidated;           // +0x7B8 m_strAlias passed the server check
    BYTE        m_ab7B9[3];             // +0x7B9
    LWString    m_strAlias;             // +0x7BC the checked alias
    CIFStatic*  m_pTitle;               // +0x7D8 CONTROL_TITLE
    CIFWnd*     m_pDragArea;            // +0x7DC CONTROL_DRAG_AREA
    DWORD       m_dwSimpleMsgBoxID;     // +0x7E0 the open confirmation box (0: none)

private:
    CIFJobAlias(const CIFJobAlias&);            // not defined
    CIFJobAlias& operator=(const CIFJobAlias&); // not defined
};

C_ASSERT(sizeof(CIFJobAlias) == 0x7E4);
C_ASSERT(offsetof(CIFJobAlias, m_byMode)           == 0x7B0);
C_ASSERT(offsetof(CIFJobAlias, m_dwNpcId)          == 0x7B4);
C_ASSERT(offsetof(CIFJobAlias, m_bValidated)       == 0x7B8);
C_ASSERT(offsetof(CIFJobAlias, m_strAlias)         == 0x7BC);
C_ASSERT(offsetof(CIFJobAlias, m_pTitle)           == 0x7D8);
C_ASSERT(offsetof(CIFJobAlias, m_dwSimpleMsgBoxID) == 0x7E0);

// 0x00EEB9F4: the CIFJobAlias runtime-class record (defined in CIFJobAlias.cpp).
extern SGWndRuntimeClass g_CIFJobAliasRuntimeClass;
