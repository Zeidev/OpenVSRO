#pragma once

#include <windows.h>          // SIZE
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LMap / LSet / LList / LString

class CGWnd;
class CNIFWnd;
class CNIRMManager;
class IFileManager;

// CNInterfaceResource (sriflib NInterfaceResource.cpp - the source path of its asserts; no vftable, so
// no RTTI; the name follows CInterfaceResource / CNIRMManager): the sriflib (NIF) twin of the CIF
// CInterfaceResource. One global instance, g_NInterfaceResource (0x115DD40, dynamic-init ctor
// 0x4688E0, atexit dtor 0x468B30), sizeof 0x6C. It owns the sriflib resource manager, loads interface
// layout files (".2dt") into windows through CNInterfaceManager, and maps the root windows of the
// loaded layouts by control id (m_interfacemap, the name in the asserts) for the game's interface code
// (GetInterface, ~100 callers).
//
// Not ported: ReplaceInterface 0x469080 (dead in the original; its asserts NInterfaceResource.cpp
// 133/134 name m_interfacemap) and the getter of m_sizeScreen 0x4694F0 (dead).
class CNInterfaceResource
{
public:
    // 0x4688E0
    CNInterfaceResource();
    // 0x468B30: empty the window map and delete the resource manager; then the members.
    ~CNInterfaceResource();

    // 0x469350: create the resource manager on the first call and hand it dwRMHandle and the editor
    // mode; set the editor mode of the interface manager; register the five interface fonts (face
    // pszFontFace, default "GulimChe"); remember the screen size when given. `ret 18h`.
    void Initialize(DWORD_PTR dwRMHandle, BYTE byLanguage, BYTE byImeLanguage, BYTE bEditMode, const SIZE* pScreenSize,
                     const char* pszFontFace);
    // 0x4694D0
    void SetScreenSize(const SIZE* pSize);

    // 0x469020: the root window registered under nId; NULL when none.
    CNIFWnd* GetInterface(DWORD nId);
    // 0x468FA0 (window in EDI, this on the stack): register pWnd under its control id unless the id is
    // taken. true when it was added.
    bool AddInterfaceIfAbsent(CNIFWnd* pWnd);
    // 0x468F80: keep nId registered through ReconcileWindows (add it to m_setKeptIds).
    void KeepInterface(DWORD nId) { m_setKeptIds.insert(nId); }
    // 0x468C50: unregister nId (also from m_setKeptIds) and remove its window tree.
    void RemoveInterface(DWORD nId);
    // 0x468D20: keep only the registered windows whose control id is in m_setKeptIds; remove the
    // window trees of the others.
    void ReconcileWindows();

    // 0x469140: load the layout file pszFile under pParent and register its root windows; returns the
    // first root window (NULL when the layout has none). bKeepOnTop: see ParseInterfaceFile.
    CNIFWnd* LoadInterfaceFile(const char* pszFile, CGWnd* pParent, bool bKeepOnTop);
    // 0x48F3D0 (this in ECX, the returned list in EDX): create the windows of every entry of the layout
    // file pszFile (editor mode: read from disk, entries all under pParent, the manager's records
    // reset first; otherwise: read through m_pFileManager, the first entry under pParent and the others
    // under the first, positioned relative to it). Returns the root windows (game mode only); with
    // bKeepOnTop they are also kept on top by the interface manager. `ret 0Ch`.
    LList<CNIFWnd*>::Type ParseInterfaceFile(const char* pszFile, CGWnd* pParent, bool bKeepOnTop);

public:
    CNIRMManager*                    m_pRMManager;    // +0x00 sriflib resource manager (Initialize)
    LMap<DWORD, CNIFWnd*>::Type      m_interfacemap;  // +0x04 control id -> root window
    LString                          m_str10;         // +0x10 (only the ctor / dtor touch it)
    IFileManager*                    m_pFileManager;  // +0x2C layout file source in game mode (ctor NULL)
    BYTE                             m_bEditMode;     // +0x30 editor mode: layouts from disk (ctor 1)
    BYTE                             m_byLanguage;    // +0x31 (0x115DD71) game language (ctor 0xFF;
                                                      //       Initialize); CNIFEdit: 4 = no IME
    BYTE                             m_byImeLanguage; // +0x32 (0x115DD72) IME language of the composition
                                                      //       branches of CNIFEdit (ctor 0xFF; Initialize)
    BYTE                             m_bBreakAnywhere;// +0x33 (0x115DD73) line-break option of the NIF text
                                                      //       layout: break anywhere, not only after a space (ctor 1)
    SIZE                             m_sizeScreen;    // +0x34 (0x115DD74 / 0x115DD78) screen size (the helper
                                                      //       bubble placement reads it)
    LSet<DWORD>::Type                m_setKeptIds;    // +0x3C ids ReconcileWindows keeps
    DWORD                            m_dw48;          // +0x48 (never initialized or read)
    DWORD                            m_dw4C;          // +0x4C (never initialized or read)
    LString                          m_str50;         // +0x50 (only the ctor / dtor touch it)

private:
    CNInterfaceResource(const CNInterfaceResource&);            // not defined
    CNInterfaceResource& operator=(const CNInterfaceResource&); // not defined
};

C_ASSERT(sizeof(CNInterfaceResource) == 0x6C);
C_ASSERT(offsetof(CNInterfaceResource, m_interfacemap) == 0x04);
C_ASSERT(offsetof(CNInterfaceResource, m_str10)        == 0x10);
C_ASSERT(offsetof(CNInterfaceResource, m_pFileManager) == 0x2C);
C_ASSERT(offsetof(CNInterfaceResource, m_bEditMode)    == 0x30);
C_ASSERT(offsetof(CNInterfaceResource, m_byLanguage)     == 0x31);
C_ASSERT(offsetof(CNInterfaceResource, m_byImeLanguage)  == 0x32);
C_ASSERT(offsetof(CNInterfaceResource, m_bBreakAnywhere) == 0x33);
C_ASSERT(offsetof(CNInterfaceResource, m_sizeScreen)   == 0x34);
C_ASSERT(offsetof(CNInterfaceResource, m_setKeptIds)   == 0x3C);
C_ASSERT(offsetof(CNInterfaceResource, m_str50)        == 0x50);

extern CNInterfaceResource g_NInterfaceResource;   // 0x115DD40
