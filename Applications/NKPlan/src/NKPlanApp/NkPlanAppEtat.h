// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppEtat.h — L'ÉTAT DE LA FENÊTRE NKPLAN : le document ouvert, ce qu'on en tire (la maquette 3D,
// les emprises et le CES, les surfaces, les règles), la vue, et LES RÉGLAGES ÉDITÉS EN DIRECT.
//
// Une seule porte par réglage (NkPlanAppRegler...) : le panneau des réglages et la sonde des bancs l'appellent tous
// les deux ; chacune change le document puis reconstruit ce qu'on en tire (maquette, emprises), si bien que le plan
// et le volume suivent. Contre-épreuve : NK_PLAN_APP_MUTATION=reglage_debranche, la porte rend faux sans rien changer
// (le plan et le volume restent identiques : le banc doit alors rougir).
//
// (24/12) Le mur glissé à la souris passe lui aussi par UNE porte (NkPlanAppDeplacerMur), et chaque porte
// garde le document d'avant pour Ctrl+Z (NkPlanAppAnnuler). Contre-épreuves : souris_debranchee, enregistrer_debranche,
// annuler_debranche.
//
// Rien n'est dessiné ici (NkPlanAppVues.h) ; tout est calculé par le cœur Kernel/Runtime/NKPlan, jamais recopié.
// =============================================================================
#pragma once

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanModel.h"
#include "NKPlan/NkPlanDrawing.h"
#include "NKContainers/String/NkString.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace planapp {

		/// (24/12) Le cadrage du plan 2D À LA DERNIÈRE IMAGE : de quoi passer d'un point de l'écran à un point du
		/// plan et retour (viser un mur à la souris, résoudre un nom de la sonde). Écran = (cx + (xd - mx) s, cy - (yd - my) s),
		/// xd et yd en DEMI-unités (0,05 mm). Faux tant que le niveau n'a pas été dessiné une fois.
		struct NkPlanAppCadrage {
				bool valide = false;
				double s = 0.0, cx = 0.0, cy = 0.0, mx = 0.0, my = 0.0;
		};

		/// (24/12) UN MUR DU PLAN, tel que la souris le saisit : la ligne (sens, pos, en unités) et l'étendue
		/// [de, a] des bords de pièces qui la suivent sans interruption (un mur commun à plusieurs pièces bouge d'un bloc).
		struct NkPlanAppMur {
				bool trouve = false;
				plan::NkPlanOrientation sens = plan::NkPlanOrientation::NK_PlanOrientation_V;
				nk_int64 pos = 0, de = 0, a = 0;
		};

		/// (24/12) L'OUTIL de la souris sur le plan 2D. Sélection : glisser un mur ou une pièce ; Porte et
		/// Fenêtre : un clic sur un mur en pose une ; Gomme : un clic sur une porte ou une fenêtre la retire.
		/// (25/12, lot 3) Gomme : un clic dans une pièce, loin de ses ouvertures, retire la pièce ; Pièce : un
		/// rectangle tracé hors des pièces en ajoute une.
		enum class NkPlanAppOutil : nk_uint8 {
			NK_PlanAppOutil_Selection,
			NK_PlanAppOutil_Porte,
			NK_PlanAppOutil_Fenetre,
			NK_PlanAppOutil_Gomme,
			NK_PlanAppOutil_Piece,
			NK_PlanAppOutil_Pousser ///< (26/12) pousser-tirer une face du volume ; sur le plan, il agit comme Sélection
		};

		/// (26/12) Ce qu'est une FACE du volume visée par l'outil Pousser-tirer.
		enum class NkPlanAppGenreFace : nk_uint8 {
			NK_PlanAppFace_Aucune = 0,
			NK_PlanAppFace_Mur,			  ///< le côté d'un mur : le mur du plan se déplace
			NK_PlanAppFace_Plafond,		  ///< le haut du niveau : sa hauteur
			NK_PlanAppFace_Sol,			  ///< le bas du niveau : son sol monte ou descend, son plafond reste
			NK_PlanAppFace_OuvertureCote, ///< le bord vertical d'une porte ou d'une fenêtre : sa largeur
			NK_PlanAppFace_OuvertureHaut, ///< le haut d'une fenêtre : sa hauteur
			NK_PlanAppFace_OuvertureBas,  ///< le bas d'une fenêtre : son allège
			NK_PlanAppFace_MurHaut		  ///< (26/12, lot 6) le haut d'un mur à hauteur particulière : sa hauteur
		};

		/// (24/12) Une ouverture visée (porte ou fenêtre du niveau montré), par son rang dans sa liste.
		struct NkPlanAppOuverture {
				bool trouve = false;
				bool porte = false; ///< vrai : n.portes[indice] ; faux : n.fenetres[indice]
				nk_size indice = 0;
		};

		/// (26/12) L'étiquette d'une pièce (son nom et sa surface) telle que le dessin du niveau l'a posée, en pixels de
		/// l'écran : la sonde l'écrit, et le banc compte sur la capture les pixels de l'escalier qui tombent dessous.
		struct NkPlanAppEtiquette {
				NkString nom;
				float32 x0 = 0.f, y0 = 0.f, x1 = 0.f, y1 = 0.f;
				bool deplacee = false; ///< posée sous (ou sur) l'escalier de la pièce plutôt qu'au milieu
		};

		/// (26/12, lot 2) Ce à quoi un coin du tracé (outil Pièce) s'accroche.
		enum class NkPlanAppAccroche : nk_uint8 {
			NK_PlanAppAccroche_Aucun = 0, ///< le pas de la souris (5 cm de près)
			NK_PlanAppAccroche_Extremite, ///< une extrémité de mur (un coin de pièce)
			NK_PlanAppAccroche_Milieu,	  ///< le milieu d'un mur (d'un bord de pièce)
			NK_PlanAppAccroche_Grille,	  ///< un point de la grille de 0,50 m
			NK_PlanAppAccroche_Diagonale, ///< le second coin à 45° du premier (un carré)
			NK_PlanAppAccroche_Guide	  ///< (lot 3) sur une ligne de guidage : le prolongement d'un mur, ou la perpendiculaire par son milieu
		};

		/// (26/12) Une face du volume, trouvée par un rayon de la caméra (mètres).
		struct NkPlanAppFace {
				NkPlanAppGenreFace genre = NkPlanAppGenreFace::NK_PlanAppFace_Aucune;
				nk_int32 axe = 0;		///< sa normale : 0 x, 1 y, 2 z
				nk_int32 signe = 1;		///< +1 ou -1 le long de cet axe
				nk_int32 cote = 1;		///< un bord d'ouverture : +1 celui des grandes coordonnées, -1 l'autre
				float32 coins[12] = {}; ///< ses quatre coins (x, y, z en mètres), pour le contour
				NkPlanAppMur mur;			  ///< Mur : le mur du plan
				NkPlanAppOuverture ouverture; ///< une ouverture : laquelle
				NkString raison;			  ///< une face visée qui ne se pousse pas : pourquoi
		};

		/// (26/12) Un point d'une face du volume pour la sonde (« @volume.face.mur ») : à l'écran, avec la normale de la face
		/// projetée (un mètre, en pixels) et le gain du geste.
		struct NkPlanAppPointFace {
				bool trouve = false;
				float32 x = 0.f, y = 0.f, vx = 0.f, vy = 0.f, gain = 0.f;
		};

		/// (26/12, lot 8) LA CAMÉRA DU VOLUME à la dernière image, posée par son dessin : de quoi projeter un point (mètres) à
		/// l'écran hors du dessin (la sonde vise un point d'un mur), comme le cadrage du plan 2D. Fausse avant le premier dessin.
		struct NkPlanAppCamera3D {
				bool valide = false;
				float32 ex = 0.f, ey = 0.f, ez = 0.f; ///< l'œil (mètres)
				float32 fx = 0.f, fy = 0.f, fz = 0.f; ///< l'avant, unitaire
				float32 rx = 0.f, ry = 0.f, rz = 0.f; ///< la droite, unitaire
				float32 ux = 0.f, uy = 0.f, uz = 0.f; ///< le haut, unitaire
				float32 focale = 0.f;				  ///< pixels
				float32 ox = 0.f, oy = 0.f;			  ///< le milieu de la vue, à l'écran
		};

		/// (27/12, lot 9) LA FENÊTRE EN COLONNE : la fenêtre d'un niveau voisin (le plus proche au-dessous ou au-dessus par le
		/// sol, dans le bâtiment montré) sur l'axe de laquelle une fenêtre tracée ou posée vient de se caler.
		struct NkPlanAppColonne {
				bool trouve = false;
				nk_int32 niveau = -1;  ///< le rang du niveau voisin dans le bâtiment montré
				nk_size fenetre = 0;   ///< le rang de sa fenêtre
				nk_int64 centre = 0;   ///< l'axe (unités) : le centre calé
		};

		/// (27/12, lot 10) Une porte ou une fenêtre telle que l'élévation l'a dessinée (unités : u le long du mur, z au-dessus du
		/// sol du niveau), pour la sonde.
		struct NkPlanAppOuvertureElev {
				bool porte = false;
				nk_int64 u0 = 0, u1 = 0, z0 = 0, z1 = 0;
		};
		static constexpr nk_int32 NK_PLAN_APP_ELEV_OUVERTURES_MAX = 24;

		/// (27/12, lot 10) L'ÉLÉVATION D'UN MUR : sa vue de face, à plat et à l'échelle (la longueur du mur, la hauteur du niveau,
		/// le sol, les ouvertures), où l'on trace portes et fenêtres comme sur la face d'un mur du volume (lot 8). Quand elle est
		/// ouverte, la zone du volume se partage : elle en haut, le volume en bas. Le cadrage est celui de la dernière image.
		struct NkPlanAppElevation {
				bool ouverte = false;
				NkPlanAppMur mur;			 ///< le mur montré, sur le niveau montré (re-étendu à chaque image)
				nk_int32 cote = 1;			 ///< d'où on le regarde : +1 du côté des grandes coordonnées (est, nord), -1 de l'autre
				nk_int64 graine = 0;		 ///< un point du mur (unités le long de sa ligne) d'où il se retrouve quand le document change
				nk_int32 batiment = 0, niveau = 0; ///< le niveau où il est montré (un autre niveau choisi : la même ligne y est cherchée)
				NkString par;				 ///< d'où elle a été ouverte : « plan », « volume », « panneau » (pour la sonde)
				// le cadrage posé par le dessin : X(u) = x0 + (u - de) * s si droite > 0, x0 + (a - u) * s sinon ; Y(z) = ySol - z * s
				bool cadre = false;
				float32 x0 = 0.f, ySol = 0.f;
				double s = 0.0;				 ///< pixels par unité, le même en longueur et en hauteur (à l'échelle)
				nk_int32 droite = 1;		 ///< +1 : u croît vers la droite de l'écran
				float32 zx = 0.f, zy = 0.f, zw = 0.f, zh = 0.f; ///< la zone de l'élévation à l'écran
				float32 vx = 0.f, vy = 0.f, vw = 0.f, vh = 0.f; ///< celle du volume, en dessous
				float32 fermerX = 0.f, fermerY = 0.f, fermerW = 0.f, fermerH = 0.f; ///< le bouton « Fermer » de l'en-tête
				bool fermerTenu = false;	 ///< l'appui a eu lieu sur ce bouton (le relâchement dessus ferme)
				nk_int64 zMax = 0;			 ///< le haut de ce qui est dessiné au-dessus du sol (unités)
				// la souris, et le rectangle tenu (outils Porte et Fenêtre), au pas de 5 cm
				bool vise = false;
				nk_int64 viseU = 0, viseZ = 0;
				bool trace = false;
				nk_int64 u0 = 0, z0 = 0, u1 = 0, z1 = 0; ///< le coin de l'appui, le coin sous la souris
				bool admis = false;			 ///< le rectangle tenu serait posé (dessin de la dernière image)
				NkString refus;				 ///< sinon, pourquoi
				nk_int32 cotesNombre = 0;	 ///< les cotes du tracé dessinées à la dernière image
				nk_int64 cotes[5] = {};		 ///< bout du côté « de », bout du côté « a », sol (allège), largeur, hauteur
				NkPlanAppColonne colonne;	 ///< la fenêtre en colonne sur laquelle le tracé s'est calé
				nk_int32 pointilles = 0;	 ///< les tirets de l'axe calé
				nk_int32 reperes = 0;		 ///< les axes des fenêtres des niveaux voisins dessinés en repère
				nk_int32 ouvertures = 0;	 ///< les portes et fenêtres de ce mur dessinées
				NkPlanAppOuvertureElev dessinees[NK_PLAN_APP_ELEV_OUVERTURES_MAX];
				bool traitPlan = false;		 ///< le plan a surligné ce mur à sa dernière image
		};

		struct NkPlanAppEtat {
				plan::NkPlanDocument doc;
				NkString chemin;		 ///< le fichier ouvert (vide : aucun)
				NkString message;		 ///< la dernière chose dite (ouvert, enregistré, refusé)
				bool ouvert = false;	 ///< un document est chargé
				bool modifie = false;	 ///< changé depuis l'ouverture ou le dernier enregistrement
				nk_int32 revision = 0;	 ///< +1 à chaque reconstruction (les vues s'y recalent)

				// ce qu'on tire du document (NkPlanAppReconstruire)
				plan::NkPlanModel maquette;
				NkVector<plan::NkPlanBuildingFootprint> emprises;
				nk_int64 empriseTotale = 0; ///< quarts (demi-unités²)
				nk_int64 ces = 0;			///< dix-millièmes
				NkString regles;			///< le résumé du vérificateur des pièces
				bool reglesOk = true;
				double volumeBoites = 0.0;	 ///< m³ : la somme des boîtes de la maquette (le témoin du volume)
				double volumeAcrotere = 0.0; ///< m³ : celles des acrotères
				nk_int32 solides = 0;		 ///< les solides (formes, marches tournantes)

				// la vue
				nk_int32 batiment = 0, niveau = 0; ///< le niveau montré en 2D
				bool masse = false;				   ///< la vue 2D montre le plan de masse
				float32 zoom2D = 1.f, panX = 0.f, panY = 0.f;
				bool glisse2D = false, glisse3D = false;
				float32 lacet = 0.75f, tangage = 0.55f, distance = 0.f; ///< la caméra 3D (distance 0 : à recadrer)

				// (24/12) la souris sur le plan : glisser un mur le déplace (au pas de 5 cm)
				NkPlanAppCadrage cadrage;		 ///< posé par le dessin du niveau, lu par la souris et la sonde
				NkPlanAppMur survol;			 ///< le mur sous la souris (surligné)
				NkPlanAppMur saisi;				 ///< le mur qu'on glisse
				bool glisseMur = false;			 ///< un mur est tenu
				float32 departX = 0.f, departY = 0.f; ///< où l'appui a eu lieu (écran)
				nk_int64 deltaMur = 0;			 ///< le déplacement en cours (unités, multiple de 5 cm), appliqué au relâchement

				// (24/12) l'annulation : le document d'avant chaque changement (portes NkPlanAppRegler..., mur glissé)
				NkVector<plan::NkPlanDocument> annulations;

				// (24/12) la pièce glissée tout entière, et l'outil de la souris
				bool glissePiece = false;		  ///< une pièce est tenue
				nk_size pieceSaisie = 0;		  ///< son rang dans le niveau montré
				nk_int64 deltaPX = 0, deltaPY = 0; ///< son déplacement en cours (unités, multiples de 5 cm)
				NkPlanAppOutil outil = NkPlanAppOutil::NK_PlanAppOutil_Selection;
				NkPlanAppOuverture ouvertureSurvol; ///< la porte ou la fenêtre sous la souris (gomme)

				// (25/12, lot 3) la pièce que la gomme retirerait, et le rectangle d'une pièce en cours de tracé
				nk_int32 pieceSurvol = -1;		///< son rang dans le niveau montré (-1 : aucune)
				bool tracePiece = false;		///< un rectangle est tenu (outil Pièce)
				nk_int64 traceX0 = 0, traceY0 = 0; ///< le coin de l'appui (unités, au pas de la souris)
				nk_int64 traceX1 = 0, traceY1 = 0; ///< le coin sous la souris

				// (25/12, lot 3) le FANTÔME de la porte ou de la fenêtre que le clic poserait (outils Porte et Fenêtre)
				bool fantome = false;		 ///< un mur est visé : le fantôme est dessiné
				bool fantomeAdmis = false;	 ///< le clic serait accepté (sinon fantomeRaison dit pourquoi)
				NkPlanAppMur fantomeMur;	 ///< le mur visé
				nk_int64 fantomeLe = 0;		 ///< le centre visé le long du mur (unités, au pas)
				NkString fantomeRaison;		 ///< le refus que le clic dirait
				/// (25/12, lot 3) après un clic qui pose (ou tente de poser), le fantôme se tait tant que la souris n'a pas
				/// bougé de 3 px : sinon il jugeait aussitôt la porte qu'on venait de poser et écrivait « Refusé » dessus
				bool fantomeEnPause = false;
				float32 pauseX = 0.f, pauseY = 0.f; ///< où le clic a eu lieu (écran)

				/// (26/12) les étiquettes des pièces posées par le dernier dessin du niveau (vidées à chaque dessin)
				NkVector<NkPlanAppEtiquette> etiquettes;

				// (26/12) LA POIGNÉE DU VOLUME : la hauteur du niveau montré, glissée sur le volume 3D (pas de 5 cm), appliquée
				// au relâchement par la même porte que le panneau (NkPlanAppReglerHauteurNiveau, Annuler)
				bool poigneeValide = false;				///< posée par le dernier dessin du volume
				float32 poigneeX = 0.f, poigneeY = 0.f; ///< sa place à l'écran (dessin précédent)
				float32 poigneePxParM = 0.f;			///< pixels par mètre vertical, là où elle est
				float32 poigneeVX = 0.f, poigneeVY = 0.f; ///< un mètre vers le haut, à l'écran, là où elle est
				/// les pixels de souris par mètre de hauteur pendant le geste : ceux de la vue, mais AU MOINS 37 (banc 20 : la
				/// vue d'ensemble donnait 6,8 px par mètre, un pixel valait 15 cm et le pas de 5 cm était inatteignable)
				float32 poigneeGain = 0.f;
				bool poigneeSurvol = false;				///< la souris est sur elle
				bool glisseHauteur = false;				///< la poignée est tenue (le glisser ne tourne plus la caméra)
				float32 hauteurDepartX = 0.f, hauteurDepartY = 0.f; ///< où l'appui a eu lieu (écran)
				nk_int64 hauteurAvant = 0;				///< la hauteur du niveau à l'appui (unités)
				nk_int64 deltaHauteur = 0;				///< le changement en cours (unités, multiple de 5 cm)

				// (26/12) LE POUSSER-TIRER (outil Pousser-tirer, sur le volume) : la face sous la souris, celle qu'on pousse,
				// le geste (au gain d'au moins 37 px par mètre, au pas de 5 cm), la longueur tapée pendant le geste
				NkPlanAppFace faceSurvol;
				NkPlanAppFace faceTenue;
				bool pousse = false;
				float32 pousseDepartX = 0.f, pousseDepartY = 0.f;
				float32 pousseVX = 0.f, pousseVY = 0.f; ///< un mètre le long de la normale, à l'écran (au départ)
				float32 pousseGain = 0.f;
				nk_int64 pousseDelta = 0; ///< le déplacement en cours le long de la normale (unités)
				NkString pousseSaisie;	  ///< la longueur tapée pendant le geste (« 1,25 »)
				NkString pousseMessage;	  ///< le dernier refus ou le dernier changement, dit sur le volume
				// (26/12, lot 4) LA LONGUEUR TAPÉE pendant le tracé d'une pièce (largeur puis profondeur) et pendant le glisser
				// d'un mur ; Maj fige la première dimension bougée (axeBouge : 0 la largeur, 1 la profondeur)
				NkString traceSaisie[2];
				nk_int32 traceChamp = 0; ///< la dimension qu'on tape : 0 la largeur, 1 la profondeur
				nk_int32 axeBouge = -1;	 ///< -1 : la souris n'a pas encore bougé
				float32 traceAppuiX = 0.f, traceAppuiY = 0.f; ///< où le premier coin a été posé (écran)
				bool axeFige = false;	 ///< Maj est tenue et la dimension axeBouge garde sa valeur
				nk_int64 axeValeur = 0;	 ///< le second coin figé sur cet axe (unités)
				NkString murSaisie;		 ///< le déplacement tapé pendant le glisser d'un mur
				// (26/12, lot 5) LE MUR CHOISI (un clic sans glisser, outil Sélection) : on le double à une distance tapée. Le
				// choix tombe si le document, le bâtiment ou le niveau montré changent
				bool murChoisi = false;
				NkPlanAppMur choisi;
				nk_int32 choisiRevision = 0, choisiBatiment = 0, choisiNiveau = 0;
				NkString doubleSaisie;	///< la distance tapée pour le doubler
				// (26/12, lot 5) les étiquettes du curseur du dernier dessin du niveau : combien, et combien mordent encore sur
				// une cote (0 attendu)
				nk_int32 curseurNombre = 0, curseurChevauche = 0;
				// (26/12, lot 2) L'ACCROCHAGE MAGNÉTIQUE du tracé (outil Pièce) : ce qui accroche sous la souris (survol ou coin
				// tenu), et où (unités), pour le repère dessiné
				NkPlanAppAccroche accroche = NkPlanAppAccroche::NK_PlanAppAccroche_Aucun;
				nk_int64 accrocheX = 0, accrocheY = 0;
				// (26/12, lot 3) LES LIGNES DE GUIDAGE actives : un x (ligne verticale) et un y (ligne horizontale), chacun avec le
				// point du mur d'où part le pointillé ; et, pour un mur glissé, la ligne du mur parallèle sur laquelle il se cale
				bool guideX = false, guideY = false;
				nk_int64 guideXPos = 0, guideXDe = 0; ///< la ligne x = guideXPos, le pointillé part de (guideXPos, guideXDe)
				nk_int64 guideYPos = 0, guideYDe = 0; ///< la ligne y = guideYPos, le pointillé part de (guideYDe, guideYPos)
				bool guideMur = false;
				nk_int64 guideMurPos = 0, guideMurDe = 0, guideMurA = 0; ///< la ligne du mur parallèle, et l'étendue du pointillé
				// (26/12, lot 7) le décalage d'une copie de niveau dans un bâtiment neuf, tapé au panneau (unités) ; faux : celui
				// par défaut (3 m à l'est de tout ce qui est bâti), recalculé à chaque image
				bool decalageTape = false;
				nk_int64 decalageX = 0, decalageY = 0;
				// (26/12, lot 8) L'OUVERTURE TRACÉE SUR LA FACE D'UN MUR (outils Porte et Fenêtre, sur le volume) : le point du
				// mur sous la souris, puis le rectangle tenu. Unités du plan : u le long du mur (y pour un mur vertical du plan, x
				// sinon), z au-dessus du sol du niveau montré, au pas de 5 cm.
				NkPlanAppCamera3D camera;
				bool murVise = false;		///< une face de mur du niveau montré est sous la souris
				NkPlanAppMur murOuv;		///< le mur de cette face (survol), puis celui du tracé
				nk_int32 murOuvAxe = 0;		///< la normale de la face : 0 x (mur vertical du plan), 1 y
				float32 murOuvPlan = 0.f;	///< la coordonnée de la face le long de sa normale (mètres)
				nk_int64 murViseU = 0, murViseZ = 0; ///< le point visé
				bool traceMur = false;		///< un rectangle est tenu
				nk_int64 traceMurU0 = 0, traceMurZ0 = 0, traceMurU1 = 0, traceMurZ1 = 0; ///< le coin de l'appui, le coin sous la souris
				nk_int32 cotesTraceNombre = 0; ///< les cotes dessinées à la dernière image (la sonde les compte)
				nk_int64 cotesTrace[5] = {};   ///< leurs valeurs : bout bas, bout haut, sol (allège), largeur, hauteur
				// (27/12, lot 9) la fenêtre en colonne : celle du tracé sur le volume, celle du fantôme sur le plan, et les tirets
				// de leur repère pointillé dessinés à la dernière image (la sonde les compte)
				NkPlanAppColonne colonneTrace, colonnePlan;
				nk_int32 pointillesTrace = 0, pointillesPlan = 0;
				// (27/12, lot 10) l'élévation d'un mur
				NkPlanAppElevation elev;
				/// pour la sonde : un point de chaque genre de face visible (recalculé quand la caméra change)
				NkPlanAppPointFace pointsFaces[8]; ///< (lot 6 : un huitième genre, le haut d'un mur ; avant : 7)
				float32 pointsCle[4] = {-1.f, -1.f, -1.f, -1.f};
				nk_int32 pointsRevision = -1;
		};

		/// (24/12) Les mesures des ouvertures posées à la souris : porte 0,90 m ; fenêtre 1,20 m, allège 0,90 m,
		/// hauteur 1,30 m (celles de l'exemple livré).
		static constexpr nk_int64 NK_PLAN_APP_PORTE_LARGEUR = 9000;
		static constexpr nk_int64 NK_PLAN_APP_FENETRE_LARGEUR = 12000;
		static constexpr nk_int64 NK_PLAN_APP_FENETRE_ALLEGE = 9000;
		static constexpr nk_int64 NK_PLAN_APP_FENETRE_HAUTEUR = 13000;
		/// (24/12) Le plus petit pas du centre d'une porte ou d'une fenêtre posée au clic : 10 cm.
		static constexpr nk_int64 NK_PLAN_APP_PAS_OUVERTURE = 1000;

		/// (24/12) Combien de changements on peut annuler (les plus anciens s'oublient).
		static constexpr nk_size NK_PLAN_APP_ANNULATIONS_MAX = 50;

		/// (24/12) Le pas de la souris sur un mur : 5 cm (500 unités de 0,1 mm).
		static constexpr nk_int64 NK_PLAN_APP_PAS_MUR = 500;
		/// (24/12) La plus petite pièce qu'un mur glissé peut laisser : 0,50 m de côté.
		static constexpr nk_int64 NK_PLAN_APP_COTE_MIN = 5000;
		/// (27/12, lot 9) La fenêtre en colonne : un centre à MOINS de 0,20 m de l'axe d'une fenêtre d'un niveau voisin s'y cale,
		/// si sa ligne de mur est à 0,30 m au plus de la sienne (même sens).
		static constexpr nk_int64 NK_PLAN_APP_COLONNE_ECART = 2000;
		static constexpr nk_int64 NK_PLAN_APP_COLONNE_LIGNE = 3000;

		/// Lit un fichier .nkplan ; faux (et le message) s'il est refusé, le document d'avant restant en place.
		bool NkPlanAppOuvrir(NkPlanAppEtat &e, const char *chemin);
		/// Écrit le document (la forme canonique de NKPlan) ; faux si l'écriture échoue.
		bool NkPlanAppEnregistrer(NkPlanAppEtat &e, const char *chemin);
		/// Refait la maquette, les emprises, le CES et les règles depuis le document.
		void NkPlanAppReconstruire(NkPlanAppEtat &e);

		/// Vrai sous la contre-épreuve « reglage_debranche » (NK_PLAN_APP_MUTATION), lue une fois.
		bool NkPlanAppReglageDebranche();
		/// La hauteur d'un niveau (unités de 0,1 mm, 2 m à 8 m) ; les niveaux posés au-dessus dans le même bâtiment montent
		/// ou descendent d'autant (ils restent empilés).
		bool NkPlanAppReglerHauteurNiveau(NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_int64 h);
		/// L'acrotère des toits plats : « regle » faux = la hauteur automatique (0,50 m, rien d'écrit) ; vrai = la ligne
		/// « acrotere <h> » (0 : aucun acrotère). Passe le document en version 3 s'il ne l'est pas.
		bool NkPlanAppReglerAcrotere(NkPlanAppEtat &e, bool regle, nk_int64 h);
		/// Le côté de la rue (« sud », « nord », « est », « ouest ») ; faux sans terrain. Version 3 aussi.
		bool NkPlanAppReglerCoteRue(NkPlanAppEtat &e, const char *cote);

		/// (24/12) Vrai sous la contre-épreuve « souris_debranchee » : la porte du mur glissé rend faux sans rien
		/// changer (le banc de la fenêtre doit rougir).
		bool NkPlanAppSourisDebranchee();
		/// (25/12, lot 3) Vrai sous la contre-épreuve « fantome_debranche » : aucun fantôme n'est calculé sous la souris.
		bool NkPlanAppFantomeDebranche();
		/// (25/12, lot 3) Vrai sous « fantome_sans_pause » : le fantôme reprend dès l'image qui suit la pose (le
		/// comportement d'avant la correction, où « Refusé » s'écrivait sur la porte qu'on venait de poser).
		bool NkPlanAppFantomeSansPause();
		/// (26/12) Vrai sous « etiquette_sur_escalier » : l'étiquette d'une pièce reste au milieu, même sur son escalier
		/// (le comportement d'avant, où la flèche de l'escalier tournant couvrait « Tour »).
		bool NkPlanAppEtiquetteSurEscalier();
		/// (26/12, lot 2) Vrai sous « accrochage_debranche » : les coins du tracé restent au pas de la souris.
		bool NkPlanAppAccrochageDebranche();
		/// (26/12, lot 3) Vrai sous « guides_debranches » : plus de ligne de guidage (ni calage, ni pointillé).
		bool NkPlanAppGuidesDebranches();
		/// (26/12) Vrai sous « pousser_debranche » : le pousser-tirer ne change rien au document.
		bool NkPlanAppPousserDebranche();
		/// (26/12) Vrai sous « saisie_ignoree » : la longueur tapée pendant le geste est ignorée.
		bool NkPlanAppSaisieIgnoree();
		/// (26/12, lot 4) Vrai sous « saisie_trace_ignoree » : la longueur tapée pendant le tracé ou le glisser d'un mur est
		/// ignorée.
		bool NkPlanAppSaisieTraceIgnoree();
		/// (26/12, lot 4) Vrai sous « maj_ignoree » : Maj ne fige plus la dimension.
		bool NkPlanAppMajIgnoree();
		/// (26/12, lot 5) Vrai sous « etiquette_sur_cote » : les étiquettes du curseur ne s'écartent plus des cotes.
		bool NkPlanAppEtiquetteSurCote();
		/// (26/12, lot 6) La hauteur particulière du mur (unités, 0,20 à 8 m) au-dessus du sol du niveau ; 0 ou la hauteur du
		/// niveau : il reprend sa hauteur d'usage (rien d'écrit). Une annulation. Contre-épreuve « hauteur_mur_debranchee ».
		bool NkPlanAppReglerHauteurMur(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int64 h);
		/// (26/12, lot 6) La hauteur particulière écrite au milieu de ce mur, 0 s'il n'en a pas.
		nk_int64 NkPlanAppHauteurMur(const NkPlanAppEtat &e, const NkPlanAppMur &m);
		/// (26/12, lot 5) LE MUR DOUBLÉ : une pièce de « distance » unités (0,50 m au moins) collée au mur sur toute sa
		/// longueur, du côté libre : son bord est le mur parallèle. Refuse (faux, et le dit) s'il n'y a de place d'aucun
		/// côté. Contre-épreuve « doubler_debranche ».
		bool NkPlanAppDoublerMur(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int64 distance);
		/// (26/12, lot 5) LA ZONE FERMÉE autour du point (unités) remplie d'une pièce : le rectangle que bornent les murs
		/// les plus proches dans les quatre directions, s'ils couvrent chacun tout leur côté. Refuse (faux, et le dit)
		/// sinon. Contre-épreuve « double_clic_debranche ».
		bool NkPlanAppRemplirVide(NkPlanAppEtat &e, nk_int64 x, nk_int64 y);
		/// (26/12) La face du volume que touche le rayon (origine o, direction d, en mètres) en premier, parmi toutes les
		/// boîtes de la maquette : elle n'est poussable que si elle appartient au niveau montré (sinon « raison »).
		NkPlanAppFace NkPlanAppFaceSousRayon(const NkPlanAppEtat &e, const float32 o[3], const float32 d[3]);
		/// (26/12) Pousse ou tire la face de « delta » unités le long de sa normale (positif : dans le sens de la normale), par
		/// la porte de ce qu'elle est : un mur (NkPlanAppDeplacerMur), le plafond (NkPlanAppReglerHauteurNiveau), le sol
		/// (NkPlanAppDeplacerSol), le bord d'une ouverture (NkPlanAppRedimensionnerOuverture). Une entrée d'annulation.
		/// Faux, avec la raison, si c'est refusé.
		bool NkPlanAppPousser(NkPlanAppEtat &e, const NkPlanAppFace &f, nk_int64 delta, NkString *raison);
		/// (26/12) Le sol du niveau monte de « dz » unités (descend si négatif) : le niveau rapetisse d'autant, son plafond
		/// ne bouge pas ; le niveau du dessous, s'il porte ce sol, grandit d'autant. Hauteurs de 2 m à 8 m ; pas sous le terrain.
		bool NkPlanAppDeplacerSol(NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_int64 dz, NkString *raison);
		/// (26/12) Les mesures d'une ouverture du niveau montré : centre et largeur (portes et fenêtres), allège et hauteur
		/// (fenêtres). Elle reste dans son mur, sans toucher une autre ouverture ; largeur de 0,40 m à 4 m.
		bool NkPlanAppRedimensionnerOuverture(NkPlanAppEtat &e, const NkPlanAppOuverture &o, nk_int64 centre, nk_int64 largeur, nk_int64 allege,
											  nk_int64 hauteur, NkString *raison);
		/// (26/12) Vrai sous « poignee_debranchee » : la poignée du volume ne se saisit pas (le glisser tourne la caméra).
		bool NkPlanAppPoigneeDebranchee();
		/// (26/12) Vrai sous « poignee_sans_pas » : la hauteur glissée n'est pas arrondie au pas de 5 cm.
		bool NkPlanAppPoigneeSansPas();
		/// (24/12) Vrai sous « enregistrer_debranche » : l'enregistrement rend faux sans écrire.
		bool NkPlanAppEnregistrerDebranche();
		/// (24/12) Le mur du niveau montré qui suit la ligne (sens, pos) et touche [de, a] : l'étendue grandit
		/// tant qu'un autre bord de pièce sur la même ligne la touche. Faux si aucun bord de pièce n'est sur cette ligne.
		bool NkPlanAppEtendreMur(const plan::NkPlanLevel &n, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 de, nk_int64 a, NkPlanAppMur &m);
		/// (24/12) LA PORTE DU MUR GLISSÉ (la souris et la sonde y passent) : déplace de « delta » (unités) les
		/// bords des pièces du niveau montré qui forment ce mur, les portes, fenêtres, pleins et cotes posés dessus. Refuse
		/// (faux, et le dit dans e.message) une pièce plus étroite que 0,50 m ou un chevauchement avec une autre pièce.
		bool NkPlanAppDeplacerMur(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int64 delta);
		/// (24/12) LA PORTE DE LA PIÈCE GLISSÉE : déplace tous les rectangles de la pièce « indice » du niveau
		/// montré de (dx, dy) unités, avec son étiquette posée à la main, ses fenêtres, ses pleins et ses portes vers le
		/// dehors. Une porte vers une autre pièce reste où elle est (elle relie toujours ces deux pièces : à replacer).
		/// Refuse (faux, et le dit) un chevauchement avec une autre pièce. Contre-épreuve « piece_debranchee ».
		bool NkPlanAppDeplacerPiece(NkPlanAppEtat &e, nk_size indice, nk_int64 dx, nk_int64 dy);
		/// (24/12) Pose une porte (0,90 m) sur la ligne de mur (sens, pos), centrée à « le » le long du mur,
		/// entre les deux pièces de part et d'autre (ou une pièce et le dehors). Refuse hors d'un bord de pièce, si la
		/// porte dépasse ce bord, ou si elle mord sur une autre ouverture du même mur. Contre-épreuve « outil_debranche ».
		bool NkPlanAppAjouterPorte(NkPlanAppEtat &e, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 le);
		/// (24/12) Pose une fenêtre (1,20 m) sur un mur EXTÉRIEUR (une pièce d'un seul côté), mêmes refus.
		bool NkPlanAppAjouterFenetre(NkPlanAppEtat &e, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 le);
		/// (25/12, lot 3) La porte (porte vrai) ou la fenêtre centrée à « le » sur la ligne (sens, pos) serait-elle
		/// acceptée ? Les MÊMES règles que NkPlanAppAjouterPorte et NkPlanAppAjouterFenetre, qui l'appellent ; « raison »
		/// (si non nul) reçoit le refus. Sert au fantôme dessiné sous la souris avant le clic.
		bool NkPlanAppOuvertureAdmise(const NkPlanAppEtat &e, bool porte, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 le, NkString *raison);
		/// (26/12, lot 8) La même règle pour une ouverture de « largeur » unités (la pose au clic l'appelle avec 0,90 m ou
		/// 1,20 m) : un bord de pièce la porte entière (une pièce de chaque côté, ou une et le dehors ; une seule pour une
		/// fenêtre : un mur extérieur), sans mordre sur une autre ouverture de la même ligne.
		bool NkPlanAppOuvertureAdmiseLargeur(const NkPlanAppEtat &e, bool porte, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 le, nk_int64 largeur,
											 NkString *raison);
		/// (26/12, lot 8) L'ouverture TRACÉE sur la face d'un mur serait-elle acceptée ? Les mesures de
		/// NkPlanAppRedimensionnerOuverture (0,40 m à 4 m de large ; une fenêtre : allège >= 0, hauteur >= 0,30 m, haut à 0,10 m
		/// au moins sous le plafond), puis NkPlanAppOuvertureAdmiseLargeur. Une porte : sa hauteur est celle des portes
		/// (2,10 m), allège et hauteur ne sont pas lues. Le tracé en cours la lit à chaque image, la pose aussi.
		bool NkPlanAppOuvertureTraceeAdmise(const NkPlanAppEtat &e, bool porte, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 centre, nk_int64 largeur,
											nk_int64 allege, nk_int64 hauteur, NkString *raison);
		/// (26/12, lot 8) POSE l'ouverture tracée (centre, largeur ; allège et hauteur pour une fenêtre) sur la ligne (sens, pos)
		/// du niveau montré, si NkPlanAppOuvertureTraceeAdmise l'accepte (sinon faux, et « raison »). Une annulation. Le format
		/// ne change pas : ce sont les lignes « porte » et « fenetre » de toujours. Contre-épreuve « trace_mur_debranche ».
		bool NkPlanAppAjouterOuvertureTracee(NkPlanAppEtat &e, bool porte, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 centre, nk_int64 largeur,
											 nk_int64 allege, nk_int64 hauteur, NkString *raison);
		/// (26/12, lot 8) Vrai sous « cotes_trace_absentes » : le tracé sur un mur ne dessine aucune cote.
		bool NkPlanAppCotesTraceAbsentes();
		/// (27/12, lot 9) LA FENÊTRE EN COLONNE. Cale « le » (le centre d'une fenêtre sur la ligne (sens, pos) du niveau montré) sur
		/// l'axe de la fenêtre la plus proche des niveaux voisins (le plus haut sol sous le sien, le plus bas au-dessus, dans le
		/// bâtiment montré) : même sens, ligne à NK_PLAN_APP_COLONNE_LIGNE près, centre à moins de NK_PLAN_APP_COLONNE_ECART ; le plus
		/// petit écart l'emporte. Seules les fenêtres droites comptent (pas les portes, pas les ouvertures des formes). Vrai si
		/// calé ; « ref » (si non nul) reçoit la fenêtre suivie (trouve faux sinon). La règle de pose n'en change pas.
		bool NkPlanAppCalerColonne(const NkPlanAppEtat &e, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 &le, NkPlanAppColonne *ref);
		/// (27/12, lot 9) Vrai sous « colonne_debranchee » : aucune fenêtre ne se cale (NkPlanAppCalerColonne rend faux).
		bool NkPlanAppColonneDebranchee();
		/// (27/12, lot 10) Les niveaux voisins du niveau montré dans son bâtiment : le plus haut sol sous le sien (« dessous ») et
		/// le plus bas au-dessus (« dessus ») ; -1 : aucun. La fenêtre en colonne et les repères de l'élévation les lisent.
		void NkPlanAppNiveauxVoisins(const NkPlanAppEtat &e, nk_int32 &dessous, nk_int32 &dessus);
		/// (27/12, lot 10) LES MESURES D'UN RECTANGLE TRACÉ sur un mur, coins (u0, z0) et (u1, z1) dans n'importe quel ordre (u le
		/// long du mur, z au-dessus du sol du niveau) : centre et largeur ; une fenêtre : allège et hauteur, et son centre calé en
		/// colonne (NkPlanAppCalerColonne, « colonne » reçoit la fenêtre suivie) ; une porte : du sol à 2,10 m. Le volume (lot 8)
		/// et l'élévation la lisent tous deux : un seul site pour ce calcul.
		void NkPlanAppMesurerTrace(const NkPlanAppEtat &e, bool porte, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 u0, nk_int64 z0, nk_int64 u1, nk_int64 z1,
								   nk_int64 &centre, nk_int64 &largeur, nk_int64 &allege, nk_int64 &hauteur, NkPlanAppColonne *colonne);
		/// (27/12, lot 10) Un tracé de moins de 0,20 m (un clic sans glisser) ne pose rien.
		bool NkPlanAppTracePetit(bool porte, nk_int64 largeur, nk_int64 hauteur);
		/// (27/12, lot 10) Le côté DU DEHORS d'un mur du niveau : +1 si des pièces le bordent du seul côté des petites coordonnées
		/// (on le regarde alors depuis les grandes : l'est, le nord), -1 dans l'autre cas, 0 si des pièces le bordent des deux côtés.
		nk_int32 NkPlanAppCoteDehors(const plan::NkPlanLevel &n, const NkPlanAppMur &m);
		/// (27/12, lot 10) OUVRE L'ÉLÉVATION du mur « m » du niveau montré, regardé du dehors (un mur extérieur) ou du côté
		/// « cotePrefere » (+1 ou -1 ; un mur intérieur). « par » : « plan », « volume » ou « panneau ». Faux sans niveau, hors d'un
		/// mur, ou sous la contre-épreuve « elevation_debranchee ».
		bool NkPlanAppOuvrirElevation(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int32 cotePrefere, const char *par);
		/// (27/12, lot 10) Ferme l'élévation (le tracé en cours est abandonné).
		void NkPlanAppFermerElevation(NkPlanAppEtat &e);
		/// (27/12, lot 10) À chaque image : le mur de l'élévation suit le document (re-étendu depuis sa graine) et le niveau
		/// montré (la même ligne sur l'autre niveau) ; sans mur là, ou en plan de masse, l'élévation se ferme et le dit. Vrai si
		/// elle reste ouverte.
		bool NkPlanAppSuivreElevation(NkPlanAppEtat &e);
		/// (27/12, lot 10) Vrai sous « elevation_debranchee » (l'élévation ne s'ouvre jamais), « cotes_elevation_absentes » (aucune
		/// cote du tracé en élévation), « elevation_miroir » (l'axe horizontal retourné : l'image en miroir de celle du volume).
		bool NkPlanAppElevationDebranchee();
		bool NkPlanAppCotesElevationAbsentes();
		bool NkPlanAppElevationMiroir();
		/// (24/12) Retire la porte ou la fenêtre visée du niveau montré.
		bool NkPlanAppRetirerOuverture(NkPlanAppEtat &e, const NkPlanAppOuverture &o);
		/// (25/12, lot 3) Ajoute au niveau montré une pièce d'un rectangle (unités, coins dans n'importe quel
		/// ordre), d'identifiant « p<N> » libre et de nom « Pièce <N> ». Refuse (faux, et le dit) un côté de moins de
		/// 0,50 m ou un chevauchement avec une autre pièce. Contre-épreuve « pieces_debranchees ».
		bool NkPlanAppAjouterPiece(NkPlanAppEtat &e, nk_int64 x0, nk_int64 y0, nk_int64 x1, nk_int64 y1);
		/// (25/12, lot 3) Retire la pièce « indice » du niveau montré, avec ses fenêtres, ses pleins, les portes
		/// qui la touchent et les paires « sans mur » et « muret » qui la nomment. Refuse (faux, et le dit) une pièce dont
		/// une autre dépend (une salle d'eau rattachée à cette chambre). Contre-épreuve « pieces_debranchees ».
		bool NkPlanAppRetirerPiece(NkPlanAppEtat &e, nk_size indice);

		/// (26/12, lot 7) LA COPIE D'UN NIVEAU (le niveau « niv » du bâtiment « bat »), reçue par le bâtiment « dest » :
		///   - dest == bat : juste au-dessus du niveau copié (z + h), les niveaux du dessus montent de h ; (dx, dy) nuls ;
		///   - un autre bâtiment : au-dessus de son niveau le plus haut, décalée de (dx, dy) unités ;
		///   - dest == le nombre de bâtiments : un bâtiment neuf (id libre « <id>_2 »…, nom « … (copie) », emprise décalée),
		///     la copie au sol du bâtiment copié, décalée de (dx, dy).
		/// Tout le niveau est copié (pièces, ouvertures, formes, cotes, hauteurs des murs) ; il prend un id de niveau libre
		/// dans tout le document (« <id>_2 »…), le nom « … (copie) », le nom court « … (c) », et devient le niveau montré. Les
		/// deux niveaux se modifient ensuite à part. Une annulation. Contre-épreuves « duplication_debranchee »,
		/// « niveaux_non_decales », « copie_sans_hauteurs », « translation_incomplete ».
		bool NkPlanAppDupliquerNiveau(NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_size dest, nk_int64 dx, nk_int64 dy);
		/// (26/12, lot 7) Le rectangle qui contient un niveau, à l'axe des murs (pièces, salles, murs courbes, colonnes,
		/// coupoles, escaliers tournants, toits avec leur débord) ; faux si le niveau est vide.
		bool NkPlanAppBoiteNiveau(const plan::NkPlanLevel &n, plan::NkPlanRect &r);
		/// (26/12, lot 7) Le décalage par défaut d'une copie dans un bâtiment neuf : 3 m à l'est de tout ce qui est bâti, à
		/// la même hauteur sur le plan (dy = 0).
		void NkPlanAppDecalageNeuf(const NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_int64 &dx, nk_int64 &dy);
		/// (26/12, lot 7) Le décalage qui cale le coin bas-gauche du niveau copié sur celui du niveau le plus haut du bâtiment
		/// « dest » ; faux si l'un des deux est vide.
		bool NkPlanAppDecalageSur(const NkPlanAppEtat &e, nk_size bat, nk_size niv, nk_size dest, nk_int64 &dx, nk_int64 &dy);

		/// (24/12) Annule le dernier changement (Ctrl+Z) : le document d'avant revient, la maquette est refaite.
		/// Faux s'il n'y a rien à annuler (ou sous la contre-épreuve « annuler_debranche »).
		bool NkPlanAppAnnuler(NkPlanAppEtat &e);

		/// Le niveau montré en 2D (nul si le document n'en a pas).
		const plan::NkPlanLevel *NkPlanAppNiveau(const NkPlanAppEtat &e);
		/// Le rang de ce niveau dans tout le document (celui des boîtes de la maquette), -1 sans niveau.
		nk_int32 NkPlanAppRangNiveau(const NkPlanAppEtat &e);

	} // namespace planapp
} // namespace nkentseu
