// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// NkVfxNoyau2D.h
// =============================================================================
// Description :
//   LE NOYAU SANS HÔTE des effets visuels (10/12/2026, lot 1 ; module NKVFXCore depuis le lot 2). Trois calculs
//   purs, que tout hôte peut appeler : un hôte léger (le dessin CPU), et NKVFX (le dessin complet, GPU) pour les
//   applications 3D.
//   - LA LUMIÈRE ÉMISE : des centaines de braises ne peuvent pas être des centaines de lumières (une carte de lumière
//     n'en garde que quelques dizaines). On les REGROUPE par cellules : un groupe = une lumière, au barycentre de l'énergie de ses
//     braises, de la somme de leur énergie. L'énergie est CONSERVÉE même quand le plafond de groupes mord : le groupe
//     écarté rejoint le groupe gardé le plus proche (une braise ne s'éteint pas parce qu'un compteur est plein).
//   - LA DISTORSION DE CHALEUR : un champ de déplacement borné dans un rectangle, NUL EXACTEMENT sur son bord (fondu
//     smoothstep), qui monte avec le temps. Le noyau ne sait pas ce qu'on déplace : sommets, UV ou pixels.
//   - LE RUBAN : une polyligne et des demi-largeurs deviennent deux bords (gauche, droite), onglets bornés ; les points
//     confondus sont sautés (aucun NaN).
//
// Caractéristiques :
//   - AUCUN hôte : ni scène, ni ECS, ni liste de dessin, ni GPU. NKCore (types) et NKMath seulement : c'est ce qui
//     permet à tout hôte de s'en servir sans rien tirer de graphique.
//   - DÉTERMINISTES : même entrée, mêmes octets en sortie (l'ordre des groupes est celui des cellules, pas celui de
//     l'arrivée des points).
//   - Aucune allocation : le travail tient dans des tableaux de taille fixe ; la sortie est fournie par l'appelant.
//
// Banc : tests/test_noyau.cpp (NKVFXCore_Tests, critères N1 à N7).
// =============================================================================

#pragma once

#ifndef __NKENTSEU_NKVFXCORE_NKVFXNOYAU2D_H__
#define __NKENTSEU_NKVFXCORE_NKVFXNOYAU2D_H__

