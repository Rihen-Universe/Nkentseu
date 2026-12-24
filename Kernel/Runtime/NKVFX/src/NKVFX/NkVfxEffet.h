// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxEffet.h
// =============================================================================
// Description :
//   UN EFFET .nkvfx DANS LE RENDU 3D (24/12/2026, nogee-materiaux-1 ; L1 de l'éditeur d'effets de Nogee, et
//   « l'adaptateur ECS de Noge » du lot 4 de Tests/agents_14-10/PLAN_vfx.md). Le producteur sans hôte de NKVFXCore
//   (NkVfxProducteur : pas fixe de 1/60 s, déterministe au bit, courbes, images, sous-émetteurs) devient le STOCKAGE
//   d'un émetteur de NkVFXSystem (NkEmitterDesc::store). À chaque pas du rendu, ses particules sont posées dans le
//   plan de l'effet, puis tirées par le dessin commun des particules (un enregistrement NkParticleInstance de 24
//   octets par particule : rien de neuf côté nuanceurs).
//   - Le PLAN : un .nkvfx « dimension=2d » est plat. Son x va sur `axeX`, son y (vers le haut, comme NkVfxApercu.h)
//     sur `axeY`, autour de l'origine : la position de l'émetteur si `lirePosition` est donné (l'hôte la lit dans sa
//     NkEmitterDesc, que SetEmitterPos tient à jour), sinon `origine`. La 2.5D et la 3D viennent au lot 5 du plan.
//   - Les UNITÉS du .nkvfx sont prises comme des mètres (le feu : rayon 0,18, taille 0,42, vitesse 0,5 à 1,2).
//   - La COULEUR : 0xRRGGBBAA du producteur, rangée en RGBA8 (le rouge dans l'octet bas), comme le stockage CPU.
//   - CE QUE CET EN-TÊTE TIRE : NkParticleStore.h seul, ni NkVFXSystem.h (ses dépendances, NKSerialization et
//     NKStream, ne sont pas celles de NKVFX), ni rien de NKVFXCore (la règle de NKVFX.jenga : un consommateur qui liste
//     ses chemins à la main, Noge.jenga, n'a rien à changer). La description 3D qui va avec (débit 0, plafond,
//     mélange) est remplie par l'hôte à partir de NkVfxEffetInfo.
//
// Banc : tests/test_effet_nkvfx.cpp (NKVFX_Tests, critères E1 à E4, contre-épreuve NK_WS_MUTATION=vfx-effet-plan).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFX_NKVFXEFFET_H__
#define __NKENTSEU_NKVFX_NKVFXEFFET_H__

#include "NKCore/NkTypes.h"
#include "NKRenderer/Tools/VFX/NkParticleStore.h"

namespace nkentseu {
	namespace vfx {

		/// Ce que la lecture d'un effet a trouvé (ou pourquoi elle a échoué).
		struct NkVfxEffetInfo {
				uint32 plafond = 0u;		  ///< les particules vivantes au plus, tous émetteurs confondus
				uint32 emetteurs = 0u;		  ///< le nombre d'émetteurs du système
				bool additif = false;		  ///< au moins un émetteur additif : le mélange de l'émetteur 3D
				uint32 ligneErreur = 0u;	  ///< la ligne fautive du texte (1 = la première ; 0 : aucune)
				const char *raison = nullptr; ///< pourquoi le texte est refusé (chaîne statique) ; nul s'il est lu
		};

		/// Lit la position de l'émetteur dans sa description (l'hôte, qui voit NkEmitterDesc, la fournit).
		using NkVfxLirePosition = math::NkVec3f (*)(const renderer::NkEmitterDesc &d);

		/// Le plan de l'effet dans le monde.
		struct NkVfxPlan {
				math::NkVec3f origine = {0.f, 0.f, 0.f}; ///< sans `lirePosition`
				math::NkVec3f axeX = {1.f, 0.f, 0.f};
				math::NkVec3f axeY = {0.f, 1.f, 0.f};
				NkVfxLirePosition lirePosition = nullptr;
		};

		/// Lit le texte d'un .nkvfx (`taille` octets, zéro final non exigé) et crée le stockage qui le joue dans `plan`.
		/// Alloué par memory::NkGetDefaultAllocator() : à poser dans NkEmitterDesc::store (NkVFXSystem le prend, Init, et
		/// le détruit avec l'émetteur). Nul si le texte est refusé ; `info` dit pourquoi.
		renderer::NkIParticleStore *NkVfxCreerStockageEffet(const char *texte, uint32 taille, const NkVfxPlan &plan,
															 NkVfxEffetInfo *info = nullptr) noexcept;

		/// Pour les bancs, sans device ni NkVFXSystem : un pas du stockage (démarré au premier appel), l'origine du plan
		/// étant `plan.origine`. Le même code que Step, hors la lecture de la position.
		void NkVfxAvancerEffet(renderer::NkIParticleStore *s, float32 dt) noexcept;

		/// Pour les bancs : les enregistrements bâtis au dernier pas (bâtis même sans device), et le nombre de pas faits.
		/// `s` doit venir de NkVfxCreerStockageEffet.
		const renderer::NkParticleInstance *NkVfxInstancesEffet(const renderer::NkIParticleStore *s, uint32 &nombre,
																uint32 *pas = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFX_NKVFXEFFET_H__
