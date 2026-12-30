/**
 * @file NkImageSettings.h
 * @brief Les réglages d'image du temps réel, une seule description pour toutes les applications.
 * @details (21/12/2026) LES REGLAGES D'IMAGE, UNE SEULE DESCRIPTION POUR TOUTES LES APPLICATIONS. Rodolf, 21/12 :
 *          « le rendu temps reel quon cree aujourdhui et lutilise dans nkcraft est exactement le meme qui sera utiliser dans
 *          noge ».
 *
 *          Avant, NKCraft posait une quarantaine de reglages par ses propres fonctions (Viewport/NkDemo3D.cpp, Demo3DHostSet*),
 *          chacune avec ses bornes, et Noge avait les siens (Noge/Rendu/NkRenduNoge.cpp). La meme lumiere ne pouvait pas donner
 *          la meme image. Ici : UNE description (NkRrImageSettings), UNE configuration de creation (NkRrImageConfig), UNE
 *          fonction qui la pose dans le moteur (NkRrImageApply), avec UNE ecriture des bornes. NKCraft la remplit depuis son
 *          interface ; Noge depuis la scene : le fichier .nkimage, a cote du .nkscene, que NKCraft ecrit. Une valeur absente du
 *          fichier = la valeur par defaut d'ici, la meme des deux cotes.
 *
 *          LE NIVEAU (NkRrImageApplyLevel) : un telephone prend la MEME description, reduite ; ce n'est pas un autre chemin.
 *
 *          CE QUI N'Y EST PAS : la table d'etalonnage 33^3 (Demo3DHostSetEtalonnage) et la grille voxel de l'eclairage indirect.
 *
 *          LA CONTRE-EPREUVE : NK_IMAGE_COMMUNE_MUTATION=champ|defaut|main|bornes|niveau|soleil|cuit casse une etape ;
 *          NkRrImageSettingsBench (Nogee --banc-reglages-image) doit etre ROUGE.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKIMAGESETTINGS_H__
#define __NKENTSEU_NKRENDERER_NKIMAGESETTINGS_H__

#include "NKCore/NkTypes.h"
#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"

namespace nkentseu {
	namespace renderer {
		class NkRenderer;
		struct NkLightDesc;
		struct NkSceneContext;

		/// @brief LES REGLAGES D'IMAGE D'UNE SCENE. Les defauts sont ceux de NkRrImageConfig (la vue de NKCraft a sa
		/// creation).
		struct NkRrImageSettings {
				// ── LE CIEL ──
				/// @brief le modele, le soleil (direction, couleur, force), le trouble, les nuages, le sol, les lunes
				NkSkyParams ciel;
				bool cielVisible = false;					   ///< dessine derriere la scene (sans rapport avec `ibl`)
				float32 cielForce = 1.f;					   ///< la luminosite du ciel dessine
				float32 background[3] = {0.05f, 0.05f, 0.07f}; ///< la couleur derriere la scene, sans ciel
				bool soleilEclaire = false; ///< le soleil du ciel est une lumiere de la scene (NkRrImageSoleil)
				// ── L'AMBIANCE ──
				bool ibl = false;		///< elle vient du ciel ; faux : une couleur unie
				float32 iblForce = 0.f; ///< 0 a 2 ; la teinte porte le reste (NkRrComputeAmbient)
				float32 iblTint[3] = {1.f, 1.f, 1.f}; ///< Teinte de l'éclairage par image.

				/// @brief ── LES OMBRES DU SOLEIL ──
				struct ShadowSettings {
						float32 biaisNormal = 0.f; ///< en texels
						float32 biaisPente = 0.f; ///< Décalage selon la pente.
						float32 douceur = 0.005f; ///< Douceur.
						int32 quality = 4; ///< NkVSMShadowQuality : 0 dure, 1 PCF3, 2 PCF5, 3 Poisson, 4 PCSS
						uint32 cascades = 1; ///< Nombre de cascades.
						uint32 tile = 1024;				///< la premiere cascade, en pixels
						bool fittedToCasters = true; ///< la vue de NKCraft : la cascade couvre les porteurs d'ombre
						bool tightFit = false; ///< Vrai pour ajuster au plus près.
						bool bornes = false; ///< la cascade calee sur [mn, mx] (le batiment, pas son paysage)
						float32 mn[3] = {0.f, 0.f, 0.f}, mx[3] = {0.f, 0.f, 0.f}; ///< Boîte à couvrir.
				} shadows;

				/// @brief ── LE BROUILLARD ──
				struct FogSettings {
						bool active = false; ///< Vrai pour activer le brouillard.
						float32 color[3] = {0.5f, 0.6f, 0.7f}; ///< Couleur.
						float32 density = 0.f; ///< 0 : la loi lineaire, de `debut` a `fin`
						float32 begin = 100.f, end = 500.f; ///< Début et fin.
						/// @brief Base, épaisseur, souffle et vitesse.
						float32 base = 0.f, thickness = 0.f, souffle = 0.f, speed = 0.1f;
				} brume;

				/// @brief ── L'IMAGE : exposition et ses bornes, halo, occlusion d'ecran, lissage, reflets d'ecran,
				///        vignette,
				/// grain ──
				NkPostConfig post;
				/// @brief l'exposition locale : sa force (0 eteinte) ; negative : les deux contrastes bruts ci-dessous
				float32 expoLocaleForce = 0.f;
				/// @brief Exposition locale des hautes lumières et des ombres.
				float32 expoLocaleHautes = 0.f, localExposureShadows = 1.f;
				// ── LES REFLETS DES MATIERES ──
				bool reflectionF0 = false;		  ///< le poids F0 x A + B (NkRender3D::SetPoidsRefletF0)
				bool tracerBrdfTable = false; ///< la table (A, B) que le traceur integre
				/// @brief Construit les réglages par défaut.
				NkRrImageSettings();
		};

		/// @brief La configuration de creation du moteur, commune (la vue de NKCraft et l'image d'un jeu Noge).
		NkRendererConfig NkRrImageConfig(graphics::NkGraphicsApi api, uint32 width, uint32 height);

		/// @brief Les bornes de chaque valeur, une seule ecriture (NkRrImageApply les passe toujours).
		void NkRrImageClamp(NkRrImageSettings &d);

		/// @brief CE QU'ON POSE. Le ciel recuit ses cubes (un calcul au processeur) : jamais a chaque image.
		enum NkRrImagePart : uint32 {
			NK_RrImagePart_Post = 1u, ///< Post-traitements.
			NK_RrImagePart_Shadows = 2u, ///< Ombres.
			NK_RrImagePart_Ambiance = 4u, ///< l'IBL, le ciel dessine ou non, sa force
			NK_RrImagePart_Materials = 8u, ///< Matériaux.
			NK_RrImagePart_Local_Exposure = 16u, ///< Exposition locale.
			NK_RrImagePart_Sky = 32u, ///< Ciel.
			NK_RrImagePart_Background = 64u, ///< Fond.
			NK_RrImagePart_All = 127u ///< Toutes les parties.
		};

		/// @brief LA fonction qui pose les reglages dans le moteur.
		bool NkRrImageApply(NkRenderer *r, const NkRrImageSettings &d, uint32 parts = NK_RrImagePart_All);
		/// Relit du moteur ce qu'il expose (post, ombres, ambiance) ; le reste de `d` est garde.
		void NkRrImageRead(NkRenderer *r, NkRrImageSettings &d);

		/// @brief Le ciel tel qu'il se cuit dans les cubes d'eclairage : sans ce que seul le ciel dessine evalue
		///        (lunes,
		/// etoiles, vent).
		NkSkyParams NkRrImageBakedSky(const NkSkyParams &ciel);
		/// @brief Cuit le ciel dans le moteur.
		/// @param r Moteur.
		/// @param ciel Paramètres.
		/// @return Faux en cas d'échec.
		bool NkRrImageBakeSky(NkRenderer *r, const NkSkyParams &ciel);

		/// @brief Le soleil du ciel comme lumiere de la scene ; faux s'il n'eclaire pas.
		bool NkRrImageSoleil(const NkRrImageSettings &d, NkLightDesc &output);
		/// @brief Le brouillard dans le contexte de l'image.
		void NkRrImageBrume(const NkRrImageSettings &d, NkSceneContext &ctx);

		/// @brief UN NIVEAU de la meme description : 0 complet (rien ne change), 1 moyen, 2 telephone.
		enum class NkRrImageLevel : uint8 {
			NK_RrImageLevel_Full = 0, ///< Niveau complet.
			NK_RrImageLevel_Medium = 1, ///< Niveau moyen.
			NK_RrImageLevel_Phone = 2 ///< Niveau téléphone.
		};
		/// @brief Applique un niveau de qualité aux réglages.
		/// @param d Réglages, modifiés.
		/// @param n Niveau.
		void NkRrImageApplyLevel(NkRrImageSettings &d, NkRrImageLevel n);

		/// LE FICHIER .nkimage : du texte, une valeur par ligne, corrigeable a la main (« cle valeur [bits] » : les
		/// bits rendent le nombre exact ; si la valeur a ete changee a la main, c'est elle qui compte).
		void NkRrImagePath(const char *scenePath, char *dst, usize cap); ///< piece.nkscene -> piece.nkimage
		/// @brief Écrit les réglages sur disque.
		/// @param path Chemin.
		/// @param d Réglages.
		/// @return Faux en cas d'échec.
		bool NkRrImageWrite(const char *path, const NkRrImageSettings &d);

		/// @brief Le compte rendu d'une lecture de réglages.
		struct NkRrImageSummary {
				bool read = false; ///< Vrai si le fichier a été lu.
				int32 placedCount = 0, inconnues = 0; ///< des lignes comprises, des lignes dont le nom n'existe pas
		};

		/// @brief Relit les réglages.
		/// @param path Chemin.
		/// @param d Reçoit les réglages.
		/// @param b Reçoit le compte rendu.
		/// @return Faux en cas d'échec.
		bool NkRrImageReadFile(const char *path, NkRrImageSettings &d, NkRrImageSummary *b = nullptr);
		/// @brief Le nombre de champs differents (au bit) ; `total` : le nombre de champs decrits.
		int32 NkRrImageDeviations(const NkRrImageSettings &a, const NkRrImageSettings &b, int32 *total = nullptr);

		/// @brief LE BANC (sans fenetre, sans carte graphique) : rend le nombre d'echecs.
		int32 NkRrImageSettingsBench(const char *folder);
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKIMAGESETTINGS_H__
