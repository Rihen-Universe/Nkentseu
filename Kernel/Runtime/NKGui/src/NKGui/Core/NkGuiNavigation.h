//
// NkGuiNavigation.h
// =============================================================================
// Description :
//   La navigation AU FOCUS dans NKGui : passer d'un controle a l'autre avec
//   la croix ou le stick d'une manette (ou les fleches), l'activer avec un
//   bouton, fermer avec un autre. C'est ce qui rend un menu de jeu jouable
//   sans souris ni doigt -- a la manette, a la telecommande de television.
//
// Caracteristiques :
//   - ⚠️ DESACTIVEE PAR DEFAUT, et sans effet tant qu'on ne l'allume pas :
//     aucune application existante ne change de conduite.
//   - Elle ne demande RIEN aux widgets : elle lit le RELEVE de l'introspection
//     (NkGuiIntrospect.h), ou chaque controle depose deja sa nature, son id et
//     son rectangle. Un controle qui existe est donc navigable, sans une
//     ligne dans NkGuiWidgets.cpp.
//   - Elle AGIT par le seul canal public, `ctx.input` -- le meme que remplit
//     toute application depuis ses evenements : le controle focalise recoit
//     un pointeur virtuel en son centre (il s'affiche donc SURVOLE, avec le
//     rendu de survol qu'il a deja), et l'activation est un clic complet
//     (position, appui, relachement) sur trois images, parce que NKGui
//     resout le survol avec une image de retard (hotIdPrev).
//   - Deplacement SPATIAL : le plus proche dans la direction demandee (ecart
//     dans l'axe + deux fois l'ecart de travers), comme les menus de console.
//
// Usage (une fois par image, AVANT ctx.BeginFrame, apres les evenements) :
//     nav.actif = true;                         // une fois
//     NkGuiNavAvancer(ctx, nav, direction, activer, annuler);
//     ctx.BeginFrame(dt); ... widgets ... NkGuiNavDessiner(ctx, nav); ctx.EndFrame();
//   `direction` vient de la croix, du stick ou des fleches (avec la
//   repetition que l'application veut) ; `activer` du bouton Sud, `annuler`
//   de l'Est. La souris qui bouge rend la main : NkGuiNavSourisBougee(nav).
//
// Auteur   : Rihen
// Copyright: (c) 2024-2026 Rihen. Tous droits reserves.
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUINAVIGATION_H__
#define __NKENTSEU_NKGUI_NKGUINAVIGATION_H__

#include "NKGui/NkGuiExport.h"
#include "NKGui/Core/NkGuiTypes.h"

namespace nkentseu {
	namespace nkgui {

		struct NkGuiContext;

		/**
		 * @brief Direction demandée à la navigation au focus pour une image.
		 * @ingroup NKGuiCore
		 * @note `Aucune` : le focus reste où il est.
		 */
		enum class NkGuiNavDirection : uint8 { Aucune = 0, Haut, Bas, Gauche, Droite };

		/**
		 * @brief État de la navigation au focus (manette, flèches, télécommande), tenu par l'application.
		 * @ingroup NKGuiCore
		 * @note Éteinte par défaut (`actif` faux) : aucune application ne change de conduite sans l'allumer.
		 */
		struct NKENTSEU_NKGUI_CLASS_EXPORT NkGuiNavigation {
				/** @brief Navigation allumée. ⚠️ Faux par défaut : rien ne se passe tant qu'on ne l'allume pas. */
				bool actif = false;
				/** @brief Le contrôle focalisé (id de sa note dans l'introspection) ; NKGUI_ID_NONE = aucun encore. */
				NkGuiId focus = NKGUI_ID_NONE;
				/** @brief Rectangle du contrôle focalisé, relevé à l'image d'avant, en pixels de la vue. */
				NkRect focusRect = {0.f, 0.f, 0.f, 0.f};
				/** @brief Le pointeur virtuel est posé ; repasse à faux dès que la souris bouge. */
				bool pilote = false;
				/** @brief Activation en cours : 0 rien, 1 viser, 2 appuyer, 3 relâcher (une étape par image). */
				int32 phase = 0;
				/** @brief Annulation en cours : Échap posé une image, relâché la suivante. */
				bool echapPose = false;
		};

		/**
		 * @brief Avance la navigation d'une image : déplace le focus, puis active ou annule.
		 * @param ctx Le contexte NKGui ; la navigation agit par son `input` (pointeur virtuel, clic, Échap).
		 * @param nav L'état de navigation de l'application, mis à jour.
		 * @param direction La direction demandée (croix, stick ou flèches, avec la répétition voulue par l'application).
		 * @param activer Vrai pour activer le contrôle focalisé (bouton Sud) : un clic complet sur trois images.
		 * @param annuler Vrai pour annuler (bouton Est) : un Échap posé puis relâché.
		 * @note À appeler une fois par image, AVANT `BeginFrame` et après les événements. Sans effet si `nav.actif` est
		 *       faux.
		 */
		NKENTSEU_NKGUI_API void NkGuiNavAvancer(NkGuiContext &ctx, NkGuiNavigation &nav, NkGuiNavDirection direction,
												bool activer, bool annuler) noexcept;

		/**
		 * @brief Dessine le cadre du focus dans la surimpression.
		 * @param ctx Le contexte NKGui, entre `BeginFrame` et `EndFrame`.
		 * @param nav L'état de navigation, lu seulement.
		 * @note Sans effet si la navigation est éteinte, non pilotée ou sans focus.
		 */
		NKENTSEU_NKGUI_API void NkGuiNavDessiner(NkGuiContext &ctx, const NkGuiNavigation &nav) noexcept;

		/**
		 * @brief Rend la main à la souris : le pointeur virtuel s'efface et une activation en cours s'arrête.
		 * @param nav L'état de navigation, mis à jour (`pilote` faux, `phase` à 0 ; le focus est gardé).
		 * @note À appeler quand la vraie souris a bougé.
		 */
		NKENTSEU_NKGUI_API void NkGuiNavSourisBougee(NkGuiNavigation &nav) noexcept;

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUINAVIGATION_H__
