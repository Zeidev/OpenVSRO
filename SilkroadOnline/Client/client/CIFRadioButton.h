#pragma once

#include <windows.h>          // MSG
#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString
#include "CIFWnd.h"

class CIFButton;
class CIFStatic;
struct SGWndRuntimeClass;

// CIFRadioButton (RTTI .?AVCIFRadioButton@@, source IFRadioButton.cpp): a group of radio buttons
// with a title. CreateButtons builds m_nRadioButtonNum units under this window, each a CIFButton
// (control id 100 + index, the com_radiobutton_on/off pictures, radio flag) and a CIFStatic label
// beside it (control id 200 + index), laid out from (m_nOriginX, m_nOriginY) every m_nUnitSpacing
// pixels, in a row or in a column. A click on a unit (message map, ids 100..109) selects it and
// reports command 0 with this window's control id to the window chain. The title (control id 1) is
// a hidden CIFStatic. sizeof 0x39C (the factory CreateObject 0x657A40 allocates 924 bytes;
// registration at 0xD6B330 records 0x39C). Runtime-class record 0xEE98A8 (registered under CIFWnd's
// 0xEE9808).
//
// Primary vtable 0xD9EEA4 (49 slots = CIFWnd's, no new ones); overrides:
//   0 0x657770 GetClassMetadataAddress   1 0x657A30 GetClassMetadataValue   2 0x657AB0 ~CIFRadioButton
//   3 0x6576E0 GetSharedDispatchMetadata 10 0x6577E0 OnCreate
// Secondary (CTextBoard, 0xD9EE5C): only slot 0 0x657A20 (dtor thunk).
class CIFRadioButton : public CIFWnd
{
public:
    // --- CIFWnd slot overrides ---
    // slot 0 (0x657770): the CIFRadioButton runtime-class record (0xEE98A8).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x657A30): the record's +0x0C dword (0xEE98B4, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x657780 (scalar deleting 0x657AB0 frees through MemCacheFree): the
    // two unit arrays are freed (the unit windows belong to the window tree).
    virtual ~CIFRadioButton();
    // slot 3 (0x6576E0): the CIFRadioButton message map (0xD9EE50).
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x6577E0): create the hidden title (control 1, a CIFStatic at 40,8 91x12 with the
    // default font, no margins). CIFWnd's OnCreate is not called. AL=1.
    virtual char OnCreate(int nParam);

public:
    // 0x6576F0
    CIFRadioButton();

    // 0x657A40: factory create entry of the runtime-class record: MemCacheAlloc(0x39C) + ctor; NULL
    // when the allocation fails.
    static CIFRadioButton* CreateObject();
    // 0x6576C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFRadioButton* pObject);

    // --- message-map handler (entries of the 0xD9EE50 map) ---
    // 0x657AD0: command 0 of the units 100..109: select the unit whose window sent the message and
    // report command 0 with this window's control id up the window chain (no sender recorded).
    void OnButtonPressed();

    // 0x657C40: (re)build nCount units (asserted > 0); the old units are scheduled for deletion. In a
    // row when bHorizontal, else in a column. Unit 0 starts selected.
    void CreateButtons(int nCount, char bHorizontal);
    // 0x657BA0: the label texts of the units, one const wchar_t* per unit (m_nRadioButtonNum of them).
    void SetButtonTexts(const wchar_t* pszFirst, ...);
    // 0x657C10: the title text.
    char SetTitleText(const LWString& strTitle);
    // 0x6579A0: show / hide the title.
    int  ShowTitle(unsigned char bVisible);
    // 0x6579B0: select unit nIndex when it is enabled.
    void SelectButton(int nIndex);
    // 0x657A10
    int  GetSelectedIndex() const { return m_nSelected; }
    // 0x657890: enable / disable unit nIndex (asserted in range); the label turns white / grey.
    void SetButtonEnabled(int nIndex, char bEnabled);

    // 0x657910 / 0x657930 / 0x657940 / 0x657950 / 0x657960: the layout of the next CreateButtons.
    int SetOrigin(int x, int y)          { m_nOriginX = x; m_nOriginY = y; return x; }
    int SetUnitSpacing(int nSpacing)     { m_nUnitSpacing = nSpacing; return nSpacing; }
    int SetLabelOffset(int nOffset)      { m_nLabelOffsetX = nOffset; return nOffset; }
    int SetLabelLayout(int nLayout)      { m_nLabelLayout = nLayout; return nLayout; }
    int SetLabelWidth(int nWidth)        { m_nLabelWidth = nWidth; return nWidth; }

    enum
    {
        CONTROL_TITLE       = 1,
        CONTROL_FIRST_UNIT  = 100,   // the units' buttons: 100 + index (the map handles 100..109)
        CONTROL_FIRST_LABEL = 200,   // the units' labels: 200 + index
    };

private:
    // 0x657970: assert that a unit count is positive (its second argument is unused).
    static void CheckUnitCount(int nCount, int nUnused);

public:
    unsigned char m_bReserved36C;     // +0x36C cleared by the ctor and OnCreate, never read here
    unsigned char m_pad36D[3];        // +0x36D
    int           m_nRadioButtonNum;  // +0x370 the number of units (0)
    int           m_nUnitSpacing;     // +0x374 pixels between two units (30)
    int           m_nLabelOffsetX;    // +0x378 the label's x after its button (28)
    int           m_nLabelLayout;     // +0x37C the labels' CTextBoard layout value 1 (0)
    int           m_nLabelWidth;      // +0x380 (92)
    int           m_nOriginX;         // +0x384 the first unit (21, 43)
    int           m_nOriginY;         // +0x388
    int           m_nSelected;        // +0x38C the selected unit (0)
    CIFButton**   m_ppButtons;        // +0x390 the units' buttons (new[m_nRadioButtonNum])
    CIFStatic**   m_ppLabels;         // +0x394 the units' labels (new[m_nRadioButtonNum])
    CIFStatic*    m_pTitle;           // +0x398 control 1 (OnCreate)

private:
    CIFRadioButton(const CIFRadioButton&);            // not defined
    CIFRadioButton& operator=(const CIFRadioButton&); // not defined
};

C_ASSERT(sizeof(CIFRadioButton) == 0x39C);
C_ASSERT(offsetof(CIFRadioButton, m_bReserved36C)    == 0x36C);
C_ASSERT(offsetof(CIFRadioButton, m_nRadioButtonNum) == 0x370);
C_ASSERT(offsetof(CIFRadioButton, m_nUnitSpacing)    == 0x374);
C_ASSERT(offsetof(CIFRadioButton, m_nLabelOffsetX)   == 0x378);
C_ASSERT(offsetof(CIFRadioButton, m_nLabelLayout)    == 0x37C);
C_ASSERT(offsetof(CIFRadioButton, m_nLabelWidth)     == 0x380);
C_ASSERT(offsetof(CIFRadioButton, m_nOriginX)        == 0x384);
C_ASSERT(offsetof(CIFRadioButton, m_nOriginY)        == 0x388);
C_ASSERT(offsetof(CIFRadioButton, m_nSelected)       == 0x38C);
C_ASSERT(offsetof(CIFRadioButton, m_ppButtons)       == 0x390);
C_ASSERT(offsetof(CIFRadioButton, m_ppLabels)        == 0x394);
C_ASSERT(offsetof(CIFRadioButton, m_pTitle)          == 0x398);

// 0x00EE98A8: the CIFRadioButton runtime-class record (defined in CIFRadioButton.cpp).
extern SGWndRuntimeClass g_CIFRadioButtonRuntimeClass;
