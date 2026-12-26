#pragma once

#include "CIFWnd.h"

struct SGWndRuntimeClass;

// CIFOption_Quit (RTTI .?AVCIFOption_Quit@@, IFOption_Quit.cpp): the quit question of the option window
// (resinfo\ifoption_quit.txt): quit (to CPSQuit) or cancel; button 11 is shown disabled and greyed.
// Showing it plays the error cue. No own members: sizeof 0x36C (the factory CreateObject 0x6F2B10
// allocates 876 bytes). Runtime-class record 0xEEB0D8 (registered at 0xD6E170, deleter 0x6F29E0), base
// CIFWnd.
//
// Primary vtable 0xDABF34 (CIFWnd's 49 slots); overrides:
//   0 0x6F2A30 GetClassMetadataAddress   1 0x6F2B00 GetClassMetadataValue   2 0x6F2B80 ~CIFOption_Quit
//   3 0x6F2A00 GetSharedDispatchMetadata 10 0x6F2BA0 OnCreate   23 0x6F2A60 SetVisible
// Message map 0xDABEDC: OnKeyUp 0x6F2A90, OnQuit 0x6F2AB0, OnCancel 0x6F2AE0.
class CIFOption_Quit : public CIFWnd
{
public:
    enum
    {
        CONTROL_DISABLED_BUTTON = 11,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6F2A30): the CIFOption_Quit runtime-class record (0xEEB0D8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6F2B00): the record's +0x0C dword (0xEEB0E4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x6F2A40 (scalar deleting 0x6F2B80 frees through MemCacheFree).
    virtual ~CIFOption_Quit();
    // slot 3 (0x6F2A00): the message map 0xDABEDC.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6F2BA0): the layout; button 11 disabled with the disabled picture and grey text. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x6F2A60): CIFWnd's; shown: the "snd_error" cue.
    virtual int SetVisible(unsigned char bVisible);

public:
    // 0x6F2A10
    CIFOption_Quit();

    // 0x6F2B10: factory create entry of the runtime-class record: MemCacheAlloc(0x36C) + ctor; NULL
    // when the allocation fails.
    static CIFOption_Quit* CreateObject();
    // 0x6F29E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFOption_Quit* pObject);

    // --- message-map handlers ---
    // 0x6F2AD0: the disabled button (11): an empty handler.
    void OnDisabledButtonClicked();
    // 0x6F2A90: Esc hides the window. 1 for Esc, else 0.
    int  OnKeyUp(int nKey, int nParam2, int nParam3);
    // 0x6F2AB0: the next process is CPSQuit.
    void OnQuit();
    // 0x6F2AE0: hidden.
    void OnCancel();

private:
    CIFOption_Quit(const CIFOption_Quit&);            // not defined
    CIFOption_Quit& operator=(const CIFOption_Quit&); // not defined
};

C_ASSERT(sizeof(CIFOption_Quit) == 0x36C);

// 0x00EEB0D8: the CIFOption_Quit runtime-class record (defined in CIFOption_Quit.cpp).
extern SGWndRuntimeClass g_CIFOption_QuitRuntimeClass;
