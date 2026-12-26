#pragma once

#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "CIFWnd.h"
#include "BSLib/PoolStl.h"    // LVector, LWString
#include "SEventGatherItem.h"

class CSOItem;

// CIFEventGather (RTTI .?AVCIFEventGather@@): the "FESTIVAL" letter-collection event window
// (resinfo\ifeventfestival.txt). Each of its eight icons (control ids 1..8) shows while the inventory
// holds the matching ITEM_ETC_E060823_FESTIVAL_<letter> item; with all eight collected the icons hide
// and a two-frame completion effect (icon\item\etc\chanelring_event_effect.ddj, timer 1 every 150 ms)
// plays with prim\snd\ui\eventcomplete.wav. sizeof 0x38C (the factory CreateObject 0x7F9E10 allocates
// 908 bytes). Runtime-class record 0xEEC8A8 (registered at 0xD73AF0, deleter 0x7F8380), base CIFWnd.
//
// Primary vtable 0xDCEFC4 (CIFWnd's 49 slots); overrides:
//   0 0x7F9640 GetClassMetadataAddress   1 0x7F9660 GetClassMetadataValue   2 0x7F9A70 ~CIFEventGather
//   5 0x7F83A0 OnTimer   10 0x7FA120 OnCreate   13 0x7FA070 DispatchEnabledPhases
// Secondary (CTextBoard) 0xDCEF7C: only the dtor thunk.
class CIFEventGather : public CIFWnd
{
public:
    typedef LVector<SEventGatherItem>::Type ItemVector;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7F9640): the CIFEventGather runtime-class record (0xEEC8A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7F9660): the record's +0x0C dword (0xEEC8B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7F9530 (scalar deleting 0x7F9A70 frees through MemCacheFree).
    virtual ~CIFEventGather();
    // slot 5 (0x7F83A0): timer 1 flips the completion effect between its two frames.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x7FA120): load the layout, the eight letters and the effect texture; all icons hidden.
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 13 (0x7FA070): the window, then the completion effect while it plays.
    virtual int DispatchEnabledPhases();

public:
    // 0x7F99F0
    CIFEventGather();

    // 0x7F9E10: factory create entry of the runtime-class record: MemCacheAlloc(0x38C) + ctor; NULL
    // when the allocation fails.
    static CIFEventGather* CreateObject();
    // 0x7F8380: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFEventGather* pObject);

    // 0x7F83D0: stop the completion effect (frame 0, timer 1 killed).
    void ResetCompletionEffect();
    // 0x7F8EE0: the letter index of pItem (an event item TypeID 3/3/9, not bionic, matched by code
    // name); -1 for none.
    int  FindItemIndex(CSOItem* pItem);
    // 0x7F8FB0: the letter index of the code name strCode; -1 for none.
    int  FindItemIndexByCode(LWString strCode);
    // 0x7F9110: show the icon of every letter held, hide the others.
    void RefreshItemIcons();
    // 0x7F9180: every letter held (m_bComplete updated). AL.
    char CheckCollectionComplete();
    // 0x7F91E0: nAdd more of letter nIndex; the first one shows its icon or completes the collection.
    void AddItemCount(int nIndex, int nAdd);
    // 0x7F92B0: hide every icon (bResetCounts: forget the counts too).
    void HideItemIcons(bool bResetCounts);
    // 0x7F9670: recount every letter from the inventory.
    void RefreshFromInventory();
    // 0x7F9760: start the completion effect (frame 1, timer 1 every 150 ms) and its sound.
    void StartCompletionEffect();
    // 0x7F9840: nRemove fewer of letter nIndex; an underflow recounts from the inventory.
    void RemoveItemCount(int nIndex, int nRemove);
    // 0x7F9900: start or stop the completion effect after m_bComplete changed.
    void UpdateCompletionState();
    // 0x7F9E80: draw the current effect frame (half of the texture's width each) over the window quad.
    void RenderCompletionEffect();

public:
    BYTE                m_bComplete;        // +0x36C every letter is held (CheckCollectionComplete)
    BYTE                m_bEffectActive;    // +0x36D the completion effect plays
    BYTE                m_pad36E[2];        // +0x36E
    int                 m_nEffectFrame;     // +0x370 the effect frame (0/1)
    int                 m_nItemCount;       // +0x374 the letters (8, set by OnCreate)
    ItemVector          m_items;            // +0x378 the letters in display order (icon id = index + 1)
    IDirect3DTexture9*  m_pEffectTexture;   // +0x388 the cached effect texture

private:
    CIFEventGather(const CIFEventGather&);            // not defined
    CIFEventGather& operator=(const CIFEventGather&); // not defined
};

C_ASSERT(sizeof(CIFEventGather) == 0x38C);
C_ASSERT(offsetof(CIFEventGather, m_bComplete) == 0x36C);
C_ASSERT(offsetof(CIFEventGather, m_bEffectActive) == 0x36D);
C_ASSERT(offsetof(CIFEventGather, m_nEffectFrame) == 0x370);
C_ASSERT(offsetof(CIFEventGather, m_nItemCount) == 0x374);
C_ASSERT(offsetof(CIFEventGather, m_items) == 0x378);
C_ASSERT(offsetof(CIFEventGather, m_pEffectTexture) == 0x388);

// 0x00EEC8A8: the CIFEventGather runtime-class record (defined in CIFEventGather.cpp).
struct SGWndRuntimeClass;
extern SGWndRuntimeClass g_CIFEventGatherRuntimeClass;
