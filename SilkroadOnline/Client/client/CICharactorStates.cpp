// CICharactorStates.cpp: the character-state table g_aStateHandlers (0x00EC5FB8) and the CICharactor
// member functions it points at (0xA59400 .. 0xA5A6B0), plus UpdateLoopMotion (0xA592F0), which the
// standing / cast states call. The handler pointers are written by the static initialiser 0xD772A0;
// the masks are initialised data. CICharactor::TryEnterState / Update / OnAnimationEvent / LeaveState
// (CICharactor.cpp) run the handlers.
#include "CICharactor.h"

#include <stdlib.h>                          // rand
#include <math.h>                            // sqrt, fabs
#include "SStateHandler.h"
#include "SAnimationEventKey.h"
#include "CIDecoSkill.h"
#include "SSkillEffectDef.h"
#include "SSkillAfterimage.h"
#include "SNavCellView.h"
#include "CPSMission.h"                      // g_pGameProcess (0x00EED870)
#include "CGWeatherManager.h"                 // StartColorFade (0xA42D20)
#include "CGInterface.h"
#include "ICompoundObj.h"
#include "CCObjAnimation.h"
#include "AnimationSetNames.h"               // g_aAnimationSetNames (0x00EC6280)
#include "GlobalEffectManager.h"             // g_GlobalEffectManager.FindSkillEffectDefByName (0xA95F10)
#include "CGame.h"                           // g_Game.m_settings
#include "TypeID.h"                          // STypeID
#include "Data/CCharacterData.h"             // SCharacterRecord
#include "Landscape/MapEngine/SWorld.h"      // g_World (accessor 0x9EDD60 inlined), CreateProjectedShadow
#include "Landscape/MapEngine/SDecalObj2.h"
#include "EngineCommon/EngineMath.h"         // Vector3::TransformNormal, Matrix44
#include "gfx/gfxmainframe/FrameTime.h"      // g_fElapsedTime (0x0110F7FC)
#include "NavPlaceMath.h"                // the free navigation helpers (0x9EC850 .. 0x9ED850)

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------

// --- foreign functions (thiscall members modelled as typed pointers; the first parameter is ECX) ------

namespace
{
    const float kPi    = 3.1415927f;
    const float kTwoPi = 6.2831855f;

    // The state numbers the handlers refer to by number.
    enum
    {
        STATE_CAST       = 2,
        STATE_STAND      = 3,
        STATE_WALK_TO    = 5,
        STATE_EMOTE      = 7,
        STATE_IDLE       = 8,
        STATE_MOVE       = 9,
        STATE_10         = 10,
        STATE_11         = 11,
        STATE_13         = 13,
    };

    // The animation-event kinds the handlers react to.
    enum
    {
        EVENT_HIT  = 1,     // a hit / effect point of the animation
        EVENT_STEP = 2,     // a footstep (nExtra: the SAnimationEventKey)
        EVENT_END  = 100,   // the animation ended
    };

    // The model parts ICompoundObj slot 59 resolves to an afterimage key (CICUser's PART_* values).
    const int kPartWeapon = 6;
    const int kPartShield = 7;

    // Footstep decals: lifetime (ms), size, the yaw offset of the two feet (radians, 0.0785398 = PI/40).
    const int    kFootstepLifeMs  = 20000;
    const float  kFootstepWidth   = 2.0f;    // flt_D86ECC
    const float  kFootstepHeight  = 3.5f;    // flt_DE5B40
    const double kFootstepYawSkew = 0.07853981852531433;   // dbl_DE5B48
    const WORD   kGroundSand      = 1;       // SNavCellView::GetGroundInfo high word
    const WORD   kGroundSnow      = 9;

