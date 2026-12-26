#pragma once

#include <stddef.h>           // offsetof
#include "CNIFMainFrame.h"

class CNIFEdit;
struct SCollectionBookItem;

// CNIFCollectionItemStoryWnd (RTTI .?AVCNIFCollectionItemStoryWnd@@, sriflib): the story window of one
// collection book item (res_ui\nifcollectionitemstory.2dt, loaded by CNIFCollectionWnd under the
// interface root): the item's name, its picture and its story text in a read-only multi-line edit.
// Own members +0x798..+0x7A3, sizeof 0x7A4 (factory CreateObject 0x588DF0 allocates 1956 bytes).
// Runtime-class record 0xEE8190 (registered at 0xD66880), base CNIFMainFrame.
//
// Primary vtable 0xD8DC4C (CNIFMainFrame's layout); overrides:
//   0 0x588CF0 GetClassMetadataAddress   1 0x588DE0 GetClassMetadataValue
//   2 0x588E60 ~CNIFCollectionItemStoryWnd  3 0x588CB0 GetSharedDispatchMetadata
// Message map 0xD8DBF8, stored by its dynamic initializer: OnKeyDown (0x588DB0),
// OnBindControls (0x588D20), OnCloseClicked (0x588DA0).
class CNIFCollectionItemStoryWnd : public CNIFMainFrame
{
public:
    // --- CNIFMainFrame slot overrides ---
    // slot 0 (0x588CF0): the CNIFCollectionItemStoryWnd runtime-class record (0xEE8190).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x588DE0): the record's +0x0C dword (0xEE819C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x588D00 (scalar deleting 0x588E60 frees through MemCacheFree).
    virtual ~CNIFCollectionItemStoryWnd();
    // slot 3 (0x588CB0): the message map 0xD8DBF8.
    virtual void* GetSharedDispatchMetadata();

public:
    // 0x588CC0
    CNIFCollectionItemStoryWnd();

    // 0x588DF0: factory create entry of the runtime-class record: MemCacheAlloc(0x7A4) + ctor; NULL
    // when the allocation fails.
    static CNIFCollectionItemStoryWnd* CreateObject();
    // 0x588C90: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCollectionItemStoryWnd* pObject);

    // 0x588E80 (CNIFCollectionWnd::ShowItemStory): show pItem: the name of its object, its picture
    // and its story text. NULL changes nothing.
    void ShowItem(const SCollectionBookItem* pItem);

    // --- message-map handlers ---
    // 0x588D20: bind the three controls; the story edit is read-only multi-line, 12 pixels narrower
    // than its frame. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);
    // 0x588DA0: hide the window.
    void OnCloseClicked();
    // 0x588DB0: Esc hides the window (handled); other keys are not handled.
    int  OnKeyDown(int nKey, int nArg2, int nArg3);

private:
    enum
    {
        CONTROL_STORY = 14,
        CONTROL_NAME  = 27,
        CONTROL_ICON  = 28
    };

public:
    CNIFWnd*  m_pName;    // +0x798 control 27
    CNIFWnd*  m_pIcon;    // +0x79C control 28
    CNIFEdit* m_pStory;   // +0x7A0 control 14 (not set by the constructor)

private:
    CNIFCollectionItemStoryWnd(const CNIFCollectionItemStoryWnd&);            // not defined
    CNIFCollectionItemStoryWnd& operator=(const CNIFCollectionItemStoryWnd&); // not defined
};

C_ASSERT(sizeof(CNIFCollectionItemStoryWnd) == 0x7A4);
C_ASSERT(offsetof(CNIFCollectionItemStoryWnd, m_pName)  == 0x798);
C_ASSERT(offsetof(CNIFCollectionItemStoryWnd, m_pStory) == 0x7A0);

// 0x00EE8190: the CNIFCollectionItemStoryWnd runtime-class record (defined in the .cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFCollectionItemStoryWndRuntimeClass;
