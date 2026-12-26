#include "CIF_NPCWindow.h"
#include "CIF_NPCTalk.h"
#include "CIFStorageRoom.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CNInterfaceResource.h"                // g_NInterfaceResource
#include "CNIFWnd.h"
#include "CGFXMainFrame.h"                      // g_pMainFrame->GetFontHandle
#include "CIGIDObject.h"                        // CIGIDObject::GetGidObject
#include "CICNPC.h"                             // g_CICNPCRuntimeClass
#include "CITeleportGate.h"                     // g_CITeleportGateRuntimeClass
#include "Data/CCharacterData.h"
#include "Data/SObjectDefinition.h"
#include "CGame.h"                              // BeginNetRequest
#include "SGWndRuntimeClass.h"
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <stdio.h>                              // swprintf_s
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EEB1BC (registered at 0xD6E640): "CIF_NPCWindow", sizeof 0x7D8, base CIFMainFrame.
SGWndRuntimeClass g_CIF_NPCWindowRuntimeClass("CIF_NPCWindow", CIF_NPCWindow::CreateObject,
                                              CIF_NPCWindow::DestroyObject, &g_CIFMainFrameRuntimeClass,
                                              sizeof(CIF_NPCWindow), 0);

namespace
{
    const char* const s_szLayout     = "resinfo\\if_npcwindow.txt";
    const char* const s_szSourceFile = "D:\\vss-od\\Silkroad\\Client\\client\\IF_NPCWindow.cpp";
    // "NPC Window..." (Korean, cp949): the window was asked for no mode.
    const char* const s_szNoModeAssert =
        "NPC Window\xbf\xa1\xb0\xd4 \xbe\xc6\xb9\xab\xb0\xcd\xb5\xb5 \xbf\xad\xc1\xf6 \xb8\xbb\xb6\xf3\xb4\xc2 "
        "\xb8\xbb\xc0\xba.. \xbe\xc6\xb8\xe0-_-";

    // The interface windows the NPC window closes when it hides.
    const int WND_TRADE_INFO_159 = 159;
    const int NIF_GUILD_INTRO    = 185;    // CNIFGuildIntroWnd (0x7997F0)
    const int NIF_GP_HISTORY     = 186;    // CNIFGPHistoryWnd (0x799800)
    const int NIF_INTERFACE_214  = 214;
    const int WND_STORAGE        = 19;     // CIFStorageRoom of this server
    const int WND_FORTRESS_BUSINESS  = 302;
    const int WND_FORTRESS_WAR_APPLY = 303;

    // The opcode the talk end waits on (CGInterface::SendNpcCloseRequest sends 0x704B).
    const WORD OPCODE_NPC_SELECT = 0x7046;

    CIFWnd* InterfaceWindow(int nId)
    {
        return g_pCGInterface->m_windows.FindValueByKey(nId, true);
    }

    // The name key of a character record (the localized name).
    const LWString* CharacterName(DWORD dwRefObjId)
    {
        CCharacterData* pData = g_GlobalDataManager.FindCharacterDataOnDemand(dwRefObjId);
        return g_TextStringManager.GetText(pData->GetRecord()->strNameStrID);
    }
}

// 0x705BB0
CIF_NPCWindow::CIF_NPCWindow()   // : CIFMainFrame() (0x816F20)
    : m_nWindowMode(WINDOW_MODE_TALK),
      m_dwNpcRefObjId(0)
{
    // m_dwNpcUniqueId and m_pTalk are set by SetNpcUniqueId / OnCreate.
}

// 0x705AE0 (scalar deleting 0x705C50, CTextBoard thunk): the storage map is emptied (the windows
// are the interface's); then ~CIFMainFrame (0x816F60).
CIF_NPCWindow::~CIF_NPCWindow()
{
}

// 0x705C70
CIF_NPCWindow* CIF_NPCWindow::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIF_NPCWindow));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIF_NPCWindow();
}

// 0x703F90
void CIF_NPCWindow::DestroyObject(CIF_NPCWindow* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIF_NPCWindow();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x705B80)
void* CIF_NPCWindow::GetClassMetadataAddress()
{
    return &g_CIF_NPCWindowRuntimeClass;
}

