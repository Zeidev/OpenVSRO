#include "EquipGearByLevel.h"
#include "CCObjCharacter.h"               // the character model (m_pAnimation)
#include "AnimationSetNames.h"            // g_aAnimationSetNames (0x00EC6280)
#include "CGlobalObj.h"   // g_GlobalObj (0x01112FB0): the render context
#include "CGame.h"                      // g_Game (its pack files / settings)
#include "SGWndRuntimeClass.h"
#include <stdio.h>                              // swprintf_s
#include <stdlib.h>                             // rand
#include <wchar.h>                              // wcslen
#include "BSLib/BSDebug.h"                      // BSAssertDialog
#include "BSLib/PoolStl.h"                      // LString, LWString, LVector
#include "GFXFileManager/FileManager.h"         // IFileManager
#include "CCObjAnimation.h"                     // the character model
#include "ICompoundObj.h"                       // the engine model
#include "IResourceMgr.h"                       // AcquireResourceObject
#include "CICharactor.h"
#include "CICUser.h"                            // GetEquipSlotFromTypeId
#include "Data/SObjectDefinition.h"
#include "Data/RefShopLookups.h"                // g_GlobalDataManager
#include "GlobalEffectManager.h"         // g_GlobalEffectManager.FindItemOptionVariants (0xA93A80)
#include "SItemOptionVariantRecord.h"

// --- foreign globals (owned elsewhere; typed externs with their addresses) ---------------------------
// Runtime-class records of the IsKindOf tests.
extern SGWndRuntimeClass g_CICUserRuntimeClass;   // 0x00EF1BC0  CICUser
extern SGWndRuntimeClass g_CICCosRuntimeClass;   // 0x00EEF6F0  CICCos
extern SGWndRuntimeClass g_CICScriptObjRuntimeClass;   // 0x00EF1D8C  CICScriptObj
// The file manager of the resource files is g_Game.m_pDataFM (0x00EED34C; its slot 46 is Access).


namespace
{
    const char  s_szScriptObjFile[] = "D:\\vss-od\\Silkroad\\Client\\client\\icscriptobj.cpp";
    const int   kLineUnknownRace    = 183;

    const int   kMaxItemDegree      = 14;
    const int   kNameChars          = 512;
    const int   kRaceChars          = 5;
    const int   kEquipSlotCount     = 13;      // visual slots 0..12
    const int   kStateEquip         = 3;

    // TypeID4 of the weapons with special model files (TryEquipItemByName).
    const BYTE  kWeaponTwoPartA     = 9;
    const BYTE  kWeaponTwoPartB     = 13;
    const BYTE  kWeaponGendered     = 14;
    const char  s_szModelExt[]      = ".bsr";
    const char  s_szLeftSuffix[]    = "_l.bsr";
    const char  s_szRightSuffix[]   = "_r.bsr";
    const char  s_szFemaleSuffix[]  = "_f.bsr";

    // The item degree thresholds (GetItemDegreeFromLevel).
    const int   s_anDegreeLevels[kMaxItemDegree] = { 1, 8, 16, 24, 32, 42, 52, 64, 76, 90, 104, 120, 141, 164 };

    // The weapon kinds of EquipGearByLevelImpl (nWeaponKind 2..15) with their item code-name formats
    // and stance animation set.
    struct SWeaponKind
    {
        const wchar_t*  pszFormat;
        const wchar_t*  pszRareFormat;
        const LString*  pAnimSet;
    };
    const int kFirstWeaponKind = 2;
    const SWeaponKind s_aWeaponKinds[] =
    {
        { L"ITEM_%s_SWORD_%02d_A",     L"ITEM_%s_SWORD_%02d_A_RARE",     &g_aAnimationSetNames[ANIMSET_SWORD] },        //  2
        { L"ITEM_%s_BLADE_%02d_A",     L"ITEM_%s_BLADE_%02d_A_RARE",     &g_aAnimationSetNames[ANIMSET_SWORD] },        //  3
        { L"ITEM_%s_SPEAR_%02d_A",     L"ITEM_%s_SPEAR_%02d_A_RARE",     &g_aAnimationSetNames[ANIMSET_SPEAR] },        //  4
        { L"ITEM_%s_TBLADE_%02d_A",    L"ITEM_%s_TBLADE_%02d_A_RARE",    &g_aAnimationSetNames[ANIMSET_SPEAR] },        //  5
        { L"ITEM_%s_BOW_%02d_A",       L"ITEM_%s_BOW_%02d_A_RARE",       &g_aAnimationSetNames[ANIMSET_BOW] },          //  6
        { L"ITEM_%s_SWORD_%02d_A",     L"ITEM_%s_SWORD_%02d_A_RARE",     &g_aAnimationSetNames[ANIMSET_ONEHAND_SWORD] },      //  7
        { L"ITEM_%s_TSWORD_%02d_A",    L"ITEM_%s_TSWORD_%02d_A_RARE",    &g_aAnimationSetNames[ANIMSET_TWOHAND_SWORD] }, //  8
        { L"ITEM_%s_AXE_%02d_A",       L"ITEM_%s_AXE_%02d_A_RARE",       &g_aAnimationSetNames[ANIMSET_DUAL_AXE] },          //  9
        { L"ITEM_%s_DARKSTAFF_%02d_A", L"ITEM_%s_DARKSTAFF_%02d_A_RARE", &g_aAnimationSetNames[ANIMSET_DARK_STAFF] },    // 10
        { L"ITEM_%s_TSTAFF_%02d_A",    L"ITEM_%s_TSTAFF_%02d_A_RARE",    &g_aAnimationSetNames[ANIMSET_TWOHAND_STAFF] }, // 11
        { L"ITEM_%s_CROSSBOW_%02d_A",  L"ITEM_%s_CROSSBOW_%02d_A_RARE",  &g_aAnimationSetNames[ANIMSET_BOW] },          // 12
        { L"ITEM_%s_DAGGER_%02d_A",    L"ITEM_%s_DAGGER_%02d_A_RARE",    &g_aAnimationSetNames[ANIMSET_DAGGER] },       // 13
        { L"ITEM_%s_HARP_%02d_A",      L"ITEM_%s_HARP_%02d_A_RARE",      &g_aAnimationSetNames[ANIMSET_HARP] },         // 14
        { L"ITEM_%s_STAFF_%02d_A",     L"ITEM_%s_STAFF_%02d_A_RARE",     &g_aAnimationSetNames[ANIMSET_ONEHAND_STAFF] },        // 15
    };
    const int kWeaponKindCount = sizeof(s_aWeaponKinds) / sizeof(s_aWeaponKinds[0]);

    // The armour parts (a function-static array 0xEF1C48, built on the first call with an armour
    // class, guard bit 0 of 0xEF1CF0): helmet, shoulders, body, legs, hands, feet.
    const int kArmorPartCount = 6;

    IResourceMgr* GetResourceMgr()
    {
        return g_GlobalObj.GetResourceManager();
    }

    // Load the model file strModel into the character model: 0 when the file does not exist or does
    // not load, else the engine's handle of the attached resource (stored in *pnHandle).
    BOOL AttachModelFile(CICharactor* pChar, LString* pModel, int* pnHandle)
    {
        if (g_Game.m_pDataFM->Access(pModel->c_str(), 0) != 0)
            return FALSE;
        void* pResource = NULL;
        if (!GetResourceMgr()->AcquireResourceObject(pModel, 0, &pResource))
            return FALSE;
        *pnHandle = pChar->m_pAnimation->m_pAnim->DispatchResourceOperation(pResource, 0, 0);   // slot 15
        return TRUE;
    }
}

// 0x9E2260
int GetItemDegreeFromLevel(int nLevel)
{
    int nDegree;
    for (nDegree = 1; nDegree < kMaxItemDegree; ++nDegree)
    {
        if (nLevel < s_anDegreeLevels[nDegree])
            break;
    }
    return nDegree;
}

// 0x9E3890
int TryEquipItemByName(CICharactor* pChar, int nGender, const wchar_t* pszName, int bAttachEffects)
{
    LWString strName;
    strName.assign(pszName, wcslen(pszName));
    if (strName.empty())
        return 0;
    // 0x9461A0 returns the item's shared SObjectDefinition record.
    SObjectDefinition* pItem = g_GlobalDataManager.FindObjectRecordByCodeName(strName);
    if (!pItem)
        return 0;

    // A user wears equipment in its visual slots.
    if (pChar->IsKindOf(&g_CICUserRuntimeClass) && !pChar->IsExactKindOf(&g_CICScriptObjRuntimeClass)
        && pItem->IsEquipment())
    {
        int nSlot = GetEquipSlotFromTypeId(pItem->wTypeBits);
        if ((unsigned int)nSlot < (unsigned int)kEquipSlotCount)
        {
            static_cast<CCObjCharacter*>(pChar->m_pAnimation)->SetEquipVisual(nSlot, pItem->dwID, 0, 1);
            return 1;
        }
    }

    // Anything else: attach the item's model file.
    LString strModel(pItem->strModelFile, 0, LString::npos);
    if (strModel.empty())
        return 0;
    if (pItem->IsWeapon())
    {
        BYTE byKind = pItem->GetTID4();
        if (byKind == kWeaponTwoPartA || byKind == kWeaponTwoPartB)
        {
            // A two-part weapon: the left half here, the right half below.
            strModel.resize(strModel.size() - (sizeof(s_szModelExt) - 1));
            strModel.append(s_szLeftSuffix);
            int nLeftHandle;
            if (!AttachModelFile(pChar, &strModel, &nLeftHandle))
                return 0;
            strModel.resize(strModel.size() - (sizeof(s_szLeftSuffix) - 1));
            strModel.append(s_szRightSuffix);
        }
        else if (byKind == kWeaponGendered && nGender == 0)
        {
            strModel.resize(strModel.size() - (sizeof(s_szModelExt) - 1));
            strModel.append(s_szFemaleSuffix);
        }
    }
    int nHandle;
    if (!AttachModelFile(pChar, &strModel, &nHandle))
        return 0;

    if (bAttachEffects)
    {
        DWORD dwItemId = g_GlobalDataManager.GetItemIdByWideName(pszName);
        LVector<SItemOptionVariantRecord>::Type* pEffects = g_GlobalEffectManager.FindItemOptionVariants(dwItemId);
        if (pEffects)
        {
            ICompoundObj* pModel = pChar->m_pAnimation->m_pAnim;
            for (LVector<SItemOptionVariantRecord>::Type::iterator it = pEffects->begin(); it != pEffects->end(); ++it)
            {
                // ICompoundObj slot 51 takes its pointer arguments as words.
                pModel->ConfigurePaletteModifier(nHandle, reinterpret_cast<INT_PTR>(&it->strColumn2),
                                                 reinterpret_cast<INT_PTR>(&it->strColumn4),
                                                 reinterpret_cast<INT_PTR>(it->afColumn5), 1, it->fColumn3Percent, 0);
            }
        }
    }
    return 1;
}

// 0x9E3C40
BYTE EquipGearByLevelImpl(CICharactor* pChar, BYTE byRace, int nGender, int nLevel, int nArmorClass,
                          int nWeaponKind, int bRare)
{
    pChar->ClearState(kStateEquip);
    int nDegree = GetItemDegreeFromLevel(nLevel);

    wchar_t szRace[kRaceChars] = L"";
    switch (byRace)
    {
    case 0:
    case 3:
        swprintf_s(szRace, kRaceChars, L"CH");
        break;
    case 1:
        swprintf_s(szRace, kRaceChars, L"EU");
        break;
    default:
        if (!BSAssertDialog(kLineUnknownRace, s_szScriptObjFile, "NULL"))
            __debugbreak();
        break;
    }

    // The weapon: the highest existing degree.
    wchar_t szName[kNameChars];
    const LString* pAnimSet = NULL;
    for (int nTry = nDegree; nTry > 0; --nTry)
    {
        int nIndex = nWeaponKind - kFirstWeaponKind;
        if (nIndex >= 0 && nIndex < kWeaponKindCount)
        {
            const SWeaponKind& kind = s_aWeaponKinds[nIndex];
            swprintf_s(szName, kNameChars, bRare ? kind.pszRareFormat : kind.pszFormat, szRace, nTry);
            pAnimSet = kind.pAnimSet;
        }
        else
        {
            szName[0] = L'\0';
        }
        if (TryEquipItemByName(pChar, nGender, szName, bRare))
        {
            if (pAnimSet && (pChar->IsKindOf(&g_CICUserRuntimeClass) || pChar->IsKindOf(&g_CICCosRuntimeClass)))
                static_cast<CCObjCharacter*>(pChar->m_pAnimation)->m_pAnimationSetName = pAnimSet;
            break;
        }
    }

    // The armour set: every part at the highest existing degree.
    if (nArmorClass >= 0)
    {
        static LWString s_astrArmorParts[kArmorPartCount] =
        {
            L"CA", L"SA", L"BA", L"LA", L"AA", L"FA"     // off_D858FC .. off_D858D4
        };
        // The head part is the helmet (CA) or, on a coin flip, the hat (HA, off_D858CC), per call
        // (the original writes HA into the static for good).
        s_astrArmorParts[0].assign(rand() % 2 == 1 ? L"HA" : L"CA", 2);
        wchar_t chGender = nGender ? L'M' : L'W';
        for (int nPart = 0; nPart < kArmorPartCount; ++nPart)
        {
            for (int nTry = nDegree; nTry > 0; --nTry)
            {
                // Another armour class keeps the previous name (exact).
                switch (nArmorClass)
                {
                case 1:
                    swprintf_s(szName, kNameChars, L"ITEM_%s_%C_CLOTHES_%02d_%s_A", szRace, chGender, nTry,
                               s_astrArmorParts[nPart].c_str());
                    break;
                case 2:
                    swprintf_s(szName, kNameChars, L"ITEM_%s_%C_LIGHT_%02d_%s_A", szRace, chGender, nTry,
                               s_astrArmorParts[nPart].c_str());
                    break;
                case 3:
                    swprintf_s(szName, kNameChars, L"ITEM_%s_%C_HEAVY_%02d_%s_A", szRace, chGender, nTry,
                               s_astrArmorParts[nPart].c_str());
                    break;
                default:
                    break;
                }
                if (TryEquipItemByName(pChar, nGender, szName, 0))
                    break;
            }
        }
    }

    // A shield with the one-handed weapons (CH sword, blade, EU sword, staff).
    switch (nWeaponKind)
    {
    case 2:
    case 3:
    case 7:
    case 15:
        for (int nTry = nDegree; nTry > 0; --nTry)
        {
            swprintf_s(szName, kNameChars, bRare ? L"ITEM_%s_SHIELD_%02d_A_RARE" : L"ITEM_%s_SHIELD_%02d_A",
                       szRace, nTry);
            if (TryEquipItemByName(pChar, nGender, szName, bRare))
                break;
        }
        break;
    default:
        break;
    }

    if (pChar->IsExactKindOf(&g_CICScriptObjRuntimeClass))
        pChar->m_pAnimation->CCObjAnimation::RefreshAnimation();
    else
        pChar->m_pAnimation->RefreshAnimation();       // slot 8
    return pChar->TryEnterState(kStateEquip, 0);
}
