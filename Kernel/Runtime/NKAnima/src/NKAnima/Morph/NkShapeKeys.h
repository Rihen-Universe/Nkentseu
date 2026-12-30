/**
 * @file NkShapeKeys.h
 * @brief Les formes clés d'un maillage : une base et des formes absolues, leurs curseurs, leurs pinceaux de
 *        sculpture, leur miroir, et leurs pilotes par les os.
 * @details Morph/ : les FORMES (shape keys de Blender, blend shapes de Maya et d'UE5, morph targets de glTF).
 *
 *          FICHIER: NKAnima/Morph/NkShapeKeys.h
 *          les FORMES d'un maillage : une BASE et des CIBLES, chacune avec
 *            sa valeur (un curseur 0..1), relative a la base ou a une AUTRE forme.
 *
 *            RESULTAT = base + somme_k  valeur_k * (forme_k - relative_k)
 *
 *            C'est exactement la regle des formes RELATIVES de Blender : une forme
 *            « sourire_large » relative a « sourire » n'ajoute que ce qui DEPASSE le
 *            sourire. A 0,5, une forme relative a la base rend la MOYENNE EXACTE de la
 *            base et de la cible (c'est le temoin du banc).
 *
 *            PILOTES (formes « correctives ») : la valeur d'une forme peut etre DEDUITE
 *            de la rotation d'un os (le coude plie a 90 deg -> la forme « coude_plie »
 *            a 1), par une rampe lineaire bornee -- le pilote d'un os de Blender, le
 *            « pose driver » d'UE5. Une forme peut aussi etre jouee par une PISTE du
 *            clip (NkAnimationClip::morphTracks, appariee par NOM).
 *
 *          ⚠️ LES FORMES SONT STOCKEES EN POSITIONS ABSOLUES (comme Blender), pas en
 *             deltas : « relative a » se calcule alors sans cas particulier, et une
 *             forme survit au changement de sa relative. glTF, lui, veut des deltas
 *             par rapport a la base : la conversion est faite a l'import / a l'export.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKSHAPEKEYS_H__
#define __NKENTSEU_NKANIMA_NKSHAPEKEYS_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {

		struct NkSkinMesh;

		/**
		 * @brief (05/10) LES PINCEAUX DE SCULPTURE d'une forme : SAISIR (le
		 * deplacement, MoveVertices), LISSER (le decalage tend vers celui des
		 * voisins), GONFLER / DEGONFLER (le long de la normale), EFFACER (retour
		 * vers la forme de reference).
		 */
		enum class NkShapeBrush : uint8 {
			NK_ShapeBrush_Grab = 0, ///< Saisir : déplace les sommets.
			NK_ShapeBrush_Smooth, ///< Lisser : le décalage tend vers celui des voisins.
			NK_ShapeBrush_Inflate, ///< Gonfler le long de la normale.
			NK_ShapeBrush_Deflate, ///< Dégonfler le long de la normale.
			NK_ShapeBrush_Erase, ///< Effacer : retour vers la forme de référence.
			NK_ShapeBrush_Count ///< Nombre de pinceaux ; ce n'en est pas un.
		};
		/**
		 * @brief Le nom affiché d'un pinceau.
		 * @param b Le pinceau.
		 * @return « Saisir », « Lisser », « Gonfler », « Dégonfler » ou « Effacer » ; « ? » hors de l'énumération.
		 * Chaîne statique.
		 * @ingroup NKAnima
		 */
		const char *NkShapeBrushName(NkShapeBrush b);

		class NkAnimationClip;

		/**
		 * @brief Ce qui pilote une forme (en plus de son curseur).
		 */
		enum class NkShapeDriverKind : uint8 {
			NK_ShapeDriverKind_None = 0, ///< Rien d'autre que le curseur.
			NK_ShapeDriverKind_Bone_Rotation, ///< l'angle d'un os par rapport a son repos
		};

		/**
		 * @brief Le pilote d'une forme : l'angle d'un os, par rapport à son repos, ramené de [angleMin, angleMax] à [0,
		 * 1].
		 * @ingroup NKAnima
		 */
		struct NkShapeDriver {
				NkShapeDriverKind kind = NkShapeDriverKind::NK_ShapeDriverKind_None; ///< Ce qui pilote la forme.
				NkString bone;			 ///< le nom de l'os qui pilote
				uint8 axis = 3;			 ///< 0 X, 1 Y, 2 Z (angle autour de l'axe local), 3 angle total
				float32 angleMin = 0.f;	 ///< degres : la forme vaut 0 ici...
				float32 angleMax = 90.f; ///< ...et 1 la
		};

		/**
		 * @brief Une forme clé : des positions absolues (une par sommet), sa valeur, son curseur et sa forme de
		 * référence.
		 * @ingroup NKAnima
		 */
		struct NkShapeKey {
				NkString name; ///< Nom de la forme.
				NkVector<math::NkVec3f> positions; ///< absolues, une par sommet
				float32 value = 0.f; ///< Valeur du curseur.
				float32 sliderMin = 0.f, sliderMax = 1.f; ///< Bornes du curseur.
				int32 relativeTo = 0; ///< la forme de reference (0 = la base)
				bool mute = false; ///< Vrai : la forme est ignorée.
				NkShapeDriver driver; ///< Pilote de la forme, en plus du curseur.
		};

		/**
		 * @brief L'ensemble des formes clés d'un maillage ; keys[0] est la base (« Base »), qui ne se pondère pas.
		 * Utilisé depuis un seul fil (l'éditeur ou le lecteur qui le possède).
		 * @ingroup NKAnima
		 */
		class NkShapeKeySet {
			public:
				/// @brief keys[0] est la BASE (« Base ») ; elle ne se pondere pas.
				NkVector<NkShapeKey> keys;

				/**
				 * @brief Le nombre de formes, la base comprise.
				 * @return La taille de `keys`.
				 */
				uint32 Count() const {
					return (uint32)keys.Size();
				}

				/**
				 * @brief Le nombre de sommets.
				 * @return Le nombre de positions de la base ; 0 sans base.
				 */
				uint32 VertexCount() const {
					return keys.Empty() ? 0u : (uint32)keys[0].positions.Size();
				}

				/**
				 * @brief La base est-elle posée ?
				 * @return true s'il y a au moins une forme.
				 */
				bool HasBasis() const {
					return !keys.Empty();
				}

				/**
				 * @brief La forme d'un nom.
				 * @param name Le nom cherché (comparaison exacte).
				 * @return L'indice de la forme, ou -1.
				 */
				int32 Find(const char *name) const;
				/**
				 * @brief Pose la base ; efface les autres formes si le nombre de sommets change.
				 * @param pos Les positions de repos, dans l'espace du modèle (copiées).
				 * @param n Le nombre de sommets.
				 */
				void SetBasis(const math::NkVec3f *pos, uint32 n);
				/**
				 * @brief Ajoute une forme neuve, copie de la base, qu'on sculpte ensuite.
				 * @param name Le nom voulu, rendu unique (UniqueName).
				 * @return L'indice de la forme ; -1 sans base.
				 */
				int32 AddFromBasis(const char *name);
				/**
				 * @brief Ajoute une forme depuis des positions données : le maillage déformé tel qu'il est à l'écran
				 * devient une cible.
				 * @param name Le nom voulu, rendu unique.
				 * @param pos Les positions absolues (copiées).
				 * @param n Le nombre de sommets ; doit égaler VertexCount().
				 * @return L'indice de la forme ; -1 sans base, si `pos` est nul ou si `n` ne correspond pas.
				 */
				int32 AddFromPositions(const char *name, const math::NkVec3f *pos, uint32 n);
				/**
				 * @brief Le mélange courant (Evaluate) devient une forme.
				 * @param name Le nom voulu, rendu unique.
				 * @return L'indice de la forme ; -1 sans base.
				 */
				int32 AddFromMix(const char *name);
				/**
				 * @brief Retire une forme ; celles qui s'y référaient se réfèrent à la base.
				 * @param k L'indice de la forme.
				 * @return false pour la base ou hors bornes.
				 */
				bool Remove(uint32 k);
				/**
				 * @brief Renomme une forme, en rendant le nom unique.
				 * @param k L'indice de la forme.
				 * @param name Le nom voulu.
				 * @return Le nom posé ; vide hors bornes.
				 */
				NkString Rename(uint32 k, const char *name);
				/**
				 * @brief Un nom libre : `wanted` s'il est libre, sinon `wanted` suivi de « .001 », « .002 »...
				 * @param wanted Le nom voulu ; nul ou vide donne « Forme ».
				 * @param skip L'indice d'une forme à ne pas compter (celle qu'on renomme) ; -1 pour aucune.
				 * @return Le nom libre (nouvelle chaîne).
				 */
				NkString UniqueName(const char *wanted, int32 skip = -1) const;
				/**
				 * @brief La valeur d'une forme, bornée à son curseur [sliderMin, sliderMax].
				 * @param k L'indice de la forme ; la base et hors bornes sont ignorés.
				 * @param v La valeur.
				 */
				void SetValue(uint32 k, float32 v);
				/**
				 * @brief Déplace des sommets d'une forme.
				 * @param k L'indice de la forme.
				 * @param verts Les indices des sommets.
				 * @param factors Le facteur de chaque sommet (l'atténuation du pinceau), de 0 à 1.
				 * @param n Le nombre de sommets.
				 * @param delta Le déplacement, dans l'espace du modèle.
				 * @param symmetry true : le miroir de chaque sommet reçoit le déplacement en miroir X.
				 * @param mirror La table des miroirs (-1 : aucun) ; peut être nulle sans symétrie.
				 */
				void MoveVertices(uint32 k, const uint32 *verts, const float32 *factors, uint32 n,
								  const math::NkVec3f &delta, bool symmetry, const NkVector<int32> *mirror);
				/**
				 * @brief Un coup de pinceau de sculpture, sauf Saisir (qui passe par MoveVertices).
				 * @param k L'indice de la forme.
				 * @param brush Le pinceau.
				 * @param verts Les indices des sommets touchés.
				 * @param factors Le facteur de chaque sommet, de 0 à 1.
				 * @param n Le nombre de sommets.
				 * @param amount La hauteur de Gonfler ou Dégonfler, dans l'unité du maillage.
				 * @param mesh Le maillage : les voisins (Lisser), les normales (Gonfler), le miroir.
				 * @param symmetry true : le miroir de chaque sommet reçoit le coup en miroir X.
				 */
				void SculptVertices(uint32 k, NkShapeBrush brush, const uint32 *verts, const float32 *factors, uint32 n,
									float32 amount, const NkSkinMesh &mesh, bool symmetry);
				/**
				 * @brief Le miroir X d'une forme : « sourire.L » donne « sourire.R » (nouvelle forme ou mise à jour).
				 * @param k L'indice de la forme.
				 * @param mirror La table des miroirs, une entrée par sommet (-1 : aucun).
				 * @param newName Optionnel (nullptr) : le nom de la forme miroir ; sinon déduit du côté.
				 * @return L'indice de la forme miroir ; -1 pour la base, hors bornes ou si la table ne correspond pas.
				 */
				int32 Mirror(uint32 k, const NkVector<int32> &mirror, const char *newName = nullptr);

				/**
				 * @brief Le maillage déformé pour des valeurs données.
				 * @param out Reçoit une position par sommet.
				 * @param values Optionnel (nullptr) : une valeur par forme ; sinon les valeurs des formes.
				 */
				void Evaluate(NkVector<math::NkVec3f> &out, const float32 *values = nullptr) const;
				/**
				 * @brief L'apport d'une seule forme à sa valeur pleine, pour la visualiser seule : ses positions moins
				 * celles de sa référence.
				 * @param k L'indice de la forme ; la base et hors bornes laissent `out` tel quel.
				 * @param out Reçoit un déplacement par sommet.
				 */
				void Delta(uint32 k, NkVector<math::NkVec3f> &out) const;
				/**
				 * @brief Les pilotes : pour chaque forme pilotée, sa valeur depuis les rotations locales des os (par
				 * rapport au repos).
				 * @param boneNames Le nom de chaque os.
				 * @param restLocal Le repos local de chaque os.
				 * @param poseLocal La pose locale de chaque os.
				 * @param boneCount Le nombre d'os.
				 * @return Le nombre de formes dont la valeur a changé.
				 */
				uint32 ApplyDrivers(const NkString *boneNames, const math::NkMat4f *restLocal,
									const math::NkMat4f *poseLocal, uint32 boneCount);
				/**
				 * @brief Les valeurs des pistes de formes d'un clip (morphTracks, appariées par nom) à un instant.
				 * @param clip Le clip.
				 * @param t L'instant du clip, en secondes.
				 * @return Le nombre de formes jouées.
				 */
				uint32 ApplyClip(const NkAnimationClip &clip, float32 t);

				/**
				 * @brief L'angle que mesure un pilote entre deux repères locaux.
				 * @param d Le pilote (son axe).
				 * @param restLocal Le repos local de l'os.
				 * @param poseLocal La pose locale de l'os.
				 * @return L'angle, en degrés.
				 */
				static float32 DriverAngle(const NkShapeDriver &d, const math::NkMat4f &restLocal,
										   const math::NkMat4f &poseLocal);
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKSHAPEKEYS_H__
