/**
 * @file NkVfxEffect.h
 * @brief Un effet .nkvfx dans le rendu 3D : le producteur de NKVFXCore devient le stockage d'un émetteur.
 * @details (24/12/2026 ; L1 de l'éditeur d'effets de Nogee, et « l'adaptateur ECS de Noge » du
 *          lot 4 du plan des effets.) Le producteur sans hôte de NKVFXCore (NkVfxProducer : pas fixe de 1/60 s,
 *          déterministe au bit, courbes, images, sous-émetteurs) devient le STOCKAGE d'un émetteur de NkVFXSystem
 *          (NkEmitterDesc::store). À chaque pas du rendu, ses particules sont posées dans le plan de l'effet, puis
 *          tirées par le dessin commun des particules (un enregistrement NkParticleInstance de 24 octets par
 *          particule : rien de neuf côté nuanceurs).
 *          - Le PLAN : un .nkvfx « dimension=2d » est plat. Son x va sur `axisX`, son y (vers le haut, comme
 *            NkVfxPreview.h) sur `axisY`, autour de l'origine : la position de l'émetteur si `readPosition` est donné
 *            (l'hôte la lit dans sa NkEmitterDesc, que SetEmitterPos tient à jour), sinon `origin`. La 2.5D et la 3D
 *            viennent au lot 5 du plan.
 *          - Les UNITÉS du .nkvfx sont prises comme des mètres (le feu : rayon 0,18, taille 0,42, vitesse 0,5 à 1,2).
 *          - La COULEUR : 0xRRGGBBAA du producteur, rangée en RGBA8 (le rouge dans l'octet bas), comme le stockage
 *            CPU.
 *          - CE QUE CET EN-TÊTE TIRE : NkParticleStore.h seul, ni NkVFXSystem.h (ses dépendances, NKSerialization et
 *            NKStream, ne sont pas celles de NKVFX), ni rien de NKVFXCore (la règle de NKVFX.jenga : un consommateur
 *            qui liste ses chemins à la main, Noge.jenga, n'a rien à changer). La description 3D qui va avec (débit 0,
 *            plafond, mélange) est remplie par l'hôte à partir de NkVfxEffectInfo.
 * @note Banc : tests/test_nkvfx_effect.cpp (NKVFX_Tests, critères E1 à E4, contre-épreuve
 *       NK_WS_MUTATION=vfx-effet-plan).
 * @ingroup NKVFX
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKVFX_NKVFXEFFECT_H__
#define __NKENTSEU_NKVFX_NKVFXEFFECT_H__

#include "NKCore/NkTypes.h"
#include "NKRenderer/Tools/VFX/NkParticleStore.h"

namespace nkentseu {
	namespace vfx {

		/**
		 * @struct NkVfxEffectInfo
		 * @brief Ce que la lecture d'un effet a trouvé (ou pourquoi elle a échoué).
		 */
		struct NkVfxEffectInfo {
				uint32 cap = 0u;			  ///< les particules vivantes au plus, tous émetteurs confondus
				uint32 emitters = 0u;		  ///< le nombre d'émetteurs du système
				bool additive = false;		  ///< au moins un émetteur additif : le mélange de l'émetteur 3D
				uint32 errorLine = 0u;		  ///< la ligne fautive du texte (1 = la première ; 0 : aucune)
				const char *reason = nullptr; ///< pourquoi le texte est refusé (chaîne statique) ; nul s'il est lu
		};

		/**
		 * @typedef NkVfxReadPosition
		 * @brief Lit la position de l'émetteur dans sa description (l'hôte, qui voit NkEmitterDesc, la fournit).
		 */
		using NkVfxReadPosition = math::NkVec3f (*)(const renderer::NkEmitterDesc &d);

		/**
		 * @struct NkVfxPlane
		 * @brief Le plan de l'effet dans le monde.
		 */
		struct NkVfxPlane {
				math::NkVec3f origin = {0.f, 0.f, 0.f}; ///< sans `readPosition`
				math::NkVec3f axisX = {1.f, 0.f, 0.f}; ///< premier axe du plan dans le monde
				math::NkVec3f axisY = {0.f, 1.f, 0.f}; ///< second axe du plan dans le monde
				NkVfxReadPosition readPosition = nullptr; ///< lit la position d'un émetteur ; nul : on part de `origin`
		};

		/**
		 * @fn NkVfxCreateEffectStore
		 * @brief Lit le texte d'un .nkvfx (`size` octets, zéro final non exigé) et crée le stockage qui le joue dans
		 *        `plane`.
		 * @param text Le texte du .nkvfx.
		 * @param size Sa longueur en octets.
		 * @param plane Le plan de l'effet dans le monde.
		 * @param info Reçoit ce que la lecture a trouvé, ou pourquoi elle a échoué, s'il est fourni.
		 * @return Le stockage, alloué par memory::NkGetDefaultAllocator() : à poser dans NkEmitterDesc::store
		 *         (NkVFXSystem le prend, Init, et le détruit avec l'émetteur). Nul si le texte est refusé ; `info` dit
		 *         pourquoi.
		 */
		renderer::NkIParticleStore *NkVfxCreateEffectStore(const char *text, uint32 size, const NkVfxPlane &plane,
														   NkVfxEffectInfo *info = nullptr) noexcept;

		/**
		 * @fn NkVfxAdvanceEffect
		 * @brief Pour les bancs, sans device ni NkVFXSystem : un pas du stockage (démarré au premier appel), l'origine
		 *        du plan étant `plane.origin`. Le même code que Step, hors la lecture de la position.
		 * @param s Le stockage, venu de NkVfxCreateEffectStore.
		 * @param dt Le temps écoulé, en secondes.
		 */
		void NkVfxAdvanceEffect(renderer::NkIParticleStore *s, float32 dt) noexcept;

		/**
		 * @fn NkVfxEffectInstances
		 * @brief Pour les bancs : les enregistrements bâtis au dernier pas (bâtis même sans device), et le nombre de
		 * pas faits.
		 * @param s Le stockage ; il doit venir de NkVfxCreateEffectStore.
		 * @param count Reçoit le nombre d'enregistrements.
		 * @param steps Reçoit le nombre de pas faits, s'il est fourni.
		 * @return Les enregistrements du dernier pas.
		 */
		const renderer::NkParticleInstance *NkVfxEffectInstances(const renderer::NkIParticleStore *s, uint32 &count,
																 uint32 *steps = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFX_NKVFXEFFECT_H__
