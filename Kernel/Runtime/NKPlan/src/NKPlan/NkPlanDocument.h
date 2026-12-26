// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlan/NkPlanDocument.h — LE FORMAT TEXTE DES PLANS (.nkplan), SON LECTEUR ET SON ÉCRIVAIN, SANS std.
//
// Le cœur de NKPlan est un module sans interface (décision de Rodolf, 21/12/2026) : un plan se DÉCRIT en données,
// le dessin, les surfaces, les règles et plus tard la 3D en sortent. Le fichier est du texte UTF-8, une instruction
// par ligne, lisible par un humain et par une IA. Les espaces en tête de ligne ne comptent pas (l'écrivain indente
// pour l'œil) ; une ligne vide ou qui commence par « # » est ignorée. Exemple (une maison inventée) :
//
//     nkplan 1
//     titre "Maison d'exemple"
//     etat "ESQUISSE"
//     date "23/12/2026"
//     terrain largeur 20 profondeur 30 rue 8 nord 0
//     murs ext 0.2 int 0.12
//     besoin chambres 1
//     regle chambre_min 10
//     batiment maison "La maison" emprise 5 5 15 15
//       niveau rdc "Rez-de-chaussée" court "Rez" z 0 h 3
//         piece sejour sejour "Séjour" rect 5 5 11 13
//         piece wc eau "WC" rect 13 9 15 11 wc
//         sans_mur sejour cuisine
//         porte battant entre sejour ch mur v pos 11 centre 7 largeur 0.9 vers ch charniere min
//         fenetre sejour mur h pos 5 centre 8 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors
//         cote 5 5 15 5 decalage -1
//
// LES NOMBRES sont des mètres (ou l'unité de la règle), point décimal, QUATRE décimales au plus (0,1 mm). Ils sont
// gardés en entiers de dix-millièmes de mètre : l'aller-retour texte -> document -> texte est EXACT, sans flottant.
// LES TEXTES sont entre guillemets ; « \" », « \\ » et « \n » (retour à la ligne dans une étiquette) s'y échappent.
// LES IDENTIFIANTS (pièces, niveaux, bâtiments, types) : lettres ASCII, chiffres, « _ » et « - ». « dehors » est
// réservé : c'est l'extérieur, jamais une pièce.
//
// LES MURS ET LES CLOISONS ne s'écrivent pas : ils se DÉDUISENT des pièces (NkPlanSurfaces.h). Entre deux pièces
// fermées, une cloison (épaisseur « int ») ; entre une pièce fermée et l'extérieur ou une pièce ouverte (terrasse,
// loggia...), un mur (épaisseur « ext »). Trois exceptions s'écrivent : « sans_mur a b » (pièces ouvertes l'une sur
// l'autre), « muret a b » (un muret à l'épaisseur ext), « plein <piece> v|h <position> » (un mur plein entre une
// pièce ouverte et l'extérieur, sur la ligne donnée). Dans « sans_mur » et « muret », « dehors » peut être cité.
// LES TYPES OUVERTS sont propres à chaque plan : « ouverts porche loggia terrasse vide galerie » ; sans cette ligne,
// la liste par défaut est porche, loggia, terrasse, vide, escalier_ext, cuisine_ext.
// LES LOGEMENTS : « logement <id> » sur une pièce. Entre deux pièces de logements différents, le mur est ÉPAIS (ext :
// il arrête le bruit et le feu), sauf entre deux pièces ouvertes dont l'une est commune (« commun »), hors « vide ».
// Une pièce peut aussi porter « matiere <id> » (son sol) et « muet » (son nom n'est pas écrit sur le dessin).
//
// LES OUVERTURES ET LEUR SENS : une porte est posée sur un mur (« mur v » : x constant ; « mur h » : y constant) à la
// position « pos », centrée sur « centre », de « largeur » ; « vers » nomme la pièce (ou « dehors ») où le battant
// s'ouvre, « charniere » le côté de ses gonds (min ou max). Une fenêtre a en plus son allège et sa hauteur.
// LES COTES : « cote x0 y0 x1 y1 decalage d ["texte"] », une ligne de cote entre deux points, décalée de d.
//
// Un fichier abîmé est REFUSÉ, jamais réparé en silence : le lecteur rend une phrase claire avec le numéro de ligne
// (« ligne 12 : la porte cite une pièce inconnue « zz » »).
//
// LA VERSION 3 (23/12, demande de Rodolf : « des formes pas seulement rectangulaires […] on doit le rendre complet »)
// ajoute les FORMES d'un niveau, à côté des pièces rectangulaires (les murs déduits des rectangles ne les voient pas :
// une forme porte ses propres murs). Les angles sont en degrés (0 : vers +x, sens trigonométrique), gardés en
// dix-millièmes de degré comme le nord. Une ligne par forme :
//     forme tour salle bureau "Tour" cercle 18 6 2.5            une pièce RONDE : centre et rayon de l'axe du mur
//     forme kiosque salle sejour "Kiosque" poly 0 0 4 0 4 3 0 3  une pièce POLYGONALE CONVEXE : ses sommets (axe du mur)
//     forme abside mur arc 10 4 6 180 360 ep 0.3               un MUR COURBE : centre, rayon de l'axe, de a0 à a1 degrés
//     forme c1 colonne 3 3 0.2 h 2.8                            une COLONNE cylindrique (h : défaut, sous la dalle)
//     forme d1 coupole 18 6 2.65 ep 0.15                        une COUPOLE (demi-sphère) posée sur le haut du niveau
//     forme t1 toit deux_pans 0 0 12 8 pente 30 faitage x       un TOIT à deux pans (faîtage parallèle à x ou à y)
//     forme t2 toit quatre_pans 0 0 12 8 pente 30 debord 0.3    un TOIT à quatre pans (croupes), posé sur le niveau
//     forme e1 escalier tournant 18 6 0.15 1.2 depart 0 tour 360 marches 16   rayons intérieur et extérieur ; « tour »
//                                                               négatif : il tourne dans le sens horaire
// Une salle porte aussi « logement », « matiere » et « muet », comme une pièce. Une ouverture dans un mur courbe (le mur
// d'une salle ronde ou un mur en arc) se pose par l'angle de son milieu et sa largeur mesurée sur l'axe du mur :
//     ouverture fenetre sur tour angle 90 largeur 1 allege 0.9 hauteur 1.2 vers dehors
//     ouverture porte baie sur tour angle 270 largeur 0.9 vers dehors
// Un fichier de version 1 ou 2 se lit et se réécrit TEL QUEL ; « forme » et « ouverture » y sont refusées.
// =============================================================================
#pragma once