    // The names State9_AnimEvent uses. The original has them as statics of the function. phBot finds the
    // first-use guard of the sand texture there (test al,4 / jne / or eax,4) and writes a jump over it.
    // In this build the jump lands inside another instruction, and the client crashes at
    // the first step on sand or snow. At file scope there is no guard to find.
    const LString s_strLeftToe("Bip01 L Toe0");             // 0x0110A9C0
    const LString s_strRightToe("Bip01 R Toe0");            // 0x0110A9A4
    const LString s_strSand("effect\\footstep_sand.ddj");   // 0x0110A96C
    const LString s_strSnow("effect\\footstep_snow.ddj");   // 0x0110A988

    SNavCellView* AsNavCell(DWORD_PTR dwCell)
    {
        return reinterpret_cast<SNavCellView*>(dwCell);
    }

    // The afterimage block of the highest attached skill (the SSkillAfterimage at +0x84 of its row).
    const SSkillAfterimage* HighestAfterimage(CICharactor* pChar)
    {
        return pChar->GetHighestAfterimage();
    }

    // The skill row of a cast (the decoration's row is an SSkillEffectDef).
    const SSkillEffectDef* CastSkillDef(const CIDecoSkill* pDeco)
    {
        return pDeco->m_pEffectDef;
    }

    // The cast decoration a state-2 slot keeps as its entry parameter.
    CIDecoSkill* CastDeco(const SStateHandlerSlot* pSlot)
    {
        return reinterpret_cast<CIDecoSkill*>(pSlot->nParam);
    }

    // Bring fAngle into (-PI, PI] (the binary's two-step loops).
    float WrapAngleDelta(float fAngle)
    {
        if (fAngle <= 0.0f)
        {
            while (fAngle <= -kTwoPi)
                fAngle += kTwoPi;
            if (fAngle < -kPi)
                fAngle += kTwoPi;
        }
        else
        {
            while (fAngle >= kTwoPi)
                fAngle -= kTwoPi;
            if (fAngle > kPi)
                fAngle -= kTwoPi;
        }
        return fAngle;
    }

    // Bring fAngle into [0, 2 PI).
    float WrapAngle(float fAngle)
    {
        while (fAngle < 0.0f)
            fAngle += kTwoPi;
        while (fAngle >= kTwoPi)
            fAngle -= kTwoPi;
        return fAngle;
    }
}

// 0x00EC5FB8: the 16 state entries (enter / update / animation event / leave, then the required,
// blocking and cleared state masks).
SStateHandler g_aStateHandlers[16] =
{
    /*  0 */ { 0, 0, 0, 0,                                                                    0x0000, 0x0000, 0x0002, 0 },
    /*  1 */ { &CICharactor::State1_Enter, 0, &CICharactor::State1_AnimEvent, &CICharactor::State1_Leave,
               0x0000, 0x0002, 0xFFCF, 0 },
    /*  2 */ { &CICharactor::State2_Enter, 0, &CICharactor::State2_AnimEvent, &CICharactor::State2_Leave,
               0x0000, 0x0010, 0x0A04, 0 },
    /*  3 */ { &CICharactor::State3_Enter, 0, 0, &CICharactor::State3_Leave,                    0x0000, 0x0002, 0x8050, 0 },
    /*  4 */ { &CICharactor::State4_Enter, &CICharactor::State4_Update, 0, &CICharactor::State4_Leave,
               0x0000, 0x0010, 0x020C, 0 },
    /*  5 */ { &CICharactor::State5_Enter, &CICharactor::State5_Update, 0, &CICharactor::State5_Leave,
               0x0000, 0x0020, 0x0200, 0 },
    /*  6 */ { &CICharactor::State6_Enter, 0, 0, &CICharactor::State6_Leave,                    0x0000, 0x0040, 0x0008, 0 },
    /*  7 */ { &CICharactor::State7_Enter, 0, &CICharactor::State7_AnimEvent, &CICharactor::State7_Leave,
               0x0001, 0x2000, 0x0000, 0 },
    /*  8 */ { &CICharactor::State8_Enter, 0, 0, &CICharactor::State8_Leave,                    0x0008, 0x0102, 0x0200, 0 },
    /*  9 */ { &CICharactor::State9_Enter, &CICharactor::State9_Update, &CICharactor::State9_AnimEvent,
               &CICharactor::State9_Leave,                                                      0x0008, 0x0200, 0x21A0, 0 },
    /* 10 */ { &CICharactor::State10_Enter, 0, &CICharactor::State10_AnimEvent, &CICharactor::State10_Leave,
               0x0000, 0x0000, 0x0000, 0 },
    /* 11 */ { &CICharactor::State11_Enter, 0, &CICharactor::State11_AnimEvent, &CICharactor::State11_Leave,
               0x0000, 0x0000, 0x0000, 0 },
    /* 12 */ { &CICharactor::State12_Enter, 0, 0, &CICharactor::State12_Leave,                  0x0000, 0x0000, 0x2004, 0 },
    /* 13 */ { &CICharactor::State13_Enter, 0, &CICharactor::State13_AnimEvent, &CICharactor::State13_Leave,
               0x0008, 0x3294, 0x0000, 0 },
    /* 14 */ { &CICharactor::State14_Enter, 0, 0, &CICharactor::State14_Leave,                  0x0000, 0x0010, 0x0000, 0 },
    /* 15 */ { &CICharactor::State15_Enter, 0, 0, &CICharactor::State15_Leave,                  0x0000, 0x0000, 0xFFFE, 0 },
};

// 0xA592F0
void CICharactor::UpdateLoopMotion(int bStop)
{
    if (m_nUnknown514 >= 0)
    {
        SetAnimationOption(m_nUnknown514, 0);
        m_nUnknown514 = -1;
    }

    int& nLoopMotion = m_aStateSlot[STATE_STAND].nTimer;   // -1: none
    if (bStop)
    {
        if (nLoopMotion != -1)
        {
            m_pAnimation->FindDefaultAnimation(nLoopMotion, 200);
            nLoopMotion = -1;
        }
        return;
    }

    int nMotion = m_nActionDelayMs != 0 ? 6 : 0;
    if (nLoopMotion == nMotion)
        return;
    if (nLoopMotion != -1)
        SetAnimationOption(nLoopMotion, 200);
    nLoopMotion = nMotion;

    if (!GetRideObject())
    {
        void* pPlayed = (nMotion == 6) ? m_pAnimation->PlayDefaultAnimation(6, 0, 200, 0, 1.0f, 1.0f)
                                       : PlayAnimation(nMotion, 0, 200, 0, 1.0f, 1.0f);
        if (pPlayed)
            return;
    }
    nLoopMotion = 0;
    m_pAnimation->PlayDefaultAnimation(0, 0, 200, 0, 1.0f, 1.0f);
}

// ---- state 1 ----------------------------------------------------------------------------------------

// 0xA59CC0
void CICharactor::State1_Enter(int nPrevStates)
{
    if (nPrevStates & 0x10)
    {
        SetAnimationOption(63, 200);
        PlayAnimation(66, 0, 200, 0, 1.0f, 1.0f);
    }
    else
    {
        ResetAnimation();
        if (!m_pLodData)
            return;

        // Column 6 of the record: a replacement model, loaded when the setting asks for it or the
        // current model has no "default" animation 36. The model keeps its scale and transform.
        LString* pModelFile = m_pLodData->pModelFile28;
        if (pModelFile && (g_Game.m_settings.byLoginOption12E
                           || !m_pAnimation->HasAnimation(&g_aAnimationSetNames[ANIMSET_DEFAULT], 36, 1)))
        {
            Matrix44 mTransform = *static_cast<const Matrix44*>(GetCompoundObj()->GetTransform());
            LoadModelWithFallback(pModelFile, 1);
            SetScale(m_fScale);
            GetCompoundObj()->SetTransform(&mTransform);
        }
        PlayAnimation(36, 200, 0, 0, 1.0f, 1.0f);
        if (nPrevStates & 0x0C)
            PlayAnimation(4, 0, 200, 0, 1.0f, 1.0f);
        if (pModelFile)
            GetCompoundObj()->Update(1, 1, 0.0f);
    }
    g_pCGInterface->RefreshPlayerActionState(0);
}

