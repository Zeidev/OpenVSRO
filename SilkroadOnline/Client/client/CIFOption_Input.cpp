#include "CIFOption_Input.h"
#include "CIFOption.h"                          // g_CIFOptionRuntimeClass (the parent test of OnKeyDown)
#include "CIFRadioButton.h"
#include "CIFScrollManager.h"
#include "CIFKeyOptionSlot.h"
#include "CGInterface.h"                        // g_pCGInterface: the wheel mode and the key bindings
#include "CTextStringManager.h"                 // g_TextStringManager
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new
#include <stdlib.h>                             // free
#include <string.h>                             // memset / memcpy

// --- runtime-class record ---
// 0x00EEB0B8 (registered at 0xD6E070): "CIFOption_Input", sizeof 0x94C, base CIFFrame.
SGWndRuntimeClass g_CIFOption_InputRuntimeClass("CIFOption_Input", CIFOption_Input::CreateObject,
                                                CIFOption_Input::DestroyObject, &g_CIFFrameRuntimeClass,
                                                sizeof(CIFOption_Input), 0);

// 0xDABC90: the CIFOption_Input message map (entries 0xEBA540).
BEGIN_MSGMAP(CIFOption_Input, CIFWnd)
    MSGMAP_ENTRY(0x101, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFOption_Input::OnKeyDown)    // 0x6F17E0
    MSGMAP_ENTRY(0x100, 0x0, 0, 0, MSGSIG_I_WPARAM_LOWORD_LPARAM, CIFOption_Input::AssignSelectedKey) // 0x6F1FF0
    MSGMAP_ENTRY(0x1, 0x0, 20, 20, MSGSIG_V, CIFOption_Input::OnMouseModeClicked)                // 0x6F1830
    MSGMAP_ENTRY(0x1, 0x0, 100, 100, MSGSIG_V, CIFOption_Input::OnBindingClick)                  // 0x6F1840
END_MSGMAP()

namespace
{
    const char* const s_szLayout        = "resinfo\\ifoption_input.txt";
    const char* const s_szSectionCreate = "Create";
    const char* const s_szKeyRowTexture = "interface\\option\\opt_key.ddj";
    const int         KEY_ESCAPE        = 27;

    // The wheel-mode radio button: two units in a column.
    const int MOUSE_MODE_UNIT_SPACING = 22;
    const int MOUSE_MODE_LABEL_OFFSET = 30;
    const int MOUSE_MODE_LABEL_WIDTH  = 299;
    const int MOUSE_MODE_COUNT        = 2;

    // The hotkey list: two columns of 156 x 28 rows, 10 visible.
    const int KEY_LIST_MARGIN_X      = 5;
    const int KEY_LIST_MARGIN_Y      = 6;
    const int KEY_LIST_ROW_HEIGHT    = 30;
    const int KEY_LIST_COLUMN_COUNT  = 2;
    const int KEY_LIST_COLUMN_WIDTH  = 155;
    const int KEY_LIST_VISIBLE_ROWS  = 10;
    const int KEY_ROW_WIDTH          = 156;
    const int KEY_ROW_HEIGHT         = 28;

    // The action of each hotkey row, in the order OnCreate labels them (0xD96794 .. ).
    struct SKeyRowLabel
    {
        int            nRow;
        const wchar_t* pszTextKey;
    };
    const SKeyRowLabel s_aKeyRowLabels[CIFOption_Input::KEY_BINDING_COUNT] =
    {
        {  0, L"UIIT_STT_CHARACTER" },
        {  1, L"UIIT_STT_INVENTORY" },
        {  2, L"UIIT_STT_SKILL" },
        {  3, L"UIIT_STT_ACTION" },
        {  4, L"UIIT_STT_PARTY" },
        {  5, L"UIIT_STT_QUEST" },
        {  6, L"UIIT_STT_COMMUNITY" },
        {  7, L"UIIT_STT_WORLDMAP" },
        {  8, L"UIIT_STT_HWANMODE" },
        {  9, L"UIIT_STT_HELP" },
        { 10, L"UIIT_STT_VIEW_DROPPED_ITEM" },
        { 11, L"UIIT_STT_MOUSE_RIGHT_BUTTON" },
        { 12, L"UIIT_CTL_TOG_SIT_STAND_TT" },
        { 13, L"UIIT_CTL_AUTOGET_TT" },
        { 14, L"UIIT_STT_OPTION_COS_INFO" },
        { 15, L"UIIT_STT_OPTION_COS_RIDE" },
        { 16, L"UIIT_STT_OPTION_COS_SUMMONCANCEL" },
        { 17, L"UIIT_STT_OPTION_COS_FOLLOW" },
        { 18, L"UIIT_STT_OPTION_COS_ATTACK" },
        { 19, L"UIIT_STT_OPTION_COS_AI" },
        { 20, L"UIIT_CTL_REPLY_TT" },
        { 21, L"UIIT_PAG_MACROPOTION_TITLE" },
        { 22, L"UIIT_STT_OPTION_COS" },
        { 23, L"UIIT_STT_TOGGLE_PARTYMATCH" },
        { 24, L"UIIT_CTL_ALCHEMYBOX" },
        { 30, L"UIIT_CTL_TC_TRAININGCAMP" },
        { 25, L"UIIT_STT_ENEMYUSER_SELECT_KEY" },
        { 26, L"UIIT_STT_LATEST_TARGET" },
        { 27, L"UIIT_STT_ASSIST_TARGET" },
        { 28, L"UIIT_STT_FACE_TARGET" },
        { 31, L"UIIT_STT_BLIND_ALLY" },
        { 32, L"UIIT_STT_BLIND_ENEMY" },
        { 29, L"UIIT_STT_USER_MOSTER_BLIND" },
    };

