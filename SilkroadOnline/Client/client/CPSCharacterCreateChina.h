#pragma once

#include <windows.h>          // BYTE, DWORD, MSG
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3 / D3DXVECTOR4
#include "BSLib/PoolStl.h"    // LVector
#include "CPSOuterInterface.h"
#include "CCustomInfoManager.h"
#include "CCameraWorking.h"

class CIFWnd;
class CIFSliderCtrl;
class CIFCharacterWnd;

// CPSCharacterCreateChina (RTTI .?AVCPSCharacterCreateChina@@, vftable 0xDD5CF4, 41 slots; sizeof
// 0x358 -- the factory CreateObject 0x850930 allocates 856 bytes). Direct base CPSOuterInterface at +0.
// The Chinese character creation screen (layout resinfo\pscharactercreatechina.txt), run by
// CPSCharacterSelect after the Chinese idol was chosen. CPSCharacterCreateEurope's twin (no common
// base in the RTTI): the armor / weapon sliders are swapped (48 armor = slot 3, 49 weapon = slot 4),
// any armor goes with any weapon, and the European weapon index (+0x22C) is missing. A preview model
// (CIFCharacterWnd, control 6) with the choices of CCustomInfoManager - gender, model, the two
// appearance nibbles, armor and weapon on five sliders - a description of the hovered choice, the name
// check (0x7007 action 4) and the creation request (0x7007 action 1); the screen returns to the
// character select screen.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x84E5D0 GetClassMetadataAddress      1 0x84E5E0 GetClassMetadataValue    2 0x84E5F0 ~CPSCharacterCreateChina
//   3 0x84CE40 GetSharedDispatchMetadata (the message map 0xDD4A1C)
//  [4 CObjChild]  [5 CPSOuterInterface::OnTimer]   6 0x84DF10 ReturnZeroForArgument (ProcessPacket)
//  [7..9 CGWndBase]   10 0x84FBC0 OnCreate        11 0x84CE50 OnDestroy (1)
//  12 0x850500 UpdateChildrenAndOrder           13 0x84CE60 DispatchEnabledPhases (the world)
//  [14..16 CGWnd]     17 0x84CE80 DispatchInputTree (0)
//  [18..37 CGWndBase / CGWnd]   38 0x84D2C0 OnRun (the world region)   [39 CProcess]
//  [40 CPSOuterInterface::ShowQuitDialog]
//
// Message map 0xDD4A1C {base 0xE08E2C, entries 0xEC2780; handlers filled by the dynamic initializer
// 0xD74670}:
//   command 11 -> OnBackClicked   10 -> OnCreateClicked   44 -> OnFemaleClicked   43 -> OnMaleClicked
//   42 -> RequestNameValidation   33 -> OnCreateDialogCancel   32 -> OnCreateDialogOk
//   21 -> RotateLeft   22 -> RotateRight   23 -> ToggleZoom   message 0x8064 -> OnFadeNotify
//   slider 0x806B: 45 -> OnModelChanged   46 -> OnHeightChanged   47 -> OnVolumeChanged
//   48 -> OnArmorChanged   49 -> OnWeaponChanged
class CPSCharacterCreateChina : public CPSOuterInterface
{
public:
    // A slider of the "Custom" panel (12 bytes): its description mode, its control id, the control.
    struct SSliderSlot
    {
        int             nDescriptionMode;   // +0x00 = its index (DESCRIPTION_*)
        int             nControlId;         // +0x04
        CIFSliderCtrl*  pSlider;            // +0x08 (OnCreate)
    };

    // The parameter of the slider message 0x806B: +0x0C the new position.
    struct SSliderNotify
    {
        DWORD   adwReserved[3];             // +0x00
        int     nPos;                       // +0x0C
    };

    // m_nState.
    enum
    {
        STATE_EDIT              = 0,    // choosing
        STATE_LEAVE             = 1,    // created: fading to black, then back to the select screen
    };

    // m_nDescriptionMode = the index of the slider whose choice the description shows.
    enum
    {
        DESCRIPTION_MODEL       = 0,    // slider 45
        DESCRIPTION_HEIGHT      = 1,    // slider 46
        DESCRIPTION_VOLUME      = 2,    // slider 47
        DESCRIPTION_ARMOR       = 3,    // slider 48
        DESCRIPTION_WEAPON      = 4,    // slider 49
        SLIDER_COUNT            = 5,
    };

public:
    // slot 0 (0x84E5D0): return the CPSCharacterCreateChina runtime-class record (0x00EED8B4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x84E5E0): return the record's +0x0C dword (0x00EED8C0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x84E510 (the camera, the choices, the sliders, then the base);
    // scalar deleting thunk 0x84E5F0 frees through MemCacheFree.
    virtual ~CPSCharacterCreateChina();
    // slot 3 (0x84CE40): the CPSCharacterCreateChina message map (0xDD4A1C).
    virtual void* GetSharedDispatchMetadata();
    // slot 6 (0x84DF10): ProcessPacket: 0xFFC (notice), 0xB007 (the creation / name check answers;
    // one input lock released). 1 when handled; an unknown message is logged and skipped (0).
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x84FBC0): build the screen, the sliders and the preview; male by default. 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x84CE50): 1.
    virtual char OnDestroy();
    // slot 12 (0x850500): the base update; the description of the hovered slider; the world camera
    // turns slowly; the preview camera moves; the model turns.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x84CE60): the world.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x84CE80): 0.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 38 (0x84D2C0): the world region behind the screen.
    virtual int OnRun();

