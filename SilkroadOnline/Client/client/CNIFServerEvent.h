#pragma once

#include <stddef.h>           // offsetof
#include "CNIFWnd.h"

class CNIFGauge;
class CNIFStatic;
struct SGWndRuntimeClass;

// CNIFServerEvent (RTTI .?AVCNIFServerEvent@@, sriflib): the server event progress window: an icon
// (control 8) whose tooltip is the event's text (SN_SERVER_EVENT_MISSION_<id>), a "%d/%d" progress
// label (586) and a gauge (464), over a drag area covering the window. sizeof 0x360 (factory
// CreateObject 0x7FAAD0 allocates 864 bytes). Runtime-class record 0xEEC8E8 (registered at 0xD73B50),
// base CNIFWnd.
//
// Primary vtable 0xDCF43C (CNIFWnd's layout); overrides:
//   0 0x7FA760 GetClassMetadataAddress   1 0x7FAAC0 GetClassMetadataValue
//   2 0x7FAB40 ~CNIFServerEvent          3 0x7FA720 GetSharedDispatchMetadata
//  43 0x7FAA90 CloseWindow
// Secondary (CNIFTextBoard): 0 0x7FAAB0 dtor thunk.
// Message map 0xDCF3E4 (stored by its dynamic initializer 0xD73B60..): OnBindControls (0x7FA790),
// OnCloseClicked (0x7FAAA0).
class CNIFServerEvent : public CNIFWnd
{
public:
    // --- CNIFWnd slot overrides ---
    // slot 0 (0x7FA760): the CNIFServerEvent runtime-class record (0xEEC8E8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7FAAC0): the record's +0x0C dword (0xEEC8F4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7FA770 (scalar deleting 0x7FAB40 frees through MemCacheFree).
    virtual ~CNIFServerEvent();
    // slot 3 (0x7FA720): the message map 0xDCF3E4.
    virtual void* GetSharedDispatchMetadata();
    // slot 43 (0x7FAA90): hide. 1.
    virtual char CloseWindow();

public:
    // 0x7FA730
    CNIFServerEvent();

    // 0x7FAAD0: factory create entry of the runtime-class record: MemCacheAlloc(0x360) + ctor; NULL
    // when the allocation fails.
    static CNIFServerEvent* CreateObject();
    // 0x7FA700: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFServerEvent* pObject);

    // --- message-map handlers ---
    // 0x7FA790: bind the icon, the label and the gauge (both fills 0) and create the drag area over
    // the window (control 10). 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x7FAAA0: the close button hides the window.
    int  OnCloseClicked();

    // 0x7FA8B0 (CGInterface 0x799B10): event nEventId, dwCurrent of dwMax done.
    void SetEventProgress(int nEventId, DWORD dwCurrent, DWORD dwMax);
    // 0x7FA9B0 (the event packet 0x89DBF0): dwCurrent of the current maximum done.
    void UpdateProgress(DWORD dwCurrent);

private:
    // 0x7FA830: the icon's tooltip is the text SN_SERVER_EVENT_MISSION_<nEventId>.
    void SetEventTooltip(int nEventId);

    enum
    {
        CONTROL_ICON      = 8,
        CONTROL_PROGRESS  = 586,
        CONTROL_GAUGE     = 464,
        CONTROL_DRAG_AREA = 10,
    };

public:
    CNIFWnd*    m_pDragArea;        // +0x348 the CNIFDragableArea over the window (control 10)
    DWORD       m_dw34C;            // +0x34C (not touched)
    CNIFWnd*    m_pIcon;            // +0x350 control 8
    CNIFStatic* m_pProgressText;    // +0x354 control 586
    CNIFGauge*  m_pGauge;           // +0x358 control 464
    DWORD       m_dwMax;            // +0x35C the event's goal (ctor 0)

private:
    CNIFServerEvent(const CNIFServerEvent&);            // not defined
    CNIFServerEvent& operator=(const CNIFServerEvent&); // not defined
};

C_ASSERT(sizeof(CNIFServerEvent) == 0x360);
C_ASSERT(offsetof(CNIFServerEvent, m_pDragArea)     == 0x348);
C_ASSERT(offsetof(CNIFServerEvent, m_pIcon)         == 0x350);
C_ASSERT(offsetof(CNIFServerEvent, m_pGauge)        == 0x358);
C_ASSERT(offsetof(CNIFServerEvent, m_dwMax)         == 0x35C);

// 0x00EEC8E8: the CNIFServerEvent runtime-class record (defined in CNIFServerEvent.cpp).
extern SGWndRuntimeClass g_CNIFServerEventRuntimeClass;
