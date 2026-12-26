#include "CIFRegionView.h"
#include "CGFontTexture.h"
#include "CGame.h"                              // CGame::GetRegionName, GetCurrentDisplayConfig
#include "SDisplayConfig.h"
#include "CGlobalDataManager.h"                 // g_GlobalDataManager (the fortress towns)
#include "CTextStringManager.h"                 // g_TextStringManager
#include "WStringFormat.h"                      // FormatWString
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwFrameTime
#include "SGWndRuntimeClass.h"
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <new>                                  // placement new

// --- runtime-class record ---
// 0x00EE9AE8 (registered at 0xD6BCC0): "CIFRegionView", sizeof 0x390, base CIFWnd.
SGWndRuntimeClass g_CIFRegionViewRuntimeClass("CIFRegionView", CIFRegionView::CreateObject,
                                              CIFRegionView::DestroyObject, &g_CIFWndRuntimeClass,
                                              sizeof(CIFRegionView), 0);

// 0xDA0F0C: the CIFRegionView message map (data; its entry is built by the dynamic initializer).
BEGIN_MSGMAP(CIFRegionView, CIFWnd)
    MSGMAP_ENTRY(0x80a, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFRegionView::OnResolutionChanged)   // 0x6657F0
END_MSGMAP()

namespace
{
    const char* const s_szLayout = "resinfo\\ifregionview.txt";
    // The "none" sub-line text.
    const wchar_t* const s_szNoText = L"xxx";

    const DWORD TITLE_SHOW_MS       = 3000;     // the title fades out after it
    const float TITLE_SCALE         = 1.5f;
    const int   TITLE_CENTRE_Y      = 119;

    // The window and its lines (x relative to the screen centre).
    const int   WINDOW_WIDTH        = 744;
    const int   WINDOW_HEIGHT       = 104;
    const int   WINDOW_LEFT         = -372;
    const int   WINDOW_TOP          = 95;
    const int   LINE1_LEFT          = -343;
    const int   LINE1_TOP           = 156;
    const int   LINE2_LEFT          = -214;
    const int   LINE2_TOP           = 177;

    // The fade-out: from opaque to transparent in half a second, hiding the window.
    const unsigned char FADE_FROM   = 255;
    const unsigned char FADE_TO     = 0;
    const float FADE_DURATION       = 0.5f;
    const int   FADE_HIDE           = 1;

    const DWORD TITLE_TEXT_STYLE    = 3;        // shadow and bold
    const DWORD LINE_TEXT_STYLE     = 1;        // shadow

    bool IsNoText(const LWString& strText)
    {
        return strText.compare(0, strText.size(), s_szNoText, 3) == 0;
    }
}

// 0x665880
CIFRegionView::CIFRegionView()   // : CIFWnd() (0x654520)
    : m_dwTitleTime(0)
    , m_pGame(NULL)
{
}

// 0x665900 (scalar deleting 0x6659D0): the name, then ~CIFWnd (0x653720).
CIFRegionView::~CIFRegionView()
{
}

// 0x665960
CIFRegionView* CIFRegionView::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFRegionView));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFRegionView();
}

// 0x6656C0
void CIFRegionView::DestroyObject(CIFRegionView* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFRegionView();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6658D0)
void* CIFRegionView::GetClassMetadataAddress()
{
    return &g_CIFRegionViewRuntimeClass;
}

// slot 1 (0x6658F0): the dword at record+0x0C (0xEE9AF4).
INT_PTR CIFRegionView::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFRegionViewRuntimeClass.pParent;
}

// slot 3 (0x6656E0)
void* CIFRegionView::GetSharedDispatchMetadata()
{
    return &g_CIFRegionViewMessageMap;
}

// slot 10 (0x665BE0)
char CIFRegionView::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);
    m_bConsumeMouse = 0;

    CIFWnd* pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    pTitle->FontTexture().SetMaskSlot(CGFontTexture::SLOT_ALL, TITLE_TEXT_STYLE);
    pTitle->FontTexture().m_fScale = TITLE_SCALE;
    pTitle->m_bConsumeMouse = 0;
    const int anLines[2] = { CONTROL_LINE1, CONTROL_LINE2 };
    for ( int i = 0; i < 2; ++i )
    {
        CIFWnd* pLine = m_resource.FindValueByKey(anLines[i], true);
        pLine->FontTexture().SetMaskSlot(CGFontTexture::SLOT_ALL, LINE_TEXT_STYLE);
        pLine->m_bConsumeMouse = 0;
    }
    SetStyle(GetStyle() & ~STYLE_TOOLTIP);
    OnResolutionChanged(GetCurrentDisplayConfig()->nScreenWidth, GetCurrentDisplayConfig()->nScreenHeight);
    SetVisible(0);
    return 1;
}

