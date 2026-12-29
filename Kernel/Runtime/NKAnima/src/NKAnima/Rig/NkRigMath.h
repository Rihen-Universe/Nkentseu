#pragma once

#ifndef __NKENTSEU_NKANIMA_NKRIGMATH_H__
#define __NKENTSEU_NKANIMA_NKRIGMATH_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Rig/ — le rig 3D : armature editable (tete/queue/roulis), rig automatique, document du rig.
// -----------------------------------------------------------------------------
// FICHIER: NKAnima/Rig/NkRigMath.h
// DESCRIPTION: les QUELQUES calculs de vecteurs dont le rig, la peau et les
//   formes ont besoin, ecrits composante par composante.
//
// ⚠️ POURQUOI PAS LES OPERATEURS DE NKMath DIRECTEMENT. Ils existent (et sont
//    employes quand ils suffisent), mais deux pieges ont deja coute ici :
//    `NkMat4f m;` est une matrice NULLE (pas l'identite), et les angles passent
//    par `NkAngle` dont l'unite se lit mal a l'appel. Les fonctions ci-dessous
//    disent leur unite (radians) et ne construisent jamais de matrice implicite.
// -----------------------------------------------------------------------------

/**
 * @file NkRigMath.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les quelques calculs de vecteurs et de repères du rig, de la peau et des formes, écrits composante par
 *        composante, angles en radians, sans matrice implicite.
 * @ingroup NKAnima
 */

#include "NKMath/NKMath.h"

#include <cmath>

namespace nkentseu {
	namespace anim {
		namespace rigm {

			using math::NkMat4f;
			using math::NkVec3f;

			/**
			 * @brief Un vecteur depuis ses composantes.
			 * @param x La composante x.
			 * @param y La composante y.
			 * @param z La composante z.
			 * @return Le vecteur.
			 * @ingroup NKAnima
			 */
			inline NkVec3f V(float32 x, float32 y, float32 z) {
				NkVec3f v;
				v.x = x;
				v.y = y;
				v.z = z;
				return v;
			}

			/**
			 * @brief La somme de deux vecteurs.
			 * @param a Le premier vecteur.
			 * @param b Le second vecteur.
			 * @return a + b.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Add(const NkVec3f &a, const NkVec3f &b) {
				return V(a.x + b.x, a.y + b.y, a.z + b.z);
			}

			/**
			 * @brief La différence de deux vecteurs.
			 * @param a Le premier vecteur.
			 * @param b Le vecteur retranché.
			 * @return a - b.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Sub(const NkVec3f &a, const NkVec3f &b) {
				return V(a.x - b.x, a.y - b.y, a.z - b.z);
			}

			/**
			 * @brief Un vecteur multiplié par un nombre.
			 * @param a Le vecteur.
			 * @param s Le facteur.
			 * @return a s.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Mul(const NkVec3f &a, float32 s) {
				return V(a.x * s, a.y * s, a.z * s);
			}

			/**
			 * @brief L'interpolation linéaire entre deux vecteurs.
			 * @param a La valeur en t = 0.
			 * @param b La valeur en t = 1.
			 * @param t Le paramètre (non borné).
			 * @return a + (b - a) t.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Lerp(const NkVec3f &a, const NkVec3f &b, float32 t) {
				return V(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
			}

			/**
			 * @brief Le produit scalaire.
			 * @param a Le premier vecteur.
			 * @param b Le second vecteur.
			 * @return a . b.
			 * @ingroup NKAnima
			 */
			inline float32 Dot(const NkVec3f &a, const NkVec3f &b) {
				return a.x * b.x + a.y * b.y + a.z * b.z;
			}

			/**
			 * @brief Le produit vectoriel.
			 * @param a Le premier vecteur.
			 * @param b Le second vecteur.
			 * @return a x b.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Cross(const NkVec3f &a, const NkVec3f &b) {
				return V(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
			}

			/**
			 * @brief La norme d'un vecteur.
			 * @param a Le vecteur.
			 * @return Sa longueur.
			 * @ingroup NKAnima
			 */
			inline float32 Len(const NkVec3f &a) {
				return std::sqrt(Dot(a, a));
			}

			/**
			 * @brief La distance entre deux points.
			 * @param a Le premier point.
			 * @param b Le second point.
			 * @return La longueur de a - b.
			 * @ingroup NKAnima
			 */
			inline float32 Dist(const NkVec3f &a, const NkVec3f &b) {
				return Len(Sub(a, b));
			}

