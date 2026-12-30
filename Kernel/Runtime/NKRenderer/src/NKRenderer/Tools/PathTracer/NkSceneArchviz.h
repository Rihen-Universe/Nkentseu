/**
 * @file NkSceneArchviz.h
 * @brief La description de scène commune au traceur de chemins et à sa référence : la même géométrie, les
 *        mêmes matières et les mêmes lumières.
 * @details LA DESCRIPTION DE SCENE COMMUNE (09/11/2026)
 *
 *          Le traceur de chemins (NkTraceurChemins) et la reference Cycles lisent la MEME
 *          description : on compare alors deux integrateurs, pas deux scenes.
 *            - la geometrie : les .obj (et .mtl) exportes a cote des .nkgeo d'un assemblage
 *              .nkscene de l'atelier (pieces `forme maillage fichier X.nkgeo origine x y z`) ;
 *            - les matieres : `materiaux_scene.json` de l'archviz (bibliotheque nommee ;
 *              attribution PAR NOM D'OBJET « document:piece » : d'abord `pieces`, puis la
 *              premiere des `regles` [regex document, regex piece, matiere] qui convient) ;
 *            - les lumieres : `lumieres_scene.json` (sources point / spot / ruban en lumens
 *              et kelvins, liees a leur objet ; ambiances : soleil, ciel en degrade, EV).
 *          Le document d'une piece : la ligne `scene X` de `<dossier>/<document>.nkscene`
 *          est la ligne `o X` du .obj ; les sources d'un document sont decalees de l'origine
 *          de sa piece dans l'assemblage.
 *          UNITES : 1 unite = 1 lux x 1e-3 (soleil du soir 2 500 lux = 2,5, la valeur de
 *          NK_SOLEIL de l'archviz) ; une source de F lumens a la puissance P = F x 1e-3 ;
 *          point : I = P / 4 pi ; spot : I = P / (2 pi (1 - cos demi-angle)) ; ruban :
 *          points isotropes tous les 25 cm au plus (flux par metre x longueur).
 *          Aucune bibliotheque standard : JSON et expressions regulieres (le sous-ensemble
 *          employe par l'archviz : ^ $ | ( ) . [..] \d, sans quantificateur) ecrits ici.
 * @ingroup RendererModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKRENDERER_NKSCENEARCHVIZ_H__
#define __NKENTSEU_NKRENDERER_NKSCENEARCHVIZ_H__

#include "NKCore/NkTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace renderer {

		/// @brief (15/12/2026) LE GAZON D'UNE DESCRIPTION QUI N'EN NOMME PAS (albedo lineaire) : le terrain du traceur
		/// (NkScArchvizLoad) ET celui des sondes (NKCraft). Chacun avait le sien : les sondes prenaient la moyenne
		/// de la carte d'herbe, et il manquait 10 % de rouge et 19 % de vert aux murs et au plafond d'une piece a baie.
		constexpr float32 kScDefaultGrass[3] = {0.12f, 0.20f, 0.06f};

		/// @brief Une matière de la scène d'architecture.
		struct NkScMateriau {
				char name[48] = {0}; ///< Nom de la matière.
				float32 color[3] = {0.8f, 0.8f, 0.8f}; ///< albedo lineaire
				float32 rugosite = 0.8f; ///< Rugosité.
				float32 metal = 0.f; ///< Métallicité.
				float32 transmission = 0.f; ///< 1 : verre (dielectrique lisse, n = 1,5)
				/// @brief (05/12/2026) 1 : VITRE MINCE a faces paralleles (« vitre_mince » de la bibliotheque) : avec
				/// NK_TRACEUR_VITRE_MINCE=1, le traceur de la carte la traverse sans consommer de rebond, la direction
				/// inchangee (le decalage lateral de quelques millimetres ignore) ; 0 (le defaut) : rien ne change
				float32 vitreMince = 0.f;
				float32 emission = 0.f;	  ///< radiance emise = couleur x emission (unites de scene)
				int32 className = -1;		  ///< carte procedurale (NkMatieresProcedurales), -1 aucune
				float32 tile = 1.f;		  ///< metres par tuile de la carte
				float32 lustre = 0.f;	  ///< (10/11) lustre des fibres (sheen) : 0 aucun, 1 velours
				float32 lustreRug = 0.4f; ///< rugosite du lustre (Charlie) : petite = reflet rasant serre
				// (10/11/2026) LA PEINTURE DE CARROSSERIE : les parametres du type NK_MaterialType_Car_Paint (gabarit
				// mTmplCarPaint), lus comme le temps reel les lit -- NKRenderer/Materials/NkCarPaint.h
				float32 vernis = 0.f;			 ///< clearcoat : poids de la couche vernie, 0 aucune
				float32 vernisRug = 0.03f;		 ///< clearcoatRough : rugosite du vernis
				float32 paillettes = 0.f;		 ///< sheen de la carrosserie : quantite de paillettes, 0 aucune
				float32 flakeDensity = 1.f; ///< anisotropy de la carrosserie : densite 0..1 (25 a 0,5 mm)
				// (11/11/2026, nkcraft-arbres) LA CARTE DE L'OBJET : une image RGBA lue aux UV DU MAILLAGE
				// (v = 0 en haut de l'image, la convention des primitives et de l'atelier), pas une carte
				// procedurale en metres. Ses couleurs MULTIPLIENT `couleur` (le temps reel fait de meme :
				// texture x teinte). Les feuilles detourees de NKCraft (Vegetation/NkArbre) en ont besoin :
				// sans elle le traceur rendait une carte de feuille comme un polygone plein.
				char map[260] = {0}; ///< vide : aucune
				float32 mask = 0.f; ///< seuil d'alpha de la carte : un texel plus transparent n'existe pas (0 : opaque)
				float32 translucide = 0.f; ///< part transmise en diffus vers l'autre face (feuille mince) : 0 aucune
				/// @brief (13/11/2026) LES CARTES IMAGE CC0 (NkMatieresPhoto) : `texture` nomme la photo dans la
				///        description
				/// (« source/nom », materiaux_scene.json) ; NKCraft cuit les cartes et les donne au traceur : la
				/// COULEUR
				/// par `carte` (texel x couleur), la NORMALE et l'ORM ici (meme UV que la carte ; v = 0 en haut).
				/// La rugosite est alors `rugosite` x orm.g, comme le temps reel. Vides : aucune.
				char texture[64] = {0};
				float32 scaleTexture =
					0.f; ///< « texture_echelle » : metres par repetition (0 : echelle.txt de la photo)
				float32 textureContraste = 1.f; ///< « texture_contraste » : la variation de la photo (1 telle quelle)
				char normalMap[260] = {0}; ///< Chemin de la carte de normales.
				char ormMap[260] = {0}; ///< Chemin de la carte d'occlusion, rugosité et métal.
				/// @brief metres par repetition des cartes d'une PHOTO : les UV (en metres, projection en boite du
				///        chargeur ;
				/// en tuiles, deja divisees, pour la scene relue du temps reel : 1) divisees par elle ; alors l'alpha
				/// de la carte de couleur est la rugosite. 0 : une carte d'objet d'avant (UV du maillage, alpha =
				/// masque)
				float32 scaleMap = 0.f;
				/// @brief (02/12/2026) L'INDICE DE REFRACTION du dielectrique (« ior » de la description) :
				/// le traceur ne connaissait que celui du verre (1,5) et rendait l'eau (1,333) en verre. 0 (le defaut)
				/// : le verre, 1,5, les memes calculs qu'avant au bit pres (CPU et GPU).
				float32 index = 0.f;
				/// @brief (03/12/2026) L'ABSORPTION EN VOLUME du dielectrique (« absorption » de la description :
				/// rouge, vert, bleu en 1/m) : la loi de Beer-Lambert, exp(-sigma x distance parcourue DANS la matiere,
				/// entree par sa surface). Le traceur ne connaissait qu'une teinte par traversee, la meme a 1 cm et a 2
				/// m. 0 (le defaut, toute matiere sans « absorption ») : les memes calculs qu'avant au bit pres (CPU et
				/// GPU).
				float32 absorption[3] = {0.f, 0.f, 0.f};
		};

		/// @brief Une source de lumière de la scène.
		struct NkScSource {
				int32 type = 0; ///< 0 point (isotrope), 1 spot
				float32 p[3] = {0.f, 0.f, 0.f}; ///< Position.
				float32 dir[3] = {0.f, -1.f, 0.f}; ///< spot : axe
				float32 cosExt = -1.f;			   ///< spot : cosinus du demi-angle
				float32 radius = 0.02f;			   ///< rayon de la source (ombres douces)
				float32 color[3] = {1.f, 1.f, 1.f}; ///< Couleur.
				float32 intensite = 0.f; ///< intensite radiante (unites de scene / sr)
				float32 puissance = 0.f; ///< P = lumens x 1e-3 (echantillonnage)
				char object[64] = {0}; ///< Objet qui porte la source.
		};

		/// @brief (20/11/2026) UNE LAMPE ET SA PIECE (le champ « piece » de la description de lumieres), quelle que
		/// soit l'ambiance : la mesure de la piece sombre (NKCraft) en tire les points du sol de chaque piece.
		struct NkScRoomLamp {
				char piece[64] = {0}; ///< Pièce de la lampe.
				float32 p[3] = {0.f, 0.f, 0.f}; ///< monde (l'origine du document ajoutee)
		};

		/// @brief (10/11/2026) une piece attribuee : son document, son groupe, l'index de sa matiere
		struct NkScAssigned {
				char doc[96] = {0}; ///< Nom du document.
				char piece[128] = {0}; ///< Nom de la pièce.
				int32 mat = -1; ///< Matière attribuée, -1 sans attribution.
		};

		/// @brief (10/11/2026) L'ATTRIBUTION DES MATIERES d'une scene de l'archviz (materiaux_scene.json :
		/// pieces nommees, puis regles re.search dans l'ordre, puis une matiere de repli par teinte du .mtl)
		/// et LES DOCUMENTS de l'assemblage (`o <scene>` d'une piece -> le .nkscene qui declare
		/// `scene <scene>`). UNE seule logique, lue par le traceur (NkScArchvizLoad) ET par le temps
		/// reel (NKCraft, mode realiste) : la meme matiere pour le meme objet des deux cotes.
		class NkScAttribution {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkScAttribution() = default;
				/// @brief Libère les attributions.
				~NkScAttribution();
				/// @brief Pas de copie.
				NkScAttribution(const NkScAttribution &) = delete;
				/// @brief Pas d'affectation.
				NkScAttribution &operator=(const NkScAttribution &) = delete;
				/// @brief lit les documents du dossier de `assemblage` et la bibliotheque `matieres` ; faux si rien
				/// n'a pu etre lu (une bibliotheque absente laisse les replis seuls)
				bool Open(const char *assembly, const char *matieres);
				/// @brief Ferme le fichier d'attributions.
				void Close();
				/// @brief le document d'un objet `o <scene>` (le nom du .nkscene qui le declare) ; `doc` entre avec
				/// le document courant de la piece (vide au debut) : inconnu, il le garde, ou prend <scene>
				void Document(const char *scene, char *doc, int32 cap) const;
				/// @brief l'index (dans `mats`) de la matiere d'une piece ; `kd` : la teinte du .mtl (le repli)
				int32 Matiere(const char *doc, const char *piece, const float32 *kd);
				/// @brief l'index d'une matiere de la bibliotheque par son nom, -1 sinon
				int32 Index(const char *name) const;
				/// @brief la matiere de repli d'une teinte (creee au besoin ; sans compte)
				int32 Fallback(const float32 *kd);

				NkVector<NkScMateriau> mats; ///< la bibliotheque, puis les replis crees
				int32 nBib = 0; ///< Nombre de matières de la bibliothèque.
				/// @brief Nombre d'attributions par nom, par règle et par le fichier de matières.
				int32 byName = 0, byRule = 0, parMtl = 0;
				bool jsonLu = false; ///< la bibliotheque a ete lue sans erreur

			private:
				struct Internal;
				Internal *mI = nullptr;
		};

		/// @brief La scène d'architecture lue : triangles, matières, sources et ciel.
		struct NkScArchviz {
				// geometrie (monde, metres, Y en haut) ; normales sortantes
				NkVector<float32> P;	  ///< 3 par sommet
				NkVector<float32> N;	  ///< 3 par sommet
				NkVector<float32> UV;	  ///< 2 par sommet (metres, projection en boite ; / tuile au rendu)
				NkVector<uint32> sorting; ///< 3 indices par triangle
				NkVector<int32> triMat; ///< Matière de chaque triangle.
				NkVector<NkScMateriau> mats; ///< Les matières.
				NkVector<NkScSource> sources; ///< Les sources.
				// l'ambiance
				float32 soleilDir[3] = {0.f, 1.f, 0.f}; ///< VERS le soleil
				float32 sunColor[3] = {1.f, 1.f, 1.f}; ///< Couleur du soleil.
				float32 soleilE = 0.f; ///< eclairement (unites de scene) sur un plan face au soleil
				float32 cielZenith[3] = {0.25f, 0.45f, 0.85f}; ///< Couleur du zénith.
				float32 cielHorizon[3] = {0.75f, 0.85f, 0.95f}; ///< Couleur de l'horizon.
				float32 cielIntensite = 1.f; ///< Intensité du ciel.
				/// @brief (08/12/2026) L'ALBEDO DU SOL DU CIEL (« ciel.sol_matiere » ou « ciel.sol » de l'ambiance) :
				/// le sol que recoit Hosek, lu par le traceur (NkRrPhysicalSky) ET par le temps reel (le cube du ciel).
				/// Le defaut est celui de NkSkyParams ; describedSkyGround dit si la description l'a donne.
				float32 cielSol[3] = {0.10f, 0.08f, 0.06f};
				bool describedSkyGround = false; ///< Vrai si le fichier décrit le ciel et le sol.
				// (03/12/2026) LE TYPE DE CIEL de l'ambiance (« ciel.type » : clair, voile, couvert ;
				// NkScCielType*) et le cosinus du demi-angle du soleil qu'il donne (0,2665 deg au ciel clair : la
				// valeur d'avant, ecrite en dur dans les deux traceurs). Absent, « clair » ou inconnu (« nuit ») : le
				// ciel clair.
				int32 cielType = 0; ///< Type de ciel.
				float32 sunCosHalfAngle = 0.99998918f; ///< Cosinus du demi-angle du soleil.
				/// @brief (10/11/2026) LE CIEL EN TABLE lat-long (W x H, RGB a plat ; theta depuis le zenith,
				/// phi autour de +y depuis +x vers +z : NkHosekCielTable). Present, il remplace le
				/// degrade (x cielIntensite).
				NkVector<float32> cielTable;
				int32 cielW = 0, cielH = 0; ///< Largeur et hauteur de la carte du ciel.
				float32 expositionEV = 10.f; ///< Exposition, en indices de lumination.
				/// @brief Boîte englobante de la scène.
				float32 mn[3] = {1e30f, 1e30f, 1e30f}, mx[3] = {-1e30f, -1e30f, -1e30f};
				/// @brief le compte rendu de l'attribution (preuve : le meme compte que la reference Cycles)
				int32 partsByName = 0, partsByRule = 0, piecesParMtl = 0;
				/// @brief (10/11) les pieces attribuees, une entree par (document, groupe, matiere) : le banc des
				/// matieres exactes les compare a celles du temps reel
				NkVector<NkScAssigned> attribues;
				/// @brief (20/11/2026) toutes les lampes de la description et leur piece (allumees ou non) ; le nombre
				/// de sources rallumees le jour parce que leur piece est sombre (NkScDarkRooms)
				NkVector<NkScRoomLamp> lampesPieces;
				int32 darkRoomSources = 0; ///< Nombre de sources placées dans une pièce sombre.
		};

		/// @brief (20/11/2026) LES PIECES SOMBRES (regle de Rodolf du 19/11 : « n'allume plus en plein jour, sauf si la
		/// pièce est sombre ») : `texte` = une piece par ligne (le champ « piece » des sources), « # » commente. A
		/// l'ambiance « jour », NkScArchvizLoad charge les sources de ces pieces au flux de leur ambiance « soir ».
		/// nullptr ou vide : aucune. NK_PIECES_SOMBRES_MUTATION=1 : la liste est ignoree (la contre-epreuve de son
		/// banc).
		void NkScDarkRooms(const char *text);
		/// @brief le nombre de pieces sombres posees
		int32 NkScDarkRoomCount();

		/// @brief Charge la scene. `assemblage` : le .nkscene ; `matieres` / `lumieres` : les deux JSON ;
		/// `ambiance` : "soir" ou "jour" ; `terrain` : demi-cote du terrain d'herbe (0 : aucun).
		/// Ecrit le compte rendu sur la sortie. Rend faux si la geometrie manque.
		bool NkScArchvizLoad(NkScArchviz &s, const char *assembly, const char *matieres, const char *lumieres,
								const char *ambiance, float32 terrain);

		/// @brief (10/11/2026) LA ROTATION D'UNE PARTIE (`rotation rx ry rz`, degres) en matrice 3x3 (lignes) :
		/// R = Rz Ry Rx, la convention de l'atelier (HostSetNodeEuler) ; v' = R v + origine. Lue par le
		/// traceur et le temps reel (NKCraft, mode realiste). NK_ROTATION_MUTATION=1 : la rotation inverse
		/// (contre-epreuve de son banc).
		void NkScRotationEuler(const float32 deg[3], float32 R[9]);
		/// @brief (13/11/2026) LE DEGRADE DU CIEL de la description (horizon -> zenith en racine de la hauteur ;
		///        l'horizon
		/// sous l'horizon), SANS l'intensite : une seule ecriture, lue par le ciel du traceur (Ciel) et par la cuisson
		/// du ciel a nuages (cielTable) ; `d` unitaire.
		void NkScCielDegrade(const NkScArchviz &s, float32 dx, float32 dy, float32 dz, float32 rgb[3]);

		/// @brief (03/12/2026) LE TYPE DE CIEL (Rodolf, 03/12 : « c'est en option dans NKCraft, j'espere ? ») :
		/// les trois ciels normalises de l'IES (Lighting Handbook, « disponibilite de la lumiere du jour », d'apres IES
		/// RP-21) : CLAIR, VOILE (le « partly cloudy » de l'IES) et COUVERT. Le ciel clair est celui d'avant, AU BIT.
		/// Lu dans « ciel.type » de chaque ambiance de la description (donc par scene et par ambiance).
		constexpr int32 kNkScClearSky = 0, kNkScVeiledSky = 1, kNkScCielCouvert = 2;
		/// @brief « clair » -> 0 ; « voile », « voilé », « partiel... » -> 1 ; « couvert » -> 2 ; autre (« nuit »,
		///        vide) -> 0
		int32 NkScSkyTypeRead(const char *word);
		/// @brief le nom ecrit dans les journaux : « clair », « voile », « couvert »
		const char *NkScSkyTypeName(int32 type);
		/// @brief l'eclairement horizontal du ciel SEUL (sans le soleil), en klux, a la hauteur du soleil (sin h) :
		/// clair 0,8 + 15,5 (sin h)^0,5 ; voile 0,3 + 45,0 sin h ; couvert 0,3 + 21,0 sin h (IES)
		float32 NkScCielTypeEkh(int32 type, float32 sinH);
		/// @brief le facteur du soleil DIRECT du type, rapporte au ciel clair (le soleil de la description est celui
		///        d'un jour
		/// clair) : E_dn = E_xt exp(-c m), m = 1 / sin h, c = 0,21 (clair), 0,80 (voile) ; d'ou exp(-(0,80 - 0,21) m)
		/// au ciel voile, 0 au couvert (aucun soleil direct), 1 exactement au clair
		float32 NkScCielTypeSoleil(int32 type, float32 sinH);
		/// @brief le cosinus du demi-angle du soleil vu : clair 0,2665 deg (le disque) ; voile 2,5 deg (l'aureole
		/// circumsolaire, au rayon conventionnel des pyrheliometres de l'OMM : un voile etale la lumiere directe, les
		/// ombres s'adoucissent) ; couvert : celui du clair (aucun soleil)
		float32 NkScSkyTypeCosHalfAngle(int32 type);
		/// @brief la couverture de la couche de nuages (NkSkyNuages) du type : clair 0, voile 0,5, couvert 1
		float32 NkScSkyTypeCoverage(int32 type);
		/// @brief la part de la distribution du ciel couvert normalise de la CIE (L = Lz (1 + 2 cos theta) / 3, gris)
		///        dans la
		/// luminance du ciel : clair 0, voile 0,5, couvert 1
		float32 NkScCielTypeCouvertPart(int32 type);
		/// @brief le banc des formules du type de ciel (valeurs ecrites avant, d'apres les formules de l'IES) ; rend
		///        les
		/// echecs. NK_CIEL_TYPE_MUTATION=1 : le voile prend le coefficient du ciel clair (contre-epreuve : le banc
		/// rougit)
		int32 NkScSkyTypeBench();

		/// @brief Recherche d'une expression reguliere (sous-ensemble ^ $ | ( ) . [..] \d) dans un texte
		/// (semantique de re.search). Expose pour son banc.
		bool NkScRegexSearch(const char *pattern, const char *text);

		/// @brief Banc de la regex et du JSON (cas ecrits, attendus ecrits avant) ; rend le nombre d'echecs.
		int32 NkScArchvizBench();

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKRENDERER_NKSCENEARCHVIZ_H__
