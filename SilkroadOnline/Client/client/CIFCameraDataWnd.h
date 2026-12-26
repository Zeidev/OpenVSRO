#pragma once

#include <windows.h>
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LVector
#include "CIFWnd.h"

class CCamerWorkingObject;

class CIObject;
struct SGWndRuntimeClass;

// CIFCameraDataWnd (RTTI .?AVCIFCameraDataWnd@@): the key editor of the console's free camera tool
// ("resinfo\ifcameradatawnd.txt"). It owns the tool camera (a CCamerWorkingObject entity, created at
// the game camera's region / focus point / angles) and shows a key's data in edit fields: time (100),
// in-time (110), region x / y (101 / 102), focus point (103..105), pitch / yaw / roll (106..108) and
// distance (109). OK (1000) appends the fields as a new key of the camera's path, APPLY (1001) puts
// the game camera there.
// sizeof 0x3A8 (the factory CreateObject 0x537200 allocates 936 bytes). Runtime-class record
// 0xEE7818 (registered at 0xD657E0, deleter 0x535CA0), base CIFWnd.
//
// Primary vtable 0xD87474 (CIFWnd's 49 slots); overrides:
//   0 0x536900 GetClassMetadataAddress   1 0x536920 GetClassMetadataValue   2 0x536960 ~CIFCameraDataWnd
//   3 0x535CC0 GetSharedDispatchMetadata 10 0x5372E0 OnCreate              11 0x535CD0 OnDestroy
// Message map 0xD87404 (base CIFWnd's 0xD9E6CC, entries 0xEAF600, handlers stored by the dynamic
// initializer 0xD657F0): message 1 (click) MSGSIG 0xC of control 1000 -> OnOkClicked (0x536FB0),
// 1001 -> OnApplyClicked (0x536450).
class CIFCameraDataWnd : public CIFWnd
{
public:
    enum
    {
        CONTROL_TITLE        = 1,
        CONTROL_LABEL_TIME   = 10,
        CONTROL_LABEL_REGION = 11,
        CONTROL_LABEL_POS    = 12,
        CONTROL_LABEL_ROT    = 13,
        CONTROL_LABEL_INTIME = 14,
        CONTROL_TIME         = 100,
        CONTROL_REGION_X     = 101,
        CONTROL_REGION_Y     = 102,
        CONTROL_POS_X        = 103,   // .. 105
        CONTROL_PITCH        = 106,   // .. 108 pitch, yaw, roll
        CONTROL_DISTANCE     = 109,
        CONTROL_INTIME       = 110,
        CONTROL_OK           = 1000,
        CONTROL_APPLY        = 1001,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x536900): the CIFCameraDataWnd runtime-class record (0xEE7818).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x536920): the record's +0x0C dword (0xEE7824, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5368A0 (scalar deleting 0x536960 frees through MemCacheFree).
    virtual ~CIFCameraDataWnd();
    // slot 3 (0x535CC0): the CIFCameraDataWnd message map (0xD87404).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x5372E0): the "Create" controls of "resinfo\ifcameradatawnd.txt" with their captions
    // (all kept in m_vecControls), the window 410 px left of the screen's right edge and 280 px above
    // its bottom, the tool camera created at the game camera's place; the window closed. AL=1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x535CD0): the tool camera destroyed. AL=1.
    virtual char OnDestroy();

public:
    // 0x537100
    CIFCameraDataWnd();

    // 0x537200: factory create entry of the runtime-class record: MemCacheAlloc(0x3A8) + ctor; NULL
    // when the allocation fails.
    static CIFCameraDataWnd* CreateObject();
    // 0x535CA0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFCameraDataWnd* pObject);

    // --- message-map handlers ---
    // 0x536FB0: time and in-time read from their fields and the shown key appended to the camera's
    // path; when its time repeats the last key's, a message box ("'Time' is the same as before").
    // Otherwise the window is closed and the key data and the input fields emptied (the in-time is
    // kept).
    void OnOkClicked();
    // 0x536450: the region, focus point and angles read from the fields and given to the game camera.
    void OnApplyClicked();

    // 0x535EA0: show a key: the region, focus point and pitch / yaw / roll / distance stored and
    // written into the fields with the path's last key time and the in-time.
    void SetCameraData(const WORD* pwRegionId, const D3DXVECTOR3* pvLookAt, const float* pafTrack);
    // 0x535D00: the tool camera.
    CCamerWorkingObject* GetCameraObject() const { return m_pCameraObject; }

public:
    float                       m_fInTime;        // +0x36C (field 110)
    float                       m_fTime;          // +0x370 (field 100)
    WORD                        m_wRegionId;      // +0x374 x in the low byte (101), y in the high (102)
    WORD                        m_pad376;         // +0x376
    D3DXVECTOR3                 m_vLookAt;        // +0x378 (103..105)
    float                       m_afTrack[4];     // +0x384 pitch, yaw, roll (106..108), distance (109)
    LVector<CIFWnd*>::Type      m_vecControls;    // +0x394 the captioned and input controls (OnCreate)
    CCamerWorkingObject*        m_pCameraObject;  // +0x3A4 the tool camera (owned
                                                  //        through the entity manager)

private:
    CIFCameraDataWnd(const CIFCameraDataWnd&);            // not defined
    CIFCameraDataWnd& operator=(const CIFCameraDataWnd&); // not defined
};

C_ASSERT(offsetof(CIFCameraDataWnd, m_fInTime)       == 0x36C);
C_ASSERT(offsetof(CIFCameraDataWnd, m_fTime)         == 0x370);
C_ASSERT(offsetof(CIFCameraDataWnd, m_wRegionId)     == 0x374);
C_ASSERT(offsetof(CIFCameraDataWnd, m_vLookAt)       == 0x378);
C_ASSERT(offsetof(CIFCameraDataWnd, m_afTrack)       == 0x384);
C_ASSERT(offsetof(CIFCameraDataWnd, m_vecControls)   == 0x394);
C_ASSERT(offsetof(CIFCameraDataWnd, m_pCameraObject) == 0x3A4);
C_ASSERT(sizeof(CIFCameraDataWnd) == 0x3A8);

// 0x00EE7818: the CIFCameraDataWnd runtime-class record (defined in CIFCameraDataWnd.cpp).
extern SGWndRuntimeClass g_CIFCameraDataWndRuntimeClass;
