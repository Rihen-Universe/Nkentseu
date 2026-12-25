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
// (24/12, nkplan-2) Le mur glissé à la souris passe lui aussi par UNE porte (NkPlanAppDeplacerMur), et chaque porte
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

		/// (24/12, nkplan-2) Le cadrage du plan 2D À LA DERNIÈRE IMAGE : de quoi passer d'un point de l'écran à un point du
		/// plan et retour (viser un mur à la souris, résoudre un nom de la sonde). Écran = (cx + (xd - mx) s, cy - (yd - my) s),
		/// xd et yd en DEMI-unités (0,05 mm). Faux tant que le niveau n'a pas été dessiné une fois.
		struct NkPlanAppCadrage {
				bool valide = false;
				double s = 0.0, cx = 0.0, cy = 0.0, mx = 0.0, my = 0.0;
		};

		/// (24/12, nkplan-2) UN MUR DU PLAN, tel que la souris le saisit : la ligne (sens, pos, en unités) et l'étendue
		/// [de, a] des bords de pièces qui la suivent sans interruption (un mur commun à plusieurs pièces bouge d'un bloc).
		struct NkPlanAppMur {
				bool trouve = false;
				plan::NkPlanOrientation sens = plan::NkPlanOrientation::NK_PlanOrientation_V;
				nk_int64 pos = 0, de = 0, a = 0;
		};

		/// (24/12, nkplan-2) L'OUTIL de la souris sur le plan 2D. Sélection : glisser un mur ou une pièce ; Porte et
		/// Fenêtre : un clic sur un mur en pose une ; Gomme : un clic sur une porte ou une fenêtre la retire.
		enum class NkPlanAppOutil : nk_uint8 {
			NK_PlanAppOutil_Selection,
			NK_PlanAppOutil_Porte,
			NK_PlanAppOutil_Fenetre,
			NK_PlanAppOutil_Gomme
		};

		/// (24/12, nkplan-2) Une ouverture visée (porte ou fenêtre du niveau montré), par son rang dans sa liste.
		struct NkPlanAppOuverture {
				bool trouve = false;
				bool porte = false; ///< vrai : n.portes[indice] ; faux : n.fenetres[indice]
				nk_size indice = 0;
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

				// (24/12, nkplan-2) la souris sur le plan : glisser un mur le déplace (au pas de 5 cm)
				NkPlanAppCadrage cadrage;		 ///< posé par le dessin du niveau, lu par la souris et la sonde
				NkPlanAppMur survol;			 ///< le mur sous la souris (surligné)
				NkPlanAppMur saisi;				 ///< le mur qu'on glisse
				bool glisseMur = false;			 ///< un mur est tenu
				float32 departX = 0.f, departY = 0.f; ///< où l'appui a eu lieu (écran)
				nk_int64 deltaMur = 0;			 ///< le déplacement en cours (unités, multiple de 5 cm), appliqué au relâchement

				// (24/12, nkplan-2) l'annulation : le document d'avant chaque changement (portes NkPlanAppRegler..., mur glissé)
				NkVector<plan::NkPlanDocument> annulations;

				// (24/12, nkplan-2) la pièce glissée tout entière, et l'outil de la souris
				bool glissePiece = false;		  ///< une pièce est tenue
				nk_size pieceSaisie = 0;		  ///< son rang dans le niveau montré
				nk_int64 deltaPX = 0, deltaPY = 0; ///< son déplacement en cours (unités, multiples de 5 cm)
				NkPlanAppOutil outil = NkPlanAppOutil::NK_PlanAppOutil_Selection;
				NkPlanAppOuverture ouvertureSurvol; ///< la porte ou la fenêtre sous la souris (gomme)
		};

		/// (24/12, nkplan-2) Les mesures des ouvertures posées à la souris : porte 0,90 m ; fenêtre 1,20 m, allège 0,90 m,
		/// hauteur 1,30 m (celles de l'exemple livré).
		static constexpr nk_int64 NK_PLAN_APP_PORTE_LARGEUR = 9000;
		static constexpr nk_int64 NK_PLAN_APP_FENETRE_LARGEUR = 12000;
		static constexpr nk_int64 NK_PLAN_APP_FENETRE_ALLEGE = 9000;
		static constexpr nk_int64 NK_PLAN_APP_FENETRE_HAUTEUR = 13000;
		/// (24/12, nkplan-2) Le plus petit pas du centre d'une porte ou d'une fenêtre posée au clic : 10 cm.
		static constexpr nk_int64 NK_PLAN_APP_PAS_OUVERTURE = 1000;

		/// (24/12, nkplan-2) Combien de changements on peut annuler (les plus anciens s'oublient).
		static constexpr nk_size NK_PLAN_APP_ANNULATIONS_MAX = 50;

		/// (24/12, nkplan-2) Le pas de la souris sur un mur : 5 cm (500 unités de 0,1 mm).
		static constexpr nk_int64 NK_PLAN_APP_PAS_MUR = 500;
		/// (24/12, nkplan-2) La plus petite pièce qu'un mur glissé peut laisser : 0,50 m de côté.
		static constexpr nk_int64 NK_PLAN_APP_COTE_MIN = 5000;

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

		/// (24/12, nkplan-2) Vrai sous la contre-épreuve « souris_debranchee » : la porte du mur glissé rend faux sans rien
		/// changer (le banc de la fenêtre doit rougir).
		bool NkPlanAppSourisDebranchee();
		/// (24/12, nkplan-2) Vrai sous « enregistrer_debranche » : l'enregistrement rend faux sans écrire.
		bool NkPlanAppEnregistrerDebranche();
		/// (24/12, nkplan-2) Le mur du niveau montré qui suit la ligne (sens, pos) et touche [de, a] : l'étendue grandit
		/// tant qu'un autre bord de pièce sur la même ligne la touche. Faux si aucun bord de pièce n'est sur cette ligne.
		bool NkPlanAppEtendreMur(const plan::NkPlanLevel &n, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 de, nk_int64 a, NkPlanAppMur &m);
		/// (24/12, nkplan-2) LA PORTE DU MUR GLISSÉ (la souris et la sonde y passent) : déplace de « delta » (unités) les
		/// bords des pièces du niveau montré qui forment ce mur, les portes, fenêtres, pleins et cotes posés dessus. Refuse
		/// (faux, et le dit dans e.message) une pièce plus étroite que 0,50 m ou un chevauchement avec une autre pièce.
		bool NkPlanAppDeplacerMur(NkPlanAppEtat &e, const NkPlanAppMur &m, nk_int64 delta);
		/// (24/12, nkplan-2) LA PORTE DE LA PIÈCE GLISSÉE : déplace tous les rectangles de la pièce « indice » du niveau
		/// montré de (dx, dy) unités, avec son étiquette posée à la main, ses fenêtres, ses pleins et ses portes vers le
		/// dehors. Une porte vers une autre pièce reste où elle est (elle relie toujours ces deux pièces : à replacer).
		/// Refuse (faux, et le dit) un chevauchement avec une autre pièce. Contre-épreuve « piece_debranchee ».
		bool NkPlanAppDeplacerPiece(NkPlanAppEtat &e, nk_size indice, nk_int64 dx, nk_int64 dy);
		/// (24/12, nkplan-2) Pose une porte (0,90 m) sur la ligne de mur (sens, pos), centrée à « le » le long du mur,
		/// entre les deux pièces de part et d'autre (ou une pièce et le dehors). Refuse hors d'un bord de pièce, si la
		/// porte dépasse ce bord, ou si elle mord sur une autre ouverture du même mur. Contre-épreuve « outil_debranche ».
		bool NkPlanAppAjouterPorte(NkPlanAppEtat &e, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 le);
		/// (24/12, nkplan-2) Pose une fenêtre (1,20 m) sur un mur EXTÉRIEUR (une pièce d'un seul côté), mêmes refus.
		bool NkPlanAppAjouterFenetre(NkPlanAppEtat &e, plan::NkPlanOrientation sens, nk_int64 pos, nk_int64 le);
		/// (24/12, nkplan-2) Retire la porte ou la fenêtre visée du niveau montré.
		bool NkPlanAppRetirerOuverture(NkPlanAppEtat &e, const NkPlanAppOuverture &o);

		/// (24/12, nkplan-2) Annule le dernier changement (Ctrl+Z) : le document d'avant revient, la maquette est refaite.
		/// Faux s'il n'y a rien à annuler (ou sous la contre-épreuve « annuler_debranche »).
		bool NkPlanAppAnnuler(NkPlanAppEtat &e);

		/// Le niveau montré en 2D (nul si le document n'en a pas).
		const plan::NkPlanLevel *NkPlanAppNiveau(const NkPlanAppEtat &e);
		/// Le rang de ce niveau dans tout le document (celui des boîtes de la maquette), -1 sans niveau.
		nk_int32 NkPlanAppRangNiveau(const NkPlanAppEtat &e);

	} // namespace planapp
} // namespace nkentseu
