#pragma once

#include <windows.h>          // BYTE, DWORD, MSG
#include <stddef.h>           // offsetof
#include <d3dx9math.h>        // D3DXVECTOR3
#include "BSLib/PoolStl.h"    // LVector / LMap / LMultiMap / LString / LWString
#include "CPSOuterInterface.h"
#include "CAnimationCallback.h"
#include "CCObjAnimation.h"

class CIFWnd;
class CGFXVideo3d;

// CPSCharacterSelect (RTTI .?AVCPSCharacterSelect@@, vftable 0xDD811C, 41 slots; secondary
// CAnimationCallback vftable 0xDD8110; sizeof 0x230 -- the factory CreateObject 0x860950 allocates 560
// bytes; source "D:\vss-od\Silkroad\Client\client\PSCharacterSelect.cpp"). Bases CPSOuterInterface at +0
// and CAnimationCallback at +0x10C. The character select screen (layout resinfo\pscharacterselect.txt):
// the characters of the account (0x7007 action 2 -> 0xB007) stand in a row before the camera, four per
// page; clicking one shows its information and moves the camera to it; from there the game is joined
// (0x7001), the character deleted / restored (0x7007 actions 3 / 5), or renamed on a unity server
// (0x7450). "Create" turns the camera to the race idols (Europe / China); choosing one runs
// CPSCharacterCreateEurope / China as the child process.
//
// Vtable (slot: address name), inherited slots in brackets:
//   0 0x860800 GetClassMetadataAddress      1 0x860810 GetClassMetadataValue    2 0x860930 ~CPSCharacterSelect
//   3 0x854850 GetSharedDispatchMetadata (the message map 0xDD76B8)
//  [4 CObjChild]                            5 0x85DD90 OnTimer (the race selection timer 1)
//   6 0x85FC60 ReturnZeroForArgument (ProcessPacket)
//  [7..9 CGWndBase]
//  10 0x85EB10 OnCreate                    11 0x85B100 OnDestroy (the characters released)
//  12 0x85CE30 UpdateChildrenAndOrder      13 0x85A8C0 DispatchEnabledPhases (Render)
//  [14..16 CGWnd]                          17 0x85DDB0 DispatchInputTree
//  [18..37 CGWndBase / CGWnd]  [38, 39 CProcess]  [40 CPSOuterInterface::ShowQuitDialog]
// CAnimationCallback: 0 0x8548A0 OnAnimationEvent (0)   [1 CAnimationCallback::OnAnimationState]
//
// Message map 0xDD76B8 {base 0xE08E2C, entries 0xEC2E90; filled by the dynamic initializer 0xD74E60}:
//   command 12 -> OnCreateCharacterClicked    13 -> OnBackClicked            14 -> OnStartClicked
//   15 -> OnDeleteClicked     16 -> OnCancelEntry     17 -> OnCancelCreation    25 -> OnRestoreClicked
//   42 -> ConfirmDeleteOrRestore    43 -> OnCancelDeleteConfirm    45 -> PreviousPage    46 -> NextPage
//   902 -> OnUnityServerCloseClicked    926 -> RequestRenameValidation    927 -> OnConfirmRename
//   928 -> CancelRename    942 -> HideNameDuplicate    message 0x8064 -> OnFadeNotify
//   (entry 0: an empty handler 0x854A80, `xor eax, eax; retn 0Ch`)
class CPSCharacterSelect : public CPSOuterInterface, public CAnimationCallback
{
public:
    struct SCharacterInfo;   // CPSCharacterSelect_SCharacterInfo.h

    // A camera key of the screen's static paths (32 bytes; the time is not read, the callers pass
    // their own).
    struct SCameraKey
    {
        float       fTime;          // +0x00
        D3DXVECTOR3 vPosition;      // +0x04
        float       afTrack[4];     // +0x10 pitch, yaw, roll, distance
    };

    // Where a character stands (16 bytes).
    struct SSlotPlacement
    {
        D3DXVECTOR3 vPosition;      // +0x00
        float       fYaw;           // +0x0C
    };

    // m_nState, the screen's state machine (Update).
    enum
    {
        STATE_INTRO             = 0,    // the camera flies in; then the page arrows are placed
        STATE_LAYOUT            = 1,    // place the rename markers of the page
        STATE_SELECT            = 2,    // the characters are picked under the mouse
        STATE_FOCUS             = 3,    // the camera moves to the chosen character
        STATE_RELAYOUT          = 4,
        STATE_FOCUSED           = 5,    // the chosen character's information is up
        STATE_UNFOCUS           = 6,    // the camera returns to the row
        STATE_RACE_INTRO        = 7,    // the camera turns to the race idols
        STATE_RACE_SELECT       = 8,    // the idols are picked under the mouse
        STATE_RACE_CONFIRM      = 9,    // the camera moves to the chosen idol
        STATE_WAIT_RACE         = 10,
        STATE_RACE_CANCEL       = 11,   // the camera returns from the idols
        STATE_CREATING          = 12,   // the character creation process runs
        STATE_LEAVE             = 13,   // back to the title screen
        STATE_JOINING           = 14,   // 0xB001 accepted: switching to the game
        STATE_DELETE_CONFIRM    = 15,   // the delete / restore question is up
    };

    // m_bySelectAction: why SetSelectedCharacter runs.
    enum
    {
        SELECT_NONE             = 0,
        SELECT_CLICKED          = 1,
        SELECT_LIST_REFRESHED   = 2,    // a delete / restore answer: the camera starts where it is
        SELECT_CREATE           = 3,
    };

    // m_nRenameReason (unity server rename dialog 920).
    enum
    {
        RENAME_CHARACTER        = 1,
        RENAME_GUILD            = 2,
    };

    enum
    {
        CHARACTERS_PER_PAGE     = 4,
        MAX_CHARACTERS          = 4,
        RACE_COUNT              = 2,    // idols 0 Europe, 1 China (2 = the lizard, decoration)
        IDOL_COUNT              = 3,
        TIMER_RACE_SELECTION    = 1,
        NO_SELECTION            = 0xFF,
    };

public:
    // slot 0 (0x860800): return the CPSCharacterSelect runtime-class record (0x00EED914).
    virtual void* GetClassMetadataAddress();
    // slot 1 (0x860810): return the record's +0x0C dword (0x00EED920, its base-class link).
    virtual INT_PTR GetClassMetadataValue();
    // slot 2: real destructor body 0x8606C0 (the models, the map, the vectors, then the base); scalar
    // deleting thunk 0x860930 frees through MemCacheFree.
    virtual ~CPSCharacterSelect();
    // slot 3 (0x854850): the CPSCharacterSelect message map (0xDD76B8).
    virtual void* GetSharedDispatchMetadata();
    // slot 5 (0x85DD90): timer TIMER_RACE_SELECTION stops itself and confirms the race. No base call.
    virtual void OnTimer(DWORD dwTimerId);
    // slot 6 (0x85FC60): ProcessPacket: 0xB007 (character list / delete / restore / name check),
    // 0xB450 (rename answers), 0xB001 (join answer), 0xFFC (notice). 1 when handled; an unknown
    // message is logged and skipped (0).
    virtual int ReturnZeroForArgument(void* pMsg);
    // slot 10 (0x85EB10): build the screen and request the character list. 1.
    virtual char OnCreate(int nParam);
    // slot 11 (0x85B100): release the characters of the sorted list and the slot placements. 1.
    virtual char OnDestroy();
    // slot 12 (0x85CE30): the base update, the camera path, the deletion countdown of the chosen
    // character, the state machine, the character fades.
    virtual void UpdateChildrenAndOrder();
    // slot 13 (0x85A8C0): render (not while a creation process runs): the characters and their name
    // labels, the idols, the box, the lizard.
    virtual int DispatchEnabledPhases();
    // slot 17 (0x85DDB0): WM_CLOSE quits; a left click chooses the character / the idol under the
    // mouse. 0.
    virtual char DispatchInputTree(MSG* pMsg);

