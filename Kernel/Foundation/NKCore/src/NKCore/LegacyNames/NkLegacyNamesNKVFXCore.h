/**
 * @file NkLegacyNamesNKVFXCore.h
 * @brief Les anciens noms publics du module NKVFXCore, marqués obsolètes.
 * @details Morceau de NkLegacyNames.h, qui l'inclut. Généré par Tools/EnglishNaming/nk_compat_header.py :
 *          ne pas modifier à la main.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCORE_NKLEGACYNAMESNKVFXCORE_H__
#define __NKENTSEU_NKCORE_NKLEGACYNAMESNKVFXCORE_H__

#define NK_25D NK_VfxDimension_25D
#define NK_2D NK_VfxDimension_2D
#define NK_3D NK_VfxDimension_3D
#define NK_BOITE NK_VfxZone_Box
#define NK_DIFF_COURBE NK_DIFF_CURVE
#define NK_DIFF_SOUS NK_DIFF_SUB
#define NK_DOUCE NK_VfxShape_Soft
#define NK_LIGNE NK_VfxZone_Line
#define NK_LINEAIRE NK_VfxInterpolation_Linear
#define NK_LISSE NK_VfxInterpolation_Smooth
#define NK_MONDE NK_VfxSpace_World
#define NK_PALIER NK_VfxInterpolation_Step
#define NK_PLEINE NK_VfxShape_Solid
#define NK_RUBAN NK_VfxShape_Ribbon
#define NK_TRAIT NK_VfxShape_Streak
#define NK_VFX_APERCU_POINTS NK_VFX_PREVIEW_POINTS
#define NK_VFX_CHAMP_E NK_VFX_FIELD_E
#define NK_VFX_CHAMP_E2 NK_VFX_FIELD_E2
#define NK_VFX_CHAMP_S NK_VFX_FIELD_S
#define NK_VFX_CLES_MAX NK_VFX_KEYS_MAX
#define NK_VFX_DRAPEAU NK_VFX_FLAG
#define NK_VFX_EMETTEURS_MAX NK_VFX_EMITTERS_MAX
#define NK_VFX_EVENEMENTS_MAX NK_VFX_EVENTS_MAX
#define NK_VFX_GROUPES_TRAVAIL NK_VFX_WORKING_GROUPS
#define NK_VFX_NB NK_VFX_COUNT
#define NK_VFX_NOM_MAX NK_VFX_NAME_MAX
#define NK_VFX_PAS NK_VFX_STEP
#define NK_VFX_PAS_PAR_APPEL_MAX NK_VFX_STEPS_PER_CALL_MAX
#define NK_VFX_PLANCHE_COTE_MAX NK_VFX_FLIPBOOK_SIDE_MAX
#define NK_VFX_RUBAN_POINTS_MAX NK_VFX_RIBBON_POINTS_MAX
#define NK_VFX_SOUS_NOMBRE_MAX NK_VFX_SUB_COUNT_MAX
#define NkVfxBilanGroupes NkVfxGroupingStats
#define NkVfxBilanProducteur NkVfxProducerStats
#define NkVfxBoiteApercu NkVfxPreviewBox
#define NkVfxCle NkVfxKey
#define NkVfxCleCouleur NkVfxColorKey
#define NkVfxConstruireRuban NkVfxBuildRibbon
#define NkVfxCourbe NkVfxCurve
#define NkVfxCourbeValide NkVfxCurveValid
#define NkVfxDansZone NkVfxInZone
#define NkVfxDecalageDistorsion NkVfxDistortionOffset
#define NkVfxDecrire NkVfxDescribe
#define NkVfxDegrade NkVfxGradient
#define NkVfxDegradeValide NkVfxGradientValid
#define NkVfxEcrireTexte NkVfxWriteText
#define NkVfxEffetNeuf NkVfxNewEffect
#define NkVfxEmetteur NkVfxEmitter
#define NkVfxErreurFormat NkVfxFormatError
#define NkVfxEspace NkVfxSpace
#define NkVfxEvaluer NkVfxEvaluate
#define NkVfxForme NkVfxShape
#define NkVfxGroupeLumiere NkVfxLightGroup
#define NkVfxImageAuTemps NkVfxFrameAtTime
#define NkVfxImagesTotal NkVfxFrameCount
#define NkVfxImagesValide NkVfxFlipbookValid
#define NkVfxInstantane NkVfxSnapshot
#define NkVfxLireTexte NkVfxReadText
#define NkVfxModuleDistorsion NkVfxModuleDistortion
#define NkVfxModuleEclairage NkVfxModuleLighting
#define NkVfxModuleImages NkVfxModuleFlipbook
#define NkVfxModuleLumiere NkVfxModuleLight
#define NkVfxModuleSous NkVfxModuleSubEmitter
#define NkVfxModuleTrainee NkVfxModuleTrail
#define NkVfxModuleVent NkVfxModuleWind
#define NkVfxParticule NkVfxParticle
#define NkVfxPhaseDeGraine NkVfxSeedPhase
#define NkVfxPointApercu NkVfxPreviewPoint
#define NkVfxProducteur NkVfxProducer
#define NkVfxRectDeImage NkVfxFrameRectOf
#define NkVfxRectImage NkVfxFrameRect
#define NkVfxRegrouperEmissions NkVfxGroupEmissions
#define NkVfxResume NkVfxSummary
#define NkVfxResumer NkVfxSummarize
#define NkVfxSysteme NkVfxSystem
#define NkVfxZoneDistorsion NkVfxDistortionZone

#if defined(__clang__)
#pragma clang deprecated(NK_25D, "ancien nom, remplacé par NK_VfxDimension_25D")
#pragma clang deprecated(NK_2D, "ancien nom, remplacé par NK_VfxDimension_2D")
#pragma clang deprecated(NK_3D, "ancien nom, remplacé par NK_VfxDimension_3D")
#pragma clang deprecated(NK_BOITE, "ancien nom, remplacé par NK_VfxZone_Box")
#pragma clang deprecated(NK_DIFF_COURBE, "ancien nom, remplacé par NK_DIFF_CURVE")
#pragma clang deprecated(NK_DIFF_SOUS, "ancien nom, remplacé par NK_DIFF_SUB")
#pragma clang deprecated(NK_DOUCE, "ancien nom, remplacé par NK_VfxShape_Soft")
#pragma clang deprecated(NK_LIGNE, "ancien nom, remplacé par NK_VfxZone_Line")
#pragma clang deprecated(NK_LINEAIRE, "ancien nom, remplacé par NK_VfxInterpolation_Linear")
#pragma clang deprecated(NK_LISSE, "ancien nom, remplacé par NK_VfxInterpolation_Smooth")
#pragma clang deprecated(NK_MONDE, "ancien nom, remplacé par NK_VfxSpace_World")
#pragma clang deprecated(NK_PALIER, "ancien nom, remplacé par NK_VfxInterpolation_Step")
#pragma clang deprecated(NK_PLEINE, "ancien nom, remplacé par NK_VfxShape_Solid")
#pragma clang deprecated(NK_RUBAN, "ancien nom, remplacé par NK_VfxShape_Ribbon")
#pragma clang deprecated(NK_TRAIT, "ancien nom, remplacé par NK_VfxShape_Streak")
#pragma clang deprecated(NK_VFX_APERCU_POINTS, "ancien nom, remplacé par NK_VFX_PREVIEW_POINTS")
#pragma clang deprecated(NK_VFX_CHAMP_E, "ancien nom, remplacé par NK_VFX_FIELD_E")
#pragma clang deprecated(NK_VFX_CHAMP_E2, "ancien nom, remplacé par NK_VFX_FIELD_E2")
#pragma clang deprecated(NK_VFX_CHAMP_S, "ancien nom, remplacé par NK_VFX_FIELD_S")
#pragma clang deprecated(NK_VFX_CLES_MAX, "ancien nom, remplacé par NK_VFX_KEYS_MAX")
#pragma clang deprecated(NK_VFX_DRAPEAU, "ancien nom, remplacé par NK_VFX_FLAG")
#pragma clang deprecated(NK_VFX_EMETTEURS_MAX, "ancien nom, remplacé par NK_VFX_EMITTERS_MAX")
#pragma clang deprecated(NK_VFX_EVENEMENTS_MAX, "ancien nom, remplacé par NK_VFX_EVENTS_MAX")
#pragma clang deprecated(NK_VFX_GROUPES_TRAVAIL, "ancien nom, remplacé par NK_VFX_WORKING_GROUPS")
#pragma clang deprecated(NK_VFX_NB, "ancien nom, remplacé par NK_VFX_COUNT")
#pragma clang deprecated(NK_VFX_NOM_MAX, "ancien nom, remplacé par NK_VFX_NAME_MAX")
#pragma clang deprecated(NK_VFX_PAS, "ancien nom, remplacé par NK_VFX_STEP")
#pragma clang deprecated(NK_VFX_PAS_PAR_APPEL_MAX, "ancien nom, remplacé par NK_VFX_STEPS_PER_CALL_MAX")
#pragma clang deprecated(NK_VFX_PLANCHE_COTE_MAX, "ancien nom, remplacé par NK_VFX_FLIPBOOK_SIDE_MAX")
#pragma clang deprecated(NK_VFX_RUBAN_POINTS_MAX, "ancien nom, remplacé par NK_VFX_RIBBON_POINTS_MAX")
#pragma clang deprecated(NK_VFX_SOUS_NOMBRE_MAX, "ancien nom, remplacé par NK_VFX_SUB_COUNT_MAX")
#pragma clang deprecated(NkVfxBilanGroupes, "ancien nom, remplacé par NkVfxGroupingStats")
#pragma clang deprecated(NkVfxBilanProducteur, "ancien nom, remplacé par NkVfxProducerStats")
#pragma clang deprecated(NkVfxBoiteApercu, "ancien nom, remplacé par NkVfxPreviewBox")
#pragma clang deprecated(NkVfxCle, "ancien nom, remplacé par NkVfxKey")
#pragma clang deprecated(NkVfxCleCouleur, "ancien nom, remplacé par NkVfxColorKey")
#pragma clang deprecated(NkVfxConstruireRuban, "ancien nom, remplacé par NkVfxBuildRibbon")
#pragma clang deprecated(NkVfxCourbe, "ancien nom, remplacé par NkVfxCurve")
#pragma clang deprecated(NkVfxCourbeValide, "ancien nom, remplacé par NkVfxCurveValid")
#pragma clang deprecated(NkVfxDansZone, "ancien nom, remplacé par NkVfxInZone")
#pragma clang deprecated(NkVfxDecalageDistorsion, "ancien nom, remplacé par NkVfxDistortionOffset")
#pragma clang deprecated(NkVfxDecrire, "ancien nom, remplacé par NkVfxDescribe")
#pragma clang deprecated(NkVfxDegrade, "ancien nom, remplacé par NkVfxGradient")
#pragma clang deprecated(NkVfxDegradeValide, "ancien nom, remplacé par NkVfxGradientValid")
#pragma clang deprecated(NkVfxEcrireTexte, "ancien nom, remplacé par NkVfxWriteText")
#pragma clang deprecated(NkVfxEffetNeuf, "ancien nom, remplacé par NkVfxNewEffect")
#pragma clang deprecated(NkVfxEmetteur, "ancien nom, remplacé par NkVfxEmitter")
#pragma clang deprecated(NkVfxErreurFormat, "ancien nom, remplacé par NkVfxFormatError")
#pragma clang deprecated(NkVfxEspace, "ancien nom, remplacé par NkVfxSpace")
#pragma clang deprecated(NkVfxEvaluer, "ancien nom, remplacé par NkVfxEvaluate")
#pragma clang deprecated(NkVfxForme, "ancien nom, remplacé par NkVfxShape")
#pragma clang deprecated(NkVfxGroupeLumiere, "ancien nom, remplacé par NkVfxLightGroup")
#pragma clang deprecated(NkVfxImageAuTemps, "ancien nom, remplacé par NkVfxFrameAtTime")
#pragma clang deprecated(NkVfxImagesTotal, "ancien nom, remplacé par NkVfxFrameCount")
#pragma clang deprecated(NkVfxImagesValide, "ancien nom, remplacé par NkVfxFlipbookValid")
#pragma clang deprecated(NkVfxInstantane, "ancien nom, remplacé par NkVfxSnapshot")
#pragma clang deprecated(NkVfxLireTexte, "ancien nom, remplacé par NkVfxReadText")
#pragma clang deprecated(NkVfxModuleDistorsion, "ancien nom, remplacé par NkVfxModuleDistortion")
#pragma clang deprecated(NkVfxModuleEclairage, "ancien nom, remplacé par NkVfxModuleLighting")
#pragma clang deprecated(NkVfxModuleImages, "ancien nom, remplacé par NkVfxModuleFlipbook")
#pragma clang deprecated(NkVfxModuleLumiere, "ancien nom, remplacé par NkVfxModuleLight")
#pragma clang deprecated(NkVfxModuleSous, "ancien nom, remplacé par NkVfxModuleSubEmitter")
#pragma clang deprecated(NkVfxModuleTrainee, "ancien nom, remplacé par NkVfxModuleTrail")
#pragma clang deprecated(NkVfxModuleVent, "ancien nom, remplacé par NkVfxModuleWind")
#pragma clang deprecated(NkVfxParticule, "ancien nom, remplacé par NkVfxParticle")
#pragma clang deprecated(NkVfxPhaseDeGraine, "ancien nom, remplacé par NkVfxSeedPhase")
#pragma clang deprecated(NkVfxPointApercu, "ancien nom, remplacé par NkVfxPreviewPoint")
#pragma clang deprecated(NkVfxProducteur, "ancien nom, remplacé par NkVfxProducer")
#pragma clang deprecated(NkVfxRectDeImage, "ancien nom, remplacé par NkVfxFrameRectOf")
#pragma clang deprecated(NkVfxRectImage, "ancien nom, remplacé par NkVfxFrameRect")
#pragma clang deprecated(NkVfxRegrouperEmissions, "ancien nom, remplacé par NkVfxGroupEmissions")
#pragma clang deprecated(NkVfxResume, "ancien nom, remplacé par NkVfxSummary")
#pragma clang deprecated(NkVfxResumer, "ancien nom, remplacé par NkVfxSummarize")
#pragma clang deprecated(NkVfxSysteme, "ancien nom, remplacé par NkVfxSystem")
#pragma clang deprecated(NkVfxZoneDistorsion, "ancien nom, remplacé par NkVfxDistortionZone")
#endif

#endif // __NKENTSEU_NKCORE_NKLEGACYNAMESNKVFXCORE_H__