// 0xA59E30
void CICharactor::State1_AnimEvent(int nZero, int nKind, INT_PTR /*nParam*/, INT_PTR /*nExtra*/)
{
    if (nZero)
        return;
    if (nKind == EVENT_HIT)
    {
        // Column 7 of the record: the skill effect played on the character.
        if (m_pLodData->pName2C)
        {
            CIDecoSkill* pDeco = CIDecoSkill::CreateObject();
            const SSkillEffectDef* pDef = g_GlobalEffectManager.FindSkillEffectDefByName(*m_pLodData->pName2C);
            pDeco->StartSkillAction(0, this, pDef, 0, 1, 0);
            AddAttachedEntity(pDeco);
        }
        // DEFFECT_FLASH: a white flash of the screen.
        if (m_pLodData->byDisplayEffect)
        {
            const D3DXVECTOR4 vColor(255.0f, 255.0f, 255.0f, 128.0f);
            g_pGameProcess->m_pWeather->StartColorFade(&vColor, 0.2f, 0.5f);
        }
    }
    else if (nKind == EVENT_END)
    {
        SpawnPendingHitEffects();
    }
}

// 0xA59400
void CICharactor::State1_Leave()
{
    SetAnimationOption(36, 200);
    SetAnimationOption(66, 200);
}

// ---- state 2: a skill cast --------------------------------------------------------------------------

// 0xA59FC0
void CICharactor::State2_Enter(int /*nPrevStates*/)
{
    m_movement.ClearMovementState();
    CIDecoSkill* pDeco = CastDeco(m_pCurrentStateSlot);

    STypeID type(m_pCharRecord->wTypeBits);
    if ((type.IsPlayer() || type.IsCos()) && pDeco->m_anAnimation[CIDecoSkill::PHASE_ACTION] < 0)
    {
        SetActionDelay(5000);
        UpdateLoopMotion(0);
    }

    if (CastSkillDef(pDeco)->byColumn02)
        return;

    // The weapon afterimages of the highest attached skill.
    ICompoundObj* pModel = GetCompoundObj();
    type = STypeID(m_pCharRecord->wTypeBits);
    if (type.IsPlayer() || type.IsTypeId_1_2_1_2() || type.IsTypeId_1_2_3_5())
    {
        int nShieldKey = pModel->FindResourceKeyByKind(kPartShield);
        if (nShieldKey != -1)
        {
            const SSkillAfterimage* pImage = HighestAfterimage(this);
            if (pImage)
                pModel->StartFirstAfterimage(nShieldKey, pImage->byKey,
                                             reinterpret_cast<DWORD_PTR>(pImage->pTexture), pImage->dwColor,
                                             pImage->dwBlend, 0);
        }
        int nWeaponKey = pModel->FindResourceKeyByKind(kPartWeapon);
        if (nWeaponKey != -1)
        {
            const SSkillAfterimage* pImage = HighestAfterimage(this);
            if (pImage)
                pModel->StartSecondAfterimage(nWeaponKey, pImage->byKey,
                                              reinterpret_cast<DWORD_PTR>(pImage->pTexture), pImage->dwColor,
                                              pImage->dwBlend, 0);
        }
    }
    else
    {
        const SSkillAfterimage* pImage = HighestAfterimage(this);
        if (pImage)
            pModel->StartFirstAfterimage(1, pImage->byKey, reinterpret_cast<DWORD_PTR>(pImage->pTexture),
                                         pImage->dwColor, pImage->dwBlend, 0);
    }
}

// 0xA59970
void CICharactor::State2_AnimEvent(int nZero, int nKind, INT_PTR nParam, INT_PTR /*nExtra*/)
{
    CIDecoSkill* pDeco = CastDeco(m_pCurrentStateSlot);
    if (!pDeco)
    {
        ClearState(STATE_CAST);
        return;
    }
    if (nZero)
        return;
    if (nKind == EVENT_HIT)
    {
        if ((DWORD)nParam == pDeco->m_dwAnimHandle)
            pDeco->ExecuteNextEffectGroup();
    }
    else if (nKind == EVENT_END && (DWORD)nParam == pDeco->m_dwAnimHandle)
    {
        if (pDeco->AdvanceSkillPhase() != 1)
            ClearState(STATE_CAST);
    }
}

// 0xA599D0
void CICharactor::State2_Leave()
{
    CIDecoSkill* pDeco = CastDeco(m_pCurrentStateSlot);
    m_pCurrentStateSlot->nParam = 0;
    if (pDeco)
        pDeco->AutoCancelSkillAction();
    GetCompoundObj()->ClearAllAfterimagePositions();
}

// ---- state 3 ----------------------------------------------------------------------------------------

// 0xA5A160
void CICharactor::State3_Enter(int nPrevStates)
{
    float fHeight = m_fModelHeight;
    if (nPrevStates & 0x40)
    {
        PlayAnimation(15, 0, 200, 0, 1.0f, 1.0f);
        m_blend22C.SetTarget(fHeight);
    }
    else if (nPrevStates & 0x10)
    {
        PlayAnimation(65, 0, 200, 0, 1.0f, 1.0f);
        m_blend22C.SetTarget(fHeight);
    }
    else
    {
        m_blend22C.Reset(fHeight, 1.0f);
    }
    TryEnterState(STATE_IDLE, 0);
}

// 0xA59430
void CICharactor::State3_Leave()
{
    ClearStatesByMask(0x300);
}

// ---- state 4 ----------------------------------------------------------------------------------------

// 0xA59F00
void CICharactor::State4_Enter(int /*nPrevStates*/)
{
    ResetAnimation();
    PlayAnimation(63, 0, 0, 0, 1.0f, 1.0f);
    float fHalfHeight = m_fModelHeight * 0.5f;
    PlayAnimation(62, 0, 0, 0, 1.0f, 1.0f);
    m_blend22C.SetTarget(fHalfHeight);
    // adwStat1DC[12] (+0x20C) of the record: ms until the character stands up again.
    AddTimer(TIMER_STATE_RESET, m_pCharRecord->adwStat1DC[12] + 500);
}

// 0xA59580
void CICharactor::State4_Update()
{
    if (!m_bMovementFrozen)
        m_movement.AdvanceMovement(g_fElapsedTime * 50.0f);
}

// 0xA595B0
void CICharactor::State4_Leave()
{
    SetAnimationOption(63, 0);
}

// ---- state 5: walk to the destination ---------------------------------------------------------------

// 0xA595C0: the speed is the distance to the destination (it is covered in one second).
void CICharactor::State5_Enter(int /*nPrevStates*/)
{
    NavPlace place = GetCurrentPlace();
    m_fUnknown444 = ComputeRegionDistanceXZ(&place, &m_movement.destPos.place, NULL);
}

// 0xA595F0
void CICharactor::State5_Update()
{
    if (!m_bMovementFrozen && !m_movement.AdvanceMovement(m_fUnknown444 * g_fElapsedTime))
        ClearState(STATE_WALK_TO);
}

// 0xA59630
void CICharactor::State5_Leave()
{
    m_fUnknown444 = 0.0f;
}

// ---- state 6 ----------------------------------------------------------------------------------------

// 0xA5A270
void CICharactor::State6_Enter(int nPrevStates)
{
    PlayAnimation(14, 200, 0, 0, 1.0f, 1.0f);
    float fHalfHeight = m_fModelHeight * 0.5f;
    if (!(nPrevStates & 0x08))
    {
        m_blend22C.Reset(fHalfHeight, 1.0f);
        return;
    }
    PlayAnimation(13, 0, 200, 0, 1.0f, 1.0f);
    m_blend22C.SetTarget(fHalfHeight);
}

// 0xA59440
void CICharactor::State6_Leave()
{
    SetAnimationOption(14, 200);
}

// ---- state 7: an idle emote -------------------------------------------------------------------------

// 0xA59460: one of the motions 122 / 61 / 81 at random (122 again when the chosen one is missing).
void CICharactor::State7_Enter(int /*nPrevStates*/)
{
    SStateHandlerSlot* pSlot = m_pCurrentStateSlot;
    pSlot->dwData0C = 0;
    switch (rand() % 3)
    {
    case 1:  pSlot->nParam = 61;  break;
    case 2:  pSlot->nParam = 81;  break;
    default: pSlot->nParam = 122; break;
    }
    if (m_pAnimation->PlayDefaultAnimation((int)pSlot->nParam, 400, 400, 0, 1.0f, 1.0f))
        return;
    if (pSlot->nParam == 122)
    {
        ClearState(STATE_EMOTE);
        return;
    }
    pSlot->nParam = 122;
    if (!m_pAnimation->PlayDefaultAnimation((int)pSlot->nParam, 400, 400, 0, 1.0f, 1.0f))
        ClearState(STATE_EMOTE);
}

// 0xA59540
void CICharactor::State7_AnimEvent(int /*nZero*/, int nKind, INT_PTR /*nParam*/, INT_PTR /*nExtra*/)
{
    if (nKind == EVENT_END)
    {
        m_pCurrentStateSlot->dwData0C = 200;
        ClearState(STATE_EMOTE);
    }
}

// 0xA59560
void CICharactor::State7_Leave()
{
    SetAnimationOption((int)m_pCurrentStateSlot->nParam, m_pCurrentStateSlot->dwData0C);
}

// ---- state 8: standing ------------------------------------------------------------------------------

// 0xA59640
void CICharactor::State8_Enter(int /*nPrevStates*/)
{
    UpdateLoopMotion(0);
}

// 0xA59660
void CICharactor::State8_Leave()
{
    UpdateLoopMotion(1);
    TryEnterState(STATE_MOVE, 0);
}

// ---- state 9: moving --------------------------------------------------------------------------------

// 0xA59680: run (motion 7) or walk (motion 1), sped up with the movement (at most 1.3).
void CICharactor::State9_Enter(int /*nPrevStates*/)
{
    float fSpeed = m_movement.fSpeedScale <= 1.3f ? m_movement.fSpeedScale : 1.3f;
    if (m_movement.bRun)
    {
        m_pCurrentStateSlot->nParam = 1;
        PlayAnimation(7, 100, 200, 1, fSpeed, 1.0f);
    }
    else
    {
        m_pCurrentStateSlot->nParam = 0;
        PlayAnimation(1, 200, 200, 1, fSpeed, 1.0f);
    }
    m_movement.SetPendingAction(1);
}

// 0xA59710: turn towards the movement heading (faster for larger turns), then walk on.
void CICharactor::State9_Update()
{
    float fStep = m_movement.afSpeed[m_movement.bRun] * m_movement.fSpeedScale * g_fElapsedTime;
    m_fAnimUpdateParam = fStep;

    float fTurn = WrapAngleDelta(m_movement.GetOwnerHeading() - m_fYaw);
    if (fTurn != 0.0f)
    {
        float fYaw = m_fYaw;
        float fMaxTurn = (sqrtf(fabsf(fTurn) / kPi * 4.0f) + 1.0f) * kPi * g_fElapsedTime;
        float fNewYaw;
        if (fTurn <= 0.0f)
            fNewYaw = (fMaxTurn < -fTurn) ? fYaw - fMaxTurn : fTurn + fYaw;
        else
            fNewYaw = (fMaxTurn < fTurn) ? fMaxTurn + fYaw : fTurn + fYaw;
        SetAngle(WrapAngle(fNewYaw));
    }

    if (!m_bMovementFrozen && !m_movement.AdvanceMovement(fStep))
        ClearState(STATE_MOVE);
}

