#include "CNInterfaceResource.h"
#include "CNInterfaceManager.h"
#include "CNIRMManager.h"
#include "CNIFWnd.h"
#include "CNGFontCharManager.h"            // g_NGFontCharManager: the interface fonts
#include "SNInterfaceRecord.h"
#include "SNInterfaceFileRecord.h"
#include "CNIFTabButton.h"                 // g_CNIFTabButtonRuntimeClass (0x0115DFC8)
#include "SGWndRuntimeClass.h"
#include "StringConvert.h"                 // MultiToLWString
#include "GFXFileManager/FileManager.h"    // IFileManager (ported): Open(11) / Close(17) / Read(18)
#include <string.h>                        // strlen



CNInterfaceResource g_NInterfaceResource;   // 0x115DD40 (dynamic-init ctor 0x4688E0, atexit dtor 0x468B30)

namespace
{
    // 0xE172D8: the default interface font face, "GulimChe" in code page 949.
    const char s_szDefaultFontFace[] = "\xB1\xBC\xB8\xB2\xC3\xBC";

    // The five interface fonts Initialize registers: {index, point size}.
    struct SInterfaceFont
    {
        int   nIndex;
        short nPointSize;
    };
    const SInterfaceFont s_aInterfaceFonts[] = { { 0, 9 }, { 1, 8 }, { 2, 12 }, { 3, 11 }, { 4, 15 } };

    // Command sent (0x8065, 0, 0) to every window of a game-mode layout entry with a registered class
    // name once the whole layout exists.
    const int CMD_LAYOUT_LOADED = 0x8065;

    // Layout names longer than this are dropped (the record keeps an empty string).
    const size_t MAX_LAYOUT_NAME = 0x3F;

    // The values only CNIFTabButton windows take from a layout entry.
    void ApplyTabButtonValues(CNIFWnd* pWnd, const SNInterfaceFileRecord& rec)
    {
        if ( pWnd->IsExactKindOf(&g_CNIFTabButtonRuntimeClass) )
        {
            CNIFTabButton* pTab = static_cast<CNIFTabButton*>(pWnd);
            pTab->m_nGroupId = rec.nTabGroup;
            pTab->m_nPageId = rec.nTabParam;
        }
    }

    void ApplyUVRect(CNIFWnd* pWnd, const SNInterfaceFileRecord& rec)
    {
        pWnd->SetUVRect(rec.uv.uTL, rec.uv.vTL, rec.uv.uTR, rec.uv.vTR,
                        rec.uv.uBR, rec.uv.vBR, rec.uv.uBL, rec.uv.vBL);
    }
}

// 0x4688E0
CNInterfaceResource::CNInterfaceResource()
    : m_pRMManager(NULL), m_pFileManager(NULL), m_bEditMode(1), m_byLanguage(0xFF), m_byImeLanguage(0xFF), m_bBreakAnywhere(1)
{
    // m_interfacemap, m_setKeptIds and the two strings self-construct; m_dw48 / m_dw4C stay
    // uninitialized as in the original.
    m_sizeScreen.cx = 0;
    m_sizeScreen.cy = 0;
}

// 0x468B30
CNInterfaceResource::~CNInterfaceResource()
{
    m_interfacemap.clear();
    if ( m_pRMManager )
        delete m_pRMManager;
    // Then the member destructors: m_str50, m_setKeptIds, m_str10, the map's head node.
}

// 0x469350
void CNInterfaceResource::Initialize(DWORD_PTR dwRMHandle, BYTE byLanguage, BYTE byImeLanguage, BYTE bEditMode,
                                     const SIZE* pScreenSize, const char* pszFontFace)
{
    m_byLanguage = byLanguage;
    m_byImeLanguage = byImeLanguage;
    m_bEditMode = bEditMode;
    if ( !m_pRMManager )
        m_pRMManager = new CNIRMManager;
    m_pRMManager->m_dw2C = dwRMHandle;
    m_pRMManager->m_mode = bEditMode;
    CNInterfaceManager::GetInstance()->m_bEditMode = bEditMode;

    const char* pszFace = pszFontFace ? pszFontFace : s_szDefaultFontFace;
    for ( size_t i = 0; i < sizeof(s_aInterfaceFonts) / sizeof(s_aInterfaceFonts[0]); ++i )
        g_NGFontCharManager.CreateAndRegisterFont(pszFace, s_aInterfaceFonts[i].nIndex, s_aInterfaceFonts[i].nPointSize);

    if ( pScreenSize )
        m_sizeScreen = *pScreenSize;
}

// 0x4694D0
void CNInterfaceResource::SetScreenSize(const SIZE* pSize)
{
    m_sizeScreen = *pSize;
}

// 0x469020
CNIFWnd* CNInterfaceResource::GetInterface(DWORD nId)
{
    LMap<DWORD, CNIFWnd*>::Type::iterator it = m_interfacemap.find(nId);
    if ( it == m_interfacemap.end() )
        return NULL;
    return it->second;
}

// 0x468FA0
bool CNInterfaceResource::AddInterfaceIfAbsent(CNIFWnd* pWnd)
{
    if ( !pWnd )
        return false;
    DWORD nId = pWnd->GetControlId();
    if ( m_interfacemap.find(nId) != m_interfacemap.end() )
        return false;
    m_interfacemap.insert(std::make_pair(nId, pWnd));
    return true;
}

// 0x468C50
void CNInterfaceResource::RemoveInterface(DWORD nId)
{
    LMap<DWORD, CNIFWnd*>::Type::iterator it = m_interfacemap.find(nId);
    LSet<DWORD>::Type::iterator itKept = m_setKeptIds.find(nId);
    if ( itKept != m_setKeptIds.end() )
        m_setKeptIds.erase(itKept);
    if ( it == m_interfacemap.end() )
        return;

    CNIFWnd* pWnd = it->second;
    CNInterfaceManager::GetInstance()->RemoveWindowRecursive(nId, pWnd->GetParent()->GetControlId(), pWnd);
    m_interfacemap.erase(it);
}

// 0x468D20
void CNInterfaceResource::ReconcileWindows()
{
    LMap<DWORD, CNIFWnd*>::Type mapKept;
    for ( LMap<DWORD, CNIFWnd*>::Type::iterator it = m_interfacemap.begin(); it != m_interfacemap.end(); ++it )
    {
        CNIFWnd* pWnd = it->second;
        DWORD nId = pWnd->GetControlId();
        if ( m_setKeptIds.find(nId) != m_setKeptIds.end() )
        {
            mapKept.insert(std::make_pair(nId, pWnd));
        }
        else
        {
            // The window tree goes, and the window is queued for deletion a second time.
            CNInterfaceManager::GetInstance()->RemoveWindowRecursive(pWnd->GetControlId(),
                                                                    pWnd->GetParent()->GetControlId(), pWnd);
            CGWnd::ScheduleWindowDelete(pWnd);
        }
    }
    m_interfacemap.clear();
    m_interfacemap = mapKept;
}

// 0x469140
CNIFWnd* CNInterfaceResource::LoadInterfaceFile(const char* pszFile, CGWnd* pParent, bool bKeepOnTop)
{
    LList<CNIFWnd*>::Type listRoots;
    listRoots = ParseInterfaceFile(pszFile, pParent, bKeepOnTop);
    for ( LList<CNIFWnd*>::Type::iterator it = listRoots.begin(); it != listRoots.end(); ++it )
        AddInterfaceIfAbsent(*it);
    return listRoots.empty() ? NULL : listRoots.front();
}

