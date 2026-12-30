/**
 * @file NkPrecomputedLight.h
 * @brief La lumière précalculée configurable par scène : rebonds et ombres douces calculés une fois par le
 *        rendu lent, activables et de qualité réglable.
 * @details (19/12/2026) LA LUMIERE PRECALCULEE CONFIGURABLE, PAR SCENE (1 bis du temps reel). Rodolf, 17/12 17:12,
 *          « oui mais configurable » : la lumiere qui rebondit et les ombres douces des grandes sources, calculees UNE fois par
 *          scene par notre rendu lent ; activable ou non par scene, qualite reglable (echantillons, resolution), refaite a la
 *          demande quand la scene change, le temps reel pur restant disponible.
 *
 *          Les briques existaient (la carte de lumiere NkCarteLumiere, les sondes d'irradiance NkSondesIrradiance, les sondes de
 *          reflet NkSondesReflet, le fichier .nkcl a cle qui se recuit seul quand la scene change, NkRrMountProbes) mais seules
 *          les listes de NKCraft les reglaient, mot par mot. Ici : UN BLOC PAR SCENE, lu par le moteur, qu'une application
 *          (NKCraft, demain Unkeny et Noge) applique a sa cuisson.
 *
 *          LE BLOC, dans le .nkscene texte (celui du traceur et de NKCraft ; leurs lecteurs n'y lisent que `scene` et `partie`)
 *          :
 *              lumiere_precalculee
 *                  actif oui            # non (le defaut) : le temps reel pur, l'image d'avant au pixel
 *                  qualite haute        # brouillon | normale (le defaut) | haute, ou 0 | 1 | 2
 *                  refaire non          # oui : la cuisson est refaite, le fichier ignore (puis reecrit sous sa cle)
 *                  texel 0.03           # surcharges facultatives de la qualite : texel de la carte (m), rayons de la carte,
 *                  rayons 512           # rebonds des sondes et de la carte, pas des sondes (m), nombre de sondes de reflet
 *                  fichier E:/x/p.nkcl  # le fichier de la carte (sinon : la scene, son .nkscene remplace par .nkcl)
 *              fin
 *          ou sur une ligne : `lumiere_precalculee actif oui qualite haute fin`. Le MEME bloc en membre JSON (le .nkscene de
 *          Noge et d'Unkeny, NkSceneSerializer) : "lumiere_precalculee": {"actif": true, "qualite": "haute", "refaire": false}.
 *          Les virgules, les deux-points et les accolades ouvrantes separent ; « } » ou `fin` ferment le bloc ; `#` commente
 *          jusqu'a la fin de la ligne ; une valeur entre guillemets est un seul mot (un chemin « E:/... » garde ses
 *          deux-points).
 *
 *          LES QUALITES (NkRrQualitySettings) : `haute` redonne les reglages de la liste du hall et de la piece d'essai
 *          (sondes 0.5, carte_lumiere 0.03 512 96, carte_lumiere_lisse 12 0.3, sondes_reflet 16 64 1, traceur_rebonds 12).
 *
 *          QUI L'APPLIQUE : NKCraft (NkRealisticRender.cpp, BlocLumierePrecalculee) apres sa liste : un mot de la liste
 *          l'emporte sur le bloc, le bloc remplit le reste. Demain Unkeny et Noge : leur inspecteur de scene ecrit le bloc
 *          (NkRrWritePrecomputedLight), leur chargement le lit, NkRrQualitySettings + NkRrSetPrecompute reglent la cuisson
 *          (NkSdBake, NkClBake, NkSrBake), NkClReadBack est saute si `refaire`, NkRrMountProbes monte le resultat. Un bouton «
 *          refaire » remet `refaire non` apres la cuisson (sinon chaque lancement recuit). Le .nkcl porte deja sa cle : une
 *          scene qui change se recuit seule.
 *
 *          LA CONTRE-EPREUVE : NK_LUMIERE_PRECALCULEE_MUTATION=1 casse la lecture (le mot du bloc n'est plus reconnu) : le banc
 *          (NkRrBakedLightBench) doit passer au ROUGE, et une scene au bloc actif revient au temps reel pur.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKPRECOMPUTEDLIGHT_H__
#define __NKENTSEU_NKRENDERER_NKPRECOMPUTEDLIGHT_H__

#include "NKCore/NkTypes.h"
#include "NKRenderer/Tools/PathTracer/NkLightMap.h"
#include "NKRenderer/Tools/PathTracer/NkReflectionProbes.h"

namespace nkentseu {
	namespace renderer {

		/// @brief Qualité brouillon.
		constexpr int32 kNkLpBrouillon = 0;
		/// @brief Qualité normale.
		constexpr int32 kNkLpNormal = 1;
		/// @brief Qualité maximale.
		constexpr int32 kNkLpTop = 2;

		/// @brief LE BLOC « LUMIERE PRECALCULEE » D'UNE SCENE, tel qu'il est ecrit (les surcharges a zero : celles de
		///        la
		/// qualite)
		struct NkRrBakedLight {
				bool present = false; ///< un bloc a ete lu dans la scene
				int32 blocks = 0;	  ///< blocs lus (plus d'un : le dernier l'emporte, mot par mot ; a signaler)
				bool active = false;  ///< faux : le temps reel pur (rien n'est cuit, rien ne change)
				int32 quality = kNkLpNormal; ///< Qualité du calcul.
				bool redo =
					false;			 ///< la cuisson se refait meme si le fichier de sa cle existe (puis il est reecrit)
				float32 texel = 0.f; ///< metres par texel de la carte ; 0 : celui de la qualite
				int32 rays = 0;		 ///< rayons de l'indirect de la carte par point ; 0 : ceux de la qualite
				int32 rebonds = 0;	 ///< rebonds du traceur des sondes ; 0 : ceux de la qualite
				float32 pasSondes = 0.f; ///< pas de la grille des sondes (m) ; 0 : celui de la qualite
				int32 reflets = -1;		 ///< sondes de reflet ; -1 : celles de la qualite ; 0 : aucune
				char file[512] = {0};	 ///< le fichier de la carte ; vide : a cote de la scene
				int32 inconnus = 0;		 ///< mots du bloc non reconnus (a signaler, jamais une erreur)
		};

		/// @brief CE QU'UN BLOC ACTIF DEMANDE A LA CUISSON, qualite et surcharges resolues
		struct NkRrPrecomputeSettings {
				float32 pasSondes = 0.5f; ///< Écartement des sondes.
				int32 rebonds = 8; ///< ceux du traceur (NkTcSettings::rebonds, 8 par defaut)
				float32 texel = 0.04f; ///< Taille d'un texel de la carte de lumière.
				int32 rays = 128; ///< Rayons par texel.
				int32 tranchesMax = 96; ///< Nombre maximal de tranches de calcul.
				float32 lisse = 5.f; ///< Force du lissage.
				float32 lisseParDistance = 0.3f; ///< Lissage ajouté selon la distance.
				bool murs = false; ///< Vrai pour traiter les murs.
				bool aretes =
					false; ///< (21/12/2026) le lissage le long des joints (NkClSettings::aretes) : normale et haute
				int32 reflets = 0; ///< 0 : pas de sondes de reflet
				int32 reflectionRays = 64; ///< Rayons par réflexion.
				bool refletsEnergie = false; ///< Vrai pour calculer les reflets en énergie.
		};

		/// @brief Lit le bloc dans le TEXTE d'une scene (.nkscene texte ou JSON). Rend `b.present` ; sans bloc, `b`
		///        reste au
		/// defaut (inactif). Tout mot inconnu est compte dans `b.inconnus`, jamais une erreur.
		bool NkRrReadPrecomputedLight(const char *text, NkRrBakedLight &b);
		/// @brief Idem depuis le fichier de la scene ; faux s'il ne se lit pas ou n'a pas de bloc.
		bool NkRrReadPrecomputedLightFile(const char *scenePath, NkRrBakedLight &b);
		/// @brief Ecrit le bloc (texte du .nkscene ou membre JSON, sans virgule finale) ; rend la longueur ecrite (0 :
		///        trop
		/// court).
		usize NkRrWritePrecomputedLight(const NkRrBakedLight &b, bool json, char *dst, usize cap);
		/// @brief La qualite du bloc et ses surcharges resolues en reglages de cuisson.
		void NkRrQualitySettings(const NkRrBakedLight &b, NkRrPrecomputeSettings &r);
		/// @brief Pose les reglages resolus dans ceux de la carte et des sondes de reflet (les autres champs ne bougent
		///        pas).
		void NkRrSetPrecompute(const NkRrPrecomputeSettings &p, NkClSettings &map, NkSrSettings &reflets);
		/// @brief « brouillon », « normale », « haute » (« ? » hors bornes)
		const char *NkRrQualityName(int32 quality);
		/// @brief Le fichier de la carte : celui du bloc, sinon la scene dont l'extension .nkscene (ou .json) devient
		///        .nkcl.
		void NkRrPrecomputedMapPath(const NkRrBakedLight &b, const char *scenePath, char *dst, usize cap);

		/// @brief LE BANC (sans fenetre, sans carte graphique, sans cuisson) : lecture des deux formes, bloc absent et
		///        eteint
		/// (aucun effet), qualites, surcharges, aller-retour ecriture -> lecture, mots inconnus, chemin du fichier.
		/// Rend le nombre d'echecs. Contre-epreuve : NK_LUMIERE_PRECALCULEE_MUTATION=1, le banc doit etre ROUGE. Appele
		/// par Nogee
		/// (`--banc-lumiere-precalculee`), qui ne lie pas NKCraft.
		int32 NkRrBakedLightBench();

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKPRECOMPUTEDLIGHT_H__
