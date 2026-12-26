#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LVector, LList, LWString
#include "CNIFFrame.h"

class CNIFStatic;
class CNIFScrollBar;
class CNIFBlockSlot;
class CIFMessageBox;

// CNIFBlockWnd (RTTI .?AVCNIFBlockWnd@@, sriflib, NIFBlockWnd.cpp): the chat block (ignore) list of the
// community window. Two tabs: tab 395 the characters blocked on the server for this session (at most 20,
// kept in step with the server's block / unblock answers), tab 396 the characters blocked on this PC
// (saved to Setting\SRChattingBlockingList.dat). A page of CNIFBlockSlot rows with a scroll bar (338),
// the count label (18), the add button (an input box asks for the name) and the delete button (a
// confirmation box for the selected row). Own members +0x78C..+0x7F7, sizeof 0x7F8 (factory CreateObject
// 0x588060 allocates 2040 bytes). Runtime-class record 0xEE8150 (registered at 0xD666A0), base CNIFFrame.
//
// Primary vtable 0xD8D884 (CNIFFrame's 51-slot layout); overrides:
//   0 0x586670 GetClassMetadataAddress   1 0x586690 GetClassMetadataValue   2 0x586A80 ~CNIFBlockWnd
//   3 0x5852F0 GetSharedDispatchMetadata 36 0x587740 OnMouseWheel
// Secondary (CNIFTextBoard): only the destructor thunk.
// Message map 0xD8D6D4 (base CNIFWnd's 0xE15F38, entries 0xEB0A70), stored by the dynamic initializer
// 0xD666D0: OnBindControls (0x587A50), OnTabClicked (0x587830, two entries), OnAddClicked (0x5855E0),
// OnDeleteClicked (0x585F90), OnScrollChanged (0x587550), OnInputBoxResult (0x588AC0),
// OnSimpleMsgBoxResult (0x5880D0).
class CNIFBlockWnd : public CNIFFrame
{
public:
    // --- CNIFFrame slot overrides ---
    // slot 0 (0x586670): the CNIFBlockWnd runtime-class record (0xEE8150).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x586690): the record's +0x0C dword (0xEE815C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x5865B0 (scalar deleting 0x586A80 frees through MemCacheFree).
    virtual ~CNIFBlockWnd();
    // slot 3 (0x5852F0): the message map 0xD8D6D4.
    virtual void* GetSharedDispatchMetadata();
    // slot 36 (0x587740): the wheel scrolls the list by one step, the rows are refreshed; handled.
    virtual int OnMouseWheel(int nKeys, int nDelta, int x, int y);

public:
    // 0x587980
    CNIFBlockWnd();

    // 0x588060: factory create entry of the runtime-class record: MemCacheAlloc(0x7F8) + ctor; NULL
    // when the allocation fails.
    static CNIFBlockWnd* CreateObject();
    // 0x5852B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFBlockWnd* pObject);

    // 0x587080: select the row pSlot (NULL: none): every row gets the plain bar, the selected one the
    // highlighted bar; its name is kept as the selected name.
    void SetSelectedSlot(CNIFBlockSlot* pSlot);
    // 0x588210: take pSlot as one of the list's rows (the row vector is rebuilt from the row list).
    void RegisterSlot(CNIFBlockSlot* pSlot);
    // 0x5871D0 (chat filter 0x876810): strName is on the PC block list.
    bool IsPermanentlyBlocked(const LWString& strName) const;
    // 0x5887E0 (packet handler 0x89C3A0): the server answered a block request: byOp 1 blocked *pName
    // (added to the session list unless already there), byOp 2 unblocked it.
    void OnServerBlockResult(BYTE byOp, const LWString* pName);
    // 0x5883A0 (also packet handler 0x8AAAF0): add strName to the session list.
    void AddSessionName(LWString strName);
    // 0x588410 (also the chat command 0x7ADF70): add strName to the PC list after checking it (a
    // leading '*' is skipped for the check) and that it is not there yet; prints the result.
    void AddPermanentName(LWString strName);
    // 0x587CF0 (also the chat command 0x7ADF70): remove strName from the PC list, print it, clear the
    // selection.
    void RemovePermanentName(LWString strName);
    // 0x586EC0 (also CGInterface 0x7779C0): write the PC list to Setting\SRChattingBlockingList.dat.
    void SavePermanentList();
    // 0x588900 (CGInterface 0x7779A0): read the PC list back from that file.
    void LoadPermanentList();

