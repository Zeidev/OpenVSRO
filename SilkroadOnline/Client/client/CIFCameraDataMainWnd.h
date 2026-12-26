#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include "CIFWnd.h"

class CCamerWorkingObject;

class CIObject;
struct SGWndRuntimeClass;

// CIFCameraDataMainWnd (RTTI .?AVCIFCameraDataMainWnd@@): the key list buttons of the console's free
// camera tool ("resinfo\ifcameradatamainwnd.txt"): Next (1000), Previous (1001) and Delete (1002)
// walk / remove the keys of the tool camera's path, Draw (1003) toggles the path's preview drawing.
// The console creates it next to CIFCameraDataWnd and hands it that window's camera object.
// sizeof 0x370 (the factory CreateObject 0x535B10 allocates 880 bytes). Runtime-class record
// 0xEE77F8 (registered at 0xD65710, deleter 0x5359E0), base CIFWnd.
//
// Primary vtable 0xD872CC (CIFWnd's 49 slots); overrides:
//   0 0x535A40 GetClassMetadataAddress   1 0x535B00 GetClassMetadataValue   2 0x535B80 ~CIFCameraDataMainWnd
//   3 0x535A00 GetSharedDispatchMetadata 10 0x535BA0 OnCreate
// Message map 0xD87278 (base CIFWnd's 0xD9E6CC, entries 0xEAF4F0, handlers stored by the dynamic
// initializer 0xD65720): message 1 (click) MSGSIG 0xC of control 1000 -> OnNextClicked (0x535A80),
// 1001 -> OnPreviousClicked (0x535AA0), 1002 -> OnDeleteClicked (0x535AC0), 1003 -> OnDrawClicked
// (0x535AE0).
class CIFCameraDataMainWnd : public CIFWnd
{
public:
    enum
    {
        CONTROL_NEXT     = 1000,
        CONTROL_PREVIOUS = 1001,
        CONTROL_DELETE   = 1002,
        CONTROL_DRAW     = 1003,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x535A40): the CIFCameraDataMainWnd runtime-class record (0xEE77F8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x535B00): the record's +0x0C dword (0xEE7804, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x535A50 (scalar deleting 0x535B80 frees through MemCacheFree).
    virtual ~CIFCameraDataMainWnd();
    // slot 3 (0x535A00): the CIFCameraDataMainWnd message map (0xD87278).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x535BA0): the "Create" controls of "resinfo\ifcameradatamainwnd.txt", the four button
    // captions, the window moved 160 px left of the screen's right edge and 400 px above its bottom.
    // AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x535A10
    CIFCameraDataMainWnd();

    // 0x535B10: factory create entry of the runtime-class record: MemCacheAlloc(0x370) + ctor; NULL
    // when the allocation fails.
    static CIFCameraDataMainWnd* CreateObject();
    // 0x5359E0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCameraDataMainWnd* pObject);

    // --- message-map handlers (nothing without a camera object) ---
    // 0x535A80: the path's next key becomes current.
    void OnNextClicked();
    // 0x535AA0: the path's previous key becomes current.
    void OnPreviousClicked();
    // 0x535AC0: the current key removed.
    void OnDeleteClicked();
    // 0x535AE0: the camera object's path drawing toggled (once its debug mesh exists).
    void OnDrawClicked();

    // 0x535A70: the camera object the buttons work on (CIFCameraDataWnd's).
    void SetCameraObject(CCamerWorkingObject* pCameraObject) { m_pCameraObject = pCameraObject; }

public:
    CCamerWorkingObject* m_pCameraObject;   // +0x36C the tool camera (not owned)

private:
    CIFCameraDataMainWnd(const CIFCameraDataMainWnd&);            // not defined
    CIFCameraDataMainWnd& operator=(const CIFCameraDataMainWnd&); // not defined
};

C_ASSERT(offsetof(CIFCameraDataMainWnd, m_pCameraObject) == 0x36C);
C_ASSERT(sizeof(CIFCameraDataMainWnd) == 0x370);

// 0x00EE77F8: the CIFCameraDataMainWnd runtime-class record (defined in CIFCameraDataMainWnd.cpp).
extern SGWndRuntimeClass g_CIFCameraDataMainWndRuntimeClass;