			/**
			 * @brief Normalise un vecteur.
			 * @param a Le vecteur.
			 * @param fallback La direction rendue si `a` est nul (par défaut +Y).
			 * @return Le vecteur unitaire, ou `fallback`.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Norm(const NkVec3f &a, const NkVec3f &fallback = V(0.f, 1.f, 0.f)) {
				const float32 l = Len(a);
				return l > 1e-12f ? Mul(a, 1.f / l) : fallback;
			}

			/**
			 * @brief Le miroir par le plan x = 0 (la symétrie X du rig).
			 * @param a Le vecteur.
			 * @return (-x, y, z).
			 * @ingroup NKAnima
			 */
			inline NkVec3f MirrorX(const NkVec3f &a) {
				return V(-a.x, a.y, a.z);
			}

			/**
			 * @brief La rotation de `v` autour d'un axe unitaire (formule de Rodrigues).
			 * @param v Le vecteur tourné.
			 * @param k L'axe, unitaire.
			 * @param angle L'angle, en radians.
			 * @return Le vecteur tourné.
			 * @ingroup NKAnima
			 */
			inline NkVec3f RotateVector(const NkVec3f &v, const NkVec3f &k, float32 angle) {
				const float32 c = std::cos(angle), s = std::sin(angle);
				const NkVec3f kxv = Cross(k, v);
				const float32 kv = Dot(k, v);
				return V(v.x * c + kxv.x * s + k.x * kv * (1.f - c), v.y * c + kxv.y * s + k.y * kv * (1.f - c),
						 v.z * c + kxv.z * s + k.z * kv * (1.f - c));
			}

			/**
			 * @brief Une matrice depuis ses trois axes et son origine (en colonnes, comme NkMat4f).
			 * @param x L'axe X.
			 * @param y L'axe Y.
			 * @param z L'axe Z.
			 * @param o L'origine.
			 * @return La matrice affine.
			 * @ingroup NKAnima
			 */
			inline NkMat4f Frame(const NkVec3f &x, const NkVec3f &y, const NkVec3f &z, const NkVec3f &o) {
				NkMat4f m = NkMat4f::Identity();
				m.m00 = x.x;
				m.m01 = x.y;
				m.m02 = x.z;
				m.m10 = y.x;
				m.m11 = y.y;
				m.m12 = y.z;
				m.m20 = z.x;
				m.m21 = z.y;
				m.m22 = z.z;
				m.m30 = o.x;
				m.m31 = o.y;
				m.m32 = o.z;
				return m;
			}

			/**
			 * @brief L'axe X d'un repère (sa première colonne).
			 * @param m Le repère.
			 * @return L'axe, non normalisé.
			 * @ingroup NKAnima
			 */
			inline NkVec3f AxisX(const NkMat4f &m) {
				return V(m.m00, m.m01, m.m02);
			}

			/**
			 * @brief L'axe Y d'un repère (sa deuxième colonne).
			 * @param m Le repère.
			 * @return L'axe, non normalisé.
			 * @ingroup NKAnima
			 */
			inline NkVec3f AxisY(const NkMat4f &m) {
				return V(m.m10, m.m11, m.m12);
			}

			/**
			 * @brief L'axe Z d'un repère (sa troisième colonne).
			 * @param m Le repère.
			 * @return L'axe, non normalisé.
			 * @ingroup NKAnima
			 */
			inline NkVec3f AxisZ(const NkMat4f &m) {
				return V(m.m20, m.m21, m.m22);
			}

			/**
			 * @brief L'origine d'un repère (sa colonne de translation).
			 * @param m Le repère.
			 * @return L'origine.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Origin(const NkMat4f &m) {
				return V(m.m30, m.m31, m.m32);
			}

			/**
			 * @brief Un point transformé par une matrice affine (w = 1).
			 * @param m La matrice.
			 * @param p Le point.
			 * @return Le point transformé.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Point(const NkMat4f &m, const NkVec3f &p) {
				return V(m.m00 * p.x + m.m10 * p.y + m.m20 * p.z + m.m30,
						 m.m01 * p.x + m.m11 * p.y + m.m21 * p.z + m.m31,
						 m.m02 * p.x + m.m12 * p.y + m.m22 * p.z + m.m32);
			}

			/**
			 * @brief Une direction transformée par une matrice (w = 0 : la translation ne compte pas).
			 * @param m La matrice.
			 * @param d La direction.
			 * @return La direction transformée, non normalisée.
			 * @ingroup NKAnima
			 */
			inline NkVec3f Direction(const NkMat4f &m, const NkVec3f &d) {
				return V(m.m00 * d.x + m.m10 * d.y + m.m20 * d.z, m.m01 * d.x + m.m11 * d.y + m.m21 * d.z,
						 m.m02 * d.x + m.m12 * d.y + m.m22 * d.z);
			}

			/**
			 * @brief La symétrie X d'une matrice : S M S, avec S = diag(-1, 1, 1).
			 * Une rotation reste une rotation (déterminant inchangé) : c'est ce qui rend le repère d'un os miroir
			 * cohérent avec l'os de départ.
			 * @param m La matrice.
			 * @return La matrice miroir.
			 * @ingroup NKAnima
			 */
			inline NkMat4f MirrorMatrixX(const NkMat4f &m) {
				NkMat4f r = m;
				// S*M*S : la ligne 0 et la colonne 0 changent de signe (l'element 00 deux fois).
				r.m01 = -m.m01;
				r.m02 = -m.m02;
				r.m03 = -m.m03;
				r.m10 = -m.m10;
				r.m20 = -m.m20;
				r.m30 = -m.m30;
				return r;
			}

			/**
			 * @brief Le quaternion de la partie rotation d'une matrice (méthode de Shepperd) ; les axes sont
			 * renormalisés, une échelle ne fausse donc pas l'angle.
			 * @param m La matrice.
			 * @param qx Reçoit la composante x.
			 * @param qy Reçoit la composante y.
			 * @param qz Reçoit la composante z.
			 * @param qw Reçoit la composante w.
			 * @ingroup NKAnima
			 */
			inline void Quaternion(const NkMat4f &m, float32 &qx, float32 &qy, float32 &qz, float32 &qw) {
				const NkVec3f ax = Norm(AxisX(m), V(1.f, 0.f, 0.f)), ay = Norm(AxisY(m)),
							  az = Norm(AxisZ(m), V(0.f, 0.f, 1.f));
				// r_ij : ligne i, colonne j (les colonnes sont les axes).
				const float32 r00 = ax.x, r10 = ax.y, r20 = ax.z;
				const float32 r01 = ay.x, r11 = ay.y, r21 = ay.z;
				const float32 r02 = az.x, r12 = az.y, r22 = az.z;
				const float32 tr = r00 + r11 + r22;
				if (tr > 0.f) {
					const float32 s = std::sqrt(tr + 1.f) * 2.f;
					qw = 0.25f * s;
					qx = (r21 - r12) / s;
					qy = (r02 - r20) / s;
					qz = (r10 - r01) / s;
				} else if (r00 > r11 && r00 > r22) {
					const float32 s = std::sqrt(1.f + r00 - r11 - r22) * 2.f;
					qw = (r21 - r12) / s;
					qx = 0.25f * s;
					qy = (r01 + r10) / s;
					qz = (r02 + r20) / s;
				} else if (r11 > r22) {
					const float32 s = std::sqrt(1.f + r11 - r00 - r22) * 2.f;
					qw = (r02 - r20) / s;
					qx = (r01 + r10) / s;
					qy = 0.25f * s;
					qz = (r12 + r21) / s;
				} else {
					const float32 s = std::sqrt(1.f + r22 - r00 - r11) * 2.f;
					qw = (r10 - r01) / s;
					qx = (r02 + r20) / s;
					qy = (r12 + r21) / s;
					qz = 0.25f * s;
				}
			}

			/**
			 * @brief La distance d'un point à un segment, et le paramètre du point le plus proche.
			 * @param p Le point.
			 * @param a Le début du segment.
			 * @param b La fin du segment.
			 * @param tOut Optionnel (nullptr) : reçoit le paramètre du point le plus proche, de 0 (a) à 1 (b).
			 * @return La distance.
			 * @ingroup NKAnima
			 */
			inline float32 DistanceSegment(const NkVec3f &p, const NkVec3f &a, const NkVec3f &b,
										   float32 *tOut = nullptr) {
				const NkVec3f ab = Sub(b, a);
				const float32 l2 = Dot(ab, ab);
				float32 t = l2 > 1e-12f ? Dot(Sub(p, a), ab) / l2 : 0.f;
				t = t < 0.f ? 0.f : (t > 1.f ? 1.f : t);
				if (tOut != nullptr) {
					*tOut = t;
				}
				return Dist(p, Add(a, Mul(ab, t)));
			}

		} // namespace rigm
	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKRIGMATH_H__
