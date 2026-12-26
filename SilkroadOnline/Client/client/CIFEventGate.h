#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LWString
#include "CIFWnd.h"

class CIFTextBox;
class CStringProcessW;
class CStringLineReaderW;
struct STRING_SEPARATORS_W;
struct SGWndRuntimeClass;

// CIFEventGate (RTTI .?AVCIFEventGate@@): the event notice window ("resinfo\ifeventgate.txt"): a
// background picture (control 11), a title label (14), a text box (13) and an OK button (12), all
// configured by an event interface file (Media "event\event_interface.txt" and its PC-room / winter
// variants, or a file the console names): "Key "value"" lines with the gate's open flag, its time
// window, the title / text fonts, colours, positions and strings, the two pictures and the button's
// rectangle. Enter, Esc or the button close (destroy) it.
// sizeof 0x430 (the factory CreateObject 0x65D3E0 allocates 1072 bytes). Runtime-class record
// 0xEE9A08 (registered at 0xD6B8A0, deleter 0x65D010), base CIFWnd.
//
// Primary vtable 0xDA0114 (CIFWnd's 49 slots); overrides:
//   0 0x65D2B0 GetClassMetadataAddress   1 0x65D2D0 GetClassMetadataValue   2 0x65D450 ~CIFEventGate
//   3 0x65D030 GetSharedDispatchMetadata 10 0x65D970 OnCreate              43 0x65D040 CloseWindow
// Secondary (CTextBoard, 0xDA00CC): no overrides of its own.
// Message map 0xDA00AC (base CIFWnd's 0xD9E6CC, entries 0xEB7330, handlers stored by the dynamic
// initializer 0xD6B8D0): message 0x102 (WM_CHAR) MSGSIG 0x10 -> OnKeyChar (0x65D070); message 1
// (click) of control 12 MSGSIG 0xC -> OnOkClicked (0x65D060).
class CIFEventGate : public CIFWnd
{
public:
    enum
    {
        CONTROL_BACKGROUND = 11,
        CONTROL_OK         = 12,
        CONTROL_TEXT       = 13,
        CONTROL_TITLE      = 14,
    };
    // The event interface files of LoadEventInterface.
    enum
    {
        EVENT_NORMAL = 0,   // "event\event_interface.txt"
        EVENT_PCROOM = 1,   // "event\pcroom_event_interface.txt"
        EVENT_WINTER = 2,   // "event\winter_event_interface.txt"
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x65D2B0): the CIFEventGate runtime-class record (0xEE9A08).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x65D2D0): the record's +0x0C dword (0xEE9A14, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x65D2E0 (scalar deleting 0x65D450 frees through MemCacheFree).
    virtual ~CIFEventGate();
    // slot 3 (0x65D030): the CIFEventGate message map (0xDA00AC).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x65D970): the "Create" controls of "resinfo\ifeventgate.txt"; the title and text
    // controls looked up. AL=1.
    virtual char OnCreate(int nParam);
    // slot 43 (0x65D040): CIFWnd's, then the window scheduled for deletion. 1.
    virtual char CloseWindow();

public:
    // 0x65D230
    CIFEventGate();

    // 0x65D3E0: factory create entry of the runtime-class record: MemCacheAlloc(0x430) + ctor; NULL
    // when the allocation fails.
    static CIFEventGate* CreateObject();
    // 0x65D010: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEventGate* pObject);

    // --- message-map handlers ---
    // 0x65D070: Enter or Esc close the window (1); other characters 0.
    int  OnKeyChar(int nChar, int nParam2, int nParam3);
    // 0x65D060: the OK button closes the window.
    void OnOkClicked();

    // 0x65E710: the event interface file of nKind (EVENT_*, under the media path) read and the
    // window set up from it; a file that cannot be read or closes the gate (Open "0", or outside its
    // time window) closes the window (0).
    BOOL LoadEventInterface(BYTE nKind);
    // 0x65E4C0: the UTF-16 interface file pszPath (from the media pack) read with ReadInterfaceDefinition
    // (separators { } , and blank). FALSE when it cannot be opened or closes the gate.
    BOOL OpenInterfaceFile(const char* pszPath);
    // 0x65D9E0: every "Key "value"" line of pReader applied. FALSE (stopping) on Open "0", or when the
    // server time is known and outside BeginTime .. EndTime; else TRUE.
    BOOL ReadInterfaceDefinition(CStringLineReaderW* pReader, STRING_SEPARATORS_W* pSeparators);
    // 0x65D470: the pictures, the button rectangle, the title and the text applied to the controls;
    // the window centred on the screen.
    void RefreshTexts();

private:
    // Value readers of ReadInterfaceDefinition (stdcall free functions of the original): the line's
    // quoted value ""n"", ""a,r,g,b"" (as an ARGB colour), ""x,y"", ""l,t,r,b"", or ""text"" with the
    // escapes \" \n \r \t \\ (other escaped characters are dropped).
    // 0x65D090
    static int     ReadQuotedInteger(CStringProcessW* pLine);
    // 0x65D0C0
    static DWORD   ReadQuotedColor(CStringProcessW* pLine);
    // 0x65D160
    static POINT   ReadQuotedIntegerPair(CStringProcessW* pLine);
    // 0x65D1B0
    static RECT    ReadQuotedIntegerQuad(CStringProcessW* pLine);
    // 0x65D770
    static LWString ReadQuotedEscapedText(CStringProcessW* pLine);

public:
    unsigned char  m_by36C;              // +0x36C (ctor 0; not read)
    unsigned char  m_pad36D[3];          // +0x36D
    CIFWnd*        m_pTitle;             // +0x370 control 14
    CIFTextBox*    m_pText;              // +0x374 control 13
    int            m_nTitleFont;         // +0x378 TitleFont (font index of the main frame)
    DWORD          m_dwTitleColor;       // +0x37C TitleColor
    POINT          m_ptTitle;            // +0x380 TitlePosition
    SIZE           m_sizeTitle;          // +0x388 TitleSize (read, not applied)
    LWString       m_strTitle;           // +0x390 TitleString / TitleStringCode
    int            m_nTextFont;          // +0x3AC TextFont
    DWORD          m_dwTextColor;        // +0x3B0 TextColor
    POINT          m_ptText;             // +0x3B4 TextPosition
    SIZE           m_sizeText;           // +0x3BC TextSize (read, not applied)
    int            m_nTextMargin;        // +0x3C4 TextMargin (read, not applied)
    LWString       m_strText;            // +0x3C8 TextString / TextStringCode
    LString        m_strBackground;      // +0x3E4 PicBG (control 11's picture)
    LString        m_strButtonTexture;   // +0x400 PicButton (control 12's picture)
    RECT           m_rcButton;           // +0x41C ButtonPosition {x, y, cx, cy}
    BOOL           m_bHasButtonRect;     // +0x42C ButtonPosition was given

private:
    CIFEventGate(const CIFEventGate&);            // not defined
    CIFEventGate& operator=(const CIFEventGate&); // not defined
};

C_ASSERT(offsetof(CIFEventGate, m_by36C)            == 0x36C);
C_ASSERT(offsetof(CIFEventGate, m_pTitle)           == 0x370);
C_ASSERT(offsetof(CIFEventGate, m_pText)            == 0x374);
C_ASSERT(offsetof(CIFEventGate, m_nTitleFont)       == 0x378);
C_ASSERT(offsetof(CIFEventGate, m_dwTitleColor)     == 0x37C);
C_ASSERT(offsetof(CIFEventGate, m_ptTitle)          == 0x380);
C_ASSERT(offsetof(CIFEventGate, m_sizeTitle)        == 0x388);
C_ASSERT(offsetof(CIFEventGate, m_strTitle)         == 0x390);
C_ASSERT(offsetof(CIFEventGate, m_nTextFont)        == 0x3AC);
C_ASSERT(offsetof(CIFEventGate, m_dwTextColor)      == 0x3B0);
C_ASSERT(offsetof(CIFEventGate, m_ptText)           == 0x3B4);
C_ASSERT(offsetof(CIFEventGate, m_sizeText)         == 0x3BC);
C_ASSERT(offsetof(CIFEventGate, m_nTextMargin)      == 0x3C4);
C_ASSERT(offsetof(CIFEventGate, m_strText)          == 0x3C8);
C_ASSERT(offsetof(CIFEventGate, m_strBackground)    == 0x3E4);
C_ASSERT(offsetof(CIFEventGate, m_strButtonTexture) == 0x400);
C_ASSERT(offsetof(CIFEventGate, m_rcButton)         == 0x41C);
C_ASSERT(offsetof(CIFEventGate, m_bHasButtonRect)   == 0x42C);
C_ASSERT(sizeof(CIFEventGate) == 0x430);

// 0x00EE9A08: the CIFEventGate runtime-class record (defined in CIFEventGate.cpp).
extern SGWndRuntimeClass g_CIFEventGateRuntimeClass;
