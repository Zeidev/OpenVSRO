#include "CIFEquipment.h"
#include "CIFPlayerMiniInfo.h"                  // window 11: the portrait is redrawn
#include "CIFEquipSkillSlotWnd.h"
#include "CIFSlotWithHelp.h"
#include "CIFPopupWnd.h"                        // the help overlay
#include "CIFButton.h"                          // AddButtonFlags
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "CICPlayer.h"                          // g_pLocalPlayer
#include "CCOSDataMgr.h"
#include "CGInterface.h"                        // g_pCGInterface
#include "CGlobalDataManager.h"                 // g_GlobalDataManager
#include "CGlobalObj.h"                         // g_GlobalObj
#include "CGFXVideo3d.h"                        // g_pCamera
#include "CD3DApplication.h"                    // g_fBackBufferWidth / g_fBackBufferHeight
#include "CTextStringManager.h"                 // g_TextStringManager
#include "CTextureCache.h"                      // AcquireCachedTextureByName / ReleaseCachedTextureByName
#include "IFDrawHelpers.h"                      // IFDraw::DrawQuadFan, RestoreTextureAlphaModes
#include "IObjRenderer.h"
#include "SGFXCamera.h"
#include "SGWndRuntimeClass.h"
#include "TypeID.h"                             // STypeID
#include "Data/CItemData.h"                     // SItemRecord
#include "Data/CSkillData.h"                    // CSkillData / SSkillRecord
#include "SItemOptAbilityRecord.h"
#include "SItemOptLevelRecord.h"
#include "gfx/gfxmainframe/FrameTime.h"         // g_dwElapsedTime (0x0110F7F8)
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc / MemCacheFree
#include <math.h>                               // sqrt
#include <string.h>                             // memset
#include <stdlib.h>                             // free
#include <new>                                  // placement new, operator new

// --- runtime-class record ---
// 0x00EEA75C (registered at 0xD6C560): "CIFEquipment", sizeof 0x26C0, base CIFWnd.
SGWndRuntimeClass g_CIFEquipmentRuntimeClass("CIFEquipment", CIFEquipment::CreateObject,
                                             CIFEquipment::DestroyObject, &g_CIFWndRuntimeClass,
                                             sizeof(CIFEquipment), 0);

// 0xDA6E88: the CIFEquipment message map, walked by CObjChild::DispatchMessageToHandlers.
BEGIN_MSGMAP(CIFEquipment, CIFWnd)
    MSGMAP_ENTRY(0x809, 0x0, 0, 0, MSGSIG_V_WPARAM_LPARAM, CIFEquipment::OnMessage809)   // 0x6ABA10
    MSGMAP_ENTRY(0x1, 0x0, 10, 10, MSGSIG_V, CIFEquipment::OnRotateLeft)                 // 0x6AB920
    MSGMAP_ENTRY(0x1, 0x0, 11, 11, MSGSIG_V, CIFEquipment::OnRotateRight)                // 0x6AB960
    MSGMAP_ENTRY(0x1, 0x0, 12, 12, MSGSIG_V, CIFEquipment::OnRotateReset)                // 0x6AB9A0
    MSGMAP_ENTRY(0x1, 0x0, 13, 13, MSGSIG_V, CIFEquipment::ToggleAvatarView)             // 0x6ABF60
    MSGMAP_ENTRY(0x1, 0x0, 14, 14, MSGSIG_V, CIFEquipment::ToggleAvatarView)             // 0x6ABF60
END_MSGMAP()

// --- unported callees ---

namespace
{
    const char* const s_szLayout = "resinfo\\ifequipment.txt";

    // The slot backgrounds (OnCreate acquires them, OnDestroy releases them).
    const char* const s_aszEquipSlotTextures[CIFEquipment::EQUIP_SLOT_COUNT] =
    {
        "interface\\equipment\\equip_slot_helm.ddj",
        "interface\\equipment\\equip_slot_mail.ddj",
        "interface\\equipment\\equip_slot_shoulderguard.ddj",
        "interface\\equipment\\equip_slot_gauntlet.ddj",
        "interface\\equipment\\equip_slot_pants.ddj",
        "interface\\equipment\\equip_slot_boots.ddj",
        "interface\\equipment\\equip_slot_weapon.ddj",
        "interface\\equipment\\equip_slot_shield.ddj",
        "interface\\equipment\\equip_slot_specialdress.ddj",
        "interface\\equipment\\equip_slot_earring.ddj",
        "interface\\equipment\\equip_slot_necklace.ddj",
        "interface\\equipment\\equip_slot_l_ring.ddj",
        "interface\\equipment\\equip_slot_r_ring.ddj",
    };
    const char* const s_aszAvatarSlotTextures[CIFEquipment::AVATAR_SLOT_COUNT] =
    {
        "interface\\equipment\\equip_slot_helm.ddj",
        "interface\\equipment\\equip_slot_cloth.ddj",
        "interface\\equipment\\equip_slot_pandernt.ddj",
        "interface\\equipment\\equip_slot_plag.ddj",
        "interface\\equipment\\equip_slot_extraneous01.ddj",
    };

    // 0xDA6E20 / 0xDA6DF8: the slot background positions inside the window.
    const POINT s_aEquipSlotOffsets[CIFEquipment::EQUIP_SLOT_COUNT] =
    {
        { 1, 82 }, { 1, 125 }, { 137, 82 }, { 137, 125 }, { 1, 168 }, { 137, 168 }, { 0, 0 },
        { 122, 0 }, { 137, 304 }, { 1, 211 }, { 137, 211 }, { 1, 254 }, { 137, 254 },
    };
    const POINT s_aAvatarSlotOffsets[CIFEquipment::AVATAR_SLOT_COUNT] =
    {
        { 1, 82 }, { 1, 125 }, { 137, 125 }, { 137, 82 }, { 1, 169 },
    };
    const int SLOT_SIZE       = 40;
    const int SLOT_SIZE_LARGE = 56;     // the weapon and shield slots

    const DWORD STYLE_TOOLTIP_HOVER = 0x80;
    const int   BUTTON_FLAG_REPEAT  = 0x20;   // the rotate buttons fire while held
    const float ROTATE_SPEED        = 0.0015f;
    const int   MSG_TYPE_ERROR      = 5;
    const int   CONTROL_PLAYER_MINI_INFO = 11;   // CGInterface child: CIFPlayerMiniInfo

    // The two-handed weapons (TypeID4 of a weapon) block the shield slot; the one-handed ones (the
    // complement below) do not.
    bool IsTwoHandedWeaponKind(BYTE byTypeId4)
    {
        switch ( byTypeId4 )
        {
        case 4: case 5: case 8: case 9: case 11: case 13: case 14: case 16:
            return true;
        }
        return false;
    }
    bool IsOneHandedWeaponKind(BYTE byTypeId4)
    {
        switch ( byTypeId4 )
        {
        case 2: case 3: case 6: case 7: case 10: case 12: case 15:
            return true;
        }
        return false;
    }

    // An error line in the system message window.
    void ShowErrorText(const wchar_t* pszKey)
    {
        g_pCGInterface->ShowSystemMessageByType(MSG_TYPE_ERROR, g_TextStringManager.GetText(LWString(pszKey))->c_str());
    }

    // The four screen vertices of a cx x cy background at (x, y) (texel-aligned, the full texture).
    void BuildSlotQuad(SIFVertex* pQuad, float x, float y, float fRight, float fBottom)
    {
        const float aCornerX[4] = { x, fRight, fRight, x };
        const float aCornerY[4] = { y, y, fBottom, fBottom };
        const float aU[4]       = { 0.0f, 1.0f, 1.0f, 0.0f };
        const float aV[4]       = { 0.0f, 0.0f, 1.0f, 1.0f };
        for ( int i = 0; i < 4; ++i )
        {
            pQuad[i].x   = aCornerX[i] - 0.5f;
            pQuad[i].y   = aCornerY[i] - 0.5f;
            pQuad[i].z   = 1.0f;
            pQuad[i].rhw = 0.1f;
            pQuad[i].u   = aU[i];
            pQuad[i].v   = aV[i];
        }
    }
}

// 0x6AB4C0
CIFEquipment::CIFEquipment()   // : CIFWnd() (0x654520)
    : m_preview(NULL),
      m_fPreviewYaw(0.0f),
      m_bAvatarMode(0),
      m_ppEquipSlots(NULL),
      m_pHelpOverlay(NULL)
{
    // The avatar and equipment items are constructed empty (0x8BEF90); the equipment items are reset
    // once more.
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
        m_aEquipItems[i].Reset();
}

// 0x6AB5C0 (scalar deleting 0x6ABC30, CTextBoard thunk 0x6ABB20): the slot array is freed; the items
// and the preview (compiler-emitted member destruction), then ~CIFWnd (0x653720).
CIFEquipment::~CIFEquipment()
{
    if ( m_ppEquipSlots )
    {
        // Allocated with operator new, which is malloc in this CRT.
        free(m_ppEquipSlots);
        m_ppEquipSlots = NULL;
    }
}

// 0x6ABBC0
CIFEquipment* CIFEquipment::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CIFEquipment));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CIFEquipment();
}

// 0x6AB480
void CIFEquipment::DestroyObject(CIFEquipment* pObject)
{
    // The original calls the scalar deleting destructor (slot 2) with flags 1.
    if ( pObject )
    {
        pObject->~CIFEquipment();
        MemCacheFree(pObject);
    }
}

// slot 0 (0x6AB5B0)
void* CIFEquipment::GetClassMetadataAddress()
{
    return &g_CIFEquipmentRuntimeClass;
}

// slot 1 (0x6ABBB0): the dword at record+0x0C (0xEEA768).
INT_PTR CIFEquipment::GetClassMetadataValue()
{
    return (INT_PTR)g_CIFEquipmentRuntimeClass.pParent;
}

// slot 3 (0x6AB4B0)
void* CIFEquipment::GetSharedDispatchMetadata()
{
    return &g_CIFEquipmentMessageMap;
}

// slot 49 (0x6AB820)
char CIFEquipment::OnCreateComplete()
{
    return 1;
}

// slot 10 (0x6AC1C0)
char CIFEquipment::OnCreate(int /*nParam*/)
{
    m_resource.SetResourceNameAndHash(s_szLayout);
    m_resource.CreateControlsFromLayout(LString("Create"), this);

    // Controls 4 and 5 are drawn by DispatchEnabledPhases over the preview.
    m_resource.FindValueByKey(CONTROL_4, true)->m_byPhaseGate = 0;   // inline setter 0xB9DAD0
    m_resource.FindValueByKey(CONTROL_5, true)->m_byPhaseGate = 0;

    m_pRotateLeftButton  = m_resource.FindValueByKey(CONTROL_ROTATE_LEFT, true);
    m_pRotateRightButton = m_resource.FindValueByKey(CONTROL_ROTATE_RIGHT, true);
    m_pRotateResetButton = m_resource.FindValueByKey(CONTROL_ROTATE_RESET, true);

    LWString strTooltip;
    m_pAvatarViewButton = m_resource.FindValueByKey(CONTROL_AVATAR_VIEW, true);
    strTooltip.assign(*g_TextStringManager.GetText(L"UIIT_STT_AVATAR_VIEW_AVATARSLOT"), 0, LWString::npos);
    m_pAvatarViewButton->SetTooltipText(&strTooltip);
    m_pAvatarViewButton->AddStyle(STYLE_TOOLTIP_HOVER);
    m_pEquipViewButton = m_resource.FindValueByKey(CONTROL_EQUIP_VIEW, true);
    strTooltip.assign(*g_TextStringManager.GetText(L"UIIT_STT_AVATAR_VIEW_EQUIPSLOT"), 0, LWString::npos);
    m_pEquipViewButton->SetTooltipText(&strTooltip);
    m_pEquipViewButton->AddStyle(STYLE_TOOLTIP_HOVER);
    static_cast<CIFButton*>(m_pRotateLeftButton)->AddButtonFlags(BUTTON_FLAG_REPEAT);
    static_cast<CIFButton*>(m_pRotateRightButton)->AddButtonFlags(BUTTON_FLAG_REPEAT);

    // The avatar backgrounds first, then the equipment ones (the helm picture is acquired twice).
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        m_apAvatarSlotTextures[i] = AcquireCachedTextureByName(LString(s_aszAvatarSlotTextures[i]));
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
        m_apEquipSlotTextures[i] = AcquireCachedTextureByName(LString(s_aszEquipSlotTextures[i]));

    m_ppEquipSlots = static_cast<CIFSlotWithHelp**>(::operator new(sizeof(CIFSlotWithHelp*) * EQUIP_SLOT_COUNT));
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
    {
        m_ppEquipSlots[i] = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_EQUIP_SLOT_BASE + i, true));
        CIFSlotWithHelp* pSlot = m_ppEquipSlots[i];
        pSlot->SetSlotKind(SLOT_KIND_EQUIP);
        pSlot->m_bSlotEnabled = 1;            // inlined 0x666810
        pSlot->m_nSourceIndex = i;            // inlined 0x6667D0
        pSlot->SetSlotObject(NULL);
        if ( i != EQUIP_SLOT_RING_R )
            pSlot->SetSlotState(1);
    }
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
    {
        m_apAvatarSlots[i] = NULL;
        m_apAvatarSlots[i] = static_cast<CIFSlotWithHelp*>(m_resource.FindValueByKey(CONTROL_AVATAR_SLOT_BASE + i, true));
        CIFSlotWithHelp* pSlot = m_apAvatarSlots[i];
        pSlot->SetSlotKind(SLOT_KIND_AVATAR);
        pSlot->m_bSlotEnabled = 1;
        pSlot->m_nSourceIndex = i;
        pSlot->SetSlotObject(NULL);
    }

    m_pSkillStrip = static_cast<CIFEquipSkillSlotWnd*>(m_resource.FindValueByKey(CONTROL_SKILL_STRIP, true));
    m_pSkillStrip->SetVisible(0);

    // A grey directional light along +z.
    memset(&m_light, 0, sizeof(m_light));
    m_light.Type       = D3DLIGHT_DIRECTIONAL;
    m_light.Diffuse.r  = 0.7f;
    m_light.Diffuse.g  = 0.7f;
    m_light.Diffuse.b  = 0.7f;
    m_light.Specular.r = 1.0f;
    m_light.Specular.g = 1.0f;
    m_light.Specular.b = 1.0f;
    m_light.Ambient.r  = 0.3f;
    m_light.Ambient.g  = 0.3f;
    m_light.Ambient.b  = 0.3f;
    const float fLength = (float)sqrt(0.0f * 0.0f + 0.0f * 0.0f + 1.0f);
    m_light.Direction.x = 0.0f / fLength;
    m_light.Direction.y = 0.0f / fLength;
    m_light.Direction.z = 1.0f / fLength;
    m_light.Range       = 10000.0f;
    return 1;
}

// slot 11 (0x6ACB30): the equipment backgrounds, then the avatar ones (the original leaves out the
// helm picture, so it kept one cache reference).
char CIFEquipment::OnDestroy()
{
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
        ReleaseCachedTextureByName(LString(s_aszEquipSlotTextures[i]));
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        ReleaseCachedTextureByName(LString(s_aszAvatarSlotTextures[i]));
    return 1;
}

// slot 12 (0x6AB6B0)
void CIFEquipment::UpdateChildrenAndOrder()
{
    if ( IsVisible() )
        m_preview.SetAnimationBlendTime(1, 0.0f);
}

// slot 13 (0x6AD860)
int CIFEquipment::DispatchEnabledPhases()
{
    const int nResult = CIFWnd::DispatchEnabledPhases();
    m_resource.FindValueByKey(CONTROL_4, true)->DispatchEnabledPhasesAlias();
    m_resource.FindValueByKey(CONTROL_5, true)->DispatchEnabledPhasesAlias();

    // The preview area: the window rect inset by 2 / 15 / 2 / 37 pixels, drawn when it lies inside
    // the screen.
    RECT rcWindow;   // {x, y, cx, cy}
    GetRect(&rcWindow);
    RECT rcPreview;
    rcPreview.left   = rcWindow.left + 2;
    rcPreview.top    = rcWindow.top + 15;
    rcPreview.right  = rcWindow.right - 2;
    rcPreview.bottom = rcWindow.bottom - 37;
    if ( rcPreview.left > 0 && rcPreview.top > 0
         && g_fBackBufferWidth > (float)(rcWindow.left + rcWindow.right)
         && g_fBackBufferHeight > (float)(rcPreview.top + rcPreview.bottom) )
    {
        SetClippedViewport(&rcPreview);
        g_RStateMgr.m_pDevice->Clear(0, NULL, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, TRUE);
        g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_CURRENT);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        g_RStateMgr.m_pDevice->SetLight(0, &m_light);

        // A 30 degree camera 40 units in front of (0, 9, 0).
        SGFXCamera camera;
        camera.vLookAt   = D3DXVECTOR3(0.0f, 9.0f, 0.0f);
        camera.fPitch    = 0.0f;
        camera.fYaw      = 0.0f;
        camera.fRoll     = 0.0f;
        camera.fDistance = 40.0f;
        camera.fFovDegrees = 30.0f;
        camera.UpdateMatrices(TRUE);
        g_pCamera->ApplyCameraTransforms(&camera);
        g_GlobalObj.SetViewProjectionMatrices(&camera.matView, &camera.matProj);

        g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        g_RStateMgr.SetRenderState(D3DRS_LIGHTING, TRUE);
        g_GlobalObj.GetRenderer()->QueueRenderItem(m_preview.m_pAnim, NULL);
        g_GlobalObj.GetRenderer()->ResetAlphaTestState();
        g_GlobalObj.GetRenderer()->RenderQueue();
        g_GlobalObj.GetRenderer()->ResetQueue();
        g_RStateMgr.SetRenderState(D3DRS_LIGHTING, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_FOGENABLE, FALSE);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
        g_RStateMgr.SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
        RestoreFullViewport();
        g_RStateMgr.SetRenderState(D3DRS_ZENABLE, FALSE);
        g_RStateMgr.SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
        g_RStateMgr.SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        g_RStateMgr.SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        g_RStateMgr.SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        g_RStateMgr.SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }

    // The slot backgrounds: every equipment slot, or in the avatar view the job-suit slot and the
    // avatar slots. The texture factor keeps the window's alpha.
    SIFVertex aQuad[4];
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
    {
        GetRect(&rcWindow);
        const int nX = rcWindow.left + s_aEquipSlotOffsets[i].x;
        const int nY = rcWindow.top + s_aEquipSlotOffsets[i].y;
        const int nSize = (i == EQUIP_SLOT_WEAPON || i == EQUIP_SLOT_SHIELD) ? SLOT_SIZE_LARGE : SLOT_SIZE;
        BuildSlotQuad(aQuad, (float)nX, (float)nY, (float)nX + (float)nSize * m_fExtentMulX,
                      (float)nY + (float)nSize * m_fExtentMulY);
        g_RStateMgr.SetFVF(IFDraw::IF_FVF);
        if ( m_bAvatarMode && i != EQUIP_SLOT_JOB_SUIT )
            continue;
        g_RStateMgr.SetTexture(0, m_apEquipSlotTextures[i]);
        const unsigned char byAlpha = m_currentAlpha;
        ApplyTextureFactor(0);
        IFDraw::DrawQuadFan(aQuad);
        RestoreTextureAlphaModes();
        m_currentAlpha = byAlpha;
    }
    if ( m_bAvatarMode )
    {
        for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        {
            GetRect(&rcWindow);
            const int nX = rcWindow.left + s_aAvatarSlotOffsets[i].x;
            const int nY = rcWindow.top + s_aAvatarSlotOffsets[i].y;
            BuildSlotQuad(aQuad, (float)nX, (float)nY, (float)nX + m_fExtentMulX * (float)SLOT_SIZE,
                          (float)SLOT_SIZE * m_fExtentMulY + (float)nY);
            g_RStateMgr.SetFVF(IFDraw::IF_FVF);
            g_RStateMgr.SetTexture(0, m_apAvatarSlotTextures[i]);
            const unsigned char byAlpha = m_currentAlpha;
            ApplyTextureFactor(0);
            IFDraw::DrawQuadFan(aQuad);
            RestoreTextureAlphaModes();
            m_currentAlpha = byAlpha;
        }
    }
    return nResult;
}

// slot 23 (0x6AC010)
int CIFEquipment::SetVisible(unsigned char bVisible)
{
    const int nResult = CIFWnd::SetVisible(bVisible);
    if ( !bVisible )
    {
        m_bAvatarMode = 0;
        if ( m_pHelpOverlay && m_pHelpOverlay->IsVisible() )
        {
            m_pHelpOverlay->SetVisible(0);
            if ( m_pHelpOverlay )
            {
                CIFSlotWithHelp* pOwner = static_cast<CIFPopupWnd*>(m_pHelpOverlay)->m_pAnchor;
                if ( pOwner )
                    pOwner->HideHelpOverlay();
            }
        }
    }
    UpdateSlotVisibility();
    return nResult;
}

// slot 28 (0x6AD180)
char CIFEquipment::DefaultReject(CGWnd* pSource, INT_PTR /*arg2*/, int /*nDepth*/)
{
    CIFSlotWithHelp* pSourceSlot = static_cast<CIFSlotWithHelp*>(pSource);
    if ( pSourceSlot->GetSlotKind() != SLOT_KIND_INVENTORY )
    {
        static_cast<CIFWnd*>(pSource)->SetAlpha(255);
        return 1;
    }
    CSOItem* pItem = pSourceSlot->GetSlotObject();
    if ( !pItem->GetRefObjData() )
        return 1;
    SItemRecord* pRecord = pItem->GetRefObjData();
    const STypeID type(pRecord->wTypeBits);
    BYTE byTargetSlot;

    if ( pRecord->IsEquipment() && type.GetTID3() == 7 )
    {
        // A job suit goes to the player's job-suit slot. Wearing the free-battle suit with an empty
        // slot while a transport COS but no fight COS is out warns (the move is still requested).
        byTargetSlot = g_pLocalPlayer->m_abyEquipSlotIndex[EQUIP_SLOT_JOB_SUIT];
        if ( g_pLocalPlayer->GetCosDataMgr()->HasCosOfType(3)
             && STypeID(pItem->GetRefObjData()->wTypeBits).IsTypeId_3_1_7_5()
             && pItem->CheckRequirements(CSOItem::REQ_RACE) )
        {
            CSOItem* pWorn = GetEquipSlotObject(byTargetSlot);
            if ( pWorn && !pWorn->IsValid() && !g_pLocalPlayer->GetCosDataMgr()->HasCosOfType(4) )
            {
                LWString strKey(L"UIIT_MSG_COSPETERR_UNSUMMON_FREEBATTLE");
                g_pCGInterface->ShowSystemMessageByType(MSG_TYPE_ERROR, g_TextStringManager.GetText(strKey)->c_str());
                g_pCGInterface->ShowNotificationIfNonEmpty(g_TextStringManager.GetText(strKey));
            }
        }
    }
    else if ( type.IsTypeId_3_1_13() )
    {
        // An avatar piece: refused while its slot is taken, an attachment needs a dress; else it goes
        // to the first empty avatar slot.
        SItemRecord* pRecordById = g_GlobalDataManager.GetItemData(pItem->GetRefItemId());
        CSOItem* pWorn = m_apAvatarSlots[type.GetTID4() - 1]->GetSlotObject();
        if ( pWorn && pWorn->IsValid() )
        {
            ShowErrorText(L"UIIT_MSG_STRGERR_EQUIPITEM");
            return 1;
        }
        if ( pRecordById && STypeID(pRecordById->wTypeBits).IsTypeId_3_1_13_3()
             && m_apAvatarSlots[1]->HasNoIcon() )
        {
            ShowErrorText(L"UIIT_STT_AVATAR_MAIL_ONLY_WEAR");
            return 1;
        }
        BYTE byFree = 0;
        while ( byFree < AVATAR_SLOT_COUNT && m_aAvatarItems[byFree].IsValid() )
            ++byFree;
        g_pCGInterface->SendItemMovePacket(pSourceSlot->GetSlotKind(), pSourceSlot->m_nSourceIndex,
                                           SLOT_KIND_AVATAR, byFree, 1, 0);
        return 1;
    }
    else if ( type.IsTypeId_3_1_14() )
    {
        // A devil spirit: avatar slot 4.
        g_pCGInterface->SendItemMovePacket(pSourceSlot->GetSlotKind(), pSourceSlot->m_nSourceIndex,
                                           SLOT_KIND_AVATAR, 4, 1, 0);
        return 1;
    }
    else if ( pRecord->IsWeapon() )
    {
        byTargetSlot = g_pLocalPlayer->m_abyEquipSlotIndex[EQUIP_SLOT_WEAPON];
    }
    else if ( type.IsShield() || type.IsTypeId_3_3_4() )
    {
        byTargetSlot = g_pLocalPlayer->m_abyEquipSlotIndex[EQUIP_SLOT_SHIELD];
    }
    else if ( type.IsArmor() )
    {
        switch ( type.GetTID4() )
        {
        case 1: byTargetSlot = 0; break;    // head
        case 2: byTargetSlot = 2; break;    // shoulders
        case 3: byTargetSlot = 1; break;    // chest
        case 4: byTargetSlot = 4; break;    // legs
        case 5: byTargetSlot = 3; break;    // hands
        case 6: byTargetSlot = 5; break;    // feet
        default: return 1;
        }
    }
    else if ( type.IsAccessory() )
    {
        switch ( type.GetTID4() )
        {
        case 1: byTargetSlot = 9; break;    // earring
        case 2: byTargetSlot = 10; break;   // necklace
        case 3:                             // ring: the left one unless it is taken and the right one free
            byTargetSlot = ( !m_aEquipItems[EQUIP_SLOT_RING_L].IsValid() || m_aEquipItems[EQUIP_SLOT_RING_R].IsValid() )
                           ? EQUIP_SLOT_RING_L : EQUIP_SLOT_RING_R;
            break;
        default: return 1;
        }
    }
    else
    {
        return 1;
    }

    if ( byTargetSlot != 0xFF )
        g_pCGInterface->SendItemMovePacket(pSourceSlot->GetSlotKind(), pSourceSlot->m_nSourceIndex,
                                           SLOT_KIND_EQUIP, byTargetSlot, 1, 0);
    return 1;
}

// 0x6AB920 (control 10)
void CIFEquipment::OnRotateLeft()
{
    m_fPreviewYaw = m_fPreviewYaw - (float)g_dwElapsedTime * ROTATE_SPEED;
    m_preview.SetModelYaw(m_fPreviewYaw);
}

// 0x6AB960 (control 11)
void CIFEquipment::OnRotateRight()
{
    m_fPreviewYaw = (float)g_dwElapsedTime * ROTATE_SPEED + m_fPreviewYaw;
    m_preview.SetModelYaw(m_fPreviewYaw);
}

// 0x6AB9A0 (control 12)
void CIFEquipment::OnRotateReset()
{
    m_fPreviewYaw = 0.0f;
    m_preview.SetModelYaw(0.0f);
}

// 0x6ABF60 (controls 13 / 14)
void CIFEquipment::ToggleAvatarView()
{
    m_bAvatarMode = !m_bAvatarMode;
    UpdateSlotVisibility();
}

// 0x6AB850
CIFSlotWithHelp* CIFEquipment::GetEquipSlotWnd(unsigned int nIndex)
{
    if ( nIndex > EQUIP_SLOT_COUNT - 1 )
        return NULL;
    return m_ppEquipSlots[nIndex];
}

// 0x6AB830
void CIFEquipment::SetAmmunitionQuantity(DWORD dwQuantity)
{
    CSOItem* pAmmunition = GetEquipSlotObject(EQUIP_SLOT_SHIELD);
    if ( pAmmunition->IsValid() )
        pAmmunition->SetQuantity(dwQuantity);
}

// 0x6AE4E0
void CIFEquipment::ConsumeAmmunition(int nUsed)
{
    CSOItem* pAmmunition = GetEquipSlotObject(EQUIP_SLOT_SHIELD);
    const int nHeld = (int)pAmmunition->GetOverlapCount();
    const int nLeft = (nHeld >= nUsed) ? nHeld - nUsed : 0;
    pAmmunition->SetQuantity(nLeft);
    if ( !nLeft )
    {
        CSOItem empty(*pAmmunition);
        empty.m_bValid = 0;
        UpdateEquipSlot(EQUIP_SLOT_SHIELD, &empty);
    }
}

// 0x6AE1B0
void CIFEquipment::UpdateEquipSlot(int nSlot, CSOItem* pItem)
{
    CIFSlotWithHelp* pShieldSlot = m_ppEquipSlots[EQUIP_SLOT_SHIELD];
    CSOItem& weapon = m_aEquipItems[EQUIP_SLOT_WEAPON];
    CSOItem& shield = m_aEquipItems[EQUIP_SLOT_SHIELD];

    // A two-handed weapon shows its picture in the empty shield slot; that picture goes when a
    // one-handed weapon replaces it, the weapon is taken off or a shield arrives.
    if ( weapon.IsValid() && IsTwoHandedWeaponKind(weapon.GetRefObjData()->GetTID4()) )
    {
        bool bClearShieldPicture = false;
        if ( !pItem->IsValid() )
        {
            bClearShieldPicture = (nSlot == EQUIP_SLOT_WEAPON && !shield.IsValid());
        }
        else
        {
            if ( pItem->GetRefObjData()->IsWeapon() && IsOneHandedWeaponKind(pItem->GetRefObjData()->GetTID4()) )
            {
                pShieldSlot->SetPrimaryTextureName(LString(""), 0, 0);
                pShieldSlot->SetFlag64(1);
                pShieldSlot->m_dw6B0 = 0;
            }
            bClearShieldPicture = (nSlot == EQUIP_SLOT_SHIELD);
        }
        if ( bClearShieldPicture )
        {
            pShieldSlot->SetPrimaryTextureName(LString(""), 0, 0);
            pShieldSlot->SetFlag64(1);
            pShieldSlot->m_dw6B0 = 0;
        }
    }

    CSOItem& slotItem = m_aEquipItems[nSlot];
    CIFSlotWithHelp* pSlot = m_ppEquipSlots[nSlot];
    slotItem = *pItem;
    if ( slotItem.IsValid() )
    {
        slotItem.SetRefItemId(pItem->GetRefItemId());
        pSlot->SetPrimaryTextureName(LString(slotItem.GetRefObjData()->strAssocFileIcon, 0, LString::npos), 0, 0);
        pSlot->SetSlotObject(&slotItem);
    }
    else
    {
        pSlot->SetPrimaryTextureName(LString(""), 0, 0);
        pSlot->SetSlotObject(NULL);
    }
    pSlot->HideHelpOverlay();

    if ( weapon.IsValid() && IsTwoHandedWeaponKind(weapon.GetRefObjData()->GetTID4()) && !shield.IsValid() )
    {
        pShieldSlot->SetPrimaryTextureName(LString(weapon.GetRefObjData()->strAssocFileIcon, 0, LString::npos), 0, 0);
        pShieldSlot->SetFlag64(0);
        pShieldSlot->m_dw6B0 = 1;
    }
}

// 0x6AB870
void CIFEquipment::SetSlotTooltipContext(int nContext)
{
    for ( int i = 0; i < TOOLTIP_SLOT_COUNT; ++i )
        m_ppEquipSlots[i]->SetTooltipContext(nContext);
}

// 0x6AB8A0
void CIFEquipment::StartSlotFlash1(int nSlot)
{
    m_ppEquipSlots[nSlot]->StartFlash1();
}

// 0x6AB8C0
void CIFEquipment::StartSlotFlash2(int nSlot)
{
    m_ppEquipSlots[nSlot]->StartFlash2();
}

// 0x6AB8E0
void CIFEquipment::RefreshChangedItems()
{
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
        if ( m_aEquipItems[i].ConsumeReinforceCharge() )
            m_ppEquipSlots[i]->RefreshQuantityState();
}

// 0x6ABD50
int CIFEquipment::SumEquipmentRepairCost()
{
    int nCost = 0;
    for ( int i = 0; i < REPAIR_SLOT_COUNT; ++i )
    {
        CSOItem& item = m_aEquipItems[i];
        if ( !item.IsValid() || !item.GetRefObjData()->IsEquipment() )
            continue;
        if ( STypeID(item.GetRefObjData()->wTypeBits).IsAccessory() )
            continue;
        if ( item.IsRepairable() )
            nCost += item.GetRepairCost();
    }
    return nCost;
}

// 0x6AC0A0
int CIFEquipment::GetHwanSocketBonus()
{
    int nBonus = 0;
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
    {
        CIFSlotWithHelp* pSlot = m_ppEquipSlots[i];
        if ( pSlot->HasNoIcon() )
            continue;
        CSOItem* pItem = pSlot->GetSlotObject();
        if ( !pItem || !pItem->IsValid() || !pItem->HasMagicOptions() )
            continue;
        for ( int nOption = 0; nOption < CSOItem::MAGIC_OPTION_SLOT_COUNT; ++nOption )
        {
            CSOItem::SMagicOptionSlot* pOption = pItem->GetMagicOptionSlot(nOption);
            if ( pOption->dwId == (DWORD)-1 || !pOption->dwId )
                continue;
            CSkillData* pSkill = g_GlobalDataManager.FindSkillDataOnDemand(pOption->dwValue);
            // Not in the original (fix): a skill missing from the client data is skipped.
            if ( !pSkill || !pSkill->GetRecord() )
                continue;
            const LWString& strCode = pSkill->GetRecord()->strBasicCode;
            if ( strCode == L"SKILL_ITEM_ETC_SOCKET_STONE_HWAN_E_01"
                 || strCode == L"SKILL_ITEM_ETC_SOCKET_STONE_HWAN_E_02"
                 || strCode == L"SKILL_ITEM_ETC_SOCKET_STONE_HWAN_E_03" )
                nBonus += pSkill->GetRecord()->anParam[2];
        }
    }
    return nBonus;
}

// 0x6AB9C0
bool CIFEquipment::HasArmorSet(BYTE byTypeId3)
{
    for ( int i = 0; ; ++i )
    {
        SItemRecord* pRecord = m_aEquipItems[i].GetRefObjData();
        if ( !pRecord || pRecord->GetTID3() != byTypeId3 )
            return false;
        if ( i + 1 > 5 )
            return true;
    }
}

// 0x6ABF80
bool CIFEquipment::HasEquipmentType(BYTE byTypeId3, BYTE byTypeId4)
{
    if ( !byTypeId4 )
        return HasArmorSet(byTypeId3);
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
    {
        SItemRecord* pRecord = m_aEquipItems[i].GetRefObjData();
        if ( pRecord && pRecord->GetTID3() == byTypeId3 && pRecord->GetTID4() == byTypeId4 )
            return true;
    }
    return false;
}

// 0x6AD0B0
void CIFEquipment::ClearEquipment()
{
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        m_aAvatarItems[i].SetState24(0);
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        m_apAvatarSlots[i]->SetPrimaryTextureName(LString(""), 0, 0);
    for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
    {
        m_aEquipItems[i].SetState24(0);
        m_ppEquipSlots[i]->SetPrimaryTextureName(LString(""), 0, 0);
    }
}

// 0x6AB780
CIFSlotWithHelp* CIFEquipment::GetAvatarSlotWnd(unsigned int nIndex)
{
    if ( nIndex > AVATAR_SLOT_COUNT - 1 )
        return NULL;
    return m_apAvatarSlots[nIndex];
}

// 0x6AB800
CSOItem* CIFEquipment::GetAvatarSlotItem(int nSlot)
{
    if ( nSlot < AVATAR_SLOT_COUNT )
        return &m_aAvatarItems[nSlot];
    return NULL;
}

// 0x6AB7D0
int CIFEquipment::GetAvatarItemIndex(CSOItem* pItem)
{
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        if ( &m_aAvatarItems[i] == pItem )
            return i;
    return -1;
}

// 0x6AB7A0
BYTE CIFEquipment::AreAvatarSlotsEmpty()
{
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        if ( m_aAvatarItems[i].IsValid() )
            return 0;
    return 1;
}

// 0x6AB700
CIFSlotWithHelp* CIFEquipment::FindMatchingEquippedSlot(unsigned int nSlot)
{
    if ( nSlot > AVATAR_SLOT_COUNT - 1 )
        return NULL;
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
    {
        CSOItem* pShown = m_apAvatarSlots[i]->GetSlotObject();
        if ( pShown && pShown->GetRefItemId() == m_aAvatarItems[nSlot].GetRefItemId() )
            return m_apAvatarSlots[i];
    }
    return NULL;
}

// 0x6ABCD0
BYTE CIFEquipment::GetAvatarSlotIndex(WORD wTypeBits)
{
    const STypeID type(wTypeBits);
    if ( type.IsTypeId_3_1_13() )
        return (BYTE)(type.GetTID4() - 1);
    if ( type.IsTypeId_3_1_14() )
        return (BYTE)(type.GetTID4() + 3);
    return 0;
}

// 0x6AE5B0
void CIFEquipment::SetAvatarSlotItem(BYTE bySlot, CSOItem* pItem)
{
    CSOItem& slotItem = m_aAvatarItems[bySlot];
    CSOItem previous;
    previous = slotItem;
    slotItem = *pItem;

    if ( !slotItem.IsValid() )
    {
        // Taken off: its slot window empties. Without a dress the attachment slot works again; a
        // devil spirit takes its skills off the strip.
        const WORD wPrevious = previous.GetRefObjData()->wTypeBits;
        CIFSlotWithHelp* pSlot = m_apAvatarSlots[GetAvatarSlotIndex(wPrevious)];
        pSlot->SetPrimaryTextureName(LString(""), 0, 0);
        m_apAvatarSlots[GetAvatarSlotIndex(previous.GetRefObjData()->wTypeBits)]->SetSlotObject(NULL);
        if ( STypeID(previous.GetRefObjData()->wTypeBits).GetTID4() == 2 && m_apAvatarSlots[1]->HasNoIcon() )
        {
            m_apAvatarSlots[2]->SetEnabled(1);
            m_apAvatarSlots[2]->m_dw6B0 = 0;
        }
        const STypeID previousType(previous.GetRefObjData()->wTypeBits);
        if ( previousType.IsTypeId_3_1_14() )
        {
            m_pSkillStrip->ClearQuickSlotSkills();
            m_pSkillStrip->ClearSkills();
            m_pSkillStrip->SetVisible(0);
        }
        return;
    }

    SItemRecord* pRecord = pItem->GetRefObjData();
    slotItem.SetRefItemId(pItem->GetRefItemId());
    if ( !pRecord )
        return;
    const STypeID type(pRecord->wTypeBits);

    if ( type.IsTypeId_3_1_13() )
    {
        // A dress that takes no attachment locks the attachment slot.
        if ( type.GetTID4() == 2 )
        {
            if ( pRecord->byExt535 )
            {
                m_apAvatarSlots[2]->SetEnabled(1);
                m_apAvatarSlots[2]->m_dw6B0 = 0;
            }
            else
            {
                m_apAvatarSlots[2]->SetEnabled(0);
                m_apAvatarSlots[2]->m_dw6B0 = 1;
            }
        }
        CIFSlotWithHelp* pSlot = m_apAvatarSlots[GetAvatarSlotIndex(pRecord->wTypeBits)];
        pSlot->SetPrimaryTextureName(LString(pRecord->strAssocFileIcon, 0, LString::npos), 0, 0);
        m_apAvatarSlots[GetAvatarSlotIndex(pRecord->wTypeBits)]->SetSlotObject(&slotItem);
    }

    if ( type.IsTypeId_3_1_14() )
    {
        // A devil spirit: its skills (the active / passive ones of its option level) on the strip.
        SItemOptAbilityRecord* pAbility = g_GlobalDataManager.FindItemOptAbility(slotItem.GetRefItemId());
        const SItemOptAbilityRecord::SSlot* pLevel = pAbility->FindSlotAtOrBelow(slotItem.GetOptLevel());
        SItemOptLevelRecord* pLevelRecord = g_GlobalDataManager.FindItemOptLevel(pLevel->dwValue);
        if ( pLevelRecord )
        {
            BYTE byShown = 0;
            m_pSkillStrip->ClearSkills();
            const unsigned int nCount = (unsigned int)pLevelRecord->vecValueIds.size();
            for ( unsigned int i = 0; i < nCount; ++i )
            {
                const DWORD dwSkillId = pLevelRecord->vecValueIds[i];
                SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
                if ( pSkill->byBasicActivity == 1 || pSkill->byBasicActivity == 2 )
                {
                    const DWORD dwRow = g_GlobalDataManager.GetSkillData(dwSkillId)->dwUISkillRow;
                    m_pSkillStrip->SetSkill(dwSkillId, (BYTE)(dwRow == 255 ? byShown : dwRow));
                    ++byShown;
                }
            }
            for ( unsigned int j = byShown; j < nCount; ++j )
                m_pSkillStrip->SetSkill(0, (BYTE)j);
            if ( byShown && m_bAvatarMode )
                m_pSkillStrip->SetVisible(1);
        }
        CIFSlotWithHelp* pSlot = m_apAvatarSlots[GetAvatarSlotIndex(pRecord->wTypeBits)];
        pSlot->SetPrimaryTextureName(LString(pRecord->strAssocFileIcon, 0, LString::npos), 0, 0);
        m_apAvatarSlots[GetAvatarSlotIndex(pRecord->wTypeBits)]->SetSlotObject(&slotItem);
    }
}

