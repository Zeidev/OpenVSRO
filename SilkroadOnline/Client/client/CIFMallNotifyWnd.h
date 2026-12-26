#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CStringProcessW;

// CIFMallNotifyWnd (RTTI .?AVCIFMallNotifyWnd@@, IFMallNotifyWnd.cpp): the small notice window of the item
// mall (resinfo\ifmallnotifywnd.txt, 232 x 188): a drag band (control 1's rectangle) and one text control
// (control 3) whose font, colour, position, margin and text come from event\mall_notify.txt under the
// media path. sizeof 0x38C (the factory CreateObject 0x7D17E0 allocates 908 bytes). Runtime-class record
// 0xEEC4E8 (registered at 0xD72780, deleter 0x7D1670), base CIFWnd.
//
// Primary vtable 0xDCB0DC (CIFWnd's 49 slots); overrides:
//   0 0x7D1750 GetClassMetadataAddress   1 0x7D1770 GetClassMetadataValue   2 0x7D1850 ~CIFMallNotifyWnd
//   3 0x7D1690 GetSharedDispatchMetadata (message map 0xDCB088, no handler of its own)
//  10 0x7D20B0 OnCreate                 43 0x7D16A0 CloseWindow
class CIFMallNotifyWnd : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x7D1750): the CIFMallNotifyWnd runtime-class record (0xEEC4E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7D1770): the record's +0x0C dword (0xEEC4F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7D1780 (scalar deleting 0x7D1850 frees through MemCacheFree).
    virtual ~CIFMallNotifyWnd();
    // slot 3 (0x7D1690): the message map 0xDCB088.
    virtual void* GetSharedDispatchMetadata();

    // --- message-map handlers ---
    // 0x7D16C0: control 4: open the item mall.
    void OnOpenItemMallClicked();
    // 0x7D16D0: control 5: close the window (slot 43).
    void OnCloseClicked();
    // slot 10 (0x7D20B0): the layout, the drag band, the notice text; the window is closed when the
    // notice file is missing or says "Open" 0. AL = the notice is shown.
    virtual char OnCreate(int nParam);
    // slot 43 (0x7D16A0): CIFWnd's close, then the window is deleted. AL=1.
    virtual char CloseWindow();

public:
    // 0x7D1710
    CIFMallNotifyWnd();

    // 0x7D17E0: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFMallNotifyWnd* CreateObject();
    // 0x7D1670: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFMallNotifyWnd* pObject);

    // 0x7D1920: read the notice file pszPath (UTF-16 key lines) and apply it to the text control pText.
    // False when the file cannot be opened or its "Open" value is 0.
    bool LoadNotificationText(const char* pszPath, CIFWnd* pText);
    // 0x7D1870: append the text of strSource to m_wstrNotice with "\n" / "\t" escapes resolved; true
    // while the notice text is not empty.
    bool DecodeTextEscapes(const LWString& strSource);
    // 0x7D16E0: skip to a quote, read one integer, skip the closing quote.
    int  ReadQuotedInteger(CStringProcessW* pLine);

public:
    CIFWnd*   m_pText;          // +0x36C control 3 (the notice text)
    LWString  m_wstrNotice;     // +0x370 the decoded "TextString" text (appended, never cleared)

private:
    CIFMallNotifyWnd(const CIFMallNotifyWnd&);            // not defined
    CIFMallNotifyWnd& operator=(const CIFMallNotifyWnd&); // not defined
};

C_ASSERT(sizeof(CIFMallNotifyWnd) == 0x38C);
C_ASSERT(offsetof(CIFMallNotifyWnd, m_pText)       == 0x36C);
C_ASSERT(offsetof(CIFMallNotifyWnd, m_wstrNotice)  == 0x370);

// 0x00EEC4E8: the CIFMallNotifyWnd runtime-class record (defined in CIFMallNotifyWnd.cpp).
extern SGWndRuntimeClass g_CIFMallNotifyWndRuntimeClass;
