/**
 * @file NkPlanAppDispositions.h
 * @brief LES DISPOSITIONS DE L'ÉCRAN PRINCIPAL DE NKPLAN (25/12/2026).
 * @details Rodolf, 25/12 : « tous me plaisent, sans oublier d'ajouter la partie IA. Je veux A, B, C, et A avec la règle de C,
 *          donc 4 maquettes, et je vais choisir après avoir testé. » Les maquettes de référence : les planches A_e1..3,
 *          B_e1..3, C_e1..3 et leur planche commune, rangées hors du dépôt avec les rendus de NKPlan (D:\Rihen_Rendus).
 *
 *          UNE couche de données commune (NkPlanAppView, construite depuis l'état à chaque révision) et des dispositions qui ne
 *          sont que des VUES : elles dessinent, et chaque geste passe par les portes existantes de NkPlanAppEtat.h
 *          (NkPlanAppAddRoom, NkPlanAppMoveWall, NkPlanAppCancel...) : aucune logique en double. Les rares portes
 *          neuves (nommer et typer une pièce, taper une cote) sont ici, au même patron (mémoire pour Ctrl+Z, reconstruction).
 *
 *          La disposition se choisit par « Affichage > Disposition » et se garde dans %USERPROFILE%/.nkplan_reglages.cfg
 *          (« disposition=a »). « Origine » est l'écran d'avant (panneau Réglages + plan et volume) : c'est le défaut, et la
 *          sonde des bancs l'impose sauf si NK_PLAN_DISPOSITION est donné (les bancs d'avant ne changent pas).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#include "NKPlanApp/NkPlanAppEtat.h"
#include "NKPlanApp/NkPlanAppVues.h"
#include "NKPlanApp/NkPlanAppSocle.h"
#include "NKPlanApp/NkPlanAppIlyana.h" // (26/12) « Demander à Ilyana »

namespace nkentseu {
	namespace planapp {

		enum class NkPlanAppLayout : nk_uint8 {
			NK_PlanAppLayout_Origin = 0, ///< l'écran d'avant le 25/12
			NK_PlanAppLayout_A,		   ///< A · Atelier
			NK_PlanAppLayout_AR,		   ///< A avec les règles de C
			NK_PlanAppLayout_B,		   ///< B · Pas à pas
			NK_PlanAppLayout_C,		   ///< C · Plan, volume et règles
			NK_PlanAppLayout_Count
		};
		const char *NkPlanAppLayoutName(NkPlanAppLayout d) noexcept;
		const char *NkPlanAppLayoutKey(NkPlanAppLayout d) noexcept;
		bool NkPlanAppLayoutFromKey(const char *cle, NkPlanAppLayout &d) noexcept;
		/// Vrai si la disposition est dessinée (les autres retombent sur A tant qu'elles ne le sont pas).
		bool NkPlanAppLayoutReady(NkPlanAppLayout d) noexcept;
		/// Le fichier des réglages de NKPlan (« cle=valeur » par ligne).
		NkString NkPlanAppSettingsPath();
		bool NkPlanAppLayoutRead(NkPlanAppLayout &d);
		bool NkPlanAppLayoutWrite(NkPlanAppLayout d);

		// ── LA COUCHE DE DONNÉES COMMUNE ─────────────────────────────────────────────────────────────────────────
		enum class NkPlanAppRuleStatus : nk_uint8 {
			NK_PlanAppRuleStatus_Ok = 0,
			NK_PlanAppRuleStatus_Warning,
			NK_PlanAppRuleStatus_Error,
			NK_PlanAppRuleStatus_Unchecked ///< la valeur n'est pas écrite dans le plan
		};
		struct NkPlanAppRuleView {
				NkString text;	 ///< la règle en mots (« Chaque chambre fait au moins 9,00 m² »)
				NkString measure; ///< ce qu'on a mesuré, ou l'endroit fautif
				NkPlanAppRuleStatus state = NkPlanAppRuleStatus::NK_PlanAppRuleStatus_Ok;
		};
		struct NkPlanAppRoomView {
				NkString name, type;
				nk_int64 quarters = 0; ///< la surface nette (quarts de demi-unités², comme NkPlanSurfaces)
				nk_int32 rank = 0;	 ///< son rang dans le niveau montré
				bool exterior = false;
				nk_int64 width = 0, depth = 0; ///< son premier rectangle, axe des murs (unités)
		};
		struct NkPlanAppLevelView {
				NkString name;
				nk_int64 z = 0;
				nk_int32 building = 0, level = 0, rooms = 0;
		};
		struct NkPlanAppView {
				nk_int32 revision = -1;
				NkString title;
				NkVector<NkString> buildings;
				NkVector<NkPlanAppLevelView> levels; ///< ceux du bâtiment montré, du plus haut au plus bas
				NkVector<NkPlanAppRoomView> rooms;	  ///< celles du niveau montré
				nk_int64 totalQuarters = 0;			  ///< hors pièces extérieures (terrasses, loggias)
				NkVector<NkPlanAppRuleView> rules;
				nk_int32 metRules = 0, checkedRules = 0;
				NkString terrain; ///< « 40,00 × 32,00 m », vide sans terrain
		};
		/// Remet la vue à jour si le document a changé (révision, niveau montré).
		void NkPlanAppBuildView(const NkPlanAppState &e, NkPlanAppView &v);
		/// Les règles du cœur (plan::NkPlanVerifierPieces), en mots, pour un document : sert à la vue et à l'aperçu
		/// d'un changement avant de l'appliquer.
		void NkPlanAppRulesInWords(const plan::NkPlanDocument &doc, NkVector<NkPlanAppRuleView> &sortie, nk_int32 &tenues, nk_int32 &verifiees);
		/// Vrai pour un type de pièce extérieur (terrasse, loggia, balcon, jardin, cour).
		bool NkPlanAppIsExteriorType(const NkString &type) noexcept;

		// ── LES PORTES NEUVES (au patron de NkPlanAppEtat.cpp) ──────────────────────────────────────────────────────
		/// Nomme et type la pièce « rang » du niveau montré. Faux sans changement.
		bool NkPlanAppNameRoom(NkPlanAppState &e, nk_size rang, const char *type, const char *nom);
		/// Donne à la pièce « rang » la largeur (axe x) ou la profondeur (axe y) voulue, en glissant son mur est (ou
		/// nord) par NkPlanAppMoveWall. Faux si refusé (le message de l'état dit pourquoi).
		bool NkPlanAppDimensionRoom(NkPlanAppState &e, nk_size rang, bool largeur, nk_int64 voulue);

		// ── LA PARTIE IA : la proposition tirée d'une phrase (NkPlanAppIA.h la comprend, l'essaie, l'applique) ──────────
		enum class NkPlanAppVerb : nk_uint8 {
			NK_PlanAppVerb_None = 0,
			NK_PlanAppVerb_AddRoom,
			NK_PlanAppVerb_SetDoor,
			NK_PlanAppVerb_SetWindow,
			NK_PlanAppVerb_DimensionRoom
		};

		struct NkPlanAppProposition {
				bool comprise = false;	///< la phrase a donné un verbe
				bool allowed = false;	///< l'essai sur une copie a été accepté par la porte du document
				NkPlanAppVerb verb = NkPlanAppVerb::NK_PlanAppVerb_None;
				NkString phrase;		///< ce qui a été écrit
				NkString compris;		///< ce qui a été compris, en mots
				NkString line;			///< la forme verbe (« porte ch esc »)
				NkString reason;		///< pourquoi ce n'est pas compris ou pas admis
				// une pièce
				NkString type, name;
				nk_int64 x0 = 0, y0 = 0, x1 = 0, y1 = 0;
				// une porte ou une fenêtre
				plan::NkPlanOrientation orientation = plan::NkPlanOrientation::NK_PlanOrientation_V;
				nk_int64 pos = 0, le = 0;
				// une cote
				nk_int32 rank = -1;
				bool width = true;
				nk_int64 value = 0;
				// les règles après le changement (essai sur la copie)
				NkVector<NkPlanAppRuleView> rules;
				nk_int32 met = 0, checked = 0, broken = 0;
		};

		// ── LE DESSIN ──────────────────────────────────────────────────────────────────────────────────────────
		/// Ce que la disposition garde d'une image à l'autre (sélection, champ en cours, type choisi pour la pièce tracée).
		struct NkPlanAppLayoutState {
				NkPlanAppLayout layout = NkPlanAppLayout::NK_PlanAppLayout_Origin;
				NkPlanAppView view;
				nk_int32 chosen = -1;		///< la pièce choisie (rang dans le niveau montré), -1 : aucune
				nk_int32 typeTrace = 1;		///< le type proposé à la pièce tracée (rang dans la liste des types)
				nk_int32 roomsBeforeTrace = -1; ///< le nombre de pièces quand le tracé a commencé (pour typer la nouvelle)
				char field[32] = {};		///< la cote en cours de saisie
				nk_int32 roomField = -1;
				bool widthField = true;
				bool scaleVolume = true;	///< la vignette du volume est montrée (A)
				// B (pas à pas) : l'étape montrée, le plateau des pièces, la pièce du catalogue qui suit la souris, le mur cliqué
				nk_int32 step = 2;			///< 0 programme, 1 plan de masse, 2 pièces, 3 portes et fenêtres, 4 coupes, 5 maquette 3D
				bool plateau = false;
				bool set = false;
				nk_int32 typePose = 1;
				bool aimedWall = false;
				NkPlanAppWall wall;
				nk_int64 wallAlong = 0;
				float32 wallX = 0.f, wallY = 0.f; ///< où le mur a été cliqué (écran)
				float32 pressX = 0.f, pressY = 0.f; ///< où l'appui a eu lieu (un clic = appui et relâchement au même endroit)
				// C : 0 le plan, 1 le plan et le volume, 2 le volume
				nk_int32 views = 1;
				// la partie IA (les quatre) : la phrase écrite, la proposition qu'elle a donnée, sa carte ouverte
				char ia[256] = {};
				NkPlanAppProposition prop;
				bool proposalOpen = false;
				/// (26/12) « Demander à Ilyana » (NKConverse) : la demande en vol, sa réponse, ses compteurs
				NkPlanAppIlyana ilyana;
				// ce que la sonde lit
				nkgui::NkRect zonePlan{0.f, 0.f, 0.f, 0.f}, zoneVolume{0.f, 0.f, 0.f, 0.f};
				/// les lectures hors du tableau des pièces que l'ancien test de la carte de B aurait faites (0 attendu ; la
				/// contre-épreuve « choix_perime » les compte au lieu de les faire)
				nk_int32 outOfBounds = 0;
		};
		/// Ce que l'application fait pour la disposition (ouvrir, enregistrer : les boîtes de main.cpp).
		struct NkPlanAppDispoIntention {
				bool open = false, save = false, exporter = false;
		};
		struct NkPlanAppDispoCtx {
				NkPlanAppState *e = nullptr;
				NkPlanAppFingerprint *planFingerprint = nullptr, *volumeFingerprint = nullptr;
				void (*setTarget)(void *u, const char *name, const nkgui::NkRect &r) = nullptr;
				void *u = nullptr;
				/// le pied de fenêtre du kit (sa barre d'état) : la disposition y écrit au lieu de dessiner la sienne
				void (*foot)(void *u, const char *left, const char *right) = nullptr;
		};
		/// Dessine la disposition choisie dans « zone » (tout le corps de la fenêtre sous les menus).
		void NkPlanAppDrawLayout(nkgui::NkGuiContext &ui, const nkgui::NkRect &zone, NkPlanAppLayoutState &d, NkPlanAppDispoCtx &c,
										  NkPlanAppDispoIntention &sortie);

	} // namespace planapp
} // namespace nkentseu
