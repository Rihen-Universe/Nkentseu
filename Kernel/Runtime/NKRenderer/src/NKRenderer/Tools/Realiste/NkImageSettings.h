// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKIMAGESETTINGS_H__
#define __NKENTSEU_NKRENDERER_NKIMAGESETTINGS_H__
/**
 * @file NkImageSettings.h
 * @brief Les réglages d'image du temps réel, une seule description pour toutes les applications.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkImageSettings.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (21/12/2026) LES REGLAGES D'IMAGE, UNE SEULE DESCRIPTION POUR TOUTES LES APPLICATIONS. Rodolf, 21/12 :
// « le rendu temps reel quon cree aujourdhui et lutilise dans nkcraft est exactement le meme qui sera utiliser dans
// noge ».
//
// Avant, NKCraft posait une quarantaine de reglages par ses propres fonctions (Viewport/NkDemo3D.cpp, Demo3DHostSet*),
// chacune avec ses bornes, et Noge avait les siens (Noge/Rendu/NkRenduNoge.cpp). La meme lumiere ne pouvait pas donner
// la meme image. Ici : UNE description (NkRrImageSettings), UNE configuration de creation (NkRrImageConfig), UNE
// fonction qui la pose dans le moteur (NkRrImageAppliquer), avec UNE ecriture des bornes. NKCraft la remplit depuis son
// interface ; Noge depuis la scene : le fichier .nkimage, a cote du .nkscene, que NKCraft ecrit. Une valeur absente du
// fichier = la valeur par defaut d'ici, la meme des deux cotes.
//
// LE NIVEAU (NkRrImageNiveau) : un telephone prend la MEME description, reduite ; ce n'est pas un autre chemin.
//
// CE QUI N'Y EST PAS : la table d'etalonnage 33^3 (Demo3DHostSetEtalonnage) et la grille voxel de l'eclairage indirect.
//
// LA CONTRE-EPREUVE : NK_IMAGE_COMMUNE_MUTATION=champ|defaut|main|bornes|niveau|soleil|cuit casse une etape ;
// NkRrImageSettingsBench (Nogee --banc-reglages-image) doit etre ROUGE.
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"
#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"

namespace nkentseu {
	namespace renderer {
		class NkRenderer;
		struct NkLightDesc;
		struct NkSceneContext;

		/// LES REGLAGES D'IMAGE D'UNE SCENE. Les defauts sont ceux de NkRrImageConfig (la vue de NKCraft a sa
		/// creation).
		struct NkRrImageSettings {
				// ── LE CIEL ──
				/// le modele, le soleil (direction, couleur, force), le trouble, les nuages, le sol, les lunes
				NkSkyParams ciel;
				bool cielVisible = false;					   ///< dessine derriere la scene (sans rapport avec `ibl`)
				float32 cielForce = 1.f;					   ///< la luminosite du ciel dessine
				float32 background[3] = {0.05f, 0.05f, 0.07f}; ///< la couleur derriere la scene, sans ciel
				bool soleilEclaire = false; ///< le soleil du ciel est une lumiere de la scene (NkRrImageSoleil)
				// ── L'AMBIANCE ──
				bool ibl = false;		///< elle vient du ciel ; faux : une couleur unie
				float32 iblForce = 0.f; ///< 0 a 2 ; la teinte porte le reste (NkRrCalculerAmbiant)
				float32 iblTeinte[3] = {1.f, 1.f, 1.f};

				// ── LES OMBRES DU SOLEIL ──
				struct ShadowSettings {
						float32 biaisNormal = 0.f; ///< en texels
						float32 biaisPente = 0.f;
						float32 douceur = 0.005f;
						int32 qualite = 4; ///< NkVSMShadowQuality : 0 dure, 1 PCF3, 2 PCF5, 3 Poisson, 4 PCSS
						uint32 cascades = 1;
						uint32 tile = 1024;				///< la premiere cascade, en pixels
						bool ajusteeAuxPorteurs = true; ///< la vue de NKCraft : la cascade couvre les porteurs d'ombre
						bool ajustementSerre = false;
						bool bornes = false; ///< la cascade calee sur [mn, mx] (le batiment, pas son paysage)
						float32 mn[3] = {0.f, 0.f, 0.f}, mx[3] = {0.f, 0.f, 0.f};
				} ombres;

				// ── LE BROUILLARD ──
				struct FogSettings {
						bool active = false;
						float32 color[3] = {0.5f, 0.6f, 0.7f};
						float32 densite = 0.f; ///< 0 : la loi lineaire, de `debut` a `fin`
						float32 begin = 100.f, end = 500.f;
						float32 base = 0.f, epaisseur = 0.f, souffle = 0.f, vitesse = 0.1f;
				} brume;

				// ── L'IMAGE : exposition et ses bornes, halo, occlusion d'ecran, lissage, reflets d'ecran, vignette,
				// grain ──
				NkPostConfig post;
				/// l'exposition locale : sa force (0 eteinte) ; negative : les deux contrastes bruts ci-dessous
				float32 expoLocaleForce = 0.f;
				float32 expoLocaleHautes = 0.f, expoLocaleOmbres = 1.f;
				// ── LES REFLETS DES MATIERES ──
				bool refletF0 = false;		  ///< le poids F0 x A + B (NkRender3D::SetPoidsRefletF0)
				bool tracerBrdfTable = false; ///< la table (A, B) que le traceur integre
				NkRrImageSettings();
		};

		/// La configuration de creation du moteur, commune (la vue de NKCraft et l'image d'un jeu Noge).
		NkRendererConfig NkRrImageConfig(graphics::NkGraphicsApi api, uint32 width, uint32 height);

		/// Les bornes de chaque valeur, une seule ecriture (NkRrImageAppliquer les passe toujours).
		void NkRrImageClamp(NkRrImageSettings &d);

		/// CE QU'ON POSE. Le ciel recuit ses cubes (un calcul au processeur) : jamais a chaque image.
		enum NkRrImagePart : uint32 {
			NK_RrImagePart_Post = 1u,
			NK_RrImagePart_Shadows = 2u,
			NK_RrImagePart_Ambiance = 4u, ///< l'IBL, le ciel dessine ou non, sa force
			NK_RrImagePart_Materials = 8u,
			NK_RrImagePart_Local_Exposure = 16u,
			NK_RrImagePart_Sky = 32u,
			NK_RrImagePart_Background = 64u,
			NK_RrImagePart_All = 127u
		};

		/// LA fonction qui pose les reglages dans le moteur.
		bool NkRrImageAppliquer(NkRenderer *r, const NkRrImageSettings &d, uint32 parts = NK_RrImagePart_All);
		/// Relit du moteur ce qu'il expose (post, ombres, ambiance) ; le reste de `d` est garde.
		void NkRrImageRead(NkRenderer *r, NkRrImageSettings &d);

		/// Le ciel tel qu'il se cuit dans les cubes d'eclairage : sans ce que seul le ciel dessine evalue (lunes,
		/// etoiles, vent).
		NkSkyParams NkRrImageCielCuit(const NkSkyParams &ciel);
		bool NkRrImageBakeSky(NkRenderer *r, const NkSkyParams &ciel);

		/// Le soleil du ciel comme lumiere de la scene ; faux s'il n'eclaire pas.
		bool NkRrImageSoleil(const NkRrImageSettings &d, NkLightDesc &output);
		/// Le brouillard dans le contexte de l'image.
		void NkRrImageBrume(const NkRrImageSettings &d, NkSceneContext &ctx);

		/// UN NIVEAU de la meme description : 0 complet (rien ne change), 1 moyen, 2 telephone.
		enum class NkRrImageLevel : uint8 {
			NK_RrImageLevel_Full = 0,
			NK_RrImageLevel_Medium = 1,
			NK_RrImageLevel_Phone = 2
		};
		void NkRrImageNiveau(NkRrImageSettings &d, NkRrImageLevel n);

		/// LE FICHIER .nkimage : du texte, une valeur par ligne, corrigeable a la main (« cle valeur [bits] » : les
		/// bits rendent le nombre exact ; si la valeur a ete changee a la main, c'est elle qui compte).
		void NkRrImagePath(const char *scenePath, char *dst, usize cap); ///< piece.nkscene -> piece.nkimage
		bool NkRrImageWrite(const char *path, const NkRrImageSettings &d);

		struct NkRrImageSummary {
				bool lue = false;
				int32 posees = 0, inconnues = 0; ///< des lignes comprises, des lignes dont le nom n'existe pas
		};

		bool NkRrImageReadFile(const char *path, NkRrImageSettings &d, NkRrImageSummary *b = nullptr);
		/// Le nombre de champs differents (au bit) ; `total` : le nombre de champs decrits.
		int32 NkRrImageDeviations(const NkRrImageSettings &a, const NkRrImageSettings &b, int32 *total = nullptr);

		/// LE BANC (sans fenetre, sans carte graphique) : rend le nombre d'echecs.
		int32 NkRrImageSettingsBench(const char *folder);
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKIMAGESETTINGS_H__