    // --- message-map handlers ---
    // 0x587A50: bind the count label and the scroll bar, open the session tab; 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x587830: tab 395 shows the session list, tab 396 the PC list (with their help tooltips).
    void OnTabClicked();
    // 0x5855E0: the add button: an input box for the name (kind 81 session / 60 PC).
    void OnAddClicked();
    // 0x585F90: the delete button: confirm the removal of the selected name (kind 82 session / 61 PC).
    void OnDeleteClicked();
    // 0x587550: the scroll position changed: refresh the rows and keep the selected name highlighted.
    void OnScrollChanged(int nUnused1, int nUnused2);
    // 0x588AC0: the input box closed; "ok" adds the typed name (PC list) or sends the block request.
    int  OnInputBoxResult(CIFMessageBox* pBox, int nResult);
    // 0x5880D0: the confirmation box closed; "yes" removes the selected name (PC list) or sends the
    // unblock request.
    int  OnSimpleMsgBoxResult(DWORD wParam, int nResult);

private:
    enum
    {
        CONTROL_COUNT       = 18,
        CONTROL_LIST_TITLE  = 336,
        CONTROL_HELP        = 337,
        CONTROL_SCROLL_BAR  = 338,
        CONTROL_TAB_SESSION = 395,
        CONTROL_TAB_PC      = 396
    };
    enum { TAB_SESSION = 0, TAB_PC = 1 };
    enum
    {
        BOX_KIND_ADD_PC         = 60,
        BOX_KIND_DELETE_PC      = 61,
        BOX_KIND_ADD_SESSION    = 81,
        BOX_KIND_DELETE_SESSION = 82
    };
    enum { BLOCK_OP_BLOCK = 1, BLOCK_OP_UNBLOCK = 2 };
    enum { MAX_SESSION_NAMES = 20 };

    // 0x585300: schedule the delete of the open input box.
    void DestroyInputBox();
    // 0x586AA0: fill the rows from the shown tab's list at the scroll position, set the list title and
    // the count label.
    void RefreshRows();
    // 0x5877A0: the scroll range for the shown tab's list, then the rows.
    void UpdateScrollRange();
    // 0x587AF0: remove strName from the session list.
    void RemoveSessionName(LWString strName);

public:
    CNIFStatic*                     m_pCount;             // +0x78C control 18
    CNIFScrollBar*                  m_pScrollBar;         // +0x790 control 338
    BYTE                            abyReserved794[1];
    BYTE                            m_byTab;              // +0x795 TAB_SESSION / TAB_PC
    BYTE                            abyReserved796[2];
    CIFMessageBox*                  m_pInputBox;          // +0x798 the open add-name box
    CNIFBlockSlot*                  m_pSelectedSlot;      // +0x79C
    LWString                        m_strSelectedName;    // +0x7A0
    LList<CNIFBlockSlot*>::Type     m_listSlots;          // +0x7BC the registered rows
    LVector<CNIFBlockSlot*>::Type   m_vecSlots;           // +0x7C8 the rows, last registered first
    LVector<LWString>::Type         m_vecSessionNames;    // +0x7D8 blocked on the server
    LVector<LWString>::Type         m_vecPermanentNames;  // +0x7E8 blocked on this PC

private:
    CNIFBlockWnd(const CNIFBlockWnd&);            // not defined
    CNIFBlockWnd& operator=(const CNIFBlockWnd&); // not defined
};

C_ASSERT(sizeof(CNIFBlockWnd) == 0x7F8);
C_ASSERT(offsetof(CNIFBlockWnd, m_pCount)            == 0x78C);
C_ASSERT(offsetof(CNIFBlockWnd, m_pScrollBar)        == 0x790);
C_ASSERT(offsetof(CNIFBlockWnd, m_byTab)             == 0x795);
C_ASSERT(offsetof(CNIFBlockWnd, m_pInputBox)         == 0x798);
C_ASSERT(offsetof(CNIFBlockWnd, m_pSelectedSlot)     == 0x79C);
C_ASSERT(offsetof(CNIFBlockWnd, m_strSelectedName)   == 0x7A0);
C_ASSERT(offsetof(CNIFBlockWnd, m_listSlots)         == 0x7BC);
C_ASSERT(offsetof(CNIFBlockWnd, m_vecSlots)          == 0x7C8);
C_ASSERT(offsetof(CNIFBlockWnd, m_vecSessionNames)   == 0x7D8);
C_ASSERT(offsetof(CNIFBlockWnd, m_vecPermanentNames) == 0x7E8);

// 0x00EE8150: the CNIFBlockWnd runtime-class record (defined in CNIFBlockWnd.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFBlockWndRuntimeClass;
