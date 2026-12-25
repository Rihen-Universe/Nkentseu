// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
/**
 * @file NkSceneRealiste.h
 * @brief La scène du temps réel pour toutes les applications : ce qui suit le découpage en morceaux (matière,
 *        instance du moteur, appel de dessin).
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 */
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKRenderer/src/NKRenderer/Tools/Realiste/NkSceneRealiste.h
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// (21/12/2026, rendu-tr-socle-19) LA SCENE DU TEMPS REEL, POUR TOUTES LES APPLICATIONS. Rodolf, 21/12 : « exactement le meme ».
//
// NKCraft decoupe une scene en MORCEAUX (un maillage du monde, une matiere). Ce qui suit ce decoupage est ICI, une seule fois :
//   1. NkRrMatiere, NkRrMatiereCreer, NkRrMatiereDessin  la matiere : l'instance du moteur, puis l'appel de dessin ;
//   2. NkRrGrille, NkRrGrilleRemplir                      la grille voxel de la lumiere indirecte ;
//   3. le fichier de la SCENE PREPAREE (.nkprep)          les morceaux dans l'ordre, AVANT le placement de la carte de lumiere :
//      un jeu qui le relit coupe et range les memes surfaces, donc retrouve la meme empreinte et accepte la meme lumiere ;
//   4. NkRrVue                                            la camera et les lumieres d'une image (comparer deux applications).
//
// LA CONTRE-EPREUVE : NK_SCENE_REALISTE_MUTATION=ordre|sommet|matiere|grille casse une etape ; NkRrBancSceneRealiste
// (Nogee --banc-scene-realiste) doit etre ROUGE.
// -----------------------------------------------------------------------------

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKRenderer/Core/NkRendererTypes.h"

namespace nkentseu {
	namespace renderer {
		class NkRenderer;
		class NkMaterial;
		class NkVoxelAOSystem;
		struct NkRrSurface;
		struct NkRrPrecalculApplique; // NkLumiereAppliquee.h

		/// LA MATIERE D'UN MORCEAU. Les textures par leur chemin : couleur, normale, ORM, emissif, hauteur ("" : aucune).
		struct NkRrMatiere {
				char cartes[5][260] = {{0}, {0}, {0}, {0}, {0}};
				int32 type = 0; ///< NkMaterialType (0 PBR, 5 verre, 7 carrosserie, 8 feuillage, 11 emissif)
				float32 albedo[3] = {1.f, 1.f, 1.f};
				float32 alpha = 1.f;
				float32 rugosite = 0.5f, metal = 0.f;
				float32 vernis = 0.f, vernisRugosite = 0.f; ///< pour le verre : l'indice, puis la lame a deux faces
				float32 diffusion = 0.f;
				float32 forceNormale = 1.f, forceEmissif = 1.f;
				float32 emissif[3] = {0.f, 0.f, 0.f};
				float32 parallaxe = 0.f;
				float32 anisotropie = 0.f, lustre = 0.f;
				int32 ombre = 1; ///< d'un objet transparent : 0 pleine, 1 selon l'opacite ; 2 : le morceau ne porte pas d'ombre
				bool eauDeuxPasses = false;
		};
		/// L'instance du moteur, d'apres la description. `textures` (cinq places, ou nullptr) : les textures chargees, rendues a
		/// l'appelant. Nul : le gabarit manque. Une texture introuvable : le journal le dit, la valeur unie reste.
		NkMaterial *NkRrMatiereCreer(NkRenderer *r, const NkRrMatiere &m, NkTexHandle *textures = nullptr);
		/// Ce que l'appel de dessin porte de la matiere (la teinte, la rugosite, le vernis, la diffusion).
		void NkRrMatiereDessin(const NkRrMatiere &m, NkDrawCall3D &dc);

		/// UN MORCEAU DE LA SCENE. Les sommets sont dans le MONDE, un par coin de triangle.
		struct NkRrMorceau {
				char nom[64] = {0};
				NkVector<NkVertex3D> sommets;
				NkVector<uint32> indices;
				float32 mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f};
				bool exclu = false; ///< de la carte de lumiere (verre, emissif, feuillage, terrain)
				NkRrMatiere matiere;
				// dans la grille voxel
				float32 opacite = 1.f;
				float32 moyenne[3] = {1.f, 1.f, 1.f}; ///< multiplie la couleur des sommets (la moyenne des cartes)
				bool feuillage = false, pergola = false;
		};
		/// Les sommets rebases autour du centre de la boite, et ce centre (la place du maillage dans la scene).
		void NkRrMorceauLocal(const NkRrMorceau &m, NkVector<NkVertex3D> &locaux, float32 *centre);
		/// Les surfaces a placer (NkRrPlacerCarteLumiere), dans l'ordre des morceaux ; elles pointent dans `m`.
		void NkRrMorceauxSurfaces(NkRrMorceau *m, usize n, NkVector<NkRrSurface> &s);

