#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "CIFStatic.h"

// CIFConfirmbox (RTTI .?AVCIFConfirmbox@@, source IFConfirmbox.cpp): the full-screen confirmation box
// of the login screen. A CIFStatic darkened by an overlay colour, built from resinfo\ifconfirmbox.txt:
// section "Create" (child 2, the box) and "MainBox" inside it - an image (child 4, a CIFBltImage that
// shows a server-sent compressed bitmap), labels 3 / 5, an edit (child 6) and the OK button (child 7).
// OK or Enter sends the typed text to the server once (the network interface's slot 30) and disables
// the box. sizeof 0x384 (the factory CreateObject 0x62CB50 allocates 900 bytes; registration at
// 0xD6A460 records 0x384). Runtime-class record 0xEE940C (registered under CIFStatic's 0xEE9720).
//
// Primary vtable 0xD9A44C (52 slots = CIFStatic's, no new ones); overrides:
//   0 0x62CA80 GetClassMetadataAddress   1 0x62CB40 GetClassMetadataValue   2 0x62CBC0 ~CIFConfirmbox
//   3 0x62CA40 GetSharedDispatchMetadata 10 0x62CD10 OnCreate
// Secondary (CTextBoard, 0xD9A404): only slot 0 0x62CB30 (dtor thunk).
class CIFConfirmbox : public CIFStatic
{
public:
    // --- CIFStatic slot overrides ---
    // slot 0 (0x62CA80): the CIFConfirmbox runtime-class record (0xEE940C).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x62CB40): the record's +0x0C dword (its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x62CA90 (scalar deleting 0x62CBC0 frees through MemCacheFree).
    virtual ~CIFConfirmbox();
    // slot 3 (0x62CA40): the CIFConfirmbox message map (0xD9A3F4).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x62CD10): build the box from its layout: screen-sized and darkened, the "Create"
    // section, the box (child 2) centred (a 398 x 234 box), its "MainBox" section, the label / button
    // font masks, and the edit style. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x62CA50
    CIFConfirmbox();

    // 0x62CB50: factory create entry of the runtime-class record: MemCacheAlloc(0x384) + ctor; NULL
    // when the allocation fails.
    static CIFConfirmbox* CreateObject();
    // 0x62CA20: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFConfirmbox* pObject);

    // --- message-map handlers (entries of the 0xD9A3F4 map) ---
    // 0x62CE80: WM_CHAR: Enter submits once; other characters are not handled (0). After the submit
    // every character counts as handled.
    int   OnChar(int nChar, int nRepeat, int nFlags);
    // 0x62CBE0: command 1 of child 7 (the OK button): send the edit text to the server and disable
    // the box.
    void  SubmitInput();

    // 0x62CAB0: show the server's compressed bitmap in the image (child 4). The argument names follow
    // CPSTitle's call (the confirmation-code picture of notification 0x1002).
    char  LoadConfirmationBitmap(int nWidth, int nHeight, int nPackedSize, size_t nDataSize, const BYTE* pData);
    // 0x62CAF0: empty the edit, give it the focus, and allow a new submit.
    void  ResetInput();

    enum
    {
        CONTROL_BOX     = 2,
        CONTROL_LABEL3  = 3,
        CONTROL_IMAGE   = 4,
        CONTROL_LABEL5  = 5,
        CONTROL_EDIT    = 6,
        CONTROL_OK      = 7,
    };

public:
    unsigned char m_bSubmitted;   // +0x380 the text was sent (Enter is swallowed until ResetInput)
    unsigned char m_pad381[3];    // +0x381

private:
    CIFConfirmbox(const CIFConfirmbox&);            // not defined
    CIFConfirmbox& operator=(const CIFConfirmbox&); // not defined
};

C_ASSERT(sizeof(CIFConfirmbox) == 0x384);
C_ASSERT(offsetof(CIFConfirmbox, m_bSubmitted) == 0x380);

// 0x00EE940C: the CIFConfirmbox runtime-class record (defined in CIFConfirmbox.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFConfirmboxRuntimeClass;
