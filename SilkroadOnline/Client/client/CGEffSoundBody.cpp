#include "CGEffSoundBody.h"
#include "CIFConsole.h"   // ConsolePrintf (0x541DB0)
#include "CCObjCharacter.h"               // the character model (m_pAnimation)
#include "TextUtil.h"                    // LowercaseMultibyteString (0x8C16B0)
#include "SGWndRuntimeClass.h"
#include "CGame.h"                              // g_Game: Media.pk2, the media path, the console; CMD_ADVANCE_MUSIC
#include "CGFXMainFrame.h"                      // g_pMainFrame: the camera focus (the listener)
#include "CControler.h"                         // g_pControler: the event queue
#include "CICharactor.h"                        // g_CICharactorRuntimeClass, GetActiveEffectId, m_byVisibilityMode
#include "CIItem.h"                             // IsRareDrop
#include "CPrimSound.h"                         // IPrimSound
#include "IResourceMgr.h"                       // CreateSoundInterface / DestroySoundInterface
#include "CGlobalObj.h"                        // g_GlobalObj (0x01112FB0): the render context
#include "SPrimSoundDesc.h"
#include "CGInterface.h"
#include "CStreamingMusicPlayer.h"              // PlayStreamingMusic / StopStreamingMusic / SetStreamingMusicVolume
#include "SNavCellView.h"                       // the ground under a character (footsteps)
#include "Data/CSkillData.h"                   // SSkillRecord: the skill code names of the cues
#include "TypeID.h"                             // STypeID: the item classifiers
#include "Data/CCharacterData.h"                // SCharacterRecord
#include "Data/RefShopLookups.h"                // g_GlobalDataManager: the character / skill / item records
#include "StringConvert.h"                      // MultiToLWString
#include "client.h"                             // g_bDevMode, g_bDebugMode
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "BSLib/Util/StringCheck.h"             // CStringLineReader, CStringProcess, STRING_SEPARATORS
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "EngineCommon/MemPoolManager.h"        // MemCacheAlloc
#include <new>                                  // placement new
#include <stdio.h>                              // sprintf_s, swprintf_s
#include <stdlib.h>                             // atol, rand, free
#include <string.h>                             // _strlwr_s, _strupr_s
#define STRSAFE_NO_DEPRECATE
#include <strsafe.h>                            // StringCchCatA

// 0x0110AB04 (registered at 0xD77FC0): "CGEffSoundBody", sizeof 0x170, base CGObj.
SGWndRuntimeClass g_CGEffSoundBodyRuntimeClass("CGEffSoundBody", CGEffSoundBody::CreateObject,
                                               CGEffSoundBody::DestroyObject, &g_CGObjRuntimeClass,
                                               sizeof(CGEffSoundBody), 0);

CGEffSoundBody* g_pSoundBody = NULL;   // 0x0110AAD8

LHashMap<LString, SEnvironmentSoundSet*>::Type CGEffSoundBody::s_environmentSets;   // 0x0110AADC

// 0x00EC6660 (handlers filled in by 0xD779E0). The entries whose handler in the original is a 5-byte
// jump to another handler name the target directly; the eight "mov eax, 1 / retn 0Ch" stubs
// (0xA635C0..0xA63630) are PlayNoSound.
const SSoundDispatchEntry CGEffSoundBody::s_dispatchTable[CGEffSoundBody::DISPATCH_ENTRY_COUNT] =
{
    { L"snd_hyan",        0x00, &CGEffSoundBody::PlayGenericUiActionSound2,    4, 0 },   // 0xA72780
    { L"snd_dropitem",    0x01, &CGEffSoundBody::PlayItemCategoryActionSound,  5, 0 },   // 0xA72880
    { L"snd_levup",       0x02, &CGEffSoundBody::PlayChineseUiActionSound,     1, 0 },   // 0xA72580
    { L"snd_cos_summon",  0x03, &CGEffSoundBody::PlayGenericUiActionSound,     1, 0 },   // 0xA72680
    { L"snd_walk1",       0x04, &CGEffSoundBody::PlayFootstepSound,            2, 0 },   // 0xA6FFC0
    { L"snd_walk2",       0x05, &CGEffSoundBody::PlayFootstepSound,            2, 0 },   // 0xA70230 -> 0xA6FFC0
    { L"snd_walk3",       0x06, &CGEffSoundBody::PlayFootstepSound,            2, 0 },   // 0xA70240
    { L"snd_run1",        0x07, &CGEffSoundBody::PlayFootstepSound,            2, 0 },   // 0xA70250
    { L"snd_run2",        0x08, &CGEffSoundBody::PlayFootstepSound,            2, 0 },   // 0xA70260
    { L"snd_run3",        0x09, &CGEffSoundBody::PlayFootstepSound,            2, 0 },   // 0xA70270
    { L"snd_blocking",    0x0A, &CGEffSoundBody::PlayBlockSound,               4, 0 },   // 0xA70280
    { L"snd_cridmg",      0x0B, &CGEffSoundBody::PlayCriticalDamageSound,      4, 0 },   // 0xA70410
    { L"snd_cridmg_obj",  0x0C, &CGEffSoundBody::PlayObjectDamageSound,        4, 0 },   // 0xA74890 -> 0xA70CF0
    { L"snd_death",       0x0D, &CGEffSoundBody::PlayDeathSound,               4, 0 },   // 0xA70740
    { L"snd_death1",      0x0E, &CGEffSoundBody::PlayDeathSound,               4, 0 },   // 0xA708D0 -> 0xA70740
    { L"snd_death2",      0x0F, &CGEffSoundBody::PlayDeathSound,               4, 0 },   // 0xA708E0
    { L"snd_dmg",         0x10, &CGEffSoundBody::PlayDamageSound,              4, 0 },   // 0xA708F0
    { L"snd_dmg_obj",     0x11, &CGEffSoundBody::PlayObjectDamageSound,        4, 0 },   // 0xA70CF0
    { L"snd_ddmg",        0x12, &CGEffSoundBody::PlayDoubleDamageSound,        4, 0 },   // 0xA70F30
    { L"snd_down",        0x13, &CGEffSoundBody::PlayNoSound,                  4, 0 },   // 0xA635C0
    { L"snd_equip",       0x14, &CGEffSoundBody::PlayItemActionSound,          4, 0 },   // 0xA6FB60
    { L"snd_drop",        0x15, &CGEffSoundBody::PlayItemActionSound2,         4, 0 },   // 0xA6FC90
    { L"snd_dropfly",     0x16, &CGEffSoundBody::PlayGenericItemActionSound,   4, 0 },   // 0xA6FDC0
    { L"snd_pickup",      0x17, &CGEffSoundBody::PlayGenericItemActionSound2,  4, 0 },   // 0xA6FEC0
    { L"snd_help",        0x18, &CGEffSoundBody::PlayNoSound,                  4, 0 },   // 0xA635D0
    { L"snd_hwancridmg",  0x19, &CGEffSoundBody::PlayNoSound,                  4, 0 },   // 0xA635E0
    { L"snd_hwandmg",     0x1A, &CGEffSoundBody::PlayNoSound,                  4, 0 },   // 0xA635F0
    { L"snd_hwanswing",   0x1B, &CGEffSoundBody::PlayNoSound,                  4, 0 },   // 0xA63600
    { L"snd_stand",       0x1C, &CGEffSoundBody::PlayStandSound,               4, 0 },   // 0xA71350
    { L"snd_stand1",      0x1D, &CGEffSoundBody::PlayStandSound,               4, 0 },   // 0xA714D0 -> 0xA71350
    { L"snd_stand2",      0x1E, &CGEffSoundBody::PlayStandSound,               4, 0 },   // 0xA714E0
    { L"snd_stand3",      0x1F, &CGEffSoundBody::PlayStandSound,               4, 0 },   // 0xA714F0
    { L"snd_stand4",      0x20, &CGEffSoundBody::PlayStandSound,               4, 0 },   // 0xA71500
    { L"snd_swing1",      0x21, &CGEffSoundBody::PlaySwingSound,               4, 0 },   // 0xA71510
    { L"snd_swing2",      0x22, &CGEffSoundBody::PlaySwingSound,               4, 0 },   // 0xA718A0 -> 0xA71510
    { L"snd_swing3",      0x23, &CGEffSoundBody::PlaySwingSound,               4, 0 },   // 0xA718B0
    { L"snd_swing4",      0x24, &CGEffSoundBody::PlaySwingSound,               4, 0 },   // 0xA718C0
    { L"snd_swing_s1",    0x25, &CGEffSoundBody::PlaySkillSwingSound,          4, 0 },   // 0xA718D0
    { L"snd_swing_s2",    0x26, &CGEffSoundBody::PlaySkillSwingSound,          4, 0 },   // 0xA71BE0 -> 0xA718D0
    { L"snd_swing_s3",    0x27, &CGEffSoundBody::PlaySkillSwingSound,          4, 0 },   // 0xA71BF0
    { L"snd_swing_s4",    0x28, &CGEffSoundBody::PlaySkillSwingSound,          4, 0 },   // 0xA71C00
    { L"snd_activate",    0x2A, &CGEffSoundBody::PlayActivateSound,            4, 0 },   // 0xA71C10
    { L"snd_deactivate",  0x2B, &CGEffSoundBody::PlayNoSound,                  4, 0 },   // 0xA63620
    { L"snd_throw",       0x29, &CGEffSoundBody::PlayNoSound,                  4, 0 },   // 0xA63610
    { L"voc_avoid",       0x2C, &CGEffSoundBody::PlayAvoidVoice,               4, 0 },   // 0xA71DA0
    { L"voc_death",       0x2D, &CGEffSoundBody::PlayDeathVoice,               4, 0 },   // 0xA71F30
    { L"voc_emo",         0x2E, &CGEffSoundBody::PlayNoSound,                  4, 0 },   // 0xA63630
    { L"voc_moan",        0x2F, &CGEffSoundBody::PlayMoanVoice,                4, 0 },   // 0xA720B0
    { L"voc_shout1",      0x30, &CGEffSoundBody::PlayShoutVoice,               4, 0 },   // 0xA72260
    { L"voc_shout2",      0x31, &CGEffSoundBody::PlayShoutVoice,               4, 0 },   // 0xA72570 -> 0xA72260
    { L"snd_struct1",     0x32, &CGEffSoundBody::PlaySwingSound,               4, 0 },   // 0xA748A0 -> 0xA71510
    { L"snd_struct2",     0x33, &CGEffSoundBody::PlaySwingSound,               4, 0 },   // 0xA748B0 -> 0xA71510
};

// The render context (0x01112FB0): its resource manager (the inlined accessor 0xBBDA50) creates and
// destroys the sound primitives; the effect-sound volume is published in it (inlined setter 0xBBDB30).

namespace
{
    const char  kGEffSoundFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\GEffSound.cpp";
    const DWORD kDevMessageColor = 0xFF9AFFD0;
    const int   kDevMessageChannel = 255;
    // A developer's name in Hangul + the file / cue (dev-mode messages): 0x00DE6478 / 0x00DE6494.
    const wchar_t kMissingFileFormat[] = L"\xB3D9\xD604\xAD70(File:%s)";
    const wchar_t kMissingCueFormat[]  = L"\xB3D9\xD604\xAD70(%s)";
    // The variant tags of effectenvsnd.txt "<2>" lines (CP949): day, night (0x00DE66F8 / 0x00DE66F4).
    const char kDayTag[]   = "\xB3\xB7";
    const char kNightTag[] = "\xB9\xE3";
    // The squared distance from the camera focus beyond which a positioned cue is not played (600).
    const float kMaxCueDistanceSq = 360000.0f;

    IResourceMgr* GetResourceManager()
    {
        return g_GlobalObj.m_pResourceMgr;   // 0xBBDA50
    }

    // 0xA63580 (index InvokeVirtualSlotSeven): the CSoundCache::ForEach visitor of SetMasterVolume.
    void SetCachedSoundAttenuation(IPrimSound* pSound, LONG lVolume)
    {
        pSound->SetAttenuation(lVolume);
    }

    // The inline tag test of LoadSoundTables (CompareStringA, case and kana type ignored).
    bool IsTag(const LString& strToken, const char* pszTag)
    {
        return CompareStringA(LOCALE_USER_DEFAULT, NORM_IGNORECASE | NORM_IGNOREKANATYPE, strToken.c_str(),
                              lstrlenA(strToken.c_str()), pszTag, lstrlenA(pszTag)) == CSTR_EQUAL;
    }

    // _strlwr_s / _strupr_s on the token's own buffer, as the original does.
    void LowerInPlace(LString& str)
    {
        _strlwr_s(const_cast<char*>(str.c_str()), str.size() + 1);
    }
    void UpperInPlace(LString& str)
    {
        _strupr_s(const_cast<char*>(str.c_str()), str.size() + 1);
    }

    // Read a whole file of Media.pk2 into a 0-terminated buffer (operator new; freed with free).
    char* ReadMediaFile(const char* pszPath, DWORD* pdwSize)
    {
        IFileManager* pFM = g_Game.m_pMediaFM;   // 0x4F9C70
        HANDLE hFile = pFM->Open(pszPath, GENERIC_READ, 0);
        if ( hFile == INVALID_HANDLE_VALUE )
            return NULL;
        DWORD dwSize = pFM->GetFileSize(hFile, NULL);
        char* pszText = static_cast<char*>(operator new(dwSize + 1));
        pszText[dwSize] = 0;
        DWORD dwRead;
        pFM->Read(hFile, pszText, dwSize, &dwRead);
        pFM->Close(hFile);
        *pdwSize = dwSize;
        return pszText;
    }

    // 0xA63660 (index InitBufferDesc): the queued command message (wParam, time and point are not set).
    MSG* InitAdvanceMusicMessage(MSG* pMsg, LONG lGeneration)
    {
        pMsg->hwnd = NULL;
        pMsg->message = CGame::CMD_ADVANCE_MUSIC;
        pMsg->lParam = lGeneration;
        return pMsg;
    }

    // --- the character cues ---------------------------------------------------------------------------

    // CICharactor::m_byVisibilityMode 1: the hwan (berserk) mode.
    const BYTE  kBodyModeHwan = 1;
    // CICharactor::m_byUnknown441 bit: the last hit was a critical one.
    const BYTE  kHitFlagCritical = 0x02;
    // The visual equipment slot of the weapon (CCObjCharacter).
    const DWORD kEquipVisualWeapon = 6;

    // 0x00EC6608: the ground kinds of the footstep cues (the high word of SNavCellView::GetGroundInfo).
    const wchar_t* const s_apszGroundKinds[] =
    {
        L"DIRT", L"SAND", L"ASHFIELD", L"STONE", L"METAL", L"WOOD", L"MUD", L"WATER", L"DEEPWATER",
        L"SNOW", L"GRASS", L"LONGGRASS", L"FOREST", L"CLOUD"
    };

    // The ref record of the character (0x93F630), its type word decides the PLAYER cues.
    const SCharacterRecord* GetCharacterRecord(const CICharactor* pCharacter)
    {
        return g_GlobalDataManager.GetCharacterData(pCharacter->m_dwRefObjId);
    }

    // The inline test of the handlers: a player character (bionic, TypeID1 1, TypeID2 1).
    bool IsPlayerRecord(const SObjectDefinition* pRecord)
    {
        return pRecord->Bionic() && pRecord->GetTID1() == 1 && pRecord->GetTID2() == 1;
    }

    // The navigation cell under the character (CIObject +0x74, a pointer kept as a DWORD).
    SNavCellView* GetNavCell(const CICharactor* pCharacter)
    {
        return reinterpret_cast<SNavCellView*>(pCharacter->m_dwUnknown74);
    }

    // The exact position of an object as a cue position.
    Vector3 GetCuePosition(const CIGIDObject* pObject)
    {
        Vector3 vPosition;
        vPosition.x = pObject->m_vWorldPos.x;
        vPosition.y = pObject->m_vWorldPos.y;
        vPosition.z = pObject->m_vWorldPos.z;
        return vPosition;
    }

    // 0xA63560 (index GetTableByFlag, usercall: the character in eax): the hit kind of the block / moan
    // cues.
    const wchar_t* GetHitKindName(const CICharactor* pCharacter)
    {
        return (pCharacter->m_byUnknown441 & kHitFlagCritical) ? L"CRITYCAL" : L"NORMAL";
    }

    // 0xA65180 (index GetItemNameByRefId, usercall: the skill id in eax): the code name of the original
    // skill of dwSkillId (following Basic_Original): its Basic_Group with bGroup, else its Basic_Code;
    // "-" for no skill.
    const wchar_t* GetSkillCueName(DWORD dwSkillId, BOOL bGroup)
    {
        while ( dwSkillId && (int)dwSkillId >= 0 )
        {
            const SSkillRecord* pSkill = g_GlobalDataManager.GetSkillData(dwSkillId);
            if ( !pSkill )
                break;
            if ( !pSkill->dwBasicOriginal )
                return bGroup ? pSkill->strBasicGroup.c_str() : pSkill->strBasicCode.c_str();
            dwSkillId = pSkill->dwBasicOriginal;
        }
        return L"-";
    }

    // 0xA648D0 (index GetObjectWeaponCategoryName, usercall: the character in eax): the cue category
    // of the character's weapon; "PUNCH" without one.
    const wchar_t* GetWeaponCategoryName(const CICharactor* pCharacter)
    {
        const SItemRecord* pWeapon = static_cast<const CCObjCharacter*>(pCharacter->m_pAnimation)
                                         ->GetEquippedItemData(kEquipVisualWeapon);
        if ( !pWeapon )
            return L"PUNCH";
        return GetEquipCategoryName(pWeapon->wTypeBits);
    }
}

// 0xA64560
const wchar_t* GetEquipCategoryName(WORD wTypeId)
{
    STypeID typeId(wTypeId);
    // (The original tests the shield twice: inline here and again through 0x56FAB0 below.)
    if ( typeId.IsShield() )
        return L"SHIELD";

    if ( typeId.IsArmor() )
    {
        if ( typeId.GetTID3() == 1 || typeId.GetTID3() == 9 )   // the garments
        {
            switch ( typeId.GetTID4() )
            {
            case 1: return L"CAP";
            case 2:
            case 4:
            case 5: return L"GLOVES";
            case 3: return L"ROBE";
            case 6: return L"SHOES";
            }
            return L"";
        }
        switch ( typeId.GetTID4() )
        {
        case 1: return L"HELM";
        case 2: return L"PAULDRONS";
        case 3: return L"BREASTPLATE";
        case 4: return L"CUISSE";
        case 5: return L"GAUNTLET";
        case 6: return L"GREAVE";
        }
        return L"";
    }

    if ( typeId.IsItem() && typeId.GetTID2() == 1 && typeId.GetTID3() == 6 )   // a weapon
    {
        switch ( typeId.GetTID4() )
        {
        case 2:
        case 7:  return L"SWORD";
        case 3:  return L"BLADE";
        case 4:  return L"SPEAR";
        case 5:  return L"TBLADE";
        case 6:  return L"BOW";
        case 8:  return L"TSWORD";
        case 9:  return L"DUELAXE";
        case 10:
        case 15: return L"WAND";
        case 11: return L"STAFF";
        case 12: return L"CROSSBOW";
        case 13: return L"DAGGER";
        case 14: return L"HARP";
        case 16: return L"HAMMER";
        }
        return L"";
    }

    if ( typeId.IsAccessory() )
    {
        switch ( typeId.GetTID4() )
        {
        case 1: return L"EARRING";
        case 2: return L"NECKLACE";
        case 3: return L"RING";
        }
        return L"";
    }
    if ( typeId.IsTypeId_3_3_1_1() || typeId.IsTypeId_3_3_1_2() || typeId.IsTypeId_3_3_1_3() )
        return L"POTION";
    if ( typeId.IsTypeId_3_3_4() && (typeId.GetTID4() == 1 || typeId.GetTID4() == 2) )
        return L"QUIVER";
    if ( typeId.IsTypeId_3_3_3() )
        return L"SCROLL";
    if ( typeId.IsGold() )
        return L"GOLD";
    if ( typeId.IsJobSuit() )
    {
        if ( typeId.IsHunterSuit() )
            return L"HUNTER";
        if ( typeId.IsTraderSuit() )
            return L"TRADER";
        if ( typeId.IsThiefSuit() )
            return L"THIEF";
    }
    return L"";
}

// 0xA76A70
CGEffSoundBody* CGEffSoundBody::CreateObject()
{
    void* pBlock = MemCacheAlloc(sizeof(CGEffSoundBody));
    if ( !pBlock )
        return NULL;
    return new (pBlock) CGEffSoundBody();
}

// 0xA63520
void CGEffSoundBody::DestroyObject(CGEffSoundBody* pObject)
{
    if ( pObject )
        delete pObject;   // scalar deleting destructor (slot 2), flags 1
}

// 0xA76540
CGEffSoundBody::CGEffSoundBody()   // : CGEffSound(), the maps, m_soundCache, m_activeSounds, the strings, the playlists
{
    g_pSoundBody = this;
    m_soundCache.m_pfnLoad = &CGEffSoundBody::LoadCachedSound;
    m_soundCache.m_pfnRelease = &CGEffSoundBody::ReleaseCachedSound;
    m_soundCache.m_pOwner = this;
    m_pEnvironment = NULL;
    m_nRequestedVariant = 0;
    m_pszArea = NULL;
    m_lMasterVolume = 0;
    m_lEnvironmentVolume = 0;
    m_lMusicVolume = 0;
    AddTimer(TIMER_UPDATE_SOUNDS, 2000);
    for ( int i = 0; i < DISPATCH_ENTRY_COUNT; ++i )
        m_dispatchEntries[LWString(s_dispatchTable[i].pszName)] = &s_dispatchTable[i];
    m_strMusicPath.clear();
    m_nMusicRepeatLeft = 0;
    m_nPriority = (UINT)-1;
    m_bPriorityMode = FALSE;
    m_priorityPlaylists[0].clear();   // as the original (the playlists start empty)
    m_priorityPlaylists[2].clear();
    m_nPlaylistIndex = 0;
    m_lMusicRequest = 0;
}

// 0xA768D0
CGEffSoundBody::~CGEffSoundBody()
{
    CGEffSoundBody::ClearSoundTables();
    g_pSoundBody = NULL;
}

// slot 0 0xA76870
void* CGEffSoundBody::GetClassMetadataAddress()
{
    return &g_CGEffSoundBodyRuntimeClass;
}

// slot 1 0xA76890
INT_PTR CGEffSoundBody::GetClassMetadataValue()
{
    return (INT_PTR)g_CGEffSoundBodyRuntimeClass.pParent;
}

// slot 5 0xA73120
void CGEffSoundBody::OnTimer(DWORD dwTimerId)
{
    if ( dwTimerId != TIMER_UPDATE_SOUNDS )
        return;

    for ( LList<IPrimSound*>::Type::iterator it = m_activeSounds.begin(); it != m_activeSounds.end(); )
    {
        IPrimSound* pSound = *it;
        if ( pSound->IsPlaying() )
        {
            ++it;
            continue;
        }
        m_soundCache.Release(*pSound->GetName());
        it = m_activeSounds.erase(it);
    }

    if ( m_lEnvironmentVolume == VOLUME_MUTE || !m_pEnvironment )
        return;
    LVector<SEnvironmentSound>::Type& sounds = m_pEnvironment->variants[m_nLoadedVariant];
    for ( LVector<SEnvironmentSound>::Type::iterator it = sounds.begin(); it != sounds.end(); ++it )
    {
        SEnvironmentSound& sound = *it;
        if ( !sound.nMinInterval )
            continue;   // looping, started when the area was entered
        if ( (DWORD)sound.nCountdown > 2 )
        {
            sound.nCountdown -= 2;
            continue;
        }
        sound.pSound->SetAttenuation(m_lEnvironmentVolume);
        sound.pSound->Play(0, 0, 0, NULL);
        sound.nCountdown = sound.nMinInterval + rand() % (DWORD)(sound.nMaxInterval - sound.nMinInterval);
    }
}

// slot 7 0xA75D80
int CGEffSoundBody::ClearSoundTables()
{
    StopMusic();   // slot 19

    for ( LHashMap<LWString, SEffectSoundDef*>::Type::iterator it = m_effectSoundDefs.begin();
          it != m_effectSoundDefs.end(); ++it )
    {
        SEffectSoundDef* pDef = it->second;
        for ( LVector<SSoundVariant*>::Type::iterator itVariant = pDef->variants.begin();
              itVariant != pDef->variants.end(); ++itVariant )
        {
            if ( *itVariant )
                delete *itVariant;
        }
        delete pDef;
    }
    m_effectSoundDefs.clear();

    // The playing one-shot sounds give their cache references back, then every parked sound goes.
    for ( LList<IPrimSound*>::Type::iterator it = m_activeSounds.begin(); it != m_activeSounds.end(); )
    {
        m_soundCache.Release(*(*it)->GetName());
        it = m_activeSounds.erase(it);
    }
    m_soundCache.PurgeIdle();

    ReleaseEnvironmentSounds();   // slot 28
    for ( LHashMap<LString, SEnvironmentSoundSet*>::Type::iterator it = s_environmentSets.begin();
          it != s_environmentSets.end(); ++it )
    {
        if ( it->second )
            delete it->second;
    }
    s_environmentSets.clear();
    return 1;
}

// slot 8 0xA75020. Every line of effectsound.txt is "<a> <b> <c> <d> <e> <f> <interval> <folder> <file>
// <volume>": the cue key "a:b:c:d:e:f" (b lower case, c upper case) gets the variant
// prim\snd\<folder><file>. effectenvsnd.txt has the area blocks "<1> <area>" + a line "music" repeat,
// "<2> day|night" and the ambient sounds "<3> "file" min~max".
int CGEffSoundBody::LoadSoundTables()
{
    ClearSoundTables();   // slot 7

    char szPath[512];
    sprintf_s(szPath, sizeof(szPath), "%stextdata\\effectsound.txt", g_Game.m_settings.strMediaPath.c_str());
    DWORD dwSize;
    char* pszText = ReadMediaFile(szPath, &dwSize);
    if ( !pszText )
        return 0;

    CStringLineReader reader(TRUE, TRUE);
    reader.Attach(pszText, dwSize);
    LString strToken;
    STRING_SEPARATORS separators;
    separators.Add('=', 1);
    separators.Add('"', 0);
    separators.Add(',', 0);
    separators.Add(' ', 0);
    separators.Add('\t', 0);
    while ( CStringProcess* pLine = reader.NextNonEmptyLine() )
    {
        char szKey[1024];
        szKey[0] = 0;
        pLine->ReadToken(&strToken, &separators, true, false);
        StringCchCatA(szKey, sizeof(szKey), strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        LowerInPlace(strToken);
        StringCchCatA(szKey, sizeof(szKey), ":");
        StringCchCatA(szKey, sizeof(szKey), strToken.c_str());
        pLine->ReadToken(&strToken, &separators, true, false);
        UpperInPlace(strToken);
        StringCchCatA(szKey, sizeof(szKey), ":");
        StringCchCatA(szKey, sizeof(szKey), strToken.c_str());
        for ( int i = 0; i < 3; ++i )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            StringCchCatA(szKey, sizeof(szKey), ":");
            StringCchCatA(szKey, sizeof(szKey), strToken.c_str());
        }

        SSoundVariant* pVariant = new SSoundVariant;
        pVariant->wInterval = (WORD)pLine->ReadInt(NULL, true);
        pVariant->wCountdown = 0;
        pVariant->strPath.assign("prim\\snd\\", 9);
        pLine->ReadToken(&strToken, &separators, true, false);
        pVariant->strPath.append(strToken, 0, LString::npos);
        pLine->ReadToken(&strToken, &separators, true, false);
        pVariant->strPath.append(strToken, 0, LString::npos);
        LowerInPlace(pVariant->strPath);
        int nVolume = pLine->ReadInt(NULL, true);
        if ( nVolume < 0 )
            nVolume = 0;
        else if ( nVolume > 100 )
            nVolume = 100;
        pVariant->fVolume = (float)((double)nVolume / 100.0);
        AddEffectSoundDefinition(MultiToLWString(szKey).c_str(), pVariant);
    }
    free(pszText);   // operator new is malloc in this CRT

    sprintf_s(szPath, sizeof(szPath), "%stextdata\\effectenvsnd.txt", g_Game.m_settings.strMediaPath.c_str());
    pszText = ReadMediaFile(szPath, &dwSize);
    if ( !pszText )
        return 0;

    CStringLineReader envReader(TRUE, TRUE);
    envReader.Attach(pszText, dwSize);
    SEnvironmentSoundSet* pSet = NULL;
    int nVariant = 0;
    SEnvironmentSound sound;   // reused for every "<3>" line (the original leaves +0x08 / +0x28 unset)
    sound.nCountdown = 0;
    sound.pSound = NULL;
    while ( CStringProcess* pLine = envReader.NextNonEmptyLine() )
    {
        pLine->ReadToken(&strToken, &separators, true, false);
        if ( IsTag(strToken, "<1>") )
        {
            pSet = new SEnvironmentSoundSet;
            pLine->ReadToken(&strToken, &separators, true, false);
            s_environmentSets[strToken] = pSet;
            nVariant = 0;
            pLine = envReader.NextNonEmptyLine();   // the music line (not checked for the end)
            pLine->SkipTo('"', true);
            pLine->ReadToken(&strToken, &separators, true, false);
            LowercaseMultibyteString(&pSet->strMusic, strToken.c_str());
            pLine->SkipTo('"', true);
            pLine->ReadToken(&strToken, &separators, true, false);
            pSet->nMusicRepeat = atol(strToken.c_str());
            if ( !pSet->nMusicRepeat )
                pSet->nMusicRepeat = -1;
        }
        else if ( IsTag(strToken, "<2>") )
        {
            pLine->ReadToken(&strToken, &separators, true, false);
            if ( IsTag(strToken, kDayTag) )
                nVariant = 0;
            else if ( IsTag(strToken, kNightTag) )
                nVariant = 1;
            else if ( !BSAssertDialog(1743, kGEffSoundFile, "0") )
                __debugbreak();
        }
        else if ( IsTag(strToken, "<3>") )
        {
            pLine->SkipTo('"', true);
            pLine->ReadToken(&strToken, &separators, true, false);
            if ( pLine->m_nPos < pLine->m_nLen )
                ++pLine->m_nPos;   // over the closing quote
            LowercaseMultibyteString(&sound.strFile, strToken.c_str());
            sound.nMinInterval = pLine->ReadInt(NULL, true);
            pLine->SkipTo('~', true);
            sound.nMaxInterval = pLine->ReadInt(NULL, true);
            pSet->variants[nVariant].push_back(sound);
        }
        else if ( !BSAssertDialog(1760, kGEffSoundFile, "0") )
        {
            __debugbreak();
        }
    }
    free(pszText);
    return 1;
}

// slot 9 0xA72A70. For an object that is not a character an unknown "<name>_obj" returns 0 (the
// original returns only in dev mode and otherwise calls through the not-found iterator).
int CGEffSoundBody::PlayDispatchedSound(const wchar_t* pszName, CIGIDObject* pObject, int nParam)
{
    LWString strName(pszName);
    if ( m_lMasterVolume == VOLUME_MUTE )
        return 1;

    if ( pObject->IsKindOf(&g_CICharactorRuntimeClass) )
    {
        CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
        if ( !pObject->m_dwRefObjId || pCharacter->m_byVisibilityMode == 4 )
            return 1;
        LHashMap<LWString, const SSoundDispatchEntry*>::Type::iterator it = m_dispatchEntries.find(LWString(pszName));
        if ( it == m_dispatchEntries.end() )
        {
            if ( g_bDevMode && g_pCGInterface )
                g_pCGInterface->ShowSystemMessageColorFormat(kDevMessageChannel, kDevMessageColor, 1,
                                             kMissingCueFormat, pszName);
            return 0;
        }
        const SSoundDispatchEntry* pEntry = it->second;
        if ( !nParam )
            nParam = pCharacter->GetActiveEffectId();
        return (this->*pEntry->pfnPlay)(strName, pObject, nParam);
    }

    wchar_t szObjectName[32];
    swprintf_s(szObjectName, 32, L"%s_obj", pszName);
    LHashMap<LWString, const SSoundDispatchEntry*>::Type::iterator it = m_dispatchEntries.find(LWString(szObjectName));
    if ( it == m_dispatchEntries.end() )
    {
        if ( g_bDevMode && g_pCGInterface )
            g_pCGInterface->ShowSystemMessageColorFormat(kDevMessageChannel, kDevMessageColor, 1,
                                         L"Not Found Snd Play Handle(%s)", pszName);
        return 0;
    }
    return (this->*it->second->pfnPlay)(strName, pObject, nParam);
}

// slot 10 0xA72D40
int CGEffSoundBody::PlayUiSound(const wchar_t* pszName)
{
    if ( m_lMasterVolume == VOLUME_MUTE )
        return 1;
    LWString strKey(L"UI:", 3);
    strKey.append(pszName, wcslen(pszName));
    strKey.append(L":-:-:-:-", 8);
    return PlayCueByName(strKey, NULL, 0.0f);
}

// slot 11 0xA72E40
int CGEffSoundBody::PlayNamedDispatchedSound(const wchar_t* pszName, int nParam, CIGIDObject* pObject)
{
    if ( m_lMasterVolume == VOLUME_MUTE )
        return 1;
    LHashMap<LWString, const SSoundDispatchEntry*>::Type::iterator it = m_dispatchEntries.find(LWString(pszName));
    if ( it == m_dispatchEntries.end() )
        return 0;
    LWString strName(pszName);
    return (this->*it->second->pfnPlay)(strName, pObject, nParam);
}

// slot 12 0xA72FB0
int CGEffSoundBody::PlayOneShotSound(const LString& strFile, const Vector3* pPosition, float fScale)
{
    if ( m_lMasterVolume == VOLUME_MUTE )
        return 1;
    IPrimSound* pSound = m_soundCache.Acquire(strFile);
    if ( !pSound )
        return 0;
    if ( pSound->IsValid() )
    {
        pSound->SetVolumeDistanceScale(fScale);
        pSound->Play(0, 0, 0, pPosition ? &pPosition->x : NULL);
        m_activeSounds.push_back(pSound);
    }
    else
    {
        m_soundCache.Release(strFile);
    }
    return 1;
}

// slot 13 0xA73050
int CGEffSoundBody::PlayLoopingSound(const LString& strFile, const Vector3* pPosition, float fScale)
{
    if ( m_lMasterVolume == VOLUME_MUTE )
        return 1;
    IPrimSound* pSound = m_soundCache.Acquire(strFile);
    if ( !pSound )
        return 0;
    if ( pSound->IsValid() )
    {
        pSound->SetVolumeDistanceScale(fScale);
        pSound->Play(0, 0, DSBPLAY_LOOPING, pPosition ? &pPosition->x : NULL);
    }
    else
    {
        m_soundCache.Release(strFile);
    }
    return 1;
}

// slot 14 0xA730E0
int CGEffSoundBody::StopNamedSound(const LString& strFile, int /*nUnused1*/, int /*nUnused2*/)
{
    if ( m_lMasterVolume == VOLUME_MUTE )
        return 1;
    IPrimSound* pSound = m_soundCache.Acquire(strFile);
    if ( !pSound )
        return 0;
    pSound->Stop();
    m_soundCache.Release(strFile);   // the reference Acquire took
    return 1;
}

// slot 15 0xA67760
IPrimSound* CGEffSoundBody::CreateLoadedSound(const LString& strFile)
{
    IPrimSound* pSound = static_cast<IPrimSound*>(GetResourceManager()->CreateSoundInterface());
    SPrimSoundDesc desc;
    desc.dwFlags = 0;
    desc.dwBufferCount = 1;
    LString strName(strFile, 0, LString::npos);
    if ( pSound->OnCreateFromArchive(&strName, &desc) )
        return pSound;
    GetResourceManager()->DestroySoundInterface(pSound);
    return NULL;
}

// slot 16 0xA73290
void CGEffSoundBody::SetMasterVolume(LONG lVolume)
{
    if ( lVolume != VOLUME_MUTE )
        g_GlobalObj.m_lSoundVolume = lVolume;   // 0xBBDB30
    if ( m_lMasterVolume != lVolume )
    {
        m_lMasterVolume = lVolume;
        m_soundCache.ForEach(SetCachedSoundAttenuation, lVolume);
    }
}

// slot 17 0xA6E350
// Unmuting the ambience restarts the looping ambient sounds (the original tests the volume after it
// was replaced, so they stay stopped until the next area).
void CGEffSoundBody::SetEnvironmentVolume(LONG lVolume)
{
    if ( m_lEnvironmentVolume == lVolume )
        return;
    LONG lPrevious = m_lEnvironmentVolume;
    m_lEnvironmentVolume = lVolume;
    if ( !m_pEnvironment )
        return;
    LVector<SEnvironmentSound>::Type& sounds = m_pEnvironment->variants[m_nLoadedVariant];
    for ( LVector<SEnvironmentSound>::Type::iterator it = sounds.begin(); it != sounds.end(); ++it )
    {
        IPrimSound* pSound = it->pSound;
        if ( !pSound )
            continue;
        if ( lVolume == VOLUME_MUTE )
        {
            pSound->Stop();
            continue;
        }
        pSound->SetAttenuation(lVolume);
        if ( !it->nMinInterval && lPrevious == VOLUME_MUTE )
            pSound->Play(0, 0, DSBPLAY_LOOPING, NULL);
    }
}

// slot 18 0xA6B560. Unmuting in the priority mode with every playlist empty leaves the mode and
// plays the area music (the original still reads the NULL playlist).
void CGEffSoundBody::SetMusicVolume(LONG lVolume)
{
    // The music player may have been created since the settings were loaded.
    if ( lVolume != VOLUME_MUTE )
        SetStreamingMusicVolume(lVolume);
    if ( m_lMusicVolume == lVolume )
        return;
    if ( lVolume == VOLUME_MUTE )
    {
        m_lMusicVolume = VOLUME_MUTE;
        StopMusic();   // slot 19
        return;
    }

    const LString* pMusic = NULL;
    if ( m_lMusicVolume == VOLUME_MUTE )
    {
        if ( m_bPriorityMode )
        {
            LVector<LString>::Type* pPlaylist = NULL;
            for ( int i = PRIORITY_COUNT - 1; i > -1; --i )
            {
                if ( !m_priorityPlaylists[i].empty() )
                {
                    pPlaylist = &m_priorityPlaylists[i];
                    break;
                }
            }
            if ( !pPlaylist )
            {
                m_bPriorityMode = FALSE;
                if ( m_pEnvironment )
                    pMusic = &m_pEnvironment->strMusic;
            }
            else
            {
                if ( m_nPlaylistIndex >= pPlaylist->size() )
                    m_nPlaylistIndex = 0;
                pMusic = &pPlaylist->at(m_nPlaylistIndex);
            }
        }
        else if ( m_pEnvironment )
        {
            pMusic = &m_pEnvironment->strMusic;
        }
    }
    m_lMusicVolume = lVolume;
    if ( pMusic )
        PlayMusicIfChanged(*pMusic);
}

// slot 19 0xA768A0 (the stop request is 0xBB62E0, which it jumps to)
// With no music requested the result is 0 (the original returns whatever was in EAX).
int CGEffSoundBody::StopMusic()
{
    if ( m_lMusicRequest )
    {
        m_lMusicRequest = 0;
        m_strMusicPath.clear();
        return StopStreamingMusic();
    }
    return 0;
}

// slot 20 0xA76880
int CGEffSoundBody::GetMusicPriority()
{
    return (int)m_nPriority;
}

// slot 21 0xA76060
void CGEffSoundBody::SetMusicPriority(const char* pszFile, UINT nPriority, int /*nUnused*/)
{
    LVector<LString>::Type& playlist = m_priorityPlaylists[nPriority];
    if ( !m_bPriorityMode )
    {
        m_bPriorityMode = TRUE;
        m_nPriority = nPriority;
        m_nPlaylistIndex = 0;
        StopMusic();   // slot 19
        if ( !pszFile )
            return;
        playlist.push_back(LString(pszFile));
        if ( m_lMusicVolume != VOLUME_MUTE )
            PlayMusicIfChanged(playlist.at(m_nPlaylistIndex));
        return;
    }

    playlist.clear();
    if ( pszFile )
        playlist.push_back(LString(pszFile));
    if ( m_nPriority > nPriority )
        return;
    m_nPriority = nPriority;
    m_nPlaylistIndex = 0;
    StopMusic();   // slot 19
    if ( m_lMusicVolume != VOLUME_MUTE && !playlist.empty() )
        PlayMusicIfChanged(playlist.at(m_nPlaylistIndex));
}

// slot 22 0xA76280
void CGEffSoundBody::AppendMusicPriority(const char* pszFile, UINT nPriority)
{
    if ( !m_bPriorityMode || !pszFile )
        return;
    m_priorityPlaylists[nPriority].push_back(LString(pszFile));
    if ( m_lMusicVolume != VOLUME_MUTE && !IsStreamingMusicPlaying() )
        PlayMusicIfChanged(m_priorityPlaylists[m_nPriority].at(m_nPlaylistIndex));
}

// slot 23 0xA6E400
void CGEffSoundBody::ClearMusicPriority(BOOL bAll, UINT nPriority)
{
    if ( !m_bPriorityMode )
        return;
    if ( bAll )
    {
        StopMusic();   // slot 19
        for ( int i = 0; i < PRIORITY_COUNT; ++i )
            m_priorityPlaylists[i].clear();   // the original clears only priorities 0 and 2
        m_nPriority = (UINT)-1;
        m_bPriorityMode = FALSE;
        if ( m_pEnvironment && m_lMusicVolume != VOLUME_MUTE )
            PlayMusicIfChanged(m_pEnvironment->strMusic);
        return;
    }

    if ( nPriority < m_nPriority )
    {
        if ( !m_priorityPlaylists[nPriority].empty() )
            m_priorityPlaylists[nPriority].clear();
        return;
    }

    // The current playlist goes (whatever nPriority above it was given); fall back to the next lower
    // non-empty one, else to the area music.
    StopMusic();   // slot 19
    m_priorityPlaylists[m_nPriority].clear();
    for ( --m_nPriority; (int)m_nPriority > -1; --m_nPriority )
    {
        if ( !m_priorityPlaylists[m_nPriority].empty() )
            break;
    }
    m_nPlaylistIndex = 0;
    if ( (int)m_nPriority > -1 && m_lMusicVolume != VOLUME_MUTE )
    {
        PlayMusicIfChanged(m_priorityPlaylists[m_nPriority].at(0));
        return;
    }
    m_bPriorityMode = FALSE;
    if ( m_pEnvironment && m_lMusicVolume != VOLUME_MUTE )
        PlayMusicIfChanged(m_pEnvironment->strMusic);
}

// slot 24 0xA63640
LVector<LString>::Type* CGEffSoundBody::GetPriorityQueue(int nPriority)
{
    return &m_priorityPlaylists[nPriority];
}

// slot 25 0xA6B6B0
int CGEffSoundBody::AdvanceMusic(LONG /*lGeneration*/)
{
    m_strMusicPath.clear();
    if ( m_bPriorityMode && !m_priorityPlaylists[m_nPriority].empty() )
    {
        LVector<LString>::Type& playlist = m_priorityPlaylists[m_nPriority];
        if ( ++m_nPlaylistIndex >= playlist.size() )
            m_nPlaylistIndex = 0;
        if ( m_lMusicVolume != VOLUME_MUTE )
            PlayMusicIfChanged(playlist.at(m_nPlaylistIndex));
        return 1;
    }
    if ( m_pEnvironment && m_nMusicRepeatLeft && !m_pEnvironment->strMusic.empty() )
    {
        if ( m_nMusicRepeatLeft != -1 )
            --m_nMusicRepeatLeft;
        if ( m_lMusicVolume != VOLUME_MUTE )
            PlayMusicIfChanged(m_pEnvironment->strMusic);
    }
    return 1;
}

// slot 26 0xA732D0
void CGEffSoundBody::SelectEnvironmentSoundSet(const char* pszArea)
{
    CGWnd* pConsole = g_Game.m_pConsole;   // 0x4F9D60
    if ( m_pszArea == pszArea )
        return;
    ReleaseEnvironmentSounds();   // slot 28
    m_pszArea = pszArea;
    if ( !pszArea )
    {
        if ( pConsole )
            ConsolePrintf(pConsole, (DWORD)-1, L"Area : Empty");
        return;
    }
    if ( pConsole )
    {
        wchar_t szLine[256];
        swprintf_s(szLine, 256, L"Area : %s", MultiToLWString(pszArea).c_str());
        ConsolePrintf(pConsole, (DWORD)-1, szLine);
    }

    m_nLoadedVariant = m_nRequestedVariant;
    LHashMap<LString, SEnvironmentSoundSet*>::Type::iterator it = s_environmentSets.find(LString(m_pszArea));
    if ( it == s_environmentSets.end() )
    {
        m_pEnvironment = NULL;
        return;
    }
    SEnvironmentSoundSet* pSet = it->second;
    m_pEnvironment = pSet;
    m_nMusicRepeatLeft = pSet->nMusicRepeat;
    if ( !m_bPriorityMode && m_lMusicVolume != VOLUME_MUTE )
        PlayMusicIfChanged(pSet->strMusic);

    LVector<SEnvironmentSound>::Type& sounds = m_pEnvironment->variants[m_nLoadedVariant];
    for ( LVector<SEnvironmentSound>::Type::iterator itSound = sounds.begin(); itSound != sounds.end(); ++itSound )
    {
        IPrimSound* pSound = static_cast<IPrimSound*>(GetResourceManager()->CreateSoundInterface());
        itSound->pSound = pSound;
        SPrimSoundDesc desc;
        desc.dwFlags = 0;
        desc.dwBufferCount = 1;
        LString strPath("prim\\snd\\env\\", 13);
        strPath.append(itSound->strFile, 0, LString::npos);
        pSound->OnCreateFromArchive(&strPath, &desc);
        if ( itSound->nMinInterval )
        {
            itSound->nCountdown = itSound->nMinInterval;
        }
        else if ( m_lEnvironmentVolume != VOLUME_MUTE )
        {
            pSound->SetAttenuation(m_lEnvironmentVolume);
            pSound->Play(0, 0, DSBPLAY_LOOPING, NULL);
        }
    }
}

// slot 27 0xA63650
int CGEffSoundBody::SetEnvironmentVariant(int nVariant)
{
    m_nRequestedVariant = nVariant;
    return nVariant;
}

// slot 28 0xA6E5E0
void CGEffSoundBody::ReleaseEnvironmentSounds()
{
    if ( !m_pEnvironment )
        return;
    LVector<SEnvironmentSound>::Type& sounds = m_pEnvironment->variants[m_nLoadedVariant];
    for ( LVector<SEnvironmentSound>::Type::iterator it = sounds.begin(); it != sounds.end(); ++it )
    {
        if ( it->pSound )
        {
            GetResourceManager()->DestroySoundInterface(it->pSound);
            it->pSound = NULL;
        }
    }
    m_pEnvironment = NULL;
}

// slot 29 0xA67DD0
void CGEffSoundBody::SetSoundSoloFilter(const char* pszFile)
{
    if ( pszFile )
        m_strSoloFilter.assign(pszFile, strlen(pszFile));
    else
        m_strSoloFilter.clear();
}

// 0xA67D70
int CGEffSoundBody::PlayMusicIfChanged(const LString& strFile)
{
    if ( m_strMusicPath == strFile )
        return 0;
    m_strMusicPath.assign(strFile, 0, LString::npos);
    return PlayStreamingMusic(strFile.c_str(), &m_lMusicRequest);
}

// 0xA74E70
void CGEffSoundBody::AddEffectSoundDefinition(const wchar_t* pszKey, SSoundVariant* pVariant)
{
    SEffectSoundDef* pDef;
    LHashMap<LWString, SEffectSoundDef*>::Type::iterator it = m_effectSoundDefs.find(LWString(pszKey));
    if ( it == m_effectSoundDefs.end() )
    {
        pDef = new SEffectSoundDef;
        m_effectSoundDefs[LWString(pszKey)] = pDef;
    }
    else
    {
        pDef = it->second;
    }
    pDef->variants.push_back(pVariant);
}

// 0xA6F7F0
int CGEffSoundBody::PlayCueByName(const LWString& strKey, const Vector3* pPosition, float fRange)
{
    const D3DXVECTOR3& vFocus = g_pMainFrame->m_Camera.vLookAt;
    if ( pPosition )
    {
        float fDx = vFocus.x - pPosition->x;
        float fDy = vFocus.y - pPosition->y;
        float fDz = vFocus.z - pPosition->z;
        if ( fDy * fDy + fDx * fDx + fDz * fDz > kMaxCueDistanceSq )
            return 1;
    }

    LHashMap<LWString, SEffectSoundDef*>::Type::iterator it = m_effectSoundDefs.find(strKey);
    if ( it == m_effectSoundDefs.end() )
    {
        if ( g_bDevMode && g_pCGInterface )
            g_pCGInterface->ShowSystemMessageColorFormat(kDevMessageChannel, kDevMessageColor, 1,
                                         kMissingCueFormat, strKey.c_str());
        return 0;
    }
    LVector<SSoundVariant*>::Type& variants = it->second->variants;
    int nCount = (int)variants.size();
    if ( nCount <= 0 )
        return 1;
    int nIndex = nCount == 1 ? 0 : rand() % nCount;
    SSoundVariant* pVariant = variants.at(nIndex);
    if ( (short)--pVariant->wCountdown >= 0 )
        return 1;
    pVariant->wCountdown = pVariant->wInterval;

    if ( g_bDebugMode && !m_strSoloFilter.empty() )
    {
        LString::size_type nSlash = pVariant->strPath.rfind('\\');
        LString strFileName(pVariant->strPath, nSlash + 1, pVariant->strPath.size());
        if ( strFileName != m_strSoloFilter )
            return 0;
    }

    IPrimSound* pSound = m_soundCache.Acquire(pVariant->strPath);
    if ( !pSound )
        return 1;
    if ( !pSound->IsValid() )
    {
        m_soundCache.Release(pVariant->strPath);
        return 1;
    }
    pSound->SetVolume(pVariant->fVolume);

    // A ranged cue is pulled towards the listener: 40 / fRange of its offset from the focus.
    const Vector3* pPlayAt = pPosition;
    Vector3 vPulled;
    if ( pPosition && fRange != 0.0f )
    {
        float fScale = 40.0f / fRange;
        vPulled.x = vFocus.x + (pPosition->x - vFocus.x) * fScale;
        vPulled.y = vFocus.y + (pPosition->y - vFocus.y) * fScale;
        vPulled.z = vFocus.z + (pPosition->z - vFocus.z) * fScale;
        pPlayAt = &vPulled;
    }
    pSound->Play(0, 0, 0, pPlayAt ? &pPlayAt->x : NULL);
    m_activeSounds.push_back(pSound);
    return 1;
}

// 0xA67600
bool CGEffSoundBody::LoadCachedSound(const LString& strFile, IPrimSound** ppSound)
{
    SPrimSoundDesc desc;
    desc.dwFlags = 0;
    desc.dwBufferCount = 3;
    *ppSound = static_cast<IPrimSound*>(GetResourceManager()->CreateSoundInterface());
    LString strName(strFile, 0, LString::npos);
    int bLoaded = (*ppSound)->OnCreateFromArchive(&strName, &desc);
    if ( g_bDevMode && !bLoaded && g_pCGInterface )
        g_pCGInterface->ShowSystemMessageColorFormat(kDevMessageChannel, kDevMessageColor, 1,
                                     kMissingFileFormat, MultiToLWString(strFile.c_str()).c_str());
    return true;
}

// 0xA635A0
void CGEffSoundBody::ReleaseCachedSound(IPrimSound* pSound)
{
    GetResourceManager()->DestroySoundInterface(pSound);
}

// 0xA72580
int CGEffSoundBody::PlayChineseUiActionSound(const LWString& strName, CIGIDObject* /*pObject*/, int /*nParam*/)
{
    LWString strKey(L"UI:", 3);
    strKey.append(strName + L":-:CHINESS:-:-", 0, LWString::npos);
    return PlayCueByName(strKey, NULL, 0.0f);
}

// 0xA72680
int CGEffSoundBody::PlayGenericUiActionSound(const LWString& strName, CIGIDObject* /*pObject*/, int /*nParam*/)
{
    LWString strKey(L"UI:", 3);
    strKey.append(strName + L":-:-:-:-", 0, LWString::npos);
    return PlayCueByName(strKey, NULL, 0.0f);
}

// 0xA72780 (the same body as 0xA72680)
int CGEffSoundBody::PlayGenericUiActionSound2(const LWString& strName, CIGIDObject* /*pObject*/, int /*nParam*/)
{
    LWString strKey(L"UI:", 3);
    strKey.append(strName + L":-:-:-:-", 0, LWString::npos);
    return PlayCueByName(strKey, NULL, 0.0f);
}

// 0xA72880. The type id tests: TID1 3 (item), TID2 3, TID3 5 / TID4 not 1 = gold; TID3 10 / TID4 1 and
// the three IsTypeId_3_3_* kinds = elixirs.
int CGEffSoundBody::PlayItemCategoryActionSound(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    STypeID typeId((WORD)nParam);
    LWString strKey(L"ITEM:", 5);
    strKey.append(strName + L":-:", 0, LWString::npos);
    if ( typeId.IsGold() )
    {
        strKey.append(L"GOLD:-:-", 8);
        return PlayCueByName(strKey, NULL, 0.0f);
    }
    // The elixirs: TypeID3 10 / TypeID4 1 (tested inline) and the three predicates.
    bool bElixir = (typeId.IsItem() && typeId.GetTID2() == 3 && typeId.GetTID3() == 10 && typeId.GetTID4() == 1)
                   || typeId.IsTypeId_3_3_10_4() || typeId.IsTypeId_3_3_11_1() || typeId.IsTypeId_3_3_11_2();

    if ( bElixir )
        strKey.append(L"ELIXIR:-:-", 10);
    else if ( pObject && static_cast<CIItem*>(pObject)->IsRareDrop() )
        strKey.append(L"RARE:-:-");
    else
        strKey.append(L"-:-:-");
    return PlayCueByName(strKey, NULL, 0.0f);
}

// 0xA6FB60
int CGEffSoundBody::PlayItemActionSound(const LWString& strName, CIGIDObject* /*pObject*/, int nParam)
{
    LWString strKey(L"ITEM:", 5);
    strKey.append(strName + L":-:", 0, LWString::npos);
    const wchar_t* pszCategory = GetEquipCategoryName(nParam);
    strKey.append(pszCategory, wcslen(pszCategory));
    strKey.append(L":-:-", 4);
    return PlayCueByName(strKey, NULL, 0.0f);
}

// 0xA6FC90 (the same body as 0xA6FB60)
int CGEffSoundBody::PlayItemActionSound2(const LWString& strName, CIGIDObject* /*pObject*/, int nParam)
{
    LWString strKey(L"ITEM:", 5);
    strKey.append(strName + L":-:", 0, LWString::npos);
    const wchar_t* pszCategory = GetEquipCategoryName(nParam);
    strKey.append(pszCategory, wcslen(pszCategory));
    strKey.append(L":-:-", 4);
    return PlayCueByName(strKey, NULL, 0.0f);
}

// 0xA6FDC0
int CGEffSoundBody::PlayGenericItemActionSound(const LWString& strName, CIGIDObject* /*pObject*/, int /*nParam*/)
{
    LWString strKey(L"ITEM:", 5);
    strKey.append(strName + L":-:-:-:-", 0, LWString::npos);
    return PlayCueByName(strKey, NULL, 0.0f);
}

// 0xA6FEC0 (the same body as 0xA6FDC0)
int CGEffSoundBody::PlayGenericItemActionSound2(const LWString& strName, CIGIDObject* /*pObject*/, int /*nParam*/)
{
    LWString strKey(L"ITEM:", 5);
    strKey.append(strName + L":-:-:-:-", 0, LWString::npos);
    return PlayCueByName(strKey, NULL, 0.0f);
}

// 0xA635C0 .. 0xA63630
int CGEffSoundBody::PlayNoSound(const LWString& /*strName*/, CIGIDObject* /*pObject*/, int /*nParam*/)
{
    return 1;
}

// --- the character handlers ---------------------------------------------------------------------------

namespace
{
    // "<sound class of the character>:<name><pszSuffix>" (the non-player cue keys).
    LWString MakeClassCueKey(const CICharactor* pCharacter, const LWString& strName, const wchar_t* pszSuffix)
    {
        LWString strKey;
        strKey.assign(*pCharacter->m_pSoundClass, 0, LWString::npos);
        strKey.append(L":" + strName + pszSuffix, 0, LWString::npos);
        return strKey;
    }

    // "PLAYER:<name><pszSuffix>".
    LWString MakePlayerCueKey(const LWString& strName, const wchar_t* pszSuffix)
    {
        LWString strKey(L"PLAYER:", 7);
        strKey.append(strName + pszSuffix, 0, LWString::npos);
        return strKey;
    }

    // "<class>:<name>:<skill code>:-:-:-" (the non-player damage / swing / shout cues).
    LWString MakeClassSkillCueKey(const CICharactor* pCharacter, const LWString& strName, int nSkillId)
    {
        LWString strKey = MakeClassCueKey(pCharacter, strName, L":");
        const wchar_t* pszSkill = GetSkillCueName(nSkillId, FALSE);
        strKey.append(pszSkill, wcslen(pszSkill));
        strKey.append(L":-:-:-", 6);
        return strKey;
    }
}

// 0xA64900
Vector3* CGEffSoundBody::ScalePositionTowardCamera(Vector3* pOut, const D3DXVECTOR3* pPosition, float fModelHeight)
{
    if ( fModelHeight > 200.0f && pPosition )
    {
        const D3DXVECTOR3& vFocus = g_pMainFrame->m_Camera.vLookAt;
        float fScale = 40.0f / fModelHeight;
        pOut->x = vFocus.x + (pPosition->x - vFocus.x) * fScale;
        pOut->y = vFocus.y + (pPosition->y - vFocus.y) * fScale;
        pOut->z = vFocus.z + (pPosition->z - vFocus.z) * fScale;
        return pOut;
    }
    pOut->x = pPosition->x;
    pOut->y = pPosition->y;
    pOut->z = pPosition->z;
    return pOut;
}

// 0xA6FFC0 (also 0xA70230 .. 0xA70270)
int CGEffSoundBody::PlayFootstepSound(const LWString& strName, CIGIDObject* pObject, int /*nParam*/)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    SNavCellView* pCell = GetNavCell(pCharacter);
    if ( !pCell )
        return 0;

    LWString strKey;
    if ( IsPlayerRecord(GetCharacterRecord(pCharacter)) )
    {
        strKey = MakePlayerCueKey(strName, L":-:FIELD:");
        DWORD dwGround = pCell->vfptr->GetGroundInfo(pCell, &pCharacter->m_vLocalPos);
        const wchar_t* pszGround = s_apszGroundKinds[dwGround >> 16];
        strKey.append(pszGround, wcslen(pszGround));
        strKey.append(L":-", 2);
    }
    else
    {
        strKey = MakeClassCueKey(pCharacter, strName, L":-:-:-:-");
    }
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA70280
int CGEffSoundBody::PlayBlockSound(const LWString& strName, CIGIDObject* pObject, int /*nParam*/)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    if ( !IsPlayerRecord(GetCharacterRecord(pCharacter)) )
        return 1;
    LWString strKey = MakePlayerCueKey(strName, L":-:-:");
    const wchar_t* pszHitKind = GetHitKindName(pCharacter);
    strKey.append(pszHitKind, wcslen(pszHitKind));
    strKey.append(L":-", 2);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA70410