// slot 12 (0x6656F0)
void CIFRegionView::UpdateChildrenAndOrder()
{
    CIFWnd::UpdateChildrenAndOrder();
    if ( m_dwTitleTime && g_dwFrameTime - m_dwTitleTime > TITLE_SHOW_MS )
    {
        SetFadeMode(FADE_FROM, FADE_TO, FADE_DURATION, 0.0f, FADE_HIDE);
        m_dwTitleTime = 0;
    }
}

// 0x665740
void CIFRegionView::CenterRegionTitle()
{
    const int nCentreX = GetCurrentDisplayConfig()->nScreenWidth >> 1;
    CIFWnd* pTitle = m_resource.FindValueByKey(CONTROL_TITLE, true);
    const float fScale = pTitle->FontTexture().m_fScale;
    const double dWidth  = (double)pTitle->FontTexture().GetTextWidth() * fScale;
    const double dHeight = (double)pTitle->FontTexture().GetTextHeight() * fScale;
    pTitle->MoveTo(nCentreX - (int)(dWidth * 0.5), TITLE_CENTRE_Y - (int)(dHeight * 0.25));
}

// 0x6657F0
int CIFRegionView::OnResolutionChanged(unsigned int nScreenWidth, int /*nScreenHeight*/)
{
    const int nCentreX = (int)(nScreenWidth >> 1);
    SetExtentAlias(WINDOW_WIDTH, WINDOW_HEIGHT);
    MoveTo(nCentreX + WINDOW_LEFT, WINDOW_TOP);
    m_resource.FindValueByKey(CONTROL_LINE1, true)->MoveTo(nCentreX + LINE1_LEFT, LINE1_TOP);
    m_resource.FindValueByKey(CONTROL_LINE2, true)->MoveTo(nCentreX + LINE2_LEFT, LINE2_TOP);
    CenterRegionTitle();
    return 0;
}

// 0x6659F0
bool CIFRegionView::HasRegionTitle(WORD wRegionId)
{
    const LWString strName = m_pGame->GetRegionName(wRegionId);
    return !strName.empty();
}

// 0x665AA0
bool CIFRegionView::IsRegionTitleShown(WORD wRegionId)
{
    const LWString strName = m_pGame->GetRegionName(wRegionId);
    if ( strName.empty() )
    {
        m_strRegionName.assign(L"", (size_t)0);
        return true;
    }
    return m_strRegionName == strName;
}

// 0x665D00
char CIFRegionView::UpdateRegionTitle(WORD wRegionId)
{
    const LWString strName = m_pGame->GetRegionName(wRegionId);
    m_strRegionName = strName;

    // The title.
    LWString strKey = strName + L"_01";
    m_resource.FindValueByKey(CONTROL_TITLE, true)->SetText(g_TextStringManager.GetText(strKey)->c_str());

    // The two sub-lines.
    strKey = strName + L"_02";
    const LWString strLine1 = *g_TextStringManager.GetText(strKey);
    m_resource.FindValueByKey(CONTROL_LINE1, true)->SetText(IsNoText(strLine1) ? L"" : strLine1.c_str());
    strKey = strName + L"_03";
    const LWString strLine2 = *g_TextStringManager.GetText(strKey);
    m_resource.FindValueByKey(CONTROL_LINE2, true)->SetText(IsNoText(strLine2) ? L"" : strLine2.c_str());

    // A fortress town shows its owner guild on the second sub-line.
    const LHashMap<LWString, DWORD>::Type& mapTowns = g_GlobalDataManager.m_hashSiegeFortressRewardId;   // 0x8CB7E0 (inline)
    LHashMap<LWString, DWORD>::Type::const_iterator it = mapTowns.find(m_strRegionName);
    if ( it != mapTowns.end() && !IsNoText(it->first) )
    {
        const DWORD dwFortressId = it->second;
        const LWString strGuild = g_GlobalDataManager.GetFortressGuildName(dwFortressId);
        const LWString strAdditionalText = g_GlobalDataManager.GetStringB70(dwFortressId);
        LWString strText;
        FormatWString(&strText, g_TextStringManager.GetText(L"UIIT_MSG_FORTRESS_TOWN_GUILD_NAME")->c_str(),
                      strGuild.c_str(), strAdditionalText.c_str());
        m_resource.FindValueByKey(CONTROL_LINE2, true)->SetText(strText.c_str());
    }

    CenterRegionTitle();
    m_dwTitleTime = g_dwFrameTime;
    return 1;
}
