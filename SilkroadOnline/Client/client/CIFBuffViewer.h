#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LList, LVector, LString
#include "CIFWnd.h"
#include "SBuffViewerEntry.h"
#include "SAttachedEffectInfo.h"

struct SGWndRuntimeClass;
class CICharactor;

// CIFBuffViewer (RTTI .?AVCIFBuffViewer@@): the buff icons of a character (the target window, the
// quick party slots, the pet mini info): the skill buffs in rows on top, the debuffs and abnormal states
// in rows under them, each a CIFStateSlot with its tooltip. sizeof 0x3A8 (the factory CreateObject
// 0x7FBAD0 allocates 936 bytes). Runtime-class record 0xEEC908 (registered at 0xD73BE0, deleter
// 0x7FAB60), base CIFWnd.
//
// Primary vtable 0xDCF59C (CIFWnd's 49 slots); overrides:
//   0 0x7FB4D0 GetClassMetadataAddress   1 0x7FB4F0 GetClassMetadataValue   2 0x7FB8F0 ~CIFBuffViewer
//  10 0x7FAB80 OnCreate
class CIFBuffViewer : public CIFWnd
{
public:
    typedef LList<SBuffViewerEntry>::Type           EntryList;
    typedef LVector<SAttachedEffectInfo>::Type      EffectVector;

    // --- CIFWnd slot overrides ---
    // slot 0 (0x7FB4D0): the CIFBuffViewer runtime-class record (0xEEC908).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7FB4F0): the record's +0x0C dword (0xEEC914, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7FB460 (scalar deleting 0x7FB8F0 frees through MemCacheFree).
    virtual ~CIFBuffViewer();
    // slot 10 (0x7FAB80): nothing to create (CIFWnd's hook is not called). AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x7FB820
    CIFBuffViewer();

    // 0x7FBAD0: factory create entry of the runtime-class record: MemCacheAlloc(0x3A8) + ctor; NULL
    // when the allocation fails.
    static CIFBuffViewer* CreateObject();
    // 0x7FAB60: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFBuffViewer* pObject);

    // --- layout setters ---
    // 0x7FAB90: the rows of buffs / states (0: no limit).
    void SetRowLimits(int nBuffRows, int nStateRows) { m_nMaxBuffRows = nBuffRows; m_nMaxStateRows = nStateRows; }
    // 0x7FABB0
    void SetColumnCount(int nColumns) { m_nColumns = nColumns; }
    // 0x7FABC0: the cell of one icon.
    void SetSlotSpacing(int cx, int cy) { m_nCellWidth = cx; m_nCellHeight = cy; }
    // 0x7FABE0: the icon size.
    void SetSlotSize(int cx, int cy) { m_nIconWidth = cx; m_nIconHeight = cy; }

    // --- entries ---
    // 0x7FBCF0: delete every icon, empty both lists.
    void ClearBuffViewerEntries();
    // 0x7FBEA0: place the buff rows, then the state rows 2 pixels lower; the window takes their size.
    void ArrangeBuffSlots();
    // 0x7FC1A0: the skill buffs with a 'hste' / 'hst2' parameter show the admittance overlay, except
    // the last one whose parameter is set.
    void RefreshAdmittanceStates();
    // 0x7FCE20: the control id for a new icon: after the first gap of the used ids (or after the last).
    int  FindAvailableSlotId();
    // 0x7FD020: an icon for the skill effect *pInfo (a debuff of a server effect goes to the state
    // rows); nothing when its rows are full.
    void AddSkillBuff(const SAttachedEffectInfo* pInfo, char bArrange);
    // 0x7FD2E0: an icon for the abnormal-state bit dwStateBit (its level from pOwner when given).
    void AddAbnormalState(DWORD dwStateBit, char bArrange, CICharactor* pOwner);
    // 0x7FD4F0: the levels of the state icons from pOwner's abnormal states.
    void RefreshAbnormalStateLevels(CICharactor* pOwner);
    // 0x7FD570: the remaining times of the skill buffs from the cooldowns of the COS dwCosId.
    void RefreshCOSBuffDurations(DWORD dwCosId);
    // 0x7FD640: the icons follow *pEffects (consumed: the matched effects are erased) and the
    // abnormal-state bits dwStateMask; new ones are added, gone ones deleted.
    void SynchronizeBuffs(EffectVector* pEffects, DWORD dwStateMask, CICharactor* pOwner);

    // 0x7FC260: the tooltip of the icon of *pEntry (skill text and remaining time, the abnormal state's
    // description, an item name; the script effect's target).
    static void BuildBuffTooltip(SBuffViewerEntry* pEntry);

private:
    // Delete the icon of the entry at it and erase it.
    EntryList::iterator RemoveEntry(EntryList& list, EntryList::iterator it);
    // A new 20 x 20 state slot (control nSlotId + 1) with the viewer's icon size and the tooltip style.
    CIFStateSlot* CreateEntrySlot(int nSlotId);

public:
    int         m_nMaxBuffRows;     // +0x36C SetRowLimits (0: no limit)
    int         m_nMaxStateRows;    // +0x370
    int         m_nColumns;         // +0x374 (8)
    int         m_nCellWidth;       // +0x378 (21)
    int         m_nCellHeight;      // +0x37C (21)
    int         m_nIconWidth;       // +0x380 (20)
    int         m_nIconHeight;      // +0x384 (20)
    EntryList   m_listBuffs;        // +0x388
    EntryList   m_listStates;       // +0x394
    int         m_nBuffCount;       // +0x3A0
    int         m_nStateCount;      // +0x3A4

private:
    CIFBuffViewer(const CIFBuffViewer&);            // not defined
    CIFBuffViewer& operator=(const CIFBuffViewer&); // not defined
};

C_ASSERT(sizeof(CIFBuffViewer) == 0x3A8);
C_ASSERT(offsetof(CIFBuffViewer, m_nMaxBuffRows) == 0x36C);
C_ASSERT(offsetof(CIFBuffViewer, m_nColumns)     == 0x374);
C_ASSERT(offsetof(CIFBuffViewer, m_nCellWidth)   == 0x378);
C_ASSERT(offsetof(CIFBuffViewer, m_nIconWidth)   == 0x380);
C_ASSERT(offsetof(CIFBuffViewer, m_listBuffs)    == 0x388);
C_ASSERT(offsetof(CIFBuffViewer, m_listStates)   == 0x394);
C_ASSERT(offsetof(CIFBuffViewer, m_nBuffCount)   == 0x3A0);
C_ASSERT(offsetof(CIFBuffViewer, m_nStateCount)  == 0x3A4);

// 0x7FF240 (IFMagicStateBoard.cpp range; also used by CIFMagicStateBoard): the icon file of a state
// icon of kind byKind (SBuffViewerEntry::KIND_* and the board's own kinds 5..14) and id dwId; with
// bOffIcon the "_off" picture of an item icon.
LString GetStateIconPath(BYTE byKind, DWORD dwId, BYTE bOffIcon);

// 0x00EEC908: the CIFBuffViewer runtime-class record (defined in CIFBuffViewer.cpp).
extern SGWndRuntimeClass g_CIFBuffViewerRuntimeClass;
