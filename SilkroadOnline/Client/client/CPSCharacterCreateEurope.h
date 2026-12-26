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

// CPSCharacterCreateEurope (RTTI .?AVCPSCharacterCreateEurope@@, vftable 0xDD7534, 41 slots; sizeof
// 0x35C -- the factory CreateObject 0x854700 allocates 860 bytes). Direct base CPSOuterInterface at +0.
// The European character creation screen (layout resinfo\pscharactercreate_europe.txt), run by
// CPSCharacterSelect after the European idol was chosen: a preview model (CIFCharacterWnd, control
// 6) with the choices of CCustomInfoManager - gender, model, the two appearance nibbles, armor and
// weapon on five sliders - a description of the hovered choice, the name check (0x7007 action 4)
// and the creation request (0x7007 action 1); the screen returns to the character select screen.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x852060 GetClassMetadataAddress      1 0x852070 GetClassMetadataValue    2 0x852080 ~CPSCharacterCreateEurope
//   3 0x8509C0 GetSharedDispatchMetadata (the message map 0xDD6048)
//  [4 CObjChild]  [5 CPSOuterInterface::OnTimer]   6 0x851A80 ReturnZeroForArgument (ProcessPacket)
//  [7..9 CGWndBase]   10 0x853990 OnCreate        11 0x8509D0 OnDestroy (1)
//  12 0x8542D0 UpdateChildrenAndOrder           13 0x8509E0 DispatchEnabledPhases (the world)
//  [14..16 CGWnd]     17 0x850A00 DispatchInputTree (0)
//  [18..37 CGWndBase / CGWnd]   38 0x850DA0 OnRun (the world region)   [39 CProcess]
//  [40 CPSOuterInterface::ShowQuitDialog]
//
// Message map 0xDD6048 {base 0xE08E2C, entries 0xEC2A90; handlers filled by the dynamic initializer
// 0xD74890}:
//   command 11 -> OnBackClicked   10 -> OnCreateClicked   44 -> OnFemaleClicked   43 -> OnMaleClicked
//   42 -> RequestNameValidation   33 -> OnCreateDialogCancel   32 -> OnCreateDialogOk
//   21 -> RotateLeft   22 -> RotateRight   23 -> ToggleZoom   message 0x8064 -> OnFadeNotify
//   slider 0x806B: 45 -> OnModelChanged   46 -> OnHeightChanged   47 -> OnVolumeChanged
//   49 -> OnWeaponChanged   48 -> OnArmorChanged
class CPSCharacterCreateEurope : public CPSOuterInterface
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
        DESCRIPTION_WEAPON      = 3,    // slider 49
        DESCRIPTION_ARMOR       = 4,    // slider 48
        SLIDER_COUNT            = 5,
    };

public:
    // slot 0 (0x852060): return the CPSCharacterCreateEurope runtime-class record (0x00EED8D4).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x852070): return the record's +0x0C dword (0x00EED8E0, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x851FA0 (the camera, the choices, the sliders, then the base);
    // scalar deleting thunk 0x852080 frees through MemCacheFree.
    virtual ~CPSCharacterCreateEurope();
    // slot 3 (0x8509C0): the CPSCharacterCreateEurope message map (0xDD6048).
    virtual void* GetSharedDispatchMetadata();
    // slot 6 (0x851A80): ProcessPacket: 0xFFC (notice), 0xB007 (the creation / name check answers;
    // one input lock released). 1 when handled; an unknown message is logged and skipped (0).
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x853990): build the screen, the sliders and the preview; male by default. 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x8509D0): 1.
    virtual char OnDestroy();
    // slot 12 (0x8542D0): the base update; the description of the hovered slider; the world camera
    // turns slowly; the preview camera moves; the model turns.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x8509E0): the world.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x850A00): 0.
    virtual char DispatchInputTree(MSG* pMsg);
    // slot 38 (0x850DA0): the world region behind the screen.
    virtual int OnRun();

public:
    // 0x853900: the base, the empty slider list, the choices, the preview camera; weapon 0.
    CPSCharacterCreateEurope();

    // 0x854700: factory create entry: MemCacheAlloc(0x35C) + ctor; NULL when the allocation fails.
    static CPSCharacterCreateEurope* CreateObject();
    // 0x8509A0: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSCharacterCreateEurope* pObject);

    // 0x850B70: created: fade to black (state STATE_LEAVE); one input lock.
    void BeginLeave();
    // 0x850F50: the title (61) and the explanation (62) of the choice m_nDescriptionMode shows (the
    // weapon while m_bKeepWeaponDescription).
    void UpdateDescription();
    // 0x852550: the name in 41 has 2..12 bytes (multibyte) and passes the name filter; else the error
    // and STATE_EDIT.
    bool ValidateCharacterName();
    // 0x852690: show the creation dialog 13 with the name in 31, the dim 12; one input lock.
    void ShowCreateConfirmation();
    // 0x852E00: the gender of the choices, the zoom target of the gender, the slider ranges.
    void SetGender(BYTE byGender);
    // 0x8537A0: the preview camera moves from where it is to (vPosition, vTrack) in fSeconds; nothing
    // when it is there.
    void BlendCamera(float fSeconds, const D3DXVECTOR3* pPosition, const D3DXVECTOR4* pTrack);

    // --- message-map handlers ---
    // 0x850DE0 (command 11): back to the character select screen (entry mode 10).
    void OnBackClicked();
    // 0x8527E0 (command 10): an armor and a weapon are chosen and the name is valid: the dialog.
    void OnCreateClicked();
    // 0x852FF0 (command 44) / 0x8530E0 (command 43): the gender buttons, SetGender.
    void OnFemaleClicked();
    void OnMaleClicked();
    // 0x852830 (command 42): check the name (0x7007 action 4); one input lock.
    void RequestNameValidation();
    // 0x850A10 (command 33) / 0x850AA0 (command 32): the dialog fades out; OK sends the request when
    // it is gone (OnFadeNotify).
    void OnCreateDialogCancel();
    void OnCreateDialogOk();
    // 0x850B30 (command 21) / 0x850B50 (command 22): the model turns.
    void RotateLeft();
    void RotateRight();
    // 0x853850 (command 23): zoom in / out on the model.
    void ToggleZoom();
    // 0x8520A0 (message 0x8064, a fade finished): the black fade: leave (STATE_LEAVE) or show the
    // panels; the dialog 13: send the creation request after OK. One input lock released. 1.
    int  OnFadeNotify(int wParam, int lParam);
    // 0x851A50 (slider 45): the model.
    void OnModelChanged(const SSliderNotify* pNotify, int nUnused);
    // 0x850BC0 (slider 46): the low appearance nibble; the camera target follows.
    void OnHeightChanged(const SSliderNotify* pNotify, int nUnused);
    // 0x850BF0 (slider 47): the high appearance nibble.
    void OnVolumeChanged(const SSliderNotify* pNotify, int nUnused);
    // 0x853400 (slider 49): the weapon; the armor slider's range follows its type.
    void OnWeaponChanged(const SSliderNotify* pNotify, int nUnused);
    // 0x8531E0 (slider 48): the armor (the three clothes parts) the weapon allows.
    void OnArmorChanged(const SSliderNotify* pNotify, int nUnused);

public:
    LVector<SSliderSlot>::Type  m_vecSliders;           // +0x10C SLIDER_COUNT slots
    CCustomInfoManager          m_customInfo;           // +0x11C the choices
    CIFCharacterWnd*            m_pPreview;             // +0x21C control 6
    float                       m_fYaw;                 // +0x220 the model's turn (degrees)
    float                       m_fYawSpeed;            // +0x224 degrees per second, slows down
    BYTE                        m_bZoomedIn;            // +0x228
    BYTE                        m_bCameraTargetChanged; // +0x229 Update blends the camera to the target
    BYTE                        abReserved22A[2];
    int                         m_nWeaponIndex;         // +0x22C the weapon slider's position
    CCameraWorking              m_previewCamera;        // +0x230 the preview camera's path
    D3DXVECTOR3                 m_vZoomTarget;          // +0x348 x, y (times the model scale), z
    int                         m_nDescriptionMode;     // +0x354 DESCRIPTION_* (-1 none)
    BYTE                        m_byReserved358;        // +0x358 not touched
    BYTE                        m_bCreateConfirmed;     // +0x359 the dialog's OK was clicked
    BYTE                        m_bKeepWeaponDescription; // +0x35A the armor range is reset by the weapon
    BYTE                        m_byReserved35B;

private:
    CIFWnd* FindControl(int nControlId);   // m_resource.FindValueByKey(nControlId, 1) (inline)
    // 0x8529F0: m_vecSliders.at(nIndex).pSlider (the checked vector access).
    CIFSliderCtrl* GetSlider(int nIndex);

    CPSCharacterCreateEurope(const CPSCharacterCreateEurope&);              // not defined
    CPSCharacterCreateEurope& operator=(const CPSCharacterCreateEurope&);   // not defined
};

// 0x00EED8D4: the CPSCharacterCreateEurope runtime-class record (defined in CPSCharacterCreateEurope.cpp).
extern SGWndRuntimeClass g_CPSCharacterCreateEuropeRuntimeClass;

C_ASSERT(sizeof(CPSCharacterCreateEurope::SSliderSlot) == 0x0C);
C_ASSERT(offsetof(CPSCharacterCreateEurope::SSliderNotify, nPos) == 0x0C);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_vecSliders)         == 0x10C);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_customInfo)         == 0x11C);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_pPreview)           == 0x21C);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_fYaw)               == 0x220);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_bZoomedIn)          == 0x228);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_nWeaponIndex)       == 0x22C);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_previewCamera)      == 0x230);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_vZoomTarget)        == 0x348);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_nDescriptionMode)   == 0x354);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_bCreateConfirmed)   == 0x359);
C_ASSERT(offsetof(CPSCharacterCreateEurope, m_bKeepWeaponDescription) == 0x35A);
C_ASSERT(sizeof(CPSCharacterCreateEurope)                         == 0x35C);

// 0x854790 (a free function of the same obj, used by the other screens): the BYTE offset (not the
// character index) of the first pszFind in psz (stepping with CharNextW), -1 when there is none or
// psz is empty.
int FindWideSubstring(const wchar_t* psz, const wchar_t* pszFind);
