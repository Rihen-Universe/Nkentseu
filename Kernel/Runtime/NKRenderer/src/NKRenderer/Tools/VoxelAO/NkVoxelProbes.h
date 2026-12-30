/**
 * @file NkVoxelProbes.h
 * @brief Les sondes remplies par la grille de voxels, pour qu'une pièce sans lumière précalculée ne sorte pas
 *        plus claire qu'avec.
 * @details Le défaut (Rodolf, 21/12 : « noge coter lumiere eteint n'est pas sombre ») : sans lumière précalculée, une pièce
 *          était PLUS claire qu'avec. Une case de la grille ne porte qu'UNE radiance ; un mur mince y a ses deux faces, et les
 *          cônes du nuanceur lisaient, du dedans, celle de la face au soleil ; les niveaux réduits de la grille y ajoutent le
 *          dehors entier.
 *
 *          Ici, une radiance PAR FACE (six sens par case : chaque côté du mur a la sienne) et des rayons qui suivent la grille
 *          case par case, sans filtrage : le premier mur touché arrête le rayon, et c'est le côté tourné vers lui qui répond.
 *            1. les triangles de la grille donnent les faces : leur aire, leur plan, leur albédo ;
 *            2. chaque face reçoit ses lumières (ombre par rayon), puis le ciel et les autres faces (`passes` rebonds) ;
 *            3. les sondes d'irradiance de NKRenderer (NkIrradianceProbes.h, le même volume, le même nuanceur NkSondes.glsli)
 *               sont remplies par ces rayons au lieu du traceur de chemins : quelques dizaines de millisecondes au lieu d'une
 *               cuisson.
 *          Tout est au processeur, en parallèle ; aucun nuanceur ne change.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKVOXELPROBES_H__
#define __NKENTSEU_NKRENDERER_NKVOXELPROBES_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Core/NkRendererTypes.h"
#include "NKRenderer/Tools/PathTracer/NkIrradianceProbes.h"

namespace nkentseu {
	namespace renderer {

		class NkVoxelAOSystem;

		/// @brief Les réglages du calcul des sondes par voxels.
		struct NkVxSettings {
				/// @brief Par sonde, au moins ; une petite grille en tire plus (rayBudget partagé entre ses sondes), 8
				///        fois au
				/// plus : à 512, la tache de soleil d'une pièce ne reçoit que quelques rayons et les murs se tachent.
				int32 rays = 512;
				float64 rayBudget = 12.0e6; ///< Budget de rayons.
				/// @brief Par face, le premier rebond (le ciel et le soleil renvoyé) ; la moitié à chaque rebond
				///        suivant, 64
				/// au moins.
				int32 faceRays = 128;
				uint32 passes = 8u; ///< le ciel et les rebonds
				bool radianceUnique =
					false; ///< LA MUTATION : une seule radiance par case, comme avant (la lumière traverse le mur)
				threading::NkThreadPool *group = nullptr; ///< les fils des boucles ; nul : le groupe global
				/// @brief (22/12/2026) LES SONDES DE REFLET de la lumière vive (Rodolf, 21/12 : « pourquoi l'espec
				/// métallique de la sphère est perdu en temps réel ? »). Sans elles, une surface polie ne reflète que
				/// la MOYENNE des sondes d'irradiance (un lobe en cosinus, la largeur de la pièce) : la boule d'or n'y
				/// montrait ni la baie, ni le cube, ni le sol, seulement la tache de la lampe. Ici, les sondes de
				/// reflet du traceur (NkReflectionProbes.h, le même nuanceur NkSondesReflet.glsli), mais remplies par
				/// les
				/// rayons de la grille, après les sondes d'irradiance, sans lampes (leur reflet net vient de la lumière
				/// directe). 0 : aucune, le chemin d'avant (NK_SONDES_REFLET_VIVES=0, la contre-épreuve).
				int32 reflets = 16;
				int32 reflectionRays =
					8; ///< par texel du niveau 0 : la grille ne fait pas de bruit, ils ne lissent que le bord des cases
				bool reflectionBlurBuckets =
					true; ///< NkSrSettings::flouSeaux ; faux (NK_SONDES_REFLET_FLOU=plein) : le flou entier, la preuve
				/// @brief La place reservee (NkSrSettings::completer) : les sondes vides la remplissent ; la texture de
				///        la
				/// lumiere vive en depend (NkRrLiveLight::Armer). NK_SONDES_REFLET_VIVES=n:m : n sondes placees, m
				/// reservees (la preuve que les vides ne se voient pas).
				int32 refletsReserve = 16;
				/// @brief (22/12/2026) LA MUTATION de la couverture au huitième de case (Face::couverture) : vrai, les
				/// quarts d'avant, au bit (NK_SONDES_COUVERTURE=quarts, la contre-épreuve).
				bool quarterCoverage = false;
		};

		/// @brief Les mesures du calcul.
		struct NkVxSummary {
				uint32 faces = 0; ///< Nombre de faces.
				/// @brief Durées des faces, des rebonds et des sondes, en millisecondes.
				float64 msFaces = 0.0, msRebonds = 0.0, msSondes = 0.0;
				float32 groundOutside[3] = {0.f, 0.f, 0.f}; ///< la radiance du sol au-delà de la grille
				NkSdStats sondes; ///< Mesures des sondes.
				/// @brief (22/12/2026) les sondes de reflet (NkVxSettings::reflets) : posées, côté du niveau 0, durée
				int32 reflets = 0, reflectionsSide = 0;
				float64 msReflets = 0.0; ///< Durée des reflets, en millisecondes.
				uint64 reflectionRays = 0; ///< Nombre de rayons de reflet.
		};

		/// @brief Le ciel que voit un rayon sorti de la grille par le haut, en radiance de la scène.
		struct NkVxSky {
				math::NkVec3f constante = {0.f, 0.f, 0.f}; ///< Couleur constante du ciel.
				/// @brief Ou une table (l x h, RVB à plat, la convention de NkHosekCielTable) : le ciel par direction.
				///        Vide :
				/// la constante.
				NkVector<float32> table;
				int32 l = 0, h = 0; ///< Largeur et hauteur de la carte du ciel.
				/// @brief Lit le ciel dans une direction.
				/// @param d Direction.
				/// @param rvb Reçoit la couleur.
				void Read(const float32 *d, float32 *rvb) const;
		};

		/// @brief La grille vue par un rayon.
		class NkVoxelRadii {
			public:
				/// @brief Les faces des triangles de `v` (après Build) et leur lumière. Faux : aucun triangle.
				bool Prepare(const NkVoxelAOSystem &v, const NkVector<NkLightDesc> &lumieres, const NkVxSky &ciel,
							  const NkVxSettings &r, NkVxSummary *b = nullptr);

				/// @brief Ce qu'un rayon a touché.
				struct Hit {
						float32 radiance[3] = {0.f, 0.f, 0.f}; ///< Lumière reçue.
						float32 distance = 0.f; ///< Distance parcourue.
						uint8 what = 2u; ///< 0 : une face vue de devant ; 1 : de dos ; 2 : le ciel (les codes de
										 ///< NkSdSettings::rayonsLot)
				};

				/// @brief Lance un rayon dans les voxels.
				/// @param o Origine.
				/// @param d Direction.
				/// @param loin Distance maximale.
				/// @param t Reçoit le résultat.
				void Draw(const float32 *o, const float32 *d, float32 loin, Hit &t) const;
				/// @brief La part de lumière qui passe de `o` jusqu'à `loin` mètres dans le sens `d`.
				float32 Free(const float32 *o, const float32 *d, float32 loin) const;

				/// @brief Le nombre de faces.
				/// @return Le compte.
				usize Faces() const noexcept {
					return mFaces.Size();
				}

			private:
				struct Face {
						float32 L[3] = {0.f, 0.f, 0.f};		 ///< la radiance réémise
						float32 direct[3] = {0.f, 0.f, 0.f}; ///< l'éclairement des lumières
						float32 n[3] = {0.f, 0.f, 0.f}, p[3] = {0.f, 0.f, 0.f}, albedo[3] = {0.f, 0.f, 0.f};
						float32 plan = 0.f, area = 0.f;
						// uint8 quarts = 0; ///< les quarts de la case que la face couvre : le bord d'une fenêtre à la
						// demi-case près (22/12/2026) au HUITIÈME de case (8 x 8, bit x + 8 y dans le plan de la face)
						// : les quarts comptaient couvert tout quart qu'un mur touche d'un bord ; une baie y perdait 13
						// % de son ciel, la tache de soleil 14 % de son aire, et la pièce vive sortait à 0,76 du
						// traceur. Le bord reste prudent (aucune fuite), à 1/16 de case au lieu de 1/4.
						uint64 coverage = 0;
				};

				template <typename F> void Echantillonner(const NkVoxelAOSystem &v, F &&f) const;
				template <typename F> void Walk(const float32 *o, const float32 *d, float32 loin, F &&f) const;
				void GroundOutside(NkVxSummary *b);
				bool Couvre(const Face &f, int32 sens, const int32 *c, const float32 *o, const float32 *d,
							float32 t) const;

				float32 mMn[3] = {0.f, 0.f, 0.f}, mMx[3] = {0.f, 0.f, 0.f}, mVs[3] = {1.f, 1.f, 1.f};
				int32 mRes[3] = {0, 0, 0};
				NkVector<uint8> mSens;		///< par case : quels sens (x+, x-, y+, y-, z+, z-) ont une face
				NkVector<uint8> mOpacity;	///< par case
				NkVector<uint32> mFirst; ///< par case : sa première face
				NkVector<Face> mFaces;
				NkVxSky mCiel;
				bool mSkyEnabled = true; ///< pendant les rebonds : la première passe seule reçoit le ciel
				float32 mSol[3] = {0.f, 0.f, 0.f};
				bool mQuarterCoverage = false; ///< (22/12/2026) NkVxSettings::quarterCoverage
		};

		/// @brief Remplit `volume` (la grille `g`) par les rayons de la grille de voxels.
		bool NkVxProbesBake(const NkVoxelAOSystem &v, const NkVector<NkLightDesc> &lumieres, const NkVxSky &ciel,
							const NkSdGrid &g, const NkVxSettings &r, NkSdVolume &volume, NkVxSummary *b = nullptr);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKVOXELPROBES_H__
