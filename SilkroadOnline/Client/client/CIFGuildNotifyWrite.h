#pragma once

#include <stddef.h>           // offsetof
#include "CIFFrame.h"

class CIFEdit;
class CIFStatic;

// CIFGuildNotifyWrite (RTTI .?AVCIFGuildNotifyWrite@@): the notice editor of the guild (type 1) or the
// training camp (type 2) (layout resinfo\ifguildnotifywrite.txt): the title edit (control 10, 127
// characters), the text edit (11, 1023 bytes, multi-line) with the remaining-bytes line (2), the window
// caption (53) and a drag bar (id 100). Tab moves between the edits. sizeof 0x7D0 (registration call
// 0xD6EC50, factory 0x70B620, deleter 0x70B480). Runtime-class record 0xEEB368, base CIFFrame.
//
// Primary vtable 0xDB04E4 (CIFFrame's 50 slots); overrides:
//   0 0x70B500 GetClassMetadataAddress   1 0x70B610 GetClassMetadataValue   2 0x70B6A0 ~CIFGuildNotifyWrite
//   3 0x70B4A0 GetSharedDispatchMetadata 10 0x70BA50 OnCreate   12 0x70B6C0 UpdateChildrenAndOrder
//   21 0x70B580 SetExtentAlias
// Secondary (CTextBoard) 0xDB049C: only the dtor thunk. Message map 0xDB048C (handlers stored by
// 0xD6EC60): OnTabKey 0x70B5A0, OnConfirm 0x70BA30, OnCancel 0x70B5F0.
class CIFGuildNotifyWrite : public CIFFrame
{
public:
    enum
    {
        CONTROL_REMAINING   = 2,
        CONTROL_TITLE_EDIT  = 10,
        CONTROL_TEXT_EDIT   = 11,
        CONTROL_12          = 12,
        CONTROL_13          = 13,
        CONTROL_CAPTION     = 53,
        CONTROL_DRAG_BAR    = 100,

        TITLE_MAX_LENGTH    = 127,
        TEXT_MAX_BYTES      = 1023,
    };

    // m_byNoticeType.
    enum
    {
        NOTICE_GUILD          = 1,
        NOTICE_TRAINING_CAMP  = 2,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x70B500): the CIFGuildNotifyWrite runtime-class record (0xEEB368).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x70B610): the record's +0x0C dword (0xEEB374, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x70B510 (scalar deleting 0x70B6A0 frees through MemCacheFree).
    virtual ~CIFGuildNotifyWrite();
    // slot 3 (0x70B4A0): the CIFGuildNotifyWrite message map (0xDB048C).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x70BA50): CIFFrame's, the layout, the drag bar, the edits' limits; the title edit
    // focused. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x70B6C0): the bytes used of the text, then CIFWnd's update.
    virtual void UpdateChildrenAndOrder();
    // slot 21 (0x70B580): CIFTileWnd's resize, then the drag bar follows.
    virtual int SetExtentAlias(int cx, int cy);

public:
    // 0x70B4B0
    CIFGuildNotifyWrite();

    // 0x70B620: factory create entry of the runtime-class record: MemCacheAlloc(0x7D0) + ctor; NULL
    // when the allocation fails.
    static CIFGuildNotifyWrite* CreateObject();
    // 0x70B480: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFGuildNotifyWrite* pObject);

    // 0x70B530: the drag bar spans the window width less 21, 10 in from the left, 34 high.
    void LayoutControls();
    // 0x70B720: the notice kind (NOTICE_*) and its caption.
    void SetNoticeType(BYTE byType);

    // --- message-map handlers ---
    // 0x70B5A0: Tab (nKey 9) moves the focus to the other edit. 1 when handled.
    int  OnTabKey(int nKey, int nRepeat, int nFlags);
    // 0x70B7B0: send the notice; an empty title or text is refused with a system message (AL=0).
    char SubmitNotice();
    // 0x70BA30: SubmitNotice; sent, the window closes through the interface toggle.
    void OnConfirm();
    // 0x70B5F0: the window closes through the interface toggle.
    void OnCancel();

public:
    CIFEdit*    m_pTitleEdit;       // +0x7B0 control 10
    CIFEdit*    m_pTextEdit;        // +0x7B4 control 11
    CIFStatic*  m_pRemaining;       // +0x7B8 control 2
    CIFWnd*     m_pCaption;         // +0x7BC control 53
    CIFWnd*     m_pControl12;       // +0x7C0 control 12
    CIFWnd*     m_pControl13;       // +0x7C4 control 13
    CIFWnd*     m_pDragBar;         // +0x7C8 id 100
    BYTE        m_byNoticeType;     // +0x7CC NOTICE_*
    BYTE        m_pad7CD[3];        // +0x7CD

private:
    CIFGuildNotifyWrite(const CIFGuildNotifyWrite&);            // not defined
    CIFGuildNotifyWrite& operator=(const CIFGuildNotifyWrite&); // not defined
};

C_ASSERT(sizeof(CIFGuildNotifyWrite) == 0x7D0);
C_ASSERT(offsetof(CIFGuildNotifyWrite, m_pTitleEdit) == 0x7B0);
C_ASSERT(offsetof(CIFGuildNotifyWrite, m_pCaption) == 0x7BC);
C_ASSERT(offsetof(CIFGuildNotifyWrite, m_pDragBar) == 0x7C8);
C_ASSERT(offsetof(CIFGuildNotifyWrite, m_byNoticeType) == 0x7CC);

// 0x00EEB368: the CIFGuildNotifyWrite runtime-class record (defined in CIFGuildNotifyWrite.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFGuildNotifyWriteRuntimeClass;
