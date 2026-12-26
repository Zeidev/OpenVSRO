#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap, LWString
#include "CIFMainFrame.h"

struct SGWndRuntimeClass;
class CIF_NPCTalk;

// CIF_NPCWindow (RTTI .?AVCIF_NPCWindow@@, IF_NPCWindow.cpp): the NPC window, interface window 30
// (resinfo\if_npcwindow.txt). A caption frame around the talk panel CIF_NPCTalk (control 10) that
// shows the dialog text and the menu of the NPC the player talks with; it keeps the NPC (reference
// object and unique id) and the storage windows of the other servers it opened (unity-server
// storage, one CIFStorageRoom per server id). Closing the window tells the server the talk ended.
// sizeof 0x7D8 (the factory CreateObject 0x705C70 allocates 2008 bytes). Runtime-class record
// 0xEEB1BC (registered at 0xD6E640, deleter 0x703F90), base CIFMainFrame.
//
// Primary vtable 0xDAF0DC (CIFMainFrame's 50 slots); overrides:
//   0 0x705B80 GetClassMetadataAddress   1 0x705BA0 GetClassMetadataValue   2 0x705C50 ~CIF_NPCWindow
//  10 0x704B40 OnCreate                 23 0x704100 SetVisible             43 0x7040B0 CloseWindow
// Secondary (CTextBoard, 0xDAF094): only slot 0 (dtor thunk). No own message map (CIFMainFrame's).
class CIF_NPCWindow : public CIFMainFrame
{
public:
    // --- CIFMainFrame slot overrides ---
    // slot 0 (0x705B80): the CIF_NPCWindow runtime-class record (0xEEB1BC).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x705BA0): the record's +0x0C dword (0xEEB1C8, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x705AE0 (scalar deleting 0x705C50 frees through MemCacheFree).
    virtual ~CIF_NPCWindow();
    // slot 10 (0x704B40): CIFMainFrame::OnCreate, the layout (talk panel 10), then window mode 1. AL=1.
    virtual char OnCreate(int nParam);
    // slot 23 (0x704100): hiding the window also closes the fortress windows (300..304), the windows
    // 185 / 186, the trade information window (159) and the NIF interface 214; then CIFWnd's.
    virtual int SetVisible(unsigned char bVisible);
    // slot 43 (0x7040B0): while the talk panel is shown the server is told the talk ended (request
    // 0x7046 must be free; otherwise the window stays open, AL=0); then CIFWnd::CloseWindow.
    virtual char CloseWindow();

public:
    // 0x705BB0
    CIF_NPCWindow();

    // 0x705C70: factory create entry of the runtime-class record: MemCacheAlloc(0x7D8) + ctor; NULL
    // when the allocation fails.
    static CIF_NPCWindow* CreateObject();
    // 0x703F90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIF_NPCWindow* pObject);

    // --- the NPC ---
    // 0x704620: the window talks with the object dwUniqueId: its reference id is kept and its name
    // (a CICNPC: the character record's name; a CITeleportGate: its own record's) is the title.
    void SetNpcUniqueId(DWORD dwUniqueId);
    // 0x7045F0: the title text.
    void SetNpcName(const LWString& strName);
    // 0x704050: the localized name of the NPC (its character record's name key).
    const LWString* GetNpcName();
    // 0x7040A0 (inlined): the reference object id of the NPC.
    DWORD GetNpcRefObjId() const      { return m_dwNpcRefObjId; }
    // 0x704080 (inlined; the original copies it to an out parameter): the unique id of the NPC.
    DWORD GetNpcUniqueId() const      { return m_dwNpcUniqueId; }
    // 0x703FC0 (inlined): the talk panel.
    CIF_NPCTalk* GetTalk() const      { return m_pTalk; }

    // 0x703FF0: the talk panel is hidden; mode 1 shows it again (mode 0 asserts: no mode).
    void SetWindowMode(int nMode);

    // --- the storage windows of the other servers ---
    // 0x7054C0: create the storage window of the server wServerId (a CIFStorageRoom under the
    // interface, control 82): its title names the server, it sits 50 pixels right of this window,
    // hidden; it is remembered under the server id and the storage window (19) gets the "total"
    // title.
    void CreateStorageWindow(WORD wServerId);
    // 0x7057F0: the first shown storage window; NULL.
    CIFWnd* FindVisibleStorageWindow();
    // 0x705860: the storage window of the server wServerId; NULL.
    CIFWnd* FindStorageWindow(WORD wServerId);
    // 0x7058C0: hide every storage window.
    void HideStorageWindows();
    // 0x705930: forget the storage window of the server wServerId (the window is not deleted).
    void RemoveStorageWindow(WORD wServerId);

    enum
    {
        CONTROL_TALK          = 10,
        CONTROL_STORAGE_ROOM  = 82,     // the control id of the server storage windows
        WINDOW_MODE_NONE      = 0,
        WINDOW_MODE_TALK      = 1,
    };

public:
    int                                 m_nWindowMode;      // +0x7BC (1; not read)
    DWORD                               m_dwNpcRefObjId;    // +0x7C0 the NPC's reference object id
    DWORD                               m_dwNpcUniqueId;    // +0x7C4 the NPC's unique id
    CIF_NPCTalk*                        m_pTalk;            // +0x7C8 control 10
    LMap<WORD, CIFWnd*>::Type           m_mapStorageWnds;   // +0x7CC the storage windows by server id

private:
    CIF_NPCWindow(const CIF_NPCWindow&);            // not defined
    CIF_NPCWindow& operator=(const CIF_NPCWindow&); // not defined
};

C_ASSERT(sizeof(CIF_NPCWindow) == 0x7D8);
C_ASSERT(offsetof(CIF_NPCWindow, m_nWindowMode)    == 0x7BC);
C_ASSERT(offsetof(CIF_NPCWindow, m_dwNpcRefObjId)  == 0x7C0);
C_ASSERT(offsetof(CIF_NPCWindow, m_dwNpcUniqueId)  == 0x7C4);
C_ASSERT(offsetof(CIF_NPCWindow, m_pTalk)          == 0x7C8);
C_ASSERT(offsetof(CIF_NPCWindow, m_mapStorageWnds) == 0x7CC);

// 0x00EEB1BC: the CIF_NPCWindow runtime-class record (defined in CIF_NPCWindow.cpp).
extern SGWndRuntimeClass g_CIF_NPCWindowRuntimeClass;
