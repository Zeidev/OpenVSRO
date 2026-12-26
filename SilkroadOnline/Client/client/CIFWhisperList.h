#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFTextBox;
class CIFVerticalScroll;

// CIFWhisperList (RTTI .?AVCIFWhisperList@@): the whisper partner list of the chat window (CIFChatViewer
// control 51, layout resinfo\ifwhisperlist.txt): the last 30 partners (7 rows shown, scroll bar 12);
// a click starts a whisper to the partner. sizeof 0x374 (the factory CreateObject 0x7BC880 allocates
// 884 bytes). Runtime-class record 0xEEC2A8 (registered at 0xD71EE0, deleter 0x7BC760), base CIFWnd.
//
// Primary vtable 0xDC861C (CIFWnd's 49 slots); overrides:
//   0 0x7BC7C0 GetClassMetadataAddress   1 0x7BC870 GetClassMetadataValue   2 0x7BC8F0 ~CIFWhisperList
//   3 0x7BC780 GetSharedDispatchMetadata 10 0x7BCC30 OnCreate             36 0x7BC820 OnMouseWheel
// Secondary (CTextBoard, 0xDC85D4).
// Message map 0xDC85C8: OnListScrollChanged 0x7BC7F0 (scroll bar 12), OnContactClicked 0x7BCB70 (the
// list, control 11).
class CIFWhisperList : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7BC7C0): the CIFWhisperList runtime-class record (0xEEC2A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7BC870): the record's +0x0C dword (0xEEC2B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7BC7D0 (scalar deleting 0x7BC8F0 frees through MemCacheFree).
    virtual ~CIFWhisperList();
    // slot 3 (0x7BC780): the message map 0xDC85C8.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7BCC30): the layout, the scroll bar (empty range) and the list set up. AL=1.
    virtual char OnCreate(int nParam);
    // slot 36 (0x7BC820): the wheel moves the scroll bar one step up (forward) or down. 1.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x7BC790
    CIFWhisperList();

    // 0x7BC880: factory create entry of the runtime-class record: MemCacheAlloc(0x374) + ctor; NULL
    // when the allocation fails.
    static CIFWhisperList* CreateObject();
    // 0x7BC760: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFWhisperList* pObject);

    // 0x7BC910: a whisper partner joins the list (once; over 30 the oldest goes); the list scrolls to
    // its end.
    void AddWhisperContact(const LWString* pName);

    // --- message-map handlers ---
    // 0x7BC7F0 (scroll bar 12, position changed): the list follows the scroll bar.
    void OnListScrollChanged(const int* pInfo, const void* pArgument);
    // 0x7BCB70 (the list): the chat input starts a whisper to the clicked partner and gets the focus.
    void OnContactClicked(const int* pInfo, const void* pArgument);

    enum
    {
        CONTROL_LIST       = 11,
        CONTROL_SCROLL_BAR = 12,
        MAX_CONTACTS       = 30,
        VISIBLE_ROWS       = 7,
    };

public:
    CIFVerticalScroll*  m_pScrollBar;           // +0x36C control 12
    CIFTextBox*         m_pList;                // +0x370 control 11

private:
    CIFWhisperList(const CIFWhisperList&);            // not defined
    CIFWhisperList& operator=(const CIFWhisperList&); // not defined
};

C_ASSERT(sizeof(CIFWhisperList) == 0x374);
C_ASSERT(offsetof(CIFWhisperList, m_pScrollBar) == 0x36C);
C_ASSERT(offsetof(CIFWhisperList, m_pList)      == 0x370);

// 0x00EEC2A8: the CIFWhisperList runtime-class record (defined in CIFWhisperList.cpp).
extern SGWndRuntimeClass g_CIFWhisperListRuntimeClass;
