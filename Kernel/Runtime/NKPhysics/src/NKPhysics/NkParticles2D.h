/**
 * @file NkParticles2D.h
 * @brief Le solveur unifié de particules 2D (corps mous, blobs, fluides, sable, cristaux, tissus, cordes), couplé
 *        dans les deux sens aux corps rigides de NkPhysicsWorld, et ce qu'il faut pour en faire un personnage de jeu.
 * @details POURQUOI UN SOLVEUR A COTE DE NkPhysicsWorld, ET PAS DEDANS
 *            NkPhysicsWorld resout des CORPS RIGIDES par impulses sequentielles. Une
 *            gelee, un blob ou de l'eau n'ont pas de pose : ce sont des NUAGES de
 *            particules tenus par des contraintes. La methode qui les traite tous d'un
 *            seul geste est la dynamique par positions (Muller et al., « Position Based
 *            Dynamics », 2006 ; Macklin et al., « Unified Particle Physics for Real-Time
 *            Applications », SIGGRAPH 2014). Tout ce qui est ICI se touche : un blob
 *            tombe dans l'eau, le sable s'amasse sur un tissu, un ballon rebondit sur un
 *            cristal. C'est precisement ce que deux solveurs separes ne savent pas faire.
 *
 *          ET POURQUOI PAS NkCloth POUR LE TISSU
 *            NkCloth est un tissu 3D haute fidelite pour VETEMENTS : champ de distance du
 *            corps, colliders animes, auto-collision par hachage. Il ne collisionne
 *            qu'avec des FORMES. Un tissu 2D qui retient de l'eau ou recoit un blob doit
 *            vivre dans le meme solveur que cette eau et ce blob. Les deux coexistent :
 *            ils ne repondent pas a la meme question.
 *
 *          LE COUPLAGE AVEC LES CORPS RIGIDES (dans les deux sens)
 *            `Step(dt, rigides)` lit les formes du NkPhysicsWorld (cercle, boite
 *            orientee, capsule, segment 2D). Chaque contact particule / forme fait deux
 *            choses :
 *              POSITION   la particule sort de la forme (contrainte d'inegalite PBD) ;
 *                         le corps, lui, n'est deplace que par SON solveur ;
 *              IMPULSION  sur la vitesse relative d'approche, impulse par impulse, la
 *                         vitesse du corps etant tenue a jour entre deux particules
 *                         (impulses sequentielles), frottement de Coulomb compris.
 *            Un tas pose sur une caisse lui transmet ainsi son poids, et un blob lance
 *            sur une caisse libre conserve la quantite de mouvement (temoin q6).
 *            Un corps statique ou cinematique n'est que repoussant.
 *            ⚠️ Appeler `Step` AVANT `NkPhysicsWorld::Step` du meme pas fixe : les
 *            impulses donnees ici sont integrees par le solveur rigide juste apres.
 *
 *          LA METHODE D'UN SOUS-PAS (N sous-pas d'une iteration : Macklin 2019)
 *            1. Predire     v += a h ; x* = x + v h           (gravite, vent, chaleur)
 *            2. Grille      une construction par sous-pas, une liste de paires relue 4 fois
 *            3. Saisie      la souris tire AVANT les contraintes
 *            4. Liens       XPBD (Macklin 2016), rupture, plasticite de Maxwell (blob)
 *            5. Pression    le ballon : contrainte d'AIRE (anneau gonfle)
 *            6. Forme       appariement de forme (Muller 2005) : la gelee
 *            7. Particules  double relaxation de densite (Clavet 2005) + collisions,
 *                           frottement de Coulomb en positions (Macklin 2014 §6.1)
 *            8. Rigides     contacts avec les corps de NkPhysicsWorld (voir plus haut)
 *           8b. Attaches    particules tenues a un point d'un rigide (2026-09-29)
 *            9. Limites     sol, murs, plafond (facultatifs)
 *           10. Vitesses    v = (x - x_prec) / h, restitution
 *           11. Viscosite   XSPH, moyenne ponderee (stable a toute viscosite <= 0,5)
 *           12. Amortisseurs le long des liens (corps mous qui ne doivent pas rebondir)
 *
 *          ET POUR LE JEU (2026-09-29, NkParticles2DGame.cpp) : poussee AJOUTEE, contacts
 *          tenus sur le PAS ENTIER (le drapeau `contact` d'une particule, lui, meurt a
 *          chaque sous-pas), evenements DEBUT / FIN (rigides, zones, autres corps mous),
 *          parties nommees, attaches, saisies par pointeur, corps relies. Les zones
 *          (corps rigides NK_BodyFlags_Trigger) se jugent une fois par pas, apres les sous-pas.
 *
 *          UNITES : le metre, la seconde, le kilogramme, comme NkPhysicsWorld. Y vers le
 *          HAUT. La raideur est une COMPLIANCE (XPBD) : elle ne depend ni du pas ni du
 *          nombre de sous-pas, et pas davantage de l'unite de longueur.
 *
 *          Zero STL. Aucune allocation par pas en regime etabli (les tampons grandissent
 *          puis restent).
 * @ingroup PhysicsModule
 * @note Le commentaire qui suit dit la méthode d'un sous-pas et l'ordre d'appel : Step AVANT NkPhysicsWorld::Step.
 *       Les fonctions du jeu sont écrites dans NkParticles2DGame.cpp.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKPHYSICS_NKPARTICLES2D_H__
#define __NKENTSEU_NKPHYSICS_NKPARTICLES2D_H__

#include "NKContainers/Sequential/NkVector.h"
#include "NKMath/NkVec.h"
#include "NKPhysics/NkPhysicsTypes.h"

namespace nkentseu {
	namespace physics {

		class NkPhysicsWorld;

		// ---------------------------------------------------------------------
		// Materiaux
		// ---------------------------------------------------------------------
		/**
		 * @brief Le matériau d'un corps de particules : il choisit les contraintes que le solveur lui applique (anneau
		 *        sous pression, grille, fluide, grains, liaisons cassables, chaîne).
		 * @ingroup PhysicsModule
		 */
		enum class NkMaterialP2D : uint8 {
			NK_MaterialP2D_Balloon = 0, ///< anneau + pression de gaz
			NK_MaterialP2D_Blob,		///< fluide visco-elastique : coule comme une gelee, se coupe, se ressoude
			NK_MaterialP2D_Jelly,		///< grille + appariement de forme mou
			NK_MaterialP2D_Water,		///< fluide peu visqueux
			NK_MaterialP2D_Honey,		///< fluide tres visqueux, sans memoire de forme
			NK_MaterialP2D_Sand,		///< granulaire : collisions + frottement fort
			NK_MaterialP2D_Atoms,		///< reseau cristallin : liaisons cassables, chaleur
			NK_MaterialP2D_Fabric,		///< grille de liens, dechirable
			NK_MaterialP2D_Rope,		///< chaine de liens (corde, pont)
			NK_MaterialP2D_Count ///< Nombre de matières.
		};

		/**
		 * @brief Nom lisible d'un matériau, en français, pour l'interface.
		 * @param m Matériau.
		 * @return Une chaîne statique jamais nulle : "Ballon", "Blob", "Gelée", "Eau", "Miel", "Sable", "Atomes",
		 *         "Tissu", "Corde", ou "?" pour toute autre valeur (NK_MaterialP2D_Count compris).
		 */
		const char *NkMaterialP2DName(NkMaterialP2D m) noexcept;
		/**
		 * @brief Dit si un matériau est traité en fluide : ses particules entrent dans la relaxation de densité, et la
		 *        gomme les efface une à une.
		 * @param m Matériau.
		 * @return Vrai pour NK_MaterialP2D_Water, NK_MaterialP2D_Honey et NK_MaterialP2D_Blob ; faux pour tous les
		 *         autres, NK_MaterialP2D_Sand compris (il est granulaire).
		 */
		bool NkIsFluidP2D(NkMaterialP2D m) noexcept;
		/**
		 * @brief Corps dont les liens forment une GRILLE nx * ny : ils ne sont jamais
		 * purges, car leur ordre sert d'index au rendu (cellules dechirees).
		 * @param m Matériau.
		 * @return Vrai pour NK_MaterialP2D_Jelly et NK_MaterialP2D_Fabric seulement.
		 */
		bool NkIsGridP2D(NkMaterialP2D m) noexcept;
		/**
		 * @brief Corps qui gagnent et perdent des liaisons en cours de route.
		 * @param m Matériau.
		 * @return Vrai pour NK_MaterialP2D_Atoms et NK_MaterialP2D_Blob seulement : Weld y refait des liaisons entre
		 *         particules du même matériau quand reglages.soudure est vrai.
		 */
		bool NkIsWeldableP2D(NkMaterialP2D m) noexcept;

		/** @brief L'index qui veut dire « aucune particule » (par exemple une particule disparue dans un remap). */
		constexpr uint32 NK_P2D_NONE = 0xFFFFFFFFu;
		/** @brief Le nombre maximal de voisins liés d'une particule (8). */
		constexpr int32 NK_P2D_MAX_NEIGHBORS = 8;

		// ---------------------------------------------------------------------
		// Donnees
		// ---------------------------------------------------------------------
		/**
		 * @brief Une particule du solveur : position, vitesse, rayon et masse, l'INDEX de son corps et ses voisins liés
		 *        par Link (au plus NK_P2D_MAX_NEIGHBORS). Une particule épinglée a invMass nulle et ne bouge plus.
		 * @ingroup PhysicsModule
		 */
		struct NkParticle2D {
				NkVec2f pos; ///< Position.
				NkVec2f prec; ///< position au debut du sous-pas
				NkVec2f vel; ///< Vitesse.
				NkVec2f rest;	///< position de repos LOCALE (appariement de forme)
				NkVec2f normal; ///< normale du dernier contact
				float32 mass = 1.f; ///< Masse.
				float32 invMass = 1.f; ///< Inverse de la masse.
				float32 radius = 0.05f; ///< Rayon.
				float32 density = 0.f; ///< Densité (fluides).
				float32 nearDensity = 0.f; ///< Densité proche (fluides).
				uint32 body = 0; ///< INDEX du corps (change a la compaction ; l'id, lui, reste)
				uint32 neighbors[NK_P2D_MAX_NEIGHBORS] = {}; ///< Indices des voisines.
				uint8 nbNeighbors = 0; ///< Nombre de voisines.
				bool pinned = false; ///< Vrai si la particule est épinglée.
				bool contact = false; ///< Vrai si elle a touché pendant le pas.
				bool grabbed = false; ///< Vrai si elle est saisie.
		};

		/**
		 * @brief Le genre d'un lien entre deux particules. Link pose toujours NK_LinkKind2D_Link ; Cut ne retire
		 *        des listes de voisins que les liens NK_LinkKind2D_Link.
		 * @ingroup PhysicsModule
		 */
		enum class NkLinkKind2D : uint8 {
			NK_LinkKind2D_Structure = 0, ///< arete de grille, maillon de corde
			NK_LinkKind2D_Shear,		 ///< diagonale de grille (plus souple)
			NK_LinkKind2D_Bending,		 ///< saut d'un voisin (raideur de pliage)
			NK_LinkKind2D_Link			 ///< liaison atomique ou ressort de blob (dynamique)
		};

		/**
		 * @brief Un lien (contrainte de distance XPBD) entre les particules d'INDEX a et b, rattaché à l'INDEX de corps
		 *        de a. Rompu, il reste dans `liens` (casse vrai) jusqu'à une purge, qui ne touche jamais aux liens
		 *        d'une grille.
		 * @ingroup PhysicsModule
		 */
		struct NkLink2D {
				uint32 a = 0; ///< Première particule.
				uint32 b = 0; ///< Seconde particule.
				uint32 body = 0; ///< Corps auquel appartient la liaison.
				float32 rest = 0.1f; ///< Longueur au repos.
				float32 initialRest = 0.1f; ///< Longueur au repos de départ.
				float32 tension = 0.f; ///< allongement relatif du dernier sous-pas (pour un rendu "Contraintes")
				NkLinkKind2D kind = NkLinkKind2D::NK_LinkKind2D_Structure; ///< Rôle de la liaison.
				bool broken = false; ///< Vrai si la liaison est rompue.
		};

		/**
		 * @brief Un corps de particules : son matériau, son id STABLE, sa plage contiguë de particules [debut, debut +
		 *        nombre) et ses paramètres, modifiables à chaud ; particleMass ne s'applique aux particules déjà
		 *        posées que par ApplyMass.
		 * @ingroup PhysicsModule
		 */
		struct NkBodyP2D {
				NkMaterialP2D mat = NkMaterialP2D::NK_MaterialP2D_Balloon; ///< Matière du corps.
				uint32 id = 0;	 ///< identifiant STABLE (l'index bouge a la compaction)
				uint64 user = 0; ///< donnee de l'appelant (une entite ECS emballee, par ex.)
				uint32 start = 0; ///< Première particule du corps.
				uint32 count = 0; ///< Nombre de particules.
				uint32 linkStart = 0; ///< grilles seulement
				uint32 linkCount = 0; ///< Nombre de liaisons.
				int32 nx = 0; ///< colonnes de la grille, ou nombre de points de l'anneau
				int32 ny = 0; ///< Nombre de rangées de la grille.
				float32 spacing = 0.1f; ///< Espacement des particules.
				float32 restArea = 0.f; ///< Aire au repos.

				// --- Parametres (editables a chaud) --------------------------
				float32 stiffness = 0.8f;	///< [0,1] 1 = rigide (convertie en compliance XPBD)
				float32 pressure = 1.f;		///< ballon : aire cible / aire de repos. 0 = creve
				float32 friction = 0.4f;	///< [0,1]
				float32 rebond = 0.2f;		///< [0,1] restitution sur les statiques et les rigides
				float32 viscosity = 0.05f;	///< fluides : lissage XSPH [0, 0.5]
				float32 cohesion = 0.1f;	///< fluides : tension de surface [0, 1.5]
				float32 plasticity = 0.f;	///< blob : 1/s, vitesse a laquelle un ressort oublie sa longueur (Maxwell)
				float32 resistance = 0.f;	///< allongement de rupture (1.3 = casse a +30 %). 0 = incassable
				float32 particleMass = 1.f; ///< kg
				float32 shapeStiffness = 0.f; ///< appariement de forme [0,1] par sous-pas. 0 = desactive
				/**
				 * @brief [0,1] amortisseur le long des liens (fraction de la vitesse relative
				 * d'etirement retiree par sous-pas). C'est ce qui empeche un blob de
				 * REBONDIR comme une balle : la viscosite XSPH lisse le cisaillement
				 * mais laisse passer le rebond d'ensemble (mesure : 0,99 m -> 0,81 m
				 * de remontee en passant de 0,1 a 0,4 de viscosite).
				 */
				float32 damping = 0.f;
				bool autoCollision = true; ///< collisions entre SES propres particules
				bool rigidCoupling = true; ///< touche les corps de NkPhysicsWorld
				/**
				 * @brief (2026-09-30) false : le corps est ETEINT (l'entite « inactive »
				 * d'Unkeny). Ses particules restent OU ELLES SONT : ni integrees, ni
				 * resolues, hors de la grille (donc sans aucun contact, ni entre
				 * elles, ni avec les rigides, ni avec les autres corps), ni saisies,
				 * ni dans les zones. Rallume, il repart immobile. AJOUTE A LA FIN,
				 * vrai par defaut : tout corps existant se simule comme avant.
				 */
				bool active = true;
				/**
				 * @brief Amortissement de l'air PROPRE a ce corps (1/s), ajoute a `reglages.airDamp`. 0 = le calcul d'avant,
				 * au bit pres. Un pont veut se calmer en deux secondes quand l'air du monde ne le freine presque pas.
				 */
				float32 airBrake = 0.f;
				/**
				 * @brief vrai : ce corps est un APPUI pour les rigides dynamiques qui le touchent (une caisse sur un pont).
				 * Le contact ne les rebondit plus : il est resolu a deux cotes (la particule ET le rigide bougent, en
				 * position), puis le rigide recoit UNE variation de vitesse par pas (voir SolveSupports). Faux = le
				 * contact d'avant. Limite : un rigide a rotation bloquee garde l'ancien contact, et tremble encore.
				 */
				bool stableSupport = false;
		};

		/**
		 * @brief La boite du monde. Facultative : un monde de jeu a son sol en corps
		 * statiques ; un bac a sable veut une boite fermee sans en poser.
		 * @ingroup PhysicsModule
		 */
		struct NkLimits2D {
				bool active = true; ///< Vrai si les bords du monde arrêtent les particules.
				float32 left = -12.f; ///< Bord gauche.
				float32 right = 12.f; ///< Bord droit.
				float32 bottom = 0.f; ///< Sol.
				float32 top = 14.f; ///< Bord haut.
				bool walls = true; ///< false : le sol s'arrete aux bords, ce qui tombe disparait
				bool ceiling = true; ///< Vrai si le bord haut arrête aussi.
		};

		/**
		 * @brief Les réglages du monde de particules, lus à chaque Step : gravité, sous-pas (ramenés entre 1 et 40),
		 *        échelle du temps (multiplie dt), température, vent, amortissement de l'air, collisions, soudure,
		 *        limites.
		 * @ingroup PhysicsModule
		 */
		struct NkSettingsP2D {
				NkVec2f gravity = NkVec2f(0.f, -9.81f); ///< Gravité.
				int32 subStep = 8; ///< Nombre de sous-pas par pas.
				float32 timeScale = 1.f; ///< Vitesse d'écoulement du temps.
				float32 temperature = 0.f; ///< [0,100] agitation thermique (atomes, fluides)
				float32 wind = 0.f;		   ///< m/s^2, horizontal
				float32 airDamp = 0.05f;   ///< 1/s
				bool collisions = true; ///< Active les collisions entre particules.
				bool weld = true; ///< atomes et blobs refont des liaisons
				NkLimits2D limits; ///< Bords du monde.
		};

		/**
		 * @brief Les compteurs du dernier Step, remis à zéro au début de chaque Step ; kineticEnergy est calculée à sa
		 *        fin (0 si le monde est vide ou le pas nul).
		 * @ingroup PhysicsModule
		 */
		struct NkStatsP2D {
				uint32 contacts = 0; ///< Nombre de contacts entre particules.
				uint32 rigidContacts = 0; ///< Nombre de contacts avec les corps rigides.
				uint32 ruptures = 0; ///< liaisons rompues pendant le DERNIER pas
				uint32 welds = 0; ///< Nombre de soudures.
				float32 kineticEnergy = 0.f; ///< J
				uint32 attachmentRuptures =
					0; ///< attaches particule <-> rigide rompues pendant le DERNIER pas (2026-09-29)
		};

		// ---------------------------------------------------------------------
		// LE JEU (2026-09-29) : ce qu'il faut pour qu'un corps mou soit un
		// PERSONNAGE. Voir Applications/UnkenyEditor/design/00, § 4 (demande R15),
		// et NkParticles2DGame.cpp, ou tout ceci est ecrit.
		// ---------------------------------------------------------------------

		/**
		 * @brief Contre quoi une particule a touche. Un OU de ces bits par particule.
		 * @ingroup PhysicsModule
		 */
		enum NkContactKindP2D : uint8 {
			NK_ContactKindP2D_Static = 1u << 0,	   ///< corps rigide STATIQUE (sol, mur)
			NK_ContactKindP2D_Kinematic = 1u << 1, ///< corps rigide cinematique (plateforme mobile)
			NK_ContactKindP2D_Dynamic = 1u << 2,   ///< corps rigide dynamique (caisse)
			NK_ContactKindP2D_Limits = 1u << 3,	   ///< la boite du monde (NkLimits2D)
			NK_ContactKindP2D_Soft = 1u << 4,	   ///< un AUTRE corps de particules
		};

		/**
		 * @brief Resume des contacts d'un corps (ou d'une partie) sur le DERNIER PAS
		 * ENTIER, tous sous-pas reunis.
		 * ⚠️ POURQUOI « PAS ENTIER » : le drapeau `NkParticle2D::contact` est
		 * remis a faux a la fin de CHAQUE sous-pas (UpdateVelocities) -- apres Step(),
		 * il n'en reste rien, et un jeu ne pouvait pas savoir qu'une gelee touchait
		 * le sol. Ce resume, lui, est tenu jusqu'au Step suivant.
		 * @ingroup PhysicsModule
		 */
		struct NkBodyContactP2D {
				uint32 particles = 0; ///< particules qui ont touche (et passent le filtre de pente)
				NkVec2f normal;		  ///< moyenne unitaire des normales, VERS le corps ((0, 1) = pose sur un sol)
				uint8 natures = 0;	  ///< OU des NkContactKindP2D rencontrees
				uint32 staticCount = 0;  ///< particules par nature (une particule peut compter deux fois)
				uint32 kinematic = 0; ///< Particules touchant un corps cinématique.
				uint32 dynamic = 0; ///< Particules touchant un corps dynamique.
				uint32 limits = 0; ///< Particules touchant les bords du monde.
				uint32 soft = 0; ///< Particules touchant un corps souple.
				NkBodyId rigid = 0;	  ///< le corps rigide le plus touche (0 = aucun)
				uint32 otherBody = 0; ///< l'id STABLE de l'autre corps mou le plus touche (0 = aucun)

				/**
				 * @brief Dit si au moins une particule a touché (après le filtre de pente).
				 * @return Vrai si particules > 0.
				 */
				bool Touches() const noexcept {
					return particles > 0u;
				}
		};

		/**
		 * @brief (2026-12-08) Ce que des particules molles (corde, pont, tissu, gelee...) offrent comme
		 * SOL a un corps rigide : le resume de SoftGroundBelow. Les fluides et le sable n'en offrent pas.
		 * @ingroup PhysicsModule
		 */
		struct NkSoftGroundP2D {
				bool touching = false;	  ///< au moins une particule porte le rigide (pente comprise)
				uint32 particles = 0;	  ///< combien
				NkVec2f normal{0.f, 0.f}; ///< du SOL, vers le haut (opposee a celle notee sur la particule)
				NkVec2f velocity{
					0.f, 0.f}; ///< y : moyenne des particules touchees ; x : du corps mou ENTIER, 0 s'il est epingle
		};

		/** @brief Drapeau de SoftGroundBelow : ne pas écarter fluides et sable (banc). */
		constexpr uint32 NK_SOFT_GROUND_FLUIDS = 1u;
		/** @brief Drapeau de SoftGroundBelow : x lu sur les particules touchées (banc). */
		constexpr uint32 NK_SOFT_GROUND_VX_LOCAL = 2u;
		/** @brief Drapeau de SoftGroundBelow : x du corps entier, même épinglé (ancien calcul, banc). */
		constexpr uint32 NK_SOFT_GROUND_VX_BODY = 4u;
		/** @brief Drapeau de SoftGroundBelow : x toujours nul, même libre (contre-épreuve de banc). */
		constexpr uint32 NK_SOFT_GROUND_X_ZERO = 8u;

		/**
		 * @brief Un DEBUT ou une FIN de contact d'un corps mou, pour les evenements de jeu.
		 * @ingroup PhysicsModule
		 */
		enum class NkEventKindP2D : uint8 {
			NK_EventKindP2D_Rigid = 0, ///< `autre` = NkBodyId d'un corps rigide solide
			NK_EventKindP2D_Zone,	   ///< `autre` = NkBodyId d'un corps rigide DECLENCHEUR (NK_BodyFlags_Trigger)
			NK_EventKindP2D_Soft_Body  ///< `autre` = id STABLE d'un autre corps mou (`corps` < `autre`)
		};

		/**
		 * @brief Une paire de contact (corps mou, autre), élément de ContactsStart, ContactsEnd et ContactsInProgress ;
		 *        `genre` dit ce que désigne `autre`.
		 * @ingroup PhysicsModule
		 */
		struct NkEventP2D {
				uint32 body = 0; ///< id STABLE du corps mou
				uint32 other = 0; ///< L'autre objet touché.
				NkEventKindP2D kind = NkEventKindP2D::NK_EventKindP2D_Rigid; ///< Sorte d'événement.
		};

		/**
		 * @brief Une PARTIE NOMMEE d'un corps : un sous-ensemble de ses particules (la
		 * tete, un bras, les pieds), poussee et lue separement.
		 * ⚠️ Les particules sont tenues par INDEX, remappe a chaque compaction : une
		 * partie survit a la disparition d'un AUTRE corps, et perd seulement les
		 * particules gommees d'elle-meme.
		 * @ingroup PhysicsModule
		 */
		struct NkPartP2D {
				uint32 id = 0;	 ///< identifiant STABLE de la partie
				uint32 body = 0; ///< id STABLE du corps
				char name[24] = {}; ///< Nom de la partie.
				uint32 start = 0; ///< dans NkParticles2D::partParticles
				uint32 count = 0; ///< Nombre de particules de la partie.
		};

		/**
		 * @brief Une particule ATTACHEE a un point d'un corps rigide (des parties molles
		 * sur un personnage rigide). Resolue a chaque sous-pas apres les contacts
		 * rigides ; le rigide recoit les impulses en retour (les deux sens).
		 * @ingroup PhysicsModule
		 */
		struct NkAttachmentP2D {
				uint32 body = 0;	 ///< id STABLE du corps mou (verification)
				uint32 particle = 0; ///< INDEX, remappe a chaque compaction
				NkBodyId rigid = 0; ///< Corps rigide d'attache.
				NkVec2f anchor;			 ///< point dans le REPERE du rigide (position + angle)
				float32 stiffness = 1.f; ///< [0,1] comme les liens (compliance XPBD)
				float32 rupture = 0.f;	 ///< m : au-dela de cet ecart, l'attache CASSE. 0 = incassable
				float32 gap = 0.f;		 ///< ecart particule / ancre qui RESTE apres correction, dernier sous-pas (m)
				float32 tension = 0.f;	 ///< ecart AVANT correction, dernier sous-pas (m) : ce que la matiere a tire
				bool broken = false; ///< Vrai si l'attache est rompue.
		};

		/**
		 * @brief Les paramètres de la relaxation de densité (Clavet 2005) d'un matériau. Fixés par le constructeur de
		 *        NkParticles2D (h = 0,22 m et rho0 communs à tous, kPressure et kNear selon le matériau) ; aucune
		 *        fonction publique ne les change, FluidParams en rend une copie.
		 * @ingroup PhysicsModule
		 */
		struct NkFluidParams2D {
				float32 h = 0.22f;		  ///< rayon d'interaction (m)
				float32 rho0 = 1.f;		  ///< densite de repos, calculee sur un reseau hexagonal
				float32 kPressure = 0.2f; ///< sans dimension : deplacement en fraction de h
				float32 kNear = 0.12f; ///< Raideur de la pression proche.
		};

		// ---------------------------------------------------------------------
		// NkParticles2D
		// ---------------------------------------------------------------------
		/**
		 * @brief Le solveur unifié de particules 2D (dynamique par positions, XPBD) : corps mous, fluides, sable,
		 *        cristaux, tissus et cordes dans un même monde, couplé dans les deux sens aux corps rigides d'un
		 *        NkPhysicsWorld. Un corps se désigne par son INDEX, qui change à chaque compaction, ou par son id
		 *        STABLE (BodyIndex passe de l'un à l'autre).
		 * @ingroup PhysicsModule
		 */
		class NkParticles2D {
			public:
				/**
				 * @brief Un monde de particules vide, avec les réglages de fluide par défaut de chaque matériau : rayon
				 *        de lissage 0,22 m, densité de repos d'un réseau d'espacement 0,10 m ; l'eau, le miel et le
				 * blob ont leurs propres raideurs de pression.
				 */
				NkParticles2D();

				/**
				 * @brief Vide le monde : particules, liens, corps, parties, attaches, saisies, contacts, événements et
				 *        compteurs. Garde reglages, les paramètres de fluide, nextId et nextPartId : un id
				 *        stable n'est jamais redonné.
				 */
				void Clear() noexcept;

				/**
				 * @brief Un pas FIXE de duree dt, redecoupe en sous-pas. `rigides` peut
				 * etre nul : aucun couplage. Voir l'en-tete pour l'ORDRE d'appel.
				 * @param dt Durée du pas fixe (s), multipliée par reglages.timeScale puis découpée en
				 *           reglages.subStep sous-pas (ramenés entre 1 et 40). Un pas nul fige le monde et garde ses
				 *           contacts, sans événement.
				 * @param rigid Le monde de corps rigides à coupler, ou nullptr. Les particules sorties du monde sont
				 *                retirées à la fin du pas (compaction : les INDEX changent).
				 */
				void Step(float32 dt, NkPhysicsWorld *rigid = nullptr) noexcept;

				// --- Construction (voir NkParticles2DFactory.h) --------------
				/**
				 * @brief Ouvre un corps. Ses particules doivent etre ajoutees AVANT
				 * d'en ouvrir un autre : un corps est une plage contigue.
				 * @param mat Matériau du corps.
				 * @return L'INDEX du nouveau corps (son id STABLE est corps[index].id). Régler
				 *         corps[index].particleMass AVANT d'ajouter les particules : leur masse est copiée à l'ajout.
				 */
				uint32 NewBody(NkMaterialP2D mat) noexcept;
				/**
				 * @brief Ajoute une particule immobile au corps `corps`, avec la masse corps[corps].particleMass.
				 *        L'index n'est pas vérifié.
				 * @param body INDEX du corps : le dernier ouvert par NewBody.
				 * @param pos Position (m).
				 * @param radius Rayon (m).
				 * @return L'INDEX de la particule.
				 */
				uint32 AddParticle(uint32 body, const NkVec2f &pos, float32 radius) noexcept;
				/**
				 * @brief Repos = distance actuelle.
				 * @param a INDEX de la première particule ; le lien prend le corps de celle-ci.
				 * @param b INDEX de la seconde particule.
				 * @param kind Genre du lien. Les listes de voisins ne sont pas touchées (voir Link).
				 * @return L'INDEX du lien dans `liens`.
				 */
				uint32 AddLink(uint32 a, uint32 b, NkLinkKind2D kind) noexcept;
				/**
				 * @brief Lien DYNAMIQUE : tient a jour les listes de voisins. false si
				 * deja relies ou si l'un des deux est sature.
				 * @param a INDEX de la première particule ; le lien prend le corps de celle-ci.
				 * @param b INDEX de la seconde particule.
				 * @param rest Longueur de repos (m).
				 * @return Vrai si le lien NK_LinkKind2D_Link est posé ; faux si a == b, si l'une des deux a déjà
				 *         NK_P2D_MAX_NEIGHBORS voisins, ou si elles sont déjà reliées.
				 */
				bool Link(uint32 a, uint32 b, float32 rest) noexcept;
				/**
				 * @brief Ce qui depend de TOUTES les particules d'un corps : positions de
				 * repos, aire de l'anneau, plages de liens.
				 * @param body INDEX du corps ; sans particule, rien n'est fait. Les plages de TOUS les corps sont
				 *              recalculées.
				 */
				void FinalizeBody(uint32 body) noexcept;

				// --- Requetes --------------------------------------------------
				/**
				 * @brief La particule la plus proche d'un point, parmi les corps actifs, au sens de d² - rayon² (d :
				 *        distance au centre de la particule).
				 * @param p Point (m).
				 * @param radiusMax Portée (m) : seules comptent les particules où d² - rayon² < rayonMax².
				 * @return L'INDEX de la particule, ou -1.
				 */
				int32 NearestParticle(const NkVec2f &p, float32 radiusMax) const noexcept;
				/**
				 * @brief Retrouve l'INDEX d'un corps à partir de son id STABLE (recherche linéaire).
				 * @param id Id STABLE du corps.
				 * @return L'INDEX, ou -1 (id 0 ou inconnu).
				 */
				int32 BodyIndex(uint32 id) const noexcept;
				/**
				 * @brief Le centre du corps : moyenne SIMPLE des positions de ses particules, sans pondération par la
				 *        masse. L'index n'est pas vérifié.
				 * @param body INDEX du corps.
				 * @return Le centre (m), ou (0, 0) si le corps est vide.
				 */
				NkVec2f BodyCenter(uint32 body) const noexcept;
				/**
				 * @brief La vitesse du corps : moyenne simple des vitesses de ses particules, épinglées comprises.
				 *        L'index n'est pas vérifié.
				 * @param body INDEX du corps.
				 * @return La vitesse (m/s), ou (0, 0) si le corps est vide.
				 */
				NkVec2f BodyVelocity(uint32 body) const noexcept;
				/**
				 * @brief La boîte englobante du corps, rayons des particules compris. L'index n'est pas vérifié.
				 * @param body INDEX du corps.
				 * @param mn Reçoit le coin bas gauche ; (1e9, 1e9) si le corps est vide.
				 * @param mx Reçoit le coin haut droit ; (-1e9, -1e9) si le corps est vide.
				 */
				void BodyBox(uint32 body, NkVec2f &mn, NkVec2f &mx) const noexcept;
				/**
				 * @brief Les paramètres de fluide d'un matériau, en copie : ils ne se changent pas de l'extérieur.
				 * @param m Matériau (NK_MaterialP2D_Count n'est pas vérifié).
				 * @return Une copie des paramètres.
				 */
				NkFluidParams2D FluidParams(NkMaterialP2D m) const noexcept;
				/**
				 * @brief Compte les liens non rompus, tous corps confondus.
				 * @return Le nombre de liens dont casse est faux.
				 */
				uint32 ActiveLinks() const noexcept;
				/**
				 * @brief Compte les liens non rompus d'un corps.
				 * @param body INDEX du corps.
				 * @return Le nombre de liens non rompus rattachés à ce corps.
				 */
				uint32 BodyActiveLinks(uint32 body) const noexcept;

				// --- Editions --------------------------------------------------
				/**
				 * @brief Retire un corps et toutes ses particules (compaction). Les INDEX des corps et des particules
				 *        qui suivent changent ; liens, parties, attaches et saisies par pointeur suivent ; la saisie à
				 *        la souris est lâchée.
				 * @param body INDEX du corps ; hors bornes, rien n'est fait.
				 */
				void RemoveBody(uint32 body) noexcept;
				/**
				 * @brief Gomme : les particules LIBRES (fluides, sable, atomes, blob) sont
				 * effacees une a une ; un corps structure l'est en entier.
				 * @param p Centre de la gomme (m).
				 * @param radius Rayon de la gomme (m) : une particule est touchée si son centre est à moins de rayon +
				 *              son propre rayon.
				 * @return Le nombre de particules effacées (0 si rien n'est touché). Les INDEX changent (compaction).
				 */
				uint32 Erase(const NkVec2f &p, float32 radius) noexcept;
				/**
				 * @brief Rompt tous les liens qui croisent le segment [a,b].
				 * @param a Première extrémité du segment (m).
				 * @param b Seconde extrémité du segment (m).
				 * @return Le nombre de liens rompus. Un ballon coupé perd sa pression (pression = 0).
				 */
				uint32 Cut(const NkVec2f &a, const NkVec2f &b) noexcept;
				/**
				 * @brief Souffle radial : chaque particule libre à moins de `rayon` de c reçoit, en s'éloignant de c,
				 *        la vitesse vitesse * (1 - d / rayon)². Les particules épinglées ne bougent pas.
				 * @param c Centre de l'explosion (m).
				 * @param radius Portée (m).
				 * @param velocity Vitesse ajoutée au centre (m/s), qui décroît jusqu'à 0 au bord.
				 */
				void Explosion(const NkVec2f &c, float32 radius, float32 velocity) noexcept;
				/**
				 * @brief Attire (acceleration > 0) ou repousse vers c. A appeler a chaque pas.
				 * @param c Centre de l'aimant (m).
				 * @param radius Portée (m).
				 * @param acceleration Accélération au centre (m/s²), qui décroît linéairement jusqu'au bord ; négative,
				 *                     elle repousse. Les particules sont aussi un peu freinées près du centre.
				 * @param dt Durée du pas (s).
				 */
				void Magnet(const NkVec2f &c, float32 radius, float32 acceleration, float32 dt) noexcept;
				/**
				 * @brief Déplace toutes les particules du corps, épinglées comprises, sans changer leur vitesse (la
				 *        position et celle du début de sous-pas bougent ensemble). L'index n'est pas vérifié.
				 * @param body INDEX du corps.
				 * @param delta Déplacement (m).
				 */
				void Translate(uint32 body, const NkVec2f &delta) noexcept;
				/**
				 * @brief REMPLACE la vitesse de chaque particule libre du corps (AddVelocity, elle, ajoute). L'index
				 *        n'est pas vérifié.
				 * @param body INDEX du corps.
				 * @param v Vitesse (m/s).
				 */
				void ApplyVelocity(uint32 body, const NkVec2f &v) noexcept;
				/**
				 * @brief Épingle une particule libre, ou libère une particule épinglée ; sa vitesse est remise à zéro.
				 * @param particle INDEX de la particule ; hors bornes, rien n'est fait.
				 */
				void TogglePin(uint32 particle) noexcept;
				/**
				 * @brief Épingle ou libère toutes les particules d'un corps ; leurs vitesses sont remises à zéro.
				 *        L'index n'est pas vérifié.
				 * @param body INDEX du corps.
				 * @param pinned Vrai pour épingler, faux pour libérer.
				 */
				void PinBody(uint32 body, bool pinned) noexcept;
				/**
				 * @brief Applique corps[corps].particleMass (0,001 kg au moins) à toutes les particules du corps ;
				 *        les épinglées restent immobiles. L'index n'est pas vérifié.
				 * @param body INDEX du corps.
				 */
				void ApplyMass(uint32 body) noexcept;

				// --- Saisie a la souris ---------------------------------------
				/**
				 * @brief Commence la saisie à la souris : lâche la précédente, prend toutes les particules des corps
				 *        actifs dont le centre est à moins de `rayon` de p, ou à défaut la plus proche à 2,5 rayons
				 *        (NearestParticle). Une particule déjà tenue par un pointeur peut être prise aussi.
				 * @param p Position du curseur (m).
				 * @param radius Rayon de prise (m).
				 * @return Vrai si au moins une particule est prise.
				 */
				bool GrabStart(const NkVec2f &p, float32 radius) noexcept;
				/**
				 * @brief Déplace la cible de la saisie à la souris ; les particules tenues la suivent pendant les
				 *        sous-pas suivants.
				 * @param p Nouvelle cible (m).
				 */
				void GrabTo(const NkVec2f &p) noexcept;
				/**
				 * @brief Lâche toutes les particules de la saisie à la souris ; leur drapeau saisie repasse à faux,
				 *        même si un pointeur les tient aussi.
				 */
				void GrabEnd() noexcept;

				/**
				 * @brief Dit si la saisie à la souris tient au moins une particule.
				 * @return Vrai si elle tient au moins une particule.
				 */
				bool IsGrabbing() const noexcept {
					return mGrabbed.Size() > 0;
				}

				/**
				 * @brief La dernière cible de la saisie à la souris ; elle reste après GrabEnd.
				 * @return La cible (m).
				 */
				NkVec2f GrabTarget() const noexcept {
					return mGrabTarget;
				}

				// =============================================================
				// LE JEU (2026-09-29) : NkParticles2DGame.cpp
				// Tout ce qui suit AJOUTE ; rien de ce qui precede ne change de sens.
				// =============================================================

				// --- Pousser SANS ecraser (manque M5b) -------------------------
				// ⚠️ ApplyVelocity REMPLACE la vitesse de chaque particule : appelee a
				// chaque pas pour marcher, elle annule la gravite et fige la forme.
				// Celles-ci AJOUTENT : la deformation et la gravite sont gardees.
				/**
				 * @brief v += dv pour chaque particule libre du corps.
				 * @param body INDEX du corps ; hors bornes, rien n'est fait.
				 * @param dv Vitesse ajoutée (m/s).
				 */
				void AddVelocity(uint32 body, const NkVec2f &dv) noexcept;
				/**
				 * @brief Une FORCE totale (N) repartie selon la masse : chaque particule libre
				 * recoit l'acceleration F / M. A appeler a chaque pas, avec son dt.
				 * @param body INDEX du corps ; hors bornes ou tout épinglé, rien n'est fait.
				 * @param force Force totale (N) ; M est la masse des seules particules libres.
				 * @param dt Durée du pas (s).
				 */
				void ApplyForce(uint32 body, const NkVec2f &force, float32 dt) noexcept;
				/**
				 * @brief Une acceleration (m/s^2) uniforme, quelle que soit la masse.
				 * @param body INDEX du corps ; hors bornes, rien n'est fait.
				 * @param acceleration Accélération (m/s²), ajoutée comme acceleration * dt à chaque particule libre.
				 * @param dt Durée du pas (s).
				 */
				void ApplyAcceleration(uint32 body, const NkVec2f &acceleration, float32 dt) noexcept;
				/**
				 * @brief Un COUPLE (N.m) autour du centre de masse : le corps ROULE.
				 * @param body INDEX du corps ; hors bornes, tout épinglé ou d'inertie nulle, rien n'est fait.
				 * @param torque Couple (N.m), sens trigonométrique. Le centre de masse et l'inertie sont ceux des
				 *               seules particules libres.
				 * @param dt Durée du pas (s).
				 */
				void ApplyTorque(uint32 body, float32 torque, float32 dt) noexcept;
				/**
				 * @brief La vitesse angulaire d'ensemble (rad/s, sens trigonometrique) :
				 * moment cinetique / moment d'inertie, autour du centre de masse.
				 * @param body INDEX du corps.
				 * @return La vitesse angulaire (rad/s), toutes particules comptées, épinglées comprises ; 0 si l'index
				 *         est hors bornes ou l'inertie nulle.
				 */
				float32 BodyAngularVelocity(uint32 body) const noexcept;
				/**
				 * @brief Retire la part `fraction` [0,1] de la rotation d'ensemble, sans
				 * toucher a la translation ni a la deformation. C'est ce qui empeche un
				 * personnage mou pousse sur un sol qui frotte de ROULER -- et de
				 * rebondir sur ses coins (mesure du banc Gelee, 2026-09-29).
				 * @param body INDEX du corps ; hors bornes, rien n'est fait.
				 * @param fraction Part retirée, ramenée dans [0, 1] ; 0 ou moins ne fait rien. Avec des particules
				 *                 épinglées, la translation peut changer un peu : le centre les compte, la correction
				 *                 non.
				 */
				void BrakeRotation(uint32 body, float32 fraction) noexcept;

				// --- Parties nommees (decision de Rihen du 2026-09-29) ---------
				/**
				 * @brief Cree une partie du corps `corps` (INDEX) avec les particules
				 * `relatives` (0 = premiere particule du corps). Rend son id (0 = refus :
				 * corps inconnu, nom vide ou deja pris, aucune particule valide).
				 * @param body INDEX du corps.
				 * @param name Nom de la partie, unique dans le corps ; tronqué à 23 caractères.
				 * @param relatives Indices RELATIFS au corps (0 = sa première particule) ; ceux qui sortent du corps
				 *                  sont ignorés.
				 * @param count Nombre d'indices dans `relatives`.
				 * @return L'id STABLE de la partie, ou 0 (refus).
				 */
				uint32 CreatePart(uint32 body, const char *name, const uint32 *relatives, uint32 count) noexcept;
				/**
				 * @brief Les particules du corps dans le disque (centre, rayon).
				 * @param body INDEX du corps.
				 * @param name Nom de la partie (voir CreatePart).
				 * @param center Centre du disque (m).
				 * @param radius Rayon du disque (m) : une particule y entre si son centre y est.
				 * @return L'id de la partie, ou 0 (aucune particule dans le disque, ou refus de CreatePart).
				 */
				uint32 CreatePartZone(uint32 body, const char *name, const NkVec2f &center, float32 radius) noexcept;
				/**
				 * @brief Les particules du corps dans la boite [mn, mx].
				 * @param body INDEX du corps.
				 * @param name Nom de la partie (voir CreatePart).
				 * @param mn Coin bas gauche (m).
				 * @param mx Coin haut droit (m).
				 * @return L'id de la partie, ou 0 (aucun centre de particule dans la boîte, ou refus de CreatePart).
				 */
				uint32 CreatePartBox(uint32 body, const char *name, const NkVec2f &mn, const NkVec2f &mx) noexcept;
				/**
				 * @brief Retire une partie ; ses particules restent dans le corps.
				 * @param part Id de la partie ; inconnu, rien n'est fait.
				 */
				void RemovePart(uint32 part) noexcept;
				/**
				 * @brief L'id de la partie `nom` du corps d'id STABLE `bodyId`, ou 0.
				 * @param bodyId Id STABLE du corps (pas son INDEX).
				 * @param name Nom cherché.
				 * @return L'id de la partie, ou 0.
				 */
				uint32 FindPart(uint32 bodyId, const char *name) const noexcept;
				/**
				 * @brief Retrouve l'indice d'une partie dans `parties` à partir de son id.
				 * @param part Id de la partie.
				 * @return L'indice dans `parties`, ou -1 (id 0 ou inconnu).
				 */
				int32 PartIndex(uint32 part) const noexcept;
				/**
				 * @brief v += dv pour chaque particule libre de la partie.
				 * @param part Id de la partie ; inconnu, rien n'est fait.
				 * @param dv Vitesse ajoutée (m/s).
				 */
				void AddPartVelocity(uint32 part, const NkVec2f &dv) noexcept;
				/**
				 * @brief Une force totale répartie selon la masse sur les particules libres de la partie : chacune
				 *        reçoit F dt / M (M : masse des libres).
				 * @param part Id de la partie ; inconnu ou tout épinglé, rien n'est fait.
				 * @param force Force totale (N).
				 * @param dt Durée du pas (s).
				 */
				void ApplyPartForce(uint32 part, const NkVec2f &force, float32 dt) noexcept;
				/**
				 * @brief Le centre de la partie : moyenne simple des positions de ses particules.
				 * @param part Id de la partie.
				 * @return Le centre (m), ou (0, 0) si la partie est inconnue.
				 */
				NkVec2f PartCenter(uint32 part) const noexcept;
				/**
				 * @brief La vitesse de la partie : moyenne simple des vitesses de ses particules, épinglées comprises.
				 * @param part Id de la partie.
				 * @return La vitesse (m/s), ou (0, 0) si la partie est inconnue.
				 */
				NkVec2f PartVelocity(uint32 part) const noexcept;

				// --- Contacts tenus sur le pas (manque M5a) --------------------
				/**
				 * @brief Les contacts du corps pendant le DERNIER Step. `normalYMin` filtre par
				 * pente : 0,7 ne garde que ce qui porte (sol a moins de 45 degres) ;
				 * -2 (defaut) garde tout, murs et plafond compris.
				 * @param body INDEX du corps ; hors bornes, le résumé est vide.
				 * @param normalYMin Seuil sur la composante y de la normale unitaire de chaque particule ; une
				 *                    particule en dessous est ignorée.
				 * @return Le résumé ; rigide et otherBody y sont les plus fréquents parmi les huit premiers ids
				 *         distincts rencontrés.
				 */
				NkBodyContactP2D BodyContact(uint32 body, float32 normalYMin = -2.f) const noexcept;
				/**
				 * @brief Les contacts d'une partie pendant le DERNIER Step, comme BodyContact.
				 * @param part Id de la partie ; inconnue, le résumé est vide.
				 * @param normalYMin Seuil de pente, comme pour BodyContact.
				 * @return Le résumé. Attention : rigide et otherBody y sont ceux de la DERNIÈRE particule en contact,
				 *         pas les plus touchés comme dans BodyContact.
				 */
				NkBodyContactP2D PartContact(uint32 part, float32 normalYMin = -2.f) const noexcept;
				/**
				 * @brief (2026-12-08) Le rigide `rigide` se tient-il SUR des particules molles ? Garde celles qu'il
				 * a touchees au dernier Step, hors fluides et sable, dont la normale de sol (l'opposee de
				 * celle notee) a y >= normalYMin : un mur de particules est ecarte. Vitesse : y = moyenne
				 * des particules touchees ; x = celle du corps mou ENTIER (les particules sous les pieds
				 * suivent le personnage : leur x ajouterait sa vitesse a sa cible), et 0 si ce corps a une
				 * particule epinglee (un sol fixe ne transporte personne ; sa moyenne n'est que l'entrainement
				 * par frottement du personnage lui-meme).
				 * `options` (0 en jeu) : NK_SOFT_GROUND_FLUIDS garde aussi fluides et sable, NK_SOFT_GROUND_VX_LOCAL
				 * lit x sur les particules touchees, NK_SOFT_GROUND_VX_BODY rend l'ancien calcul (moyenne meme
				 * epingle), NK_SOFT_GROUND_X_ZERO force x a 0 ; ce sont des contre-epreuves de banc, pas des reglages.
				 * @param rigid Id du corps rigide ; 0 rend un résumé vide.
				 * @param normalYMin Seuil sur la composante y de la normale de SOL (orientée vers le haut).
				 * @param options OU de NK_SOLMOU_* (contre-épreuves de banc) ; 0 en jeu.
				 * @return Le résumé, calculé sur le SEUL corps mou actif qui touche le rigide par le plus de
				 *         particules.
				 */
				NkSoftGroundP2D SoftGroundBelow(NkBodyId rigid, float32 normalYMin, uint32 options = 0u) const noexcept;

				// --- Evenements DEBUT / FIN (manque M5e) -----------------------
				/**
				 * @brief Les paires (corps mou, autre) qui ont COMMENCE, ou CESSE, de se
				 * toucher pendant le dernier Step : rigides, zones (declencheurs),
				 * autres corps mous. Un corps disparu donne sa FIN au Step suivant.
				 * @return Les paires qui ont commencé à se toucher pendant le dernier Step.
				 */
				const NkVector<NkEventP2D> &ContactsStart() const noexcept {
					return mStarts;
				}

				/**
				 * @brief Les paires qui ont cessé de se toucher pendant le dernier Step (voir ContactsStart).
				 * @return Les paires FIN, valables jusqu'au Step suivant.
				 */
				const NkVector<NkEventP2D> &ContactsEnd() const noexcept {
					return mEnds;
				}

				/**
				 * @brief Les paires en contact au dernier Step (la « photo » dont sont tires
				 * DEBUT et FIN).
				 * @return Les paires en contact au dernier Step.
				 */
				const NkVector<NkEventP2D> &ContactsInProgress() const noexcept {
					return mPrevPairs;
				}

				// --- Attache particule <-> rigide (manque M5f) ------------------
				/**
				 * @brief Attache la particule `particule` (INDEX) au rigide `rigide` du monde,
				 * a l'endroit OU ELLE EST. Rend l'index de l'attache, ou -1.
				 * @param particle INDEX de la particule.
				 * @param world Le monde qui contient le rigide ; sa pose y est lue pour placer l'ancre.
				 * @param rigid Id du rigide. L'angle est lu comme une rotation autour de z seulement.
				 * @param stiffness Raideur, ramenée dans [0, 1], convertie en compliance XPBD.
				 * @param rupture Écart (m) au-delà duquel l'attache casse ; 0 ou moins = incassable.
				 * @return L'indice de l'attache dans `attaches`, ou -1 (rigide inconnu, particule hors bornes).
				 */
				int32 Attach(uint32 particle, const NkPhysicsWorld &world, NkBodyId rigid, float32 stiffness = 1.f,
							 float32 rupture = 0.f) noexcept;
				/**
				 * @brief Attache chaque particule du corps a moins de `rayon` de `point`.
				 * @param body INDEX du corps ; hors bornes, rien n'est fait.
				 * @param point Centre de la zone (m).
				 * @param radius Rayon de la zone (m).
				 * @param world Le monde qui contient le rigide.
				 * @param rigid Id du rigide.
				 * @param stiffness Raideur [0, 1], comme pour Attach.
				 * @param rupture Écart de rupture (m), comme pour Attach.
				 * @return Le nombre d'attaches posées.
				 */
				uint32 AttachZone(uint32 body, const NkVec2f &point, float32 radius, const NkPhysicsWorld &world,
								  NkBodyId rigid, float32 stiffness = 1.f, float32 rupture = 0.f) noexcept;
				/**
				 * @brief Retire toutes les attaches vers ce rigide (0 = toutes).
				 * @param rigid Id du rigide, ou 0 pour toutes les attaches.
				 * @return Le nombre d'attaches retirées, rompues comprises.
				 */
				uint32 Detach(NkBodyId rigid) noexcept;
				/**
				 * @brief Compte les attaches non rompues. Une attache rompue reste dans `attaches` (casse vrai) jusqu'à
				 *        Detach ou la disparition de sa particule.
				 * @return Le nombre d'attaches dont casse est faux.
				 */
				uint32 ActiveAttachments() const noexcept;
				/**
				 * @brief Les rigides ont ete REFAITS (photo restauree, scene rechargee) : leurs
				 * ids ont change. `anciens[i]` devient `nouveaux[i]`, tous a la fois --
				 * un remplacement un par un confondrait un ancien id et un nouveau.
				 * @param old Les anciens ids, n éléments ; nullptr ne fait rien.
				 * @param newIndices Les nouveaux ids, dans le même ordre ; nullptr ne fait rien.
				 * @param n Nombre de couples. Attaches, paires de contact (sauf entre corps mous) et contacts notés
				 *          sont remappés.
				 */
				void RemapRigids(const NkBodyId *old, const NkBodyId *newIndices, uint32 n) noexcept;

				// --- Relier deux corps (decision de Rihen, 2026-09-29) ---------
				/**
				 * @brief Relie chaque particule du corps `a` a la particule du corps `b` la
				 * plus proche, si elle est a moins de `portee` : des liens DYNAMIQUES
				 * (NK_LinkKind2D_Link, par Link), qui prennent les parametres du corps `a`
				 * (raideur, resistance). Rend le nombre de liens poses.
				 * ⚠️ Pas AddLink : un lien de structure pose apres coup casse la
				 * contiguite des liens d'une grille (gelee, tissu), dont le rendu se sert.
				 * @param a INDEX du corps dont chaque particule cherche sa voisine ; les liens prennent ses paramètres.
				 * @param b INDEX de l'autre corps (différent de a).
				 * @param range Distance maximale (m) ; 0 ou moins ne relie rien.
				 * @return Le nombre de liens posés (Link refuse une particule qui a déjà NK_P2D_MAX_NEIGHBORS
				 *        voisins).
				 */
				uint32 LinkBodies(uint32 a, uint32 b, float32 range) noexcept;

				// --- Saisie PAR POINTEUR (manque M5d) --------------------------
				// ⚠️ GrabStart/Vers/Fin ne tiennent qu'UNE saisie, pour tous les corps a
				// la fois. Celles-ci en tiennent une par POINTEUR (doigts, souris,
				// manettes), restreintes a un corps si demande, sans jamais voler une
				// particule deja tenue. Les deux coexistent.
				/**
				 * @brief `corps` : INDEX du seul corps a prendre, ou -1 pour tous. Rend le
				 * nombre de particules prises (0 = rien sous le pointeur).
				 * @param pointer Id du pointeur, libre à l'appelant ; sa saisie précédente est lâchée d'abord.
				 * @param p Position du pointeur (m).
				 * @param radius Rayon de prise (m) ; à défaut, la particule libre la plus proche à 2,5 rayons.
				 * @param body INDEX du seul corps à prendre, ou -1.
				 * @return Le nombre de particules prises ; à 0, le pointeur n'est pas enregistré.
				 */
				uint32 GrabPointerStart(uint32 pointer, const NkVec2f &p, float32 radius, int32 body = -1) noexcept;
				/**
				 * @brief Déplace la cible d'un pointeur ; un pointeur sans saisie est ignoré.
				 * @param pointer Id du pointeur.
				 * @param p Nouvelle cible (m).
				 */
				void GrabPointerTo(uint32 pointer, const NkVec2f &p) noexcept;
				/**
				 * @brief Lâche la saisie d'un pointeur ; les particules que la saisie à la souris tient aussi restent
				 *        tenues.
				 * @param pointer Id du pointeur.
				 */
				void GrabPointerEnd(uint32 pointer) noexcept;
				/**
				 * @brief Lâche les saisies de tous les pointeurs.
				 */
				void GrabPointersEnd() noexcept;
				/**
				 * @brief Dit si un pointeur tient une saisie.
				 * @param pointer Id du pointeur.
				 * @return Vrai si le pointeur est enregistré.
				 */
				bool IsPointerGrabbing(uint32 pointer) const noexcept;

				/**
				 * @brief Compte les pointeurs qui tiennent une saisie.
				 * @return Le nombre de pointeurs.
				 */
				uint32 GrabbingPointers() const noexcept {
					return static_cast<uint32>(mPointers.Size());
				}

				/**
				 * @brief Combien de particules le pointeur tient.
				 * @param pointer Id du pointeur.
				 * @return Le nombre de particules tenues par ce pointeur, 0 s'il est inconnu.
				 */
				uint32 GrabbedParticles(uint32 pointer) const noexcept;

				// --- Etat ------------------------------------------------------
				NkVector<NkParticle2D> particles; ///< Toutes les particules.
				NkVector<NkLink2D> links; ///< Toutes les liaisons.
				NkVector<NkBodyP2D> bodies; ///< Tous les corps.
				NkSettingsP2D settings; ///< Réglages du monde.
				NkStatsP2D stats; ///< Compteurs du dernier pas.
				uint32 rupturesTotal = 0; ///< Nombre de liaisons rompues depuis le début.
				uint32 nextId = 1; ///< Prochain identifiant de corps.
				/// @brief Ajoutes le 2026-09-29 (le jeu). Publics comme `liens` : la sauvegarde
				/// et un editeur les lisent tels quels.
				NkVector<NkPartP2D> parts;
				NkVector<uint32> partParticles; ///< INDEX de particules, bout a bout
				uint32 nextPartId = 1; ///< Prochain identifiant de partie.
				NkVector<NkAttachmentP2D> attachments; ///< Attaches aux corps rigides.

			private:
				struct Rigid {
						void *body = nullptr; ///< NkRigidBody*
						uint8 type = 0;		  ///< NkBodyType
						uint8 shape = 0;	  ///< 0 cercle, 1 boite, 2 capsule/segment
						NkVec2f center;		  ///< forme monde au debut du pas
						NkVec2f a, b;		  ///< capsule / segment
						NkVec2f half;		  ///< boite
						float32 angle = 0.f;
						float32 radius = 0.f;
						NkVec2f bodyPos;
						NkVec2f velocity; ///< tenue a jour par les impulses du pas
						float32 omega = 0.f;
						NkVec2f velocityPose; ///< celle du DEBUT du pas : elle seule extrapole la pose
						float32 omegaPose = 0.f;
						float32 invMass = 0.f;
						float32 invInertia = 0.f;
						float32 friction = 0.5f;
						float32 rebond = 0.f;
						uint32 contacts = 0;	 ///< contacts du sous-pas courant
						uint32 contactsPrec = 1; ///< ceux du sous-pas precedent (partage de masse)
						float32 mnx = 0.f, mny = 0.f, mxx = 0.f, mxy = 0.f; ///< boite englobante (etendue)
						NkBodyId id = 0;		 ///< 2026-09-29 : pour les contacts et les attaches
						float32 bodyAngle = 0.f; ///< angle du corps au debut du pas (ancres des attaches)
						// --- Pose et vitesse LOCALES au pas, pour les appuis (SolveSupports) ---
						bool support = false; ///< dynamique a rotation libre, et un corps de particules est un appui
						bool supportTouched = false; ///< une particule d'appui l'a touche pendant ce pas
						NkVec2f lPivot;				 ///< position locale du corps
						NkVec2f lVel;
						float32 lAngle = 0.f; ///< rotation locale depuis le debut du pas
						float32 lOmega = 0.f;
						NkVec2f gravity; ///< m/s^2 que le monde rigide lui applique
				};

				void SubStep(float32 h, int32 k) noexcept;
				void Predict(float32 h) noexcept;
				void SolveGrab() noexcept;
				void SolveLinks(float32 h) noexcept;
				void SolvePressure(float32 h) noexcept;
				void SolveShape() noexcept;
				void SolveParticles() noexcept;
				void PrepareRigids(NkPhysicsWorld *rigid) noexcept;
				void SolveRigids(float32 h, float32 t) noexcept;
				/**
				 * Les rigides dynamiques qui touchent un corps `stableSupport` : contact a deux cotes sur une pose
				 * locale.
				 */
				void SolveSupports(float32 h) noexcept;
				/**
				 * Fin du pas : UNE variation de vitesse (et de rotation) pour chaque rigide touche par un appui.
				 */
				void FinishSupports(float32 dt) noexcept;
				void SolveLimits() noexcept;
				void UpdateVelocities(float32 h) noexcept;
				void Viscosity() noexcept;
				void DampLinks() noexcept;
				void Weld() noexcept;
				void PurgeLinks() noexcept;
				void Compact(const NkVector<uint8> &garder) noexcept;
				void RecomputeRanges() noexcept;
				void RemoveNeighbor(uint32 a, uint32 b) noexcept;
				void Contact(NkParticle2D &p, const NkVec2f &n, float32 depth, float32 friction) noexcept;
				void BuildGrid() noexcept;
				void BuildPairs() noexcept;
				template <typename F> void ForPairs(F &&f) noexcept;
				template <typename F> void ForCells(float32 mnx, float32 mny, float32 mxx, float32 mxy, F &&f) noexcept;

				NkVector<int32> mCellStart;
				NkVector<int32> mCellEnd;
				NkVector<uint32> mSort;
				NkVector<uint32> mSortKey;
				NkVector<uint32> mPairs;
				NkVector<uint8> mIsFluid;
				int32 mGx = 0;
				int32 mGy = 0;
				float32 mCell = 0.24f;
				NkVec2f mOrigin;
				bool mGridValid = false;

				NkVector<Rigid> mRigids;
				bool mSupportPresent =
					false; ///< un corps de particules au moins est `stableSupport` (calcule a chaque pas)
				NkVector<uint32> mGrabbed;
				NkVector<NkVec2f> mGrabbedOffset;
				NkVec2f mGrabTarget;
				NkVector<NkVec2f> mTmpV2;
				NkVector<float32> mTmpF;

				NkFluidParams2D mFluid[static_cast<int32>(NkMaterialP2D::NK_MaterialP2D_Count)];
				uint32 mRandom = 0x9E3779B9u;
				uint32 mBrokenPurgeable = 0;

				// --- Le jeu (2026-09-29), NkParticles2DGame.cpp ---------------
				/**
				 * Contacts accumules sur le pas, PAR PARTICULE (remappes a la
				 * compaction) : bits de nature, somme des normales, dernier rigide et
				 * dernier autre corps touches.
				 */
				NkVector<uint8> mContactNature;
				NkVector<NkVec2f> mContactNormal;
				NkVector<uint32> mRigidContact;
				NkVector<uint32> mSoftContact;
				void RecordContact(uint32 i, uint8 nature, const NkVec2f &n, uint32 other) noexcept;
				void OpenStepContacts() noexcept;
				/**
				 * Paires du pas en cours, du pas precedent, et ce qui en sort.
				 */
				NkVector<NkEventP2D> mStepPairs;
				NkVector<NkEventP2D> mPrevPairs;
				NkVector<NkEventP2D> mStarts;
				NkVector<NkEventP2D> mEnds;
				void RecordPair(uint32 bodyId, uint32 other, NkEventKindP2D kind) noexcept;
				void CloseStepEvents() noexcept;
				/**
				 * Les rigides DECLENCHEURS du pas (formes 0, 1, 2 comme Rigid).
				 */
				NkVector<Rigid> mZones;
				void DetectZones() noexcept;
				/**
				 * Rigide de chaque attache pour ce pas (index dans mRigids, -1 = absent).
				 */
				NkVector<int32> mRigidAttachment;
				void PrepareAttachments(NkPhysicsWorld *world) noexcept;
				void SolveAttachments(float32 h, float32 t, int32 subStep) noexcept;
				/**
				 * Pose d'un rigide au temps t du pas (voir SolveRigids).
				 */
				void RigidPose(const Rigid &r, float32 t, NkVec2f &pivot, float32 &dA) const noexcept;

				/**
				 * Saisies par pointeur : une entree par pointeur, puis les particules
				 * tenues, bout a bout (pointeur, particule, decalage).
				 */
				struct Pointer {
						uint32 id = 0;
						NkVec2f target;
				};

				NkVector<Pointer> mPointers;
				NkVector<uint32> mPtrId;
				NkVector<uint32> mPtrParticle;
				NkVector<NkVec2f> mPtrOffset;
				void SolvePointerGrabs() noexcept;
				/**
				 * Suit les particules a travers une compaction (`remap` : ancien index
				 * -> nouveau, NK_P2D_NONE = disparue).
				 */
				void RemapGame(const NkVector<uint32> &remap) noexcept;

				float32 Random() noexcept; ///< [-1, 1), deterministe (xorshift32)
		};

		/**
		 * @brief Compliance XPBD pour une raideur [0,1] (1 = rigide).
		 * @param stiffness Raideur, ramenée dans [0, 1].
		 * @return La compliance (s²/kg) : 2e-5 (1 - raideur)³ + 1e-10, jamais nulle.
		 */
		float32 NkComplianceP2D(float32 stiffness) noexcept;
		/**
		 * @brief Densite de repos d'un fluide range en reseau hexagonal d'espacement s.
		 * @param s Espacement du réseau (m).
		 * @param h Rayon d'interaction (m).
		 * @return La somme des (1 - d / h)² sur les voisins du réseau à moins de h, la particule elle-même exclue :
		 *         c'est rho0.
		 */
		float32 NkLatticeDensityP2D(float32 s, float32 h) noexcept;

	} // namespace physics
} // namespace nkentseu

#endif // __NKENTSEU_NKPHYSICS_NKPARTICLES2D_H__
