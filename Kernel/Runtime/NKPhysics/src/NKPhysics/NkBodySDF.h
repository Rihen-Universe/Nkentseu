/**
 * @file NkBodySDF.h
 * @brief Distance d'un point au corps skinné, pour le tissu : champ de distance signé sur une grille (NkBodySDF)
 *        et distance exacte par particule (NkBodyProximity).
 * @details CHAMP DE DISTANCE SIGNÉ d'un corps skinné (2026-09-05, lot 2).
 *          C'est la vraie réponse à Rodolf : « sans que le tissu n'entre dans les mesh ».
 *          Les capsules tiennent le contact (0,000 mm mesuré) mais ne décrivent pas une
 *          section qui n'est pas un disque (mâchoire, aisselle, entrejambe, fesses) : le
 *          lot 1 a mesuré 9 à 37 particules sous la peau. Ici le tissu voit LE MAILLAGE.
 *
 *          CONSTRUCTION, par image, en trois temps (Zhao, « A fast sweeping method for
 *          Eikonal equations », Math. Comp. 2005 ; bande étroite comme Bridson,
 *          « Fluid Simulation for Computer Graphics », §5) :
 *            1. BANDE : chaque triangle est rastérisé dans les cellules de sa boîte
 *               élargie de `band` cellules ; pour chacune, distance EXACTE point-triangle
 *               (régions de Voronoï, Ericson §5.1.5) et on garde la plus petite ;
 *            2. SIGNE, dans la bande : produit scalaire de (p - point le plus proche) par
 *               la PSEUDONORMALE PONDÉRÉE PAR LES ANGLES du triangle le plus proche
 *               (Bærentzen & Aanæs 2005 : c'est la seule normale qui donne le bon signe
 *               quand le point le plus proche tombe sur une arête ou un sommet ; la
 *               normale de face s'y trompe). ⚠️ Le signe par PARITÉ a été REFUTÉ le
 *               2026-09-05 : sur XBot et YBot (Mixamo, coques ouvertes qui se recouvrent)
 *               le contrôle positif ne reconnaissait que 47,4 % / 48,8 % des points
 *               pourtant dedans par construction : contre 100 % sur CesiumMan.
 *            3. PROPAGATION : balayage rapide (8 passes, les 8 sens de parcours) qui
 *               étend |d| hors de la bande, en transportant le signe de la cellule
 *               d'origine. Hors grille : la distance rendue est celle du bord (positive),
 *               donc « dehors » : l'appelant garde ses capsules en secours.
 *
 *          LECTURE : `Sample` interpole trilinéairement, `Gradient` dérive par différences
 *          centrées (la normale de contact), `Project` pousse un point à l'isosurface + une
 *          épaisseur. Coût mesuré : voir DECISIONS (bloc « champ de distance signé »).
 *
 *          CE QUE ÇA NE FAIT PAS : le nombre d'enroulement généralisé (Jacobson, Kavan,
 *          Sorkine-Hornung, « Robust Inside-Outside Segmentation using Generalized Winding
 *          Numbers », SIGGRAPH 2013) donnerait un signe juste même sur un maillage
 *          franchement non étanche, au prix d'une somme sur TOUS les triangles par cellule.
 *          Nommé, non fait : la pseudonormale est mesurée d'abord, et c'est le contrôle
 *          positif de `Calibrate` qui dit si elle suffit sur un corps donné.
 *
 *          Zéro STL.
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKBODYSDF_H__
#define __NKENTSEU_NKPHYSICS_NKBODYSDF_H__
#include "NKPhysics/NkPhysicsTypes.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace physics {

		// D'OÙ VIENT LE SIGNE. La pseudonormale suppose une surface fermée et orientée ; mesuré le
		// 2026-09-05, elle rend 100 % sur CesiumMan mais **24,5 %** sur XBot et le centre du corps
		// « dehors » -- ces corps Mixamo sont deux coques ouvertes imbriquées. Le NOMBRE
		// D'ENROULEMENT GÉNÉRALISÉ (Jacobson, Kavan, Sorkine-Hornung, « Robust Inside-Outside
		// Segmentation using Generalized Winding Numbers », SIGGRAPH 2013) ne suppose RIEN : il somme
		// l'angle solide signé de chaque triangle vu du point (Van Oosterom & Strackee 1983), et un
		// point à l'intérieur de la coque externe rend ~1 même si une coque interne traverse.
		// Son prix : O(triangles) PAR POINT. D'où la grille de signe SÉPARÉE et grossière
		// (`signResolution`) -- le signe est une propriété topologique, il varie lentement ; la
		// distance, elle, garde la finesse de la grille principale.
		/**
		 * @brief Origine du signe du champ : NK_SDFSign_Pseudonormal (pseudonormale du triangle le plus proche, juste
		 *        sur une surface fermée) ou NK_SDFSign_Winding (nombre d'enroulement généralisé sur une grille de signe
		 *        à part ; mesuré rouge le 05/09/2026, à ne pas activer sans refaire la mesure).
		 * @ingroup PhysicsModule
		 */
		enum class NkSDFSign : uint8 {
			NK_SDFSign_Pseudonormal = 0, ///< rapide, exige une surface fermée
			// ⚠️ 🔴 MESURÉ LE 2026-09-05 : CETTE IMPLÉMENTATION NE MARCHE PAS ENCORE, ne pas l'activer
			// sans refaire la mesure. Sur CesiumMan (corps fermé, où la pseudonormale rend 100 %),
			// le contrôle positif tombe à 60,6 % (grille de signe 12), 49,6 % (16) et 31,5 % (24) :
			// il EMPIRE quand la résolution monte, ce qui désigne une erreur systématique et non une
			// limite d'échantillonnage. L'orientation a été écartée (le même critère sur |w| ne change
			// rien : 49,6 %). Sur XBot, 18,6 % et le centre du corps toujours « dehors ». Coût mesuré :
			// 0,4 s (CesiumMan, 4 672 triangles) à 4,1 s (XBot, 49 112) par construction, à 16³ de
			// grille de signe -- O(résolution³ x triangles), sans la hiérarchie de Barnes-Hut que
			// Jacobson décrit (approximation dipolaire par grappes), qui est le vrai lot.
			NK_SDFSign_Winding = 1, ///< Jacobson 2013 : ÉCRIT, MESURÉ, ROUGE : voir ci-dessus
		};

		// ── Primitives partagées (le champ ET la requête par particule les utilisent) ────────
		// Point le plus proche d'un triangle et RÉGION touchée (Ericson, « Real-Time Collision
		// Detection », §5.1.5) : 0 = face, 1..3 = arêtes ab / bc / ca, 4..6 = sommets a / b / c.
		/**
		 * @brief Point le plus proche de p sur le triangle abc, et la région touchée (Ericson, Real-Time Collision
		 *        Detection, § 5.1.5).
		 * @param p Point considéré.
		 * @param a Premier sommet du triangle.
		 * @param b Deuxième sommet du triangle.
		 * @param c Troisième sommet du triangle.
		 * @param outRegion Reçoit la région : 0 face, 1 à 3 arêtes ab, bc, ca, 4 à 6 sommets a, b, c.
		 * @return Le point le plus proche, sur le triangle.
		 */
		NkVec3f NkClosestOnTriangle(const NkVec3f &p, const NkVec3f &a, const NkVec3f &b, const NkVec3f &c,
									uint32 &outRegion) noexcept;
		// Poids de la pseudonormale selon la région (Bærentzen & Aanæs 2005) : une face décide seule,
		// une arête se partage entre deux faces, un sommet pèse son angle.
		/**
		 * @brief Poids d'un triangle dans la pseudonormale selon la région touchée (Bærentzen et Aanæs, 2005) : 2π pour
		 *        une face, π pour une arête, l'angle au sommet pour un sommet.
		 * @param a Premier sommet du triangle.
		 * @param b Deuxième sommet du triangle.
		 * @param c Troisième sommet du triangle.
		 * @param region Région rendue par NkClosestOnTriangle.
		 * @return Le poids, en radians.
		 */
		float32 NkTriangleCornerWeight(const NkVec3f &a, const NkVec3f &b, const NkVec3f &c, uint32 region) noexcept;

		/**
		 * @brief Réglages du champ : origine du signe et sa grille, résolution ou taille de cellule visée (bornée par
		 *        maxCells), marge autour du corps, largeur de la bande exacte, propagation hors de la bande, boîte
		 *        imposée facultative.
		 * @ingroup PhysicsModule
		 */
		struct NkBodySDFParams {
				NkSDFSign sign = NkSDFSign::NK_SDFSign_Pseudonormal; ///< Méthode de signature du champ de distance.
				uint32 signResolution = 16;		 ///< cellules sur le plus grand côté, pour la grille de SIGNE
				float32 windingThreshold = 0.5f; ///< w > seuil = dedans (Jacobson : 0,5 sépare les deux)
				uint32 resolution = 64;			 ///< cellules sur le PLUS GRAND côté de la boîte (si targetCellSize = 0)
				/// @brief CE QUI COMPTE POUR LE TISSU, c'est la taille de cellule -- pas le nombre de cellules :
				/// une cellule de 26 mm fait « respirer » l'isosurface d'une image à l'autre et étire un
				/// tissu de 6 mm. Quand `targetCellSize` > 0, c'est ELLE qui fixe la grille, et
				/// `maxCells` borne la dépense (au-delà, la cellule est agrandie jusqu'à tenir).
				float32 targetCellSize = 0.f;
				uint32 maxCells = 250000u; ///< Nombre maximal de cellules.
				float32 margin = 0.08f; ///< m ajoutés autour du corps (le tissu vit dehors)
				uint32 band = 2;		///< cellules de part et d'autre de chaque triangle (bande exacte)
				bool sweep = true;		///< propager hors de la bande (faux = seule la bande est juste)
				/// @brief BOÎTE IMPOSÉE : quand elle est donnée, la grille couvre CETTE boîte (plus la marge)
				/// au lieu du corps entier, et les triangles qui ne la croisent pas ne sont même pas
				/// rastérisés. C'est le levier des deux problèmes à la fois -- un vêtement n'a besoin
				/// que de sa zone : le foulard du cou, la jupe du bassin et des cuisses. À nombre de
				/// cellules égal, le volume plus petit donne une cellule BIEN plus fine (mesuré au lot
				/// précédent : 26 mm sur le corps entier faisait « respirer » l'isosurface d'une image
				/// à l'autre et étirait le tissu), et la bande coûte moins puisqu'elle voit moins de
				/// triangles.
				bool useBounds = false;
				NkVec3f boundsMin{}, boundsMax{}; ///< Coins de la boîte imposée (avec useBounds).
		};

		// Ce que la construction a mesuré (les témoins lisent ici).
		/**
		 * @brief Ce que la dernière construction a mesuré : taille de la grille, cellules de la bande, taille de
		 *        cellule, valeurs extrêmes, cellules dites dedans, triangles hors de la boîte imposée.
		 * @ingroup PhysicsModule
		 */
		struct NkBodySDFStats {
				uint32 nx = 0, ny = 0, nz = 0, cells = 0; ///< Cellules par axe et total.
				uint32 bandCells = 0; ///< cellules touchées par la bande exacte
				float32 cellSize = 0.f; ///< Taille d'une cellule.
				float32 minValue = 0.f, maxValue = 0.f; ///< Plus petite et plus grande distance du champ.
				uint32 negativeCells = 0;	 ///< cellules dites dedans
				uint32 skippedTriangles = 0; ///< triangles hors de la grille, jamais rastérisés (boîte imposée)
		};

		/**
		 * @brief Champ de distance signé d'un corps skinné, reconstruit à chaque pose : distance exacte dans une bande
		 *        autour des triangles, signe par la pseudonormale, propagation par balayage rapide hors de la bande.
		 *        Lecture trilinéaire, gradient par différences centrées, projection d'un point hors du corps.
		 * @ingroup PhysicsModule
		 */
		class NkBodySDF {
			public:
				NkBodySDFParams params; ///< Réglages de construction.

				// Reconstruit le champ pour cette pose. `verts` MONDE, `indices` = 3 par triangle.
				/**
				 * @brief Reconstruit le champ pour une pose selon params. Les tableaux ne sont pas gardés.
				 * @param verts Sommets, en repère monde.
				 * @param vertCount Nombre de sommets.
				 * @param indices Indices, trois par triangle.
				 * @param triCount Nombre de triangles.
				 * @return true si le champ est construit ; false si le maillage est vide ou si la taille de cellule est
				 *         nulle.
				 */
				bool Build(const NkVec3f *verts, uint32 vertCount, const uint32 *indices, uint32 triCount);

				/**
				 * @brief Indique si le champ est construit.
				 * @return true si la grille a au moins une cellule.
				 */
				bool Valid() const noexcept {
					return mStats.cells > 0;
				}

				/**
				 * @brief Mesures de la dernière construction.
				 * @return Les mesures, en lecture seule.
				 */
				const NkBodySDFStats &Stats() const noexcept {
					return mStats;
				}

				// Distance signée en p (négatif = dedans). Hors grille : distance au bord, positive.
				/**
				 * @brief Distance signée en un point, interpolée trilinéairement (négative dedans). Hors de la grille :
				 *        la distance au bord plus la valeur positive du bord.
				 * @param p Point, en repère monde.
				 * @return La distance en mètres ; 1e30 si le champ n'est pas construit.
				 */
				float32 Sample(const NkVec3f &p) const noexcept;
				// Gradient unitaire (la normale sortante) ; {0,1,0} si le champ est plat.
				/**
				 * @brief Gradient unitaire du champ en un point (normale sortante), par différences centrées d'une
				 *        cellule.
				 * @param p Point, en repère monde.
				 * @return Le gradient normalisé, ou (0, 1, 0) si le champ y est plat.
				 */
				NkVec3f Gradient(const NkVec3f &p) const noexcept;

				/**
				 * @brief Indique si un point est dans le corps.
				 * @param p Point, en repère monde.
				 * @return true si Sample(p) est négatif.
				 */
				bool Inside(const NkVec3f &p) const noexcept {
					return Sample(p) < 0.f;
				}

				// Si p est à moins de `offset` de la surface, le pousse à `offset` le long du
				// gradient et rend vrai (avec la normale utilisée).
				/**
				 * @brief Pousse un point à la distance offset de la surface, le long du gradient, s'il en est plus
				 *        près.
				 * @param p Point, déplacé s'il est trop près.
				 * @param offset Distance voulue à la surface, en mètres.
				 * @param outNormal Si non nul et si le point est poussé, reçoit la normale employée.
				 * @return true si le point a été poussé ; false s'il était déjà à offset ou plus loin.
				 */
				bool Project(NkVec3f &p, float32 offset, NkVec3f *outNormal = nullptr) const noexcept;

				// La boîte du champ (l'appelant élague ses requêtes avec).
				/**
				 * @brief Coin minimal de la boîte du champ.
				 * @return Le coin, en repère monde.
				 */
				const NkVec3f &Min() const noexcept {
					return mMin;
				}

				/**
				 * @brief Coin maximal de la boîte du champ.
				 * @return Le coin, en repère monde.
				 */
				const NkVec3f &Max() const noexcept {
					return mMax;
				}

				// ── CALIBRATION : un instrument neuf se vérifie AVANT de servir à juger ────
				// Trois épreuves sur le corps qui vient d'être construit, rendues en pourcentage
				// de reconnaissance ; `outNeg` = points lointains dits dedans (0 attendu).
				//   positif A : le centre de chaque triangle rentré de `depth` sous sa face ;
				//   positif B : le barycentre du corps (dedans par construction sur un humanoïde) ;
				//   négatif  : des points à 3 x la taille du corps.
				// Rend le taux du positif A (0..1). Un champ dont ce taux n'est pas ~1 ne juge rien.
				/**
				 * @brief Vérifie le champ sur le maillage qui l'a construit. Positif A : le centre d'un triangle sur
				 *        37, rentré de depth sous sa face, doit être dit dedans. Négatif : 256 points à trois fois la
				 *        diagonale de la boîte du champ doivent être dits dehors. Centre : le milieu de la boîte du
				 *        champ.
				 * @param verts Sommets, en repère monde (ceux de Build).
				 * @param indices Indices, trois par triangle.
				 * @param triCount Nombre de triangles.
				 * @param depth Profondeur sous la face, en mètres.
				 * @param outPositiveA Si non nul, reçoit le nombre de points du positif A dits dedans.
				 * @param outPositiveTotal Si non nul, reçoit le nombre de points du positif A.
				 * @param outNeg Si non nul, reçoit le nombre de points lointains dits dedans (0 attendu).
				 * @param outNegTotal Si non nul, reçoit le nombre de points lointains.
				 * @param outCenterInside Si non nul, reçoit true si le milieu de la boîte du champ est dit dedans.
				 * @return Le taux du positif A, de 0 à 1 ; 0 sans triangle utilisable. Un champ dont ce taux n'est pas
				 *         proche de 1 ne juge rien.
				 */
				float32 Calibrate(const NkVec3f *verts, const uint32 *indices, uint32 triCount, float32 depth,
								  uint32 *outPositiveA = nullptr, uint32 *outPositiveTotal = nullptr,
								  uint32 *outNeg = nullptr, uint32 *outNegTotal = nullptr,
								  bool *outCenterInside = nullptr) const;

				// MUTATION (témoin) : inverse le signe du champ. Tout ce qui juge doit rougir.
				/**
				 * @brief Mutation de témoin : inverse le signe de toutes les cellules. Tout ce qui juge le champ doit
				 *        alors échouer.
				 */
				void MutateFlipSign();
				// Nombre d'enroulement généralisé en p (Jacobson 2013) : ~1 dedans, ~0 dehors.
				// O(triangleCount) -- instrument, pas fonction par image.
				/**
				 * @brief Nombre d'enroulement généralisé en un point (Jacobson et al., 2013) : somme des angles solides
				 *        signés des triangles. Coûte un parcours de tous les triangles : c'est un instrument, pas un
				 *        calcul par image.
				 * @param p Point, en repère monde.
				 * @param verts Sommets, en repère monde.
				 * @param indices Indices, trois par triangle.
				 * @param triCount Nombre de triangles.
				 * @return Environ 1 dedans, environ 0 dehors.
				 */
				static float32 WindingNumber(const NkVec3f &p, const NkVec3f *verts, const uint32 *indices,
											 uint32 triCount) noexcept;

				// Coût de la dernière grille de signe (ms), 0 si mode pseudonormale.
				/**
				 * @brief Durée de calcul de la dernière grille de signe.
				 * @return La durée en millisecondes ; 0 en mode pseudonormale.
				 */
				float32 SignGridMs() const noexcept {
					return mSignMs;
				}

			private:
				NkVector<float32> mD;	// distance signée par cellule
				NkVector<uint8> mKnown; // 1 = cellule de la bande (valeur exacte)
				NkVec3f mMin{}, mMax{};
				float32 mCell = 0.f, mInvCell = 0.f;
				uint32 mNX = 0, mNY = 0, mNZ = 0;
				NkBodySDFStats mStats;
				float32 mSignMs = 0.f;

				uint32 Index(uint32 i, uint32 j, uint32 k) const noexcept {
					return (k * mNY + j) * mNX + i;
				}

				float32 At(int32 i, int32 j, int32 k) const noexcept;
		};

		// ── LA DISTANCE EXACTE, PAR PARTICULE, SANS GRILLE DE CHAMP ──────────────────────────
		// Mesuré le 2026-09-05 : le poste dominant du champ est la RASTÉRISATION de sa bande (chaque
		// triangle visite les cellules de sa boîte élargie), et ni la résolution ni la boîte du
		// vêtement ne l'ont fait bouger -- 22 à 29 ms par image. Et une grille pleine ne peut pas être
		// fine autour d'un objet creux : la cape gardait une cellule de 15 mm là où son tissu fait
		// 6 mm d'épaisseur. Ici il n'y a plus de champ du tout : les TRIANGLES sont rangés une fois
		// dans une grille uniforme (leur taille, pas celle du tissu), et chaque particule demande la
		// distance EXACTE au plus proche -- aucune interpolation, aucune cellule, aucune isosurface
		// qui « respire » d'une image à l'autre.
		//
		// Ce qu'on perd par rapport au champ : la distance loin de la surface (la requête a un rayon
		// maximal) et le gradient lissé. Ce qu'on gagne : l'exactitude là où le tissu est, et le coût
		// qui suit le nombre de PARTICULES au lieu du nombre de triangles x cellules.
		/**
		 * @brief Distance exacte au corps, par particule, sans grille de champ : les triangles sont rangés une fois
		 *        dans une grille uniforme, et chaque requête cherche le triangle le plus proche dans un rayon maximal.
		 *        Les sommets et les indices ne sont pas copiés.
		 * @ingroup PhysicsModule
		 */
		class NkBodyProximity {
			public:
				// `cellSize` <= 0 : déduite de la taille moyenne d'un triangle (le bon choix par défaut).
				/**
				 * @brief Range les triangles dans la grille. Les tableaux sont gardés par pointeur : ils doivent vivre
				 *        tant que les requêtes s'en servent.
				 * @param verts Sommets, en repère monde.
				 * @param vertCount Nombre de sommets.
				 * @param indices Indices, trois par triangle.
				 * @param triCount Nombre de triangles.
				 * @param cellSize Taille de cellule en mètres ; 0 ou moins : la taille moyenne d'un triangle (0,015 au
				 *                 moins).
				 * @return true si la grille est construite ; false si le maillage est vide.
				 */
				bool Build(const NkVec3f *verts, uint32 vertCount, const uint32 *indices, uint32 triCount,
						   float32 cellSize = 0.f);

				/**
				 * @brief Indique si la grille est construite.
				 * @return true si au moins un triangle est rangé.
				 */
				bool Valid() const noexcept {
					return mTriCount > 0;
				}

				// Distance SIGNÉE au corps et normale, si un triangle est à moins de `maxDist`.
				// Faux si rien n'est assez proche (l'appelant garde alors ses capsules).
				/**
				 * @brief Distance signée au corps et normale en un point, si un triangle est à moins de maxDist. Sur
				 *        une arête ou un sommet partagés, le côté se lit sur la pseudonormale des triangles qui se
				 *        partagent le point (pseudoNormal à true).
				 * @param p Point, en repère monde.
				 * @param maxDist Rayon de recherche, en mètres.
				 * @param outDist Reçoit la distance signée en mètres (négative dedans).
				 * @param outNormal Reçoit la normale sortante au point le plus proche.
				 * @return true si un triangle est assez proche ; false sinon, ou si la grille est vide.
				 */
				bool Query(const NkVec3f &p, float32 maxDist, float32 &outDist, NkVec3f &outNormal) const noexcept;
				/// @brief LE SIGNE SUR UNE ARÊTE OU UN SOMMET (04/12/2026 ; banc test_cloth_contact.cpp, DIAG 3a
				/// et K'). Quand le point le plus proche est sur une arête ou un sommet, plusieurs triangles se le
				/// partagent ; le côté (dedans / dehors) se lit sur leur PSEUDONORMALE, la somme de leurs normales
				/// pondérées par l'angle au point (Bærentzen & Aanæs 2005 : exacte sur un maillage fermé). Avant, la
				/// requête ne gardait qu'UN triangle (le premier rencontré) et lisait le côté sur SA normale : faux
				/// sur toute arête vive (angle intérieur < 90°, une couture d'oreiller, un bord mince cousu) et, sur
				/// une arête droite, dans le plan d'une des faces (mesuré : 9 010 points faux autour d'une table ; une
				/// particule à 34 mm DEHORS lue à -34 mm, poussée de r vers la table, la poussée rendue au départ,
				/// les contraintes la ramènent : 22,7 m/s). Les triangles se reconnaissent par leur point le plus
				/// proche (à 10 µm près), pas par la topologie : un bord cousu par des sommets doublés compte aussi.
				/// MUTATION : faux = l'ancien (un seul triangle), jamais en production.
				bool pseudoNormal = true;

				/**
				 * @brief Nombre de triangles rangés.
				 * @return Ce nombre, 0 si la grille est vide.
				 */
				uint32 TriangleCount() const noexcept {
					return mTriCount;
				}

				/**
				 * @brief Taille de cellule de la grille.
				 * @return La taille, en mètres.
				 */
				float32 CellSize() const noexcept {
					return mCell;
				}

				/**
				 * @brief Nombre de cellules de la grille.
				 * @return Ce nombre.
				 */
				uint32 CellCount() const noexcept {
					return mNX * mNY * mNZ;
				}

				// Triangles rangés (somme des insertions) : le coût de la construction se lit dessus.
				/**
				 * @brief Nombre total d'insertions de triangles dans les cellules (le coût de la construction se lit
				 *        dessus).
				 * @return Ce nombre.
				 */
				uint32 InsertionCount() const noexcept {
					return (uint32)mCellSort.Size();
				}

				// Boîte du corps : l'appelant rejette d'un test ce qui est loin (une cape pend
				// derrière : la plupart de ses particules ne sont jamais près du corps).
				/**
				 * @brief Coin minimal de la boîte du corps.
				 * @return Le coin, en repère monde.
				 */
				const NkVec3f &Min() const noexcept {
					return mMin;
				}

				/**
				 * @brief Coin maximal de la boîte du corps.
				 * @return Le coin, en repère monde.
				 */
				const NkVec3f &Max() const noexcept {
					return mMax;
				}

				// Requêtes servies depuis la dernière construction (le coût se lit dessus).
				/**
				 * @brief Nombre de requêtes servies depuis la dernière construction.
				 * @return Ce nombre.
				 */
				uint32 QueryCount() const noexcept {
					return mQueries;
				}

				/**
				 * @brief Nombre de tests point-triangle faits par les requêtes.
				 * @return Ce nombre.
				 */
				uint32 TriangleTests() const noexcept {
					return mTriTests;
				}

			private:
				const NkVec3f *mVerts = nullptr;
				const uint32 *mIdx = nullptr;
				uint32 mTriCount = 0;
				NkVec3f mMin{}, mMax{};
				float32 mCell = 0.f, mInvCell = 0.f;
				uint32 mNX = 0, mNY = 0, mNZ = 0;
				NkVector<uint32> mCellStart, mCellSort;
				mutable uint32 mQueries = 0, mTriTests = 0;
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKBODYSDF_H__
