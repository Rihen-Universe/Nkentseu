/**
 * @file NkSkinWeights.h
 * @brief Les poids de peau : combien chaque os tire chaque sommet ; poids automatiques (chaleur, voxels géodésiques,
 *        proximité), peinture, verrous et vérification.
 * @details Skin/ : la PEAU : le maillage qu'un squelette deforme, ses poids (automatiques et peints).
 *
 *          NkSkinWeights      jusqu'a 8 influences par sommet pendant l'EDITION (la
 *                             peinture en ajoute avant qu'on limite) ; le GPU en prend 4
 *          NkAutoWeights      les poids AUTOMATIQUES, deux methodes :
 *                               - CHALEUR (Baran & Popovic 2007, « Automatic Weights » de
 *                                 Blender) : chaque os chauffe les sommets dont il est le
 *                                 plus proche, la chaleur DIFFUSE sur la surface
 *                                 (laplacien cotangent) ;
 *                               - VOXELS GEODESIQUES (Dionne & de Lasa 2013, la liaison
 *                                 « geodesic voxel » de Maya et d'Unreal) : le volume est
 *                                 voxelise, la distance de chaque os se mesure A
 *                                 L'INTERIEUR du volume -- un bras colle au flanc ne tire
 *                                 pas le flanc, l'air entre eux ne compte pas ;
 *                             plus la PROXIMITE simple (l'os le plus proche), pour comparer.
 *          NkWeightBrush      la PEINTURE : ajouter, soustraire, lisser, remplacer ;
 *                             normalisation automatique, symetrie X
 *          NkCheckWeights     la VERIFICATION : os orphelins, sommets sans poids, sommes
 *                             fausses, trop d'influences
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKSKINWEIGHTS_H__
#define __NKENTSEU_NKANIMA_NKSKINWEIGHTS_H__

#include "NKAnima/Rig/NkArmature.h"
#include "NKAnima/Skin/NkSkinMesh.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Une influence : un os et son poids sur un sommet.
		 * @ingroup NKAnima
		 */
		struct NkSkinInfluence {
				int32 bone = -1; ///< Indice de l'os (-1 : case vide).
				float32 weight = 0.f; ///< Poids de cet os sur le sommet.
		};

		/**
		 * @brief Les poids de peau d'un maillage : jusqu'à kSlots influences par sommet pendant l'édition (la peinture
		 * en ajoute avant qu'on limite) ; le GPU en lit kGpu. Utilisé depuis un seul fil (l'éditeur ou l'outil qui le
		 * possède).
		 * @ingroup NKAnima
		 */
		class NkSkinWeights {
			public:
				/**
				 * @brief Le nombre d'influences gardées par sommet pendant l'édition.
				 */
				static constexpr uint32 kSlots = 8u; ///< influences gardees pendant l'edition
				/**
				 * @brief Le nombre d'influences par sommet que la peau du GPU lit.
				 */
				static constexpr uint32 kGpu = 4u; ///< celles que la peau du GPU lit

				/**
				 * @brief Dimensionne pour un nombre de sommets ; les sommets ajoutés n'ont pas de poids.
				 * @param vertexCount Le nombre de sommets.
				 */
				void Resize(uint32 vertexCount);

				/**
				 * @brief Retire tous les sommets et leurs poids.
				 */
				void Clear() {
					data.Clear();
					count = 0;
				}

				/**
				 * @brief Le nombre de sommets.
				 * @return Le nombre posé par Resize.
				 */
				uint32 VertexCount() const {
					return count;
				}

				/**
				 * @brief Le poids d'un os sur un sommet.
				 * @param v L'indice du sommet.
				 * @param bone L'indice de l'os.
				 * @return Le poids ; 0 si l'os ne tire pas le sommet ou hors bornes.
				 */
				float32 Get(uint32 v, int32 bone) const;
				/**
				 * @brief Pose le poids d'un os sur un sommet ; 0 retire l'influence. Sans place libre, l'influence la
				 * plus faible est remplacée.
				 * @param v L'indice du sommet.
				 * @param bone L'indice de l'os.
				 * @param w Le poids.
				 */
				void Set(uint32 v, int32 bone, float32 w);

				/**
				 * @brief Les influences d'un sommet.
				 * @param v L'indice du sommet (non vérifié).
				 * @return kSlots cases (bone = -1 pour une case vide), possédées par l'instance.
				 */
				const NkSkinInfluence *Of(uint32 v) const {
					return data.Data() + (usize)v * kSlots;
				}

				/**
				 * @brief Les influences d'un sommet, modifiables.
				 * @param v L'indice du sommet (non vérifié).
				 * @return kSlots cases, possédées par l'instance.
				 */
				NkSkinInfluence *Of(uint32 v) {
					return data.Data() + (usize)v * kSlots;
				}

				/**
				 * @brief Le nombre d'influences d'un sommet.
				 * @param v L'indice du sommet.
				 * @return Le nombre de cases occupées.
				 */
				uint32 InfluenceCount(uint32 v) const;
				/**
				 * @brief La somme des poids d'un sommet.
				 * @param v L'indice du sommet.
				 * @return La somme.
				 */
				float32 Sum(uint32 v) const;
				/**
				 * @brief Ramène la somme d'un sommet à 1 ; un sommet sans poids reste sans poids. Les os verrouillés
				 * gardent leur poids.
				 * @param v L'indice du sommet.
				 */
				void Normalize(uint32 v);
				/**
				 * @brief Normalise tous les sommets.
				 */
				void NormalizeAll();
				/**
				 * @brief Garde les `n` influences les plus fortes d'un sommet, puis renormalise.
				 * @param v L'indice du sommet.
				 * @param n Le nombre d'influences gardées.
				 */
				void Limit(uint32 v, uint32 n);
				/**
				 * @brief Limite tous les sommets à `n` influences.
				 * @param n Le nombre d'influences gardées.
				 */
				void LimitAll(uint32 n);
				/**
				 * @brief Retire les poids sous un seuil, puis renormalise.
				 * @param threshold Le seuil.
				 * @return Le nombre d'influences retirées.
				 */
				uint32 Prune(float32 threshold);
				/**
				 * @brief Les 4 influences les plus fortes, triées et normalisées : ce que le GPU reçoit.
				 * @param v L'indice du sommet.
				 * @param idx Reçoit les indices d'os (en flottants).
				 * @param w Reçoit les poids.
				 */
				void ToGpu(uint32 v, float32 idx[4], float32 w[4]) const;
				/**
				 * @brief Les kSlots cases, triées par poids décroissant, sans renormaliser : l'export écrit les 4
				 * premières dans JOINTS_0 et les 4 suivantes dans JOINTS_1 (ToGpu, lui, jette les cases 5 à 8).
				 * @param v L'indice du sommet.
				 * @param idx Reçoit les indices d'os (en flottants).
				 * @param w Reçoit les poids.
				 */
				void ToGpuAll(uint32 v, float32 idx[kSlots], float32 w[kSlots]) const;
				/**
				 * @brief Relit les 4 influences venues du GPU ou d'un fichier.
				 * @param v L'indice du sommet ; hors bornes, rien ne change.
				 * @param idx Les indices d'os (en flottants).
				 * @param w Les poids.
				 */
				void FromGpu(uint32 v, const float32 idx[4], const float32 w[4]);
				/**
				 * @brief Un os a disparu : les indices sont renumérotés, et le poids d'un os retiré passe à son
				 * héritier.
				 * @param remap Pour chaque ancien indice, le nouveau ; -1 pour un os retiré.
				 * @param heirs Pour chaque ancien indice, l'héritier de son poids (le parent, en général) ; < 0 pour
				 * perdre le poids.
				 */
				void RemapBones(const NkVector<int32> &remap, const NkVector<int32> &heirs);
				/**
				 * @brief Le miroir X des poids : chaque sommet d'un côté donne ses poids à son miroir, os remplacés par
				 * leur miroir.
				 * @param mesh Le maillage (sa table des miroirs).
				 * @param arm L'armature (les noms des os miroirs).
				 * @param fromLeft true : les sommets en x > 0 donnent ; false : ceux en x < 0.
				 * @return Le nombre de sommets écrits.
				 */
				uint32 MirrorX(const NkSkinMesh &mesh, const NkArmature &arm, bool fromLeft);

				// ── (05/10) LES VERROUS (le cadenas d'un groupe de sommets de Blender) ──
				/**
				 * @brief Verrouille ou libère un os : le poids d'un os verrouillé ne change plus, ni peint, ni repris
				 * par la normalisation, qui répartit le reste sur les os libres.
				 * @param bone L'indice de l'os.
				 * @param on true pour verrouiller.
				 */
				void Lock(int32 bone, bool on);
				/**
				 * @brief Un os est-il verrouillé ?
				 * @param bone L'indice de l'os.
				 * @return true s'il l'est.
				 */
				bool Locked(int32 bone) const;
				/**
				 * @brief La somme des poids verrouillés d'un sommet.
				 * @param v L'indice du sommet.
				 * @param skip Un os à ne pas compter ; -1 pour aucun.
				 * @return La somme.
				 */
				float32 LockedSum(uint32 v, int32 skip = -1) const;

				NkVector<NkSkinInfluence> data; ///< count * kSlots
				uint32 count = 0; ///< Nombre de sommets.
				NkVector<uint8> locks; ///< (05/10) un par os (vide : aucun verrou)
		};

		// =====================================================================
		// LES POIDS AUTOMATIQUES
		// =====================================================================
		/**
		 * @brief La méthode des poids automatiques.
		 * Chaleur : chaque os chauffe les sommets dont il est le plus proche, et la chaleur diffuse sur la surface
		 * (laplacien cotangent). Voxels géodésiques : le volume est voxelisé et la distance de chaque os se mesure à
		 * l'intérieur du volume (un bras collé au flanc ne tire pas le flanc). Proximité : l'os le plus proche, pour
		 * comparer.
		 * @ingroup NKAnima
		 */
		enum class NkAutoWeightMethod : uint8 {
			NK_AutoWeightMethod_Heat = 0, ///< Chaleur diffusée sur la surface.
			NK_AutoWeightMethod_Geodesic_Voxels, ///< Distance mesurée à l'intérieur du volume voxelisé.
			NK_AutoWeightMethod_Proximity, ///< L'os le plus proche, pour comparer.
			NK_AutoWeightMethod_Count ///< Nombre de méthodes ; ce n'en est pas une.
		};
		/**
		 * @brief Le nom affiché d'une méthode.
		 * @param m La méthode.
		 * @return Le nom (« Chaleur (diffusion sur la surface) »...) ; « ? » hors de l'énumération. Chaîne statique.
		 * @ingroup NKAnima
		 */
		const char *NkAutoWeightMethodName(NkAutoWeightMethod m);

		/**
		 * @brief Les réglages des poids automatiques.
		 * @ingroup NKAnima
		 */
		struct NkAutoWeightOptions {
				NkAutoWeightMethod method = NkAutoWeightMethod::NK_AutoWeightMethod_Heat; ///< Méthode employée.
				uint32 maxInfluences = 4;	 ///< limite finale (le GPU en lit 4)
				float32 pruneBelow = 0.01f;	 ///< poids retires sous ce seuil
				uint32 voxelResolution = 72; ///< voxels sur la plus grande dimension
				float32 falloff = 4.f;		 ///< exposant de la decroissance geodesique
				uint32 smoothPasses = 2;	 ///< lissages finaux sur la surface (voxels)
				/// @brief (08/12/2026, D8) chaleur : quand le point de l'os le plus proche d'un sommet
				/// tombe HORS du volume (os mal place, par exemple l'epaule derriere le dos), la visibilite se
				/// teste vers le point du segment le plus proche de lui qui est DANS le volume. Faux : comme avant.
				bool innerVisibility = false;
		};

		/**
		 * @brief Le compte rendu des poids automatiques.
		 * @ingroup NKAnima
		 */
		struct NkAutoWeightReport {
				bool ok = false; ///< Vrai si les poids ont été calculés.
				NkString message; ///< Ce qui s'est passé, pour l'utilisateur.
				uint32 iterations = 0;	///< chaleur : iterations du gradient conjugue (somme)
				uint32 solidVoxels = 0; ///< voxels : interieur + surface
				uint32 deformingBones = 0; ///< Nombre d'os qui déforment la peau.
		};

		/**
		 * @brief Calcule les poids d'un maillage pour les os déformants d'une armature, au repos.
		 * @param mesh Le maillage de la peau.
		 * @param arm L'armature.
		 * @param opt Les réglages (méthode, limite, seuil...).
		 * @param out Reçoit les poids.
		 * @param report Optionnel (nullptr) : reçoit le compte rendu.
		 * @return false si le calcul échoue (le compte rendu dit pourquoi).
		 * @ingroup NKAnima
		 */
		bool NkAutoWeights(const NkSkinMesh &mesh, const NkArmature &arm, const NkAutoWeightOptions &opt,
						   NkSkinWeights &out, NkAutoWeightReport *report = nullptr);

		// =====================================================================
		// LA PEINTURE
		// =====================================================================
		/**
		 * @brief Le mode du pinceau de poids : ajouter, soustraire, lisser, remplacer.
		 * @ingroup NKAnima
		 */
		enum class NkBrushMode : uint8 {
			NK_BrushMode_Add = 0, ///< Ajouter du poids.
			NK_BrushMode_Subtract, ///< Retirer du poids.
			NK_BrushMode_Smooth, ///< Lisser avec les voisins.
			NK_BrushMode_Replace, ///< Remplacer par la valeur visée.
			NK_BrushMode_Count ///< Nombre de modes ; ce n'en est pas un.
		};
		/**
		 * @brief Le nom affiché d'un mode de pinceau.
		 * @param m Le mode.
		 * @return « Ajouter », « Soustraire », « Lisser » ou « Remplacer » ; « ? » hors de l'énumération. Chaîne
		 * statique.
		 * @ingroup NKAnima
		 */
		const char *NkBrushModeName(NkBrushMode m);

		/**
		 * @brief Les réglages du pinceau de poids.
		 * @ingroup NKAnima
		 */
		struct NkWeightBrush {
				NkBrushMode mode = NkBrushMode::NK_BrushMode_Add; ///< Mode du pinceau.
				float32 strength = 0.5f; ///< 0..1 par touche
				float32 value = 1.f;	 ///< la valeur visee (REMPLACER)
				bool autoNormalize = true; ///< Vrai : la somme des poids du sommet est ramenée à 1 après la touche.
				bool symmetryX = false; ///< Vrai : la touche est reportée sur le sommet miroir en X.
		};

		/**
		 * @brief Une touche de pinceau : chaque sommet reçoit le pinceau au facteur donné.
		 * @param w Les poids ; modifiés en place.
		 * @param mesh Le maillage : les voisins (lissage) et le miroir (symétrie).
		 * @param arm L'armature : le nom de l'os miroir.
		 * @param bone L'os peint.
		 * @param brush Les réglages du pinceau.
		 * @param verts Les sommets touchés.
		 * @param factors Le facteur de chaque sommet, de 0 à 1 (la décroissance du pinceau, calculée par qui sait où il
		 *                est).
		 * @param n Le nombre de sommets.
		 * @return Le nombre de sommets changés.
		 * @ingroup NKAnima
		 */
		uint32 NkApplyBrush(NkSkinWeights &w, const NkSkinMesh &mesh, const NkArmature &arm, int32 bone,
							const NkWeightBrush &brush, const uint32 *verts, const float32 *factors, uint32 n);

		/**
		 * @brief Des valeurs par sommet (le dégradé) : chaque sommet vise un poids, atteint à la force donnée ;
		 *        normalisation, verrous et symétrie comme le pinceau.
		 * @param w Les poids ; modifiés en place.
		 * @param mesh Le maillage.
		 * @param arm L'armature.
		 * @param bone L'os peint.
		 * @param brush Les réglages (normalisation, symétrie).
		 * @param verts Les sommets touchés.
		 * @param values Le poids visé de chaque sommet.
		 * @param n Le nombre de sommets.
		 * @param force La part du chemin faite, de 0 à 1.
		 * @return Le nombre de sommets changés.
		 * @ingroup NKAnima
		 */
		uint32 NkApplyWeightValues(NkSkinWeights &w, const NkSkinMesh &mesh, const NkArmature &arm, int32 bone,
								   const NkWeightBrush &brush, const uint32 *verts, const float32 *values, uint32 n,
								   float32 force);

		// =====================================================================
		// LA VERIFICATION
		// =====================================================================
		/**
		 * @brief Le résultat de la vérification des poids : os orphelins, sommets sans poids, sommes fausses, trop
		 *        d'influences.
		 * @ingroup NKAnima
		 */
		struct NkWeightCheck {
				uint32 vertices = 0; ///< Nombre de sommets vérifiés.
				uint32 unweighted = 0;		  ///< aucun os ne les tire
				uint32 wrongSums = 0;		  ///< somme loin de 1
				uint32 tooManyInfluences = 0; ///< plus de 4 os
				uint32 maxInfluences = 0; ///< Plus grand nombre d'influences trouvé sur un sommet.
				NkVector<int32> orphanBones;		 ///< os deformants qui ne tirent aucun sommet
				NkVector<int32> nonDeformingBones;	 ///< os non deformants qui ont des poids
				NkVector<uint32> unweightedExamples; ///< les premiers sommets sans poids

				/**
				 * @brief Les poids sont-ils sains ?
				 * @return true sans sommet sans poids, sans somme fausse, sans excès d'influences ni os orphelin.
				 */
				bool Ok() const {
					return unweighted == 0 && wrongSums == 0 && tooManyInfluences == 0 && orphanBones.Empty();
				}

				/**
				 * @brief Une phrase par problème.
				 * @param arm L'armature (les noms des os).
				 * @return Le texte, ou « Les poids sont sains ».
				 */
				NkString Describe(const NkArmature &arm) const;
		};

		/**
		 * @brief Vérifie des poids.
		 * @param w Les poids.
		 * @param arm L'armature.
		 * @param tolerance L'écart toléré de la somme à 1.
		 * @return Le résultat.
		 * @ingroup NKAnima
		 */
		NkWeightCheck NkCheckWeights(const NkSkinWeights &w, const NkArmature &arm, float32 tolerance = 1e-3f);

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKSKINWEIGHTS_H__
