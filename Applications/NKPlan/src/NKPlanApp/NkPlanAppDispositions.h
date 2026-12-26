// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// =============================================================================
// NKPlanApp/NkPlanAppDispositions.h — LES DISPOSITIONS DE L'ÉCRAN PRINCIPAL DE NKPLAN (25/12/2026).
//
// Rodolf, 25/12 : « tous me plaisent, sans oublier d'ajouter la partie IA. Je veux A, B, C, et A avec la règle de C,
// donc 4 maquettes, et je vais choisir après avoir testé. » Les maquettes de référence : les planches A_e1..3,
// B_e1..3, C_e1..3 et leur planche commune, rangées hors du dépôt avec les rendus de NKPlan (D:\Rihen_Rendus).
//
// UNE couche de données commune (NkPlanAppVue, construite depuis l'état à chaque révision) et des dispositions qui ne
// sont que des VUES : elles dessinent, et chaque geste passe par les portes existantes de NkPlanAppEtat.h
// (NkPlanAppAjouterPiece, NkPlanAppDeplacerMur, NkPlanAppAnnuler...) : aucune logique en double. Les rares portes
// neuves (nommer et typer une pièce, taper une cote) sont ici, au même patron (mémoire pour Ctrl+Z, reconstruction).
//
// La disposition se choisit par « Affichage > Disposition » et se garde dans %USERPROFILE%/.nkplan_reglages.cfg
// (« disposition=a »). « Origine » est l'écran d'avant (panneau Réglages + plan et volume) : c'est le défaut, et la
// sonde des bancs l'impose sauf si NK_PLAN_DISPOSITION est donné (les bancs d'avant ne changent pas).
// =============================================================================
#pragma once

#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKPlanApp/NkPlanAppVues.h"
#include "NKPlanApp/NkPlanAppSocle.h"
#include "NKPlanApp/NkPlanAppIlyana.h" // (26/12) « Demander à Ilyana »

namespace nkentseu {
	namespace planapp {

		enum class NkPlanAppDisposition : nk_uint8 {
			NK_PlanAppDisposition_Origine = 0, ///< l'écran d'avant le 25/12
			NK_PlanAppDisposition_A,		   ///< A · Atelier
			NK_PlanAppDisposition_AR,		   ///< A avec les règles de C
			NK_PlanAppDisposition_B,		   ///< B · Pas à pas
			NK_PlanAppDisposition_C,		   ///< C · Plan, volume et règles
			NK_PlanAppDisposition_Nombre
		};
		const char *NkPlanAppDispositionNom(NkPlanAppDisposition d) noexcept;
		const char *NkPlanAppDispositionCle(NkPlanAppDisposition d) noexcept;
		bool NkPlanAppDispositionDepuisCle(const char *cle, NkPlanAppDisposition &d) noexcept;
		/// Vrai si la disposition est dessinée (les autres retombent sur A tant qu'elles ne le sont pas).
		bool NkPlanAppDispositionPrete(NkPlanAppDisposition d) noexcept;
		/// Le fichier des réglages de NKPlan (« cle=valeur » par ligne).
		NkString NkPlanAppReglagesChemin();
		bool NkPlanAppDispositionLire(NkPlanAppDisposition &d);
		bool NkPlanAppDispositionEcrire(NkPlanAppDisposition d);

