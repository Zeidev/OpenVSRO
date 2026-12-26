#pragma once

#include <stddef.h>           // offsetof
#include <d3d9.h>             // D3DLIGHT9
#include "BSLib/PoolStl.h"    // LVector
#include "CIFFrame.h"
#include "CCObjCharacter.h"
#include "BlendVariable.h"

struct SGWndRuntimeClass;
class CIFStatic;
class CIFButton;
class CIFSliderCtrl;

// CIFChangePlayerModel (RTTI .?AVCIFChangePlayerModel@@, source "...\client\IFChangePlayerModel.cpp"):
// the character skin change window an item opens (interface window 54, CGInterface::ShowPlayerModelChange;
// layout resinfo\ifchangeplayermodel.txt). A preview of the local player (its equipment and avatar
// items) turned by two repeat buttons, the model picked among the usable character models of the
// player's country and gender (slider 33, usableresobjiddata), the body scale (slider 34) and the
// height level (slider 35); apply (button 17, enabled when something changed) uses the inventory item
// with the chosen model and appearance. sizeof 0xA84 (the factory CreateObject 0x7EE790 allocates 2692
// bytes). Runtime-class record 0xEEC788 (registered at 0xD734B0, deleter 0x7EDB70), base CIFFrame.
//
// Primary vtable 0xDCD8CC (CIFFrame's layout); overrides:
//   0 0x7EE360 GetClassMetadataAddress   1 0x7EE380 GetClassMetadataValue   2 0x7EE430 ~CIFChangePlayerModel
//   3 0x7EDBA0 GetSharedDispatchMetadata 10 0x7EECA0 OnCreate              12 0x7EE0A0 UpdateChildrenAndOrder
//  15 0x7EE800 OnPhaseLast              21 0x7EDC30 SetExtentAlias         40 0x7EDFF0 VirtualHook40
//  43 0x7EDC50 CloseWindow
// Message map 0xDCD86C (entries built by the dynamic initializer at 0xD734C0): OnApplyClicked 0x7EDCF0,
// RotatePreviewLeft 0x7EDD40, ResetPreviewRotation 0x7EDD80, RotatePreviewRight 0x7EDDA0, OnSelectType1
// 0x7EDEF0, OnSelectType0 0x7EDF10, OnPlayerModelChanged 0x7EE620, OnBodyScaleChanged 0x7EE3F0,
// OnHeightChanged 0x7EE410.
class CIFChangePlayerModel : public CIFFrame
{
public:
    enum
    {
        CONTROL_NAME            = 12,
        CONTROL_APPLY           = 17,       // CIFButton
        CONTROL_18              = 18,
        CONTROL_31              = 31,
        CONTROL_32              = 32,
        CONTROL_MODEL           = 33,       // CIFSliderCtrl: 1 .. the model count
        CONTROL_BODY_SCALE      = 34,       // CIFSliderCtrl: 0 .. 4
        CONTROL_HEIGHT          = 35,       // CIFSliderCtrl: 0 .. 4
        CONTROL_ROTATE_41       = 41,       // CIFButton (auto-repeat)
        CONTROL_42              = 42,
        CONTROL_ROTATE_43       = 43,       // CIFButton (auto-repeat)
        CONTROL_PREVIEW         = 100,
        CONTROL_TITLE           = 201,      // created by OnCreate
        CONTROL_DRAG_AREA       = 202,      // created by OnCreate
        MODEL_TYPE_COUNT        = 2,        // SCharacterRecord::dwExt1C4 (0 / 1, the gender)
    };

    typedef LVector<DWORD>::Type ModelIdVector;

    // --- CIFFrame slot overrides ---
    // slot 0 (0x7EE360): the CIFChangePlayerModel runtime-class record (0xEEC788).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x7EE380): the record's +0x0C dword (0xEEC794, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x7EE2C0 (scalar deleting 0x7EE430 frees through MemCacheFree).
    virtual ~CIFChangePlayerModel();
    // slot 3 (0x7EDBA0): the message map 0xDCD86C.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x7EECA0): CIFFrame::OnCreate, the layout, the title and drag area, the controls, the
    // usable models, the sliders and the preview light. AL=1.
    virtual char OnCreate(int nParam);
    // slot 12 (0x7EE0A0): while a blend runs the preview takes the scale and the height; the model
    // animates. CIFWnd's update is not called.
    virtual void UpdateChildrenAndOrder();
    // slot 15 (0x7EE800): draw the preview into the window's rect with its own light and camera.
    virtual int OnPhaseLast();
    // slot 21 (0x7EDC30): CIFTileWnd's resize, then the title line follows.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 40 (0x7EDFF0): the sliders from the local player (model type, model, scale, height).
    virtual void VirtualHook40();
    // slot 43 (0x7EDC50): the interface closes the window (ShowPlayerModelChange(0, -1)). 1.
    virtual char CloseWindow();

public:
    // 0x7EE650
    CIFChangePlayerModel();

    // 0x7EE790: factory create entry of the runtime-class record: MemCacheAlloc(0xA84) + ctor; NULL
    // when the allocation fails.
    static CIFChangePlayerModel* CreateObject();
    // 0x7EDB70: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFChangePlayerModel* pObject);

    // 0x7EDBB0: the title over the frame's head and the drag area under it.
    void LayoutTitleControls();
    // 0x7EDC70: the inventory slot of the item that opened the window.
    void SetInventorySlot(int nSlot) { m_nInventorySlot = nSlot; }
    // 0x7EDC80 (inline): the inventory slot of the item.
    int  GetInventorySlot() const { return m_nInventorySlot; }
    // 0x7EDC90: apply is enabled when the model type, the model or the appearance differs from the
    // local player's.
    void UpdateApplyButton();
    // 0x7EDEB0: the model list of byType (MODEL_TYPE_*) on the model slider.
    void SelectModelType(BYTE byType);
    // 0x7EE1B0: the appearance byte (low nibble the body scale preset, high nibble the height level):
    // the first one is taken at once, later ones blend.
    void SetAppearance(BYTE byAppearance);
    // 0x7EE390: the body scale preset nScale (the low nibble).
    void SetBodyScale(int nScale);
    // 0x7EE3C0: the height level nLevel (the high nibble).
    void SetHeightLevel(int nLevel);
    // 0x7EE450: the preview shows model nIndex (1-based, clamped to the list) of the current type
    // with the local player's equipment and avatar items.
    void SelectPlayerModel(int nIndex);
    // 0x7EEB30: the usable character models of the local player's country by type; the current one's
    // index and id.
    void LoadPlayerModels();

    // --- message-map handlers ---
    // 0x7EDDE0: command 0x809: consumed (1).
    int OnMessage809(int wParam, int lParam);
    // 0x7EDD30: control 18: close the window (slot 43).
    void OnCloseClicked();
    // 0x7EDCF0: use the item with the chosen model and appearance; close on success.
    void OnApplyClicked();
    // 0x7EDD40 / 0x7EDDA0: turn the preview by the frame time (0.0015 rad per ms).
    void RotatePreviewLeft();
    void RotatePreviewRight();
    // 0x7EDD80: the preview faces the front again.
    void ResetPreviewRotation();
    // 0x7EDF10 / 0x7EDEF0: model type 0 / 1, then UpdateApplyButton.
    void OnSelectType0();
    void OnSelectType1();
    // 0x7EE620 / 0x7EE3F0 / 0x7EE410: a slider moved (pInfo[3] the value), then UpdateApplyButton.
    void OnPlayerModelChanged(const int* pInfo, int nArgument);
    void OnBodyScaleChanged(const int* pInfo, int nArgument);
    void OnHeightChanged(const int* pInfo, int nArgument);

public:
    CCObjCharacter          m_preview;              // +0x7B0 the model (no owner)
    D3DLIGHT9               m_light;                // +0x954 the preview light (OnCreate)
    BYTE                    m_byAppearance;         // +0x9BC low nibble body scale, high nibble height
    BYTE                    m_pad9BD[3];            // +0x9BD
    float                   m_fYaw;                 // +0x9C0 the preview's turn
    BlendVariable<float>    m_scaleBlend;           // +0x9C4 the uniform model scale
    BlendVariable<float>    m_heightBlend;          // +0x9F0 the height level (ApplyBodyHeightScales)
    int                     m_nInventorySlot;       // +0xA1C (-1 after construction)
    ModelIdVector           m_avecModelIds[MODEL_TYPE_COUNT];   // +0xA20 the usable models by type
    CIFWnd*                 m_pPreview;             // +0xA40 control 100
    int                     m_nModelIndex;          // +0xA44 1-based index into the current list
    DWORD                   m_dwModelId;            // +0xA48 the previewed model (-1: none)
    BYTE                    m_byModelType;          // +0xA4C the shown list
    BYTE                    m_padA4D[3];            // +0xA4D
    CIFWnd*                 m_pName;                // +0xA50 control 12
    CIFButton*              m_pApplyButton;         // +0xA54 control 17
    CIFWnd*                 m_pControl18;           // +0xA58
    CIFWnd*                 m_pControl31;           // +0xA5C
    CIFWnd*                 m_pControl32;           // +0xA60
    CIFSliderCtrl*          m_pModelSlider;         // +0xA64 control 33
    CIFSliderCtrl*          m_pBodyScaleSlider;     // +0xA68 control 34
    CIFSliderCtrl*          m_pHeightSlider;        // +0xA6C control 35
    CIFButton*              m_pRotateButton41;      // +0xA70
    CIFButton*              m_pRotateButton43;      // +0xA74
    CIFWnd*                 m_pControl42;           // +0xA78
    CIFStatic*              m_pTitle;               // +0xA7C CONTROL_TITLE
    CIFWnd*                 m_pDragArea;            // +0xA80 CONTROL_DRAG_AREA

private:
    CIFChangePlayerModel(const CIFChangePlayerModel&);            // not defined
    CIFChangePlayerModel& operator=(const CIFChangePlayerModel&); // not defined
};

C_ASSERT(sizeof(CIFChangePlayerModel) == 0xA84);
C_ASSERT(offsetof(CIFChangePlayerModel, m_preview)         == 0x7B0);
C_ASSERT(offsetof(CIFChangePlayerModel, m_light)           == 0x954);
C_ASSERT(offsetof(CIFChangePlayerModel, m_byAppearance)    == 0x9BC);
C_ASSERT(offsetof(CIFChangePlayerModel, m_fYaw)            == 0x9C0);
C_ASSERT(offsetof(CIFChangePlayerModel, m_scaleBlend)      == 0x9C4);
C_ASSERT(offsetof(CIFChangePlayerModel, m_heightBlend)     == 0x9F0);
C_ASSERT(offsetof(CIFChangePlayerModel, m_nInventorySlot)  == 0xA1C);
C_ASSERT(offsetof(CIFChangePlayerModel, m_avecModelIds)    == 0xA20);
C_ASSERT(offsetof(CIFChangePlayerModel, m_pPreview)        == 0xA40);
C_ASSERT(offsetof(CIFChangePlayerModel, m_nModelIndex)     == 0xA44);
C_ASSERT(offsetof(CIFChangePlayerModel, m_dwModelId)       == 0xA48);
C_ASSERT(offsetof(CIFChangePlayerModel, m_byModelType)     == 0xA4C);
C_ASSERT(offsetof(CIFChangePlayerModel, m_pName)           == 0xA50);
C_ASSERT(offsetof(CIFChangePlayerModel, m_pModelSlider)    == 0xA64);
C_ASSERT(offsetof(CIFChangePlayerModel, m_pTitle)          == 0xA7C);
C_ASSERT(offsetof(CIFChangePlayerModel, m_pDragArea)       == 0xA80);

// 0x00EEC788: the CIFChangePlayerModel runtime-class record (defined in CIFChangePlayerModel.cpp).
extern SGWndRuntimeClass g_CIFChangePlayerModelRuntimeClass;
