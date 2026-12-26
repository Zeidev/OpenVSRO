#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LString, LWString
#include "CNIFSlot.h"
#include "SIFVertex.h"

struct SCollectionBookItem;

// CNIFCollectionItemSlot (RTTI .?AVCNIFCollectionItemSlot@@, sriflib): one cell of the collection
// book's item grid (CNIFCollectionWnd, the cell's grandparent): the item's picture (control 1002, the
// item's name as tooltip) and a 13-frame highlight animation (control 1003, the frames of
// com_collection_effect.ddj played by timer 10). A left press on a filled cell opens the item's story
// window. sizeof 0x838 (the factory CreateObject 0x58A430 allocates 2104 bytes). Runtime-class record
// 0xEE8210 (registered at 0xD66B70), base CNIFSlot.
//
// Primary vtable 0xD8DFFC (CNIFSlot's layout); overrides:
//   0 0x589430 GetClassMetadataAddress   1 0x589FB0 GetClassMetadataValue
//   2 0x58A020 ~CNIFCollectionItemSlot   3 0x589400 GetSharedDispatchMetadata
//   5 0x589480 OnTimer                   17 0x589520 DispatchInputTree
// Message map 0xD8DE80, stored by its dynamic initializer: one handler, OnBindControls
// (0x58E8B0).
class CNIFCollectionItemSlot : public CNIFSlot
{
public:
    // --- CNIFSlot slot overrides ---
    // slot 0 (0x589430): the CNIFCollectionItemSlot runtime-class record (0xEE8210).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x589FB0): the record's +0x0C dword (0xEE821C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x589410 (scalar deleting 0x58A020 frees through MemCacheFree).
    virtual ~CNIFCollectionItemSlot();
    // slot 3 (0x589400): the message map 0xD8DE80.
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x589480): timer 10 shows the next highlight frame; after the 13th the effect hides and
    // the timer stops.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 17 (0x589520): a left press on a filled cell opens the item's story window
    // (CNIFCollectionWnd::ShowItemStory). Always taken (1).
    virtual char DispatchInputTree(MSG* pMsg);

public:
    // 0x589FE0
    CNIFCollectionItemSlot();

    // 0x58A430: factory create entry of the runtime-class record: MemCacheAlloc(0x838) + ctor; NULL
    // when the allocation fails.
    static CNIFCollectionItemSlot* CreateObject();
    // 0x5892B0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CNIFCollectionItemSlot* pObject);

    // 0x589440 (inline in the index)
    void SetItem(const SCollectionBookItem* pItem) { m_pItem = pItem; }
    // 0x589450 (inline in the index)
    const SCollectionBookItem* GetItem() const { return m_pItem; }
    // 0x589460: show the highlight effect and start its animation (timer 10, 100 ms a frame).
    void StartHighlightAnimation();
    // 0x58B6D0: the picture strTexture; a non-empty strTooltipKey gives the picture the tooltip of
    // that text key, an empty one removes it. The highlight effect hides.
    void SetPicture(const LString& strTexture, const LWString& strTooltipKey);

    // --- message-map handler ---
    // 0x58E8B0: register the cell with the collection window (CNIFCollectionWnd::RegisterItemSlot),
    // bind the picture and the effect, let control 1001 pass the mouse through, cut the highlight
    // frames out of the effect texture (frame 0 shown), the effect hidden. 0.
    int  OnBindControls(const int* pInfo, const void* pArgument);

private:
    enum
    {
        CONTROL_MOUSE_PASS = 1001,
        CONTROL_PICTURE    = 1002,
        CONTROL_EFFECT     = 1003
    };
    enum
    {
        TIMER_HIGHLIGHT       = 10,
        HIGHLIGHT_FRAME_MS    = 100,
        HIGHLIGHT_FRAME_COUNT = 13      // frames cut and played (the texture strip holds 1664 / 128 = 13)
    };

    // The effect's SetUVRect (0x46D110) with the corners of frame nFrame (written out at both call
    // sites in the original).
    void ShowHighlightFrame(int nFrame);

public:
    CNIFWnd*                    m_pPicture;                 // +0x348 control 1002
    CNIFWnd*                    m_pEffect;                  // +0x34C control 1003
    int                         m_nHighlightFrame;          // +0x350 next frame to show
    const SCollectionBookItem*  m_pItem;                    // +0x354 NULL: an empty or locked cell
    SIFVertex                   m_aHighlightFrames[HIGHLIGHT_FRAME_COUNT][4];   // +0x358 corner quads;
                                                            //  only u/v are used (top-left, top-right,
                                                            //  bottom-right, bottom-left)

private:
    CNIFCollectionItemSlot(const CNIFCollectionItemSlot&);            // not defined
    CNIFCollectionItemSlot& operator=(const CNIFCollectionItemSlot&); // not defined
};

C_ASSERT(sizeof(CNIFCollectionItemSlot) == 0x838);
C_ASSERT(offsetof(CNIFCollectionItemSlot, m_pPicture)         == 0x348);
C_ASSERT(offsetof(CNIFCollectionItemSlot, m_nHighlightFrame)  == 0x350);
C_ASSERT(offsetof(CNIFCollectionItemSlot, m_pItem)            == 0x354);
C_ASSERT(offsetof(CNIFCollectionItemSlot, m_aHighlightFrames) == 0x358);

// 0x00EE8210: the CNIFCollectionItemSlot runtime-class record (defined in CNIFCollectionItemSlot.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CNIFCollectionItemSlotRuntimeClass;