// 0xA5A3F0: a footprint decal of the stepping foot on sand or snow.
void CICharactor::State9_AnimEvent(int /*nZero*/, int nKind, INT_PTR /*nParam*/, INT_PTR nExtra)
{
    if (nKind != EVENT_STEP || m_byVisibilityMode == 4)
        return;
    SNavCellView* pCell = AsNavCell(m_dwUnknown74);
    if (!pCell)
        return;

    WORD wGround = HIWORD(pCell->vfptr->GetGroundInfo(pCell, &m_vLocalPos));
    const LString* pTexture;
    if (wGround == kGroundSand)
    {
        pTexture = &s_strSand;
    }
    else if (wGround == kGroundSnow)
    {
        pTexture = &s_strSnow;
    }
    else
    {
        return;
    }

    // The toe of the stepping foot, turned with the model, at the character's world position.
    const SAnimationEventKey* pEvent = reinterpret_cast<const SAnimationEventKey*>(nExtra);
    ICompoundObj* pModel = GetCompoundObj();
    const Matrix44* pToe = static_cast<const Matrix44*>(
        pModel->FindNodeTransform(pEvent->nFoot ? s_strRightToe : s_strLeftToe));
    const Matrix44* pModelTransform = static_cast<const Matrix44*>(pModel->GetTransform());
    Vector3 vToe = { pToe->_41, pToe->_42, pToe->_43 };
    Vector3 vOffset;
    Vector3::TransformNormal(&vOffset, &vToe, pModelTransform);
    D3DXVECTOR3 vPosition(vOffset.x + m_vWorldPos.x, vOffset.y + m_vWorldPos.y, vOffset.z + m_vWorldPos.z);

    SDecalObj2* pDecal;
    if (!pEvent->nFoot)
    {
        pDecal = g_World.CreateProjectedShadow(pTexture, kFootstepLifeMs, &vPosition, kFootstepWidth,
                                               kFootstepHeight, (float)(m_fYaw + kFootstepYawSkew),
                                               0xFFFFFFFF, 0);
    }
    else
    {
        pDecal = g_World.CreateProjectedShadow(pTexture, kFootstepLifeMs, &vPosition, kFootstepWidth,
                                               kFootstepHeight, (float)(m_fYaw - kFootstepYawSkew),
                                               0xFFFFFFFF, 0);
        pDecal->MirrorU();
    }
    pDecal->bLit = TRUE;   // no null check (exact)
}

// 0xA5A6B0: stop the motion, stand, and leave a footprint of both feet for a player.
void CICharactor::State9_Leave()
{
    SetAnimationOption((int)m_pCurrentStateSlot->nParam ? 7 : 1, 200);
    TryEnterState(STATE_IDLE, 0);
    if (m_pCharRecord && STypeID(m_pCharRecord->wTypeBits).IsPlayer())
    {
        SAnimationEventKey key;
        key.nFoot = 0;
        State9_AnimEvent(0, EVENT_STEP, 0, reinterpret_cast<INT_PTR>(&key));
        key.nFoot = 1;
        State9_AnimEvent(0, EVENT_STEP, 0, reinterpret_cast<INT_PTR>(&key));
    }
    m_movement.ClearPendingAction();
}

// ---- state 10 ---------------------------------------------------------------------------------------

// 0xA59A00
void CICharactor::State10_Enter(int /*nPrevStates*/)
{
    m_pCurrentStateSlot->dwData0C = 0;
    m_pCurrentStateSlot->nParam = reinterpret_cast<INT_PTR>(PlayAnimation(38, 200, 200, 0, 1.0f, 1.0f));
    if (!m_pCurrentStateSlot->nParam)
        ClearState(STATE_10);
}