#include "NKCore/NkTypes.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace vfx {

		// ---------------------------------------------------------------------
		// LA LUMIÈRE ÉMISE
		// ---------------------------------------------------------------------

		/// Une particule qui émet : sa position et l'énergie qu'elle donne (couleur linéaire x intensité, déjà pondérée
		/// par son alpha : une braise qui s'éteint donne moins).
		struct NkVfxEmission {
				float32 x = 0.f;
				float32 y = 0.f;
				float32 r = 0.f;
				float32 g = 0.f;
				float32 b = 0.f;
		};

		/// Un groupe de braises devenu UNE lumière.
		struct NkVfxGroupeLumiere {
				float32 x = 0.f;	 ///< barycentre de l'énergie
				float32 y = 0.f;
				float32 r = 0.f;	 ///< somme des énergies
				float32 g = 0.f;
				float32 b = 0.f;
				float32 poids = 0.f; ///< r + g + b : ce qui ordonne les groupes quand le plafond mord
				uint32 nb = 0u;		 ///< braises du groupe (fusions comprises)
				int32 cx = 0;		 ///< la cellule d'origine (ordre de sortie, stable)
				int32 cy = 0;
		};

		/// Le compte d'un regroupement : rien ne disparaît sans être compté.
		struct NkVfxBilanGroupes {
				uint32 points = 0u;		///< braises retenues (énergie > 0)
				uint32 groupes = 0u;	///< groupes rendus
				uint32 fusionnes = 0u;	///< groupes écartés par le plafond, versés dans le plus proche gardé
				uint32 debordes = 0u;	///< braises tombées hors du travail (plus de NK_VFX_GROUPES_TRAVAIL cellules)
		};

		/// Les cellules distinctes suivies à la fois ; au-delà, une braise rejoint le groupe le plus proche (comptée).
		constexpr uint32 NK_VFX_GROUPES_TRAVAIL = 64u;

		/// Regroupe `n` émissions par cellules carrées de `cellule` (même unité que les positions) et rend au plus `max`
		/// groupes dans `sortie`, rangés par cellule (cy puis cx). `conserver` faux : les groupes écartés par le plafond
		/// sont JETÉS (l'ancienne façon naïve ; seule la contre-épreuve du banc s'en sert). Rend le nombre de groupes.
		uint32 NkVfxRegrouperEmissions(const NkVfxEmission *pts, uint32 n, float32 cellule, NkVfxGroupeLumiere *sortie,
									   uint32 max, NkVfxBilanGroupes *bilan = nullptr, bool conserver = true) noexcept;

		// ---------------------------------------------------------------------
		// LA DISTORSION DE CHALEUR
		// ---------------------------------------------------------------------

		/// Une zone de distorsion, dans le repère où l'on déplace (par exemple l'écran de l'hôte, en pixels, y vers le BAS).
		struct NkVfxZoneDistorsion {
				float32 x0 = 0.f;		///< le rectangle [x0, x1] x [y0, y1] ; y1 est le BAS (le pied de la colonne chaude)
				float32 y0 = 0.f;
				float32 x1 = 0.f;
				float32 y1 = 0.f;
				float32 force = 0.f;	///< amplitude maximale du déplacement
				float32 longueur = 1.f; ///< longueur d'onde des ondulations
				float32 vitesse = 0.f;	///< vitesse de montée des ondulations (unités par seconde)
				float32 bord = 0.5f;	///< ]0, 1] : la part de la demi-largeur (et du haut) où le champ s'estompe
				float32 temps = 0.f;	///< secondes (l'horloge de l'hôte : pas fixe compté, jamais l'horloge murale)
				float32 phase = 0.f;	///< tirée de la graine : deux feux voisins ne battent pas ensemble
		};

		/// La phase d'une graine, [0, 2 pi[ (hachage entier : même graine, même phase sur toute machine).
		float32 NkVfxPhaseDeGraine(uint32 graine) noexcept;

		/// Vrai si le point est DANS le rectangle de la zone (bords compris).
		bool NkVfxDansZone(const NkVfxZoneDistorsion &z, float32 x, float32 y) noexcept;

		/// Le déplacement en (x, y). NUL hors du rectangle et EXACTEMENT nul sur son bord (smoothstep de 0 à 1) : une
		/// géométrie coupée le long du bord se recolle sans fissure. |d| <= 1,1 x force.
		math::NkVec2f NkVfxDecalageDistorsion(const NkVfxZoneDistorsion &z, float32 x, float32 y) noexcept;

		// ---------------------------------------------------------------------
		// LE RUBAN
		// ---------------------------------------------------------------------

		/// Le plafond des points d'un ruban construit en une fois.
		constexpr uint32 NK_VFX_RUBAN_POINTS_MAX = 64u;

		/// Les deux bords d'un ruban le long de `pts` (n points, du plus récent au plus ancien), de demi-largeur
		/// `demiLargeurs[i]` en chaque point. Un point confondu avec le précédent gardé (moins de 1e-6) est sauté ;
		/// `source[k]` (facultatif) dit de quel point d'entrée vient la sortie k. L'onglet d'un coude est borné à
		/// `ongletMax` fois la demi-largeur (un coude en épingle ne lance pas une pointe à l'infini). Rend le nombre de
		/// paires écrites (0 si moins de deux points distincts). Au plus NK_VFX_RUBAN_POINTS_MAX points lus.
		uint32 NkVfxConstruireRuban(const math::NkVec2f *pts, const float32 *demiLargeurs, uint32 n, float32 ongletMax,
									math::NkVec2f *gauche, math::NkVec2f *droite, uint32 *source = nullptr) noexcept;

	} // namespace vfx
} // namespace nkentseu

#endif // __NKENTSEU_NKVFXCORE_NKVFXNOYAU2D_H__
