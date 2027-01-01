/**
 * @file NkReflectionProbes.h
 * @brief Les sondes de reflet cuites par le traceur : la radiance nette de toutes les directions et la
 *        distance de ce qui est vu, pour les surfaces polies.
 * @details Les sondes d'irradiance (NkIrradianceProbes.h) donnent a une surface polie la MOYENNE de ce que son reflet voit :
 *          8 x 8 texels par sonde, un lobe de la largeur d'une piece. Ni les baies, ni les lampes, ni le sol eclaire ne s'y
 *          lisent ; un marbre poli sort mat, un metal prend la teinte du jardin.
 *          Ici, quelques sondes (une douzaine par piece) gardent la RADIANCE de toutes les directions, nette, et la DISTANCE de
 *          ce qu'elles voient. Le nuanceur (Resources/NKRenderer/Shaders/Include/NkSondesReflet.glsli) lance le rayon reflechi
 *          DANS ces images (McGuire et al. 2017) : il avance le long du rayon, compare la distance a la sonde a celle qu'elle a
 *          gardee, et lit la radiance du point touche. Le reflet est donc a sa place (la parallaxe), et son flou suit la
 *          rugosite ET la distance du point touche. LA LOI EST CELLE DU TRACEUR apres un rebond brillant : les surfaces
 *          eclairees et le ciel par les rayons, les LAMPES (des spheres ponctuelles, qu'aucun rayon ne touche) par leur
 *          intensite, posees dans l'image a leur place si la sonde les voit. LE RANGEMENT : 2 tranches par sonde, AJOUTEES au
 *          volume des sondes apres la carte de lumiere (memes W et H) : aucune liaison de plus. Tranche paire : le niveau 0 (N
 *          x N texels, octaedre, bord d'un texel) ; tranche impaire : les niveaux 1 a kSrLevels - 1 (N / 2^k), puis la place de
 *          la sonde. rgb = radiance ; a = 1 / distance (m).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKREFLECTIONPROBES_H__
#define __NKENTSEU_NKRENDERER_NKREFLECTIONPROBES_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Tools/PathTracer/NkSceneArchviz.h"
#include "NKRenderer/Tools/PathTracer/NkIrradianceProbes.h"

namespace nkentseu {
	namespace renderer {

		constexpr int32 kSrLevels = 6; ///< niveaux de flou, le net compris
		constexpr int32 kSrMax = 32;   ///< sondes au plus (la boucle du nuanceur)

		/**
		 * @brief Les réglages des sondes de reflet : nombre, rayons, part de ciel, dégagement, yeux, et les
		 *        options datées (énergie des pics, lampes, flou par seaux, complément).
		 */
		struct NkSrSettings {
				int32 number = 16; ///< sondes demandees
				int32 rays = 64;   ///< rayons par texel du niveau 0
				float32 cielMax =
					0.25f; ///< au-dela de cette part de ciel, une place est DEHORS : pas de sonde de reflet
				float32 degage = 0.35f; ///< metres libres autour d'une sonde
				NkVector<float32> yeux; ///< trois flottants par oeil : les vues, les etapes d'une visite
				/// @brief (15/12/2026) L'ENERGIE DES PICS. L'indirect d'un mur arrive par de rares rayons tres clairs
				///        (la
				/// tache de soleil, 2 % de la sphere) : borner chaque texel a six fois la moyenne de ses autres rayons
				/// en jetait les deux tiers (boule d'or de la piece d'essai : 0,39 du traceur). Vrai : ce que la borne
				/// retire est rendu aux texels voisins (un pave du seizieme de la carte), sans point brillant ni perte.
				/// Faux (le defaut) : comme avant, au bit.
				bool energie = false;
				/// @brief (22/12/2026) LES LAMPES POSEES DANS L'IMAGE (NkTcSources, la scene du traceur). Vrai (le
				///        defaut) :
				/// comme avant, au bit. Faux : aucune, et la scene du traceur n'est pas lue -- les sondes de la lumiere
				/// vive (NkVxProbesBake) : leurs lampes sont celles de l'image, dont le reflet net vient deja de la
				/// lumiere directe.
				bool lampes = true;
				/// @brief (22/12/2026) LE FLOU DES NIVEAUX PAR SEAUX : les memes poids, la meme coupe, sans lire toute
				///        la
				/// source pour chaque texel (2,2 s -> quelques dixiemes pour 16 sondes de cote 192). Faux (le defaut) :
				/// comme avant, au bit.
				bool blurBuckets = false;
				/// @brief (22/12/2026) TOUJOURS min(completer, kSrMax) sondes au moins : celles que la piece n'a pas
				///        placees
				/// sont vides, loin et aveugles (le nuanceur ne les prend jamais) ; la taille du volume ne depend alors
				/// que de la grille, et la lumiere vive cree sa texture au chargement. 0 (le defaut) : les seules
				/// placees, comme avant, au bit.
				int32 complete = 0;
				/// @brief (01/01/2027) LA LAMPE COLLEE A LA SONDE, en metres. Une lampe est posee dans l'image avec
				///        l'eclairement qu'elle donne A LA SONDE (intensite / distance^2) ; les surfaces qui la lisent
				///        sont plus loin d'elle. A 20 cm d'une barre de spots, la sonde la rendait cent fois trop vive
				///        pour un plafond a 2 m (hall : trainees claires). La distance comptee ne descend pas sous cette
				///        valeur. 0 (le defaut) : la distance vraie, comme avant, au bit.
				float32 lampNear = 0.f;
		};

		/**
		 * @brief Le compte rendu d'une cuisson : durée, rayons, candidates, sondes posées, côté, lampes vues.
		 */
		struct NkSrStats {
				float64 ms = 0.0; ///< Durée, en millisecondes.
				uint64 rays = 0; ///< Nombre de rayons.
				int32 candidates = 0, sondes = 0, side = 0; ///< Sondes candidates, retenues et côté de chaque sonde.
				int32 seenLamps = 0; ///< lampes posees, toutes sondes confondues
		};

		/**
		 * @brief Le cote N du niveau 0 dans des tranches W x H.
		 * @param W La largeur des tranches.
		 * @param H La hauteur des tranches.
		 * @return Un multiple de 32, 256 au plus ; 0 si les tranches sont trop petites.
		 */
		int32 NkSrSide(int32 W, int32 H);

		/**
		 * @brief Choisit les places des sondes de reflet.
		 *
		 * Les sondes d'irradiance allumees, dedans, degagees, que les yeux voient ou voient par un relais ; les
		 * plus eloignees les unes des autres, plus serrees pres des yeux.
		 * @param v Le volume des sondes d'irradiance.
		 * @param r Les réglages.
		 * @param pos Reçoit les places, 3 flottants par sonde.
		 * @param candidates Reçoit le nombre de places candidates (peut être nul).
		 * @return Le nombre de places choisies.
		 */
		int32 NkSrPlace(const NkSdVolume &v, const NkSrSettings &r, NkVector<float32> &pos,
						 int32 *candidates = nullptr);

		/**
		 * @brief Cuit les sondes de reflet sur la scene PREPAREE du traceur et les ajoute au volume (`v.D` et
		 *        `v.reflets` grandissent), avec les lampes de cette scene (NkTcSources).
		 * @param r Les réglages des sondes de reflet.
		 * @param sondes Les réglages des sondes d'irradiance.
		 * @param batchRays Comme NkClBake : le traceur de la carte graphique ; nul ou refusé, le processeur.
		 * @param v Le volume, qui grandit.
		 * @param st Reçoit le compte rendu (peut être nul).
		 * @param group Le groupe de fils de calcul (peut être nul).
		 * @return false si les réglages ou le volume ne conviennent pas (aucune tranche, volume déjà doté de
		 *         reflets, trop de tranches), si aucune place n'est choisie, ou si un lot échoue.
		 */
		bool NkSrBake(const NkSrSettings &r, const NkSdSettings &sondes,
					  bool (*batchRays)(const float32 *, int32, const float32 *, int32, const uint64 *, float32,
										const NkTcSettings &, float32 *, float32 *, uint8 *, uint64 *),
					  NkSdVolume &v, NkSrStats *st, threading::NkThreadPool *group = nullptr);

		/**
		 * @brief Écrit les sondes de reflet dans un fichier (comme NkClWrite).
		 * @param path Le chemin du fichier.
		 * @param key La clé de la carte de lumière (NkClKey), mêlée aux réglages d'ici.
		 * @param r Les réglages.
		 * @param v Le volume, qui doit porter des reflets.
		 * @return false si le chemin est vide, si le volume n'a pas de reflets, ou si l'écriture échoue.
		 */
		bool NkSrWrite(const char *path, uint64 key, const NkSrSettings &r, const NkSdVolume &v);
		/**
		 * @brief Relit les sondes de reflet d'un fichier (comme NkClReadBack).
		 * @param path Le chemin du fichier.
		 * @param key La clé de la carte de lumière (NkClKey), mêlée aux réglages d'ici.
		 * @param r Les réglages.
		 * @param v Le volume, sans reflets encore, qui les reçoit.
		 * @return false si le fichier manque, ou si son en-tête, sa clé ou sa taille ne correspondent pas.
		 */
		bool NkSrReadBack(const char *path, uint64 key, const NkSrSettings &r, NkSdVolume &v);

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKREFLECTIONPROBES_H__