int CGEffSoundBody::PlayCriticalDamageSound(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    const SCharacterRecord* pRecord = GetCharacterRecord(pCharacter);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    if ( !IsPlayerRecord(pRecord) )
        return PlayCueByName(MakeClassSkillCueKey(pCharacter, strName, nParam), &vPosition, 0.0f);

    LWString strKey = MakePlayerCueKey(strName, L":-");
    if ( pCharacter->m_byVisibilityMode == kBodyModeHwan )
        strKey.append(L":HWAN:-:-", 9);
    else
        strKey.append(L":-:-:-", 6);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA70740 (also 0xA708D0 / 0xA708E0). The original also looks the character record up (unused).
int CGEffSoundBody::PlayDeathSound(const LWString& strName, CIGIDObject* pObject, int /*nParam*/)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    LWString strKey = MakeClassCueKey(pCharacter, strName, L":-:-:-:-");
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA708F0
int CGEffSoundBody::PlayDamageSound(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    const SCharacterRecord* pRecord = GetCharacterRecord(pCharacter);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    if ( !IsPlayerRecord(pRecord) )
        return PlayCueByName(MakeClassSkillCueKey(pCharacter, strName, nParam), &vPosition, 0.0f);

    LWString strBase = MakePlayerCueKey(strName, L":");
    if ( pCharacter->m_byVisibilityMode == kBodyModeHwan )
        return PlayCueByName(strBase + L"-:HWAN:-:-", &vPosition, 0.0f);

    LWString strSkillKey = strBase + GetSkillCueName(nParam, TRUE);
    strSkillKey.append(L":-:-:-", 6);
    if ( PlayCueByName(strSkillKey, &vPosition, 0.0f) )
        return 1;
    LWString strWeaponKey = strBase + GetWeaponCategoryName(pCharacter);
    strWeaponKey.append(L":-:NORMAL", 9);
    return PlayCueByName(strWeaponKey, &vPosition, 0.0f);
}

// 0xA70CF0 (also 0xA74890). Any object; the cue plays at its exact position.
int CGEffSoundBody::PlayObjectDamageSound(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    Vector3 vPosition = GetCuePosition(pObject);
    LWString strBase = MakePlayerCueKey(strName, L":");
    LWString strSkillKey = strBase + GetSkillCueName(nParam, TRUE);
    strSkillKey.append(L":-:-:-", 6);
    if ( PlayCueByName(strSkillKey, &vPosition, 0.0f) )
        return 1;
    return PlayCueByName(strBase + L"-:PUNCH:-:NORMAL", &vPosition, 0.0f);
}

// 0xA70F30
int CGEffSoundBody::PlayDoubleDamageSound(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    const SCharacterRecord* pRecord = GetCharacterRecord(pCharacter);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    if ( !IsPlayerRecord(pRecord) )
        return PlayCueByName(MakeClassSkillCueKey(pCharacter, strName, nParam), &vPosition, 0.0f);

    LWString strBase = MakePlayerCueKey(strName, L":");
    if ( pCharacter->m_byVisibilityMode == kBodyModeHwan )
        return PlayCueByName(strBase + L"-:HWAN:-:-", &vPosition, 0.0f);

    LWString strSkillKey = strBase + GetSkillCueName(nParam, TRUE);
    strSkillKey.append(L":-:-:-", 6);
    if ( PlayCueByName(strSkillKey, &vPosition, 0.0f) )
        return 1;
    LWString strWeaponKey = strBase + L"-:";
    const wchar_t* pszWeapon = GetWeaponCategoryName(pCharacter);
    strWeaponKey.append(pszWeapon, wcslen(pszWeapon));
    strWeaponKey.append(L":-:NORMAL", 9);
    return PlayCueByName(strWeaponKey, &vPosition, 0.0f);
}

// 0xA71350 (also 0xA714D0 .. 0xA71500)
int CGEffSoundBody::PlayStandSound(const LWString& strName, CIGIDObject* pObject, int /*nParam*/)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    LWString strKey = MakeClassCueKey(pCharacter, strName, L":-:-:-:-");
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA71510 (also 0xA718A0 .. 0xA718C0, 0xA748A0 / 0xA748B0)
int CGEffSoundBody::PlaySwingSound(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    const SCharacterRecord* pRecord = GetCharacterRecord(pCharacter);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    if ( !IsPlayerRecord(pRecord) )
        return PlayCueByName(MakeClassSkillCueKey(pCharacter, strName, nParam), &vPosition, 0.0f);

    LWString strKey;
    if ( pCharacter->m_byVisibilityMode == kBodyModeHwan )
        strKey.assign(L"PLAYER:snd_swing3:-:HWAN:");   // every swing of the hwan mode is swing 3
    else
        strKey = MakePlayerCueKey(strName, L":-:");
    const wchar_t* pszWeapon = GetWeaponCategoryName(pCharacter);
    strKey.append(pszWeapon, wcslen(pszWeapon));
    if ( pCharacter->m_byVisibilityMode == kBodyModeHwan )
        strKey.append(L":-", 2);
    else
        strKey.append(L":-:-", 4);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA718D0 (also 0xA71BE0 .. 0xA71C00)
int CGEffSoundBody::PlaySkillSwingSound(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    const SCharacterRecord* pRecord = GetCharacterRecord(pCharacter);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    if ( !IsPlayerRecord(pRecord) )
        return PlayCueByName(MakeClassSkillCueKey(pCharacter, strName, nParam), &vPosition, 0.0f);

    LWString strKey = MakePlayerCueKey(strName, L":");
    const wchar_t* pszSkill = GetSkillCueName(nParam, TRUE);
    strKey.append(pszSkill, wcslen(pszSkill));
    strKey.append(L":-:-:-", 6);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA71C10
int CGEffSoundBody::PlayActivateSound(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    if ( pCharacter->m_dwRefObjId == (DWORD)-1 || !IsPlayerRecord(GetCharacterRecord(pCharacter)) )
        return 1;
    LWString strKey = MakePlayerCueKey(strName, L":");
    const wchar_t* pszSkill = GetSkillCueName(nParam, TRUE);
    strKey.append(pszSkill, wcslen(pszSkill));
    strKey.append(L":-:-:-", 6);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA71DA0. The original also looks the character record up (unused).
int CGEffSoundBody::PlayAvoidVoice(const LWString& strName, CIGIDObject* pObject, int /*nParam*/)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    LWString strKey = MakeClassCueKey(pCharacter, strName, L":-:-:-:-");
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA71F30
int CGEffSoundBody::PlayDeathVoice(const LWString& strName, CIGIDObject* pObject, int /*nParam*/)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    LWString strKey = MakeClassCueKey(pCharacter, strName, L":-:-:-:-");
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA720B0
int CGEffSoundBody::PlayMoanVoice(const LWString& strName, CIGIDObject* pObject, int /*nParam*/)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    LWString strKey = MakeClassCueKey(pCharacter, strName, L":-:");
    const wchar_t* pszHitKind = GetHitKindName(pCharacter);
    strKey.append(pszHitKind, wcslen(pszHitKind));
    strKey.append(L":-:-", 4);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    return PlayCueByName(strKey, &vPosition, 0.0f);
}

// 0xA72260 (also 0xA72570)
int CGEffSoundBody::PlayShoutVoice(const LWString& strName, CIGIDObject* pObject, int nParam)
{
    CICharactor* pCharacter = static_cast<CICharactor*>(pObject);
    const SCharacterRecord* pRecord = GetCharacterRecord(pCharacter);
    Vector3 vPosition;
    ScalePositionTowardCamera(&vPosition, &pCharacter->m_vWorldPos, pCharacter->m_fModelHeight);
    if ( IsPlayerRecord(pRecord) )
        return PlayCueByName(MakeClassCueKey(pCharacter, strName, L":-:-:-:-"), &vPosition, 0.0f);
    return PlayCueByName(MakeClassSkillCueKey(pCharacter, strName, nParam), &vPosition, 0.0f);
}

// 0xA63540
void DestroyAudioSingleton()
{
    if ( g_pSoundBody )
        delete g_pSoundBody;   // slot 2 (flags 0), then free
}

// 0xA63680
void PostMusicFinishedMessage(LONG lGeneration)
{
    MSG msg;
    InitAdvanceMusicMessage(&msg, lGeneration);
    g_pControler->PushEvent(msg);
}
