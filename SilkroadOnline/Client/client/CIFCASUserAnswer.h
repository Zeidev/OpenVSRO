#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFStatic;

// CIFCASUserAnswer (RTTI .?AVCIFCASUserAnswer@@): the frame that shows the answer of the customer
// service to one request (layout resinfo\ifcasuseranswer.txt, created as "UserAnswer" control 200 by
// CIFCASRequestResult::ShowUserAnswer): the request subject (edit control 31) and its contents (edit
// control 32) under a "reply" title bar that drags the frame. sizeof 0x7F0 (the factory CreateObject
// 0x7F6930 allocates 2032 bytes). Runtime-class record 0xEEC868 (registered at 0xD73A40, deleter
// 0x7F6760), base CIFFrame.
//
// Primary vtable 0xDCEAEC (CIFFrame's layout); overrides:
//   0 0x7F6870 GetClassMetadataAddress   1 0x7F6890 GetClassMetadataValue   2 0x7F69A0 ~CIFCASUserAnswer
//   3 0x7F6780 GetSharedDispatchMetadata 10 0x7F69C0 OnCreate
// Message map 0xDCEA98 (its entry is built by the dynamic initializer at 0xD73A50): 0x7F6790 OnClose.
class CIFCASUserAnswer : public CIFFrame
{
public:
    enum
    {
        CONTROL_TITLE       = 0,        // created by OnCreate
        CONTROL_DRAG_AREA   = 1,        // created by OnCreate
        CONTROL_SUBJECT     = 31,       // CIFEdit
        CONTROL_CONTENTS    = 32,       // CIFEdit
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x7F6870): the CIFCASUserAnswer runtime-class record (0xEEC868).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7F6890): the record's +0x0C dword (0xEEC874, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7F68A0 (scalar deleting 0x7F69A0 frees through MemCacheFree).
    virtual ~CIFCASUserAnswer();
    // slot 3 (0x7F6780): the message map 0xDCEA98.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7F69C0): CIFFrame::OnCreate, the layout, the two edits' styles, the title and the drag
    // area. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7F6820
    CIFCASUserAnswer();

    // 0x7F6930: factory create entry of the runtime-class record: MemCacheAlloc(0x7F0) + ctor; NULL
    // when the allocation fails.
    static CIFCASUserAnswer* CreateObject();
    // 0x7F6760: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCASUserAnswer* pObject);

    // 0x7F2490: the subject strSubject (shown by RefreshAnswerText).
    void SetSubject(LWString strSubject) { m_strSubject.assign(strSubject, 0, LWString::npos); }
    // 0x7F2500: the contents strContents (shown by RefreshAnswerText).
    void SetContents(LWString strContents) { m_strContents.assign(strContents, 0, LWString::npos); }
    // 0x7F67A0: the subject and the contents into their edits.
    void RefreshAnswerText();

    // --- message-map handlers ---
    // 0x7F6790: CloseWindow (slot 43).
    char OnClose();

public:
    CIFStatic*  m_pTitle;           // +0x7B0 CONTROL_TITLE
    CIFWnd*     m_pDragArea;        // +0x7B4 CONTROL_DRAG_AREA (CIFDragableArea)
    LWString    m_strSubject;       // +0x7B8
    LWString    m_strContents;      // +0x7D4

private:
    CIFCASUserAnswer(const CIFCASUserAnswer&);            // not defined
    CIFCASUserAnswer& operator=(const CIFCASUserAnswer&); // not defined
};

C_ASSERT(sizeof(CIFCASUserAnswer) == 0x7F0);
C_ASSERT(offsetof(CIFCASUserAnswer, m_pTitle)      == 0x7B0);
C_ASSERT(offsetof(CIFCASUserAnswer, m_pDragArea)   == 0x7B4);
C_ASSERT(offsetof(CIFCASUserAnswer, m_strSubject)  == 0x7B8);
C_ASSERT(offsetof(CIFCASUserAnswer, m_strContents) == 0x7D4);

// 0x00EEC868: the CIFCASUserAnswer runtime-class record (defined in CIFCASUserAnswer.cpp).
extern SGWndRuntimeClass g_CIFCASUserAnswerRuntimeClass;