		/// LA GRILLE VOXEL DE LA LUMIERE INDIRECTE
		struct NkRrGrille {
				bool active = false;
				float32 mn[3] = {0.f, 0.f, 0.f}, mx[3] = {0.f, 0.f, 0.f}; ///< ses bornes, marge comprise
				uint32 res[3] = {16u, 16u, 16u};
				uint32 pasOmbre = 1u;
				uint32 niveaux = 0u; ///< 0 : une resolution ; 3 : les cones
				float32 echelle = 16.f;
				uint32 filtre = 1u;
				bool couverture = false;
				uint32 rebonds = 0u;
				float32 intensite = 1.f;
				float32 ciel[3] = {0.f, 0.f, 0.f}; ///< la radiance du ciel injectee ; nulle : aucune
				NkVector<NkLightDesc> luminaires;  ///< ajoutes aux lumieres de la scene pour l'injection
		};
		/// Ses bornes et sa resolution pour une scene de boite [mn, mx] : une marge, des voxels de 20 cm, 256 au plus.
		void NkRrGrillePlacer(const float32 *mn, const float32 *mx, NkRrGrille &g);
		/// Un triangle du morceau dans la grille (`opacite` : celle du morceau, ou celle d'une piece mince).
		void NkRrGrilleTriangle(NkVoxelAOSystem *v, const NkVertex3D &a, const NkVertex3D &b, const NkVertex3D &c,
								const float32 *moyenne, float32 opacite, bool feuillage, bool pergola);
		/// Reconfigure la grille et la lie au rendu ; faux si elle est refusee. Puis les triangles, puis NkRrGrilleInjecter.
		bool NkRrGrilleOuvrir(NkRenderer *r, const NkRrGrille &g);
		void NkRrGrilleInjecter(NkRenderer *r, const NkRrGrille &g, const NkVector<NkLightDesc> &lumieres);
		/// Les trois a la suite, pour les morceaux d'une scene (APRES le placement : les triangles coupes).
		bool NkRrGrilleRemplir(NkRenderer *r, const NkRrGrille &g, const NkRrMorceau *m, usize n, const NkVector<NkLightDesc> &lumieres);
		/// (21/12/2026, rendu-tr-socle-22) SANS LUMIERE PRECALCULEE : les sondes d'irradiance de la boite [bmn, bmx], remplies par
		/// les rayons de la grille (NkVoxelSondes.h) et liees au rendu ; un mur y arrete la lumiere. A appeler APRES
		/// NkRrGrilleInjecter, avec les memes lumieres. Faux : rien n'est lie, les cones de la grille seuls (l'avant).
		/// NK_SONDES_GRILLE=0 : jamais ; =unique : une seule radiance par case (les deux contre-epreuves).
		bool NkRrSondesDeGrille(NkRenderer *r, const NkRrGrille &g, const float32 *bmn, const float32 *bmx,
								const NkVector<NkLightDesc> &lumieres, NkRrPrecalculApplique &p);

		/// LA SCENE PREPAREE
		struct NkRrScenePreparee {
				NkVector<NkRrMorceau> morceaux;
				float32 batMn[3] = {0.f, 0.f, 0.f}, batMx[3] = {0.f, 0.f, 0.f}; ///< la boite du batiment (la grille des sondes)
				NkRrGrille grille;
		};
		void NkRrPrepareeChemin(const char *cheminScene, char *dst, usize cap); ///< piece.nkscene -> piece.nkprep
		bool NkRrPrepareeEcrire(const char *chemin, const NkRrScenePreparee &s);
		bool NkRrPrepareeLire(const char *chemin, NkRrScenePreparee &s);
		/// L'empreinte de tout ce que porte la scene (deux lectures egales : la meme valeur).
		uint64 NkRrPrepareeEmpreinte(const NkRrScenePreparee &s);

		/// UNE IMAGE : la camera et les lumieres (fichier .nkvue, pour rejouer la meme image dans une autre application)
		struct NkRrVue {
				float32 oeil[3] = {0.f, 0.f, 0.f}, cible[3] = {0.f, 0.f, -1.f}, haut[3] = {0.f, 1.f, 0.f};
				float32 fovY = 60.f, aspect = 1.6f, pres = 0.1f, loin = 1000.f;
				float32 temps = 0.f;
				NkVector<NkLightDesc> lumieres;
		};
		bool NkRrVueEcrire(const char *chemin, const NkRrVue &v);
		bool NkRrVueLire(const char *chemin, NkRrVue &v);

		/// LE BANC (sans fenetre, sans carte graphique) : rend le nombre d'echecs.
		int32 NkRrBancSceneRealiste(const char *dossier);
	} // namespace renderer
} // namespace nkentseu