public:
    // 0x84FB40: the base, the empty slider list, the choices, the preview camera.
    CPSCharacterCreateChina();

    // 0x850930: factory create entry: MemCacheAlloc(0x358) + ctor; NULL when the allocation fails.
    static CPSCharacterCreateChina* CreateObject();
    // 0x84CE20: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSCharacterCreateChina* pObject);

    // 0x84CFF0: created: fade to black (state STATE_LEAVE); one input lock.
    void BeginLeave();
    // 0x84D470: the title (61) and the explanation (62) of the choice m_nDescriptionMode shows.
    void UpdateDescription();
    // 0x84EAC0: the name in 41 has 2..12 bytes (multibyte) and passes the name filter; else the error
    // and STATE_EDIT.
    bool ValidateCharacterName();
    // 0x84EC00: show the creation dialog 13 with the name in 31, the dim 12; one input lock.
    void ShowCreateConfirmation();
    // 0x84F350: the gender of the choices, the zoom target of the gender, the slider ranges.
    void SetGender(BYTE byGender);
    // 0x84F9E0: the preview camera moves from where it is to (vPosition, vTrack) in fSeconds; nothing
    // when it is there.
    void BlendCamera(float fSeconds, const D3DXVECTOR3* pPosition, const D3DXVECTOR4* pTrack);

    // --- message-map handlers ---
    // 0x84D300 (command 11): back to the character select screen (entry mode 10).
    void OnBackClicked();
    // 0x84ED50 (command 10): a weapon is chosen and the name is valid: the dialog.
    void OnCreateClicked();
    // 0x84F540 (command 44) / 0x84F630 (command 43): the gender buttons, SetGender.
    void OnFemaleClicked();
    void OnMaleClicked();
    // 0x84ED90 (command 42): check the name (0x7007 action 4); one input lock.
    void RequestNameValidation();
    // 0x84CE90 (command 33) / 0x84CF20 (command 32): the dialog fades out; OK sends the request when
    // it is gone (OnFadeNotify).
    void OnCreateDialogCancel();
    void OnCreateDialogOk();
    // 0x84CFB0 (command 21) / 0x84CFD0 (command 22): the model turns.
    void RotateLeft();
    void RotateRight();
    // 0x84FA90 (command 23): zoom in / out on the model.
    void ToggleZoom();
    // 0x84E610 (message 0x8064, a fade finished): the black fade: leave (STATE_LEAVE) or show the
    // panels; the dialog 13: send the creation request after OK. One input lock released. 1.
    int  OnFadeNotify(int wParam, int lParam);
    // 0x84DE60 (slider 45): the model.
    void OnModelChanged(const SSliderNotify* pNotify, int nUnused);
    // 0x84D040 (slider 46): the low appearance nibble; the camera target follows.
    void OnHeightChanged(const SSliderNotify* pNotify, int nUnused);
    // 0x84D070 (slider 47): the high appearance nibble.
    void OnVolumeChanged(const SSliderNotify* pNotify, int nUnused);
    // 0x84DE90 (slider 48): the armor (the three clothes parts).
    void OnArmorChanged(const SSliderNotify* pNotify, int nUnused);
    // 0x84DEE0 (slider 49): the weapon.
    void OnWeaponChanged(const SSliderNotify* pNotify, int nUnused);

public:
    LVector<SSliderSlot>::Type  m_vecSliders;           // +0x10C SLIDER_COUNT slots
    CCustomInfoManager          m_customInfo;           // +0x11C the choices
    CIFCharacterWnd*            m_pPreview;             // +0x21C control 6
    float                       m_fYaw;                 // +0x220 the model's turn (degrees)
    float                       m_fYawSpeed;            // +0x224 degrees per second, slows down
    BYTE                        m_bZoomedIn;            // +0x228
    BYTE                        m_bCameraTargetChanged; // +0x229 Update blends the camera to the target
    BYTE                        abReserved22A[2];
    CCameraWorking              m_previewCamera;        // +0x22C the preview camera's path
    D3DXVECTOR3                 m_vZoomTarget;          // +0x344 x, y (times the model scale), z
    int                         m_nDescriptionMode;     // +0x350 DESCRIPTION_* (-1 none)
    BYTE                        m_byReserved354;        // +0x354 not touched
    BYTE                        m_bCreateConfirmed;     // +0x355 the dialog's OK was clicked
    BYTE                        abReserved356[2];

private:
    CIFWnd* FindControl(int nControlId);   // m_resource.FindValueByKey(nControlId, 1) (inline)
    // 0x8529F0: m_vecSliders.at(nIndex).pSlider (the checked vector access).
    CIFSliderCtrl* GetSlider(int nIndex);

    CPSCharacterCreateChina(const CPSCharacterCreateChina&);              // not defined
    CPSCharacterCreateChina& operator=(const CPSCharacterCreateChina&);   // not defined
};

// 0x00EED8B4: the CPSCharacterCreateChina runtime-class record (defined in CPSCharacterCreateChina.cpp).
extern SGWndRuntimeClass g_CPSCharacterCreateChinaRuntimeClass;

C_ASSERT(sizeof(CPSCharacterCreateChina::SSliderSlot) == 0x0C);
C_ASSERT(offsetof(CPSCharacterCreateChina::SSliderNotify, nPos) == 0x0C);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_vecSliders)         == 0x10C);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_customInfo)         == 0x11C);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_pPreview)           == 0x21C);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_fYaw)               == 0x220);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_bZoomedIn)          == 0x228);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_previewCamera)      == 0x22C);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_vZoomTarget)        == 0x344);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_nDescriptionMode)   == 0x350);
C_ASSERT(offsetof(CPSCharacterCreateChina, m_bCreateConfirmed)   == 0x355);
C_ASSERT(sizeof(CPSCharacterCreateChina)                         == 0x358);