    // CAnimationCallback slot 0 (0x8548A0): 0.
    virtual int OnAnimationEvent(int nParam1, INT_PTR nParam2, int nParam3);

public:
#ifdef CLIENT_CHARSELECT_DOUBLE_CLICK
    // Not in the original: CGame::OnInputEvent passes every WM_LBUTTONDBLCLK here, as the screen is
    // disabled (input lock) while the camera moves; the second click on the character the first
    // chose starts the game.
    void OnLeftDoubleClick();
#endif

    // 0x860820: the bases, the empty lists, the models; no character chosen.
    CPSCharacterSelect();

    // 0x860950: factory create entry: MemCacheAlloc(0x230) + ctor; NULL when the allocation fails.
    static CPSCharacterSelect* CreateObject();
    // 0x854770: factory destroy entry: deleting destructor (slot 2, flags 1) on a non-null object.
    static void DestroyObject(CPSCharacterSelect* pObject);

    // 0x8560E0: send 0x7007 action 2 (the character list); one input lock.
    void RequestCharacterList();
    // 0x856530: show (with the texts of m_nRenameReason and strName in 924) / hide the unity server
    // rename dialog 920 and the dim 19.
    void SetRenameDialogVisible(BYTE bShow, LWString strName);
    // 0x856DA0: the new name in 925 has 2..12 bytes (multibyte) and passes the name filter; else the
    // error and state STATE_FOCUSED.
    bool ValidateNewCharacterName();
    // 0x858E50: the page arrows (45 / 46), the page text (50) and the rename markers of the page.
    void UpdatePageControls();
    // 0x85B400: release every character, empty the lists and the slot placements; no pages.
    void ClearCharacterLists();
    // 0x85B1F0: the row view: the camera flies in from the far key (2 s), the info windows hidden;
    // state STATE_INTRO.
    void ResetSelectionView();
    // 0x85B560 (index BeginRaceSelection; command 13 through 0x85DE40): the camera flies out (2 s),
    // the screen fades to black; state STATE_LEAVE (back to the title).
    void LeaveToTitle();
    // 0x85B680: the chosen character (s_bySelectedCharacter): with bEnter its information (name,
    // HP / MP bars, experience, stat points, level) and the screenshot tag; the delete / restore
    // buttons; the camera moves to it (2 s; 1 s without bEnter); the name labels fade out; state
    // STATE_FOCUS.
    void SetSelectedCharacter(BYTE bEnter);
    // 0x85C1D0 (index BeginCharacterSelection): the information hidden, the camera back to the row
    // (2 s); state STATE_UNFOCUS.
    void ReturnToRow();
    // 0x85C4A0 (index BeginCharacterCreation): the row hidden, the camera to the race idols
    // (5 s, through the race keys); state STATE_RACE_INTRO.
    void BeginRaceSelection();
    // 0x85C7E0 (index ReturnToCharacterSelection): the camera back from the idols (5 s); state
    // STATE_RACE_CANCEL.
    void CancelRaceSelection();
    // 0x85CA10: the hovered idol becomes the race (s_nChosenRace); the camera moves to it (1 s); state
    // STATE_RACE_CONFIRM. Not for the lizard (an error message).
    void ConfirmRaceSelection();
    // 0x85DEF0: order the characters by level and experience (highest first) into m_vecSorted, place
    // their models on the slots, and the rename markers.
    void SortCharacters();
    // 0x85F840 (0xB007 action 2): read the list into new SCharacterInfo, sort them; on the first list
    // after a delete / restore the chosen character is shown again.
    void ReadCharacterList(CMsgStreamBuffer* pMsg);

    // 0x8548D0: show / hide the unity server window 900 (and the dim 19).
    void ShowUnityServerWindow(BYTE bShow);
    // 0x858770 (command 14 through 0x858BF0): join the game with the chosen character (0x7001); the
    // party item mode follows its country.
    void SendJoinRequest();
    // 0x858950: show (the delete or the restore question of the chosen character) / hide the
    // confirmation window 20.
    void ShowDeleteConfirm(BYTE bShow);

