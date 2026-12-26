#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFTextBox;

// CIFChatModeViewer (RTTI .?AVCIFChatModeViewer@@, IFChatViewer.cpp): the chat mode menu of the chat
// window (CIFChatViewer control 42, layout resinfo\ifchatviewer.txt section "CreateChatMode"): one line
// per chat command (friend / guild invite, block, admission, whisper block / admission, whisper);
// a click puts the command (and the selected player's name) into the chat input. The window grows with
// its lines (16 pixels each). sizeof 0x374 (the factory CreateObject 0x7A9E80 allocates 884 bytes).
// Runtime-class record 0xEEC148 (registered at 0xD717F0, deleter 0x7A97B0), base CIFWnd.
//
// Primary vtable 0xDBB754 (CIFWnd's 49 slots); overrides:
//   0 0x7A9830 GetClassMetadataAddress   1 0x7A9E70 GetClassMetadataValue   2 0x7A9EF0 ~CIFChatModeViewer
//   3 0x7A97F0 GetSharedDispatchMetadata 10 0x7AB850 OnCreate
// Secondary (CTextBoard, 0xDBB70C).
// Message map 0xDBB6E8: OnModeLineClicked 0x7AA380 (the line list, control 20).
class CIFChatModeViewer : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7A9830): the CIFChatModeViewer runtime-class record (0xEEC148).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7A9E70): the record's +0x0C dword (0xEEC154, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7A9840 (scalar deleting 0x7A9EF0 frees through MemCacheFree).
    virtual ~CIFChatModeViewer();
    // slot 3 (0x7A97F0): the message map 0xDBB6E8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7AB850): the layout and the line list set up (16-pixel rows, hover rectangle). AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7A9800
    CIFChatModeViewer();

    // 0x7A9E80: factory create entry of the runtime-class record: MemCacheAlloc(0x374) + ctor; NULL
    // when the allocation fails.
    static CIFChatModeViewer* CreateObject();
    // 0x7A97B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFChatModeViewer* pObject);

    // 0x7A9860: the window, the line list and the frame parts sized to the lines (16 pixels each,
    // 8 more), the top and bottom frame parts placed at the middle part.
    void UpdateLayout();
    // 0x7AA0B0: one more menu line.
    void AppendModeLine(LWString strLine);

    // --- message-map handlers ---
    // 0x7AA380 (the line list): the command of the clicked line (with the selected player's name)
    // into the chat input, which gets the focus; the menu hides.
    void OnModeLineClicked(const int* pInfo, const void* pArgument);

    enum
    {
        CONTROL_FRAME_TOP    = 10,
        CONTROL_BACKGROUND   = 11,
        CONTROL_FRAME_MIDDLE = 12,
        CONTROL_FRAME_BOTTOM = 13,
        CONTROL_LINES        = 20,
        LINE_HEIGHT          = 16,
    };

public:
    WORD                m_wLineCount;           // +0x36C AppendModeLine
    WORD                m_wPad36E;              // +0x36E
    CIFTextBox*         m_pLines;               // +0x370 control 20

private:
    CIFChatModeViewer(const CIFChatModeViewer&);            // not defined
    CIFChatModeViewer& operator=(const CIFChatModeViewer&); // not defined
};

C_ASSERT(sizeof(CIFChatModeViewer) == 0x374);
C_ASSERT(offsetof(CIFChatModeViewer, m_wLineCount) == 0x36C);
C_ASSERT(offsetof(CIFChatModeViewer, m_pLines)     == 0x370);

// 0x00EEC148: the CIFChatModeViewer runtime-class record (defined in CIFChatModeViewer.cpp).
extern SGWndRuntimeClass g_CIFChatModeViewerRuntimeClass;