// 0x48F3D0
LList<CNIFWnd*>::Type CNInterfaceResource::ParseInterfaceFile(const char* pszFile, CGWnd* pParent, bool bKeepOnTop)
{
    CNInterfaceManager* pManager = CNInterfaceManager::GetInstance();
    LList<CNIFWnd*>::Type listRoots;    // game mode: the entries flagged as layout roots
    LList<CNIFWnd*>::Type listNamed;    // game mode: the entries with a registered class name
    SNInterfaceFileRecord rec;
    DWORD dwCount = 0;
    DWORD dwRead = 0;

    // The original runs this on m_pRMManager (LoadInterfaceFile 0x469196: mov ecx, [this]): the edit
    // mode is the manager's +0x30 and the layout source its +0x2C, the pack Initialize stores there.
    // CNInterfaceResource's own +0x2C is never written after the constructor.
    IFileManager* pFileManager = m_pRMManager ? reinterpret_cast<IFileManager*>(m_pRMManager->m_dw2C) : NULL;
    const BYTE bEditMode = m_pRMManager ? m_pRMManager->m_mode : m_bEditMode;

    if ( bEditMode )
    {
        // Editor: a fresh set of records, every entry straight under pParent, all record fields kept.
        pManager->ClearAllRecords();
        HANDLE hFile = CreateFileA(pszFile, GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
        if ( hFile == INVALID_HANDLE_VALUE )
            return listRoots;
        ReadFile(hFile, &dwCount, sizeof(dwCount), &dwRead, NULL);
        for ( DWORD i = 0; i < dwCount; ++i )
        {
            ReadFile(hFile, &rec, sizeof(rec), &dwRead, NULL);
            SNInterfaceRecord* pRec = pManager->CreateInterfaceWindow(pParent, rec.nType, rec.nControlId,
                                                                      rec.szClassName, &rec, rec.rc);
            ApplyUVRect(pRec->pWnd, rec);

            pRec->wstrTextKey = MultiToLWString(rec.szTextKey);
            pRec->wstrClassName = MultiToLWString(rec.szClassName);
            if ( strlen(rec.szLabel) < MAX_LAYOUT_NAME )
                pRec->wstrLabel = MultiToLWString(rec.szLabel);
            else
                pRec->wstrLabel = L"";
            if ( strlen(rec.szName) < MAX_LAYOUT_NAME )
                pRec->strName = rec.szName;
            else
                pRec->strName = "";
            pRec->strTexture = rec.szTexture;
            pRec->strFrameTexture = rec.szFrameTexture;
            pRec->dwTextColor = rec.dwTextColor;
            pRec->byHAlign = rec.byHAlign;
            pRec->byVAlign = rec.byVAlign;
            pRec->nParentId = rec.nParentId;
            ApplyTabButtonValues(pRec->pWnd, rec);
            pRec->bRootFlag = rec.nRootFlag != 0;
            pRec->textStyle = rec.style;
            pRec->dwBackColor = rec.dwBackColor;

            pManager->ReparentSelectionInto(rec.nParentId, rec.nGrandParentId, pRec->pWnd);
        }
        CloseHandle(hFile);
    }
    else
    {
        // Game: the first entry under pParent, every other one under the first, at a position relative
        // to the first one's.
        if ( !pFileManager )
            return listRoots;
        HANDLE hFile = pFileManager->Open(pszFile, GENERIC_READ, 0);
        if ( hFile == INVALID_HANDLE_VALUE )
            return listRoots;
        pFileManager->Read(hFile, &dwCount, sizeof(dwCount), &dwRead);

        CNIFWnd* pLayoutRoot = NULL;
        int nRootX = 0;
        int nRootY = 0;
        for ( DWORD i = 0; i < dwCount; ++i )
        {
            pFileManager->Read(hFile, &rec, sizeof(rec), &dwRead);
            SNInterfaceRecord* pRec;
            if ( i == 0 )
            {
                pRec = pManager->CreateInterfaceWindow(pParent, rec.nType, rec.nControlId, rec.szClassName,
                                                       &rec, rec.rc);
                pLayoutRoot = pRec->pWnd;
                nRootX = rec.rc.left;
                nRootY = rec.rc.top;
            }
            else
            {
                rec.rc.left -= nRootX;
                rec.rc.top -= nRootY;
                pRec = pManager->CreateInterfaceWindow(pLayoutRoot, rec.nType, rec.nControlId, rec.szClassName,
                                                       &rec, rec.rc);
            }
            CNIFWnd* pWnd = pRec->pWnd;
            pWnd->m_pLayoutRoot = pLayoutRoot;
            ApplyUVRect(pWnd, rec);
            ApplyTabButtonValues(pWnd, rec);

            if ( rec.nRootFlag == 1 )
            {
                listRoots.push_back(pWnd);
                rec.nParentId = pParent->GetControlId();
            }
            else if ( !rec.nGrandParentId )
            {
                rec.nGrandParentId = pParent->GetControlId();
            }
            pRec->textStyle = rec.style;
            pRec->dwBackColor = rec.dwBackColor;
            pManager->ReparentSelectionInto(rec.nParentId, rec.nGrandParentId, pWnd);

            // 0x48FC09: inserted at the FRONT (Buynode(head->_Next, head)), so the layout-loaded command
            // reaches the entries in reverse file order: children are bound before their parents.
            if ( !LString(rec.szClassName).empty() )
                listNamed.push_front(pWnd);
        }

        for ( LList<CNIFWnd*>::Type::iterator it = listNamed.begin(); it != listNamed.end(); ++it )
            (*it)->SendCommandMessage(CMD_LAYOUT_LOADED, 0, 0);
        pFileManager->Close(hFile);
    }

    if ( bKeepOnTop )
    {
        for ( LList<CNIFWnd*>::Type::iterator it = listRoots.begin(); it != listRoots.end(); ++it )
            pManager->m_listTopmost.push_back(*it);
    }
    return listRoots;
}
