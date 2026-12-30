/**
 * @file NkCloth.h
 * @brief Tissu en dynamique par positions (XPBD) sur le processeur : nappes et panneaux, épingles à cible,
 *        collisions avec des formes et avec le corps, auto-collision, vent et mouillage.
 * @details TISSU en dynamique par positions (XPBD), sur le CPU (2026-09-05).
 *          Famille 3 de ROADMAP_PRODUITS.md §6 ; décisions dans Engine/Noge/DECISIONS_RODOLF.md
 *          (bloc « tissu »).
 *
 *          MÉTHODE : Position-Based Dynamics (Müller, Heidelberger, Hennix, Ratcliff,
 *          « Position Based Dynamics », VRIPhys 2006 / JVCIR 2007) avec la RAIDEUR de
 *          XPBD (Macklin, Müller, Chentanez, « XPBD: Position-Based Simulation of
 *          Compliant Constrained Dynamics », MIG 2016), et les sous-pas de Macklin et al.,
 *          « Small Steps in Physics Simulation », SCA 2019. Un pas de temps dt, découpé
 *          en `substeps` sous-pas de h = dt / substeps :
 *            1. prédiction : v += h (g + F_ext / m) ; x_prev = x ; x += h v         (Müller 2007 §3.1)
 *            2. lambda = 0 ; puis `iterations` fois, Gauss-Seidel sur les contraintes :
 *                 C(x_a, x_b) = |x_a - x_b| - l0                                     (Müller 2007 §4.1)
 *                 alpha~ = alpha / h²         <- la compliance, INDÉPENDANTE de h et des itérations
 *                 dlambda = (-C - alpha~ lambda) / (w_a + w_b + alpha~)              (XPBD 2016 éq. 18)
 *                 lambda += dlambda ; x_a += w_a dlambda n ; x_b -= w_b dlambda n     (éq. 17)
 *               C'est ce qui distingue XPBD de PBD : en PBD, dlambda = -k C / (w_a + w_b)
 *               et l'élongation résiduelle dépend du nombre d'itérations et du pas
 *               (Müller 2007 §3.3, k' = 1 - (1 - k)^(1/n)). Ici alpha est en m/N : 0 =
 *               inextensible, et le témoin (d) « dt et dt/2 -> même élongation » le prouve.
 *               La mutation `params.xpbd = false` rejoue PBD pur (alpha ignorée) : (d) rougit.
 *               CONVERGENCE, mesurée le 05/09 (nappe 32 x 32, Release, témoins (a) et (d)) :
 *               lambda est remis à zéro à chaque sous-pas (XPBD 2016 §3.3) et n_it passes de
 *               Gauss-Seidel ne propagent pas la charge le long d'une colonne de k maillons
 *               (diffusif, O(k²) itérations). À 4 sous-pas x 4 itérations, l'élongation d'équilibre
 *               n'est pas celle de la compliance mais ~ alpha F_1 / n_it + 2 g h² / n_it (une
 *               particule de charge, un terme en h²) : (d) donnait 0,35 % / 0,16 % entre dt et
 *               dt/2 -- rouge sur un solveur juste mais non convergé. Ce sont les SOUS-PAS qui
 *               convergent (Macklin 2019), pas les itérations :
 *                 sous-pas x itérations | (a) étirement max | (d) écart dt / dt/2
 *                           4 x 4       |     21,8 %        |     55 %
 *                           4 x 16      |      5,5 %        |     14 %
 *                           4 x 64      |      1,5 %        |    0,02 %
 *                          16 x 4       |      1,45 %       |     1,1 %
 *                          16 x 8       |      0,82 %       |     0,06 %
 *                          32 x 4       |      0,43 %       |     0,26 %
 *               LOT BUDGET (05/09, 04h : Rodolf : « est-ce que ça va supporter du temps réel ? ») :
 *               la table ci-dessus a été mesurée avec bendCompliance = 0,01 m/N, soit alpha~ = 576
 *               contre 2w = 10 240 -- une flexion quasi RIGIDE (une plaque, pas un tissu), et
 *               c'est elle qui exigeait 32 sous-pas. À bendCompliance = 1 m/N (alpha~ = 57 600,
 *               la flexion cède) la même mesure donne, écart (d) dt / dt/2 :
 *                 sous-pas x it | bend 0,01 | bend 1,0 || (a) max, bend 1,0
 *                      8 x 1    |   52 %    |   19 %   ||   21 %
 *                     16 x 1    |   27 %    |   7,0 %  ||   6,4 %
 *                     32 x 1    |   11 %    |   2,9 %  ||   1,7 %
 *                      8 x 2    |   40 %    |   7,4 %  ||   12 %
 *                     16 x 2    |   9,6 %   |   0,64 % ||   3,4 %     <- DÉFAUT (32 passes)
 *                     32 x 2    |   1,3 %   |   0,27 % ||   0,88 %
 *               Défaut 16 x 2 : (b) (c) (d) (e) (g) verts. La scène (a) (deux coins épinglés à
 *               exactement la largeur : la rangée haute est une corde tendue à sa longueur,
 *               tension infinie sans sag) reste la scène singulière et garde 32 x 2 dans son
 *               témoin, dit là-bas.
 *               Le DÉMARRAGE À CHAUD de lambda (appliqué une fois avant d'itérer, comme le kappa
 *               du DFSPH) a été essayé et RETIRÉ : échelle 1,0 et 0,9 -> NaN en moins d'une
 *               seconde, 0,7 -> explosion (vmax 52 m/s), 0,5 -> stable mais pas plus convergé
 *               (0,24 % / 0,14 %). Un lambda mémorisé se rejoue par la vitesse (la correction de
 *               position du sous-pas précédent est déjà dans v) : il compte deux fois.
 *            3. collisions avec les formes du monde (sphère, capsule, plan, boîte alignée)
 *               par projection hors de la surface à `thickness` (Müller 2007 §4.4, contrainte
 *               d'inégalité) ; auto-collision par hachage spatial (NkSpatialHash, Teschner
 *               2003), paires non voisines à moins de 2 x thickness, projetées à parts de masse.
 *               La LISTE DES PAIRES candidates (rayon de recherche = contact 2r + MARGE) est
 *               relue à chaque itération de chaque sous-pas et RECONSTRUITE seulement quand
 *               elle peut être devenue fausse -- même schéma que les listes de voisines du SPH.
 *               Le critère est EXACT (une borne, pas une estimation) : à chaque sous-pas, le
 *               déplacement d_i de chaque particule depuis la dernière liste est comparé au
 *               déplacement MOYEN de la nappe ; deux particules ne peuvent s'être rapprochées
 *               de plus de 2 max_i |d_i - d_moyen|, donc la liste est valable tant que cette
 *               quantité reste sous la marge. En chute libre tout bouge ensemble : zéro
 *               reconstruction ; à l'impact, quelques-unes. Marge = max(2r, selfMarginK x vmax x
 *               dt), vmax du pas précédent. Mesuré le 05/09 (Release, 32 x 4) : la traversée des
 *               27 cellules à CHAQUE itération coûtait 50 ms sur 61 à 32 x 32 (solveur seul :
 *               11-16 ms) ; une liste par PAS avec marge 2 vmax dt coûtait 0,9-3,4 s à 128 x 128
 *               (rayon 84 mm pour 7,9 mm d'espacement : 350 voisines) ; une marge fixe 2r avec le
 *               critère « dérive 2 vmax h » (estimé, pas mesuré) se reconstruisait 11 fois par
 *               image à 256 x 256 (r = 3,8 mm) contre 1 à 32 x 32 -- O(v / r) en nombre.
 *               Frottement EN POSITION sur chaque contact (Macklin et al., « Unified Particle
 *               Physics for Real-Time Applications », SIGGRAPH 2014, §6.1 éq. 23) : le
 *               glissement tangentiel du sous-pas est annulé s'il est < mu d (statique), sinon
 *               réduit de mu d (cinétique). Mesuré : en vitesse (v_t *= 1 - mu), la nappe
 *               posée sur la sphère glissait et tombait à t = 4 s.
 *            4. vitesses : v = (x - x_prev) / h ; amortissement v *= (1 - damping h).
 *
 *          FLEXION : contrainte de DISTANCE entre sommets opposés (deux arêtes d'écart,
 *          « bend spring » de Provot, « Deformation Constraints in a Mass-Spring Model »,
 *          GI 1995), pas l'angle dièdre de Müller 2007 §4.3. Choix, dit : même
 *          projection que les autres contraintes (un seul code, une seule formule XPBD),
 *          pas de singularité à plat (le gradient de l'angle dièdre s'annule quand les
 *          deux triangles sont coplanaires : c'est précisément la position de repos
 *          d'une nappe), coût d'une arête. Ce qu'on perd : la flexion « vraie »
 *          (indépendante de l'étirement) sur un maillage triangulé quelconque : nommé,
 *          pour le jour où le tissu quitte la grille.
 *
 *          STOCKAGE : colonnes SoA propres (pos, prev, vel, invMass, mass), pas
 *          `NkIParticleStore`. Mesuré : le stockage des particules est celui d'un
 *          ÉMETTEUR (naissances/morts, pile d'emplacements libres, tampon d'instances
 *          du quad, `NkIDevice`, `NkEmitterDesc`) et vit dans NKRenderer ; un tissu est
 *          un MAILLAGE à topologie fixe, sans naissance ni mort, dessiné comme un
 *          maillage, et NKPhysics ne voit pas NKRenderer. Le réutiliser aurait tiré le
 *          tissu dans le système d'effets ou le renderer dans la physique. Même forme
 *          (une colonne par attribut, pointeurs bruts pris une fois par pas : mesuré
 *          le 04/09 sur les particules : operator[] non inliné en Debug).
 *
 *          COLLIDERS EN MOUVEMENT (2026-09-05, vêtements sur mannequin) : l'appelant écrit dans
 *          `colliders` la pose de FIN de pas (les capsules du squelette animé à t + dt) ; le
 *          tissu garde dans `collidersPrev` la pose de début (copiée en fin de pas). Quand les
 *          deux listes ont la même taille et `params.colliderMotion`, chaque sous-pas s voit
 *          la forme INTERPOLÉE à (s + 1) / sous-pas (p0, p1, rayon), et le frottement lit la
 *          VITESSE du collider : le glissement tangentiel du sous-pas est mesuré RELATIVEMENT
 *          au point de contact du collider ((x - x_prev) - v_c h), sinon le frottement
 *          statique annulerait aussi le mouvement que le corps impose au tissu, et un bras qui
 *          bouge laisserait la manche derrière lui (témoin (h5) de test_garment.cpp,
 *          contre-épreuve colliderMotion = false). L'anti-tunnel vient de l'interpolation :
 *          une capsule qui parcourt 33 mm par image (2 m/s à 60 Hz) n'en parcourt que 2 par
 *          sous-pas, sous l'épaisseur + rayon ; sans interpolation elle saute par-dessus une
 *          nappe fine. Pas de balayage continu (CCD) : nommé, non fait.
 *
 *          ÉPINGLES À CIBLE : une particule épinglée (masse inverse 0) peut recevoir une CIBLE
 *          par pas (SetPinTarget) -- la position d'un os animé. Elle y va LINÉAIREMENT sur les
 *          sous-pas (pas un saut au premier), et sa vitesse (cible - départ) / dt est vue par
 *          l'auto-collision et le frottement. C'est ce qui attache un vêtement à un squelette.
 *
 *          Zéro STL. Aucune allocation par pas en régime établi.
 * @ingroup PhysicsModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKCLOTH_H__
#define __NKENTSEU_NKPHYSICS_NKCLOTH_H__
#include "NKPhysics/NkPhysicsTypes.h"
#include "NKPhysics/NkSpatialHash.h"
#include "NKPhysics/NkBodySDF.h" // le corps vu comme un champ de distance (2026-09-05, lot 2)
#include "NKCollision/NkColShapes.h"
#include "NKMath/NkIForceField.h" // le contrat du vent, cherry-pick ebf6c348 (chantier Noge)
#include "NKMath/NkWetnessMap.h"  // la carte de mouillage (2026-09-06, ROADMAP_PRODUITS.md §6.6 palier 3)
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace physics {

		class NkPhysicsWorld;
		struct NkClothTrace; // la trace d'une particule (04/12/2026, plus bas)

		/**
		 * @brief Réglages du tissu : compliances XPBD (structure, cisaillement, flexion), amortissements, frottement,
		 *        épaisseur, sous-pas et itérations, gravité, auto-collision et collisions (formes, champ du corps),
		 *        variantes du contact, volume cible (ballon, oreiller), horloge de profil et trace facultatives. Le
		 *        rôle et la mesure de chaque champ sont écrits au-dessus de lui.
		 * @ingroup PhysicsModule
		 */
		struct NkClothParams {
				// Compliances XPBD, en m/N (0 = rigide). alpha~ = alpha / h².
				float32 compliance = 0.f;	   ///< arêtes structurelles
				float32 shearCompliance = 0.f; ///< diagonales (cisaillement)
				/// @brief Compliance de flexion.
				float32 bendCompliance =
					1.f;			   // sommets opposés (flexion, Provot) ; 1 m/N : la flexion CÈDE (table ci-dessus)
				float32 damping = 1.f; ///< 1/s : v *= max(0, 1 - damping h)
				/// @brief (04/12/2026) Amortissement PROPRE des contraintes de flexion, en RAPPORT zeta (sans
				///        dimension,
				/// 1 = critique) : après chaque sous-pas, la vitesse relative de (a, b) le long de l'axe d'une
				/// contrainte de flexion est multipliée par exp(-2 zeta omega h), omega = racine((w_a + w_b) / alpha)
				/// (Müller et al. 2007, PBD §3.5) ; un même zeta vaut ainsi pour un voile léger et une laine lourde, et
				/// le facteur (entre 0 et 1) ne fait qu'ôter de l'énergie. 0 = rien, au bit près. Premier essai, ÉCARTÉ
				/// (gardé en commentaire dans SolveDistances) : l'éq. 26 de XPBD (Macklin, Müller, Chentanez, MIG
				/// 2016),
				/// qui divergeait (beta 2 N.s/m sur le plaid ; zeta 5 sur le revers). Mesuré (DIAG 6 du banc tissu) :
				/// un
				/// plaid à flexion souple (0,05 m/N) posé sur une couette piquée vibrait sans fin dans les sillons
				/// (vmax
				/// 0,15 m/s à 4 s) ; raide (0), il se posait (0,024 m/s). Le ressort de flexion n'avait que
				/// l'amortissement global (1,5/s), qui laisse vibrer ses 44 Hz. Premier essai en beta direct (N.s/m) :
				/// 0,5 posait le plaid (0,008 m/s), 0,14 non ; soit zeta 5 et 1,4 pour ce plaid. (04/12/2026, 10:20) LE
				/// DEUXIÈME ESSAI, le long de l'AXE de (a, b) ci-dessus, est ÉCARTÉ (gardé en commentaire dans
				/// UpdateVelocities) : mesuré (DIAG 6v), il plafonne (zeta 5 : 0,092 m/s ; zeta 15 : 0,096 ; base
				/// 0,146)
				/// et étire (4,2 % contre 3,1 %). Cause : la vibration d'une flexion est TRANSVERSE (le sommet du
				/// milieu
				/// sort du plan) ; elle ne change la longueur de (a, b) qu'au second ordre, l'axe ne la voit pas. Le
				/// geste retenu amortit le MODE DE FLEXION lui-même : la vitesse de la flèche s = x_m - (x_a + x_b) / 2
				/// (m, le sommet du milieu, trouvé une fois : NkCloth::BuildBendMid), projetée sur s (la vitesse de
				/// |s|,
				/// qui est nulle pour tout mouvement rigide : translation et rotation ne sont pas freinées), multipliée
				/// par exp(-2 zeta omega h), omega = racine((w_m + (w_a + w_b) / 4) / alpha). L'impulsion est conservée
				/// et l'énergie ne fait que baisser (facteur entre 0 et 1) : stable pour tout zeta. 0 = rien, au bit
				/// près.
				float32 bendDamping = 0.f;
				float32 friction = 0.2f;	///< coefficient mu (statique = cinétique) des contacts, en position
				float32 thickness = 0.005f; ///< rayon d'une particule (m) : collision et auto-collision
				/// @brief 16 x 2 : le budget mesuré avec la flexion à 1 m/N (table de l'en-tête) ; 32 passes par image.
				uint32 substeps = 16;
				uint32 iterations = 2; ///< Nombre d'itérations du solveur par sous-pas.
				NkVec3f gravity = {0.f, -9.81f, 0.f}; ///< Gravité.
				bool selfCollision = false; ///< hachage spatial, paires à moins de 2 x thickness
				/// @brief Résolution des paires à CHAQUE itération (vrai) ou une fois par sous-pas, après les
				/// itérations (faux) : mesuré dans le lot budget, dit dans DECISIONS.
				bool selfEveryIteration = true;
				/// @brief Colliders (capsules, champ, distance exacte) résolus à CHAQUE itération (vrai) ou une
				/// seule fois par sous-pas, après les itérations (faux). À 32 sous-pas x 4 itérations,
				/// vrai = 128 résolutions par image : c'est ce qui faisait monter le pas de la cape à
				/// 34 ms avec la distance exacte. Faux = 32. La projection reste la DERNIÈRE chose faite
				/// du sous-pas, donc l'état final ne pénètre toujours pas.
				bool collidersEveryIteration = true;
				// RYTHME ADAPTATIF (2026-09-05, soir). La construction d'un vêtement ne sait pas s'il
				// touchera le corps -- mais L'EXÉCUTION le sait : le solveur compte déjà ses contacts.
				// Quand `adaptiveColliders` est vrai, le rythme suit le TAUX DE CONTACT mesuré
				// (fraction des particules libres en contact, lissée sur les images) : au-dessus du
				// seuil, chaque itération ; en dessous, une fois par sous-pas. Ce qui remplace un seuil
				// deviné (« lâche ou serré ») par une mesure de ce qui se passe vraiment -- et la jupe,
				// qui est lâche mais frotte les cuisses en permanence, se règle alors toute seule.
				// ⚠️ 🔴 FAUX PAR DÉFAUT : MESURÉ, PAS SUPPOSÉ (2026-09-05, soir). Trois configurations,
				// trois résultats, aucune nettement meilleure : sans adaptatif **43 verts / 6 rouges** ;
				// adaptatif partant de 0 : 44/5 mais le foulard se pose de travers au premier pas et
				// garde 24,9 % d étirement ; adaptatif partant de 1 : le foulard revient à 0,19 % mais
				// la suite tombe à **41/8**. La cause est identifiée et elle est dans la MESURE, pas
				// dans l idée : `mContact` n est relevé qu au DERNIER sous-pas, donc le taux rendu
				// (0,5-0,7 % ici) sous-estime le contact réel et ne discrimine plus rien -- et le seuil
				// de 6 % n est étalonné sur rien. Le mécanisme reste en place, éteint : il faut d abord
				// compter les contacts sur TOUS les sous-pas et étalonner le seuil sur plusieurs pièces.
				bool adaptiveColliders = false; ///< Active les collisionneurs adaptatifs (éteint, voir ci-dessus).
				float32 contactRateThreshold = 0.06f; ///< fraction des particules libres en contact
				float32 contactRateSmoothing = 0.2f;  ///< poids de l'image courante dans la moyenne lissée
				/// @brief HORLOGE fournie par l'appelant (secondes, monotone) : quand elle est là, chaque pas
				/// remplit NkClothProfile. NKPhysics n'a pas d'horloge (pas de NKTime) : l'appelant
				/// (la sonde de la démo) prête NkChrono. Nul = pas de profil, zéro coût.
				float64 (*clock)() = nullptr;
				/// @brief Marge de la liste de paires = max(2 x thickness, selfMarginK x vmax x dt) (en-tête).
				/// Mesuré le 05/09 à 256 x 256 (table dans DECISIONS) ; 0 = marge 2r seule.
				float32 selfMarginK = 0.15f;
				bool collisions = true; ///< formes du monde (colliders)
				/// @brief Colliders en mouvement (en-tête) : interpolation par sous-pas entre `collidersPrev` et
				/// `colliders`, vitesse du collider dans le frottement. Faux = la forme de fin de pas est
				/// appliquée dès le premier sous-pas et le frottement ignore son mouvement (contre-épreuve).
				bool colliderMotion = true;
				/// @brief Élagage : un collider dont la boîte (gonflée de rayon + épaisseur) ne croise pas celle
				/// du tissu est sauté pour tout le sous-pas (un foulard ne teste pas les pieds). Compté.
				bool colliderCulling = true;
				/// @brief CHAMP DE DISTANCE du corps (NkCloth::bodySDF) : quand il est là, chaque particule est
				/// projetée à `thickness` de l'ISOSURFACE, avec la normale = gradient. C'est ce qui fait
				/// entrer les creux qu'une capsule ne décrit pas (mâchoire, aisselle, entrejambe) --
				/// mesuré au lot 1 : capsules seules = 0,000 mm de pénétration MAIS 9 à 37 particules
				/// sous la peau. Les capsules restent en SECOURS (hors grille, et pour la vitesse du
				/// corps dans le frottement) ; Stats dit qui a résolu quoi.
				bool sdfCollision = true;
				/// @brief ZONE DE TRANSITION autour des ÉPINGLES. Une épingle est une contrainte DURE : sa
				/// position est imposée par l'os, et le champ ne la pousse pas (masse inverse nulle).
				/// Sa VOISINE, elle, est poussée à `thickness` de la peau -- et l'arête entre les deux
				/// paie tout l'écart. Mesuré le 05/09 : la cape passait de 8,7 % d'étirement (capsules
				/// seules) à 143 % dès que le champ poussait, alors qu'aucune particule ne traversait.
				/// Ici le champ est PONDÉRÉ par la distance topologique à l'épingle la plus proche :
				/// 0 sur l'épingle, 1 au-delà de `sdfPinBlendRings` anneaux d'arêtes.
				uint32 sdfPinBlendRings = 3;
				/// @brief Projection du champ de force sur la normale de la nappe (F_eff = n (n·F)) :
				/// une voile ne prend le vent que de face. Faux = force brute par particule
				/// (c'est ce que le témoin (e) mesure : atan(F / m g)).
				bool forceOnNormal = false;
				/// @brief MUTATION : faux = PBD pur, la compliance est IGNORÉE (dlambda = -C / (w_a + w_b)).
				/// Le témoin (d) doit rougir. Jamais faux en production.
				bool xpbd = true;
				/// @brief LE CONTACT (03/12/2026, mesuré sur la couette du lit de la suite et le banc
				/// test_cloth_contact.cpp). Deux défauts du contact, chacun gardé derrière sa MUTATION :
				/// (1) le frottement contre le champ / le maillage du corps recevait l'ÉPAISSEUR comme profondeur
				///     (seuil statique mu x r par sous-pas, 1,2 cm pour la couette : la particule en contact était
				///     COLLÉE, les corrections des contraintes annulées, l'étirement pris à l'impact restait).
				///     Vrai = la profondeur RÉELLE, la poussée de ce passage, comme les sphères, les plans et les
				///     boîtes l'ont toujours fait. Faux = l'ancien (mutation, jamais en production).
				bool frictionTrueDepth = true;
				/// @brief (2) la projection d'une pénétration DÉJÀ LÀ au début du sous-pas devenait une vitesse (v =
				///     poussée / h) : de l'énergie injectée à chaque contact mal résolu (coin, creux, borne de la
				///     poussée), une particule qui vibre (plaid : 15 m/s à 2,2 s). Vrai = contact INÉLASTIQUE sans
				///     injection : la part de la poussée qui dépasse l'approche de la particule vers la surface (en
				///     mouvement relatif) déplace aussi la position de début de sous-pas, elle ne fait pas de
				///     vitesse (Macklin et al. 2014, la « pré-stabilisation », faite au passage). Vaut pour les
				///     colliders, le champ et l'auto-collision. Faux = l'ancien (mutation, jamais en production).
				bool contactNoInjection = true;
				// (2b) (04/12/2026) LA VITESSE NORMALE APRÈS LE DÉCALAGE. Quand (2) a DÉCALÉ la
				//     position de départ, v = (x - départ) / h gardait une composante VERS le contact que rien
				//     n'annulait. Si les contraintes ramènent la particule dans la coque à chaque sous-pas (le coin
				//     d'un coussin : l'auto-collision pousse de 0,42 mm, les distances ramènent 0,41 mm), le décalage
				//     revient à chaque sous-pas, et cette vitesse aussi, sans aucun mouvement (le coussin long du lit :
				//     2,2 cm/s lus pour 0,3 mm/s de déplacement réel ; mesuré le 04/12/2026 à 13:40). Vrai = à la fin
				//     du sous-pas (UpdateVelocities, avant l'amortissement de flexion), pour chaque contact qui a
				//     décalé le départ, la vitesse normale RELATIVE vers le contact est ramenée à 0 (inélastique ;
				//     l'impulsion répartie selon les masses ; une vitesse qui s'éloigne est gardée). Sans effet si (2)
				//     est faux. Faux = l'ancien. (04/12/2026, 15:20 ; raison réécrite à 15:36) DÉFAUT FAUX, réglage PAR
				//     OUTIL (comme le frottement hybride du lit, décision du 04/12). LA RAISON : ACTIVÉ PAR DÉFAUT, IL
				//     FAIT ROUGIR h4 DU T-SHIRT dans la suite NKPhysics (témoin VETEMENTS h4 : vmax à 4 s 0,167 m/s
				//     contre 0,076 sans lui ; journal Tissus_03-12\journaux\m2_suite.log ; h7 du t-shirt, lui,
				//     verdissait). NkGarment garde donc l'ancien chemin ; NkDrapeCuit (les lits, les oreillers) le met
				//     à vrai (mutation vitesse_decalee = faux). Condition pour le passer à vrai par défaut : h4 du
				//     t-shirt compris et vert avec lui. Avant : bool contactNoInjectionVelocity = true;
				bool contactNoInjectionVelocity = false; ///< Vrai pour que le contact n'injecte pas de vitesse.
				/// @brief (3) (04/12/2026) LE FROTTEMENT SUR LE SOUS-PAS ENTIER. Le glissement que le frottement
				/// juge est mesuré depuis le DÉBUT du sous-pas (toutes les itérations) ; la profondeur qui borne son
				/// seuil (mu d) était celle du SEUL passage en cours. Les contacts sont résolus à chaque itération :
				/// au premier passage la poussée porte la chute du sous-pas, aux suivants elle est presque nulle, et
				/// le seuil aussi : les corrections des contraintes des itérations 2 et 3 glissaient sans frottement
				///     (une bande qui pend d'une table rampe sur l'arête, le revers et la couette ne s'arrêtent pas).
				///     Vrai = la profondeur est la poussée normale CUMULÉE de la particule sur le sous-pas (Coulomb sur
				///     les deux cumuls). Faux = le passage seul (mutation, jamais en production).
				bool frictionSubstepDepth = true;
				/// @brief (4) (04/12/2026, 09:55) LE CINÉTIQUE AU PASSAGE (avec frictionSubstepDepth). Le frottement
				///        s'applique
				///     à chaque itération sur le glissement depuis le début du sous-pas ; réduire ce glissement de mu
				///     fois la poussée CUMULÉE à chaque itération compte la poussée du premier passage autant de fois
				///     qu'il y a d'itérations (un frottement cinétique plus fort que le statique). Mesuré : la couette
				///     du lit réel tremblait SUR LE DESSUS PLAT du matelas (vmax 0,085 m/s à 5 s, cuits/v6) avec le
				///     cumul, pas avec le passage seul (0,033, le bord qui pend). Vrai = le seuil statique sur la
				///     poussée cumulée, la réduction cinétique sur la poussée du passage (la somme des réductions vaut
				///     mu fois le cumul). Faux = le cumul pour les deux (le 04/12 de 08:22 à 09:55).
				bool frictionKineticPass = false;
				// LA CONVERGENCE DES CONTRAINTES RAIDES (25/12/2026). Mesuré sur les vêtements
				// (test_garment, NK_TISSU_DIAG) : aucune particule rapide n'est au contact ; l'étirement des h4 est
				// statique (la charge ne remonte pas jusqu'aux épingles en 4 itérations), et la vitesse qui reste est
				// une vibration hors contact, nourrie à chaque sous-pas par le reste des contraintes non convergées.
				// Sept réglages, éteints par défaut (Step au bit près). Les vêtements
				// (NkGarmentParams::stiffConvergence) prennent (2) sens 1, (4), (5), (6) et bendDamping 1 à 128 x 1 ;
				// les autres sont gardés avec leur mesure (journaux de mesure du 25/12/2026, banc test_garment) : (1)
				// stretchRelaxation : sur-relaxation (SOR) des distances RAIDES (structure, cisaillement de
				//     compliance nulle) : la correction de Gauss-Seidel multipliée par ce facteur ; 1 = rien.
				//     Mesuré : 1,5 instable (robe 36 %), 1,2 pire (robe 5,1 %) : écarté pour les vêtements.
				float32 stretchRelaxation = 1.f; ///< Sur-relaxation des distances raides (1 : rien).
				/// @brief (2) pinOrderedSolve : les contraintes résolues par distance croissante aux épingles (anneaux
				///        de
				///     BuildPinRings), la charge part des épingles vers les bords en un balayage ; pinOrderWeight
				///     (0..1) multiplie la masse inverse de l'extrémité la plus proche des épingles (1 = rien,
				///     0 = la propagation de choc de Guendelman et al. 2003).
				bool pinOrderedSolve = false;
				/// @brief Part de masse inverse gardée à l'extrémité proche des épingles (1 : rien).
				float32 pinOrderWeight = 1.f;
				/// @brief pinOrderDirection : 0 = des épingles vers les bords (le mouvement des épingles descend en un
				///     balayage), 1 = des bords vers les épingles (la charge remonte en un balayage), 2 = alterné à
				///     chaque itération (Gauss-Seidel symétrique : les deux). Mesuré (robe) : 0 -> 4,26 %, 1 -> 2,39,
				///     2 -> 3,96 (base 4,01) ; pinOrderWeight 0,5 : robe 1,57 mais cape (h7) 15 %, 0 explose : écarté.
				uint32 pinOrderDirection = 0;
				// (3) preStabilize : balayages des distances raides AVANT la prédiction de chaque sous-pas (le reste
				//     du sous-pas précédent corrigé sur la position ET le départ : il ne devient pas une vitesse ;
				//     Macklin et al. 2014 §4.4, la pré-stabilisation, ici pour les distances) ; 0 = rien.
				//     Mesuré : empêche l'explosion d'une itération unique (robe 128 x 1 : 199 % -> 3,1 %) mais laisse
				//     une vitesse FANTÔME (particule immobile à 0,2 m/s : la pré-stabilisation et la résolution
				//     complète n'ont pas le même point fixe) : écarté pour les vêtements.
				uint32 preStabilize = 0; ///< Nombre de passes de pré-stabilisation (0 : aucune).
				/// @brief (4) velocityProjection : balayages de Gauss-Seidel EN VITESSE sur les distances raides, après
				///     v = (x - départ) / h : la vitesse relative le long de chaque arête raide est annulée (une arête
				///     inextensible a dC/dt = 0 ; Goldenthal et al. 2007, la projection des vitesses ; Müller et al.
				///     2007 §3.5). Le reste des contraintes non convergées, corrigé en position, ne devient plus une
				///     vitesse d'allongement ; le mouvement sans allongement (flexion, corps rigide) est gardé ; 0 =
				///     rien.
				uint32 velocityProjection = 0;
				/// @brief (5) bendStretchLimit : chaque paire de flexion (a, b) de milieu structurel m reçoit aussi une
				///        borne
				///     RAIDE et unilatérale |x_a - x_b| <= l0(a, m) + l0(m, b) (l'inégalité triangulaire : toute pose
				///     sans allongement la respecte, elle ne contredit jamais la solution inextensible). Active
				///     seulement quand a, m, b sont presque alignés ET tirés : une contrainte raide de portée double,
				///     la charge traverse deux arêtes par correction (Provot 1995, la limite d'allongement) ; faux =
				///     rien.
				bool bendStretchLimit = false;
				/// @brief (6) pinRingSweeps : balayages SUPPLÉMENTAIRES, à chaque itération, des seules distances
				///        raides à
				///     pinRingDepth anneaux ou moins d'une épingle (des bords vers les épingles) : la charge de tout le
				///     tissu passe par là (DIAG : l'étirement de la robe est aux anneaux 1 à 6), ces quelques arêtes
				///     convergent sans payer le tissu entier. Gauss-Seidel sur un sous-ensemble : même solution,
				///     convergence plus rapide là où elle manque ; 0 = rien. Mesuré : à 128 x 1 sans ces balayages la
				///     robe explose (72 %) ; avec 3, 4 ou 6, verte (0,91 / 0,71 / 0,58 %).
				uint32 pinRingSweeps = 0;
				uint32 pinRingDepth = 6; ///< Profondeur des anneaux balayés autour des épingles.
				/// @brief (7) longRangeAttachment : les attaches longues (Kim, Tsai et Müller 2012, « Long Range
				///        Attachments
				/// »).
				///     Chaque particule libre ne peut s'éloigner de l'épingle la plus proche (en chemin dans le tissu)
				///     de plus que la longueur de repos de ce chemin, fois longRangeScale : une contrainte UNILATÉRALE,
				///     raide, qui porte le poids du tissu jusqu'à l'épingle en une seule projection (la chaîne de
				///     Gauss-Seidel ne le transporte que d'une arête par correction). Inactive quand le tissu fait un
				///     détour (plis, corps) : le chemin droit est alors plus court que la borne. Le chemin est calculé
				///     sur les distances raides (structure et cisaillement de compliance nulle), refait avec les
				///     anneaux. faux = rien (au bit près). Mesuré : n'aide pas les vêtements (robe 5,47 %, base 4,01) :
				///     le chemin droit épingle-ourlet traverse le corps, la borne ne s'active pas là où le tissu
				///     s'étire.
				bool longRangeAttachment = false;
				float32 longRangeScale = 1.f; ///< Facteur de la longueur des attaches à longue portée.
				/// @brief LA PRESSION (03/12/2026) : oreillers, coussins. Une contrainte de VOLUME XPBD
				/// sur les triangles EXPLICITES (SetTriangles / AddTriangle : un maillage FERMÉ, orienté vers
				/// l'extérieur) : C = V - volumeTarget, gradient de V en x_a = (1/6) (x_b - c) x (x_c - c)
				/// sommé sur ses triangles (Müller et al. 2007 §4.5, « cloth balloons »). volumeTarget <= 0 :
				/// pas de contrainte, zéro coût. volumeCompliance (m^5/N) = dV / dp : 0 = incompressible (un
				/// ballon d'eau) ; plus grand = le garnissage cède sous la charge (l'oreiller s'affaisse).
				float32 volumeTarget = 0.f;
				float32 volumeCompliance = 0.f; ///< Compliance de la contrainte de volume (0 : incompressible).
				/// @brief LA TRACE (04/12/2026) : un instrument, éteint par défaut (nullptr). Quand il est
				/// branché, Step écrit pour UNE particule (trace->particle), à chaque sous-pas, ce que chaque phase
				/// lui a fait (NkClothTrace, plus bas). Aucune influence sur la simulation : il ne fait que lire.
				NkClothTrace *trace = nullptr;
		};

		// (04/12/2026) LA TRACE d'une particule, phase par phase : le déplacement que chaque phase
		// lui donne sur un sous-pas (sommé sur les itérations), et ce que le contact sans injection fait à sa
		// position de départ. Un anneau des 64 derniers sous-pas. Mesuré pour trouver d'où vient l'énergie d'un
		// tissu sur une arête vive (banc test_cloth_contact.cpp, NK_TISSU_DIAG=3).
		/**
		 * @brief Ce qu'un sous-pas fait à la particule tracée, phase par phase : positions de début, après la
		 *        prédiction et de fin, déplacements dus aux distances, au volume, à l'auto-collision et aux formes,
		 *        vitesse de fin, et les quatre premiers passages du contact avec le corps.
		 * @ingroup PhysicsModule
		 */
		struct NkClothTraceSub {
				NkVec3f start;			  ///< position au début du sous-pas
				NkVec3f predicted;		  ///< après la prédiction (gravité, vitesse)
				NkVec3f dist;			  ///< déplacement par les distances (toutes les itérations)
				NkVec3f volume;			  ///< par la pression
				NkVec3f self;			  ///< par l'auto-collision
				NkVec3f col;			  ///< par les colliders (poussées et frottement)
				NkVec3f prevShift;		  ///< déplacement de la position de départ (contact sans injection)
				NkVec3f end;			  ///< position de fin
				NkVec3f vel;			  ///< vitesse de fin
				uint32 contactPasses = 0; ///< passages des colliders où la particule était en contact
				/// @brief le contact du CORPS (champ ou maillage exact), passage par passage (les 4 premiers) : la
				///        position
				/// avant la poussée, la distance signée lue, la normale, la poussée, la part rendue au départ
				uint32 bodyPasses = 0;
				NkVec3f bodyX[4]; ///< Position avant la poussée, passage par passage.
				NkVec3f bodyN[4]; ///< Normale, passage par passage.
				float32 bodyD[4] = {0.f, 0.f, 0.f, 0.f}; ///< Distance signée lue.
				float32 bodyPush[4] = {0.f, 0.f, 0.f, 0.f}; ///< Poussée appliquée.
				float32 bodyExcess[4] = {0.f, 0.f, 0.f, 0.f}; ///< Part rendue au départ.
		};

		/**
		 * @brief Trace d'une particule du tissu : anneau des 64 derniers sous-pas (NkClothTraceSub), écrit par Step
		 *        quand params.trace pointe dessus. Un instrument : il ne change rien à la simulation.
		 * @ingroup PhysicsModule
		 */
		struct NkClothTrace {
				uint32 particle = 0xFFFFFFFFu; ///< Particule suivie (0xFFFFFFFF : aucune).
				uint32 count = 0; ///< sous-pas écrits depuis le branchement (l'anneau garde les 64 derniers)
				NkClothTraceSub ring[64]; ///< Anneau des derniers sous-pas enregistrés.
		};

		// Profil du dernier pas, par phase (ms), si params.clock est fourni.
		/**
		 * @brief Durées du dernier pas par phase, en millisecondes ; remplies seulement si params.clock est fourni.
		 * @ingroup PhysicsModule
		 */
		struct NkClothProfile {
				/// @brief Temps par étape : prédiction, structure, cisaillement, flexion, collisionneurs.
				float64 predict = 0, structural = 0, shear = 0, bend = 0, colliders = 0;
				/// @brief Temps : auto-collision (construction et résolution), vitesses, mesures, total.
				float64 selfBuild = 0, selfSolve = 0, velocities = 0, measure = 0, total = 0;
		};

		// Ce que le dernier pas a mesuré : les témoins lisent ici.
		/**
		 * @brief Ce que le dernier pas a mesuré : comptes de particules et de contraintes, masse, étirements, vitesses
		 *        et énergies, pénétrations, contacts et paires de l'auto-collision, formes ignorées ou élaguées, erreur
		 *        des épingles, mouillage, volume et pression, et ce que le contact a réellement fait. Les témoins
		 *        lisent ici.
		 * @ingroup PhysicsModule
		 */
		struct NkClothStats {
				uint32 particles = 0, pinned = 0; ///< Nombre de particules et de particules épinglées.
				/// @brief Nombre de contraintes, au total et par famille.
				uint32 constraints = 0, structural = 0, shear = 0, bend = 0;
				float32 mass = 0.f;		   ///< somme des masses (épinglées comprises)
				float32 maxStretch = 0.f;  ///< max |l - l0| / l0 sur les arêtes STRUCTURELLES
				uint32 maxStretchEdge = 0; ///< indice de cette contrainte (Constraint())
				/// @brief Nombre d'arêtes dégénérées.
				uint32 degenerateEdges =
					0; // structurelles de repos < épaisseur : hors statistique, comptées (géométrie effondrée)
				float32 meanStretch = 0.f;	   ///< moyenne de |l - l0| / l0 (structurelles)
				float32 maxSpeed = 0.f;		   ///< m/s
				float32 kineticEnergy = 0.f;   ///< J
				float32 potentialEnergy = 0.f; ///< J, m g·(-x) (référence : origine)
				float32 maxPenetration = 0.f;  ///< m : max(0, -(distance signée au collider)) des CENTRES
				float32 minSelfDistance = 0.f; ///< m : plus petite distance entre particules non voisines de la liste de
											   // paires (plancher = rayon de recherche)
				uint32 contacts = 0, selfContacts = 0; ///< projections faites au dernier sous-pas
				uint32 selfPairs = 0, selfBuilds = 0;  ///< paires candidates ; constructions de la liste dans le pas
				uint32 collidersIgnored = 0;		   ///< formes d'un type non traité (dites, pas simulées)
				uint32 collidersCulled = 0;			   ///< formes sautées par l'élagage au dernier sous-pas
				uint32 sdfContacts = 0; ///< projections faites par le champ de distance au dernier sous-pas
				/// @brief (04/12/2026) le TÉMOIN du frottement hybride (params.frictionKineticPass) : le nombre de
				/// glissements jugés en cinétique sur la poussée du passage, sur TOUT le pas (tous sous-pas). 0 si le
				/// mode n'est pas celui de ce tissu : il dit ce que le solveur a FAIT, pas ce que le réglage demandait
				uint32 frictionKineticPassUses = 0;
				float32 contactRate = 0.f; ///< fraction LISSÉE des particules libres en contact (rythme adaptatif)
				uint32 freeParticles = 0;  ///< particules non épinglées (la population que les taux mesurent)
				bool collidersEveryIterationUsed = true; ///< ce que le pas a VRAIMENT fait
				/// @brief m : max(0, thickness - distance signée) après le pas, sur les particules LIBRES
				/// seulement. ⚠️ Une particule ÉPINGLÉE suit un os : elle est sous la peau par
				/// construction (une épaule, une taille, un cou), et la compter faisait lire comme un
				/// défaut du solveur ce qui est la définition d'une épingle -- mesuré le 05/09 : les
				/// « 9 à 13 particules de foulard en permanence sous la peau » étaient ses 29 épingles.
				float32 maxSdfPenetration = 0.f;
				float32 maxPinError = 0.f; ///< m : max |x - cible| des particules épinglées à cible (0 attendu)
				uint32 pinTargets = 0;	   ///< particules épinglées qui ont une cible
				uint32 substeps = 0, iterations = 0; ///< Sous-pas et itérations du dernier pas.
				float32 dt = 0.f; ///< Durée du dernier pas.
				/// @brief Mouillage (2026-09-06) : moyenne du canal sur les particules, masse SÈCHE
				/// totale, et facteur appliqué aux compliances. `mass` (au-dessus) reste la
				/// masse RÉELLE du pas -- c'est elle qui monte quand la nappe est mouillée.
				float32 wetMean = 0.f;
				float32 dryMass = 0.f; ///< Masse à sec.
				float32 complianceScale = 1.f; ///< Facteur appliqué aux compliances.
				/// @brief La pression (03/12/2026) : volume enfermé par les triangles explicites à la fin du pas (m³,
				/// 0 sans triangles), et la pression de la contrainte au dernier sous-pas (Pa, -lambda / h²).
				float32 volume = 0.f;
				float32 pressure = 0.f; ///< Pression de la contrainte de volume.
				/// @brief Le contact (03/12/2026) : vitesse que le dernier sous-pas n'a PAS injectée (somme des parts
				///        de
				/// poussée rendues à la position de départ, en m ; 0 avec la mutation contactNoInjection = faux).
				float32 contactNotInjected = 0.f;
				/// @brief (04/12/2026) contactNoInjectionVelocity, au dernier sous-pas : le nombre de vitesses
				/// normales ramenées à 0 (contacts aux colliders + paires de l'auto-collision) et la plus grande
				/// vitesse normale ainsi ôtée (m/s). 0 et 0 avec la mutation contactNoInjectionVelocity = faux.
				uint32 contactVelocityClamped = 0;
				float32 contactVelocityClampedMax = 0.f; ///< Plus grande vitesse bridée au contact.
		};

		/**
		 * @brief Tissu simulé en dynamique par positions (XPBD) sur le processeur : particules reliées par des
		 *        contraintes de distance (structure, cisaillement, flexion), sous-pas, épingles à cible, collisions
		 *        avec des formes et avec le corps (champ de distance ou distance exacte), auto-collision, vent et
		 *        mouillage facultatifs.
		 * @ingroup PhysicsModule
		 */
		class NkCloth {
			public:
				NkClothParams params; ///< Réglages de la simulation.
				/// @brief Formes de collision.
				NkVector<collision::NkShape>
					colliders; // formes MONDE : NK_ShapeType_Sphere, NK_ShapeType_Capsule_3D, NK_ShapeType_Plane_3D,
							   /// @brief NK_ShapeType_Box_3D (alignée) -- pose de FIN de pas
				/// Pose de DÉBUT de pas des mêmes formes (même ordre, même taille), copiée depuis `colliders`
				/// à la fin de chaque Step. Vide ou de taille différente = colliders immobiles sur le pas.
				NkVector<collision::NkShape> collidersPrev;
				/// @brief Champ de forces externe, ou nul.
				const math::NkIForceField *forceField =
					nullptr; // vent : contrat NkIForceField, force en N par particule
				// ── LE TISSU MOUILLÉ (2026-09-06, §6.6 palier 3) ────────────────────────
				/// @brief Carte de mouillage en espace UV de la GRILLE : la particule (i, j) lit
				/// (u, v) = (i / (nx - 1), j / (ny - 1)). Une nappe construite par
				/// BuildGrid a donc son UV gratuitement -- c'est l'argument qui a fait
				/// choisir l'espace UV plutôt qu'une grille monde (NkWetnessMap.h).
				/// Nul = tissu sec, comportement d'avant, zéro coût.
				/// CE QUE LA CARTE PILOTE, et c'est tout :
				///   * la MASSE : m_i = m_sec_i x (1 + saturatedMassGain x w_i). L'eau que
				///     le tissu retient est une masse ajoutée, pas une force.
				///   * la COMPLIANCE : les trois compliances XPBD sont multipliées par
				///     (1 + (saturatedComplianceGain - 1) x w_moyen). ⚠️ GLOBAL, pas par
				///     contrainte : un scalaire par pas, aucune colonne de plus. Le
				///     mouillage par zone (un ourlet trempé, un col sec) demanderait une
				///     compliance par contrainte -- NOMMÉ, pas fait.
				/// Ce qui n'est PAS fait et qui se voit à l'œil : le tissu mouillé COLLE
				/// (adhérence au corps) et amortit plus. Nommé, pas fait.
				const math::NkWetnessMap *wetness = nullptr;
				/// @brief Champ de distance du corps à la pose de FIN de pas (l'appelant le reconstruit).
				/// Nul = collisions par les capsules seules, comme avant.
				const NkBodySDF *bodySDF = nullptr;
				/// @brief Champ à la pose de DÉBUT de pas. Quand les deux sont là, chaque sous-pas lit la
				/// distance et le gradient INTERPOLÉS à sa fraction -- exactement ce que les capsules
				/// font depuis le lot 1. Mesuré au lot 2 : avec un seul champ, figé pendant les 32
				/// sous-pas pendant que le corps avance, il restait 1,7 mm (cape), 6,7 mm (foulard) et
				/// 26,7 mm (jupe) de pénétration résiduelle -- ce n'était pas une affaire de résolution.
				const NkBodySDF *bodySDFPrev = nullptr;
				/// @brief LA DISTANCE EXACTE, par particule (NkBodyProximity) : quand elle est là, elle passe
				/// AVANT les champs -- aucune cellule, aucune isosurface qui « respire ». Poses de fin
				/// et de début, interpolées comme tout le reste.
				const NkBodyProximity *bodyProx = nullptr;
				const NkBodyProximity *bodyProxPrev = nullptr; ///< La distance exacte au début du pas, ou nul.

				// ── Construction ─────────────────────────────────────────────
				/**
				 * @brief Vide le tissu : particules, contraintes, triangles et grille.
				 */
				void Clear();
				// Nappe nx x ny de particules ; particule (i, j) en origin + i du + j dv.
				// |du|, |dv| = espacement (les vecteurs portent la taille). Masse totale
				// répartie uniformément. Contraintes : structurelles (arêtes), cisaillement
				// (deux diagonales par quad), flexion (sommets à deux arêtes d'écart en i et
				// en j). Longueurs de repos = distances de cette construction.
				/**
				 * @brief Remplace le tissu par une nappe de nx × ny particules : la particule (i, j) est en origin + i
				 *        du + j dv, la masse totale est répartie uniformément, et les contraintes structurelles, de
				 *        cisaillement et de flexion prennent leurs longueurs de repos sur cette construction. Une nappe
				 *        de moins de 2 × 2 laisse le tissu vide.
				 * @param nx Nombre de particules selon du (2 au moins).
				 * @param ny Nombre de particules selon dv (2 au moins).
				 * @param origin Position de la particule (0, 0), en repère monde.
				 * @param du Pas entre deux colonnes (sa longueur est l'espacement).
				 * @param dv Pas entre deux rangées (sa longueur est l'espacement).
				 * @param totalMass Masse totale de la nappe, en kilogrammes.
				 */
				void BuildGrid(uint32 nx, uint32 ny, const NkVec3f &origin, const NkVec3f &du, const NkVec3f &dv,
							   float32 totalMass);
				// PANNEAU ajouté à un tissu existant (vêtements : plusieurs pièces dans UN tissu, cousues
				// par AddDistance entre leurs bords). Même construction que BuildGrid (structurelles,
				// cisaillement, flexion) mais sans Clear ; `wrapU` referme la grille en i (cylindre : jupe,
				// manche, tube). Les triangles du panneau sont ajoutés à la liste explicite (SetTriangles),
				// donc Triangles() / ComputeNormals() les voient. Rend l'indice de la première particule ;
				// la particule (i, j) du panneau est first + j * nx + i.
				/**
				 * @brief Ajoute un panneau en grille à un tissu existant, sans Clear : mêmes contraintes que BuildGrid,
				 *        triangles ajoutés à la liste explicite. La particule (i, j) du panneau est first + j × nx + i.
				 *        Le tissu n'a plus alors de grille unique (GridWidth et GridHeight valent 0).
				 * @param nx Nombre de particules selon du (2 au moins, sinon rien n'est ajouté).
				 * @param ny Nombre de particules selon dv (2 au moins, sinon rien n'est ajouté).
				 * @param origin Position de la particule (0, 0) du panneau, en repère monde.
				 * @param du Pas entre deux colonnes.
				 * @param dv Pas entre deux rangées.
				 * @param totalMass Masse totale du panneau, en kilogrammes.
				 * @param wrapU true pour refermer la grille en i (un tube : jupe, manche).
				 * @return L'indice de la première particule du panneau.
				 */
				uint32 AppendGrid(uint32 nx, uint32 ny, const NkVec3f &origin, const NkVec3f &du, const NkVec3f &dv,
								  float32 totalMass, bool wrapU = false);
				// Panneau dont chaque particule a SA position (anneau de rayon variable, plis) :
				// particule (i, j) = rows[j * nx + i]. Contraintes et triangles comme AppendGrid.
				/**
				 * @brief Ajoute un panneau dont chaque particule a sa propre position (anneau de rayon variable, plis)
				 *        ; contraintes et triangles comme AppendGrid.
				 * @param nx Nombre de particules par rangée (2 au moins, sinon rien n'est ajouté).
				 * @param ny Nombre de rangées (2 au moins, sinon rien n'est ajouté).
				 * @param rows Positions, nx × ny, la particule (i, j) étant rows[j × nx + i].
				 * @param totalMass Masse totale du panneau, en kilogrammes.
				 * @param wrapU true pour refermer la grille en i.
				 * @return L'indice de la première particule du panneau.
				 */
				uint32 AppendPanel(uint32 nx, uint32 ny, const NkVec3f *rows, float32 totalMass, bool wrapU = false);
				// Panneau À TROUS : mask[j * nx + i] = 0 -> pas de particule (emmanchure, encolure) ;
				// une contrainte ou un triangle n'existe que si toutes ses particules existent.
				// `indexOf` (optionnel, nx * ny entrées) reçoit l'indice de chaque case ou -1.
				// La masse totale est celle des particules PRÉSENTES.
				/**
				 * @brief Ajoute un panneau à trous : une case de masque nulle n'a pas de particule, et une contrainte
				 *        ou un triangle n'existe que si toutes ses particules existent. La masse totale est répartie
				 *        sur les particules présentes.
				 * @param nx Nombre de cases par rangée.
				 * @param ny Nombre de rangées.
				 * @param rows Positions, nx × ny.
				 * @param mask Masque, nx × ny : 0 pour une case vide.
				 * @param totalMass Masse totale des particules présentes, en kilogrammes.
				 * @param wrapU true pour refermer la grille en i.
				 * @param indexOf Si non nul, reçoit nx × ny entrées : l'indice de la particule de chaque case, ou -1.
				 * @return L'indice de la première particule ajoutée.
				 */
				uint32 AppendPanelMasked(uint32 nx, uint32 ny, const NkVec3f *rows, const uint8 *mask,
										 float32 totalMass, bool wrapU, NkVector<int32> *indexOf = nullptr);
				/**
				 * @brief Ajoute une particule libre, sans contrainte.
				 * @param p Position, en repère monde.
				 * @param mass Masse en kilogrammes ; 0 ou moins donne une particule fixe (masse inverse nulle).
				 * @return L'indice de la particule.
				 */
				uint32 AddParticle(const NkVec3f &p, float32 mass);

				/**
				 * @brief Sorte d'une contrainte de distance : NK_Cloth_Structural (arête), NK_Cloth_Shear (diagonale),
				 *        NK_Cloth_Bend (flexion) ; chacune a sa compliance.
				 */
				enum Kind : uint8 { NK_Cloth_Structural = 0, NK_Cloth_Shear = 1, NK_Cloth_Bend = 2 };

				// Longueur de repos = distance courante entre a et b.
				/**
				 * @brief Ajoute une contrainte de distance entre deux particules ; sa longueur de repos est leur
				 *        distance courante. Ignorée si un indice est hors bornes ou si a vaut b.
				 * @param a Première particule.
				 * @param b Seconde particule.
				 * @param kind Sorte de contrainte (choisit la compliance).
				 */
				void AddDistance(uint32 a, uint32 b, Kind kind);
				/**
				 * @brief Épingle ou libère une particule : épinglée, sa masse inverse est nulle et sa vitesse remise à
				 *        zéro. Ignoré hors bornes.
				 * @param i Indice de la particule.
				 * @param pinned true pour épingler, false pour libérer.
				 */
				void Pin(uint32 i, bool pinned = true);
				// Déplace une particule SANS toucher aux longueurs de repos (pli, pose).
				/**
				 * @brief Déplace une particule sans toucher aux longueurs de repos (pli, pose) : position, position
				 *        précédente et cible d'épingle prennent p, la vitesse revient à zéro. Ignoré hors bornes.
				 * @param i Indice de la particule.
				 * @param p Nouvelle position, en repère monde.
				 */
				void SetPosition(uint32 i, const NkVec3f &p);
				// CIBLE d'une particule épinglée pour le prochain pas (en-tête : elle y va linéairement
				// sur les sous-pas, avec la vitesse correspondante). Épingle la particule si besoin.
				/**
				 * @brief Donne une cible pour le prochain pas à une particule, en l'épinglant si besoin ; elle y va
				 *        linéairement au fil des sous-pas, avec la vitesse correspondante. Ignoré hors bornes.
				 * @param i Indice de la particule.
				 * @param target Cible, en repère monde.
				 */
				void SetPinTarget(uint32 i, const NkVec3f &target);
				/**
				 * @brief Retire la cible d'une particule ; elle reste épinglée là où elle est.
				 * @param i Indice de la particule.
				 */
				void ClearPinTarget(uint32 i);
				// Triangles EXPLICITES (trois indices par triangle) : quand la liste est non vide,
				// Triangles() et ComputeNormals() l'utilisent à la place de la grille.
				/**
				 * @brief Remplace la liste explicite de triangles ; quand elle n'est pas vide, Triangles et
				 *        ComputeNormals l'utilisent à la place de la grille. Un triangle dont un indice est hors bornes
				 *        est sauté.
				 * @param indices Indices, trois par triangle.
				 * @param count Nombre d'indices (et non de triangles).
				 */
				void SetTriangles(const uint32 *indices, uint32 count);
				/**
				 * @brief Ajoute un triangle à la liste explicite ; ignoré si un indice est hors bornes.
				 * @param a Premier sommet.
				 * @param b Deuxième sommet.
				 * @param c Troisième sommet.
				 */
				void AddTriangle(uint32 a, uint32 b, uint32 c);
				// Ajoute les formes MONDE des corps de `world` dont la couche croise `layerMask`
				// (les os d'un ragdoll : passer son `group`). Types non traités comptés.
				/**
				 * @brief Ajoute aux formes de collision la forme monde de chaque corps du monde dont la couche croise
				 *        layerMask (les os d'un ragdoll : passer son group).
				 * @param world Monde dont on lit les corps.
				 * @param layerMask Masque des couches retenues (toutes par défaut).
				 */
				void AddCollidersFromWorld(const NkPhysicsWorld &world, uint32 layerMask = 0xFFFFFFFFu);

				// ── Simulation ───────────────────────────────────────────────
				/**
				 * @brief Avance le tissu d'un pas, découpé en params.substeps sous-pas : prédiction, itérations sur les
				 *        contraintes, collisions, vitesses ; puis mesure les statistiques. Les formes de collision sont
				 *        interpolées entre collidersPrev et colliders, et copiées dans collidersPrev à la fin. Ne fait
				 *        rien sans particule ou si dt n'est pas positif.
				 * @param dt Durée du pas, en secondes.
				 * @param time Temps au début du pas, en secondes, transmis au champ de force (le vent) à chaque
				 *             sous-pas.
				 */
				void Step(float32 dt, float32 time = 0.f);

				/**
				 * @brief Mesures du dernier pas.
				 * @return Les mesures, en lecture seule.
				 */
				const NkClothStats &Stats() const noexcept {
					return mStats;
				}

				/**
				 * @brief Durées par phase du dernier pas.
				 * @return Le profil, en lecture seule (à zéro sans params.clock).
				 */
				const NkClothProfile &Profile() const noexcept {
					return mProfile;
				}

				// ── Lecture ──────────────────────────────────────────────────
				/**
				 * @brief Nombre de particules.
				 * @return Ce nombre.
				 */
				uint32 ParticleCount() const noexcept {
					return (uint32)mPos.Size();
				}

				/**
				 * @brief Positions des particules.
				 * @return Pointeur sur ParticleCount() positions, valable jusqu'à la prochaine modification du tissu.
				 */
				const NkVec3f *Positions() const noexcept {
					return mPos.Data();
				}

				/**
				 * @brief Vitesses des particules.
				 * @return Pointeur sur ParticleCount() vitesses, valable jusqu'à la prochaine modification du tissu.
				 */
				const NkVec3f *Velocities() const noexcept {
					return mVel.Data();
				}

				/**
				 * @brief Masses des particules (mouillage compris).
				 * @return Pointeur sur ParticleCount() masses, en kilogrammes.
				 */
				const float32 *Masses() const noexcept {
					return mMass.Data();
				}

				// Boîte englobante des particules (positions courantes) ; faux si vide.
				/**
				 * @brief Boîte englobante des positions courantes.
				 * @param outMin Reçoit le coin minimal.
				 * @param outMax Reçoit le coin maximal.
				 * @return false si le tissu n'a pas de particule ; true sinon.
				 */
				bool Bounds(NkVec3f &outMin, NkVec3f &outMax) const noexcept;

				/**
				 * @brief Masses inverses des particules (0 pour une particule épinglée).
				 * @return Pointeur sur ParticleCount() masses inverses.
				 */
				const float32 *InvMasses() const noexcept {
					return mInvMass.Data();
				}

				/**
				 * @brief Nombre de contraintes de distance.
				 * @return Ce nombre.
				 */
				uint32 ConstraintCount() const noexcept {
					return (uint32)mCA.Size();
				}

				// Lecture d'une contrainte : extrémités et longueur de repos (faux si hors bornes).
				/**
				 * @brief Lit une contrainte : ses extrémités et sa longueur de repos.
				 * @param c Indice de la contrainte.
				 * @param a Reçoit la première particule.
				 * @param b Reçoit la seconde particule.
				 * @param rest Reçoit la longueur de repos, en mètres.
				 * @return false si c est hors bornes (rien n'est écrit) ; true sinon.
				 */
				bool Constraint(uint32 c, uint32 &a, uint32 &b, float32 &rest) const noexcept {
					if (c >= (uint32)mCA.Size())
						return false;
					a = mCA[c];
					b = mCB[c];
					rest = mRest[c];
					return true;
				}

				/**
				 * @brief Largeur de la grille construite par BuildGrid.
				 * @return Le nombre de particules selon du ; 0 si le tissu n'est pas une grille unique.
				 */
				uint32 GridWidth() const noexcept {
					return mGridW;
				}

				/**
				 * @brief Hauteur de la grille construite par BuildGrid.
				 * @return Le nombre de particules selon dv ; 0 si le tissu n'est pas une grille unique.
				 */
				uint32 GridHeight() const noexcept {
					return mGridH;
				}

				/**
				 * @brief Indice de la particule (i, j) de la grille.
				 * @param i Colonne, inférieure à GridWidth().
				 * @param j Rangée, inférieure à GridHeight().
				 * @return j × GridWidth() + i (aucun contrôle).
				 */
				uint32 GridIndex(uint32 i, uint32 j) const noexcept {
					return j * mGridW + i;
				}

				// Triangles de la nappe (deux par quad), pour le dessin ou les normales.
				/**
				 * @brief Triangles du tissu, pour le dessin ou les normales : la liste explicite si elle existe, sinon
				 *        deux triangles par case de la grille.
				 * @param outIndices Vidée, puis remplie de trois indices par triangle.
				 */
				void Triangles(NkVector<uint32> &outIndices) const;
				// Normales par particule (moyenne des triangles adjacents, unitaires).
				/**
				 * @brief Normales par particule : moyenne des normales des triangles adjacents, normalisée.
				 * @param outNormals Redimensionnée à ParticleCount() et remplie.
				 */
				void ComputeNormals(NkVector<NkVec3f> &outNormals) const;

			private:
				// alpha = fraction du pas atteinte à la fin de ce sous-pas (épingles à cible)
				void Predict(float32 h, float32 time, float32 alpha, float32 invDt);
				void SolveDistances(float32 h, uint32 c0, uint32 c1); // contraintes [c0, c1)
				// Formes du sous-pas (interpolées) et vitesse de leurs deux points p0 / p1 (m/s) ; h pour
				// convertir la vitesse en déplacement du sous-pas dans le frottement.
				void SolveColliders(const collision::NkShape *S, uint32 nk, const NkVec3f *V0, const NkVec3f *V1,
									float32 h, float32 alpha);
				// distance et normale du corps à la fraction `alpha` du pas (interpolation des deux champs)
				bool SampleBody(const NkVec3f &p, float32 alpha, float32 &outDist, NkVec3f &outNormal) const;
				void PrepareColliderStep(float32 alpha, float32 invDt); // remplit mColStep / mColV0 / mColV1 / mColSkip
				void SolveSelf();
				// la contrainte de volume (params.volumeTarget > 0), une passe XPBD ; lambda dans mVolLambda
				void SolveVolume(float32 h);
				// volume enfermé par mTri (m³), relatif au centre des particules (précision du float32)
				float32 EnclosedVolume() const;
				void UpdateVelocities(float32 h);
				void Measure(float32 dt);
				bool Adjacent(uint32 a, uint32 b) const noexcept;
				NkVector<NkVec3f> mVolGrad; // gradient du volume par particule (sous-pas courant)
				float32 mVolLambda = 0.f;	// lambda de la contrainte de volume (repart de zéro à chaque sous-pas)
				float32 mVolH = 0.f;		// le sous-pas de ce lambda (pour la pression des Stats)
				float32 mNotInjected = 0.f; // somme des parts de poussée rendues à la position de départ (sous-pas)
				NkClothTraceSub *mTraceSub = nullptr; // (04/12/2026) le sous-pas tracé en cours (Step), sinon nul

				void ApplyWetness(); // masse et compliances du pas, depuis la carte

				// colonnes (SoA)
				NkVector<NkVec3f> mPos, mPrev, mVel, mNormal;
				NkVector<float32> mInvMass, mMass;
				// La masse SÈCHE, telle que construite. `mMass` est la masse du PAS
				// (sèche + eau) ; sans cette colonne, deux pas mouillés multiplieraient
				// la masse deux fois -- c'est exactement le défaut qu'un accumulateur
				// écrit sur sa propre source produit.
				NkVector<float32> mMassDry;
				NkVector<float32> mWet; // canal lu sur la carte, par particule (0 si pas de carte)
				float32 mComplianceScale = 1.f;
				NkVector<uint8> mContact;	 // 1 si projeté contre un collider ce sous-pas
				NkVector<NkVec3f> mContactN; // normale du dernier contact
				NkVector<float32>
					mPushSum; // (04/12/2026) poussée normale cumulée sur le sous-pas (frictionSubstepDepth)
				// (04/12/2026) les contacts qui ont DÉCALÉ le départ ce sous-pas (contactNoInjectionVelocity).
				// Aux colliders, par particule : 1 si décalé, la normale et le déplacement du collider au point de
				// contact sur le sous-pas (le dernier contact décalant l'emporte). À l'auto-collision, par paire : 1 si
				// décalée, et la liste des paires décalées. Remis à zéro à chaque sous-pas (Step), lus par
				// UpdateVelocities.
				NkVector<uint8> mShiftCol;
				NkVector<NkVec3f> mShiftColN, mShiftColRel;
				NkVector<uint8> mShiftPair;
				NkVector<uint32> mShiftPairs;
				void MarkShiftCollider(uint32 i, const NkVec3f &nrm, const NkVec3f &rel) noexcept;
				void ClampShiftedVelocities(float32 h);
				// (04/12/2026) le sommet du MILIEU de chaque contrainte (indice de contrainte -> particule ;
				// 0xFFFFFFFF : pas de flexion, ou pas de milieu trouvé), pour l'amortissement de la flèche
				// (bendDamping) ; construit une fois (BuildBendMid), refait si le nombre de contraintes change
				NkVector<uint32> mBendMid;
				void BuildBendMid();
				// épingles à cible (en-tête) : cible du pas, position de départ du pas, 1 si une cible est posée
				NkVector<NkVec3f> mPinTarget, mPinStart;
				NkVector<uint8> mPinHas;
				// distance topologique (en anneaux d'arêtes) à l'épingle la plus proche, 255 = loin
				NkVector<uint8> mPinRing;
				bool mPinRingDirty = true;
				void BuildPinRings();
				// triangles explicites (SetTriangles / AppendGrid)
				NkVector<uint32> mTri;
				// colliders du sous-pas : formes interpolées, vitesses de p0 / p1, élagage
				NkVector<collision::NkShape> mColStep;
				NkVector<NkVec3f> mColV0, mColV1;
				NkVector<uint8> mColSkip;
				// ⚠️ Démarre à 1 (« tout touche »), jamais à 0 : un rythme adaptatif doit partir du
				// côté SÛR, puis se relâcher sur ce qu il mesure. Mesuré le 05/09 : parti de 0, le
				// premier pas espaçait les colliders, le col du foulard se posait de travers et gardait
				// 24,9 % d étirement pour tout le reste de la course -- contre 0,18 % en partant de 1.
				float32 mContactRate = 1.f;
				// contraintes de distance
				NkVector<uint32> mCA, mCB;
				NkVector<float32> mRest, mLambda;
				NkVector<uint8> mKind;
				// adjacence (CSR) construite depuis les contraintes : exclut les voisines de l'auto-collision
				NkVector<uint32> mAdjStart, mAdjIdx;
				bool mAdjDirty = true;
				void BuildAdjacency();
				NkSpatialHash mHash;
				// paires candidates à l'auto-collision, reconstruites quand la dérive dépasse la marge (en-tête)
				NkVector<uint32> mPairA, mPairB;
				NkVector<NkVec3f> mPairBase; // positions au moment de la dernière liste
				float32 mPairRadius = 0.f, mPairMargin = 0.f;
				void BuildSelfPairs(float32 margin);
				bool SelfPairsStale() const; // 2 max |d_i - d_moyen| >= marge
				uint32 mGridW = 0, mGridH = 0;
				NkClothStats mStats;
				NkClothProfile mProfile;
				uint32 mKindStart[4] = {0, 0, 0,
										0}; // bornes des contraintes par type (groupées : BuildGrid), pour le profil
				bool mKindsGrouped = false;
				// (25/12/2026) l'ordre de résolution par distance aux épingles (pinOrderedSolve) :
				// une permutation des contraintes, refaite quand les anneaux ou les contraintes changent
				NkVector<uint32> mPinOrder;
				bool mSolveInward = false; // le balayage en cours va des bords vers les épingles (pinOrderDirection)
				void BuildPinOrder();
				void PreStabilize(uint32 sweeps);
				void ProjectVelocities(uint32 sweeps);
				// (25/12/2026) la borne d'allongement des paires de flexion (bendStretchLimit) :
				// l0(a, m) + l0(m, b) par contrainte, 0 = pas de milieu structurel (pas de borne)
				NkVector<float32> mBendMax;
				void BuildBendMax();
				// (25/12/2026) les distances raides proches des épingles (pinRingSweeps), du plus
				// lointain anneau au plus proche ; refaite avec les anneaux
				NkVector<uint32> mNearPin;
				uint32 mNearPinDepth = 0xFFFFFFFFu;
				uint32 mNearPinCount = 0xFFFFFFFFu;
				void BuildNearPin();
				void SweepNearPin();
				// (25/12/2026) les attaches longues (longRangeAttachment) : l'épingle la plus proche
				// en chemin (0xFFFFFFFF = aucune) et la longueur de repos de ce chemin
				NkVector<uint32> mLraPin;
				NkVector<float32> mLraDist;
				void BuildLra();
				void SolveLra();
		};

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKCLOTH_H__