		// ── LA COUCHE DE DONNÉES COMMUNE ─────────────────────────────────────────────────────────────────────────
		enum class NkPlanAppEtatRegle : nk_uint8 {
			NK_PlanAppEtatRegle_Ok = 0,
			NK_PlanAppEtatRegle_Attention,
			NK_PlanAppEtatRegle_Erreur,
			NK_PlanAppEtatRegle_NonVerifiee ///< la valeur n'est pas écrite dans le plan
		};
		struct NkPlanAppVueRegle {
				NkString texte;	 ///< la règle en mots (« Chaque chambre fait au moins 9,00 m² »)
				NkString mesure; ///< ce qu'on a mesuré, ou l'endroit fautif
				NkPlanAppEtatRegle etat = NkPlanAppEtatRegle::NK_PlanAppEtatRegle_Ok;
		};
		struct NkPlanAppVuePiece {
				NkString nom, type;
				nk_int64 quarts = 0; ///< la surface nette (quarts de demi-unités², comme NkPlanSurfaces)
				nk_int32 rang = 0;	 ///< son rang dans le niveau montré
				bool exterieur = false;
				nk_int64 largeur = 0, profondeur = 0; ///< son premier rectangle, axe des murs (unités)
		};
		struct NkPlanAppVueNiveau {
				NkString nom;
				nk_int64 z = 0;
				nk_int32 batiment = 0, niveau = 0, pieces = 0;
		};
		struct NkPlanAppVue {
				nk_int32 revision = -1;
				NkString titre;
				NkVector<NkString> batiments;
				NkVector<NkPlanAppVueNiveau> niveaux; ///< ceux du bâtiment montré, du plus haut au plus bas
				NkVector<NkPlanAppVuePiece> pieces;	  ///< celles du niveau montré
				nk_int64 totalQuarts = 0;			  ///< hors pièces extérieures (terrasses, loggias)
				NkVector<NkPlanAppVueRegle> regles;
				nk_int32 reglesTenues = 0, reglesVerifiees = 0;
				NkString terrain; ///< « 40,00 × 32,00 m », vide sans terrain
		};
		/// Remet la vue à jour si le document a changé (révision, niveau montré).
		void NkPlanAppConstruireVue(const NkPlanAppEtat &e, NkPlanAppVue &v);
		/// Les règles du cœur (plan::NkPlanVerifierPieces), en mots, pour un document : sert à la vue et à l'aperçu
		/// d'un changement avant de l'appliquer.
		void NkPlanAppReglesEnMots(const plan::NkPlanDocument &doc, NkVector<NkPlanAppVueRegle> &sortie, nk_int32 &tenues, nk_int32 &verifiees);
		/// Vrai pour un type de pièce extérieur (terrasse, loggia, balcon, jardin, cour).
		bool NkPlanAppTypeExterieur(const NkString &type) noexcept;

		// ── LES PORTES NEUVES (au patron de NkPlanAppEtat.cpp) ──────────────────────────────────────────────────────
		/// Nomme et type la pièce « rang » du niveau montré. Faux sans changement.
		bool NkPlanAppNommerPiece(NkPlanAppEtat &e, nk_size rang, const char *type, const char *nom);
		/// Donne à la pièce « rang » la largeur (axe x) ou la profondeur (axe y) voulue, en glissant son mur est (ou
		/// nord) par NkPlanAppDeplacerMur. Faux si refusé (le message de l'état dit pourquoi).
		bool NkPlanAppCoterPiece(NkPlanAppEtat &e, nk_size rang, bool largeur, nk_int64 voulue);

		// ── LA PARTIE IA : la proposition tirée d'une phrase (NkPlanAppIA.h la comprend, l'essaie, l'applique) ──────────
		enum class NkPlanAppVerbe : nk_uint8 {
			NK_PlanAppVerbe_Aucun = 0,
			NK_PlanAppVerbe_AjouterPiece,
			NK_PlanAppVerbe_PoserPorte,
			NK_PlanAppVerbe_PoserFenetre,
			NK_PlanAppVerbe_CoterPiece
		};

		struct NkPlanAppProposition {
				bool comprise = false;	///< la phrase a donné un verbe
				bool admise = false;	///< l'essai sur une copie a été accepté par la porte du document
				NkPlanAppVerbe verbe = NkPlanAppVerbe::NK_PlanAppVerbe_Aucun;
				NkString phrase;		///< ce qui a été écrit
				NkString compris;		///< ce qui a été compris, en mots
				NkString ligne;			///< la forme verbe (« porte ch esc »)
				NkString raison;		///< pourquoi ce n'est pas compris ou pas admis
				// une pièce
				NkString type, nom;
				nk_int64 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
				// une porte ou une fenêtre
				plan::NkPlanOrientation sens = plan::NkPlanOrientation::NK_PlanOrientation_V;
				nk_int64 pos = 0, le = 0;
				// une cote
				nk_int32 rang = -1;
				bool largeur = true;
				nk_int64 valeur = 0;
				// les règles après le changement (essai sur la copie)
				NkVector<NkPlanAppVueRegle> regles;
				nk_int32 tenues = 0, verifiees = 0, cassees = 0;
		};