// slot 1 (0x705BA0): the dword at record+0x0C (0xEEB1C8).
INT_PTR CIF_NPCWindow::GetClassMetadataValue()
{
    return (INT_PTR)g_CIF_NPCWindowRuntimeClass.pParent;
}

// slot 10 (0x704B40)
char CIF_NPCWindow::OnCreate(int nParam)
{
    CIFMainFrame::OnCreate(nParam);
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_pTalk = static_cast<CIF_NPCTalk*>(m_resource.FindValueByKey(CONTROL_TALK, true));
    SetWindowMode(WINDOW_MODE_TALK);
    return 1;
}

// slot 23 (0x704100)
int CIF_NPCWindow::SetVisible(unsigned char bVisible)
{
    if ( !bVisible )
    {
        if ( g_pCGInterface->GetWnd304() )
            g_pCGInterface->ToggleFortressMakeItemWnd(0, 0);
        if ( g_pCGInterface->GetWnd301() )
            g_pCGInterface->ToggleFortressMapWnd(0);
        if ( InterfaceWindow(WND_FORTRESS_WAR_APPLY) )         // inlined 0x7997B0
            g_pCGInterface->ToggleFortressWarApplyWnd(0);
        if ( g_pCGInterface->GetWnd300() )
            g_pCGInterface->ToggleTaxManagementWnd(0);
        if ( InterfaceWindow(WND_FORTRESS_BUSINESS) )          // inlined 0x799790
            g_pCGInterface->ToggleFortressBusinessWnd(0);
        // The guild introduction and GP history windows live in g_NInterfaceResource, not in
        // the CGInterface window list (0x7041A4..0x7041D9).
        if ( g_NInterfaceResource.GetInterface(NIF_GUILD_INTRO) )     // inlined 0x7997F0
            g_NInterfaceResource.GetInterface(NIF_GUILD_INTRO)->CloseWindow();
        if ( g_NInterfaceResource.GetInterface(NIF_GP_HISTORY) )      // inlined 0x799800
            g_NInterfaceResource.GetInterface(NIF_GP_HISTORY)->CloseWindow();
        if ( InterfaceWindow(WND_TRADE_INFO_159) )             // inlined 0x799930
            g_pCGInterface->ToggleTradeInfoWnd(0);
        if ( g_NInterfaceResource.GetInterface(NIF_INTERFACE_214) )
            g_NInterfaceResource.GetInterface(NIF_INTERFACE_214)->SetVisible(0);
    }
    return CIFMainFrame::SetVisible(bVisible);
}

// slot 43 (0x7040B0)
char CIF_NPCWindow::CloseWindow()
{
    if ( m_pTalk->IsVisible() )
    {
        // (the original also fetches g_pCGInterface->m_set4FC, inlined 0x7787D0, and drops it)
        if ( !BeginNetRequest(OPCODE_NPC_SELECT, FALSE) )
            return 0;
        g_pCGInterface->SendNpcCloseRequest();
    }
    return CIFMainFrame::CloseWindow();
}

// 0x703FF0
void CIF_NPCWindow::SetWindowMode(int nMode)
{
    m_pTalk->SetVisible(0);
    if ( nMode == WINDOW_MODE_NONE )
    {
        if ( !BSAssertDialog(104, s_szSourceFile, s_szNoModeAssert) )
            __debugbreak();
    }
    else if ( nMode == WINDOW_MODE_TALK )
    {
        m_pTalk->SetVisible(1);
    }
}

// 0x704050
const LWString* CIF_NPCWindow::GetNpcName()
{
    return CharacterName(m_dwNpcRefObjId);
}

// 0x7045F0
void CIF_NPCWindow::SetNpcName(const LWString& strName)
{
    m_pTitle->SetText(strName.c_str());
}

// 0x704620
void CIF_NPCWindow::SetNpcUniqueId(DWORD dwUniqueId)
{
    m_dwNpcUniqueId = dwUniqueId;
    CIGIDObject* pObject = CIGIDObject::GetGidObject(dwUniqueId);
    if ( !pObject )
        return;
    if ( pObject->IsKindOf(&g_CICNPCRuntimeClass) )
    {
        m_dwNpcRefObjId = pObject->m_dwRefObjId;
        SetNpcName(*CharacterName(m_dwNpcRefObjId));
    }
    else if ( pObject->IsKindOf(&g_CITeleportGateRuntimeClass) )
    {
        // A teleport gate: its own object record names it.
        m_dwNpcRefObjId = pObject->m_dwRefObjId;
        SetNpcName(*g_TextStringManager.GetText(pObject->m_pRefObj->strNameStrID));
    }
}

