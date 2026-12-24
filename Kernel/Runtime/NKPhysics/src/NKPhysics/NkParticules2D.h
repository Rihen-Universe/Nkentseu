// AUTEUR : Rihen
/**
 * @file NkParticules2D.h
 * @brief Le solveur unifié de particules 2D (corps mous, blobs, fluides, sable, cristaux, tissus, cordes), couplé
 *        dans les deux sens aux corps rigides de NkPhysicsWorld, et ce qu'il faut pour en faire un personnage de jeu.
 * @ingroup PhysicsModule
 * @note Le commentaire qui suit dit la méthode d'un sous-pas et l'ordre d'appel : Pas AVANT NkPhysicsWorld::Step.
 *       Les fonctions du jeu sont écrites dans NkParticules2DJeu.cpp.
 */
// =============================================================================
// NkParticules2D.h — SOLVEUR UNIFIE DE PARTICULES 2D : corps mous, blobs,
// fluides, sable, cristaux, tissus, cordes — couple aux corps rigides (2026-09-29).
//
// POURQUOI UN SOLVEUR A COTE DE NkPhysicsWorld, ET PAS DEDANS
//   NkPhysicsWorld resout des CORPS RIGIDES par impulses sequentielles. Une
//   gelee, un blob ou de l'eau n'ont pas de pose : ce sont des NUAGES de
//   particules tenus par des contraintes. La methode qui les traite tous d'un
//   seul geste est la dynamique par positions (Muller et al., « Position Based
//   Dynamics », 2006 ; Macklin et al., « Unified Particle Physics for Real-Time
//   Applications », SIGGRAPH 2014). Tout ce qui est ICI se touche : un blob
//   tombe dans l'eau, le sable s'amasse sur un tissu, un ballon rebondit sur un
//   cristal. C'est precisement ce que deux solveurs separes ne savent pas faire.
//
// ET POURQUOI PAS NkCloth POUR LE TISSU
//   NkCloth est un tissu 3D haute fidelite pour VETEMENTS : champ de distance du
//   corps, colliders animes, auto-collision par hachage. Il ne collisionne
//   qu'avec des FORMES. Un tissu 2D qui retient de l'eau ou recoit un blob doit
//   vivre dans le meme solveur que cette eau et ce blob. Les deux coexistent :
//   ils ne repondent pas a la meme question.
//
// LE COUPLAGE AVEC LES CORPS RIGIDES (dans les deux sens)
//   `Pas(dt, rigides)` lit les formes du NkPhysicsWorld (cercle, boite
//   orientee, capsule, segment 2D). Chaque contact particule / forme fait deux
//   choses :
//     POSITION   la particule sort de la forme (contrainte d'inegalite PBD) ;
//                le corps, lui, n'est deplace que par SON solveur ;
//     IMPULSION  sur la vitesse relative d'approche, impulse par impulse, la
//                vitesse du corps etant tenue a jour entre deux particules
//                (impulses sequentielles), frottement de Coulomb compris.
//   Un tas pose sur une caisse lui transmet ainsi son poids, et un blob lance
//   sur une caisse libre conserve la quantite de mouvement (temoin q6).
//   Un corps statique ou cinematique n'est que repoussant.
//   ⚠️ Appeler `Pas` AVANT `NkPhysicsWorld::Step` du meme pas fixe : les
//   impulses donnees ici sont integrees par le solveur rigide juste apres.
//
// LA METHODE D'UN SOUS-PAS (N sous-pas d'une iteration : Macklin 2019)
//   1. Predire     v += a h ; x* = x + v h           (gravite, vent, chaleur)
//   2. Grille      une construction par sous-pas, une liste de paires relue 4 fois
//   3. Saisie      la souris tire AVANT les contraintes
//   4. Liens       XPBD (Macklin 2016), rupture, plasticite de Maxwell (blob)
//   5. Pression    le ballon : contrainte d'AIRE (anneau gonfle)
//   6. Forme       appariement de forme (Muller 2005) : la gelee
//   7. Particules  double relaxation de densite (Clavet 2005) + collisions,
//                  frottement de Coulomb en positions (Macklin 2014 §6.1)
//   8. Rigides     contacts avec les corps de NkPhysicsWorld (voir plus haut)
//  8b. Attaches    particules tenues a un point d'un rigide (2026-09-29)
//   9. Limites     sol, murs, plafond (facultatifs)
//  10. Vitesses    v = (x - x_prec) / h, restitution
//  11. Viscosite   XSPH, moyenne ponderee (stable a toute viscosite <= 0,5)
//  12. Amortisseurs le long des liens (corps mous qui ne doivent pas rebondir)
//
// ET POUR LE JEU (2026-09-29, NkParticules2DJeu.cpp) : poussee AJOUTEE, contacts
// tenus sur le PAS ENTIER (le drapeau `contact` d'une particule, lui, meurt a
// chaque sous-pas), evenements DEBUT / FIN (rigides, zones, autres corps mous),
// parties nommees, attaches, saisies par pointeur, corps relies. Les zones
// (corps rigides NK_BODY_TRIGGER) se jugent une fois par pas, apres les sous-pas.
//
// UNITES : le metre, la seconde, le kilogramme — comme NkPhysicsWorld. Y vers le
// HAUT. La raideur est une COMPLIANCE (XPBD) : elle ne depend ni du pas ni du
// nombre de sous-pas, et pas davantage de l'unite de longueur.
//
// Zero STL. Aucune allocation par pas en regime etabli (les tampons grandissent
// puis restent).
// =============================================================================
#pragma once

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
		enum class NkMateriauP2D : uint8 {
			NK_BALLON = 0, ///< anneau + pression de gaz
			NK_BLOB,	   ///< fluide visco-elastique : coule comme une gelee, se coupe, se ressoude
			NK_GELEE,	   ///< grille + appariement de forme mou
			NK_EAU,		   ///< fluide peu visqueux
			NK_MIEL,	   ///< fluide tres visqueux, sans memoire de forme
			NK_SABLE,	   ///< granulaire : collisions + frottement fort
			NK_ATOMES,	   ///< reseau cristallin : liaisons cassables, chaleur
			NK_TISSU,	   ///< grille de liens, dechirable
			NK_CORDE,	   ///< chaine de liens (corde, pont)
			NK_COUNT
		};

		/**
		 * @brief Nom lisible d'un matériau, en français, pour l'interface.
		 * @param m Matériau.
		 * @return Une chaîne statique jamais nulle : "Ballon", "Blob", "Gelée", "Eau", "Miel", "Sable", "Atomes",
		 *         "Tissu", "Corde", ou "?" pour toute autre valeur (NK_COUNT compris).
		 */
		const char *NkMateriauP2DNom(NkMateriauP2D m) noexcept;
		/**
		 * @brief Dit si un matériau est traité en fluide : ses particules entrent dans la relaxation de densité, et la
		 *        gomme les efface une à une.
		 * @param m Matériau.
		 * @return Vrai pour NK_EAU, NK_MIEL et NK_BLOB ; faux pour tous les autres, NK_SABLE compris (il est
		 *         granulaire).
		 */
		bool NkEstFluideP2D(NkMateriauP2D m) noexcept;
		/**
		 * @brief Corps dont les liens forment une GRILLE nx * ny : ils ne sont jamais
		 * purges, car leur ordre sert d'index au rendu (cellules dechirees).
		 * @param m Matériau.
		 * @return Vrai pour NK_GELEE et NK_TISSU seulement.
		 */
		bool NkEstGrilleP2D(NkMateriauP2D m) noexcept;
		/**
		 * @brief Corps qui gagnent et perdent des liaisons en cours de route.
		 * @param m Matériau.
		 * @return Vrai pour NK_ATOMES et NK_BLOB seulement : Souder y refait des liaisons entre particules du même
		 *         matériau quand reglages.soudure est vrai.
		 */
		bool NkEstSoudableP2D(NkMateriauP2D m) noexcept;

		constexpr uint32 NK_P2D_AUCUN = 0xFFFFFFFFu;
		constexpr int32 NK_P2D_MAX_VOISINS = 8;

		// ---------------------------------------------------------------------
		// Donnees
		// ---------------------------------------------------------------------
		/**
		 * @brief Une particule du solveur : position, vitesse, rayon et masse, l'INDEX de son corps et ses voisins liés
		 *        par Relier (au plus NK_P2D_MAX_VOISINS). Une particule épinglée a invMasse nulle et ne bouge plus.
		 * @ingroup PhysicsModule
		 */
		struct NkParticule2D {
				NkVec2f pos;
				NkVec2f prec; ///< position au debut du sous-pas
				NkVec2f vit;
				NkVec2f repos;	 ///< position de repos LOCALE (appariement de forme)
				NkVec2f normale; ///< normale du dernier contact
				float32 masse = 1.f;
				float32 invMasse = 1.f;
				float32 rayon = 0.05f;
				float32 densite = 0.f;
				float32 densiteProche = 0.f;
				uint32 corps = 0; ///< INDEX du corps (change a la compaction ; l'id, lui, reste)
				uint32 voisins[NK_P2D_MAX_VOISINS] = {};
				uint8 nbVoisins = 0;
				bool epingle = false;
				bool contact = false;
				bool saisie = false;
		};

		/**
		 * @brief Le genre d'un lien entre deux particules. Relier pose toujours NK_LIAISON ; Couper ne retire des
		 *        listes de voisins que les liens NK_LIAISON.
		 * @ingroup PhysicsModule
		 */
		enum class NkGenreLien2D : uint8 {
			NK_STRUCTURE = 0, ///< arete de grille, maillon de corde
			NK_CISAILLEMENT,  ///< diagonale de grille (plus souple)
			NK_FLEXION,		  ///< saut d'un voisin (raideur de pliage)
			NK_LIAISON		  ///< liaison atomique ou ressort de blob (dynamique)
		};

		/**
		 * @brief Un lien (contrainte de distance XPBD) entre les particules d'INDEX a et b, rattaché à l'INDEX de corps
		 *        de a. Rompu, il reste dans `liens` (casse vrai) jusqu'à une purge, qui ne touche jamais aux liens
		 *        d'une grille.
		 * @ingroup PhysicsModule
		 */
		struct NkLien2D {
				uint32 a = 0;
				uint32 b = 0;
				uint32 corps = 0;
				float32 repos = 0.1f;
				float32 reposInitial = 0.1f;
				float32 tension = 0.f; ///< allongement relatif du dernier sous-pas (pour un rendu "Contraintes")
				NkGenreLien2D genre = NkGenreLien2D::NK_STRUCTURE;
				bool casse = false;
		};

		/**
		 * @brief Un corps de particules : son matériau, son id STABLE, sa plage contiguë de particules [debut, debut +
		 *        nombre) et ses paramètres, modifiables à chaud ; masseParticule ne s'applique aux particules déjà
		 *        posées que par AppliquerMasse.
		 * @ingroup PhysicsModule
		 */
		struct NkCorpsP2D {
				NkMateriauP2D mat = NkMateriauP2D::NK_BALLON;
				uint32 id = 0; ///< identifiant STABLE (l'index bouge a la compaction)
				uint64 utilisateur = 0; ///< donnee de l'appelant (une entite ECS emballee, par ex.)
				uint32 debut = 0;
				uint32 nombre = 0;
				uint32 lienDebut = 0; ///< grilles seulement
				uint32 lienNombre = 0;
				int32 nx = 0; ///< colonnes de la grille, ou nombre de points de l'anneau
				int32 ny = 0;
				float32 espacement = 0.1f;
				float32 aireRepos = 0.f;

				// --- Parametres (editables a chaud) --------------------------
				float32 raideur = 0.8f;		 ///< [0,1] 1 = rigide (convertie en compliance XPBD)
				float32 pression = 1.f;		 ///< ballon : aire cible / aire de repos. 0 = creve
				float32 friction = 0.4f;	 ///< [0,1]
				float32 rebond = 0.2f;		 ///< [0,1] restitution sur les statiques et les rigides
				float32 viscosite = 0.05f;	 ///< fluides : lissage XSPH [0, 0.5]
				float32 cohesion = 0.1f;	 ///< fluides : tension de surface [0, 1.5]
				float32 plasticite = 0.f;	 ///< blob : 1/s, vitesse a laquelle un ressort oublie sa longueur (Maxwell)
				float32 resistance = 0.f;	 ///< allongement de rupture (1.3 = casse a +30 %). 0 = incassable
				float32 masseParticule = 1.f; ///< kg
				float32 formeRaideur = 0.f;	 ///< appariement de forme [0,1] par sous-pas. 0 = desactive
				/**
				 * [0,1] amortisseur le long des liens (fraction de la vitesse relative
				 * d'etirement retiree par sous-pas). C'est ce qui empeche un blob de
				 * REBONDIR comme une balle : la viscosite XSPH lisse le cisaillement
				 * mais laisse passer le rebond d'ensemble (mesure : 0,99 m -> 0,81 m
				 * de remontee en passant de 0,1 a 0,4 de viscosite).
				 */
				float32 amortissement = 0.f;
				bool autoCollision = true;	 ///< collisions entre SES propres particules
				bool couplageRigide = true;	 ///< touche les corps de NkPhysicsWorld
				/**
				 * (2026-09-30) false : le corps est ETEINT (l'entite « inactive »
				 * d'Unkeny). Ses particules restent OU ELLES SONT : ni integrees, ni
				 * resolues, hors de la grille (donc sans aucun contact, ni entre
				 * elles, ni avec les rigides, ni avec les autres corps), ni saisies,
				 * ni dans les zones. Rallume, il repart immobile. AJOUTE A LA FIN,
				 * vrai par defaut : tout corps existant se simule comme avant.
				 */
				bool actif = true;
				/**
				 * Amortissement de l'air PROPRE a ce corps (1/s), ajoute a `reglages.amortAir`. 0 = le calcul d'avant,
				 * au bit pres. Un pont veut se calmer en deux secondes quand l'air du monde ne le freine presque pas.
				 */
				float32 freinAir = 0.f;
				/**
				 * vrai : ce corps est un APPUI pour les rigides dynamiques qui le touchent (une caisse sur un pont).
				 * Le contact ne les rebondit plus : il est resolu a deux cotes (la particule ET le rigide bougent, en
				 * position), puis le rigide recoit UNE variation de vitesse par pas (voir ResoudreAppuis). Faux = le
				 * contact d'avant. Limite : un rigide a rotation bloquee garde l'ancien contact, et tremble encore.
				 */
				bool appuiStable = false;
		};

		/**
		 * @brief La boite du monde. Facultative : un monde de jeu a son sol en corps
		 * statiques ; un bac a sable veut une boite fermee sans en poser.
		 * @ingroup PhysicsModule
		 */
		struct NkLimites2D {
				bool actif = true;
				float32 gauche = -12.f;
				float32 droite = 12.f;
				float32 bas = 0.f;
				float32 haut = 14.f;
				bool murs = true;	 ///< false : le sol s'arrete aux bords, ce qui tombe disparait
				bool plafond = true;
		};

		/**
		 * @brief Les réglages du monde de particules, lus à chaque Pas : gravité, sous-pas (ramenés entre 1 et 40),
		 *        échelle du temps (multiplie dt), température, vent, amortissement de l'air, collisions, soudure,
		 *        limites.
		 * @ingroup PhysicsModule
		 */
		struct NkReglagesP2D {
				NkVec2f gravite = NkVec2f(0.f, -9.81f);
				int32 sousPas = 8;
				float32 echelleTemps = 1.f;
				float32 temperature = 0.f; ///< [0,100] agitation thermique (atomes, fluides)
				float32 vent = 0.f;		   ///< m/s^2, horizontal
				float32 amortAir = 0.05f;  ///< 1/s
				bool collisions = true;
				bool soudure = true; ///< atomes et blobs refont des liaisons
				NkLimites2D limites;
		};

		/**
		 * @brief Les compteurs du dernier Pas, remis à zéro au début de chaque Pas ; energieCinetique est calculée à sa
		 *        fin (0 si le monde est vide ou le pas nul).
		 * @ingroup PhysicsModule
		 */
		struct NkStatsP2D {
				uint32 contacts = 0;
				uint32 contactsRigides = 0;
				uint32 ruptures = 0; ///< liaisons rompues pendant le DERNIER pas
				uint32 soudures = 0;
				float32 energieCinetique = 0.f; ///< J
				uint32 rupturesAttaches = 0; ///< attaches particule <-> rigide rompues pendant le DERNIER pas (2026-09-29)
		};

		// ---------------------------------------------------------------------
		// LE JEU (2026-09-29) : ce qu'il faut pour qu'un corps mou soit un
		// PERSONNAGE. Voir Applications/UnkenyEditor/design/00, § 4 (demande R15),
		// et NkParticules2DJeu.cpp, ou tout ceci est ecrit.
		// ---------------------------------------------------------------------

		/**
		 * @brief Contre quoi une particule a touche. Un OU de ces bits par particule.
		 * @ingroup PhysicsModule
		 */
		enum NkNatureContactP2D : uint8 {
			NK_P2D_CONTACT_STATIQUE = 1u << 0,	  ///< corps rigide STATIQUE (sol, mur)
			NK_P2D_CONTACT_CINEMATIQUE = 1u << 1, ///< corps rigide cinematique (plateforme mobile)
			NK_P2D_CONTACT_DYNAMIQUE = 1u << 2,	  ///< corps rigide dynamique (caisse)
			NK_P2D_CONTACT_LIMITES = 1u << 3,	  ///< la boite du monde (NkLimites2D)
			NK_P2D_CONTACT_MOU = 1u << 4,		  ///< un AUTRE corps de particules
		};

		/**
		 * @brief Resume des contacts d'un corps (ou d'une partie) sur le DERNIER PAS
		 * ENTIER, tous sous-pas reunis.
		 * ⚠️ POURQUOI « PAS ENTIER » : le drapeau `NkParticule2D::contact` est
		 * remis a faux a la fin de CHAQUE sous-pas (MajVitesses) -- apres Pas(),
		 * il n'en reste rien, et un jeu ne pouvait pas savoir qu'une gelee touchait
		 * le sol. Ce resume, lui, est tenu jusqu'au Pas suivant.
		 * @ingroup PhysicsModule
		 */
		struct NkContactCorpsP2D {
				uint32 particules = 0; ///< particules qui ont touche (et passent le filtre de pente)
				NkVec2f normale;	   ///< moyenne unitaire des normales, VERS le corps ((0, 1) = pose sur un sol)
				uint8 natures = 0;	   ///< OU des NkNatureContactP2D rencontrees
				uint32 statique = 0;   ///< particules par nature (une particule peut compter deux fois)
				uint32 cinematique = 0;
				uint32 dynamique = 0;
				uint32 limites = 0;
				uint32 mou = 0;
				NkBodyId rigide = 0; ///< le corps rigide le plus touche (0 = aucun)
				uint32 autreCorps = 0; ///< l'id STABLE de l'autre corps mou le plus touche (0 = aucun)
				/**
				 * @brief Dit si au moins une particule a touché (après le filtre de pente).
				 * @return Vrai si particules > 0.
				 */
				bool Touche() const noexcept {
					return particules > 0u;
				}
		};

		/**
		 * @brief (2026-12-08) Ce que des particules molles (corde, pont, tissu, gelee...) offrent comme
		 * SOL a un corps rigide : le resume de SolMouSous. Les fluides et le sable n'en offrent pas.
		 * @ingroup PhysicsModule
		 */
		struct NkSolMouP2D {
				bool touche = false;		///< au moins une particule porte le rigide (pente comprise)
				uint32 particules = 0;		///< combien
				NkVec2f normale{0.f, 0.f};	///< du SOL, vers le haut (opposee a celle notee sur la particule)
				NkVec2f vitesse{0.f, 0.f};	///< y : moyenne des particules touchees ; x : du corps mou ENTIER, 0 s'il est epingle
		};

		constexpr uint32 NK_SOLMOU_FLUIDES = 1u;	///< SolMouSous : ne pas ecarter fluides et sable (banc)
		constexpr uint32 NK_SOLMOU_VX_LOCALE = 2u; ///< SolMouSous : x lu sur les particules touchees (banc)
		constexpr uint32 NK_SOLMOU_VX_CORPS = 4u;  ///< SolMouSous : x du corps entier meme epingle (ancien calcul, banc)
		constexpr uint32 NK_SOLMOU_X_NUL = 8u;	   ///< SolMouSous : x toujours nul, meme libre (contre-epreuve de banc)

		/**
		 * @brief Un DEBUT ou une FIN de contact d'un corps mou, pour les evenements de jeu.
		 * @ingroup PhysicsModule
		 */
		enum class NkGenreEvenementP2D : uint8 {
			NK_RIGIDE = 0, ///< `autre` = NkBodyId d'un corps rigide solide
			NK_ZONE,	   ///< `autre` = NkBodyId d'un corps rigide DECLENCHEUR (NK_BODY_TRIGGER)
			NK_CORPS_MOU   ///< `autre` = id STABLE d'un autre corps mou (`corps` < `autre`)
		};
		/**
		 * @brief Une paire de contact (corps mou, autre), élément de ContactsDebut, ContactsFin et ContactsEnCours ;
		 *        `genre` dit ce que désigne `autre`.
		 * @ingroup PhysicsModule
		 */
		struct NkEvenementP2D {
				uint32 corps = 0; ///< id STABLE du corps mou
				uint32 autre = 0;
				NkGenreEvenementP2D genre = NkGenreEvenementP2D::NK_RIGIDE;
		};

		/**
		 * @brief Une PARTIE NOMMEE d'un corps : un sous-ensemble de ses particules (la
		 * tete, un bras, les pieds), poussee et lue separement.
		 * ⚠️ Les particules sont tenues par INDEX, remappe a chaque compaction : une
		 * partie survit a la disparition d'un AUTRE corps, et perd seulement les
		 * particules gommees d'elle-meme.
		 * @ingroup PhysicsModule
		 */
		struct NkPartieP2D {
				uint32 id = 0;	  ///< identifiant STABLE de la partie
				uint32 corps = 0; ///< id STABLE du corps
				char nom[24] = {};
				uint32 debut = 0; ///< dans NkParticules2D::partiesParticules
				uint32 nombre = 0;
		};

		/**
		 * @brief Une particule ATTACHEE a un point d'un corps rigide (des parties molles
		 * sur un personnage rigide). Resolue a chaque sous-pas apres les contacts
		 * rigides ; le rigide recoit les impulses en retour (les deux sens).
		 * @ingroup PhysicsModule
		 */
		struct NkAttacheP2D {
				uint32 corps = 0;	  ///< id STABLE du corps mou (verification)
				uint32 particule = 0; ///< INDEX, remappe a chaque compaction
				NkBodyId rigide = 0;
				NkVec2f ancre;			///< point dans le REPERE du rigide (position + angle)
				float32 raideur = 1.f;	///< [0,1] comme les liens (compliance XPBD)
				float32 rupture = 0.f;	///< m : au-dela de cet ecart, l'attache CASSE. 0 = incassable
				float32 ecart = 0.f;	///< ecart particule / ancre qui RESTE apres correction, dernier sous-pas (m)
				float32 tension = 0.f;	///< ecart AVANT correction, dernier sous-pas (m) : ce que la matiere a tire
				bool casse = false;
		};

		/**
		 * @brief Les paramètres de la relaxation de densité (Clavet 2005) d'un matériau. Fixés par le constructeur de
		 *        NkParticules2D (h = 0,22 m et rho0 communs à tous, kPression et kProche selon le matériau) ; aucune
		 *        fonction publique ne les change, ParamsFluide en rend une copie.
		 * @ingroup PhysicsModule
		 */
		struct NkParamsFluide2D {
				float32 h = 0.22f;		  ///< rayon d'interaction (m)
				float32 rho0 = 1.f;		  ///< densite de repos, calculee sur un reseau hexagonal
				float32 kPression = 0.2f; ///< sans dimension : deplacement en fraction de h
				float32 kProche = 0.12f;
		};

		// ---------------------------------------------------------------------
		// NkParticules2D
		// ---------------------------------------------------------------------
		/**
		 * @brief Le solveur unifié de particules 2D (dynamique par positions, XPBD) : corps mous, fluides, sable,
		 *        cristaux, tissus et cordes dans un même monde, couplé dans les deux sens aux corps rigides d'un
		 *        NkPhysicsWorld. Un corps se désigne par son INDEX, qui change à chaque compaction, ou par son id
		 *        STABLE (IndexCorps passe de l'un à l'autre).
		 * @ingroup PhysicsModule
		 */
		class NkParticules2D {
			public:
				NkParticules2D();

				/**
				 * @brief Vide le monde : particules, liens, corps, parties, attaches, saisies, contacts, événements et
				 *        compteurs. Garde reglages, les paramètres de fluide, prochainId et prochainIdPartie : un id
				 *        stable n'est jamais redonné.
				 */
				void Vider() noexcept;

				/**
				 * @brief Un pas FIXE de duree dt, redecoupe en sous-pas. `rigides` peut
				 * etre nul : aucun couplage. Voir l'en-tete pour l'ORDRE d'appel.
				 * @param dt Durée du pas fixe (s), multipliée par reglages.echelleTemps puis découpée en
				 *           reglages.sousPas sous-pas (ramenés entre 1 et 40). Un pas nul fige le monde et garde ses
				 *           contacts, sans événement.
				 * @param rigides Le monde de corps rigides à coupler, ou nullptr. Les particules sorties du monde sont
				 *                retirées à la fin du pas (compaction : les INDEX changent).
				 */
				void Pas(float32 dt, NkPhysicsWorld *rigides = nullptr) noexcept;

				// --- Construction (voir NkParticules2DFabrique.h) --------------
				/**
				 * @brief Ouvre un corps. Ses particules doivent etre ajoutees AVANT
				 * d'en ouvrir un autre : un corps est une plage contigue.
				 * @param mat Matériau du corps.
				 * @return L'INDEX du nouveau corps (son id STABLE est corps[index].id). Régler
				 *         corps[index].masseParticule AVANT d'ajouter les particules : leur masse est copiée à l'ajout.
				 */
				uint32 NouveauCorps(NkMateriauP2D mat) noexcept;
				/**
				 * @brief Ajoute une particule immobile au corps `corps`, avec la masse corps[corps].masseParticule.
				 *        L'index n'est pas vérifié.
				 * @param corps INDEX du corps : le dernier ouvert par NouveauCorps.
				 * @param pos Position (m).
				 * @param rayon Rayon (m).
				 * @return L'INDEX de la particule.
				 */
				uint32 AjouterParticule(uint32 corps, const NkVec2f &pos, float32 rayon) noexcept;
				/**
				 * @brief Repos = distance actuelle.
				 * @param a INDEX de la première particule ; le lien prend le corps de celle-ci.
				 * @param b INDEX de la seconde particule.
				 * @param genre Genre du lien. Les listes de voisins ne sont pas touchées (voir Relier).
				 * @return L'INDEX du lien dans `liens`.
				 */
				uint32 AjouterLien(uint32 a, uint32 b, NkGenreLien2D genre) noexcept;
				/**
				 * @brief Lien DYNAMIQUE : tient a jour les listes de voisins. false si
				 * deja relies ou si l'un des deux est sature.
				 * @param a INDEX de la première particule ; le lien prend le corps de celle-ci.
				 * @param b INDEX de la seconde particule.
				 * @param repos Longueur de repos (m).
				 * @return Vrai si le lien NK_LIAISON est posé ; faux si a == b, si l'une des deux a déjà
				 *         NK_P2D_MAX_VOISINS voisins, ou si elles sont déjà reliées.
				 */
				bool Relier(uint32 a, uint32 b, float32 repos) noexcept;
				/**
				 * @brief Ce qui depend de TOUTES les particules d'un corps : positions de
				 * repos, aire de l'anneau, plages de liens.
				 * @param corps INDEX du corps ; sans particule, rien n'est fait. Les plages de TOUS les corps sont
				 *              recalculées.
				 */
				void FinaliserCorps(uint32 corps) noexcept;

				// --- Requetes --------------------------------------------------
				/**
				 * @brief La particule la plus proche d'un point, parmi les corps actifs, au sens de d² - rayon² (d :
				 *        distance au centre de la particule).
				 * @param p Point (m).
				 * @param rayonMax Portée (m) : seules comptent les particules où d² - rayon² < rayonMax².
				 * @return L'INDEX de la particule, ou -1.
				 */
				int32 ParticuleProche(const NkVec2f &p, float32 rayonMax) const noexcept;
				/**
				 * @brief Retrouve l'INDEX d'un corps à partir de son id STABLE (recherche linéaire).
				 * @param id Id STABLE du corps.
				 * @return L'INDEX, ou -1 (id 0 ou inconnu).
				 */
				int32 IndexCorps(uint32 id) const noexcept;
				/**
				 * @brief Le centre du corps : moyenne SIMPLE des positions de ses particules, sans pondération par la
				 *        masse. L'index n'est pas vérifié.
				 * @param corps INDEX du corps.
				 * @return Le centre (m), ou (0, 0) si le corps est vide.
				 */
				NkVec2f CentreCorps(uint32 corps) const noexcept;
				/**
				 * @brief La vitesse du corps : moyenne simple des vitesses de ses particules, épinglées comprises.
				 *        L'index n'est pas vérifié.
				 * @param corps INDEX du corps.
				 * @return La vitesse (m/s), ou (0, 0) si le corps est vide.
				 */
				NkVec2f VitesseCorps(uint32 corps) const noexcept;
				/**
				 * @brief La boîte englobante du corps, rayons des particules compris. L'index n'est pas vérifié.
				 * @param corps INDEX du corps.
				 * @param mn Reçoit le coin bas gauche ; (1e9, 1e9) si le corps est vide.
				 * @param mx Reçoit le coin haut droit ; (-1e9, -1e9) si le corps est vide.
				 */
				void BoiteCorps(uint32 corps, NkVec2f &mn, NkVec2f &mx) const noexcept;
				/**
				 * @brief Les paramètres de fluide d'un matériau, en copie : ils ne se changent pas de l'extérieur.
				 * @param m Matériau (NK_COUNT n'est pas vérifié).
				 * @return Une copie des paramètres.
				 */
				NkParamsFluide2D ParamsFluide(NkMateriauP2D m) const noexcept;
				/**
				 * @brief Compte les liens non rompus, tous corps confondus.
				 * @return Le nombre de liens dont casse est faux.
				 */
				uint32 LiensActifs() const noexcept;
				/**
				 * @brief Compte les liens non rompus d'un corps.
				 * @param corps INDEX du corps.
				 * @return Le nombre de liens non rompus rattachés à ce corps.
				 */
				uint32 LiensActifsDuCorps(uint32 corps) const noexcept;

				// --- Editions --------------------------------------------------
				/**
				 * @brief Retire un corps et toutes ses particules (compaction). Les INDEX des corps et des particules
				 *        qui suivent changent ; liens, parties, attaches et saisies par pointeur suivent ; la saisie à
				 *        la souris est lâchée.
				 * @param corps INDEX du corps ; hors bornes, rien n'est fait.
				 */
				void SupprimerCorps(uint32 corps) noexcept;
				/**
				 * @brief Gomme : les particules LIBRES (fluides, sable, atomes, blob) sont
				 * effacees une a une ; un corps structure l'est en entier.
				 * @param p Centre de la gomme (m).
				 * @param rayon Rayon de la gomme (m) : une particule est touchée si son centre est à moins de rayon +
				 *              son propre rayon.
				 * @return Le nombre de particules effacées (0 si rien n'est touché). Les INDEX changent (compaction).
				 */
				uint32 Gommer(const NkVec2f &p, float32 rayon) noexcept;
				/**
				 * @brief Rompt tous les liens qui croisent le segment [a,b].
				 * @param a Première extrémité du segment (m).
				 * @param b Seconde extrémité du segment (m).
				 * @return Le nombre de liens rompus. Un ballon coupé perd sa pression (pression = 0).
				 */
				uint32 Couper(const NkVec2f &a, const NkVec2f &b) noexcept;
				/**
				 * @brief Souffle radial : chaque particule libre à moins de `rayon` de c reçoit, en s'éloignant de c,
				 *        la vitesse vitesse * (1 - d / rayon)². Les particules épinglées ne bougent pas.
				 * @param c Centre de l'explosion (m).
				 * @param rayon Portée (m).
				 * @param vitesse Vitesse ajoutée au centre (m/s), qui décroît jusqu'à 0 au bord.
				 */
				void Explosion(const NkVec2f &c, float32 rayon, float32 vitesse) noexcept;
				/**
				 * @brief Attire (acceleration > 0) ou repousse vers c. A appeler a chaque pas.
				 * @param c Centre de l'aimant (m).
				 * @param rayon Portée (m).
				 * @param acceleration Accélération au centre (m/s²), qui décroît linéairement jusqu'au bord ; négative,
				 *                     elle repousse. Les particules sont aussi un peu freinées près du centre.
				 * @param dt Durée du pas (s).
				 */
				void Aimant(const NkVec2f &c, float32 rayon, float32 acceleration, float32 dt) noexcept;
				/**
				 * @brief Déplace toutes les particules du corps, épinglées comprises, sans changer leur vitesse (la
				 *        position et celle du début de sous-pas bougent ensemble). L'index n'est pas vérifié.
				 * @param corps INDEX du corps.
				 * @param delta Déplacement (m).
				 */
				void Translater(uint32 corps, const NkVec2f &delta) noexcept;
				/**
				 * @brief REMPLACE la vitesse de chaque particule libre du corps (AjouterVitesse, elle, ajoute). L'index
				 *        n'est pas vérifié.
				 * @param corps INDEX du corps.
				 * @param v Vitesse (m/s).
				 */
				void AppliquerVitesse(uint32 corps, const NkVec2f &v) noexcept;
				/**
				 * @brief Épingle une particule libre, ou libère une particule épinglée ; sa vitesse est remise à zéro.
				 * @param particule INDEX de la particule ; hors bornes, rien n'est fait.
				 */
				void BasculerEpingle(uint32 particule) noexcept;
				/**
				 * @brief Épingle ou libère toutes les particules d'un corps ; leurs vitesses sont remises à zéro.
				 *        L'index n'est pas vérifié.
				 * @param corps INDEX du corps.
				 * @param epingle Vrai pour épingler, faux pour libérer.
				 */
				void EpinglerCorps(uint32 corps, bool epingle) noexcept;
				/**
				 * @brief Applique corps[corps].masseParticule (0,001 kg au moins) à toutes les particules du corps ;
				 *        les épinglées restent immobiles. L'index n'est pas vérifié.
				 * @param corps INDEX du corps.
				 */
				void AppliquerMasse(uint32 corps) noexcept;

				// --- Saisie a la souris ---------------------------------------
				/**
				 * @brief Commence la saisie à la souris : lâche la précédente, prend toutes les particules des corps
				 *        actifs dont le centre est à moins de `rayon` de p, ou à défaut la plus proche à 2,5 rayons
				 *        (ParticuleProche). Une particule déjà tenue par un pointeur peut être prise aussi.
				 * @param p Position du curseur (m).
				 * @param rayon Rayon de prise (m).
				 * @return Vrai si au moins une particule est prise.
				 */
				bool SaisirDebut(const NkVec2f &p, float32 rayon) noexcept;
				/**
				 * @brief Déplace la cible de la saisie à la souris ; les particules tenues la suivent pendant les
				 *        sous-pas suivants.
				 * @param p Nouvelle cible (m).
				 */
				void SaisirVers(const NkVec2f &p) noexcept;
				/**
				 * @brief Lâche toutes les particules de la saisie à la souris ; leur drapeau saisie repasse à faux,
				 *        même si un pointeur les tient aussi.
				 */
				void SaisirFin() noexcept;
				/**
				 * @brief Dit si la saisie à la souris tient au moins une particule.
				 * @return Vrai si elle tient au moins une particule.
				 */
				bool EnSaisie() const noexcept {
					return mSaisis.Size() > 0;
				}
				/**
				 * @brief La dernière cible de la saisie à la souris ; elle reste après SaisirFin.
				 * @return La cible (m).
				 */
				NkVec2f CibleSaisie() const noexcept {
					return mCibleSaisie;
				}

				// =============================================================
				// LE JEU (2026-09-29) — NkParticules2DJeu.cpp
				// Tout ce qui suit AJOUTE ; rien de ce qui precede ne change de sens.
				// =============================================================

				// --- Pousser SANS ecraser (manque M5b) -------------------------
				// ⚠️ AppliquerVitesse REMPLACE la vitesse de chaque particule : appelee a
				// chaque pas pour marcher, elle annule la gravite et fige la forme.
				// Celles-ci AJOUTENT : la deformation et la gravite sont gardees.
				/**
				 * @brief v += dv pour chaque particule libre du corps.
				 * @param corps INDEX du corps ; hors bornes, rien n'est fait.
				 * @param dv Vitesse ajoutée (m/s).
				 */
				void AjouterVitesse(uint32 corps, const NkVec2f &dv) noexcept;
				/**
				 * @brief Une FORCE totale (N) repartie selon la masse : chaque particule libre
				 * recoit l'acceleration F / M. A appeler a chaque pas, avec son dt.
				 * @param corps INDEX du corps ; hors bornes ou tout épinglé, rien n'est fait.
				 * @param force Force totale (N) ; M est la masse des seules particules libres.
				 * @param dt Durée du pas (s).
				 */
				void AppliquerForce(uint32 corps, const NkVec2f &force, float32 dt) noexcept;
				/**
				 * @brief Une acceleration (m/s^2) uniforme, quelle que soit la masse.
				 * @param corps INDEX du corps ; hors bornes, rien n'est fait.
				 * @param acceleration Accélération (m/s²), ajoutée comme acceleration * dt à chaque particule libre.
				 * @param dt Durée du pas (s).
				 */
				void AppliquerAcceleration(uint32 corps, const NkVec2f &acceleration, float32 dt) noexcept;
				/**
				 * @brief Un COUPLE (N.m) autour du centre de masse : le corps ROULE.
				 * @param corps INDEX du corps ; hors bornes, tout épinglé ou d'inertie nulle, rien n'est fait.
				 * @param couple Couple (N.m), sens trigonométrique. Le centre de masse et l'inertie sont ceux des
				 *               seules particules libres.
				 * @param dt Durée du pas (s).
				 */
				void AppliquerCouple(uint32 corps, float32 couple, float32 dt) noexcept;
				/**
				 * @brief La vitesse angulaire d'ensemble (rad/s, sens trigonometrique) :
				 * moment cinetique / moment d'inertie, autour du centre de masse.
				 * @param corps INDEX du corps.
				 * @return La vitesse angulaire (rad/s), toutes particules comptées, épinglées comprises ; 0 si l'index
				 *         est hors bornes ou l'inertie nulle.
				 */
				float32 VitesseAngulaireCorps(uint32 corps) const noexcept;
				/**
				 * @brief Retire la part `fraction` [0,1] de la rotation d'ensemble, sans
				 * toucher a la translation ni a la deformation. C'est ce qui empeche un
				 * personnage mou pousse sur un sol qui frotte de ROULER -- et de
				 * rebondir sur ses coins (mesure du banc Gelee, 2026-09-29).
				 * @param corps INDEX du corps ; hors bornes, rien n'est fait.
				 * @param fraction Part retirée, ramenée dans [0, 1] ; 0 ou moins ne fait rien. Avec des particules
				 *                 épinglées, la translation peut changer un peu : le centre les compte, la correction
				 *                 non.
				 */
				void FreinerRotation(uint32 corps, float32 fraction) noexcept;

				// --- Parties nommees (decision de Rihen du 2026-09-29) ---------
				/**
				 * @brief Cree une partie du corps `corps` (INDEX) avec les particules
				 * `relatives` (0 = premiere particule du corps). Rend son id (0 = refus :
				 * corps inconnu, nom vide ou deja pris, aucune particule valide).
				 * @param corps INDEX du corps.
				 * @param nom Nom de la partie, unique dans le corps ; tronqué à 23 caractères.
				 * @param relatives Indices RELATIFS au corps (0 = sa première particule) ; ceux qui sortent du corps
				 *                  sont ignorés.
				 * @param nombre Nombre d'indices dans `relatives`.
				 * @return L'id STABLE de la partie, ou 0 (refus).
				 */
				uint32 CreerPartie(uint32 corps, const char *nom, const uint32 *relatives, uint32 nombre) noexcept;
				/**
				 * @brief Les particules du corps dans le disque (centre, rayon).
				 * @param corps INDEX du corps.
				 * @param nom Nom de la partie (voir CreerPartie).
				 * @param centre Centre du disque (m).
				 * @param rayon Rayon du disque (m) : une particule y entre si son centre y est.
				 * @return L'id de la partie, ou 0 (aucune particule dans le disque, ou refus de CreerPartie).
				 */
				uint32 CreerPartieZone(uint32 corps, const char *nom, const NkVec2f &centre, float32 rayon) noexcept;
				/**
				 * @brief Les particules du corps dans la boite [mn, mx].
				 * @param corps INDEX du corps.
				 * @param nom Nom de la partie (voir CreerPartie).
				 * @param mn Coin bas gauche (m).
				 * @param mx Coin haut droit (m).
				 * @return L'id de la partie, ou 0 (aucun centre de particule dans la boîte, ou refus de CreerPartie).
				 */
				uint32 CreerPartieBoite(uint32 corps, const char *nom, const NkVec2f &mn, const NkVec2f &mx) noexcept;
				/**
				 * @brief Retire une partie ; ses particules restent dans le corps.
				 * @param partie Id de la partie ; inconnu, rien n'est fait.
				 */
				void SupprimerPartie(uint32 partie) noexcept;
				/**
				 * @brief L'id de la partie `nom` du corps d'id STABLE `corpsId`, ou 0.
				 * @param corpsId Id STABLE du corps (pas son INDEX).
				 * @param nom Nom cherché.
				 * @return L'id de la partie, ou 0.
				 */
				uint32 TrouverPartie(uint32 corpsId, const char *nom) const noexcept;
				/**
				 * @brief Retrouve l'indice d'une partie dans `parties` à partir de son id.
				 * @param partie Id de la partie.
				 * @return L'indice dans `parties`, ou -1 (id 0 ou inconnu).
				 */
				int32 IndexPartie(uint32 partie) const noexcept;
				/**
				 * @brief v += dv pour chaque particule libre de la partie.
				 * @param partie Id de la partie ; inconnu, rien n'est fait.
				 * @param dv Vitesse ajoutée (m/s).
				 */
				void AjouterVitessePartie(uint32 partie, const NkVec2f &dv) noexcept;
				/**
				 * @brief Une force totale répartie selon la masse sur les particules libres de la partie : chacune
				 *        reçoit F dt / M (M : masse des libres).
				 * @param partie Id de la partie ; inconnu ou tout épinglé, rien n'est fait.
				 * @param force Force totale (N).
				 * @param dt Durée du pas (s).
				 */
				void AppliquerForcePartie(uint32 partie, const NkVec2f &force, float32 dt) noexcept;
				/**
				 * @brief Le centre de la partie : moyenne simple des positions de ses particules.
				 * @param partie Id de la partie.
				 * @return Le centre (m), ou (0, 0) si la partie est inconnue.
				 */
				NkVec2f CentrePartie(uint32 partie) const noexcept;
				/**
				 * @brief La vitesse de la partie : moyenne simple des vitesses de ses particules, épinglées comprises.
				 * @param partie Id de la partie.
				 * @return La vitesse (m/s), ou (0, 0) si la partie est inconnue.
				 */
				NkVec2f VitessePartie(uint32 partie) const noexcept;

				// --- Contacts tenus sur le pas (manque M5a) --------------------
				/**
				 * @brief Les contacts du corps pendant le DERNIER Pas. `normaleYMin` filtre par
				 * pente : 0,7 ne garde que ce qui porte (sol a moins de 45 degres) ;
				 * -2 (defaut) garde tout, murs et plafond compris.
				 * @param corps INDEX du corps ; hors bornes, le résumé est vide.
				 * @param normaleYMin Seuil sur la composante y de la normale unitaire de chaque particule ; une
				 *                    particule en dessous est ignorée.
				 * @return Le résumé ; rigide et autreCorps y sont les plus fréquents parmi les huit premiers ids
				 *         distincts rencontrés.
				 */
				NkContactCorpsP2D ContactCorps(uint32 corps, float32 normaleYMin = -2.f) const noexcept;
				/**
				 * @brief Les contacts d'une partie pendant le DERNIER Pas, comme ContactCorps.
				 * @param partie Id de la partie ; inconnue, le résumé est vide.
				 * @param normaleYMin Seuil de pente, comme pour ContactCorps.
				 * @return Le résumé. Attention : rigide et autreCorps y sont ceux de la DERNIÈRE particule en contact,
				 *         pas les plus touchés comme dans ContactCorps.
				 */
				NkContactCorpsP2D ContactPartie(uint32 partie, float32 normaleYMin = -2.f) const noexcept;
				/**
				 * @brief (2026-12-08) Le rigide `rigide` se tient-il SUR des particules molles ? Garde celles qu'il
				 * a touchees au dernier Pas, hors fluides et sable, dont la normale de sol (l'opposee de
				 * celle notee) a y >= normaleYMin : un mur de particules est ecarte. Vitesse : y = moyenne
				 * des particules touchees ; x = celle du corps mou ENTIER (les particules sous les pieds
				 * suivent le personnage : leur x ajouterait sa vitesse a sa cible), et 0 si ce corps a une
				 * particule epinglee (un sol fixe ne transporte personne ; sa moyenne n'est que l'entrainement
				 * par frottement du personnage lui-meme).
				 * `options` (0 en jeu) : NK_SOLMOU_FLUIDES garde aussi fluides et sable, NK_SOLMOU_VX_LOCALE
				 * lit x sur les particules touchees, NK_SOLMOU_VX_CORPS rend l'ancien calcul (moyenne meme
				 * epingle), NK_SOLMOU_X_NUL force x a 0 ; ce sont des contre-epreuves de banc, pas des reglages.
				 * @param rigide Id du corps rigide ; 0 rend un résumé vide.
				 * @param normaleYMin Seuil sur la composante y de la normale de SOL (orientée vers le haut).
				 * @param options OU de NK_SOLMOU_* (contre-épreuves de banc) ; 0 en jeu.
				 * @return Le résumé, calculé sur le SEUL corps mou actif qui touche le rigide par le plus de
				 *         particules.
				 */
				NkSolMouP2D SolMouSous(NkBodyId rigide, float32 normaleYMin, uint32 options = 0u) const noexcept;

				// --- Evenements DEBUT / FIN (manque M5e) -----------------------
				/**
				 * @brief Les paires (corps mou, autre) qui ont COMMENCE, ou CESSE, de se
				 * toucher pendant le dernier Pas : rigides, zones (declencheurs),
				 * autres corps mous. Un corps disparu donne sa FIN au Pas suivant.
				 * @return Les paires qui ont commencé à se toucher pendant le dernier Pas.
				 */
				const NkVector<NkEvenementP2D> &ContactsDebut() const noexcept {
					return mDebuts;
				}
				/**
				 * @brief Les paires qui ont cessé de se toucher pendant le dernier Pas (voir ContactsDebut).
				 * @return Les paires FIN, valables jusqu'au Pas suivant.
				 */
				const NkVector<NkEvenementP2D> &ContactsFin() const noexcept {
					return mFins;
				}
				/**
				 * @brief Les paires en contact au dernier Pas (la « photo » dont sont tires
				 * DEBUT et FIN).
				 * @return Les paires en contact au dernier Pas.
				 */
				const NkVector<NkEvenementP2D> &ContactsEnCours() const noexcept {
					return mPairesPrec;
				}

				// --- Attache particule <-> rigide (manque M5f) ------------------
				/**
				 * @brief Attache la particule `particule` (INDEX) au rigide `rigide` du monde,
				 * a l'endroit OU ELLE EST. Rend l'index de l'attache, ou -1.
				 * @param particule INDEX de la particule.
				 * @param monde Le monde qui contient le rigide ; sa pose y est lue pour placer l'ancre.
				 * @param rigide Id du rigide. L'angle est lu comme une rotation autour de z seulement.
				 * @param raideur Raideur, ramenée dans [0, 1], convertie en compliance XPBD.
				 * @param rupture Écart (m) au-delà duquel l'attache casse ; 0 ou moins = incassable.
				 * @return L'indice de l'attache dans `attaches`, ou -1 (rigide inconnu, particule hors bornes).
				 */
				int32 Attacher(uint32 particule, const NkPhysicsWorld &monde, NkBodyId rigide, float32 raideur = 1.f,
							   float32 rupture = 0.f) noexcept;
				/**
				 * @brief Attache chaque particule du corps a moins de `rayon` de `point`.
				 * @param corps INDEX du corps ; hors bornes, rien n'est fait.
				 * @param point Centre de la zone (m).
				 * @param rayon Rayon de la zone (m).
				 * @param monde Le monde qui contient le rigide.
				 * @param rigide Id du rigide.
				 * @param raideur Raideur [0, 1], comme pour Attacher.
				 * @param rupture Écart de rupture (m), comme pour Attacher.
				 * @return Le nombre d'attaches posées.
				 */
				uint32 AttacherZone(uint32 corps, const NkVec2f &point, float32 rayon, const NkPhysicsWorld &monde,
									NkBodyId rigide, float32 raideur = 1.f, float32 rupture = 0.f) noexcept;
				/**
				 * @brief Retire toutes les attaches vers ce rigide (0 = toutes).
				 * @param rigide Id du rigide, ou 0 pour toutes les attaches.
				 * @return Le nombre d'attaches retirées, rompues comprises.
				 */
				uint32 Detacher(NkBodyId rigide) noexcept;
				/**
				 * @brief Compte les attaches non rompues. Une attache rompue reste dans `attaches` (casse vrai) jusqu'à
				 *        Detacher ou la disparition de sa particule.
				 * @return Le nombre d'attaches dont casse est faux.
				 */
				uint32 AttachesActives() const noexcept;
				/**
				 * @brief Les rigides ont ete REFAITS (photo restauree, scene rechargee) : leurs
				 * ids ont change. `anciens[i]` devient `nouveaux[i]`, tous a la fois --
				 * un remplacement un par un confondrait un ancien id et un nouveau.
				 * @param anciens Les anciens ids, n éléments ; nullptr ne fait rien.
				 * @param nouveaux Les nouveaux ids, dans le même ordre ; nullptr ne fait rien.
				 * @param n Nombre de couples. Attaches, paires de contact (sauf entre corps mous) et contacts notés
				 *          sont remappés.
				 */
				void RemapperRigides(const NkBodyId *anciens, const NkBodyId *nouveaux, uint32 n) noexcept;

				// --- Relier deux corps (decision de Rihen, 2026-09-29) ---------
				/**
				 * @brief Relie chaque particule du corps `a` a la particule du corps `b` la
				 * plus proche, si elle est a moins de `portee` : des liens DYNAMIQUES
				 * (NK_LIAISON, par Relier), qui prennent les parametres du corps `a`
				 * (raideur, resistance). Rend le nombre de liens poses.
				 * ⚠️ Pas AjouterLien : un lien de structure pose apres coup casse la
				 * contiguite des liens d'une grille (gelee, tissu), dont le rendu se sert.
				 * @param a INDEX du corps dont chaque particule cherche sa voisine ; les liens prennent ses paramètres.
				 * @param b INDEX de l'autre corps (différent de a).
				 * @param portee Distance maximale (m) ; 0 ou moins ne relie rien.
				 * @return Le nombre de liens posés (Relier refuse une particule qui a déjà NK_P2D_MAX_VOISINS voisins).
				 */
				uint32 RelierCorps(uint32 a, uint32 b, float32 portee) noexcept;

				// --- Saisie PAR POINTEUR (manque M5d) --------------------------
				// ⚠️ SaisirDebut/Vers/Fin ne tiennent qu'UNE saisie, pour tous les corps a
				// la fois. Celles-ci en tiennent une par POINTEUR (doigts, souris,
				// manettes), restreintes a un corps si demande, sans jamais voler une
				// particule deja tenue. Les deux coexistent.
				/**
				 * @brief `corps` : INDEX du seul corps a prendre, ou -1 pour tous. Rend le
				 * nombre de particules prises (0 = rien sous le pointeur).
				 * @param pointeur Id du pointeur, libre à l'appelant ; sa saisie précédente est lâchée d'abord.
				 * @param p Position du pointeur (m).
				 * @param rayon Rayon de prise (m) ; à défaut, la particule libre la plus proche à 2,5 rayons.
				 * @param corps INDEX du seul corps à prendre, ou -1.
				 * @return Le nombre de particules prises ; à 0, le pointeur n'est pas enregistré.
				 */
				uint32 SaisirPointeurDebut(uint32 pointeur, const NkVec2f &p, float32 rayon, int32 corps = -1) noexcept;
				/**
				 * @brief Déplace la cible d'un pointeur ; un pointeur sans saisie est ignoré.
				 * @param pointeur Id du pointeur.
				 * @param p Nouvelle cible (m).
				 */
				void SaisirPointeurVers(uint32 pointeur, const NkVec2f &p) noexcept;
				/**
				 * @brief Lâche la saisie d'un pointeur ; les particules que la saisie à la souris tient aussi restent
				 *        tenues.
				 * @param pointeur Id du pointeur.
				 */
				void SaisirPointeurFin(uint32 pointeur) noexcept;
				/**
				 * @brief Lâche les saisies de tous les pointeurs.
				 */
				void SaisirPointeursFin() noexcept;
				/**
				 * @brief Dit si un pointeur tient une saisie.
				 * @param pointeur Id du pointeur.
				 * @return Vrai si le pointeur est enregistré.
				 */
				bool EnSaisiePointeur(uint32 pointeur) const noexcept;
				/**
				 * @brief Compte les pointeurs qui tiennent une saisie.
				 * @return Le nombre de pointeurs.
				 */
				uint32 PointeursEnSaisie() const noexcept {
					return static_cast<uint32>(mPointeurs.Size());
				}
				/**
				 * @brief Combien de particules le pointeur tient.
				 * @param pointeur Id du pointeur.
				 * @return Le nombre de particules tenues par ce pointeur, 0 s'il est inconnu.
				 */
				uint32 ParticulesSaisies(uint32 pointeur) const noexcept;

				// --- Etat ------------------------------------------------------
				NkVector<NkParticule2D> particules;
				NkVector<NkLien2D> liens;
				NkVector<NkCorpsP2D> corps;
				NkReglagesP2D reglages;
				NkStatsP2D stats;
				uint32 rupturesTotal = 0;
				uint32 prochainId = 1;
				// Ajoutes le 2026-09-29 (le jeu). Publics comme `liens` : la sauvegarde
				// et un editeur les lisent tels quels.
				NkVector<NkPartieP2D> parties;
				NkVector<uint32> partiesParticules; ///< INDEX de particules, bout a bout
				uint32 prochainIdPartie = 1;
				NkVector<NkAttacheP2D> attaches;

			private:
				struct Rigide {
						void *corps = nullptr; ///< NkRigidBody*
						uint8 type = 0;		   ///< NkBodyType
						uint8 forme = 0;	   ///< 0 cercle, 1 boite, 2 capsule/segment
						NkVec2f centre;		   ///< forme monde au debut du pas
						NkVec2f a, b;		   ///< capsule / segment
						NkVec2f demi;		   ///< boite
						float32 angle = 0.f;
						float32 rayon = 0.f;
						NkVec2f posCorps;
						NkVec2f vitesse;		  ///< tenue a jour par les impulses du pas
						float32 omega = 0.f;
						NkVec2f vitessePose;	  ///< celle du DEBUT du pas : elle seule extrapole la pose
						float32 omegaPose = 0.f;
						float32 invMasse = 0.f;
						float32 invInertie = 0.f;
						float32 friction = 0.5f;
						float32 rebond = 0.f;
						uint32 contacts = 0;	  ///< contacts du sous-pas courant
						uint32 contactsPrec = 1;  ///< ceux du sous-pas precedent (partage de masse)
						float32 mnx = 0.f, mny = 0.f, mxx = 0.f, mxy = 0.f; ///< boite englobante (etendue)
						NkBodyId id = 0;		  ///< 2026-09-29 : pour les contacts et les attaches
						float32 angleCorps = 0.f; ///< angle du corps au debut du pas (ancres des attaches)
						// --- Pose et vitesse LOCALES au pas, pour les appuis (ResoudreAppuis) ---
						bool appui = false;		  ///< dynamique a rotation libre, et un corps de particules est un appui
						bool appuiTouche = false; ///< une particule d'appui l'a touche pendant ce pas
						NkVec2f lPivot;			  ///< position locale du corps
						NkVec2f lVit;
						float32 lAngle = 0.f;	  ///< rotation locale depuis le debut du pas
						float32 lOmega = 0.f;
						NkVec2f gravite;		  ///< m/s^2 que le monde rigide lui applique
				};

				void SousPas(float32 h, int32 k) noexcept;
				void Predire(float32 h) noexcept;
				void ResoudreSaisie() noexcept;
				void ResoudreLiens(float32 h) noexcept;
				void ResoudrePression(float32 h) noexcept;
				void ResoudreForme() noexcept;
				void ResoudreParticules() noexcept;
				void PreparerRigides(NkPhysicsWorld *rigides) noexcept;
				void ResoudreRigides(float32 h, float32 t) noexcept;
				/**
				 * Les rigides dynamiques qui touchent un corps `appuiStable` : contact a deux cotes sur une pose
				 * locale.
				 */
				void ResoudreAppuis(float32 h) noexcept;
				/**
				 * Fin du pas : UNE variation de vitesse (et de rotation) pour chaque rigide touche par un appui.
				 */
				void FinirAppuis(float32 dt) noexcept;
				void ResoudreLimites() noexcept;
				void MajVitesses(float32 h) noexcept;
				void Viscosite() noexcept;
				void AmortirLiens() noexcept;
				void Souder() noexcept;
				void PurgerLiens() noexcept;
				void Compacter(const NkVector<uint8> &garder) noexcept;
				void RecalculerPlages() noexcept;
				void RetirerVoisin(uint32 a, uint32 b) noexcept;
				void Contact(NkParticule2D &p, const NkVec2f &n, float32 profondeur, float32 friction) noexcept;
				void ConstruireGrille() noexcept;
				void ConstruirePaires() noexcept;
				template <typename F> void PourPaires(F &&f) noexcept;
				template <typename F> void PourCellules(float32 mnx, float32 mny, float32 mxx, float32 mxy, F &&f) noexcept;

				NkVector<int32> mCellDebut;
				NkVector<int32> mCellFin;
				NkVector<uint32> mTri;
				NkVector<uint32> mCleTri;
				NkVector<uint32> mPaires;
				NkVector<uint8> mEstFluide;
				int32 mGx = 0;
				int32 mGy = 0;
				float32 mCell = 0.24f;
				NkVec2f mOrigine;
				bool mGrilleValide = false;

				NkVector<Rigide> mRigides;
				bool mAppuiPresent = false; ///< un corps de particules au moins est `appuiStable` (calcule a chaque pas)
				NkVector<uint32> mSaisis;
				NkVector<NkVec2f> mSaisisDecalage;
				NkVec2f mCibleSaisie;
				NkVector<NkVec2f> mTmpV2;
				NkVector<float32> mTmpF;

				NkParamsFluide2D mFluide[static_cast<int32>(NkMateriauP2D::NK_COUNT)];
				uint32 mAlea = 0x9E3779B9u;
				uint32 mCasseesPurgeables = 0;

				// --- Le jeu (2026-09-29), NkParticules2DJeu.cpp ---------------
				/**
				 * Contacts accumules sur le pas, PAR PARTICULE (remappes a la
				 * compaction) : bits de nature, somme des normales, dernier rigide et
				 * dernier autre corps touches.
				 */
				NkVector<uint8> mContactNature;
				NkVector<NkVec2f> mContactNormale;
				NkVector<uint32> mContactRigide;
				NkVector<uint32> mContactMou;
				void NoterContact(uint32 i, uint8 nature, const NkVec2f &n, uint32 autre) noexcept;
				void OuvrirContactsDuPas() noexcept;
				/**
				 * Paires du pas en cours, du pas precedent, et ce qui en sort.
				 */
				NkVector<NkEvenementP2D> mPairesPas;
				NkVector<NkEvenementP2D> mPairesPrec;
				NkVector<NkEvenementP2D> mDebuts;
				NkVector<NkEvenementP2D> mFins;
				void NoterPaire(uint32 corpsId, uint32 autre, NkGenreEvenementP2D genre) noexcept;
				void FermerEvenementsDuPas() noexcept;
				/**
				 * Les rigides DECLENCHEURS du pas (formes 0, 1, 2 comme Rigide).
				 */
				NkVector<Rigide> mZones;
				void DetecterZones() noexcept;
				/**
				 * Rigide de chaque attache pour ce pas (index dans mRigides, -1 = absent).
				 */
				NkVector<int32> mAttacheRigide;
				void PreparerAttaches(NkPhysicsWorld *monde) noexcept;
				void ResoudreAttaches(float32 h, float32 t, int32 sousPas) noexcept;
				/**
				 * Pose d'un rigide au temps t du pas (voir ResoudreRigides).
				 */
				void PoseRigide(const Rigide &r, float32 t, NkVec2f &pivot, float32 &dA) const noexcept;
				/**
				 * Saisies par pointeur : une entree par pointeur, puis les particules
				 * tenues, bout a bout (pointeur, particule, decalage).
				 */
				struct Pointeur {
						uint32 id = 0;
						NkVec2f cible;
				};
				NkVector<Pointeur> mPointeurs;
				NkVector<uint32> mPtrId;
				NkVector<uint32> mPtrParticule;
				NkVector<NkVec2f> mPtrDecalage;
				void ResoudreSaisiesPointeurs() noexcept;
				/**
				 * Suit les particules a travers une compaction (`remap` : ancien index
				 * -> nouveau, NK_P2D_AUCUN = disparue).
				 */
				void RemapperJeu(const NkVector<uint32> &remap) noexcept;

				float32 Alea() noexcept; ///< [-1, 1), deterministe (xorshift32)
		};

		/**
		 * @brief Compliance XPBD pour une raideur [0,1] (1 = rigide).
		 * @param raideur Raideur, ramenée dans [0, 1].
		 * @return La compliance (s²/kg) : 2e-5 (1 - raideur)³ + 1e-10, jamais nulle.
		 */
		float32 NkComplianceP2D(float32 raideur) noexcept;
		/**
		 * @brief Densite de repos d'un fluide range en reseau hexagonal d'espacement s.
		 * @param s Espacement du réseau (m).
		 * @param h Rayon d'interaction (m).
		 * @return La somme des (1 - d / h)² sur les voisins du réseau à moins de h, la particule elle-même exclue :
		 *         c'est rho0.
		 */
		float32 NkDensiteReseauP2D(float32 s, float32 h) noexcept;

	} // namespace physics
} // namespace nkentseu
