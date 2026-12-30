/**
 * @file NkRigidBody.h
 * @brief Corps rigide : description de création, état dynamique, forces et impulsions, inertie en repère monde,
 *        forme de collision tirée de la pose.
 * @details Corps rigide : état dynamique (données). [SCAFFOLD]
 *          La détection (forme/AABB) est déléguée à un body NKCollision référencé par id.
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKRIGIDBODY_H__
#define __NKENTSEU_NKPHYSICS_NKRIGIDBODY_H__
#include "NKPhysics/NkPhysicsMaterial.h"
#include "NKMath/NkQuat.h"
#include "NKCollision/NkColShapes.h" // forme de repos (locale) pour la synchro

namespace nkentseu {
	namespace physics {

		/**
		 * @brief Quaternion de réels 32 bits, repris de NKMath (nkentseu::math::NkQuatf).
		 */
		using NkQuatf = nkentseu::math::NkQuatf;

		// Descripteur de création (passé à NkPhysicsWorld::CreateBody).
		/**
		 * @brief Description d'un corps à créer, passée à NkPhysicsWorld::CreateBody : nature, pose et vitesses
		 *        initiales, matériau, drapeaux, amortissements, échelle de gravité, couche et masque de collision
		 *        (transmis à NKCollision), pointeur utilisateur.
		 * @ingroup PhysicsModule
		 */
		struct NkBodyDef {
				NkBodyType type = NkBodyType::NK_BodyType_Dynamic; ///< Type de corps.
				NkVec3f position{}; ///< Position.
				NkQuatf orientation{}; ///< Orientation.
				NkVec3f linearVelocity{}; ///< Vitesse linéaire.
				NkVec3f angularVelocity{}; ///< Vitesse angulaire.
				NkPhysicsMaterial material{}; ///< Matière physique.
				uint32 flags = NK_BodyFlags_None; ///< Drapeaux du corps.
				float32 linearDamping = 0.0f; ///< Amortissement linéaire.
				float32 angularDamping = 0.05f; ///< Amortissement angulaire.
				float32 gravityScale = 1.0f; ///< Facteur de la gravité sur ce corps.
				uint32 layer = 0x1u; ///< transmis à NKCollision
				uint32 mask = 0xFFFFFFFFu; ///< Masque des catégories avec lesquelles le corps entre en collision.
				void *user = nullptr; ///< Donnée libre de l'application.
		};

		// État runtime d'un corps rigide. masse/inertie INVERSES = 0 pour static/kinematic.
		/**
		 * @brief État d'un corps rigide pendant la simulation : pose, vitesses, masse et inertie INVERSES (nulles pour
		 *        un corps statique ou cinématique), force et couple accumulés pour le pas, matériau, drapeaux,
		 *        minuterie de sommeil, et le lien vers son corps NKCollision (collisionId, forme de repos locale).
		 * @ingroup PhysicsModule
		 */
		struct NkRigidBody {
				NkBodyType type = NkBodyType::NK_BodyType_Dynamic; ///< Type de corps.
				/// @brief pose
				NkVec3f position{};
				NkQuatf orientation{}; ///< Orientation.
				/// @brief cinématique
				NkVec3f linearVelocity{};
				NkVec3f angularVelocity{}; ///< Vitesse angulaire.
				/// @brief dynamique (inverses pour traiter ∞ proprement)
				float32 invMass = 1.0f;
				NkVec3f invInertiaDiag{1.f, 1.f, 1.f}; ///< inertie inverse (repère local, diag)
				/// @brief forces accumulées sur la frame
				NkVec3f force{};
				NkVec3f torque{}; ///< Couple accumulé.
				/// @brief propriétés
				NkPhysicsMaterial material{};
				float32 linearDamping = 0.0f; ///< Amortissement linéaire.
				float32 angularDamping = 0.05f; ///< Amortissement angulaire.
				float32 gravityScale = 1.0f; ///< Facteur de la gravité sur ce corps.
				uint32 flags = NK_BodyFlags_None; ///< Drapeaux du corps.
				uint32 layer = 0x1u; ///< bitmask d'appartenance (filtre des requêtes COM/moment)
				float32 sleepTimer = 0.f; ///< Temps passé presque immobile, pour l'endormissement.
				/// @brief liens
				NkBodyId id = NK_INVALID_BODY;
				uint32 collisionId = 0;		  ///< id du body NKCollision associé
				collision::NkShape restShape; ///< forme en repère LOCAL (transformée par pose -> shape monde)
				void *user = nullptr; ///< Donnée libre de l'application.

				/**
				 * @brief Indique si le corps est entièrement simulé.
				 * @return true si type vaut NkBodyType::NK_BodyType_Dynamic.
				 */
				NK_FORCE_INLINE bool IsDynamic() const noexcept {
					return type == NkBodyType::NK_BodyType_Dynamic;
				}

				/**
				 * @brief Indique si le corps est éveillé.
				 * @return true si le drapeau NK_BodyFlags_Sleeping n'est pas posé.
				 */
				NK_FORCE_INLINE bool IsAwake() const noexcept {
					return (flags & NK_BodyFlags_Sleeping) == 0;
				}

				// Applique une force au centre de masse (intégrée au prochain Step).
				/**
				 * @brief Ajoute une force au centre de masse ; elle est intégrée au prochain pas, puis remise à zéro
				 *        (NkIntegrateVelocity).
				 * @param f Force en newtons, en repère monde.
				 */
				NK_FORCE_INLINE void ApplyForce(const NkVec3f &f) noexcept {
					force = force + f;
				}

				// Impulse instantané (modifie directement la vitesse).
				/**
				 * @brief Applique une impulsion au centre de masse : la vitesse linéaire change tout de suite de
				 *        imp×invMass (sans effet si la masse inverse est nulle). La vitesse angulaire n'est pas
				 *        touchée.
				 * @param imp Impulsion en N·s, en repère monde.
				 */
				NK_FORCE_INLINE void ApplyImpulse(const NkVec3f &imp) noexcept {
					linearVelocity = linearVelocity + imp * invMass;
				}

				// Force appliquee EN UN POINT du monde : la part au centre de masse
				// ET le couple qu'elle produit. AJOUTE LE 2026-09-03 : avant, seule
				// ApplyForce (centre de masse) existait -- une roue, un propulseur,
				// une voile ne pouvaient ni tanguer ni faire tourner leur corps.
				/**
				 * @brief Ajoute une force appliquée en un point du monde : la force au centre de masse, et le couple
				 *        (point − position) × force.
				 * @param f Force en newtons, en repère monde.
				 * @param pWorld Point d'application, en repère monde.
				 */
				NK_FORCE_INLINE void ApplyForceAtPoint(const NkVec3f &f, const NkVec3f &pWorld) noexcept {
					force = force + f;
					torque = torque + (pWorld - position).Cross(f);
				}
		};

		// ── Inertie en repere MONDE, appliquee a un vecteur ───────────────────
		// Remontees ici le 2026-09-03 depuis NkPhysicsWorld.cpp, ou elles etaient
		// `static` -- donc invisibles de l integrateur, qui en avait besoin pour
		// integrer `torque`. Le manque etait dans le socle, on le comble dans le
		// socle : une seule formule, partagee par le solveur, les joints, l integrateur
		// et bientot les roues. Pas de neuvieme copie.
		//   invI_world * v = R * (invInertiaDiag ⊙ (Rᵀ v))   avec R = orientation.
		/**
		 * @brief Applique l'inertie inverse du corps, exprimée en repère monde, à un vecteur : R × (invInertiaDiag ⊙
		 *        (Rᵀ × v)), R étant l'orientation. Formule partagée par l'intégrateur, le solveur de contacts, les
		 *        articulations et les roues.
		 * @param b Corps dont on lit l'orientation et l'inertie inverse diagonale.
		 * @param v Vecteur en repère monde (un couple, ou un moment d'impulsion).
		 * @return Le vecteur transformé (une variation de vitesse angulaire pour un moment d'impulsion).
		 */
		NK_FORCE_INLINE NkVec3f NkInvInertiaApply(const NkRigidBody &b, const NkVec3f &v) noexcept {
			const NkVec3f loc = b.orientation.Conjugate() * v;
			const NkVec3f sc{loc.x * b.invInertiaDiag.x, loc.y * b.invInertiaDiag.y, loc.z * b.invInertiaDiag.z};
			return b.orientation * sc;
		}

		//   I_world * w  (inertie DIRECTE, pour le moment cinetique) -- 0 si infinie.
		/**
		 * @brief Applique l'inertie directe du corps, exprimée en repère monde, à une vitesse angulaire ; un axe
		 *        d'inertie infinie (inverse nul) donne 0.
		 * @param b Corps dont on lit l'orientation et l'inertie inverse diagonale.
		 * @param w Vitesse angulaire en repère monde.
		 * @return Le moment cinétique I × w en repère monde.
		 */
		NK_FORCE_INLINE NkVec3f NkInertiaApply(const NkRigidBody &b, const NkVec3f &w) noexcept {
			const NkVec3f loc = b.orientation.Conjugate() * w;
			const NkVec3f I{b.invInertiaDiag.x > 0.f ? 1.f / b.invInertiaDiag.x : 0.f,
							b.invInertiaDiag.y > 0.f ? 1.f / b.invInertiaDiag.y : 0.f,
							b.invInertiaDiag.z > 0.f ? 1.f / b.invInertiaDiag.z : 0.f};
			return b.orientation * NkVec3f{loc.x * I.x, loc.y * I.y, loc.z * I.z};
		}

		// Impulsion EN UN POINT du monde : part lineaire + part angulaire.
		// C'est exactement ce que fait le solveur de contacts pour ses propres
		// impulsions (rA x P) -- une seule formule, partagee avec les roues.
		/**
		 * @brief Applique une impulsion en un point du monde : la vitesse linéaire change de J×invMass, la vitesse
		 *        angulaire de l'inertie inverse appliquée à (point − position) × J. C'est la formule du solveur de
		 *        contacts, partagée avec les roues.
		 * @param b Corps qui reçoit l'impulsion.
		 * @param J Impulsion en N·s, en repère monde.
		 * @param pWorld Point d'application, en repère monde.
		 */
		NK_FORCE_INLINE void NkApplyImpulseAtPoint(NkRigidBody &b, const NkVec3f &J, const NkVec3f &pWorld) noexcept {
			b.linearVelocity = b.linearVelocity + J * b.invMass;
			b.angularVelocity = b.angularVelocity + NkInvInertiaApply(b, (pWorld - b.position).Cross(J));
		}

		// ── Forme MONDE = forme de REPOS (locale) transformée par la pose ─────
		// Remontée ici le 2026-09-05 depuis NkPhysicsWorld.cpp, où elle était
		// `static` -- le tissu (NkCloth::AddCollidersFromWorld) doit produire
		// EXACTEMENT la forme que la synchronisation du monde produit, donc la
		// même fonction, pas une copie. Corps inchangé. Générale : box, capsule,
		// cylindre, cône, sphère… tournent correctement.
		// ⚠️ Mesuré en la déplaçant : le PLAN (NK_ShapeType_Plane_3D) passe par `default`,
		// qui transforme le point mais PAS la normale (p1) ; un corps-plan tourné
		// garde sa normale de repos. Nommé, non corrigé ici (ce déplacement est un
		// refactor et se juge sur ce qu'il ne change pas).
		/**
		 * @brief Forme en repère monde tirée de la forme de repos (locale) et de la pose : boîte 3D (centre et
		 *        orientation), boîte 2D (angle ajouté à rotation), capsules et segment (deux extrémités), cylindre et
		 *        cône (centre, et axe tourné), les autres formes par leur seul point p0. Un plan (NK_PLANE3D) passe par
		 *        ce dernier cas : sa normale n'est pas tournée.
		 * @param rest Forme de repos, en repère local du corps.
		 * @param pos Position du corps, en repère monde.
		 * @param q Orientation du corps.
		 * @return La forme en repère monde (copie de rest dont les points et l'orientation ont été transformés).
		 */
		NK_FORCE_INLINE collision::NkShape NkTransformShape(const collision::NkShape &rest, const NkVec3f &pos,
															const NkQuatf &q) noexcept {
			using T = collision::NkShapeType;
			collision::NkShape s = rest;
			switch (rest.type) {
				case T::NK_ShapeType_Box_3D:
					s.p0 = pos + q * rest.p0;
					s.orientation = q * rest.orientation;
					break;
				case T::NK_ShapeType_Box_2D:
					// 2026-09-29 (Physic2D) : la boite 2D porte son angle dans `rotation`,
					// PAS dans `orientation` -- c'est ce champ que lit NkOBB2DvsOBB2D. Sans
					// cette ligne elle tombait dans `default` et gardait l'angle de sa
					// creation : mesure, une caisse posee inclinee de 0,6 rad reposait
					// en equilibre sur un coin, a y = demi-cote, pendant 10 s.
					s.p0 = pos + q * rest.p0;
					s.rotation = rest.rotation + 2.f * nkentseu::math::NkAtan2(q.z, q.w);
					break;
				case T::NK_ShapeType_Capsule_3D:
				case T::NK_ShapeType_Segment_2D:
				case T::NK_ShapeType_Capsule_2D:
					s.p0 = pos + q * rest.p0;
					s.p1 = pos + q * rest.p1;
					break; // 2 extrémités
				case T::NK_ShapeType_Cylinder_3D:
				case T::NK_ShapeType_Cone_3D:
					s.p0 = pos + q * rest.p0;
					s.p1 = q * rest.p1;
					break; // p1 = axe (direction)
				default:
					s.p0 = pos + q * rest.p0;
					break; // sphère/cercle/point…
			}
			return s;
		}

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKRIGIDBODY_H__
