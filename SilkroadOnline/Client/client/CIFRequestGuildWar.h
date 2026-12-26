#pragma once

#include <stddef.h>           // offsetof
#include "BSLib/PoolStl.h"    // LWString, LString, LVector, LHashMap
#include "CIFFrame.h"

struct SGWndRuntimeClass;
class CIFButton;
class CIFStatic;
class CIFMessageBox;

// CIFRequestGuildWar (RTTI .?AVCIFRequestGuildWar@@, IFRequestGuildWar.cpp): the guild war dialog
// (CGInterface window 59) in one of three modes: 1 the request (resinfo\ifguildwarrequest.txt: the
// enemy guild name edit 55, the victory point combo 23, the war period combos 24 days / 25 hours /
// 26 ten minutes, the gold label 40 with its gold input box), 2 the confirmation of the own request
// (ifguildwarconfirm.txt) and 3 the agreement to a received request (ifguildwaragree.txt). OK (5)
// sends the request / the answer (SInterfaceNetSender); cancel (6) and Esc close. The war period packs days, hours
// and ten minutes into one DWORD (0x7FFFFFFF: unlimited). sizeof 0x858 (the factory CreateObject
// 0x71BEC0 allocates 2136 bytes). Runtime-class record 0xEEB530 (registered at 0xD6F250, deleter
// 0x71A4C0), base CIFFrame.
//
// Primary vtable 0xDB18FC (CIFFrame's 50 slots); overrides:
//   0 0x71AFC0 GetClassMetadataAddress   1 0x71AFE0 GetClassMetadataValue   2 0x71B020 ~CIFRequestGuildWar
//   3 0x71A4E0 GetSharedDispatchMetadata 10 0x71B8A0 OnCreate               21 0x71A740 SetExtentAlias
//  43 0x71A760 CloseWindow
// Secondary (CTextBoard, 0xDB18B4): only slot 0 0x71AFD0 (dtor thunk).
// Message map 0xDB1838 (entries filled by the dynamic initializer 0xD6F280): WM_CHAR OnKeyChar
// 0x71A6F0, click on 5 / 6 OnButtonClicked 0x71C480, click on 28 OnGoldClicked 0x71AE80, selection
// of 24 / 25 / 26 OnPeriodSelected 0x71A5A0, message 0x8074 (the gold box's OK) OnGoldBoxResult
// 0x71A880.
class CIFRequestGuildWar : public CIFFrame
{
public:
    enum
    {
        CONTROL_OK              = 5,
        CONTROL_CANCEL          = 6,
        CONTROL_TEXT            = 10,
        CONTROL_VICTORY_POINT   = 23,
        CONTROL_DAYS            = 24,
        CONTROL_HOURS           = 25,
        CONTROL_MINUTES         = 26,
        CONTROL_GOLD_BUTTON     = 28,
        CONTROL_VICTORY_TEXT    = 31,
        CONTROL_PERIOD_TEXT     = 32,
        CONTROL_GOLD            = 40,
        CONTROL_GUILD_NAME      = 55,
        CONTROL_TITLE           = 200,
        CONTROL_DRAG_AREA       = 201,
        CONTROL_GOLD_BOX        = 250,
    };

    // The dialog modes (SetDialogMode, CGInterface::ToggleRequestGuildWarWnd).
    enum
    {
        MODE_REQUEST            = 1,
        MODE_CONFIRM            = 2,
        MODE_AGREEMENT          = 3,
    };

    // The "unlimited" entries of the war period combos (the last entry of each list).
    enum
    {
        DAYS_UNLIMITED          = 31,
        HOURS_UNLIMITED         = 24,
        MINUTES_UNLIMITED       = 6,
        WAR_PERIOD_UNLIMITED    = 0x7FFFFFFF,
    };

    // --- CIFFrame slot overrides ---
    // slot 0 (0x71AFC0): the CIFRequestGuildWar runtime-class record (0xEEB530).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x71AFE0): the record's +0x0C dword (0xEEB53C, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor 0x71AEE0 (scalar deleting 0x71B020 frees through MemCacheFree).
    virtual ~CIFRequestGuildWar();
    // slot 3 (0x71A4E0): the message map 0xDB1838.
    virtual void* GetSharedDispatchMetadata();
    // slot 10 (0x71B8A0): CIFFrame's, the title (200) and drag area (201), the texts of the combos.
    // AL=1.
    virtual char OnCreate(int nParam);
    // slot 21 (0x71A740): CIFTileWnd's, then the title and drag area follow the width.
    virtual int SetExtentAlias(int cx, int cy);
    // slot 43 (0x71A760): the gold box closes, then CIFWnd's. 1.
    virtual char CloseWindow();

public:
    // 0x71B790
    CIFRequestGuildWar();

    // 0x71BEC0: factory create entry of the runtime-class record: MemCacheAlloc(0x858) + ctor; NULL
    // when the allocation fails.
    static CIFRequestGuildWar* CreateObject();
    // 0x71A4C0: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CIFRequestGuildWar* pObject);

    // 0x71A780 (stdcall): the days / hours / ten minutes of the war period dwPeriod (unlimited: 31,
    // 24, 6).
    static void DecodeWarPeriod(DWORD dwPeriod, DWORD* pdwDays, DWORD* pdwHours, DWORD* pdwMinutes);
    // 0x71A810 (stdcall): the war period of the combo entries (any unlimited one: unlimited).
    static void EncodeWarPeriod(DWORD dwDays, DWORD dwHours, DWORD dwMinutes, DWORD* pdwPeriod);

    // 0x71B620 (CGInterface::ToggleRequestGuildWarWnd): the layout of mode byMode (MODE_*), the OK
    // and cancel buttons. 0 for an unknown mode.
    BYTE SetDialogMode(BYTE byMode);
    // 0x71BF30 (packets, OnButtonClicked): the war: the enemy guild strGuildName, the victory point
    // entry dwVictoryPointId, the war period dwWarPeriod and the gold n64Gold into the controls of
    // the mode (the request's combos, or the confirmation / agreement texts and parameters).
    void SetWarDetails(LWString strGuildName, DWORD dwVictoryPointId, DWORD dwWarPeriod, __int64 n64Gold);
    // 0x71B690: params[pszName], -1 when absent.
    DWORD GetParam(const char* pszName);
    // 0x71BE10 (packets, SetWarDetails): params[pszName] = dwValue.
    void SetParam(const char* pszName, DWORD dwValue);

    // --- message-map handlers ---
    // 0x71A6F0: Esc closes the window (1); other characters 0.
    int  OnKeyChar(int nChar, int nParam2, int nParam3);
    // 0x71C480: OK / cancel by the mode: the request checks the guild name and the gold and moves on
    // to the confirmation; the confirmation sends the request; the agreement sends the answer (a
    // refusal is announced). The window closes.
    void OnButtonClicked();
    // 0x71AE80: the gold label (28): the gold input box, unless the storage, the stall or a modal
    // state is open.
    void OnGoldClicked();
    // 0x71A5A0: a period combo changed: an unlimited entry makes all three unlimited, a limited one
    // all three limited; OK is enabled while any of them is not 0.
    void OnPeriodSelected(const int* pInfo, const void* pArgument);
    // 0x71A880: the gold box's OK: the typed gold into the gold label. 1.
    int  OnGoldBoxResult(CIFMessageBox* pBox, int nResult);

private:
    // 0x71A4F0: the title (200) and the drag area (201) across the width.
    void LayoutTitle();
    // 0x71A570: the gold box is destroyed.
    void DestroyGoldBox();
    // 0x71ABF0: the gold input box (250): a numeric store box up to the inventory's gold (at most
    // 500 000 000).
    void OpenGoldBox();
    // 0x71B070 / 0x71AAD0 / 0x71A9B0: the layouts of the three modes.
    void LoadRequestLayout();
    void LoadConfirmLayout();
    void LoadAgreementLayout();

public:
    BYTE                    m_byDialogMode;         // +0x7B0 MODE_*
    BYTE                    m_abyPad7B1[7];
    __int64                 m_n64Gold;              // +0x7B8 the gold of the war
    LWString                m_strGuildName;         // +0x7C0 the enemy guild
    CIFButton*              m_pOkButton;            // +0x7DC control 5
    CIFButton*              m_pCancelButton;        // +0x7E0 control 6
    CIFStatic*              m_pTitle;               // +0x7E4 control 200
    CIFWnd*                 m_pDragArea;            // +0x7E8 control 201 (CIFDragableArea)
    CIFMessageBox*          m_pGoldBox;             // +0x7EC control 250
    LHashMap<LString, DWORD>::Type m_params;        // +0x7F0 named parameters (GetParam / SetParam)
    LVector<LWString>::Type m_vecVictoryPoints;     // +0x818 the victory point texts
    LVector<LWString>::Type m_vecDays;              // +0x828 "00<day>" .. "30<day>", unlimited
    LVector<LWString>::Type m_vecHours;             // +0x838 "00<hour>" .. "23<hour>", unlimited
    LVector<LWString>::Type m_vecMinutes;           // +0x848 "00<min>" .. "50<min>", unlimited

private:
    CIFRequestGuildWar(const CIFRequestGuildWar&);            // not defined
    CIFRequestGuildWar& operator=(const CIFRequestGuildWar&); // not defined
};

C_ASSERT(sizeof(CIFRequestGuildWar) == 0x858);
C_ASSERT(offsetof(CIFRequestGuildWar, m_byDialogMode)     == 0x7B0);
C_ASSERT(offsetof(CIFRequestGuildWar, m_n64Gold)          == 0x7B8);
C_ASSERT(offsetof(CIFRequestGuildWar, m_strGuildName)     == 0x7C0);
C_ASSERT(offsetof(CIFRequestGuildWar, m_pOkButton)        == 0x7DC);
C_ASSERT(offsetof(CIFRequestGuildWar, m_pGoldBox)         == 0x7EC);
C_ASSERT(offsetof(CIFRequestGuildWar, m_params)           == 0x7F0);
C_ASSERT(offsetof(CIFRequestGuildWar, m_vecVictoryPoints) == 0x818);
C_ASSERT(offsetof(CIFRequestGuildWar, m_vecDays)          == 0x828);
C_ASSERT(offsetof(CIFRequestGuildWar, m_vecHours)         == 0x838);
C_ASSERT(offsetof(CIFRequestGuildWar, m_vecMinutes)       == 0x848);

// 0x00EEB530: the CIFRequestGuildWar runtime-class record (defined in CIFRequestGuildWar.cpp).
extern SGWndRuntimeClass g_CIFRequestGuildWarRuntimeClass;
