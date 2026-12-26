#pragma once

#include <stddef.h>           // offsetof
#include <d3d9.h>             // IDirect3DTexture9
#include "BSLib/PoolStl.h"    // LString
#include "CIFWnd.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFGauge;

// CIFStateSlot (RTTI .?AVCIFStateSlot@@): one buff / state icon of the buff viewers (CIFBuffViewer)
// and the magic state board (CIFMagicStateBoard): the icon (child 1), an optional frame (5), one or two
// duration gauges (2 / 3) under the icon, the disappear effect (6: a 9-frame animation cut from a
// 512 x 64 atlas of 50 x 52 cells) and the "admittance" overlay drawn over the icon. sizeof 0x398 (the
// factory CreateObject 0x806720 allocates 920 bytes). Runtime-class record 0xEEC948 (registered at
// 0xD73C80, deleter 0x8064D0), base CIFWnd.
//
// Primary vtable 0xDD068C (CIFWnd's 49 slots); overrides:
//   0 0x806550 GetClassMetadataAddress   1 0x806710 GetClassMetadataValue   2 0x806D30 ~CIFStateSlot
//   5 0x806790 OnTimer                  10 0x806560 OnCreate                15 0x8071C0 OnPhaseLast
//  48 0x806640 ShowTooltip
// No message map of its own (slot 3 stays CIFWnd's).
class CIFStateSlot : public CIFWnd
{
public:
    enum
    {
        CONTROL_ICON          = 1,
        CONTROL_GAUGE         = 2,
        CONTROL_SECOND_GAUGE  = 3,
        CONTROL_FRAME         = 5,
        CONTROL_EFFECT        = 6,
        TIMER_EFFECT          = 1,      // the disappear effect, 100 ms a frame
        EFFECT_MODE_DISAPPEAR = 1,      // m_byEffectMode
        EFFECT_STATE_PLAYING  = 1,      // m_byEffectState
        EFFECT_STATE_DONE     = 2,
    };

    // --- CIFWnd slot overrides ---
    // slot 0 (0x806550): the CIFStateSlot runtime-class record (0xEEC948).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x806710): the record's +0x0C dword (0xEEC954, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x806A90 (scalar deleting 0x806D30 frees through MemCacheFree).
    virtual ~CIFStateSlot();
    // slot 5 (0x806790): timer 1, the next frame of the disappear effect; from frame 4 the slot fades
    // out (alpha - 85), after frame 9 the effect hides and the timer stops.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 10 (0x806560): the icon size from the window size, no admittance, no effect. AL=1.
    virtual char OnCreate(int nParam);
    // slot 15 (0x8071C0): the admittance overlay (back and icon pictures) over the slot.
    virtual int OnPhaseLast();
    // slot 48 (0x806640): on a magic state board the board shows the tooltip (its slot 49); else
    // CIFWnd's tooltip.
    virtual void ShowTooltip();

public:
    // 0x8064F0
    CIFStateSlot();

    // 0x806720: factory create entry of the runtime-class record: MemCacheAlloc(0x398) + ctor; NULL
    // when the allocation fails.
    static CIFStateSlot* CreateObject();
    // 0x8064D0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFStateSlot* pObject);

    // 0x8065B0 (inline): the size of the icon and its children.
    void SetIconSize(int cx, int cy) { m_nIconWidth = cx; m_nIconHeight = cy; }
    // 0x806630 (inline): draw the admittance overlay.
    void SetAdmittanceState(BYTE bAdmittance) { m_bAdmittance = bAdmittance; }
    // 0x8068A0: the icon picture.
    void SetIcon(const LString& strTexture);
    // 0x8068F0: the effect picture; in mode 1 (disappear) the effect is centred 50 x 52 on the slot and
    // shows the first atlas cell.
    void SetEffectTexture(LString strTexture, BYTE byMode);
    // 0x8065D0: in disappear mode: show the effect, run timer 1 (100 ms), hide the gauges.
    void StartDisappearEffect();
    // 0x806D50: rebuild the children: the gauge (bGauge; two with bSecondGauge), the frame (bFrame;
    // bAltFrame picks the other window_all.ddj cell), the icon and the hidden effect; the admittance
    // pictures with bAdmittance. The slot grows by the gauge height.
    void CreateSlotContents(BYTE bGauge, BYTE bSecondGauge, BYTE bFrame, BYTE bAltFrame, BYTE bAdmittance);
    // 0x806BD0: delete the icon, gauges and frame; release the admittance pictures.
    void ClearChildren();

public:
    BYTE                m_bAdmittance;      // +0x36C draw the admittance overlay (SetAdmittanceState)
    BYTE                m_abyPad36D[3];     // +0x36D
    int                 m_nIconWidth;       // +0x370 SetIconSize / OnCreate
    int                 m_nIconHeight;      // +0x374
    CIFStatic*          m_pIcon;            // +0x378 control 1
    CIFStatic*          m_pFrame;           // +0x37C control 5
    CIFStatic*          m_pEffect;          // +0x380 control 6 (not zeroed by the ctor; OnCreate: NULL)
    BYTE                m_byEffectState;    // +0x384 EFFECT_STATE_*
    BYTE                m_byEffectFrame;    // +0x385 the atlas cell shown
    BYTE                m_byEffectMode;     // +0x386 EFFECT_MODE_*
    BYTE                m_byPad387;         // +0x387
    CIFGauge*           m_pGauge;           // +0x388 control 2
    CIFGauge*           m_pSecondGauge;     // +0x38C control 3
    IDirect3DTexture9*  m_pAdmittanceBack;  // +0x390 icon\stateodd\s_admittance_back.ddj
    IDirect3DTexture9*  m_pAdmittanceIcon;  // +0x394 icon\stateodd\s_admittance_icon.ddj

private:
    CIFStateSlot(const CIFStateSlot&);            // not defined
    CIFStateSlot& operator=(const CIFStateSlot&); // not defined
};

C_ASSERT(sizeof(CIFStateSlot) == 0x398);
C_ASSERT(offsetof(CIFStateSlot, m_bAdmittance)     == 0x36C);
C_ASSERT(offsetof(CIFStateSlot, m_nIconWidth)      == 0x370);
C_ASSERT(offsetof(CIFStateSlot, m_pIcon)           == 0x378);
C_ASSERT(offsetof(CIFStateSlot, m_pEffect)         == 0x380);
C_ASSERT(offsetof(CIFStateSlot, m_byEffectState)   == 0x384);
C_ASSERT(offsetof(CIFStateSlot, m_byEffectMode)    == 0x386);
C_ASSERT(offsetof(CIFStateSlot, m_pGauge)          == 0x388);
C_ASSERT(offsetof(CIFStateSlot, m_pAdmittanceBack) == 0x390);
C_ASSERT(offsetof(CIFStateSlot, m_pAdmittanceIcon) == 0x394);

// 0x00EEC948: the CIFStateSlot runtime-class record (defined in CIFStateSlot.cpp).
extern SGWndRuntimeClass g_CIFStateSlotRuntimeClass;
