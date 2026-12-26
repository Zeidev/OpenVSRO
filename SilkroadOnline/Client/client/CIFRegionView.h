#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CGame;

// CIFRegionView (RTTI .?AVCIFRegionView@@): the region title shown when the player enters a new
// region (interface window 83; layout resinfo\ifregionview.txt): the title (control 1, scaled 1.5),
// two sub-lines (11, 12; the fortress town's owner guild on line 12) centred on the screen; it fades
// out 3 seconds after it was set. sizeof 0x390 (the factory CreateObject 0x665960 allocates 912
// bytes). Runtime-class record 0xEE9AE8 (registered at 0xD6BCC0, deleter 0x6656C0), base CIFWnd.
//
// Primary vtable 0xDA0F74 (CIFWnd's 49 slots); overrides:
//   0 0x6658D0 GetClassMetadataAddress   1 0x6658F0 GetClassMetadataValue   2 0x6659D0 ~CIFRegionView
//   3 0x6656E0 GetSharedDispatchMetadata 10 0x665BE0 OnCreate              12 0x6656F0 UpdateChildrenAndOrder
// Secondary (CTextBoard, 0xDA0F2C).
// Message map 0xDA0F0C (entry built near 0xD6BCD3): OnResolutionChanged 0x6657F0.
class CIFRegionView : public CIFWnd
{
public:
    enum
    {
        CONTROL_TITLE   = 1,
        CONTROL_LINE1   = 11,
        CONTROL_LINE2   = 12,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x6658D0): the CIFRegionView runtime-class record (0xEE9AE8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x6658F0): the record's +0x0C dword (0xEE9AF4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x665900 (scalar deleting 0x6659D0 frees through MemCacheFree).
    virtual ~CIFRegionView();
    // slot 3 (0x6656E0): the message map 0xDA0F0C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x665BE0): the layout, the text styles, no tooltip, the screen placement; hidden.
    // AL=1. (No CIFWnd::OnCreate call.)
    virtual char OnCreate(int nParam);
    // slot 12 (0x6656F0): CIFWnd's update; 3 seconds after the title was set it fades out.
    virtual void UpdateChildrenAndOrder();

public:
    // 0x665880
    CIFRegionView();

    // 0x665960: factory create entry of the runtime-class record: MemCacheAlloc(0x390) + ctor; NULL
    // when the allocation fails.
    static CIFRegionView* CreateObject();
    // 0x6656C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFRegionView* pObject);

    // 0x665740: the title centred on the screen (by its scaled text size).
    void CenterRegionTitle();
    // 0x6657F0 (message-map handler): the window and its lines placed for the screen size. 0.
    int  OnResolutionChanged(unsigned int nScreenWidth, int nScreenHeight);
    // 0x6659F0: true when wRegionId has a region name (a title to show).
    bool HasRegionTitle(WORD wRegionId);
    // 0x665AA0: true when the title of wRegionId is the one shown (an empty name clears the shown
    // one and counts as shown).
    bool IsRegionTitleShown(WORD wRegionId);
    // 0x665D00: the title and sub-lines of wRegionId ("<name>_01/_02/_03" texts; "xxx" is none), the
    // fortress town's guild; the fade-out timer restarts. AL=1.
    char UpdateRegionTitle(WORD wRegionId);

public:
    LWString    m_strRegionName;    // +0x36C the shown region's name key
    DWORD       m_dwTitleTime;      // +0x388 g_dwFrameTime the title was set (0: no fade pending)
    CGame*      m_pGame;            // +0x38C (ctor NULL) the game of GetRegionName

private:
    CIFRegionView(const CIFRegionView&);            // not defined
    CIFRegionView& operator=(const CIFRegionView&); // not defined
};

C_ASSERT(sizeof(CIFRegionView) == 0x390);
C_ASSERT(offsetof(CIFRegionView, m_strRegionName) == 0x36C);
C_ASSERT(offsetof(CIFRegionView, m_dwTitleTime)   == 0x388);
C_ASSERT(offsetof(CIFRegionView, m_pGame)         == 0x38C);

// 0x00EE9AE8: the CIFRegionView runtime-class record (defined in CIFRegionView.cpp).
extern SGWndRuntimeClass g_CIFRegionViewRuntimeClass;