// --- the storage windows of the other servers ---------------------------------------------------

// 0x7054C0
void CIF_NPCWindow::CreateStorageWindow(WORD wServerId)
{
    RECT rcStorage = { 0, 0, 254, 317 };
    RECT rcMargins = { 0, 0, 0, 0 };
    CIFStorageRoom* pStorage = static_cast<CIFStorageRoom*>(CGWnd::CreateWnd(reinterpret_cast<CGWnd*>(g_pCGInterface),
                                                                              &g_CIFStorageRoomRuntimeClass, &rcStorage,
                                                                              CONTROL_STORAGE_ROOM, 0));
    pStorage->m_wServerId = wServerId;
    pStorage->SetClientMargins(&rcMargins);
    pStorage->SetFontHandle(g_pMainFrame->GetFontHandle(0));
    pStorage->SetLayoutValue1(1);
    pStorage->SetLayoutValue2(1);
    pStorage->AddStyle(0);
    static_cast<CTextBoard*>(pStorage)->SetPrimaryTextureName(LString("interface\\frame\\mframe_wnd_"), 0, 0);
    pStorage->FontTexture().SetAllColorSlots(0xFF12267F);

    // The title: "<server name> storage"; an unknown server id has an empty name (the original's
    // checked iterator fails).
    LMap<WORD, LWString>::Type::iterator itServer = g_GlobalDataManager.m_map4F0.find(wServerId);
    const LWString strServerName(itServer != g_GlobalDataManager.m_map4F0.end() ? itServer->second : LWString());
    wchar_t szTitle[128];
    swprintf_s(szTitle, 128,
               g_TextStringManager.GetText(L"UIIT_STT_UNITY_SERVER_OPEN_ANYSERVER_STORAGEROOM")->c_str(),
               strServerName.c_str());
    pStorage->SetText(szTitle);

    RECT rcThis;
    GetRect(&rcThis);
    pStorage->MoveTo(rcThis.left + 50, rcThis.top);
    pStorage->SetVisible(0);
    pStorage->HidePageControls();
    pStorage->FontTexture().SetColorSlot(3, 0xFFB4B4B4);
    pStorage->SetUVRect(0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f);
    pStorage->InitVertexUVs();

    m_mapStorageWnds.insert(LMap<WORD, CIFWnd*>::Type::value_type(wServerId, pStorage));

    InterfaceWindow(WND_STORAGE)->SetText(
        g_TextStringManager.GetText(L"UIIT_STT_UNITY_SERVER_TOTAL_STORAGEROOM")->c_str());
}

// 0x7057F0
CIFWnd* CIF_NPCWindow::FindVisibleStorageWindow()
{
    for ( LMap<WORD, CIFWnd*>::Type::iterator it = m_mapStorageWnds.begin(); it != m_mapStorageWnds.end(); ++it )
    {
        if ( it->second->IsVisible() )
            return it->second;
    }
    return NULL;
}

// 0x705860
CIFWnd* CIF_NPCWindow::FindStorageWindow(WORD wServerId)
{
    LMap<WORD, CIFWnd*>::Type::iterator it = m_mapStorageWnds.find(wServerId);
    return it != m_mapStorageWnds.end() ? it->second : NULL;
}

// 0x7058C0
void CIF_NPCWindow::HideStorageWindows()
{
    for ( LMap<WORD, CIFWnd*>::Type::iterator it = m_mapStorageWnds.begin(); it != m_mapStorageWnds.end(); ++it )
        it->second->SetVisible(0);
}

// 0x705930
void CIF_NPCWindow::RemoveStorageWindow(WORD wServerId)
{
    LMap<WORD, CIFWnd*>::Type::iterator it = m_mapStorageWnds.find(wServerId);
    if ( it != m_mapStorageWnds.end() )
        m_mapStorageWnds.erase(it);
}