    // The keys AssignSelectedKey refuses (the switch of 0x6F1FF0).
    bool IsReservedKey(int nKey)
    {
        switch ( nKey )
        {
        case 12: case 19: case 21: case 23: case 24: case 25: case 27:
        case 37: case 38: case 39: case 40: case 44:
        case 48: case 49: case 50: case 51: case 52: case 53: case 54: case 55: case 56: case 57:
        case 95: case 96: case 97: case 98: case 99: case 100: case 101: case 102: case 103: case 104:
        case 105: case 106: case 107: case 108: case 109: case 110: case 111:
        case 112: case 113: case 114: case 115: case 116: case 117: case 118: case 119: case 120:
        case 121: case 122: case 123:
        case 144: case 145: case 229:
            return true;
        }
        return false;
    }
}

// 0x6F16F0
CIFOption_Input::CIFOption_Input()   // : CIFFrame() (0x8151E0)
{
    m_byReserved93C = 0;
    m_nKeyHistoryCount = 0;
    m_ppKeySlots = NULL;
    m_nSelectedSlot = -1;
    memset(m_abyKeyHistory, 0, sizeof(m_abyKeyHistory));
}

// 0x6F1750 (scalar deleting 0x6F1940): the row array, then ~CIFFrame (0x815210).
CIFOption_Input::~CIFOption_Input()
{
    if ( m_ppKeySlots )
    {
        free(m_ppKeySlots);   // allocated with operator new (malloc in this CRT)
        m_ppKeySlots = NULL;
    }
}

// 0x6F18D0
CIFOption_Input* CIFOption_Input::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFOption_Input));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFOption_Input();
}

// 0x6F1690
void CIFOption_Input::DestroyObject(CIFOption_Input* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFOption_Input();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6F1740)
void* CIFOption_Input::GetClassMetadataAddress()
{
    return &g_CIFOption_InputRuntimeClass;
}

// slot 1 (0x6F18C0): the dword at record+0x0C (0xEEB0C4).
INT_PTR CIFOption_Input::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFOption_InputRuntimeClass.pParent;
}

// slot 3 (0x6F16B0)
void* CIFOption_Input::GetSharedDispatchMetadata()
{
    return &g_CIFOption_InputMessageMap;
}

// slot 4 (0x6F16C0)
int CIFOption_Input::ReturnMinusOneForArgument(void* pId)
{
    const int nId = (int)(INT_PTR)pId;
    for ( int i = 0; i < KEY_BINDING_COUNT; ++i )
    {
        if ( nId == CONTROL_FIRST_KEY + i )
            return CONTROL_FIRST_KEY;
    }
    return -1;
}

// slot 23 (0x6F1790)
int CIFOption_Input::SetVisible(unsigned char bVisible)
{
    return CIFWnd::SetVisible(bVisible);
}

// 0x6F17A0
void CIFOption_Input::ApplySettings()
{
    g_pCGInterface->WriteInterfaceOptionByte((char)m_pMouseMode->GetSelectedIndex());
    memcpy(g_pCGInterface->GetPrimaryKeyBindings(), m_adwKeyBindings, sizeof(m_adwKeyBindings));
}

// 0x6F17E0 (message map)
int CIFOption_Input::OnKeyDown(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( nKey != KEY_ESCAPE )
        return 0;
    if ( GetParent()->IsKindOf(&g_CIFOptionRuntimeClass) )
        static_cast<CIFWnd*>(GetParent())->CloseWindow();
    return 1;
}