		// ── LE DESSIN ──────────────────────────────────────────────────────────────────────────────────────────
		/// Ce que la disposition garde d'une image à l'autre (sélection, champ en cours, type choisi pour la pièce tracée).
		struct NkPlanAppDispoEtat {
				NkPlanAppDisposition disposition = NkPlanAppDisposition::NK_PlanAppDisposition_Origine;
				NkPlanAppVue vue;
				nk_int32 choisie = -1;		///< la pièce choisie (rang dans le niveau montré), -1 : aucune
				nk_int32 typeTrace = 1;		///< le type proposé à la pièce tracée (rang dans la liste des types)
				nk_int32 piecesAvantTrace = -1; ///< le nombre de pièces quand le tracé a commencé (pour typer la nouvelle)
				char champ[32] = {};		///< la cote en cours de saisie
				nk_int32 champPiece = -1;
				bool champLargeur = true;
				bool echelleVolume = true;	///< la vignette du volume est montrée (A)
				// B (pas à pas) : l'étape montrée, le plateau des pièces, la pièce du catalogue qui suit la souris, le mur cliqué
				nk_int32 etape = 2;			///< 0 programme, 1 plan de masse, 2 pièces, 3 portes et fenêtres, 4 coupes, 5 maquette 3D
				bool plateau = false;
				bool poser = false;
				nk_int32 typePose = 1;
				bool murVise = false;
				NkPlanAppMur mur;
				nk_int64 murLe = 0;
				float32 murX = 0.f, murY = 0.f; ///< où le mur a été cliqué (écran)
				float32 appuiX = 0.f, appuiY = 0.f; ///< où l'appui a eu lieu (un clic = appui et relâchement au même endroit)
				// C : 0 le plan, 1 le plan et le volume, 2 le volume
				nk_int32 vues = 1;
				// la partie IA (les quatre) : la phrase écrite, la proposition qu'elle a donnée, sa carte ouverte
				char ia[256] = {};
				NkPlanAppProposition prop;
				bool propOuverte = false;
				/// (26/12) « Demander à Ilyana » (NKConverse) : la demande en vol, sa réponse, ses compteurs
				NkPlanAppIlyana ilyana;
				// ce que la sonde lit
				nkgui::NkRect zonePlan{0.f, 0.f, 0.f, 0.f}, zoneVolume{0.f, 0.f, 0.f, 0.f};
				/// les lectures hors du tableau des pièces que l'ancien test de la carte de B aurait faites (0 attendu ; la
				/// contre-épreuve « choix_perime » les compte au lieu de les faire)
				nk_int32 horsBornes = 0;
		};
		/// Ce que l'application fait pour la disposition (ouvrir, enregistrer : les boîtes de main.cpp).
		struct NkPlanAppDispoIntention {
				bool ouvrir = false, enregistrer = false, exporter = false;
		};
		struct NkPlanAppDispoCtx {
				NkPlanAppEtat *e = nullptr;
				NkPlanAppEmpreinte *empPlan = nullptr, *empVolume = nullptr;
				void (*poserCible)(void *u, const char *nom, const nkgui::NkRect &r) = nullptr;
				void *u = nullptr;
				/// le pied de fenêtre du kit (sa barre d'état) : la disposition y écrit au lieu de dessiner la sienne
				void (*pied)(void *u, const char *gauche, const char *droite) = nullptr;
		};
		/// Dessine la disposition choisie dans « zone » (tout le corps de la fenêtre sous les menus).
		void NkPlanAppDessinerDisposition(nkgui::NkGuiContext &ui, const nkgui::NkRect &zone, NkPlanAppDispoEtat &d, NkPlanAppDispoCtx &c,
										  NkPlanAppDispoIntention &sortie);

	} // namespace planapp
} // namespace nkentseu
