#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LSet
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIFButton;

// CIFCompositeItemWnd (RTTI .?AVCIFCompositeItemWnd@@): the choice window of a composite (return /
// teleport) scroll state (interface window 36, CGInterface::ToggleCompositeItemWnd; layout
// resinfo\ifcompositeitemwnd.txt). One button per magic-state entry of the chosen category ("name(uses
// left)") plus a cancel button; a choice runs the scroll (the reverse-return box for a teleport
// scroll, SendReverseReturn otherwise) unless the character state forbids it. sizeof 0x7DC (the factory
// CreateObject 0x7B06C0 allocates 2012 bytes). Runtime-class record 0xEEC188 (registered at 0xD71A00,
// deleter 0x7AF630), base CIFMainFrame.
//
// Primary vtable 0xDBC9DC (CIFTileWnd's 50 slots); overrides:
//   0 0x7B05D0 GetClassMetadataAddress   1 0x7B05F0 GetClassMetadataValue   2 0x7B06A0 ~CIFCompositeItemWnd
//   3 0x7AF650 GetSharedDispatchMetadata 10 0x7AF730 OnCreate              43 0x7AF660 CloseWindow
// Message map 0xDBC938: OnChoiceControlClicked 0x7B03E0.
class CIFCompositeItemWnd : public CIFMainFrame
{
public:
    enum
    {
        CONTROL_BODY        = 5,
        CONTROL_FRAME       = 6,
        CONTROL_CHOICE_FIRST = 10,  // the created choice buttons 10..
    };

    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x7B05D0): the CIFCompositeItemWnd runtime-class record (0xEEC188).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7B05F0): the record's +0x0C dword (0xEEC194, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7B0520 (scalar deleting 0x7B06A0 frees through MemCacheFree).
    virtual ~CIFCompositeItemWnd();
    // slot 3 (0x7AF650): the message map 0xDBC938.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7AF730): CIFMainFrame::OnCreate, the button table (one per magic state + cancel), the
    // layout. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x7AF660): CIFWnd's close, then the interface closes the window. 0.
    virtual char CloseWindow();

public:
    // 0x7B0600
    CIFCompositeItemWnd();

    // 0x7B06C0: factory create entry of the runtime-class record: MemCacheAlloc(0x7DC) + ctor; NULL
    // when the allocation fails.
    static CIFCompositeItemWnd* CreateObject();
    // 0x7AF630: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCompositeItemWnd* pObject);

    // 0x7AF830: a button per magic state of category dwCategory and the cancel button, stacked; the
    // window grows with them.
    void  PopulateCompositeChoices(DWORD dwCategory);
    // 0x7AFBF0: the choice nChoice was clicked (the cancel button closes the window).
    void  OnCompositeChoiceClicked(int nChoice);
    // 0x7B0440: the magic state of dwItemId, a return or teleport scroll, starts its delay gauge and
    // the game process waits (state 2).
    void  StartDelayForItem(DWORD dwItemId);

    // --- message-map handler ---
    // 0x7B03E0: the clicked button's choice.
    void  OnChoiceControlClicked();

public:
    CIFButton**             m_ppChoices;        // +0x7BC operator new table, m_byChoiceCount + 1 used
    CIFWnd*                 m_pBody;            // +0x7C0 control 5
    CIFWnd*                 m_pFrame;           // +0x7C4 control 6
    BYTE                    m_byChoiceCount;    // +0x7C8 the states of the category (ctor 0, never reset)
    BYTE                    m_ab7C9[3];         // +0x7C9
    DWORD                   m_dwCategory;       // +0x7CC SMagicSkillState::dwValue of the choices
    LSet<WORD>::Type        m_set7D0;           // +0x7D0 (only constructed / destroyed)

private:
    CIFCompositeItemWnd(const CIFCompositeItemWnd&);            // not defined
    CIFCompositeItemWnd& operator=(const CIFCompositeItemWnd&); // not defined
};

C_ASSERT(sizeof(CIFCompositeItemWnd) == 0x7DC);
C_ASSERT(offsetof(CIFCompositeItemWnd, m_ppChoices)     == 0x7BC);
C_ASSERT(offsetof(CIFCompositeItemWnd, m_byChoiceCount) == 0x7C8);
C_ASSERT(offsetof(CIFCompositeItemWnd, m_dwCategory)    == 0x7CC);
C_ASSERT(offsetof(CIFCompositeItemWnd, m_set7D0)        == 0x7D0);

// 0x00EEC188: the CIFCompositeItemWnd runtime-class record (defined in CIFCompositeItemWnd.cpp).
extern SGWndRuntimeClass g_CIFCompositeItemWndRuntimeClass;
