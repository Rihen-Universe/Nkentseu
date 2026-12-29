// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
//
// NkLegacyNames.h
// =============================================================================
// Description :
//   Les anciens noms publics de Nkentseu (avant les noms en anglais), marqués obsolètes, pour une version.
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
/**
 * @file NkLegacyNames.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les anciens noms publics de Nkentseu (avant les noms en anglais), marqués obsolètes, pour une version.
 * @ingroup NKCore
 *
 * Un projet écrit avec les anciens noms inclut cet en-tête EN PREMIER (ou le passe par -include) : il compile
 * et chaque ancien nom employé avertit (clang : -Wdeprecated-pragma), le temps de migrer avec l'outil de
 * migration. Aucun code de Nkentseu ne l'inclut. Couverts : les anciens noms préfixés (Nk, NK_, NKENTSEU_, nk)
 * qui n'ont qu'un nouveau nom et ne nomment plus rien dans le moteur ; les autres (sans préfixe, ambigus)
 * relèvent de l'outil de migration. Les noms sont rangés par module dans LegacyNames/.
 *
 * Généré par Tools/EnglishNaming/nk_compat_header.py depuis les tables de renommage : ne pas modifier à la main.
 * 4434 noms ; écartés : 153 ambigus, 21 encore employés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMES_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMES_H__

#include "LegacyNames/NkLegacyNamesNKAnima.h"
#include "LegacyNames/NkLegacyNamesNKAudio.h"
#include "LegacyNames/NkLegacyNamesNKBlueprint.h"
#include "LegacyNames/NkLegacyNamesNKCamera.h"
#include "LegacyNames/NkLegacyNamesNKCanvas.h"
#include "LegacyNames/NkLegacyNamesNKCollision.h"
#include "LegacyNames/NkLegacyNamesNKContainers.h"
#include "LegacyNames/NkLegacyNamesNKConverse.h"
#include "LegacyNames/NkLegacyNamesNKCore.h"
#include "LegacyNames/NkLegacyNamesNKECS.h"
#include "LegacyNames/NkLegacyNamesNKEditorKit.h"
#include "LegacyNames/NkLegacyNamesNKEvent.h"
#include "LegacyNames/NkLegacyNamesNKFileSystem.h"
#include "LegacyNames/NkLegacyNamesNKFont.h"
#include "LegacyNames/NkLegacyNamesNKGeometry.h"
#include "LegacyNames/NkLegacyNamesNKGraph.h"
#include "LegacyNames/NkLegacyNamesNKGui.h"
#include "LegacyNames/NkLegacyNamesNKGuiInteractTest.h"
#include "LegacyNames/NkLegacyNamesNKImage.h"
#include "LegacyNames/NkLegacyNamesNKLogger.h"
#include "LegacyNames/NkLegacyNamesNKMath.h"
#include "LegacyNames/NkLegacyNamesNKMedia.h"
#include "LegacyNames/NkLegacyNamesNKMemory.h"
#include "LegacyNames/NkLegacyNamesNKNetwork.h"
#include "LegacyNames/NkLegacyNamesNKPhysics.h"
#include "LegacyNames/NkLegacyNamesNKPlan.h"
#include "LegacyNames/NkLegacyNamesNKPlatform.h"
#include "LegacyNames/NkLegacyNamesNKRHI.h"
#include "LegacyNames/NkLegacyNamesNKReflection.h"
#include "LegacyNames/NkLegacyNamesNKRendererValues.h"
#include "LegacyNames/NkLegacyNamesNKRendererSymbols.h"
#include "LegacyNames/NkLegacyNamesNKSL.h"
#include "LegacyNames/NkLegacyNamesNKScripting.h"
#include "LegacyNames/NkLegacyNamesNKSerialization.h"
#include "LegacyNames/NkLegacyNamesNKThreading.h"
#include "LegacyNames/NkLegacyNamesNKTime.h"
#include "LegacyNames/NkLegacyNamesNKUI.h"
#include "LegacyNames/NkLegacyNamesNKVFX.h"
#include "LegacyNames/NkLegacyNamesNKVFXCore.h"
#include "LegacyNames/NkLegacyNamesNKWindow.h"
#include "LegacyNames/NkLegacyNamesNKXR.h"

#if !defined(__clang__) && (defined(__GNUC__) || defined(_MSC_VER))
// Ni GCC ni MSVC ne marquent une macro obsolète à chaque emploi : un seul avertissement, à l'inclusion.
#pragma message("NkLegacyNames.h : anciens noms de Nkentseu, obsolètes ; migrer avec l'outil de migration")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMES_H__
