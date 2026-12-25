// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
/**
 * @file NkReglagesImage.h
 * @brief Les réglages d'image du temps réel, une seule description pour toutes les applications.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkReglagesImage.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (21/12/2026, rendu-tr-socle-18) LES REGLAGES D'IMAGE, UNE SEULE DESCRIPTION POUR TOUTES LES APPLICATIONS. Rodolf, 21/12 :
// « le rendu temps reel quon cree aujourdhui et lutilise dans nkcraft est exactement le meme qui sera utiliser dans noge ».
//
// Avant, NKCraft posait une quarantaine de reglages par ses propres fonctions (Viewport/NkDemo3D.cpp, Demo3DHostSet*), chacune
// avec ses bornes, et Noge avait les siens (Noge/Rendu/NkRenduNoge.cpp). La meme lumiere ne pouvait pas donner la meme image.
// Ici : UNE description (NkRrReglagesImage), UNE configuration de creation (NkRrImageConfig), UNE fonction qui la pose dans le
// moteur (NkRrImageAppliquer), avec UNE ecriture des bornes. NKCraft la remplit depuis son interface ; Noge depuis la scene :
// le fichier .nkimage, a cote du .nkscene, que NKCraft ecrit. Une valeur absente du fichier = la valeur par defaut d'ici,
// la meme des deux cotes.
//
// LE NIVEAU (NkRrImageNiveau) : un telephone prend la MEME description, reduite ; ce n'est pas un autre chemin.
//
// CE QUI N'Y EST PAS : la table d'etalonnage 33^3 (Demo3DHostSetEtalonnage) et la grille voxel de l'eclairage indirect.
//
// LA CONTRE-EPREUVE : NK_IMAGE_COMMUNE_MUTATION=champ|defaut|main|bornes|niveau|soleil|cuit casse une etape ;
// NkRrBancReglagesImage (Nogee --banc-reglages-image) doit etre ROUGE.
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"
#include "NKRenderer/Core/NkRendererConfig.h"
#include "NKRenderer/Tools/Environment/NkEnvironmentSystem.h"

namespace nkentseu {
	namespace renderer {
		class NkRenderer;
		struct NkLightDesc;
		struct NkSceneContext;

		/// LES REGLAGES D'IMAGE D'UNE SCENE. Les defauts sont ceux de NkRrImageConfig (la vue de NKCraft a sa creation).
		struct NkRrReglagesImage {
				// ── LE CIEL ──
				/// le modele, le soleil (direction, couleur, force), le trouble, les nuages, le sol, les lunes
				NkSkyParams ciel;
				bool cielVisible = false;	 ///< dessine derriere la scene (sans rapport avec `ibl`)
				float32 cielForce = 1.f;	 ///< la luminosite du ciel dessine
				float32 fond[3] = {0.05f, 0.05f, 0.07f}; ///< la couleur derriere la scene, sans ciel
				bool soleilEclaire = false;	 ///< le soleil du ciel est une lumiere de la scene (NkRrImageSoleil)
				// ── L'AMBIANCE ──
				bool ibl = false;		   ///< elle vient du ciel ; faux : une couleur unie
				float32 iblForce = 0.f;	   ///< 0 a 2 ; la teinte porte le reste (NkRrCalculerAmbiant)
				float32 iblTeinte[3] = {1.f, 1.f, 1.f};
				// ── LES OMBRES DU SOLEIL ──
				struct Ombres {
						float32 biaisNormal = 0.f; ///< en texels
						float32 biaisPente = 0.f;
						float32 douceur = 0.005f;
						int32 qualite = 4; ///< NkVSMShadowQuality : 0 dure, 1 PCF3, 2 PCF5, 3 Poisson, 4 PCSS
						uint32 cascades = 1;
						uint32 tuile = 1024; ///< la premiere cascade, en pixels
						bool ajusteeAuxPorteurs = true; ///< la vue de NKCraft : la cascade couvre les porteurs d'ombre
						bool ajustementSerre = false;
						bool bornes = false; ///< la cascade calee sur [mn, mx] (le batiment, pas son paysage)
						float32 mn[3] = {0.f, 0.f, 0.f}, mx[3] = {0.f, 0.f, 0.f};
				} ombres;
				// ── LE BROUILLARD ──
				struct Brume {
						bool active = false;
						float32 couleur[3] = {0.5f, 0.6f, 0.7f};
						float32 densite = 0.f; ///< 0 : la loi lineaire, de `debut` a `fin`
						float32 debut = 100.f, fin = 500.f;
						float32 base = 0.f, epaisseur = 0.f, souffle = 0.f, vitesse = 0.1f;
				} brume;
				// ── L'IMAGE : exposition et ses bornes, halo, occlusion d'ecran, lissage, reflets d'ecran, vignette, grain ──
				NkPostConfig post;
				/// l'exposition locale : sa force (0 eteinte) ; negative : les deux contrastes bruts ci-dessous
				float32 expoLocaleForce = 0.f;
				float32 expoLocaleHautes = 0.f, expoLocaleOmbres = 1.f;
				// ── LES REFLETS DES MATIERES ──
				bool refletF0 = false;			///< le poids F0 x A + B (NkRender3D::SetPoidsRefletF0)
				bool tableBrdfTraceur = false; ///< la table (A, B) que le traceur integre
				NkRrReglagesImage();
		};

		/// La configuration de creation du moteur, commune (la vue de NKCraft et l'image d'un jeu Noge).
		NkRendererConfig NkRrImageConfig(graphics::NkGraphicsApi api, uint32 largeur, uint32 hauteur);

		/// Les bornes de chaque valeur, une seule ecriture (NkRrImageAppliquer les passe toujours).
		void NkRrImageBorner(NkRrReglagesImage &d);

		/// CE QU'ON POSE. Le ciel recuit ses cubes (un calcul au processeur) : jamais a chaque image.
		enum NkRrPartImage : uint32 {
			NK_RrPartImage_Post = 1u,
			NK_RrPartImage_Ombres = 2u,
			NK_RrPartImage_Ambiance = 4u, ///< l'IBL, le ciel dessine ou non, sa force
			NK_RrPartImage_Matieres = 8u,
			NK_RrPartImage_Expo_Locale = 16u,
			NK_RrPartImage_Ciel = 32u,
			NK_RrPartImage_Fond = 64u,
			NK_RrPartImage_Tout = 127u
		};
		/// LA fonction qui pose les reglages dans le moteur.
		bool NkRrImageAppliquer(NkRenderer *r, const NkRrReglagesImage &d, uint32 parts = NK_RrPartImage_Tout);
		/// Relit du moteur ce qu'il expose (post, ombres, ambiance) ; le reste de `d` est garde.
		void NkRrImageLire(NkRenderer *r, NkRrReglagesImage &d);

		/// Le ciel tel qu'il se cuit dans les cubes d'eclairage : sans ce que seul le ciel dessine evalue (lunes, etoiles, vent).
		NkSkyParams NkRrImageCielCuit(const NkSkyParams &ciel);
		bool NkRrImageCuireCiel(NkRenderer *r, const NkSkyParams &ciel);

		/// Le soleil du ciel comme lumiere de la scene ; faux s'il n'eclaire pas.
		bool NkRrImageSoleil(const NkRrReglagesImage &d, NkLightDesc &sortie);
		/// Le brouillard dans le contexte de l'image.
		void NkRrImageBrume(const NkRrReglagesImage &d, NkSceneContext &ctx);

		/// UN NIVEAU de la meme description : 0 complet (rien ne change), 1 moyen, 2 telephone.
		enum class NkRrNiveauImage : uint8 { NK_RrNiveauImage_Complet = 0, NK_RrNiveauImage_Moyen = 1, NK_RrNiveauImage_Telephone = 2 };
		void NkRrImageNiveau(NkRrReglagesImage &d, NkRrNiveauImage n);

		/// LE FICHIER .nkimage : du texte, une valeur par ligne, corrigeable a la main (« cle valeur [bits] » : les bits rendent
		/// le nombre exact ; si la valeur a ete changee a la main, c'est elle qui compte).
		void NkRrImageChemin(const char *cheminScene, char *dst, usize cap); ///< piece.nkscene -> piece.nkimage
		bool NkRrImageEcrire(const char *chemin, const NkRrReglagesImage &d);
		struct NkRrBilanImage {
				bool lue = false;
				int32 posees = 0, inconnues = 0; ///< des lignes comprises, des lignes dont le nom n'existe pas
		};
		bool NkRrImageLireFichier(const char *chemin, NkRrReglagesImage &d, NkRrBilanImage *b = nullptr);
		/// Le nombre de champs differents (au bit) ; `total` : le nombre de champs decrits.
		int32 NkRrImageEcarts(const NkRrReglagesImage &a, const NkRrReglagesImage &b, int32 *total = nullptr);

		/// LE BANC (sans fenetre, sans carte graphique) : rend le nombre d'echecs.
		int32 NkRrBancReglagesImage(const char *dossier);
	} // namespace renderer
} // namespace nkentseu