#include "NKCore/NkTypes.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace plan {

		/// Les longueurs du plan : des dix-millièmes de mètre (0,1 mm), en entiers.
		static constexpr nk_int64 NK_PLAN_PAR_METRE = 10000;

		/// La version du format écrite en tête. 1 : le format du 23/12 ; 2 : la même, plus « monte <sens> » sur une
		/// pièce (le sens de montée d'un escalier). Un fichier de version 1 se lit et se réécrit TEL QUEL (« nkplan 1 ») ;
		/// l'écrivain ne passe à 2 que si une pièce porte « monte ». (Première version : « NK_PLAN_VERSION = 1 », seule lue.)
		/// 3 (23/12, soir) : les formes et les ouvertures dans un mur courbe ; l'écrivain ne passe à 3 que s'il y en a.
		/// (Avant : « NK_PLAN_VERSION = 2 ».)
		// LA VERSION 4 (26/12) : « hauteur_mur <v|h> <pos> <de> <a> <hauteur> » sur un niveau (muret, mur plus haut,
		/// garde-corps). L'écrivain ne passe à 4 que si une hauteur particulière existe ; un lecteur d'avant refuse la
		/// version. (Avant : « NK_PLAN_VERSION = 3 ».)
		static constexpr nk_int32 NK_PLAN_VERSION = 4;

		/// Un mur vertical (x constant) ou horizontal (y constant).
		enum class NkPlanSens : nk_uint8 { NK_V, NK_H };

		struct NkPlanPoint {
			nk_int64 x = 0, y = 0;
		};

		/// Un rectangle aligné sur les axes, x0 < x1 et y0 < y1.
		struct NkPlanRect {
			nk_int64 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		};

		/// Une valeur nommée du programme (« besoin ») ou des règles (« regle ») : un ou plusieurs nombres.
		struct NkPlanValeur {
			NkString cle;
			NkVector<nk_int64> nombres;
		};

		/// Une pièce : un ou plusieurs rectangles (une pièce en L), un type (chambre, eau, circ, sejour, terrasse...).
		struct NkPlanPiece {
			NkString id, type, nom;
			NkVector<NkPlanRect> rects;
			bool aEtiquette = false; ///< l'étiquette est posée à la main (sinon, au centre)
			NkPlanPoint etiquette;
			NkString chambre;  ///< la chambre dont elle dépend (une salle d'eau, un dressing), vide sinon
			bool wc = false;   ///< un WC seul (sa règle de surface est « wc_min », pas « douche_min »)
			NkString courbe;   ///< une forme courbe dessinée par-dessus (son nom), vide sinon
			NkString logement; ///< le logement auquel elle appartient (« commun » : les parties communes), vide sinon
			NkString matiere;  ///< la matière de son sol (pierre, carrelage...), vide sinon
			bool muet = false; ///< son nom n'est pas écrit sur le plan
			NkString monte;	   ///< (version 2) le sens de montée d'un escalier : +x, -x, +y ou -y ; vide sinon
			nk_int32 ligne = 0; ///< ligne du fichier (diagnostic ; ni écrite ni comparée)
		};

		/// Deux pièces citées ensemble (« sans_mur », « muret »).
		struct NkPlanPaire {
			NkString a, b;
			nk_int32 ligne = 0;
		};

		/// Un mur plein forcé entre une pièce ouverte et l'extérieur.
		struct NkPlanPlein {
			NkString piece;
			NkPlanSens sens = NkPlanSens::NK_V;
			nk_int64 pos = 0;
			nk_int32 ligne = 0;
		};

		/// Une porte, sur le mur entre « a » et « b » (b peut être « dehors »).
		struct NkPlanPorte {
			NkString type; ///< battant, double, coulissante, baie...
			NkString a, b;
			NkPlanSens sens = NkPlanSens::NK_V;
			nk_int64 pos = 0, centre = 0, largeur = 0;
			NkString vers;	   ///< la pièce où le battant s'ouvre, ou « dehors » ; vide pour une baie sans battant
			NkString charniere; ///< min ou max ; vide si sans objet
			NkString nom;
			bool cle = false;	  ///< fermée à clé
			bool publique = false; ///< un accès du public
			nk_int32 ligne = 0;
		};

		/// Une fenêtre d'une pièce.
		struct NkPlanFenetre {
			NkString piece;
			NkPlanSens sens = NkPlanSens::NK_V;
			nk_int64 pos = 0, centre = 0, largeur = 0, allege = 0, hauteur = 0;
			NkString vers; ///< où elle donne (« dehors » le plus souvent)
			NkString nom;
			nk_int32 ligne = 0;
		};

		/// Une ligne de cote.
		struct NkPlanCote {
			NkPlanPoint a, b;
			nk_int64 decalage = 0;
			NkString texte; ///< vide : la longueur mesurée
		};

		/// (version 3) Le genre d'une forme.
		enum class NkPlanGenreForme : nk_uint8 {
			NK_SALLE_CERCLE,	   ///< une pièce ronde (son mur suit le cercle)
			NK_SALLE_POLY,		   ///< une pièce polygonale convexe (un mur par côté)
			NK_MUR_ARC,			   ///< un mur courbe, ouvert à ses deux bouts
			NK_COLONNE,			   ///< une colonne cylindrique pleine
			NK_COUPOLE,			   ///< une demi-sphère creuse posée sur le haut du niveau
			NK_TOIT_DEUX_PANS,	   ///< un toit à deux pans et deux pignons
			NK_TOIT_QUATRE_PANS,   ///< un toit à quatre pans (deux croupes)
			NK_ESCALIER_TOURNANT,  ///< un escalier hélicoïdal autour d'un noyau
			NK_TOIT_VOUTE		   ///< (FORMES-2) une voûte en berceau : un demi-cylindre creux sur les murs, deux tympans
		};

		/// (version 3) Une forme d'un niveau. Les champs qui ne servent pas à son genre restent à zéro.
		struct NkPlanForme {
			NkString id;
			NkPlanGenreForme genre = NkPlanGenreForme::NK_COLONNE;
			NkString type, nom;				 ///< une salle : son type d'usage et son nom
			NkString logement, matiere;		 ///< une salle : comme une pièce
			bool muet = false;				 ///< une salle : son nom n'est pas écrit
			NkVector<NkPlanPoint> points;	 ///< une salle polygonale : ses sommets (axe du mur), dans l'ordre écrit
			nk_int64 cx = 0, cy = 0;		 ///< le centre (cercle, arc, colonne, coupole, escalier tournant)
			nk_int64 r = 0;					 ///< le rayon (axe du mur ; colonne ; coupole : extérieur ; escalier : intérieur)
			nk_int64 r2 = 0;				 ///< l'escalier tournant : le rayon extérieur
			nk_int64 a0 = 0, a1 = 0;		 ///< le mur en arc : de a0 à a1 ; l'escalier : départ (a0) et tour (a1, signé)
			nk_int64 epaisseur = 0;			 ///< écrite (« ep ») ou 0 : l'épaisseur des murs extérieurs (coupole : idem)
			nk_int64 hauteur = 0;			 ///< une colonne : écrite (« h ») ou 0 : sous la dalle du niveau
			NkPlanRect rect;				 ///< un toit : le rectangle qu'il couvre (avant débord)
			nk_int64 pente = 0;				 ///< un toit : sa pente, en dix-millièmes de degré
			NkPlanSens faitage = NkPlanSens::NK_H; ///< un toit à deux pans : NK_H, faîtage parallèle à x ; NK_V, à y
			nk_int64 debord = 0;			 ///< un toit : son débord tout autour
			nk_int32 marches = 0;			 ///< un escalier tournant : son nombre de marches
			nk_int32 ligne = 0;
			/// (FORMES-2) une salle ronde écrite « sphere » : son mur est une demi-sphère creuse posée au sol (de rayon
			/// d'axe r), qui la couvre aussi ; ses ouvertures se placent par angle, comme sur une salle ronde.
			bool sphere = false;
		};

		/// (version 3) Une porte ou une fenêtre dans un mur courbe (le mur d'une salle ronde ou un mur en arc).
		struct NkPlanOuvertureCourbe {
			NkString forme;				 ///< l'identifiant de la forme percée
			bool porte = false;			 ///< une porte (sinon une fenêtre)
			NkString type;				 ///< une porte : battant, baie, coulissante...
			nk_int64 angle = 0;			 ///< l'angle de son milieu, en dix-millièmes de degré
			nk_int64 largeur = 0;		 ///< mesurée sur l'axe du mur
			nk_int64 allege = 0, hauteur = 0; ///< une fenêtre ; une porte : allège 0 et hauteur des portes
			NkString vers, nom;
			nk_int32 ligne = 0;
			/// (FORMES-2) Sur une salle polygonale : le côté percé (1 : du 1er sommet écrit au 2e ; 0 : placée par son
			/// angle) et la distance, sur l'axe du mur, du premier sommet du côté au milieu de l'ouverture.
			nk_int32 cote = 0;
			nk_int64 centre = 0;
		};

		/// (version 4) La hauteur particulière d'un tronçon de mur, au-dessus du sol du niveau.
		struct NkPlanHauteurMur {
			NkPlanSens sens = NkPlanSens::NK_V;
			nk_int64 pos = 0, de = 0, a = 0, h = 0; ///< sa ligne, son étendue, sa hauteur (unités)
			nk_int32 ligne = 0;
		};

		struct NkPlanNiveau {
			NkString id, nom, court;
			nk_int64 z = 0, h = 0; ///< altitude du sol fini et hauteur d'étage
			NkVector<NkPlanPiece> pieces;
			NkVector<NkPlanPaire> sansMur, murets;
			NkVector<NkPlanPlein> pleins;
			NkVector<NkPlanPorte> portes;
			NkVector<NkPlanFenetre> fenetres;
			NkVector<NkPlanCote> cotes;
			NkVector<NkPlanForme> formes;					   ///< (version 3)
			NkVector<NkPlanOuvertureCourbe> ouverturesCourbes; ///< (version 3)
			NkVector<NkPlanHauteurMur> hauteursMurs;		   ///< (version 4) vide : tous les murs à leur hauteur d'usage
		};

		struct NkPlanBatiment {
			NkString id, nom;
			bool aEmprise = false;
			NkPlanRect emprise;
			NkVector<NkPlanNiveau> niveaux;
		};

		struct NkPlanTerrain {
			nk_int64 largeur = 0, profondeur = 0, rue = 0, nord = 0; ///< nord : en dix-millièmes de degré
			/// (FORMES-3, version 3) le côté de la rue : « sud » par défaut (rien d'écrit), « nord », « est », « ouest » ;
			/// « de a a b » : la rue ne longe qu'un segment de cette limite (positions depuis le coin ouest ou sud).
			/// Écrit : `terrain ... nord 0 cote_rue est de 4 a 20`.
			NkString coteRue;
			bool aSegmentRue = false;
			nk_int64 rueDe = 0, rueA = 0;
		};

		/// Le document entier.
		struct NkPlanDocument {
			nk_int32 version = 1; ///< la version lue en tête (1 ou 2) ; l'écrivain la garde
			NkString titre, etat, date;
			bool aTerrain = false;
			NkPlanTerrain terrain;
			nk_int64 murExt = 2000, murInt = 1200; ///< épaisseurs (0,20 m et 0,12 m par défaut)
			/// (FORMES-3, version 3) `acrotere <hauteur>` : la hauteur des acrotères des toits plats (0 : aucun). Sans la
			/// ligne, la hauteur par défaut (NK_PLAN_ACROTERE_HAUTEUR, 0,50 m) ; l'écrivain ne l'écrit que si elle est lue.
			bool aAcrotere = false;
			nk_int64 acrotere = 0;
			bool aOuverts = false;			  ///< la liste des types ouverts est écrite (sinon : celle par défaut)
			NkVector<NkString> ouverts;		  ///< les types de pièce OUVERTS de ce plan (pas de mur vers dehors)
			NkVector<NkPlanValeur> besoins; ///< le programme
			NkVector<NkPlanValeur> regles;
			NkVector<NkPlanBatiment> batiments;
		};

		/// Ce que rend un lecteur qui refuse : la ligne fautive (0 : le fichier entier) et la phrase.
		struct NkPlanErreur {
			nk_int32 ligne = 0;
			NkString message;
		};

		/// Les contre-épreuves des bancs (variable NK_PLAN_MUTATION), lues une fois par processus.
		enum class NkPlanMutation {
			NK_AUCUNE,
			NK_ECRIVAIN_OUBLIE_SENS,	 ///< l'écrivain n'écrit pas le « vers » des portes (l'aller-retour perd le sens)
			NK_LECTEUR_LAXISTE,		 ///< le lecteur saute les mots inconnus au lieu de refuser
			NK_MURS_NON_DEDUITS,		 ///< la surface nette oublie les murs (surface brute)
			NK_SANS_MUR_IGNORE,		 ///< les « sans_mur » sont ignorés (une cloison de trop)
			NK_CLOISON_COMME_MUR,		 ///< les cloisons prennent l'épaisseur des murs extérieurs
			NK_REGLES_MUETTES,		 ///< le vérificateur ne signale rien
			NK_LOGEMENTS_IGNORES,		 ///< le mur épais entre deux logements est oublié
			NK_OUVERTS_IGNORES,		 ///< la liste « ouverts » du plan est ignorée (la liste par défaut s'applique)
			NK_DESSIN_SURFACE_BRUTE,	 ///< le dessin écrit la surface brute (murs non déduits) au lieu de la nette
			NK_DESSIN_COTES_SERREES,	 ///< la chaîne de cotes garde le seuil réel de 0,35 m, quelle que soit l'échelle
			NK_DESSIN_SANS_LOGEMENT,	 ///< le tableau des surfaces ne dit pas le logement de chaque pièce
			NK_MAQUETTE_OUVERTURE_PLEINE, ///< la maquette ne perce ni portes ni fenêtres
			NK_MAQUETTE_FACE_MANQUANTE,	 ///< l'export OBJ oublie un triangle par boîte (maillage ouvert)
			NK_DESSIN_MEUBLES_SANS_GARDE,	 ///< escaliers et meubles posés sans regarder les murs ni les portes
			NK_MAQUETTE_SANS_NORMALES,	 ///< l'export OBJ n'écrit pas `vn` (NKCraft verrait les faces de dos)
			NK_ESCALIER_MONTE_IGNORE,	 ///< le dessin ignore le sens de montée écrit dans le plan
			NK_USAGES_NAIFS,			 ///< la table des meubles d'avant : toute pièce d'eau reçoit douche et lavabo
			NK_MAQUETTE_RAINURE,		 ///< les murs extérieurs s'arrêtent sous la dalle (une rainure à chaque plancher)
			NK_MAQUETTE_TOIT_DERNIER_SEUL, ///< un toit au dernier niveau seulement (un niveau en retrait reste ouvert)
			NK_MAQUETTE_MATIERE_UNIQUE,	 ///< une seule matière pour les murs, les sols et les toits
			NK_MAQUETTE_SANS_VITRAGE,	 ///< les ouvertures restent des trous : ni cadre, ni verre, ni vantail
			NK_MAQUETTE_ETAGES_SANS_OUVERTURE, ///< les ouvertures des niveaux au-dessus du sol ne sont pas percées
			NK_ELEVATION_HAUTEUR_FIXE,		 ///< façades et coupes supposent des étages de 3,00 m au lieu des hauteurs du plan
			NK_ELEVATION_FACE_INVERSEE,		 ///< les façades vues depuis +y et -x ne sont pas retournées (gauche et droite échangées)
			NK_ELEVATION_SANS_OCCULTATION,	 ///< une ouverture cachée par un volume posé devant est dite visible
			// (version 3, les formes)
			NK_FORME_ECRIVAIN_OUBLIE,		 ///< l'écrivain oublie l'épaisseur écrite d'une forme (l'aller-retour la perd)
			NK_FORME_CERCLE_DIAMETRE,		 ///< le rayon d'une salle ronde est lu comme un diamètre
			NK_FORME_POLY_SANS_RETRAIT,		 ///< le sol d'une salle polygonale va jusqu'à l'axe du mur (surface brute)
			NK_FORME_ARC_SANS_OUVERTURE,	 ///< les ouvertures d'un mur courbe ne sont pas percées
			NK_FORME_COLONNE_CARREE,		 ///< une colonne est construite comme un pilier carré
			NK_FORME_COUPOLE_APLATIE,		 ///< une coupole monte à la moitié de son rayon
			NK_FORME_TOIT_PENTE_IGNOREE,	 ///< le faîtage d'un toit est à 1 m, quelle que soit la pente
			NK_FORME_QUATRE_PANS_EN_DEUX,	 ///< un toit à quatre pans est construit à deux pans
			NK_FORME_ESCALIER_SENS_IGNORE,	 ///< un escalier tournant tourne toujours dans le sens trigonométrique
			NK_FORME_MARCHES_ABSENTES,		 ///< un escalier droit n'a pas de marches dans la maquette
			NK_FORME_SOLIDES_RETOURNES,		 ///< les faces des solides sont tournées vers l'intérieur
			NK_FORME_COUPE_IGNOREE,			 ///< les coupes ne coupent pas les solides (ils restent en élévation)
			NK_FORME_FACADE_IGNOREE,		 ///< les façades ne dessinent pas les solides
			NK_FORME_PLAN_IGNORE,			 ///< le plan d'un niveau ne dessine pas les formes
			NK_FORME_TREMIE_ABSENTE,		 ///< aucune trémie : le sol du dessus passe au-dessus des escaliers (droits et tournants)
			// (FORMES-2, 23/12 soir)
			NK_FORME_TOIT_PLEIN,			 ///< le toit redevient un volume plein, sans pignons (la première version)
			NK_FORME_PIGNON_TUILE,			 ///< les pignons prennent la matière des tuiles au lieu de celle du mur
			NK_FORME_POLY_SANS_OUVERTURE,	 ///< les côtés d'une salle polygonale restent pleins, sans porte ni fenêtre
			NK_FORME_SPHERE_APLATIE,		 ///< la demi-sphère d'une salle sphérique monte à la moitié de son rayon
			NK_FORME_VOUTE_SANS_TYMPAN,		 ///< la voûte en berceau perd ses deux tympans
			NK_FORME_VOUTE_APLATIE,			 ///< la voûte en berceau monte à la moitié de son rayon
			NK_FORME_GARDE_CORPS_ABSENT,	 ///< les pièces ouvertes en hauteur n'ont pas de garde-corps
			NK_FORME_ACROTERE_ABSENT,		 ///< les toits plats n'ont pas d'acrotère
			NK_FORME_TRAIT_COUPE_ABSENT,	 ///< les plans des niveaux ne portent pas les traits des coupes
			NK_FORME_MASSE_ABSENTE,			 ///< le dossier n'a pas de plan de masse
			NK_FORME_TRAIT_COUPE_DEMI,		 ///< les traits des coupes à la moitié de leur coordonnée (le premier essai)
			NK_FORME_GARDE_CORPS_SUR_AXE,	 ///< les garde-corps sur l'axe du bord, dépassant la dalle (le premier essai)
			NK_FORME_ACROTERE_LIGNE_IGNOREE, ///< la ligne « acrotere » est lue mais la maquette garde la hauteur par défaut
			NK_FORME_RECUL_ENGLOBANT,		 ///< les reculs depuis l'englobant à l'axe des murs (le premier essai)
			NK_FORME_RUE_COTE_IGNORE,		 ///< la rue reste au sud quel que soit « cote_rue »
			NK_FORME_EMPRISE_AXE,			 ///< l'emprise et le CES à l'axe des murs (FORMES-2), pas au nu extérieur
			NK_TROU_BOITE_UNIQUE			 ///< (24/12, nkplan-2) le trou mesuré dans UNE boîte pour tout le niveau (avant :
											 ///< deux bâtisses séparées d'un même niveau faisaient un faux « trou »)
			, NK_HAUTEUR_MUR_IGNOREE	 ///< (version 4) la maquette ignore « hauteur_mur »
		};
		NkPlanMutation NkPlanMutationActive();

		// ---------------- nombres
		/// Écrit une longueur en mètres : « 12.3456 », « 0.12 », « -1 » (zéros de fin retirés).
		NkString NkPlanNombreTexte(nk_int64 v);
		/// Lit un nombre (« -12.5 ») en dix-millièmes ; faux si ce n'en est pas un ou s'il a plus de 4 décimales.
		bool NkPlanNombreLire(const char *texte, nk_int64 &sortie);

		// ---------------- lecture et écriture
		/// Lit un document depuis son texte. Faux (et l'erreur remplie) si le texte est abîmé : rien n'est deviné.
		bool NkPlanLire(const char *texte, nk_size longueur, NkPlanDocument &doc, NkPlanErreur &erreur);
		/// Écrit le document sous sa forme canonique (celle que relit NkPlanLire).
		NkString NkPlanEcrire(const NkPlanDocument &doc);
		/// Lit un fichier .nkplan.
		bool NkPlanLireFichier(const char *chemin, NkPlanDocument &doc, NkPlanErreur &erreur);
		/// Écrit un fichier .nkplan.
		bool NkPlanEcrireFichier(const char *chemin, const NkPlanDocument &doc);

		/// Deux documents sont-ils égaux (tout ce qui s'écrit ; les numéros de ligne ne comptent pas) ? Si non, dit où
		/// dans « ou » (« batiment maison, niveau rdc, piece sejour : rects »).
		bool NkPlanEgaux(const NkPlanDocument &a, const NkPlanDocument &b, NkString &ou);

		// ---------------- accès
		/// La valeur d'une règle (premier nombre), ou faux si la règle n'est pas écrite.
		bool NkPlanRegle(const NkPlanDocument &doc, const char *cle, nk_int64 &sortie);
		/// La pièce d'identifiant id dans un niveau, ou -1.
		nk_int32 NkPlanPieceIndex(const NkPlanNiveau &n, const NkString &id);
		/// (version 3) La forme d'identifiant id dans un niveau, ou -1.
		nk_int32 NkPlanFormeIndex(const NkPlanNiveau &n, const NkString &id);

	} // namespace plan
} // namespace nkentseu
