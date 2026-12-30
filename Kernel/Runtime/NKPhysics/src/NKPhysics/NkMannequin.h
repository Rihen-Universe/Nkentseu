/**
 * @file NkMannequin.h
 * @brief Corps d'un personnage skinné vu par le tissu : rôles d'un humanoïde, capsules par os ajustées sur la peau,
 *        test du point dans un maillage.
 * @details le CORPS d'un personnage skinné, vu par le tissu (2026-09-05).
 *          Rodolf : « simuler des vêtements sur des mannequins en mouvement sans que le
 *          tissu n'entre dans les mesh du mannequin ». Ce fichier est l'étage (a) de la
 *          réponse : des PROXIES -- une capsule par os, AJUSTÉE SUR LA PEAU du modèle au
 *          repos, posée chaque image par le squelette animé -- c'est ce que Chaos Cloth
 *          (Unreal) et le Cloth d'Unity font par défaut, à la main ; ici le rayon est lu
 *          sur les sommets skinnés. L'étage (b), la collision contre le maillage skinné
 *          lui-même, ne se décide qu'après la mesure : le test POINT-DANS-MAILLAGE
 *          (parité d'un lancer de rayon) en bas de ce fichier est ce qui la fait, et il
 *          répond à « n'entre pas dans les mesh », pas seulement « dans les capsules ».
 *
 *          NKPhysics ne voit ni NKRenderer ni NKAnima : le squelette entre en TABLEAUX
 *          BRUTS (parents, matrices monde de repos, noms), la peau en ÉCHANTILLONS
 *          (position au repos, quatre os, quatre poids) -- l'appelant (la sonde de la
 *          démo, plus tard Noge) les copie depuis son format. Même frontière que
 *          NkSkeletonView du ragdoll.
 *
 *          RÔLES D'UN HUMANOÏDE (NkHumanoidMap) : résolus par la STRUCTURE du squelette
 *          (hanches = le premier joint à trois enfants ; jambes = les chaînes qui
 *          descendent ; colonne = celle qui monte ; au premier joint à trois enfants sur
 *          la colonne, les bras partent de côté et le cou monte), les NOMS ne servant
 *          qu'à départager gauche et droite (« left / right / _L / _R / .L ») ; sans nom
 *          utile, la gauche du personnage est +x (convention glTF : il regarde +z).
 *          Mesuré sur CesiumMan (19 joints, noms « Skeleton_arm_joint_L__4_ ») et XBot /
 *          YBot (65 joints, « mixamorig:LeftArm ») : les deux se résolvent sans table de
 *          noms -- une table aurait connu Mixamo et pas CesiumMan.
 *
 *          CAPSULES (NkMannequin::Build) : une par joint j non racine, segment parent(j)
 *          -> j, portée par le repère de parent(j) (les sommets pesés par un os habitent
 *          le segment qui part de cet os vers ses enfants). Rayon = QUANTILE (défaut 0,9)
 *          des distances au segment des sommets dont l'os dominant est parent(j), chaque
 *          sommet compté pour le plus proche des segments enfants de son os. Le maximum
 *          gonflerait la capsule d'un torse à la largeur des épaules ; la médiane la
 *          creuserait ; 0,9 laisse dépasser 10 % des sommets -- et c'est le test
 *          point-dans-maillage qui dit ensuite combien de particules ça laisse entrer.
 *          Les doigts sont fusionnés : une capsule par main, de la main au bout du plus
 *          long doigt (65 joints -> 34 capsules sur XBot, 30 de moins par sous-pas).
 *
 *          Zéro STL (qsort de la libc pour le quantile, comme strcmp ailleurs).
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKMANNEQUIN_H__
#define __NKENTSEU_NKPHYSICS_NKMANNEQUIN_H__
#include "NKPhysics/NkPhysicsTypes.h"
#include "NKCollision/NkColShapes.h"
#include "NKMath/NkMat.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace physics {

		// ── Rôles d'un humanoïde ──────────────────────────────────────────────
		/**
		 * @brief Rôles des os d'un humanoïde (hanches, colonne, poitrine, cou, tête, bras, avant-bras, mains, cuisses,
		 *        jambes, pieds, gauches et droits), indices de NkHumanoidMap::joint. NK_HumanBone_Count en donne le
		 *        nombre.
		 * @ingroup PhysicsModule
		 */
		enum NkHumanBone : uint8 {
			NK_HumanBone_Hips = 0, ///< Bassin.
			NK_HumanBone_Spine, ///< premier joint au-dessus des hanches
			NK_HumanBone_Chest, ///< le joint d'où partent les bras et le cou
			NK_HumanBone_Neck, ///< Cou.
			NK_HumanBone_Head, ///< Tête.
			NK_HumanBone_Head_Top, ///< feuille au-dessus de la tête (si elle existe)
			NK_HumanBone_L_Shoulder, ///< Épaule gauche.
			NK_HumanBone_L_Upper_ARM, ///< Bras gauche.
			NK_HumanBone_L_Forearm, ///< Avant-bras gauche.
			NK_HumanBone_L_Hand, ///< Main gauche.
			NK_HumanBone_R_Shoulder, ///< Épaule droite.
			NK_HumanBone_R_Upper_ARM, ///< Bras droit.
			NK_HumanBone_R_Forearm, ///< Avant-bras droit.
			NK_HumanBone_R_Hand, ///< Main droite.
			NK_HumanBone_L_Upper_Leg, ///< Cuisse gauche.
			NK_HumanBone_L_Lower_Leg, ///< Jambe gauche.
			NK_HumanBone_L_Foot, ///< Pied gauche.
			NK_HumanBone_R_Upper_Leg, ///< Cuisse droite.
			NK_HumanBone_R_Lower_Leg, ///< Jambe droite.
			NK_HumanBone_R_Foot, ///< Pied droit.
			NK_HumanBone_Count ///< Nombre d'os.
		};

		// Le squelette tel que NKPhysics le lit : tableaux bruts, aucune copie.
		/**
		 * @brief Squelette tel que NKPhysics le lit, en tableaux bruts et sans copie : parent de chaque joint (-1 pour
		 *        une racine), matrices monde de la pose de repos, noms facultatifs, nombre de joints. Les tableaux
		 *        appartiennent à l'appelant.
		 * @ingroup PhysicsModule
		 */
		struct NkSkeletonBind {
				const int32 *parent = nullptr;		  ///< parent de chaque joint (-1 = racine), en indice de joint
				const math::NkMat4f *world = nullptr; ///< pose de REPOS, monde (bind)
				const char *const *names = nullptr;	  ///< noms (nullptr = sans noms)
				uint32 count = 0; ///< Nombre d'articulations du squelette.
		};

		/**
		 * @brief Correspondance entre les rôles d'un humanoïde et les joints d'un squelette (-1 pour un rôle non
		 *        trouvé), résolue par la structure du squelette ; les noms ne servent qu'à départager gauche et droite.
		 * @ingroup PhysicsModule
		 */
		struct NkHumanoidMap {
				int32 joint[NK_HumanBone_Count]; ///< Pour chaque os humain, l'articulation correspondante du squelette.

				/** @brief Une correspondance vide : chaque os humanoïde vaut -1 (aucune articulation). */
				NkHumanoidMap() {
					for (uint32 k = 0; k < NK_HumanBone_Count; ++k)
						joint[k] = -1;
				}

				// Résolution structurelle (en-tête). Vrai si hanches, poitrine, deux cuisses et deux
				// bras (haut du bras) sont trouvés -- le minimum pour un vêtement.
				/**
				 * @brief Résout les rôles par la structure du squelette : les hanches sont le premier joint à trois
				 *        enfants, les jambes descendent, la colonne monte, et à la poitrine les bras partent de côté.
				 *        Sans nom utile, la gauche du personnage est +x.
				 * @param skel Squelette au repos.
				 * @return true si les hanches, la poitrine, les deux cuisses et les deux bras sont trouvés (le minimum
				 *         pour un vêtement) ; false sinon, ou si le squelette a moins de trois joints.
				 */
				bool Resolve(const NkSkeletonBind &skel);

				/**
				 * @brief Nombre de rôles trouvés.
				 * @return Ce nombre, de 0 à NK_HumanBone_Count.
				 */
				uint32 Found() const noexcept {
					uint32 n = 0;
					for (uint32 k = 0; k < NK_HumanBone_Count; ++k)
						if (joint[k] >= 0)
							++n;
					return n;
				}

				/**
				 * @brief Indique si un rôle est trouvé.
				 * @param b Rôle cherché.
				 * @return true si joint[b] est un indice valide.
				 */
				bool Has(NkHumanBone b) const noexcept {
					return joint[b] >= 0;
				}

				/**
				 * @brief Nom lisible d'un rôle, en français sans accents.
				 * @param b Rôle.
				 * @return Le nom (« hanches », « bras G »...), ou « ? » hors bornes.
				 */
				static const char *RoleName(NkHumanBone b) noexcept;
		};

		// Un sommet de la peau au REPOS (position monde à la pose de repos), ses os et ses poids.
		/**
		 * @brief Un sommet de la peau au repos : position monde, jusqu'à quatre os (-1 pour aucun) et leurs poids.
		 * @ingroup PhysicsModule
		 */
		struct NkSkinSample {
				NkVec3f pos; ///< Position du point de peau.
				int32 bone[4] = {-1, -1, -1, -1}; ///< Os qui l'influencent (-1 : aucun).
				float32 w[4] = {0.f, 0.f, 0.f, 0.f}; ///< Poids de chaque os.
		};

		/**
		 * @brief Réglages de construction des capsules : quantile des distances retenu pour le rayon, rayon plancher,
		 *        marge ajoutée à chaque rayon, nombre minimal de sommets, fusion des doigts.
		 * @ingroup PhysicsModule
		 */
		struct NkMannequinParams {
				float32 quantile = 0.9f;   ///< fraction des sommets de l'os SOUS le rayon (en-tête)
				float32 minRadius = 0.01f; ///< m : rayon plancher (os sans sommet, doigts)
				float32 margin = 0.f;	   ///< m : ajouté à chaque rayon (l'aisance se met plutôt sur le vêtement)
				uint32 minSamples = 6;	   ///< sous ce nombre de sommets, le rayon est hérité du parent ou plancher
				bool mergeFingers = true;  ///< une capsule par main, de la main au bout du plus long doigt
		};

		// Une capsule de repos, dans le repère de l'os qui la porte.
		/**
		 * @brief Capsule de repos d'un segment parent(j) vers j : ses extrémités dans le repère de l'os qui la porte
		 *        (owner = parent(j)), son rayon et le nombre de sommets qui l'ont mesuré.
		 * @ingroup PhysicsModule
		 */
		struct NkMannequinCapsule {
				int32 owner = -1;		///< os dont le repère porte la capsule (parent(j))
				int32 joint = -1;		///< l'extrémité : j
				NkVec3f localA, localB; ///< extrémités dans le repère de `owner` (repos)
				float32 radius = 0.f;	///< m
				uint32 samples = 0;		///< sommets qui ont servi au rayon
		};

		/**
		 * @brief Corps d'un personnage skinné vu par le tissu : une capsule par segment d'os, ajustée sur la peau au
		 *        repos, et posée à chaque image par le squelette animé.
		 * @ingroup PhysicsModule
		 */
		class NkMannequin {
			public:
				NkMannequinParams params; ///< Réglages du mannequin.

				// Capsules par os depuis la peau au repos (en-tête). `map` (optionnelle) sert à
				// fusionner les doigts ; sans elle, chaque segment garde sa capsule.
				/**
				 * @brief Construit les capsules depuis la peau au repos : une par joint non racine, rayon pris au
				 *        quantile params.quantile des distances au segment des sommets de l'os (rayon du parent ou
				 *        plancher sous params.minSamples sommets). Remplace les capsules d'avant.
				 * @param skel Squelette au repos.
				 * @param samples Sommets de la peau au repos.
				 * @param sampleCount Nombre de sommets.
				 * @param map Carte humanoïde facultative : elle sert à fusionner les doigts en une capsule par main ;
				 *            sans elle, chaque segment garde sa capsule.
				 * @return true si au moins une capsule est construite ; false si le squelette a moins de deux joints ou
				 *         n'a pas ses tableaux.
				 */
				bool Build(const NkSkeletonBind &skel, const NkSkinSample *samples, uint32 sampleCount,
						   const NkHumanoidMap *map = nullptr);
				// Pose : les capsules MONDE pour une pose donnée (matrices monde par joint, même ordre).
				// `out` est vidée puis remplie, TOUJOURS dans le même ordre : c'est ce qui permet au
				// tissu d'interpoler entre deux poses (collidersPrev / colliders).
				/**
				 * @brief Capsules en repère monde pour une pose : chaque capsule suit la matrice de son os porteur,
				 *        rayon augmenté de params.margin. L'ordre est toujours le même, ce qui permet au tissu
				 *        d'interpoler entre deux poses.
				 * @param jointWorld Matrices monde des joints, dans l'ordre du squelette.
				 * @param jointCount Nombre de matrices ; une capsule dont l'os porteur est hors bornes est sautée.
				 * @param out Vidée, puis remplie des capsules monde.
				 */
				void Pose(const math::NkMat4f *jointWorld, uint32 jointCount, NkVector<collision::NkShape> &out) const;

				/**
				 * @brief Nombre de capsules construites.
				 * @return Ce nombre.
				 */
				uint32 CapsuleCount() const noexcept {
					return (uint32)mCaps.Size();
				}

				/**
				 * @brief Capsule de repos d'indice i.
				 * @param i Indice, inférieur à CapsuleCount() (aucun contrôle).
				 * @return La capsule, en lecture seule.
				 */
				const NkMannequinCapsule &Capsule(uint32 i) const noexcept {
					return mCaps[i];
				}

				// Rayon de repos du segment parent(j) -> j (0 si aucune capsule ne finit en j).
				/**
				 * @brief Rayon de repos du segment parent(j) vers j.
				 * @param j Joint d'arrivée du segment.
				 * @return Le rayon en mètres, 0 si aucune capsule de rayon positif ne finit en j.
				 */
				float32 RadiusTo(int32 j) const noexcept;
				// Rayon max des capsules PORTÉES par l'os b (0 si aucune).
				/**
				 * @brief Plus grand rayon des capsules portées par l'os b.
				 * @param b Os porteur.
				 * @return Le rayon en mètres, 0 s'il ne porte aucune capsule.
				 */
				float32 RadiusOf(int32 b) const noexcept;

				/**
				 * @brief Nombre de joints du squelette lu par le dernier Build.
				 * @return Ce nombre.
				 */
				uint32 JointCount() const noexcept {
					return mJointCount;
				}

			private:
				NkVector<NkMannequinCapsule> mCaps;
				uint32 mJointCount = 0;
		};

		// ── Point dans un maillage fermé : parité d'un lancer de rayon ────────
		// Le maillage skinné de l'image (sommets monde, indices), une grille sur (y, z) et un
		// rayon selon +x par requête. C'est LE test qui répond à « le tissu n'entre pas dans
		// les mesh » : une particule dont le rayon +x coupe un nombre IMPAIR de triangles est
		// dedans (Möller-Trumbore de NKCollision, NkRayTriangle3D). Pas d'épaisseur : le
		// centre de la particule est dedans ou pas ; l'épaisseur du tissu se mesure à part.
		/**
		 * @brief Test du point dans un maillage : parité d'un rayon presque parallèle à +x, accéléré par une grille sur
		 *        (y, z) ; plus un second test par le triangle le plus proche, qui ne suppose pas de surface fermée. Les
		 *        sommets et les indices ne sont pas copiés.
		 * @ingroup PhysicsModule
		 */
		class NkMeshInsideTester {
			public:
				// Reconstruit la grille (par image sur un maillage animé). cellsY x cellsZ cellules.
				/**
				 * @brief Reconstruit la grille pour un maillage (à chaque image sur un maillage animé). Les tableaux
				 *        sont gardés par pointeur : ils doivent vivre tant que le testeur s'en sert. Un maillage vide
				 *        rend le testeur vide.
				 * @param verts Sommets, en repère monde.
				 * @param vertCount Nombre de sommets.
				 * @param indices Indices, trois par triangle.
				 * @param triCount Nombre de triangles.
				 * @param cellsY Nombre de cellules de la grille selon y (32 par défaut, au moins 1).
				 * @param cellsZ Nombre de cellules de la grille selon z (32 par défaut, au moins 1).
				 */
				void Build(const NkVec3f *verts, uint32 vertCount, const uint32 *indices, uint32 triCount,
						   uint32 cellsY = 32, uint32 cellsZ = 32);
				/**
				 * @brief Teste si un point est dans le maillage par la parité des triangles coupés par le rayon. Exige
				 *        une surface fermée : sur un personnage fait de coques ouvertes qui se recouvrent, la réponse
				 *        est souvent fausse.
				 * @param p Point testé, en repère monde.
				 * @return true si le rayon coupe un nombre impair de triangles ; false hors de la boîte du maillage ou
				 *         si le testeur est vide.
				 */
				bool Inside(const NkVec3f &p) const noexcept;
				// ⚠ LA PARITÉ EXIGE UNE SURFACE FERMÉE, et un personnage de production n'en est pas
				// une. Mesuré le 2026-09-05 sur XBot et YBot (Mixamo) par un contrôle POSITIF -- le
				// centre de chaque triangle rentré de 1 cm sous sa face, qui est dedans par
				// construction : la parité n'en reconnaît que **47,4 %** (XBot) et **48,8 %**
				// (YBot). Le corps est fait de plusieurs coques ouvertes qui se recouvrent (surface
				// + articulations), et un rayon en traverse deux là où il devrait en traverser une.
				// Le contrôle NÉGATIF, lui, est vert (0 / 512 points à 3 m dits dedans).
				// D'où ce second test : le TRIANGLE LE PLUS PROCHE et le signe de sa normale
				// (pseudonormale ; Ericson, « Real-Time Collision Detection », §5.1.5). Il ne
				// suppose rien de fermé, il coûte O(triangles) par requête -- c'est un instrument de
				// mesure, pas un test par image. `outDepth` (optionnel) rend la profondeur en m.
				/**
				 * @brief Teste si un point est dans le maillage par le triangle le plus proche et le signe de sa
				 *        normale. Ne suppose rien de fermé, mais coûte un parcours de tous les triangles par requête :
				 *        c'est un instrument de mesure.
				 * @param p Point testé, en repère monde.
				 * @param outDepth Si non nul, reçoit la profondeur sous la surface en mètres (0 si le point est
				 *                 dehors).
				 * @return true si le point est derrière le triangle le plus proche ; false sinon, ou si le testeur est
				 *         vide.
				 */
				bool InsideNearest(const NkVec3f &p, float32 *outDepth = nullptr) const noexcept;
				/**
				 * @brief Compte les points dedans selon InsideNearest.
				 * @param pts Points testés.
				 * @param count Nombre de points.
				 * @param outMaxDepth Si non nul, reçoit la plus grande profondeur trouvée, en mètres.
				 * @return Le nombre de points dedans.
				 */
				uint32 CountInsideNearest(const NkVec3f *pts, uint32 count,
										  float32 *outMaxDepth = nullptr) const noexcept;
				// Nombre de points dedans parmi `count` ; `firstInside` (optionnel) = premier indice trouvé.
				/**
				 * @brief Compte les points dedans selon Inside (parité).
				 * @param pts Points testés.
				 * @param count Nombre de points.
				 * @param firstInside Si non nul, reçoit l'indice du premier point dedans, ou -1.
				 * @return Le nombre de points dedans.
				 */
				uint32 CountInside(const NkVec3f *pts, uint32 count, int32 *firstInside = nullptr) const noexcept;

				/**
				 * @brief Nombre de triangles du maillage posé par Build.
				 * @return Ce nombre, 0 si le testeur est vide.
				 */
				uint32 TriangleCount() const noexcept {
					return mTriCount;
				}

			private:
				const NkVec3f *mVerts = nullptr;
				const uint32 *mIdx = nullptr;
				uint32 mTriCount = 0;
				NkVec3f mMin, mMax;
				uint32 mCY = 0, mCZ = 0;
				NkVector<uint32> mCellStart; // CSR : mCY * mCZ + 1
				NkVector<uint32> mCellSort;
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKMANNEQUIN_H__
