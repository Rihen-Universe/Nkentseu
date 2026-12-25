//
// NkCollisionWorld.h
// =============================================================================
// Description :
//   Le monde de collision : des corps (une forme, des filtres), une phase large
//   persistante (NkDbvh), la phase étroite, les événements d'entrée, de séjour et
//   de sortie, et les requêtes (rayons, chevauchement, balayage).
//
// Caractéristiques :
//   - 2D et 3D dans le même monde : un corps est l'un OU l'autre selon sa forme ;
//     les paires mixtes 2D/3D sont ignorées.
//   - Conteneurs NKContainers (NkVector), aucune bibliothèque standard.
//   - Deux filtres indépendants par corps : layer/mask, puis filterLayer/filterMask.
//   - Des paires ignorées à la demande (IgnorePair).
//
// Auteur   : TEUGUIA TADJUIDJE Rodolf Séderis (« Rihen »)
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis — Rihen Universe.
//            Tous droits réservés. Logiciel propriétaire : voir LICENSE.
//            Copie, reproduction, modification, redistribution et usage par une
//            IA interdits sans autorisation écrite.
// =============================================================================

/**
 * @file NkCollisionWorld.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le monde de collision : corps, phase large, phase étroite, événements et requêtes.
 * @ingroup CollisionModule
 */

#pragma once