    // --- message-map handlers ---
    // 0x854A80: WM_CHAR: not consumed (0).
    int OnChar(int nChar, int nRepeat, int nFlags);
    // 0x85DE50 (command 12): fewer than MAX_CHARACTERS: BeginRaceSelection; else the error.
    void OnCreateCharacterClicked();
    // 0x85DE40 (command 13): LeaveToTitle.
    void OnBackClicked();
    // 0x858BF0 (command 14): SendJoinRequest.
    void OnStartClicked();
    // 0x858B40 (command 15): a guild / academy member gets a warning; else ShowDeleteConfirm(1).
    void OnDeleteClicked();
    // 0x85DE30 (command 16): ReturnToRow.
    void OnCancelEntry();
    // 0x85DE20 (command 17): CancelRaceSelection.
    void OnCancelCreation();
    // 0x858B30 (command 25): ShowDeleteConfirm(1).
    void OnRestoreClicked();
    // 0x858C00 (command 42): send the delete (0x7007 action 3) or restore (action 5) of the chosen
    // character.
    void ConfirmDeleteOrRestore();
    // 0x858E30 (command 43): ShowDeleteConfirm(0); state STATE_FOCUSED.
    void OnCancelDeleteConfirm();
    // 0x860310 (command 45) / 0x860450 (command 46): the previous / next page.
    void PreviousPage();
    void NextPage();
    // 0x854A40 (command 902): ShowUnityServerWindow(0).
    void OnUnityServerCloseClicked();
    // 0x857B40 (command 926): check the new name: 0x7007 action 4 (a character name) or 0x7450
    // action 3 (a guild name).
    void RequestRenameValidation();
    // 0x859060 (command 927): send the rename (0x7450 action 1 character / 2 guild).
    void OnConfirmRename();
    // 0x85E4F0 (command 928): unless the name-in-use window is up: ReturnToRow and hide the dialog.
    void CancelRename();
    // 0x854A50 (command 942): hide the name-in-use window 940.
    void HideNameDuplicate();
    // 0x8548B0 (message 0x8064, a fade finished): one input lock released when it came from the
    // confirmation window 20. 1.
    int  OnFadeNotify(int wParam, int lParam);

    // 0x85E900: the slot placements of nCount characters: per page four steps from s_slotFirst toward
    // s_slotLast; the last page spreads its characters over the same distance.
    static void BuildSlotLayout(int nCount);
    // 0x85AFF0: the screen position of every slot (all on the first one's row) into
    // s_vecLabelPositions.
    static void ProjectLabelPositions(CGFXVideo3d* pCamera);