// 0xA59A60
void CICharactor::State10_AnimEvent(int /*nZero*/, int nKind, INT_PTR nParam, INT_PTR /*nExtra*/)
{
    if (nKind == EVENT_STEP)
    {
        m_pCurrentStateSlot->dwData0C = 1;
        ClearState(STATE_10);
    }
    else if (nKind == EVENT_END && nParam == m_pCurrentStateSlot->nParam)
    {
        ClearState(STATE_10);
    }
}

// 0xA59AA0
void CICharactor::State10_Leave()
{
    if (m_pCurrentStateSlot->dwData0C != 1)
        SetAnimationOption(38, 200);
}

// ---- state 11 ---------------------------------------------------------------------------------------

// 0xA59B10
void CICharactor::State11_Enter(int nPrevStates)
{
    if (nPrevStates & 0x10)
    {
        m_pCurrentStateSlot->nParam = reinterpret_cast<INT_PTR>(PlayAnimation(64, 0, 200, 0, 1.0f, 1.0f));
        m_aStateSlot[STATE_STAND].nTimer = 64;   // the loop motion (UpdateLoopMotion)
    }
    else
    {
        m_pCurrentStateSlot->nParam = reinterpret_cast<INT_PTR>(PlayAnimation(3, 0, 200, 0, 1.0f, 1.0f));
    }
}

// 0xA59B70
void CICharactor::State11_AnimEvent(int /*nZero*/, int /*nKind*/, INT_PTR nParam, INT_PTR /*nExtra*/)
{
    if (nParam == m_pCurrentStateSlot->nParam)
        ClearState(STATE_11);
}

// 0xA59B90 (empty)
void CICharactor::State11_Leave()
{
}

// ---- state 12: riding -------------------------------------------------------------------------------

// 0xA59BA0 (empty)
void CICharactor::State12_Enter(int /*nPrevStates*/)
{
}

// 0xA59BB0 (empty)
void CICharactor::State12_Leave()
{
}

// ---- state 13 ---------------------------------------------------------------------------------------

// 0xA59BC0: motion 50 + the entry parameter; the attachments are hidden by rule 0x2000 meanwhile.
void CICharactor::State13_Enter(int /*nPrevStates*/)
{
    int nMotion = (int)m_pCurrentStateSlot->nParam;
    if (PlayAnimation(nMotion + 50, 200, 200, 0, 1.0f, 1.0f))
        ApplyActionFlagRule(3, 1, 0, NULL, 0, 0x2000, nMotion);
    else
        ClearState(STATE_13);
}

// 0xA59C30
void CICharactor::State13_AnimEvent(int /*nZero*/, int /*nKind*/, INT_PTR /*nParam*/, INT_PTR /*nExtra*/)
{
    ClearState(STATE_13);
}

// 0xA59C40
void CICharactor::State13_Leave()
{
    int nMotion = (int)m_pCurrentStateSlot->nParam;
    SetAnimationOption(nMotion + 50, 200);
    ApplyActionFlagRule(3, 2, 0, NULL, 0, 0x2000, nMotion);
}

// ---- state 14 ---------------------------------------------------------------------------------------

// 0xA59AC0
void CICharactor::State14_Enter(int /*nPrevStates*/)
{
    PlayAnimation(67, 200, 200, 0, 1.0f, 1.0f);
}

// 0xA59AF0
void CICharactor::State14_Leave()
{
    SetAnimationOption(67, 200);
}

// ---- state 15: stall --------------------------------------------------------------------------------

// 0xA5A330
void CICharactor::State15_Enter(int /*nPrevStates*/)
{
    PlayAnimation(80, 200, 200, 0, 1.0f, 1.0f);
    ApplyActionFlagRule(3, 1, 0, NULL, 0, 0x8000, 0);
    m_blend22C.Reset(m_fModelHeight, 1.0f);
}

// 0xA59C90
void CICharactor::State15_Leave()
{
    SetAnimationOption(80, 200);
    ApplyActionFlagRule(3, 2, 0, NULL, 0, 0x8000, 0);
}
