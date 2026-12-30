/**
 * @file NkPhysicsWorld.h
 * @brief Monde de simulation du corps rigide : corps, articulations, pas de temps, requêtes, événements de contact,
 *        mesures de validation et véhicules inscrits.
 * @details Possède EN INTERNE un collision::NkWorld (détection) ; chaque NkRigidBody
 *          référence un body de collision (collisionId). Boucle Step(dt) :
 *            1. intégrer forces -> vitesses          (NkIntegrator, gravité/damping)
 *            2. collision.Step()                      (broadphase DBVH + manifolds NKCollision)
 *            3. solveur de contacts (vitesse)         (NkContactSolver : impulses + warm-start)
 *            4. intégrer vitesses -> positions        (NkIntegrator)
 *            5. correction positionnelle              (anti-enfoncement)
 *            6. re-synchroniser les shapes collision  (collision.SetShape)
 *            7. sommeil / réveil des îlots            (M6)
 *
 *          Les requêtes (raycast/overlap/shapecast/sweep) sont déléguées à NKCollision et
 *          remontées au niveau NkRigidBody.
 * @ingroup PhysicsModule
 * @note Le solveur de contacts qui tourne est NkPhysicsWorld::SolveContacts (NkPhysicsWorld.cpp), pas
 *       NkContactSolver (voir NkContactSolver.h).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKPHYSICSWORLD_H__
#define __NKENTSEU_NKPHYSICS_NKPHYSICSWORLD_H__
#include "NKPhysics/NkRigidBody.h"
#include "NKPhysics/NkContactSolver.h"
#include "NKPhysics/NkJoint.h"
#include "NKCollision/NKCollision.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace physics {

		// Une paire de corps que le monde ne fait pas se rencontrer (SetIgnoredPairs).
		/**
		 * @brief Paire de corps que le monde ne fait pas se rencontrer (voir SetIgnoredPairs).
		 * @ingroup PhysicsModule
		 */
		struct NkBodyPair {
				NkBodyId a = NK_INVALID_BODY; ///< Corps de la paire.
				NkBodyId b = NK_INVALID_BODY; ///< Corps de la paire.
		};

		// Événement de zone de détection : `trigger` (le corps trigger) chevauche `other`.
		/**
		 * @brief Événement de contact : pour une zone, trigger est le corps zone (drapeau NK_BodyFlags_Trigger) et
		 *        other le corps qui la chevauche ; pour un contact entre solides, trigger désigne simplement le premier
		 *        corps de la paire.
		 * @ingroup PhysicsModule
		 */
		struct NkTriggerEvent {
				NkBodyId trigger = NK_INVALID_BODY; ///< Le déclencheur.
				NkBodyId other = NK_INVALID_BODY; ///< Le corps qui le touche.
		};

		// (25/11/2026) Ce que le solveur a fait d'une paire SOLIDE au dernier sous-pas :
		// point de contact moyen (monde), normale (de a vers b) et impulsion normale
		// totale (somme des points, N.s). Rempli seulement si SetContactReports(true).
		/**
		 * @brief Ce que le solveur a fait d'une paire de corps solides au dernier sous-pas : point de contact moyen
		 *        (monde), normale de a vers b, impulsion normale totale (N·s) et nombre de points. Rempli seulement si
		 *        SetContactReports(true).
		 * @ingroup PhysicsModule
		 */
		struct NkContactReport {
				NkBodyId a = NK_INVALID_BODY; ///< Corps en contact.
				NkBodyId b = NK_INVALID_BODY; ///< Corps en contact.
				NkVec3f point{}; ///< Point de contact.
				NkVec3f normal{}; ///< Normale du contact.
				float32 impulse = 0.f; ///< Impulsion échangée.
				int32 points = 0; ///< Nombre de points de contact.
		};

		// Un contact d'un corps donne, lu dans les paires du dernier pas (2026-09-29).
		// C'est la requete « suis-je au sol » d'un controleur de personnage : elle
		// vaut pour toute forme, sans lancer de rayon.
		/**
		 * @brief Un contact d'un corps donné, lu dans les paires du dernier sous-pas : l'autre corps, la normale
		 *        orientée de l'autre corps vers celui demandé, la pénétration la plus forte et le nombre de points.
		 *        C'est la requête « suis-je au sol » d'un contrôleur, pour toute forme.
		 * @ingroup PhysicsModule
		 */
		struct NkBodyContact {
				NkBodyId other = NK_INVALID_BODY; ///< L'autre corps.
				NkVec3f normal{};	 ///< unitaire, de l'AUTRE corps VERS le corps demande (sol -> (0, 1, 0))
				float32 depth = 0.f; ///< penetration la plus forte de la paire
				int32 points = 0; ///< Nombre de points de contact.
		};

		// Nombre maximal de sommets d'un polygone 2D DYNAMIQUE (copie tenue par le
		// monde). NkColClip n'en lit deja que 8 ; au-dela, le polygone est tronque.
		// (2026-10-01) 40 au lieu de 16 : la copie sert aussi les CHAINES 2D (le
		// contour exact d'un decor concave, Unkeny NkShape2D::NK_Shape2D_Chain), dont
		// 32 points et le point de fermeture. Un polygone n'en lit toujours que 8.
		/** @brief Le nombre maximal de sommets d'un polygone ou d'une chaîne 2D copiés par le monde (40). */
		static constexpr uint32 NK_VERTICES_2D_MAX = 40u;

		/**
		 * @brief Monde de simulation du corps rigide. Il possède un monde de détection NKCollision, où chaque corps a
		 *        son double (collisionId). Chaque sous-pas : véhicules, forces vers vitesses, détection, événements,
		 *        contacts, articulations, positions (avec détection continue pour les corps NK_BodyFlags_CCD),
		 *        correction de pénétration, synchronisation des formes, sommeil.
		 * @ingroup PhysicsModule
		 */
		class NkPhysicsWorld {
			public:
				/**
				 * @brief Crée un monde vide.
				 * @param cfg Réglages du monde (gravité, itérations, sommeil, sous-pas, pas fixe).
				 */
				explicit NkPhysicsWorld(const NkPhysicsConfig &cfg = {}) noexcept;

				// Crée un corps (def + forme de collision) ; renvoie son id. [spec M0]
				// ⚠️ `shape` est en repère MONDE (déjà placée à def.position) : la forme de
				// repos LOCALE en est dérivée par l'inverse de la pose. Une forme centrée
				// à l'origine pour un corps créé ailleurs naît DÉCALÉE : et entre en
				// contact avec tout ce qui a fait la même erreur (mesuré le 2026-09-03).
				/**
				 * @brief Crée un corps rigide et son double de détection ; la masse et l'inertie viennent de la forme
				 *        et de la densité du matériau.
				 * @param def Description du corps (nature, pose, vitesses, matériau, drapeaux, couche et masque).
				 * @param shape Forme de collision en repère MONDE, déjà placée à def.position ; la forme de repos
				 *              locale en est tirée par l'inverse de la pose. Une forme centrée à l'origine pour un
				 *              corps créé ailleurs naît décalée.
				 * @return L'identifiant du corps (jamais NK_INVALID_BODY).
				 */
				NkBodyId CreateBody(const NkBodyDef &def, const collision::NkShape &shape);
				/**
				 * @brief Retire un corps du monde et de la détection. Ne fait rien si l'identifiant est inconnu. Les
				 *        articulations qui le relient ne sont pas retirées.
				 * @param id Identifiant du corps.
				 */
				void DestroyBody(NkBodyId id);
				/**
				 * @brief Trouve un corps par son identifiant (recherche linéaire).
				 * @param id Identifiant du corps.
				 * @return Le corps, ou nullptr. Le pointeur ne vaut que jusqu'à la prochaine création ou destruction de
				 *         corps.
				 */
				NkRigidBody *GetBody(NkBodyId id) noexcept;
				/**
				 * @brief Trouve un corps par son identifiant, en lecture seule.
				 * @param id Identifiant du corps.
				 * @return Le corps, ou nullptr. Le pointeur ne vaut que jusqu'à la prochaine création ou destruction de
				 *         corps.
				 */
				const NkRigidBody *GetBody(NkBodyId id) const noexcept;

				// Avance la simulation de `dt` (découpé en `config.subSteps` sous-pas internes).
				/**
				 * @brief Avance la simulation de dt, découpé en config.subSteps sous-pas égaux. Les événements et les
				 *        contacts lisibles ensuite sont ceux du dernier sous-pas. Ne fait rien si dt n'est pas positif.
				 * @param dt Durée du pas, en secondes.
				 */
				void Step(float32 dt);
				// Avance à PAS FIXE (déterministe) : accumule `realDt` et exécute des Step de
				// `config.fixedTimeStep` (au plus `maxSubSteps`). Renvoie le nb de pas exécutés.
				/**
				 * @brief Avance à pas fixe (déterministe) : ajoute realDt à l'accumulateur et exécute des Step de
				 *        config.fixedTimeStep tant qu'il en reste, au plus config.maxSubSteps fois ; le temps non
				 *        consommé reste accumulé pour l'appel suivant.
				 * @param realDt Temps réel écoulé, en secondes (une valeur négative ou nulle n'ajoute rien).
				 * @return Le nombre de Step exécutés.
				 */
				int32 Advance(float32 realDt);

				// ── Articulations (M7) ───────────────────────────────────────
				// Joint à distance : garde les 2 ancres (monde) à leur distance courante.
				/**
				 * @brief Crée une articulation de distance : les deux ancres gardent leur distance courante.
				 * @param a Premier corps.
				 * @param b Second corps.
				 * @param anchorAWorld Ancre sur le premier corps, en repère monde.
				 * @param anchorBWorld Ancre sur le second corps, en repère monde.
				 * @return L'identifiant de l'articulation, ou NK_INVALID_JOINT si un corps est inconnu.
				 */
				NkJointId CreateDistanceJoint(NkBodyId a, NkBodyId b, const NkVec3f &anchorAWorld,
											  const NkVec3f &anchorBWorld);
				// Joint ball (point-à-point) : les 2 corps partagent le pivot (monde).
				/**
				 * @brief Crée une rotule : les deux corps partagent le pivot.
				 * @param a Premier corps.
				 * @param b Second corps.
				 * @param pivotWorld Pivot, en repère monde.
				 * @return L'identifiant de l'articulation, ou NK_INVALID_JOINT si un corps est inconnu.
				 */
				NkJointId CreateBallJoint(NkBodyId a, NkBodyId b, const NkVec3f &pivotWorld);
				// Joint revolute (charnière 1 DOF) : pivot + axe de rotation (monde), coude, genou, trappe.
				/**
				 * @brief Crée une charnière : pivot partagé et axe de rotation commun (coude, genou, trappe) ;
				 *        l'orientation relative de création sert de zéro à l'angle.
				 * @param a Premier corps.
				 * @param b Second corps.
				 * @param pivotWorld Pivot, en repère monde.
				 * @param axisWorld Axe de rotation, en repère monde (normalisé ; trop court, il devient +z).
				 * @return L'identifiant de l'articulation, ou NK_INVALID_JOINT si un corps est inconnu.
				 */
				NkJointId CreateRevoluteJoint(NkBodyId a, NkBodyId b, const NkVec3f &pivotWorld,
											  const NkVec3f &axisWorld);
				// Joint weld (soudure rigide) : verrouille position ET orientation relatives.
				/**
				 * @brief Crée une soudure : position et orientation relatives verrouillées à celles de la création.
				 * @param a Premier corps.
				 * @param b Second corps.
				 * @param pivotWorld Pivot, en repère monde.
				 * @return L'identifiant de l'articulation, ou NK_INVALID_JOINT si un corps est inconnu.
				 */
				NkJointId CreateWeldJoint(NkBodyId a, NkBodyId b, const NkVec3f &pivotWorld);
				// M8 : moteur/drive PD vers un angle cible (ragdoll actif) + limites d'angle, sur un
				// NK_JointType_Revolute.
				/**
				 * @brief Active le moteur d'une articulation vers un angle cible. Seules les charnières
				 *        (NK_JointType_Revolute) le résolvent ; sur une autre sorte, les champs sont posés sans effet.
				 *        Ignoré pour un identifiant invalide, inconnu ou déjà retiré.
				 * @param id Identifiant de l'articulation.
				 * @param targetAngle Angle cible, en radians, mesuré depuis l'orientation relative de création.
				 * @param kp Gain proportionnel : vitesse angulaire visée = kp × écart d'angle.
				 * @param maxTorque Couple maximal du moteur, en N·m.
				 */
				void SetRevoluteMotor(NkJointId id, float32 targetAngle, float32 kp, float32 maxTorque);
				/**
				 * @brief Active les bornes d'angle d'une articulation ; seules les charnières les résolvent. Ignoré
				 *        pour un identifiant invalide, inconnu ou déjà retiré.
				 * @param id Identifiant de l'articulation.
				 * @param lower Angle minimal, en radians.
				 * @param upper Angle maximal, en radians.
				 */
				void SetRevoluteLimit(NkJointId id, float32 lower, float32 upper);
				/**
				 * @brief Retire une articulation. Les identifiants des autres articulations ne changent pas ; un
				 *        identifiant inconnu ou déjà retiré est ignoré.
				 * @param id Identifiant de l'articulation.
				 */
				void DestroyJoint(NkJointId id);

				/**
				 * @brief Articulations du monde, modifiables en place. L'indice ne vaut pas l'identifiant − 1 après un
				 *        retrait : chaque articulation porte le sien (NkJoint::id).
				 * @return Le tableau des articulations.
				 */
				NkVector<NkJoint> &Joints() noexcept {
					return mJoints;
				}

				/**
				 * @brief Articulations du monde, en lecture seule.
				 * @return Le tableau des articulations.
				 */
				const NkVector<NkJoint> &Joints() const noexcept {
					return mJoints;
				}

				// Pilotage (utile pour les corps NK_BodyType_Kinematic : plateformes, ascenseurs…).
				/**
				 * @brief Pose la vitesse linéaire d'un corps (utile pour piloter un corps cinématique : plateforme,
				 *        ascenseur). Ignoré si le corps est inconnu.
				 * @param id Identifiant du corps.
				 * @param v Vitesse, en m/s.
				 */
				void SetLinearVelocity(NkBodyId id, const NkVec3f &v) noexcept {
					if (NkRigidBody *b = GetBody(id))
						b->linearVelocity = v;
				}

				/**
				 * @brief Pose la vitesse angulaire d'un corps. Ignoré si le corps est inconnu.
				 * @param id Identifiant du corps.
				 * @param w Vitesse angulaire, en rad/s.
				 */
				void SetAngularVelocity(NkBodyId id, const NkVec3f &w) noexcept {
					if (NkRigidBody *b = GetBody(id))
						b->angularVelocity = w;
				}

				// ── Requêtes physiques (M13) : renvoient des NkBodyId ────────
				// Raycast : remplit `outBody` (corps touché) + `hit`. Filtre par layer.
				/**
				 * @brief Lance un rayon 3D dans la détection et rend le premier corps touché.
				 * @param ray Rayon (origine, direction, longueur).
				 * @param outBody Reçoit l'identifiant du corps touché (NK_INVALID_BODY si son double de détection n'a
				 *                pas de corps rigide).
				 * @param hit Reçoit le point, la normale et la distance du contact.
				 * @param layerMask Seuls les corps dont la couche croise ce masque sont vus.
				 * @return true si le rayon touche quelque chose ; false sinon.
				 */
				bool Raycast(const collision::NkRay3D &ray, NkBodyId &outBody, collision::NkRayHit3D &hit,
							 uint32 layerMask = 0xFFFFFFFFu) const;
				// Tous les corps chevauchant la forme `s` -> ids physiques.
				/**
				 * @brief Cherche tous les corps qui chevauchent une forme.
				 * @param s Forme, en repère monde.
				 * @param out Vidée, puis remplie des identifiants des corps trouvés.
				 * @param layerMask Seuls les corps dont la couche croise ce masque sont vus.
				 * @return Le nombre de corps trouvés.
				 */
				uint32 OverlapShape(const collision::NkShape &s, NkVector<NkBodyId> &out,
									uint32 layerMask = 0xFFFFFFFFu) const;
				// Rayon 2D EXACT (NKCollision, 2026-09-29), dans le plan XY : rend le
				// corps touche. `direction` est normalisee ici. Les zones (triggers)
				// sont ignorees par defaut, et `ignorer` (le corps qui tire) aussi.
				/**
				 * @brief Lance un rayon 2D exact dans le plan XY et rend le premier corps touché.
				 * @param origin Origine du rayon.
				 * @param direction Direction du rayon, normalisée ici (trop courte : aucun résultat).
				 * @param maxDistance Longueur du rayon, en mètres (positive).
				 * @param outBody Reçoit l'identifiant du corps touché, NK_INVALID_BODY sinon.
				 * @param hit Reçoit le point, la normale et la distance du contact.
				 * @param layerMask Seuls les corps dont la couche croise ce masque sont vus.
				 * @param ignoreTriggers true (par défaut) pour ignorer les zones.
				 * @param ignore Corps à ignorer (celui qui tire), NK_INVALID_BODY pour aucun.
				 * @return true si le rayon touche quelque chose ; false sinon, ou si la direction ou la longueur est
				 *         nulle.
				 */
				bool Raycast2D(const NkVec2f &origin, const NkVec2f &direction, float32 maxDistance, NkBodyId &outBody,
							   collision::NkRayHit2D &hit, uint32 layerMask = 0xFFFFFFFFu, bool ignoreTriggers = true,
							   NkBodyId ignore = NK_INVALID_BODY) const;
				// (04/12/2026) Le meme rayon, qui ne voit que les corps dont le SECOND filtre
				// (SetBodyFilter : le calque d'une entite d'Unkeny) est dans `filterMask`.
				/**
				 * @brief Même rayon 2D, qui ne voit que les corps dont le second filtre (SetBodyFilter) est dans
				 *        filterMask.
				 * @param origin Origine du rayon.
				 * @param direction Direction du rayon, normalisée ici (trop courte : aucun résultat).
				 * @param maxDistance Longueur du rayon, en mètres (positive).
				 * @param outBody Reçoit l'identifiant du corps touché, NK_INVALID_BODY sinon.
				 * @param hit Reçoit le point, la normale et la distance du contact.
				 * @param layerMask Seuls les corps dont la couche croise ce masque sont vus.
				 * @param ignoreTriggers true pour ignorer les zones.
				 * @param ignore Corps à ignorer, NK_INVALID_BODY pour aucun.
				 * @param filterMask Masque du second filtre (le calque d'une entité).
				 * @return true si le rayon touche quelque chose ; false sinon, ou si la direction ou la longueur est
				 *         nulle.
				 */
				bool Raycast2D(const NkVec2f &origin, const NkVec2f &direction, float32 maxDistance, NkBodyId &outBody,
							   collision::NkRayHit2D &hit, uint32 layerMask, bool ignoreTriggers, NkBodyId ignore,
							   uint32 filterMask) const;
				// (04/12/2026) Le SECOND filtre de collision du corps (independant de layer/mask) :
				// deux corps se rencontrent si chacun est dans le `filterMask` de l'autre. Par defaut 1 / tout.
				/**
				 * @brief Pose le second filtre de collision d'un corps, indépendant de la couche et du masque : deux
				 *        corps se rencontrent si chacun est dans le masque de l'autre. Par défaut, couche 1 et masque
				 *        complet. Ignoré si le corps est inconnu.
				 * @param id Identifiant du corps.
				 * @param filterLayer Couche du second filtre.
				 * @param filterMask Masque du second filtre.
				 */
				void SetBodyFilter(NkBodyId id, uint32 filterLayer, uint32 filterMask) noexcept;

				// Les paires de corps que le monde ignore (aucun contact, aucun événement, aucun solveur) : la liste
				// REMPLACE la précédente ; `n` à 0 la vide. Elle vaut jusqu'au prochain appel.
				/**
				 * @brief Remplace la liste des paires de corps que le monde ignore (ni contact, ni événement, ni
				 *        solveur) ; elle vaut jusqu'au prochain appel. Une paire dont un corps est inconnu est sautée.
				 * @param pairs Paires de corps (peut être nul si n vaut 0).
				 * @param n Nombre de paires ; 0 vide la liste.
				 */
				void SetIgnoredPairs(const NkBodyPair *pairs, uint32 n) {
					mCollision.ClearIgnoredPairs();
					for (uint32 i = 0u; pairs != nullptr && i < n; ++i) {
						const NkRigidBody *a = GetBody(pairs[i].a);
						const NkRigidBody *b = GetBody(pairs[i].b);
						if (a != nullptr && b != nullptr) {
							mCollision.IgnorePair(a->collisionId, b->collisionId);
						}
					}
				}

				// Les contacts du corps `id` au DERNIER sous-pas (paires de NKCollision,
				// zones exclues), normale orientee vers lui. Rend leur nombre.
				/**
				 * @brief Contacts d'un corps au dernier sous-pas, zones exclues, normale orientée vers lui ; 32 au
				 *        plus.
				 * @param id Identifiant du corps.
				 * @param out Vidé, puis rempli des contacts.
				 * @return Le nombre de contacts écrits.
				 */
				uint32 BodyContacts(NkBodyId id, NkVector<NkBodyContact> &out) const;
				// Meme requete dans un tableau de l'appelant (au plus `max`), sans
				// allocation : celle d'un controleur, a chaque pas fixe. Rend le
				// nombre ECRIT.
				/**
				 * @brief Contacts d'un corps au dernier sous-pas, dans un tableau de l'appelant, sans allocation (la
				 *        requête d'un contrôleur à chaque pas fixe).
				 * @param id Identifiant du corps.
				 * @param out Tableau de l'appelant.
				 * @param max Nombre maximal de contacts à écrire.
				 * @return Le nombre de contacts écrits ; 0 si le corps est inconnu ou si out est nul.
				 */
				uint32 BodyContacts(NkBodyId id, NkBodyContact *out, uint32 max) const;

				// Événements de trigger (zones) calculés par Step (corps flag NK_BodyFlags_Trigger).
				/**
				 * @brief Zones entrées au dernier sous-pas (les événements sont vidés à chaque sous-pas : un événement
				 *        d'un sous-pas antérieur du même Step ou du même Advance est perdu).
				 * @return Les événements, en lecture seule.
				 */
				const NkVector<NkTriggerEvent> &TriggerEnter() const noexcept {
					return mTrigEnter;
				}

				/**
				 * @brief Zones toujours chevauchées au dernier sous-pas.
				 * @return Les événements, en lecture seule.
				 */
				const NkVector<NkTriggerEvent> &TriggerStay() const noexcept {
					return mTrigStay;
				}

				/**
				 * @brief Zones quittées au dernier sous-pas.
				 * @return Les événements, en lecture seule.
				 */
				const NkVector<NkTriggerEvent> &TriggerExit() const noexcept {
					return mTrigExit;
				}

				// Contacts entre corps SOLIDES (ni l'un ni l'autre trigger), calcules
				// par Step. `trigger` y designe simplement le premier corps de la
				// paire. Ajoute le 2026-09-29 : les triggers avaient leurs
				// evenements, pas les chocs : un jeu ne pouvait pas savoir qu'une
				// balle avait touche un mur sans interroger chaque paire lui-meme.
				/**
				 * @brief Contacts entre solides commencés au dernier sous-pas ; trigger y désigne le premier corps de
				 *        la paire.
				 * @return Les événements, en lecture seule.
				 */
				const NkVector<NkTriggerEvent> &ContactEnter() const noexcept {
					return mContactEnter;
				}

				/**
				 * @brief Contacts entre solides finis au dernier sous-pas.
				 * @return Les événements, en lecture seule.
				 */
				const NkVector<NkTriggerEvent> &ContactExit() const noexcept {
					return mContactExit;
				}

				// (25/11/2026) Ce qu'un jeu demande pour ses rappels de collision (Noge,
				// NkPhysicsSystem) : les MAINTIENS des contacts solides (avant, jetés :
				// ProcessTriggers ne les gardait que pour les zones) et le rapport du
				// solveur par paire (NkContactReport). Éteint par défaut : rien n'est
				// rempli, aucune allocation, et la simulation est la même allumée ou
				// éteinte (ce ne sont que des copies, faites après le solveur).
				/**
				 * @brief Allume ou éteint le maintien des contacts solides (ContactStay) et les rapports du solveur
				 *        (ContactReports). Éteint par défaut ; éteindre vide les deux listes. La simulation est la même
				 *        allumée ou éteinte.
				 * @param on true pour allumer.
				 */
				void SetContactReports(bool on) noexcept {
					mContactReportsOn = on;
					if (!on) {
						mContactStay.Clear();
						mContactReports.Clear();
					}
				}

				/**
				 * @brief Indique si les rapports de contact sont allumés.
				 * @return true s'ils sont allumés.
				 */
				[[nodiscard]] bool ContactReportsEnabled() const noexcept {
					return mContactReportsOn;
				}

				/**
				 * @brief Contacts entre solides maintenus au dernier sous-pas ; rempli seulement si les rapports sont
				 *        allumés.
				 * @return Les événements, en lecture seule.
				 */
				const NkVector<NkTriggerEvent> &ContactStay() const noexcept {
					return mContactStay;
				}

				/**
				 * @brief Rapports du solveur par paire de solides au dernier sous-pas ; remplis seulement si les
				 *        rapports sont allumés.
				 * @return Les rapports, en lecture seule.
				 */
				const NkVector<NkContactReport> &ContactReports() const noexcept {
					return mContactReports;
				}

				// ── Validation « physiquement correct » (M10) ────────────────
				// Requêtes sur les corps DYNAMIQUES filtrés par `layerMask` (passer le `group`
				// d'un ragdoll pour ne mesurer que lui). Base de la validation type Cascadeur.
				/**
				 * @brief Masse totale des corps de masse finie dont la couche croise layerMask.
				 * @param layerMask Masque des couches mesurées (passer le group d'un ragdoll pour ne mesurer que lui).
				 * @return La masse, en kilogrammes.
				 */
				float32 TotalMass(uint32 layerMask = 0xFFFFFFFFu) const;
				/**
				 * @brief Centre de masse des corps de masse finie retenus : somme(m·p) / somme(m).
				 * @param layerMask Masque des couches mesurées.
				 * @return Le centre de masse en repère monde ; le vecteur nul si aucun corps n'est retenu.
				 */
				NkVec3f CenterOfMass(uint32 layerMask = 0xFFFFFFFFu) const; // somme(m·p)/somme(m)
				/**
				 * @brief Quantité de mouvement des corps de masse finie retenus : somme(m·v).
				 * @param layerMask Masque des couches mesurées.
				 * @return La quantité de mouvement, en kg·m/s.
				 */
				NkVec3f LinearMomentum(uint32 layerMask = 0xFFFFFFFFu) const; // somme(m·v)
				/**
				 * @brief Vitesse du centre de masse des corps retenus : quantité de mouvement / masse totale.
				 * @param layerMask Masque des couches mesurées.
				 * @return La vitesse en m/s ; le vecteur nul si la masse est nulle.
				 */
				NkVec3f CenterOfMassVelocity(uint32 layerMask = 0xFFFFFFFFu) const; // P/M
				/**
				 * @brief Moment cinétique des corps de masse finie retenus autour d'un point : somme(r × m·v + I·ω).
				 * @param about Point de référence, en repère monde.
				 * @param layerMask Masque des couches mesurées.
				 * @return Le moment cinétique, en kg·m²/s.
				 */
				NkVec3f AngularMomentum(const NkVec3f &about,
										uint32 layerMask = 0xFFFFFFFFu) const; // somme(r×m·v + I·ω)

				// Réglages.
				// ── Véhicules (2026-09-03) : mis à jour DANS le sous-pas fixe ─────
				// Le jeu n'appelle jamais leur Step : il appelle Advance(dt), et le
				// monde fait avancer les véhicules au pas fixe, AVANT l'intégration.
				/**
				 * @brief Inscrit un véhicule : le monde l'avance (NkVehicle::StepFixed) au début de chaque sous-pas,
				 *        avant l'intégration. Un véhicule déjà inscrit n'est pas ajouté deux fois. Le constructeur de
				 *        NkVehicle l'appelle.
				 * @param v Véhicule, non possédé.
				 */
				void RegisterVehicle(class NkVehicle *v) noexcept;
				/**
				 * @brief Désinscrit un véhicule ; ignoré s'il n'est pas inscrit. Le destructeur de NkVehicle l'appelle.
				 * @param v Véhicule.
				 */
				void UnregisterVehicle(class NkVehicle *v) noexcept;

				/**
				 * @brief Change la gravité du monde.
				 * @param g Gravité, en m/s².
				 */
				void SetGravity(const NkVec3f &g) noexcept {
					mConfig.gravity = g;
				}

				/**
				 * @brief Réglages du monde.
				 * @return Les réglages, en lecture seule.
				 */
				const NkPhysicsConfig &Config() const noexcept {
					return mConfig;
				}

				/**
				 * @brief Corps du monde, modifiables en place ; n'en ajouter ni n'en retirer qu'avec CreateBody et
				 *        DestroyBody.
				 * @return Le tableau des corps.
				 */
				NkVector<NkRigidBody> &Bodies() noexcept {
					return mBodies;
				}

				/**
				 * @brief Corps du monde, en lecture seule.
				 * @return Le tableau des corps.
				 */
				const NkVector<NkRigidBody> &Bodies() const noexcept {
					return mBodies;
				}

				// Requêtes (déléguées à NKCollision, résultat -> NkBodyId). [spec M10]
				// bool Raycast(const collision::NkRay3D& r, NkBodyId& hitBody, ...);
				// uint32 OverlapShape(const collision::NkShape& s, NkVector<NkBodyId>& out, ...);

			private:
				// Impulse accumulée d'un point de contact, conservée pour le warm-start
				// (clé = paire de corps + feature-id NKCollision).
				struct NkWarmEntry {
						uint32 a = 0, b = 0, id = 0;
						float32 n = 0.f, t1 = 0.f, t2 = 0.f;
				};

				// ── Polygones 2D (2026-09-29) ───────────────────────────────────
				// ⚠️ LE DEFAUT QUE CECI CORRIGE, MESURE : NkShape::Polygon2D ne
				// POSSEDE pas ses sommets (pointeur vers ceux de l'appelant, en
				// MONDE), et NkTransformShape ne transforme que p0. Un polygone
				// dynamique gardait donc sa forme de collision a l'endroit de sa
				// creation : lache de 2 m, il traversait le sol et se trouvait a
				// y = -42 m apres 3 s (test_rigides2d, r2, avant correctif).
				// Le monde tient desormais une COPIE des sommets (repere local +
				// monde) et recalcule les sommets monde a chaque sous-pas.
				struct NkVertices2D {
						NkBodyId body = NK_INVALID_BODY;
						uint32 count = 0;
						NkVec3f local[NK_VERTICES_2D_MAX];
						NkVec3f world[NK_VERTICES_2D_MAX];
				};

				NkVector<NkVertices2D> mVertices2D;
				NkVertices2D *Vertices2D(NkBodyId id) noexcept;
				// Refait les sommets monde de chaque polygone et repointe sa forme de
				// collision : le tableau `mVertices2D` peut avoir ete REALLOUE.
				void SyncVertices2D() noexcept;
				// enable2D : vitesses, pose et orientation ramenees au plan XY.
				void ConstrainPlane(NkRigidBody &b) const noexcept;

				NkRigidBody *FindByCollisionId(uint32 cid) noexcept;
				const NkRigidBody *FindByCollisionId(uint32 cid) const noexcept;
				void SolveContacts(float32 dt);		   // M1..M3 : impulses séquentielles + warm-start
				void CorrectPositions();			   // M4 : split-impulse (projection positionnelle)
				void WakeContacts();				   // M6 : réveiller les corps touchés par un perturbateur
				void UpdateSleep(float32 dt);		   // M6 : endormir les corps immobiles
				void SolveJoints(float32 dt);		   // M7 : contraintes d'articulation
				void Substep(float32 h);			   // M12 : un pas de simulation atomique
				NkVector<class NkVehicle *> mVehicles; // roues : forces DANS le pas fixe
				void ProcessTriggers();				   // M13 : mappe les events collision -> triggers

				NkPhysicsConfig mConfig;
				collision::NkWorld mCollision; // détection (DBVH, manifolds)
				NkVector<NkRigidBody> mBodies;
				// ⚠️ MEMBRE MORT : jamais appelé. Le solveur qui tourne est
				//    `SolveContacts` ci-dessus. Conservé parce qu'il dit une
				//    intention (jalons M1..M4) ; voir NkContactSolver.h.
				NkContactSolver mSolver;
				NkVector<NkWarmEntry> mWarm;							   // cache d'impulses (frame précédente)
				NkVector<NkJoint> mJoints;								   // articulations (M7)
				NkVector<NkTriggerEvent> mTrigEnter, mTrigStay, mTrigExit; // M13
				NkVector<NkTriggerEvent> mContactEnter, mContactExit;	   // chocs entre solides
				// (25/11/2026) remplis seulement si mContactReportsOn (SetContactReports)
				NkVector<NkTriggerEvent> mContactStay;
				NkVector<NkContactReport> mContactReports;
				bool mContactReportsOn = false;
				float32 mAccumulator = 0.f; // pas fixe (M12)
				NkBodyId mNextId = 1u;
				NkJointId mNextJointId = 1u;
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKPHYSICSWORLD_H__