// 0x6F1830 (message map)
void CIFOption_Input::OnMouseModeClicked()
{
}

// 0x6F1840 (message map, the rows' shared entry 100)
void CIFOption_Input::OnBindingClick()
{
    const DWORD dwSender = (DWORD)CGWnd::GetMessageSenderId();
    int nRow = 0;
    while ( m_ppKeySlots[nRow]->GetWindowId() != dwSender )
    {
        if ( ++nRow >= KEY_BINDING_COUNT )
            return;
    }
    if ( m_nSelectedSlot >= 0 )
        m_ppKeySlots[m_nSelectedSlot]->SetSelected(0);
    m_ppKeySlots[nRow]->SetSelected(1);
    m_nSelectedSlot = nRow;
}

// 0x6F1960
void CIFOption_Input::SetKeyLabel(CIFWnd* pKeyControl, DWORD dwKey)
{
    const wchar_t* pszName;
    switch ( dwKey )
    {
    case 0:    pszName = L" ";      break;
    case 8:                                  // VK_BACK shows the left arrow as well
    case 37:   pszName = L"\x2190"; break;   // VK_LEFT
    case 9:    pszName = L"Tab";    break;
    case 13:   pszName = L"Enter";  break;
    case 16:   pszName = L"Shift";  break;
    case 17:   pszName = L"Ctrl";   break;
    case 18:   pszName = L"Alt";    break;
    case 20:   pszName = L"C/L";    break;
    case 32:   pszName = L"Space";  break;
    case 33:   pszName = L"PgUp";   break;
    case 34:   pszName = L"PgDn";   break;
    case 35:   pszName = L"End";    break;
    case 36:   pszName = L"Home";   break;
    case 38:   pszName = L"\x2191"; break;   // VK_UP
    case 39:   pszName = L"\x2192"; break;   // VK_RIGHT
    case 40:   pszName = L"\x2193"; break;   // VK_DOWN
    case 45:   pszName = L"Ins";    break;
    case 46:   pszName = L"Del";    break;
    case 112:  pszName = L"F1";     break;
    case 113:  pszName = L"F2";     break;
    case 114:  pszName = L"F3";     break;
    case 115:  pszName = L"F4";     break;
    case 116:  pszName = L"F5";     break;
    case 117:  pszName = L"F6";     break;
    case 118:  pszName = L"F7";     break;
    case 119:  pszName = L"F8";     break;
    case 120:  pszName = L"F9";     break;
    case 121:  pszName = L"F10";    break;
    case 122:  pszName = L"F11";    break;
    case 123:  pszName = L"F12";    break;
    case 186:  pszName = L";";      break;
    case 187:  pszName = L"=";      break;
    case 188:  pszName = L",";      break;
    case 189:  pszName = L"-";      break;
    case 190:  pszName = L".";      break;
    case 191:  pszName = L"/";      break;
    case 192:  pszName = L"`";      break;
    case 219:  pszName = L"[";      break;
    case 220:  pszName = L"\\";     break;
    case 221:  pszName = L"]";      break;
    case 222:  pszName = L"'";      break;
    default:
    {
        // The key's low byte as a one-character text (the letters and digits).
        const wchar_t szKey[2] = { (wchar_t)(BYTE)dwKey, 0 };
        pKeyControl->SetText(LWString(szKey).c_str());
        return;
    }
    }
    pKeyControl->SetText(pszName);
}

// 0x6F1F70
void CIFOption_Input::LoadSettings()
{
    m_pMouseMode->SelectButton((BYTE)g_pCGInterface->ReadInterfaceOptionByte());
    memcpy(m_adwKeyBindings, g_pCGInterface->GetPrimaryKeyBindings(), sizeof(m_adwKeyBindings));
    for ( int i = 0; i < KEY_BINDING_COUNT; ++i )
        SetKeyLabel(m_ppKeySlots[i]->GetKeyControl(), m_adwKeyBindings[i]);
}

// 0x6F1FF0 (message map)
int CIFOption_Input::AssignSelectedKey(int nKey, int /*nParam2*/, int /*nParam3*/)
{
    if ( IsReservedKey(nKey) )
        return 1;

    // The history keeps the first KEY_HISTORY_SIZE keys (the original's count is never bounded: after
    // 256 assigned keys the write runs into m_nSelectedSlot and the bindings).
    if ( m_nKeyHistoryCount < KEY_HISTORY_SIZE )
    {
        m_abyKeyHistory[m_nKeyHistoryCount] = (BYTE)nKey;
        ++m_nKeyHistoryCount;
    }
    if ( m_nSelectedSlot < 0 )
        return 1;

    m_adwKeyBindings[m_nSelectedSlot] = nKey;
    for ( int i = 0; i < KEY_BINDING_COUNT; ++i )
    {
        if ( i != m_nSelectedSlot && m_adwKeyBindings[i] == (DWORD)nKey )
        {
            m_adwKeyBindings[i] = 0;
            SetKeyLabel(m_ppKeySlots[i]->GetKeyControl(), 0);
        }
    }
    SetKeyLabel(m_ppKeySlots[m_nSelectedSlot]->GetKeyControl(), m_adwKeyBindings[m_nSelectedSlot]);
    return 1;
}

// slot 10 (0x6F21A0)
char CIFOption_Input::OnCreate(int nParam)
{
    CIFFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString(s_szSectionCreate), this);
    m_pMouseMode = static_cast<CIFRadioButton*>(m_resource.FindValueByKey(CONTROL_MOUSE_MODE, true));
    m_pKeyList = static_cast<CIFScrollManager*>(m_resource.FindValueByKey(CONTROL_KEY_LIST, true));

    m_pMouseMode->ShowTitle(0);
    m_pMouseMode->SetOrigin(0, 0);
    m_pMouseMode->SetUnitSpacing(MOUSE_MODE_UNIT_SPACING);
    m_pMouseMode->SetLabelOffset(MOUSE_MODE_LABEL_OFFSET);
    m_pMouseMode->SetLabelLayout(0);
    m_pMouseMode->SetLabelWidth(MOUSE_MODE_LABEL_WIDTH);
    m_pMouseMode->CreateButtons(MOUSE_MODE_COUNT, 0);
    const wchar_t* pszChangeSight = g_TextStringManager.GetText(L"UIIT_STT_USE_WHEEL_TO_CHANGE_SIGHT")->c_str();
    const wchar_t* pszUseSkill    = g_TextStringManager.GetText(L"UIIT_STT_USE_WHEEL_TO_USE_SKILL")->c_str();
    m_pMouseMode->SetButtonTexts(pszChangeSight, pszUseSkill);

    m_pKeyList->ConfigureMargins(KEY_LIST_MARGIN_X, KEY_LIST_MARGIN_Y);
    m_pKeyList->SetRowHeight(KEY_LIST_ROW_HEIGHT);
    m_pKeyList->SetColumnCount(KEY_LIST_COLUMN_COUNT);
    m_pKeyList->SetColumnWidth(KEY_LIST_COLUMN_WIDTH);
    m_pKeyList->SetAlwaysShowScrollBar(0);
    m_pKeyList->SetVisibleItemCount(KEY_LIST_VISIBLE_ROWS);

    m_ppKeySlots = static_cast<CIFKeyOptionSlot**>(::operator new(KEY_BINDING_COUNT * sizeof(CIFKeyOptionSlot*)));
    for ( int i = 0; i < KEY_BINDING_COUNT; ++i )
    {
        const RECT rcRow = { 0, 0, KEY_ROW_WIDTH, KEY_ROW_HEIGHT };
        m_ppKeySlots[i] = static_cast<CIFKeyOptionSlot*>(
            CGWnd::CreateWnd(this, &g_CIFKeyOptionSlotRuntimeClass, &rcRow, CONTROL_FIRST_KEY + i, 0));
        m_ppKeySlots[i]->SetPrimaryTextureName(LString(s_szKeyRowTexture), 0, 0);
        m_pKeyList->InsertItem(m_ppKeySlots[i], 1, 0);
    }

    for ( int i = 0; i < KEY_BINDING_COUNT; ++i )
    {
        const SKeyRowLabel& label = s_aKeyRowLabels[i];
        m_ppKeySlots[label.nRow]->SetActionLabel(g_TextStringManager.GetText(label.pszTextKey)->c_str());
    }
    return 1;
}

// 0x6F2970
void CIFOption_Input::ResetDefaults()
{
    g_pCGInterface->WriteInterfaceOptionByte(0);
    m_pMouseMode->SelectButton(0);
    memcpy(m_adwKeyBindings, g_pCGInterface->GetSecondaryKeyBindings(), sizeof(m_adwKeyBindings));
    for ( int i = 0; i < KEY_BINDING_COUNT; ++i )
        SetKeyLabel(m_ppKeySlots[i]->GetKeyControl(), m_adwKeyBindings[i]);
}
