#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFPractice (RTTI .?AVCIFPractice@@, IFPractice.cpp): the frame of the skill training dialogs (the
// skill practice box, the skill / stat removal boxes): a title line (control 1) and a drag area
// (control 2) over the head; the title follows SetText. sizeof 0x7C0 (the factory CreateObject
// 0x705E40 allocates 1984 bytes). Runtime-class record 0xEEB1DC (deleter 0x705CE0, registered at
// 0xD6E690), base CIFFrame.
//
// Primary vtable 0xDAF204 (CIFFrame's 50 slots + 1 new); overrides:
//   0 0x705D30 GetClassMetadataAddress   1 0x705E30 GetClassMetadataValue   2 0x706120 ~CIFPractice
//  10 0x705EB0 OnCreate                 21 0x705DE0 SetExtentAlias         23 0x705E00 SetVisible
//  45 0x705E10 SetText                  new: 50 0x705D40 SetMode (empty)
class CIFPractice : public CIFFrame
{
public:
    enum
    {
        CONTROL_TITLE     = 1,      // created by OnCreate
        CONTROL_DRAG_AREA = 2,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x705D30): the CIFPractice runtime-class record (0xEEB1DC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x705E30): the record's +0x0C dword (0xEEB1E8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x706010 (scalar deleting 0x706120 frees through MemCacheFree): the frame
    // texture is replaced by none and the interface forgets the window as a message-box owner.
    virtual ~CIFPractice();
    // slot 10 (0x705EB0): CIFFrame's create, then the title line and the drag area. AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x705DE0): CIFTileWnd's resize, then the title and the drag area follow the width.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 23 (0x705E00, a jump to CIFWnd::SetVisible).
    virtual int SetVisible(unsigned char bVisible);
    // slot 45 (0x705E10): the text goes to the title line.
    virtual char SetText(const wchar_t* pszText);
    // --- new slot ---
    // slot 50 (0x705D40, empty): the box mode (CIFSkillPracticeBox: skill / mastery).
    virtual void SetMode(int nMode);

public:
    // 0x705D00
    CIFPractice();

    // 0x705E40: factory create entry of the runtime-class record: MemCacheAlloc(0x7C0) + ctor; NULL
    // when the allocation fails.
    static CIFPractice* CreateObject();
    // 0x705CE0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFPractice* pObject);

protected:
    // 0x705D60: the title and the drag area span the width (less 21 pixels).
    int  LayoutHeader();

public:
    // +0x7B0 / +0x7B4: the box mode and its target (a skill / mastery id), set by the derived boxes
    // (not initialized by this class).
    int         m_nMode;            // +0x7B0
    DWORD       m_dwTargetId;       // +0x7B4
    CIFStatic*  m_pTitle;           // +0x7B8 control 1
    CIFWnd*     m_pDragArea;        // +0x7BC control 2 (a CIFDragableArea)

private:
    CIFPractice(const CIFPractice&);            // not defined
    CIFPractice& operator=(const CIFPractice&); // not defined
};

C_ASSERT(sizeof(CIFPractice) == 0x7C0);
C_ASSERT(offsetof(CIFPractice, m_nMode)     == 0x7B0);
C_ASSERT(offsetof(CIFPractice, m_pTitle)    == 0x7B8);
C_ASSERT(offsetof(CIFPractice, m_pDragArea) == 0x7BC);

// 0x00EEB1DC: the CIFPractice runtime-class record (defined in CIFPractice.cpp).
extern SGWndRuntimeClass g_CIFPracticeRuntimeClass;