// 0x6AEA80
void CIFEquipment::RefreshAvatarEquipment()
{
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        m_aAvatarItems[i].Reset();
    for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
    {
        m_apAvatarSlots[i]->SetSlotObject(NULL);
        m_apAvatarSlots[i]->SetPrimaryTextureName(LString(""), 0, 0);
    }
    CICPlayer::ItemMap& avatarItems = g_pLocalPlayer->m_mapAvatarItem;
    for ( CICPlayer::ItemMap::iterator it = avatarItems.begin(); it != avatarItems.end(); ++it )
        SetAvatarSlotItem(it->first, it->second);
    g_pLocalPlayer->ClearAvatarItems();
}

// 0x6AC080
void CIFEquipment::SetAvatarMode(BYTE bAvatarMode)
{
    const BYTE bPrevious = m_bAvatarMode;
    m_bAvatarMode = bAvatarMode;
    if ( bPrevious != bAvatarMode )
        UpdateSlotVisibility();
}

// 0x6ABDE0
void CIFEquipment::UpdateSlotVisibility()
{
    CGWnd* pOverlay = GetHelpOverlay();
    if ( pOverlay )
    {
        CIFSlotWithHelp* pOwner = static_cast<CIFPopupWnd*>(pOverlay)->m_pAnchor;
        if ( pOwner )
            pOwner->HideHelpOverlay();
    }

    if ( m_bAvatarMode )
    {
        for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
            m_ppEquipSlots[i]->SetVisible(i == EQUIP_SLOT_JOB_SUIT ? 1 : 0);
        for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
            m_apAvatarSlots[i]->SetVisible(1);
        m_pAvatarViewButton->SetVisible(0);
        m_pEquipViewButton->SetVisible(1);
        // The skill strip shows while a worn devil spirit has time left.
        for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
        {
            CSOItem& item = m_aAvatarItems[i];
            if ( !item.IsValid() )
                continue;
            const STypeID type(item.GetRefObjData()->wTypeBits);
            if ( type.IsItem() && type.GetTID2() == 1 && type.GetTID3() == 14 )
                m_pSkillStrip->SetVisible(item.GetRemainTime() > 0 ? 1 : 0);
        }
    }
    else
    {
        for ( int i = 0; i < EQUIP_SLOT_COUNT; ++i )
            m_ppEquipSlots[i]->SetVisible(1);
        for ( int i = 0; i < AVATAR_SLOT_COUNT; ++i )
            m_apAvatarSlots[i]->SetVisible(0);
        m_pAvatarViewButton->SetVisible(1);
        m_pEquipViewButton->SetVisible(0);
        m_pSkillStrip->SetVisible(0);
    }
}

// 0x6ABA20
void CIFEquipment::ShowEquipSkills(BYTE bShow)
{
    if ( !bShow )
        m_pSkillStrip->ClearQuickSlotSkills();
    m_pSkillStrip->SetVisible(bShow);
}

// 0x6ABA50
CGWnd* CIFEquipment::GetHelpOverlay()
{
    if ( !m_pHelpOverlay )
    {
        RECT rc = { 0, 0, 0, 0 };
        m_pHelpOverlay = CGWnd::CreateWnd(GetParent(), &g_CIFPopupWndRuntimeClass, &rc, CONTROL_SKILL_STRIP, 0);
    }
    return m_pHelpOverlay;
}

// 0x6ABC50
void CIFEquipment::UpdateCharacterPreview()
{
    // 0xA61C30 (inline): the local character's model, dressed like it.
    m_preview.LoadCopiedCharacterAppearance(&g_pLocalPlayer->m_pRefObj->strModelFile,
                                            static_cast<CCObjCharacter*>(g_pLocalPlayer->m_pAnimation),
                                            g_pLocalPlayer->m_pCharRecord, 0);
    m_preview.PlayDefaultAnimation(0, 0, 0, 0, 1.0f, 1.0f);
    D3DXVECTOR3 vOrigin(0.0f, 0.0f, 0.0f);
    m_preview.SetModelPosition(&vOrigin);
    static_cast<CIFPlayerMiniInfo*>(g_pCGInterface->GetChildById(CONTROL_PLAYER_MINI_INFO))->SetPortraitDirty();
}

// 0x6AB690
void CIFEquipment::UpdatePreviewModel()
{
    m_preview.m_pAnim->Update(1, 1, 0.0f);
}

// 0x6ABA10
int CIFEquipment::OnMessage809(int /*wParam*/, int /*lParam*/)
{
    return 1;
}