    // 0xEC2D60 / 0xEC2D61 / 0xEC2D64 / 0xEC2D68
    static BYTE s_bySelectedCharacter;   // the chosen character (index into m_vecSorted), 0xFF none
    static BYTE s_bCameraPathActive;     // 1: Update advances the camera path
    static int  s_nHoveredRace;          // the idol under the mouse (-1 none)
    static int  s_nChosenRace;           // the race ConfirmRaceSelection took (-1 none)
    // 0xEC2D88: the row view's camera keys (far, near); 0xEC2DC8: the path to the race idols.
    static SCameraKey s_aRowCameraKeys[2];
    static SCameraKey s_aRaceCameraKeys[4];
    // 0xEC2E48 / 0xEC2E58: the first and the last slot of a page.
    static SSlotPlacement s_slotFirst;
    static SSlotPlacement s_slotLast;
    // 0xEED8F4: the slot placements (BuildSlotLayout); 0xEED904: their screen positions.
    static LVector<SSlotPlacement>::Type s_vecSlotPlacements;
    static LVector<D3DXVECTOR3>::Type    s_vecLabelPositions;
    // 0xDD76A8: the rename markers of the four slots of a page.
    static const int s_aRenameMarkerIds[CHARACTERS_PER_PAGE];

public:
    DWORD                           m_adwReserved110[2];    // +0x110 not touched
    int                             m_bRaceClicked;         // +0x118 an idol was clicked (stops the hover)
    BYTE                            m_bListReceived;        // +0x11C a list arrived since OnCreate
    BYTE                            m_bDeleteMode;          // +0x11D the confirmation asks to delete (else restore)
    BYTE                            abReserved11E[2];
    float                           m_fMinuteTimer;         // +0x120 seconds into the current minute
    DWORD                           m_dwMinutes;            // +0x124 minutes since the list
    DWORD                           m_dwShownMinutes;       // +0x128 m_dwMinutes of the shown countdown
    BYTE                            m_byCharacterCount;     // +0x12C
    BYTE                            m_byPage;               // +0x12D
    BYTE                            m_byPageCount;          // +0x12E
    BYTE                            m_bySelectAction;       // +0x12F SELECT_*
    LVector<SCharacterInfo*>::Type  m_vecSorted;            // +0x130 the shown order (SortCharacters)
    LVector<SCharacterInfo*>::Type  m_vecCharacters;        // +0x140 the list order (owning)
    LMultiMap<LString, SCharacterInfo*>::Type m_mapSortKeys; // +0x150 "level experience" -> character
    int                             m_nRenameReason;        // +0x15C RENAME_*
    CCObjAnimation                  m_aIdols[IDOL_COUNT];   // +0x160 Europe, China, lizard
    CCObjAnimation                  m_box;                  // +0x1F0
    int                             m_bLizardPlaying;       // +0x220
    void*                           m_pLizardAnimation;     // +0x224 PlayDefaultAnimation result
    CIFWnd*                         m_apRaceWnd[RACE_COUNT];// +0x228 the idol captions (11 Europe, 9 China)

private:
    CIFWnd* FindControl(int nControlId);   // m_resource.FindValueByKey(nControlId, 1) (inline)
    // 0x854860 (inline): fade pWnd from its current alpha to byAlpha.
    static void FadeControl(CIFWnd* pWnd, BYTE byAlpha, float fSeconds, BYTE byMode);
    // Inline in the callers: the main frame's camera takes the screen camera's sample.
    void ApplyCameraToMainFrame();
    SCharacterInfo* GetSelectedCharacter();   // m_vecSorted.at(s_bySelectedCharacter) (0x857E40)
    // The number of characters on the current page (inline).
    int  GetPageCharacterCount() const;
    // The rename-marker / page layout of PreviousPage / NextPage (inline twice).
    void PlaceRenameMarkers(int nCount);

    CPSCharacterSelect(const CPSCharacterSelect&);              // not defined
    CPSCharacterSelect& operator=(const CPSCharacterSelect&);   // not defined
};

// 0x00EED914: the CPSCharacterSelect runtime-class record (defined in CPSCharacterSelect.cpp).
extern SGWndRuntimeClass g_CPSCharacterSelectRuntimeClass;

C_ASSERT(sizeof(CPSCharacterSelect::SCameraKey)     == 0x20);
C_ASSERT(sizeof(CPSCharacterSelect::SSlotPlacement) == 0x10);
C_ASSERT(offsetof(CPSCharacterSelect, m_adwReserved110)  == 0x110);
C_ASSERT(offsetof(CPSCharacterSelect, m_bRaceClicked)    == 0x118);
C_ASSERT(offsetof(CPSCharacterSelect, m_bListReceived)   == 0x11C);
C_ASSERT(offsetof(CPSCharacterSelect, m_fMinuteTimer)    == 0x120);
C_ASSERT(offsetof(CPSCharacterSelect, m_byCharacterCount)== 0x12C);
C_ASSERT(offsetof(CPSCharacterSelect, m_bySelectAction)  == 0x12F);
C_ASSERT(offsetof(CPSCharacterSelect, m_vecSorted)       == 0x130);
C_ASSERT(offsetof(CPSCharacterSelect, m_vecCharacters)   == 0x140);
C_ASSERT(offsetof(CPSCharacterSelect, m_mapSortKeys)     == 0x150);
C_ASSERT(offsetof(CPSCharacterSelect, m_nRenameReason)   == 0x15C);
C_ASSERT(offsetof(CPSCharacterSelect, m_aIdols)          == 0x160);
C_ASSERT(offsetof(CPSCharacterSelect, m_box)             == 0x1F0);
C_ASSERT(offsetof(CPSCharacterSelect, m_bLizardPlaying)  == 0x220);
C_ASSERT(offsetof(CPSCharacterSelect, m_apRaceWnd)       == 0x228);
C_ASSERT(sizeof(CPSCharacterSelect)                      == 0x230);
