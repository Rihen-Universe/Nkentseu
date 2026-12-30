/**
 * @file NkRealisticScene.h
 * @brief La scène du temps réel pour toutes les applications : ce qui suit le découpage en morceaux (matière,
 *        instance du moteur, appel de dessin).
 * @details (21/12/2026) LA SCENE DU TEMPS REEL, POUR TOUTES LES APPLICATIONS. Rodolf, 21/12 : « exactement le meme ».
 *
 *          NKCraft decoupe une scene en MORCEAUX (un maillage du monde, une matiere). Ce qui suit ce decoupage est ICI, une
 *          seule fois :
 *            1. NkRrMaterial, NkRrMaterialCreate, NkRrDrawMaterial  la matiere : l'instance du moteur, puis l'appel de dessin ;
 *            2. NkRrGrid, NkRrGridFill                      la grille voxel de la lumiere indirecte ;
 *            3. le fichier de la SCENE PREPAREE (.nkprep)          les morceaux dans l'ordre, AVANT le placement de la carte de
 *            lumiere :
 *               un jeu qui le relit coupe et range les memes surfaces, donc retrouve la meme empreinte et accepte la meme
 *               lumiere ;
 *            4. NkRrView                                            la camera et les lumieres d'une image (comparer deux
 *            applications).
 *
 *          LA CONTRE-EPREUVE : NK_SCENE_REALISTE_MUTATION=ordre|sommet|matiere|grille casse une etape ; NkRrRealisticSceneBench
 *          (Nogee --banc-scene-realiste) doit etre ROUGE.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKREALISTICSCENE_H__
#define __NKENTSEU_NKRENDERER_NKREALISTICSCENE_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {
		class NkRenderer;
		class NkMaterial;
		class NkVoxelAOSystem;
		struct NkRrSurface;
		struct NkRrPrecomputeApplied; // NkAppliedLight.h

		/// @brief LA MATIERE D'UN MORCEAU. Les textures par leur chemin : couleur, normale, ORM, emissif, hauteur ("" :
		/// aucune).
		struct NkRrMaterial {
				char maps[5][260] = {{0}, {0}, {0}, {0}, {0}}; ///< Chemins des cartes.
				int32 type = 0; ///< NkMaterialType (0 PBR, 5 verre, 7 carrosserie, 8 feuillage, 11 emissif)
				float32 albedo[3] = {1.f, 1.f, 1.f}; ///< Couleur de base.
				float32 alpha = 1.f; ///< Opacité.
				float32 rugosite = 0.5f, metal = 0.f; ///< Rugosité et métallicité.
				float32 vernis = 0.f, vernisRugosite = 0.f; ///< pour le verre : l'indice, puis la lame a deux faces
				float32 diffusion = 0.f; ///< Diffusion sous la surface.
				float32 normalStrength = 1.f, forceEmissif = 1.f; ///< Force des normales et de l'émission.
				float32 emissif[3] = {0.f, 0.f, 0.f}; ///< Couleur émise.
				float32 parallaxe = 0.f; ///< Relief par parallaxe.
				float32 anisotropie = 0.f, lustre = 0.f; ///< Anisotropie et lustre.
				int32 shadow =
					1; ///< d'un objet transparent : 0 pleine, 1 selon l'opacite ; 2 : le morceau ne porte pas d'ombre
				bool waterTwoPasses = false; ///< Vrai pour de l'eau dessinée en deux passes.
		};

		/// @brief L'instance du moteur, d'apres la description. `textures` (cinq places, ou nullptr) : les textures
		///        chargees,
		/// rendues a l'appelant. Nul : le gabarit manque. Une texture introuvable : le journal le dit, la valeur unie
		/// reste.
		NkMaterial *NkRrMaterialCreate(NkRenderer *r, const NkRrMaterial &m, NkTexHandle *textures = nullptr);
		/// @brief Ce que l'appel de dessin porte de la matiere (la teinte, la rugosite, le vernis, la diffusion).
		void NkRrDrawMaterial(const NkRrMaterial &m, NkDrawCall3D &dc);

		/// @brief UN MORCEAU DE LA SCENE. Les sommets sont dans le MONDE, un par coin de triangle.
		struct NkRrPiece {
				char name[64] = {0}; ///< Nom de la pièce.
				NkVector<NkVertex3D> vertices; ///< Les sommets.
				NkVector<uint32> indices; ///< Les indices.
				float32 mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f}; ///< Boîte englobante.
				bool excluded = false; ///< de la carte de lumiere (verre, emissif, feuillage, terrain)
				NkRrMaterial matiere; ///< Matière.
				/// @brief dans la grille voxel
				float32 opacity = 1.f;
				float32 mean[3] = {1.f, 1.f, 1.f}; ///< multiplie la couleur des sommets (la moyenne des cartes)
				bool foliage = false, pergola = false; ///< Feuillage et pergola.
		};

		/// @brief Les sommets rebases autour du centre de la boite, et ce centre (la place du maillage dans la scene).
		void NkRrLocalPiece(const NkRrPiece &m, NkVector<NkVertex3D> &locaux, float32 *center);
		/// Les surfaces a placer (NkRrPlaceLightMap), dans l'ordre des morceaux ; elles pointent dans `m`.
		void NkRrSurfacePieces(NkRrPiece *m, usize n, NkVector<NkRrSurface> &s);

		/// @brief LA GRILLE VOXEL DE LA LUMIERE INDIRECTE
		struct NkRrGrid {
				bool active = false; ///< Vrai si la grille est active.
				float32 mn[3] = {0.f, 0.f, 0.f}, mx[3] = {0.f, 0.f, 0.f}; ///< ses bornes, marge comprise
				uint32 res[3] = {16u, 16u, 16u}; ///< Résolution de la grille.
				uint32 shadowStep = 1u; ///< Pas des ombres.
				uint32 levels = 0u; ///< 0 : une resolution ; 3 : les cones
				float32 scale = 16.f; ///< Échelle.
				uint32 filter = 1u; ///< Filtrage.
				bool coverage = false; ///< Vrai pour la couverture.
				uint32 rebonds = 0u; ///< Nombre de rebonds.
				float32 intensite = 1.f; ///< Intensité.
				float32 ciel[3] = {0.f, 0.f, 0.f}; ///< la radiance du ciel injectee ; nulle : aucune
				NkVector<NkLightDesc> luminaires;  ///< ajoutes aux lumieres de la scene pour l'injection
		};

		/// @brief Ses bornes et sa resolution pour une scene de boite [mn, mx] : une marge, des voxels de 20 cm, 256 au
		///        plus.
		void NkRrGridPlace(const float32 *mn, const float32 *mx, NkRrGrid &g);
		/// @brief Un triangle du morceau dans la grille (`opacite` : celle du morceau, ou celle d'une piece mince).
		void NkRrGridTriangle(NkVoxelAOSystem *v, const NkVertex3D &a, const NkVertex3D &b, const NkVertex3D &c,
								const float32 *mean, float32 opacity, bool foliage, bool pergola);
		/// @brief Reconfigure la grille et la lie au rendu ; faux si elle est refusee. Puis les triangles, puis
		/// NkRrGridInject.
		bool NkRrGridOpen(NkRenderer *r, const NkRrGrid &g);
		/// @brief Injecte les lumières dans la grille.
		/// @param r Moteur.
		/// @param g Grille.
		/// @param lumieres Les lampes.
		void NkRrGridInject(NkRenderer *r, const NkRrGrid &g, const NkVector<NkLightDesc> &lumieres);
		/// @brief Les trois a la suite, pour les morceaux d'une scene (APRES le placement : les triangles coupes).
		bool NkRrGridFill(NkRenderer *r, const NkRrGrid &g, const NkRrPiece *m, usize n,
						  const NkVector<NkLightDesc> &lumieres);
		/// @brief (21/12/2026) SANS LUMIERE PRECALCULEE : les sondes d'irradiance de la boite [bmn, bmx], remplies par
		/// les rayons de la grille (NkVoxelProbes.h) et liees au rendu ; un mur y arrete la lumiere. A appeler APRES
		/// NkRrGridInject, avec les memes lumieres. Faux : rien n'est lie, les cones de la grille seuls (l'avant).
		/// NK_SONDES_GRILLE=0 : jamais ; =unique : une seule radiance par case (les deux contre-epreuves).
		bool NkRrGridProbes(NkRenderer *r, const NkRrGrid &g, const float32 *bmn, const float32 *bmx,
								const NkVector<NkLightDesc> &lumieres, NkRrPrecomputeApplied &p);

		/// @brief LA SCENE PREPAREE
		struct NkRrPreparedScene {
				NkVector<NkRrPiece> pieces; ///< Les pièces.
				float32 batMn[3] = {0.f, 0.f, 0.f},
						batMx[3] = {0.f, 0.f, 0.f}; ///< la boite du batiment (la grille des sondes)
				NkRrGrid grid; ///< La grille.
		};

		void NkRrPreparedPath(const char *scenePath, char *dst, usize cap); ///< piece.nkscene -> piece.nkprep
		/// @brief Écrit une scène préparée.
		/// @param path Chemin.
		/// @param s La scène.
		/// @return Faux en cas d'échec.
		bool NkRrPreparedWrite(const char *path, const NkRrPreparedScene &s);
		/// @brief Relit une scène préparée.
		/// @param path Chemin.
		/// @param s Reçoit la scène.
		/// @return Faux en cas d'échec.
		bool NkRrPreparedRead(const char *path, NkRrPreparedScene &s);
		/// @brief L'empreinte de tout ce que porte la scene (deux lectures egales : la meme valeur).
		uint64 NkRrPreparedFingerprint(const NkRrPreparedScene &s);

		/// @brief UNE IMAGE : la camera et les lumieres (fichier .nkvue, pour rejouer la meme image dans une autre
		/// application)
		struct NkRrView {
				/// @brief Position, cible et haut de la caméra.
				float32 eye[3] = {0.f, 0.f, 0.f}, target[3] = {0.f, 0.f, -1.f}, top[3] = {0.f, 1.f, 0.f};
				/// @brief Champ, rapport et plans proche et lointain.
				float32 fovY = 60.f, aspect = 1.6f, pres = 0.1f, loin = 1000.f;
				float32 time = 0.f; ///< Instant.
				NkVector<NkLightDesc> lumieres; ///< Les lampes.
		};

		/// @brief Écrit une vue.
		/// @param path Chemin.
		/// @param v La vue.
		/// @return Faux en cas d'échec.
		bool NkRrViewWrite(const char *path, const NkRrView &v);
		/// @brief Relit une vue.
		/// @param path Chemin.
		/// @param v Reçoit la vue.
		/// @return Faux en cas d'échec.
		bool NkRrViewRead(const char *path, NkRrView &v);

		/// @brief LE BANC (sans fenetre, sans carte graphique) : rend le nombre d'echecs.
		int32 NkRrRealisticSceneBench(const char *folder);
	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKREALISTICSCENE_H__