#ifndef __NKENTSEU_NKCOLLISION_NKCOLLISIONWORLD_H__
#define __NKENTSEU_NKCOLLISION_NKCOLLISIONWORLD_H__
#include "NKCollision/NkColTests.h"
#include "NKCollision/NkDbvh.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace collision {

		/**
		 * @struct NkBody
		 * @brief Un corps du monde de collision : une forme, son identifiant et ses deux filtres.
		 * @note Deux corps se rencontrent si chacun passe les DEUX filtres de l'autre :
		 *       (A.layer & B.mask) et (B.layer & A.mask), puis (A.filterLayer & B.filterMask)
		 *       et (B.filterLayer & A.filterMask). La forme se change par NkWorld::SetShape,
		 *       qui tient la phase large à jour.
		 */
		struct NkBody {
				NkShape shape;			   ///< La forme, copiée ; les tableaux qu'elle désigne restent à l'appelant.
				uint32 id = 0;			   ///< L'identifiant donné par NkWorld::AddBody ; 0 n'est jamais un corps.
				uint32 layer = 0x1u;	   ///< Le masque d'appartenance (les calques du corps).
				uint32 mask = 0xFFFFFFFFu; ///< Le masque de collision : avec quels calques ce corps se rencontre.
				void *user = nullptr;	   ///< Donnée de l'application (une entité...) ; le monde ne la lit ni ne la libère.
				bool active = true;		   ///< Faux : le corps n'entre ni dans Step ni dans les requêtes.
				bool trigger = false; ///< Zone de détection : Step la signale, la physique au-dessus ne la résout pas.
				int32 proxy = -1;	  ///< La feuille du corps dans le DBVH ; tenue par le monde, à ne pas écrire.
				uint32 filterLayer = 0x1u; ///< Le second filtre : le calque de l'entité (Unkeny, 32 calques) ; par défaut tout passe.
				uint32 filterMask = 0xFFFFFFFFu; ///< Les calques d'entités avec lesquels ce corps se rencontre.
		};

		/**
		 * @struct NkCollisionPair
		 * @brief Une paire de corps en contact, trouvée par NkWorld::Step.
		 * @note `a` est toujours le plus petit identifiant ; la normale du manifold va de a vers b.
		 *       Le manifold est en 3D pour tous : les contacts 2D ont z = 0.
		 */
		struct NkCollisionPair {
				uint32 a = 0;		   ///< Le premier corps (le plus petit identifiant).
				uint32 b = 0;		   ///< Le second corps.
				NkManifold3D manifold; ///< Les points de contact, la normale de a vers b et les profondeurs.
				bool warm = false; ///< Vrai si la paire était déjà en contact au Step précédent.
		};

		/**
		 * @struct NkCollisionEvent
		 * @brief Un événement de collision entre deux corps, par identifiant ; émis par NkWorld::Step.
		 * @note `a` est toujours le plus petit identifiant, pour les trois sortes d'événements.
		 */
		struct NkCollisionEvent {
				uint32 a = 0; ///< Le premier corps (le plus petit identifiant).
				uint32 b = 0; ///< Le second corps.
		};

		/**
		 * @class NkWorld
		 * @brief Le monde de collision : garde des corps, trouve les paires en contact à chaque Step
		 *        et répond aux requêtes (rayons, chevauchement, balayage).
		 * @note Aucune méthode n'est protégée contre les fils : l'appelant sérialise les écritures
		 *       (AddBody, RemoveBody, SetShape, Step, Clear) avec tout le reste. Le monde possède ses
		 *       corps (copiés), pas les tableaux que leurs formes désignent. Les pointeurs et listes
		 *       rendus (GetBody, Pairs, événements) valent jusqu'au prochain AddBody, RemoveBody,
		 *       Clear ou Step. Le guide et l'histoire des rayons 2D :
		 *       Docs/reference/fr/NKCollision/NkWorld.md.
		 */
		class NkWorld {
			public:
				/**
				 * @brief Un monde vide ; le premier corps recevra l'identifiant 1.
				 */
				NkWorld() = default;

				/**
				 * @fn AddBody
				 * @brief Ajoute un corps et l'inscrit dans la phase large.
				 * @param shape La forme, copiée ; les tableaux qu'elle désigne doivent vivre aussi longtemps que le corps.
				 * @param layer Le masque d'appartenance du corps.
				 * @param mask Le masque de collision : les calques avec lesquels il se rencontre.
				 * @param user Donnée de l'application, rendue telle quelle par GetBody.
				 * @return L'identifiant du corps, jamais 0 ; un identifiant ne resert pas avant Clear.
				 */
				uint32 AddBody(const NkShape &shape, uint32 layer = 0x1u, uint32 mask = 0xFFFFFFFFu,
							   void *user = nullptr);

				/**
				 * @fn RemoveBody
				 * @brief Retire un corps du monde et de la phase large.
				 * @param id L'identifiant du corps ; inconnu, rien ne change.
				 * @note Les événements de sortie de ses paires paraissent au Step suivant.
				 */
				void RemoveBody(uint32 id);

				/**
				 * @fn GetBody
				 * @brief Trouve un corps par son identifiant (recherche linéaire).
				 * @param id L'identifiant du corps.
				 * @return Le corps, ou nullptr s'il n'existe pas.
				 * @note Changer la forme par ce pointeur laisse la phase large en retard : passer par SetShape.
				 */
				NkBody *GetBody(uint32 id);

				/**
				 * @fn GetBody
				 * @brief Trouve un corps par son identifiant, en lecture seule (recherche linéaire).
				 * @param id L'identifiant du corps.
				 * @return Le corps, ou nullptr s'il n'existe pas.
				 */
				const NkBody *GetBody(uint32 id) const;

				/**
				 * @fn SetShape
				 * @brief Change la forme d'un corps et met sa feuille du DBVH à jour.
				 * @param id L'identifiant du corps ; inconnu, rien ne change.
				 * @param s La nouvelle forme, copiée.
				 */
				void SetShape(uint32 id, const NkShape &s);

				/**
				 * @fn Clear
				 * @brief Vide le monde : corps, paires, événements, paires ignorées et DBVH ;
				 *        les identifiants repartent de 1.
				 */
				void Clear();

				/**
				 * @fn ClearIgnoredPairs
				 * @brief Vide la liste des paires ignorées : toutes les paires redeviennent possibles.
				 */
				void ClearIgnoredPairs() noexcept {
					mIgnoredPairs.Clear();
				}

				/**
				 * @fn IgnorePair
				 * @brief Ignore une paire : ces deux corps ne se rencontrent plus (ni paire, ni événement,
				 *        ni contact dans SweepBody), même si leurs filtres l'autorisent.
				 * @param a Un corps de la paire.
				 * @param b L'autre corps ; l'ordre de a et b est indifférent.
				 * @note La liste est à l'appelant, gardée triée ; vide, rien ne change. Rayons et
				 *       Overlap ne la lisent pas.
				 */
				void IgnorePair(uint32 a, uint32 b);

				/**
				 * @fn IsPairIgnored
				 * @brief Dit si une paire est ignorée (recherche dichotomique).
				 * @param a Un corps de la paire.
				 * @param b L'autre corps, dans n'importe quel ordre.
				 * @return true si IgnorePair a été appelé pour cette paire depuis le dernier vidage.
				 */
				bool IsPairIgnored(uint32 a, uint32 b) const noexcept;

				/**
				 * @fn Step
				 * @brief Avance d'un pas : phase large (DBVH), filtres, phase étroite, puis paires et événements.
				 * @note Remplace Pairs, EnterEvents, StayEvents et ExitEvents, et garde les paires du pas
				 *       pour GetPreviousManifold. Les corps inactifs et les paires mixtes 2D/3D n'entrent pas.
				 */
				void Step();

				/**
				 * @fn Pairs
				 * @brief Les paires en contact trouvées par le dernier Step.
				 * @return La liste, en lecture seule.
				 */
				const NkVector<NkCollisionPair> &Pairs() const noexcept {
					return mPairs;
				}

				/**
				 * @fn EnterEvents
				 * @brief Les paires entrées en contact au dernier Step (absentes au précédent).
				 * @return La liste, en lecture seule.
				 */
				const NkVector<NkCollisionEvent> &EnterEvents() const noexcept {
					return mEnter;
				}

				/**
				 * @fn StayEvents
				 * @brief Les paires toujours en contact au dernier Step (déjà présentes au précédent).
				 * @return La liste, en lecture seule.
				 */
				const NkVector<NkCollisionEvent> &StayEvents() const noexcept {
					return mStay;
				}

				/**
				 * @fn ExitEvents
				 * @brief Les paires qui ne se touchent plus (présentes au Step précédent, absentes au dernier).
				 * @return La liste, en lecture seule.
				 */
				const NkVector<NkCollisionEvent> &ExitEvents() const noexcept {
					return mExit;
				}

				/**
				 * @fn GetPreviousManifold
				 * @brief Le manifold d'une paire gardé à la fin du dernier Step, pour démarrer le solveur
				 *        à chaud (les points se rapprochent par leur `id`).
				 * @param a Un corps de la paire.
				 * @param b L'autre corps, dans n'importe quel ordre.
				 * @param out Reçoit le manifold ; sa normale va du plus petit identifiant vers l'autre.
				 * @return false si la paire n'était pas en contact ; out n'est alors pas touché.
				 * @note Entre deux Step, c'est le manifold de Pairs() : pour s'en servir comme « précédent »,
				 *       le lire avant le Step suivant.
				 */
				bool GetPreviousManifold(uint32 a, uint32 b, NkManifold3D &out) const;

				/**
				 * @fn SetTrigger
				 * @brief Fait d'un corps une zone de détection, ou l'inverse.
				 * @param id L'identifiant du corps ; inconnu, rien ne change.
				 * @param t true : zone de détection ; false : corps solide.
				 */
				void SetTrigger(uint32 id, bool t) {
					if (NkBody *b = GetBody(id))
						b->trigger = t;
				}

				/**
				 * @fn Raycast3D
				 * @brief Lance un rayon contre les corps 3D et rend le point touché le plus proche.
				 * @param ray Le rayon (direction unitaire, distance maximale maxT).
				 * @param hit Reçoit le point, la normale, la distance t et `bodyId` ; touché seulement si le rayon touche.
				 * @param mask Seuls les corps dont `layer` a un bit commun avec ce masque sont vus.
				 * @return true si un corps est touché avant ray.maxT.
				 * @note Exact pour la sphère, la boîte orientée, le plan, le triangle, le maillage, le champ
				 *       de hauteur et les convexes (GJK) ; une autre forme non convexe est touchée sur sa boîte
				 *       englobante. Les zones de détection sont vues.
				 */
				bool Raycast3D(const NkRay3D &ray, NkRayHit3D &hit, uint32 mask = 0xFFFFFFFFu) const;

				/**
				 * @fn Raycast2D
				 * @brief Lance un rayon contre les corps 2D et rend le point touché le plus proche, exact
				 *        pour toutes les formes 2D.
				 * @param ray Le rayon du plan (direction unitaire, distance maximale maxT).
				 * @param hit Reçoit le point, la normale, la distance t et `bodyId` ; touché seulement si le rayon touche.
				 * @param mask Seuls les corps dont `layer` a un bit commun avec ce masque sont vus.
				 * @return true si un corps est touché avant ray.maxT.
				 * @note Exact depuis le 29/09/2026 et parcouru par le DBVH ; l'ancien calcul reste sous
				 *       Raycast2DBoxes. L'histoire : Docs/reference/fr/NKCollision/NkWorld.md.
				 */
				bool Raycast2D(const NkRay2D &ray, NkRayHit2D &hit, uint32 mask = 0xFFFFFFFFu) const;

				/**
				 * @fn Raycast2D
				 * @brief Le même rayon 2D, qui peut ignorer les zones et un corps : « qu'y a-t-il sous mes
				 *        pieds, à part moi ».
				 * @param ray Le rayon du plan.
				 * @param hit Reçoit le point, la normale, la distance t et `bodyId` ; touché seulement si le rayon touche.
				 * @param mask Seuls les corps dont `layer` a un bit commun avec ce masque sont vus.
				 * @param ignoreTriggers true : les zones de détection (`trigger`) ne sont pas vues.
				 * @param ignoreBodyId Le corps à ignorer ; 0 = aucun.
				 * @return true si un corps est touché avant ray.maxT.
				 */
				bool Raycast2D(const NkRay2D &ray, NkRayHit2D &hit, uint32 mask, bool ignoreTriggers, uint32 ignoreBodyId) const;

				/**
				 * @fn Raycast2D
				 * @brief Le même rayon 2D, qui ne voit aussi que les corps dont le second filtre
				 *        (`filterLayer`) a un bit commun avec `filterMask`.
				 * @param ray Le rayon du plan.
				 * @param hit Reçoit le point, la normale, la distance t et `bodyId` ; touché seulement si le rayon touche.
				 * @param mask Seuls les corps dont `layer` a un bit commun avec ce masque sont vus.
				 * @param ignoreTriggers true : les zones de détection (`trigger`) ne sont pas vues.
				 * @param ignoreBodyId Le corps à ignorer ; 0 = aucun.
				 * @param filterMask Les calques d'entités vus (ceux d'Unkeny) ; 0xFFFFFFFF = tous.
				 * @return true si un corps est touché avant ray.maxT.
				 */
				bool Raycast2D(const NkRay2D &ray, NkRayHit2D &hit, uint32 mask, bool ignoreTriggers, uint32 ignoreBodyId,
							   uint32 filterMask) const;

				/**
				 * @fn Raycast2DBoxes
				 * @brief L'ANCIEN rayon 2D, gardé tel quel : cercle exact, toute autre forme touchée sur
				 *        sa boîte englobante.
				 * @param ray Le rayon du plan.
				 * @param hit Reçoit le point, la normale et la distance t ; `bodyId` vaut 0.
				 * @param mask Seuls les corps dont `layer` a un bit commun avec ce masque sont vus.
				 * @return true si un corps est touché avant ray.maxT.
				 * @note Sans DBVH : parcourt tous les corps.
				 */
				bool Raycast2DBoxes(const NkRay2D &ray, NkRayHit2D &hit, uint32 mask = 0xFFFFFFFFu) const;

				/**
				 * @fn Overlap
				 * @brief Trouve tous les corps qui chevauchent une forme (phase large DBVH, puis phase étroite).
				 * @param s La forme cherchée ; seuls les corps de la même dimension (2D ou 3D) sont testés.
				 * @param out Vidée, puis reçoit les identifiants des corps qui chevauchent.
				 * @param mask Seuls les corps dont `layer` a un bit commun avec ce masque sont vus.
				 * @return Le nombre de corps trouvés (la taille de out).
				 * @note Les zones de détection sont vues.
				 */
				uint32 Overlap(const NkShape &s, NkVector<uint32> &out, uint32 mask = 0xFFFFFFFFu) const;

				/**
				 * @fn ShapeCast
				 * @brief Pousse une forme convexe le long d'une direction et rend le premier contact
				 *        (temps d'impact) avec un corps convexe 3D.
				 * @param shape La forme convexe à pousser ; non convexe, la fonction rend false.
				 * @param dir La direction ; normalisée ici, nulle elle rend false.
				 * @param maxDist La distance maximale parcourue, en unités du monde.
				 * @param hit Reçoit le point, la normale et t, la distance parcourue avant le contact ; `bodyId` vaut 0.
				 * @param mask Seuls les corps dont `layer` a un bit commun avec ce masque sont vus.
				 * @return true si un corps est touché avant maxDist.
				 * @note Parcourt tous les corps, filtrés par la boîte balayée (sans DBVH) ; les corps 2D
				 *       et non convexes ne sont pas vus.
				 */
				bool ShapeCast(const NkShape &shape, const NkVec3f &dir, float32 maxDist, NkRayHit3D &hit,
							   uint32 mask = 0xFFFFFFFFu) const;

				/**
				 * @fn SweepBody
				 * @brief Balaie un corps convexe de sa translation et rend son premier contact avec un AUTRE
				 *        corps convexe (contre le passage à travers, « tunneling »).
				 * @param id Le corps à balayer ; inconnu ou non convexe, la fonction rend false.
				 * @param translation Le déplacement voulu, en unités du monde ; nul, la fonction rend false.
				 * @param hit Reçoit le point, la normale et t, la distance avant l'impact ; `bodyId` vaut 0.
				 * @param mask Seuls les corps dont `layer` a un bit commun avec ce masque sont vus.
				 * @return true si un contact survient avant la fin du déplacement.
				 * @note La physique au-dessus borne le déplacement à hit.t. Le corps lui-même et ses paires
				 *       ignorées sont écartés ; la phase large est le DBVH sur la boîte balayée.
				 */
				bool SweepBody(uint32 id, const NkVec3f &translation, NkRayHit3D &hit, uint32 mask = 0xFFFFFFFFu) const;

				/**
				 * @fn BodyCount
				 * @brief Le nombre de corps du monde.
				 * @return Le nombre de corps, actifs ou non.
				 */
				uint32 BodyCount() const noexcept {
					return (uint32)mBodies.Size();
				}

			private:
				/**
				 * @brief La phase étroite d'une paire : 2D contre 2D ou 3D contre 3D.
				 * @param A La première forme.
				 * @param B La seconde forme.
				 * @param out Reçoit le manifold, normale de A vers B.
				 * @return true si les formes se touchent ; une paire mixte 2D/3D rend false.
				 */
				static bool Narrow(const NkShape &A, const NkShape &B, NkManifold3D &out) noexcept;

				NkVector<NkBody> mBodies;
				NkVector<NkCollisionPair> mPairs;
				NkVector<NkCollisionPair> mPrevPairs; // paires de la frame précédente (warm-start)
				NkVector<NkCollisionEvent> mEnter, mStay, mExit;
				NkVector<nkentseu::uint64> mPrevKeys; // clés de paires de la frame précédente
				NkVector<nkentseu::uint64> mIgnoredPairs; // clés (min<<32|max) des paires ignorées, triées
				mutable NkDbvh mTree;				  // broadphase persistante (DBVH)
				uint32 mNextId = 1u;
		};

		/**
		 * @fn NkUseLegacyHeightfieldRay
		 * @brief RÉSERVÉ AUX BANCS : remet le rayon contre un champ de hauteur sur l'ANCIEN chemin
		 *        (sa boîte englobante).
		 * @param enabled true : l'ancien chemin ; false (le défaut) : le rayon exact.
		 * @note Depuis le 25/11/2026, pour la contre-épreuve dans le même binaire
		 *       (NKPhysics/tests/test_relief.cpp) ; le produit ne l'appelle jamais. Fonction libre :
		 *       la taille de NkWorld ne change pas. L'état est global au processus, sans protection
		 *       entre fils.
		 */
		void NkUseLegacyHeightfieldRay(bool enabled) noexcept;

	} // namespace collision
} // namespace nkentseu

#endif // __NKENTSEU_NKCOLLISION_NKCOLLISIONWORLD_H__
