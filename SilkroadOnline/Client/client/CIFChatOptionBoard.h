#pragma once

#include <stddef.h>           // offsetof
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFCheckBox;

// CIFChatOptionBoard (RTTI .?AVCIFChatOptionBoard@@): the message filter panel of the system message
// window (CIFSystemMessage control 50, layout resinfo\ifchatoptionboard.txt): five check boxes
// (controls 10 .. 14) for the system message channels 1 .. 5 (5 also covers channel 7), kept in
// <program dir>\Setting\chop.dat (five bytes) and saved on every click. It swallows its input. sizeof
// 0x380 (the factory CreateObject 0x7A9480 allocates 896 bytes). Runtime-class record 0xEEC128
// (registered at 0xD71700, deleter 0x7A9380), base CIFWnd.
//
// Primary vtable 0xDBB5DC (CIFWnd's 49 slots); overrides:
//   0 0x7A93D0 GetClassMetadataAddress   1 0x7A9470 GetClassMetadataValue   2 0x7A94F0 ~CIFChatOptionBoard
//   3 0x7A93A0 GetSharedDispatchMetadata 10 0x7A95F0 OnCreate               17 0x7A9450 DispatchInputTree
// Secondary (CTextBoard). Message map 0xDBB584: the five check boxes -> SaveOptions 0x7A9510.
class CIFChatOptionBoard : public CIFWnd
{
public:
    enum
    {
        CONTROL_FIRST_FILTER = 10,
        FILTER_COUNT         = 5,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7A93D0): the CIFChatOptionBoard runtime-class record (0xEEC128).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7A9470): the record's +0x0C dword (0xEEC134, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7A93E0 (scalar deleting 0x7A94F0 frees through MemCacheFree).
    virtual ~CIFChatOptionBoard();
    // slot 3 (0x7A93A0): the message map 0xDBB584.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7A95F0): the layout, the check boxes, their saved states. AL=1.
    virtual char OnCreate(int nParam);
    // slot 17 (0x7A9450): every input is taken. 1.
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x7A93B0
    CIFChatOptionBoard();

    // 0x7A9480: factory create entry of the runtime-class record: MemCacheAlloc(0x380) + ctor; NULL
    // when the allocation fails.
    static CIFChatOptionBoard* CreateObject();
    // 0x7A9380: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFChatOptionBoard* pObject);

    // 0x7A9400 .. 0x7A9440 (inline): system message channel nFilter (0 .. 4 = channels 1 .. 5) shown.
    BYTE IsFilterChecked(int nFilter) const;
    // 0x7A9510 (message map, a check box clicked): the five states into Setting\chop.dat.
    void SaveOptions();

public:
    CIFCheckBox*    m_apFilter[FILTER_COUNT];   // +0x36C controls 10 .. 14

private:
    CIFChatOptionBoard(const CIFChatOptionBoard&);            // not defined
    CIFChatOptionBoard& operator=(const CIFChatOptionBoard&); // not defined
};

C_ASSERT(sizeof(CIFChatOptionBoard) == 0x380);
C_ASSERT(offsetof(CIFChatOptionBoard, m_apFilter) == 0x36C);

// 0x00EEC128: the CIFChatOptionBoard runtime-class record (defined in CIFChatOptionBoard.cpp).
extern SGWndRuntimeClass g_CIFChatOptionBoardRuntimeClass;
