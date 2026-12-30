/**
 * @file NkIrradianceProbes.h
 * @brief Les sondes d'irradiance cuites par le traceur : une grille régulière, deux cartes octaédriques de
 *        8 x 8 texels par sonde.
 * @details Rodolf (10/11) : « oui » a l'eclairage par sondes avant le lancer materiel.
 *          Une grille reguliere de sondes sur la scene ; chaque sonde lance des rayons du
 *          traceur de chemins (NkTcProbeRays : la lumiere multiple, le ciel, le soleil et
 *          les sources aux impacts) et garde deux cartes OCTAEDRIQUES de 8 x 8 texels :
 *            - l'irradiance E(n) = integrale de L(w) max(0, n.w) dw (RGB ; a = la PART DU CIEL
 *              S(n), ponderee en cosinus, dans [0, 1] -- le temps reel y fond le terme de ciel
 *              dehors ; -1 si la sonde est enfermee dans un mur : trop de rayons frappent
 *              l'arriere des surfaces) ;
 *            - la visibilite : moyenne et moyenne du carre de la distance au premier impact,
 *              autour de chaque direction (lobe cos^32) ; b = la part du ciel de toute la
 *              sphere (« dedans / dehors », constante sur la carte). Le temps reel en tire une borne de
 *              Chebyshev : une sonde que la geometrie cache du point ne l'eclaire pas -- c'est
 *              ce qui empeche la lumiere de traverser un mur fin (Majercik et al. 2019,
 *              « Dynamic Diffuse Global Illumination with Ray-Traced Irradiance Fields »).
 *          LE VOLUME : une texture 3D RGBA16F, largeur nx x 10, hauteur nz x 10, profondeur
 *          2 x ny (tranche 2j : irradiance de la couche j, 2j+1 : visibilite) ; chaque carte
 *          a un texel de bord (repli octaedrique) pour le filtrage bilineaire. Le nuanceur
 *          qui la lit : Resources/NKRenderer/Shaders/Include/NkSondes.glsli (MEMES conventions :
 *          octaedre replie sur l'axe Y, plan (x, z)).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKIRRADIANCEPROBES_H__
#define __NKENTSEU_NKRENDERER_NKIRRADIANCEPROBES_H__

#include "NKCore/NkTypes.h"
#include "NKCore/NkAtomic.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Tools/PathTracer/NkPathTracerCore.h"

namespace nkentseu {
	namespace threading {
		class NkThreadPool;
	}

	namespace renderer {

		constexpr int32 kSdTexels = 8;			 ///< texels interieurs par cote d'une carte
		constexpr int32 kSdTile = kSdTexels + 2; ///< avec le bord d'un texel

		/// @brief La grille des sondes d'éclairement.
		struct NkSdGrid {
				float32 origin[3] = {0.f, 0.f, 0.f}; ///< position de la sonde (0, 0, 0)
				float32 pas = 1.f;					  ///< metres entre deux sondes
				int32 nx = 2, ny = 2, nz = 2; ///< Nombre de sondes par axe.
		};

		/// @brief Les réglages du calcul des sondes.
		struct NkSdSettings {
				int32 rays = 768;			   ///< rayons par sonde
				float32 backThreshold = 0.25f; ///< au-dela de cette part de rayons « de dos », la sonde est eteinte
				NkTcSettings tracer;		   ///< rebonds, ecretage, contre-epreuves du traceur
				/// @brief (18/11/2026) LA CUISSON PROGRESSIVE (plan, etape 5, brique 1). Tout a nul : la
				/// cuisson d'avant, au bit. `prio` : les sondes les plus proches de ce point (l'oeil) sont cuites
				/// d'abord. `depart` : le volume d'avant (memes W, H, D) ; les sondes pas encore recuites le gardent
				/// (sinon zero). `publication` : a la frontiere des lots, si le fil de l'image a pose 1, la cuisson
				/// pose
				/// 2 (le volume est coherent) ; le fil de l'image prend 2 -> 3 (CompareExchange), monte le volume,
				/// remet
				/// 0. Sans reponse en 0,5 s, la cuisson reprend 2 -> 0 (jamais de blocage a la fermeture). Une autre
				/// valeur (-1) : plus rien.
				const float32 *prio = nullptr;
				const NkVector<uint16> *start = nullptr; ///< Valeurs de départ, nul sans départ.
				NkAtomic<int32> *publication = nullptr; ///< Compteur publié pendant le calcul.
				int32 *faites = nullptr; ///< ecrit avant chaque publication : le nombre de sondes deja recuites
				/// @brief (19/11/2026) ETAPE 5, BRIQUE 3 : les rayons d'un LOT de sondes par un autre traceur
				/// (la carte : renderer::NkTcSondesGPU) ; la reduction en texels reste celle du processeur. Nul : le
				/// processeur, le chemin d'avant au bit. Un refus : le processeur fait la suite de la cuisson.
				bool (*batchRays)(const float32 *orig3, int32 m, const float32 *dirs, int32 n, const uint64 *graines,
								  float32 dmax, const NkTcSettings &r, float32 *rad3, float32 *dist, uint8 *dos,
								  uint64 *rays) = nullptr;
				/// @brief (19/11/2026) BRIQUE 3, SUITE : le LOT ENTIER sur la carte -- directions, rayons ET
				/// reduction en texels (renderer::NkTcSondesLotGPU) ; par sonde : origine, dmax, la rotation de ses
				/// directions (quaternion) et sa graine ; en retour kSdTexels^2 x 8 flottants. Passe avant batchRays ;
				/// un refus : batchRays ou le processeur font la suite. Nul : rien ne change (au bit).
				bool (*cardBatch)(const float32 *probe8, const uint64 *graines, int32 m, int32 n, float32 backThreshold,
								  bool mutation, const NkTcSettings &r, float32 *texels8, uint64 *rays) = nullptr;
		};

		/// @brief Les mesures du calcul des sondes.
		struct NkSdStats {
				float64 ms = 0.0; ///< Durée, en millisecondes.
				uint64 rays = 0; ///< Nombre de rayons.
				int32 sondes = 0, eteintes = 0; ///< Sondes calculées et sondes éteintes.
		};

		/// @brief Le volume des sondes calculées.
		struct NkSdVolume {
				NkSdGrid grid; ///< La grille.
				int32 W = 0, H = 0, D = 0; ///< Dimensions du volume.
				NkVector<uint16> texels; ///< W x H x D x 4 demi-flottants (RGBA16F)
				/// @brief (09/12/2026) les sondes de REFLET rangees en fin de volume, 2 tranches chacune
				///        (NkReflectionProbes.h) ;
				/// 0 : aucune
				int32 reflets = 0;
		};

		/// @brief Pose une grille reguliere sur la boite [mn, mx] : un pas d'au moins `pasMin`, elargi
		/// jusqu'a tenir dans `budget` sondes et dans les bornes d'une texture 3D (2048).
		bool NkSdPlace(const float32 mn[3], const float32 mx[3], float32 pasMin, int32 budget, NkSdGrid &g);

		/// @brief Les dimensions du volume de cette grille (W, H, D), celles que NkSdBake remplit.
		void NkSdDimensions(const NkSdGrid &g, NkSdVolume &v);

		/// @brief Cuit le volume sur la scene PREPAREE du traceur (NkTcPrepare), en parallele sur `groupe`
		/// (nullptr : le groupe global ; un groupe a part pour une cuisson en tache de fond).
		bool NkSdBake(const NkSdGrid &g, const NkSdSettings &r, NkSdVolume &v, NkSdStats *st,
					  threading::NkThreadPool *group = nullptr);

		/// @brief Lecture d'un texel (convertie en flottants) : `tranche` 0 irradiance, 1 visibilite.
		void NkSdTexel(const NkSdVolume &v, int32 ix, int32 iy, int32 iz, int32 slice, int32 tx, int32 ty,
					   float32 out[4]);

		/// @brief L'octaedre (replie sur Y, plan (x, z)) : direction -> [-1, 1]^2 et retour.
		void NkSdOctEncoder(const float32 d[3], float32 p[2]);
		/// @brief Décode une direction rangée sur un octaèdre.
		/// @param p Les deux coordonnées.
		/// @param d Reçoit la direction.
		void NkSdOctDecoder(const float32 p[2], float32 d[3]);

		/// @brief Conversion flottant -> demi-flottant (arrondi au plus proche) et retour.
		uint16 NkSdToHalf(float32 f);
		/// @brief Convertit un réel sur 16 bits.
		/// @param h La valeur.
		/// @return Le réel.
		float32 NkSdFromHalf(uint16 h);

		/// @brief Banc sans scene externe (octaedre, demi-flottants, four blanc, mur) ; rend le nombre
		/// d'echecs. ATTENTION : il remplace la scene preparee du traceur.
		int32 NkSdBench();

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKIRRADIANCEPROBES_H__
