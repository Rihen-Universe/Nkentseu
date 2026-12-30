/**
 * @file NkCanvasApp.h
 * @brief La coquille d'application 2D sur NKCanvas : on en hérite et on remplit ses méthodes ; la fenêtre, la boucle et
 *        le cycle de vie mobile sont déjà faits.
 * @details A QUOI SERT CE FICHIER
 *            Il y a DEUX manieres d'ecrire une application NKCanvas, et les deux
 *            restent legitimes :
 *
 *              CLASSIQUE  on ecrit son nkmain, sa fenetre, sa boucle. Maitrise totale.
 *                         C'est ce que font Pong, Gemcrush, Songoo aujourd'hui.
 *              MODERNE    on herite de NkCanvasApp et on remplit des methodes. La
 *                         fenetre, la boucle et le cycle de vie mobile sont deja faits.
 *
 *            Ce fichier apporte la seconde. Il ne retire pas la premiere, et il ne se
 *            substitue a rien : c'est du code que l'on peut ne pas inclure.
 *
 *          CE QU'ELLE PREND EN CHARGE, ET POURQUOI CE SONT CELLES-LA
 *            Mesure du 2026-09-01 sur les 14 applications a fenetre du depot :
 *              - 14 creent leur NkRenderWindow a la main
 *              - 11 ecrivent leur propre boucle
 *              -  7 gerent le cycle de vie mobile : et SEPT SUR QUATORZE seulement,
 *                 c'est-a-dire que la moitie des applications reviennent d'arriere-plan
 *                 sur un ECRAN NOIR sans que rien ne le signale.
 *            Ce dernier chiffre est la vraie raison d'etre du fichier. Le reste est du
 *            confort ; ca, c'est un defaut que l'on ne peut pas voir depuis sa machine
 *            de developpement.
 *
 *          CE QU'ELLE NE PREND PAS EN CHARGE, ET C'EST DELIBERE
 *            - LE MULTI-FENETRE. Mesure : ZERO application de production du depot ouvre
 *              deux fenetres (seuls quatre fichiers de demo de Sandbox le font). Et le
 *              mobile n'a pas de multi-fenetre du tout : tout ce que la coquille prend
 *              en charge : pause, reprise, surface detruite, zone sure, est par nature
 *              mono-fenetre. Concevoir maintenant pour un cas que personne n'a, ce
 *              serait figer une forme sans le moindre retour.
 *              LA PORTE A UN NOM : le jour ou il en faut deux, on n'alourdit pas cette
 *              classe : on ajoute une NkCanvasView (fenetre + cible + ses virtuelles)
 *              dont l'application tient une liste. NKEvent route DEJA par NkWindowId
 *              (AddEventCallback(cb, windowId)), donc le routage est acquis.
 *              En attendant, une application multi-fenetre garde la maniere classique.
 *            - NKGUI. Voir NkCanvasGuiApp.h, en-tete SEUL. Poser NKGui ici forcerait
 *              tout dependant de NKCanvas a le compiler : exactement le defaut qui a
 *              fait que NKCanvas liait NKUI (module deprecie) pendant des mois.
 *
 *          LES EVENEMENTS : trois entrees, UN SEUL CHEMIN
 *            niveau 0  NKEvent inchange. AddEventCallback continue de fonctionner sans
 *                      que la coquille intervienne : mesure faite, DispatchToCallbacks
 *                      est appele depuis DeliverOnPumpThread, donc A L'EMPILEMENT, et
 *                      ne passe jamais par PollEvent. La coquille peut vider la file
 *                      sans jamais affamer un callback.
 *            niveau 1  OnEvent(const NkEvent&) -> bool. Le brut. true = consomme.
 *            niveau 2  OnPointer / OnKey / OnResize. DERIVES du niveau 1, jamais d'un
 *                      second abonnement : deux abonnements paralleles qui doivent
 *                      s'accorder sans que l'un soit la reference de l'autre, c'est le
 *                      defaut que ce depot paie en boucle.
 *
 *            ⚠️ LE CONTRAT QUI VA AVEC : avec la coquille, l'application n'appelle PLUS
 *            PollEvent elle-meme. La coquille depile ; un second depileur ne verrait
 *            rien. Les callbacks, eux, restent entierement libres.
 *
 *          OU AJOUTER LA PROCHAINE CHOSE
 *            - un reglage de demarrage      -> NkCanvasAppConfig
 *            - un evenement typé de plus    -> une virtuelle On*, PLUS son aiguillage
 *                                              dans NkCanvasApp::DispatchTyped (.cpp).
 *                                              Ne jamais l'abonner separement.
 *            - un besoin propre a une appli -> chez l'application, pas ici.
 * @ingroup CanvasModule
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKCANVAS_NKCANVASAPP_H__
#define __NKENTSEU_NKCANVAS_NKCANVASAPP_H__

#include "NKCanvas/Renderer/Targets/NkRenderWindow.h"
#include "NKCore/NkOptional.h"
#include "NKCore/NkTypes.h"
#include "NKEvent/NkPointerEvent.h"
#include "NKEvent/NkSafeArea.h"
#include "NKMath/NKMath.h"
#include "NKWindow/Core/NkEntry.h"
#include "NKTime/NkChrono.h"
#include "NKWindow/Core/NkWindowConfig.h"
#include "NKWindow/NKWindow.h"

namespace nkentseu {
	class NkKeyPressEvent;
	class NkKeyReleaseEvent;

	namespace renderer {

		/**
		 * @struct NkCanvasAppConfig
		 * @brief Reglages lus UNE FOIS, avant la creation de la fenetre.
		 *
		 * A remplir dans le constructeur de la classe derivee : c'est le seul
		 * moment ou la fenetre n'existe pas encore. Modifier un champ apres
		 * coup n'a aucun effet : et le journal le dit plutot que de l'ignorer.
		 * @ingroup CanvasModule
		 */
		struct NkCanvasAppConfig {
				// ── LES SIX RACCOURCIS ────────────────────────────────────────
				/// @brief Ils couvrent le cas courant et ne bougent pas : tout le code
				/// existant continue de fonctionner sans une ligne de changement.
				NkString title = "Application NKCanvas";
				uint32 width = 960; ///< Largeur de la fenêtre.
				uint32 height = 540; ///< Hauteur de la fenêtre.
				bool resizable = true; ///< Vrai si la fenêtre se redimensionne.
				bool centered = true; ///< Vrai pour centrer la fenêtre à l'écran.
				bool frame = true; ///< false = sans bordure (barre de titre dessinee par l'app)

				// ── ET LA CONFIGURATION DE FENETRE COMPLETE (25/09/2026) ──────
				//
				/// @brief LE DEFAUT QUE CE CHAMP CORRIGE : `CreateWindowAndTarget`
				/// recopiait SIX champs de `NkWindowConfig` sur vingt-cinq. Un
				/// utilisateur de NKCanvas : c'est-a-dire la plupart, ne pouvait
				/// donc atteindre NI `movable`, NI `closable`, NI `minimizable`,
				/// NI `maximizable`, NI `modal`, NI `canFullscreen`, NI
				/// `minWidth`/`maxWidth`, NI `bgColor`, NI `alwaysOnTop`, NI
				/// `clickThrough`, NI `opacity`, NI `noActivate`, NI
				/// `transparent`, NI `hasShadow`, NI `dropEnabled`, NI
				/// `iconPath`, NI `native`. Ces reglages etaient perdus AVANT
				/// meme d'atteindre NKWindow : aucun correctif du dorsal ne
				/// pouvait les rendre visibles ici.
				///
				/// COMMENT LES DEUX COEXISTENT, et la regle est simple :
				///   `fenetre` est la base, les six raccourcis sont appliques
				///   PAR-DESSUS. Qui ne touche a rien garde exactement le
				///   comportement d'avant ; qui remplit `fenetre` obtient les
				///   vingt-cinq reglages ; qui remplit les deux voit le raccourci
				///   gagner, parce qu'il est le plus specifique et le plus visible
				///   a la lecture.
				///
				/// ⚠️ `fenetre.width/height` sont une taille CLIENT, comme tout
				///    ce qui touche a la taille dans NKWindow. Voir le bloc
				///    LE CONTRAT en tete de `NkWindowConfig.h`.
				NkWindowConfig window;

				/**
				 * @brief NK_GraphicsApi_None = "choisis pour moi" : la coquille resout
				 * selon la plateforme, apres avoir consulte la ligne de commande
				 * et l'environnement. Poser une valeur precise ici la propose
				 * comme DEFAUT DE L'APPLICATION : la ligne de commande et
				 * l'environnement restent prioritaires.
				 *
				 * ⚠️ NE PAS y mettre NK_GraphicsApi_Auto : cette valeur existe dans
				 * l'enumeration et AUCUNE fabrique ne sait la resoudre. Elle
				 * rendait "Unknown or unsupported API: None" et fermait la
				 * fenetre aussitot ouverte.
				 */
				NkGraphicsApi backend = NkGraphicsApi::NK_GraphicsApi_None;

				/**
				 * @brief (03/12/2026 ; Rodolf, 02/12 : « l'antialiasing doit etre fonctionnel sur tous nos
				 * jeux et applications » ; « bien sur, le concepteur peut le desactiver s'il veut ») LE LISSAGE DE
				 * L'APPLICATION. -1 : le defaut de la plateforme (NkCanvasLissageParDefaut : 4 sur un ordinateur, 2 sur
				 * un telephone). 0 : COUPE, partout (pas de MSAA, pas de frange des traits de NKGui : le pixel art).
				 * 2, 4 ou 8 : les echantillons du MSAA de la fenetre, sur les dorsaux qui en ont un (DX11, OpenGL,
				 * OpenGL ES, WebGL) ; la frange des traits de NKGui reste active. Avant : 4 sur DX11 SEUL, 0 ailleurs
				 * (les formes pleines et les images tournees en escalier sous OpenGL, donc sur les telephones).
				 * --lissage=N et NK_LISSAGE=N (outil de mesure) l'emportent, dans cet ordre.
				 */
				int32 smoothing = -1;
				/**
				 * @brief (03/12/2026 ; Rodolf, 02/12 : « un jeu en pixel art doit pouvoir le couper
				 * entierement, texte compris s'il le veut ») LE TEXTE COUPE. Faux (defaut) : le texte garde le lissage
				 * de l'atlas de sa police (niveaux de gris), meme quand `lissage` vaut 0. Vrai : l'atlas est seuille a
				 * 50 % (encre ou fond, rien entre) et lu au plus proche : des lettres en escalier, comme le reste du
				 * pixel art. --texte-coupe[=0|1] et NK_TEXTE_COUPE=0|1 l'emportent, dans cet ordre.
				 */
				bool textSmoothingOff = false;
				/**
				 * @brief (04/12/2026) LE REPLI DE DORSAL D'UN JEU LIVRE. Faux (defaut) : un dorsal
				 * demande (--backend, NK_GFX_BACKEND, `backend`) est CELUI-LA, sans substitution, et la coquille se
				 * ferme s'il ne s'initialise pas (un banc doit mesurer ce qu'il demande). Vrai, sous Windows : s'il est
				 * refuse (Vulkan sans vulkan-1.dll ni pilote, par exemple), la coquille essaie DX11, puis OpenGL, puis
				 * le logiciel, et le DIT dans le journal (« REPLI DE DORSAL »). Le joueur d'Unkeny le pose : un jeu
				 * exporte demarre sur un autre dorsal plutot que de se fermer chez un joueur sans Vulkan.
				 */
				bool backendFallback = false;

				NkColor2D clearColor = NkColor2D{18, 18, 24, 255}; ///< Couleur d'effacement de chaque trame.

				/**
				 * @brief Plafond du pas de temps. Au retour de veille, l'horloge rend
				 * plusieurs secondes d'un coup : sans plafond, tout ce qui
				 * s'integre traverse les murs en une trame.
				 */
				float32 maxDeltaTime = 0.1f;

				/**
				 * @brief Cadence visee, en images par seconde. 0 = sans plafond.
				 *
				 * ⚠️ SUR LE WEB, LA BOUCLE CEDE LA MAIN A CHAQUE TRAME, QUE LE
				 * PLAFOND SOIT ACTIF OU NON. Une boucle `while` qui ne rend
				 * jamais la main au navigateur GELE L'ONGLET : le wasm demarre,
				 * la boucle part, et plus rien ne se peint. C'est le defaut
				 * signale par Rodolf le 2026-09-01 sur le .bat Web.
				 *
				 * Le mecanisme existait et etait juste : NkChrono::Sleep appelle
				 * emscripten_sleep(ms) et YieldThread appelle emscripten_sleep(0),
				 * tous deux avec ASYNCIFY deja actif. Ce qui manquait, c'etait
				 * l'APPEL. Mesure du jour : Pong etait la SEULE application du
				 * depot a plafonner sa cadence, et la seule a tourner sur le Web.
				 */
				int32 framesPerSecond = 60;
		};

		/**
		 * @struct NkLayoutInfo
		 * @brief Ce que la coquille a deja lu pour l'application a chaque changement
		 * de taille : rotation comprise.
		 * @ingroup CanvasModule
		 */
		struct NkLayoutInfo {
				uint32 width = 0; ///< Largeur de la surface.
				uint32 height = 0; ///< Hauteur de la surface.
				NkSafeAreaInsets safeArea; ///< encoche, barre de statut, indicateur de geste
				float32 density = 1.f;	   ///< facteur d'echelle de l'ecran (DPI)

				/**
				 * @fn IsPortrait
				 * @brief Dit si l'écran est en portrait.
				 * @return Vrai si la hauteur est au moins égale à la largeur (un écran carré compte comme portrait).
				 */
				bool IsPortrait() const noexcept {
					return height >= width;
				}
		};

		// =====================================================================
		// NkCanvasApp
		// =====================================================================
		/**
		 * @class NkCanvasApp
		 * @brief La coquille d'application 2D sur NKCanvas : on en hérite, on remplit ses méthodes virtuelles (OnInit,
		 *        OnUpdate, OnRender, OnEvent, OnPointer, OnLayout, OnPause, OnResume...), et elle crée la fenêtre et la
		 *        cible de rendu, tient la boucle et sa cadence, lit la ligne de commande (taille, dorsal, capture,
		 *        lissage), et suit le cycle de vie mobile (surface détruite puis recréée, zone sûre, rotation,
		 *        périphérique perdu). Une seule fenêtre ; NKGui vient par NkCanvasGuiApp.
		 * @ingroup CanvasModule
		 */
		class NkCanvasApp {
			public:
				/// @brief Constructeur par défaut : chaque champ garde sa valeur initiale.
				NkCanvasApp() = default;
				/// @brief Détruit l'application.
				virtual ~NkCanvasApp() = default;

				/// @brief Copie interdite.
				NkCanvasApp(const NkCanvasApp &) = delete;
				/// @brief Affectation interdite.
				NkCanvasApp &operator=(const NkCanvasApp &) = delete;

				/**
				 * @fn Run
				 * @brief Point d'entree de la maniere moderne.
				 *
				 * ⚠️ ON NE DEFINIT PAS DE NOUVEAU main. `nkmain` EST deja le
				 * point d'entree portable du depot (NkEntry.h:311), avec seize
				 * points d'entree de plateforme derriere lui. L'application
				 * garde donc son nkmain et delegue en une ligne :
				 *
				 *     int nkmain(const NkEntryState &state) {
				 *         return renderer::NkCanvasApp::Run<MonJeu>(state);
				 *     }
				 *
				 * Ecrire son nkmain n'est pas une corvee, c'est ce qui permet
				 * a une application de repondre AVANT toute fenetre : c'est
				 * ainsi que le banc de Gemcrush tourne sans ecran ni GPU.
				 * OnCommandLine() offre le meme point d'arret ici.
				 * @param state L'état d'entrée donné à nkmain (arguments, plateforme).
				 * @return Le code de sortie : celui que rend OnCommandLine quand il arrête tout avant la fenêtre ; -1
				 *         si la fenêtre ou la cible n'ont pu être créées ; -2 si OnInit refuse ; sinon 0, ou 2 si une
				 *         capture demandée n'a pas pu être prise.
				 */
				template <typename T> static int Run(const NkEntryState &state) {
					T app;
					return static_cast<NkCanvasApp &>(app).Execute(state);
				}

				// --- Services offerts a l'application -------------------------
				/**
				 * @fn Config
				 * @brief La configuration de l'application, modifiable (à remplir avant la création de la fenêtre, dans
				 *        OnCommandLine par exemple).
				 * @return La configuration, modifiable.
				 */
				NkCanvasAppConfig &Config() noexcept {
					return mConfig;
				}

				/**
				 * @fn Config
				 * @brief La configuration de l'application, en lecture.
				 * @return La configuration, en lecture seule.
				 */
				const NkCanvasAppConfig &Config() const noexcept {
					return mConfig;
				}

				/**
				 * @fn Window
				 * @brief La fenêtre de l'application.
				 * @return La NkWindow tenue par la coquille.
				 */
				NkWindow &Window() noexcept {
					return mWindow;
				}

				/**
				 * @fn Target
				 * @brief La cible de rendu de la fenêtre.
				 * @return La NkRenderWindow ; elle n'existe qu'entre la création de la fenêtre et la fin de Execute (à
				 *         ne pas appeler dans OnCommandLine).
				 */
				NkRenderWindow &Target() noexcept {
					return *mTarget;
				}

				/**
				 * @fn Layout
				 * @brief La mise en page lue à la dernière mesure : taille, zone sûre, densité.
				 * @return La NkLayoutInfo courante, calculée avant OnInit.
				 */
				const NkLayoutInfo &Layout() const noexcept {
					return mLayout;
				}

				/**
				 * @fn Smoothing
				 * @brief (03/12/2026) LE LISSAGE EN VIGUEUR : 0 = coupe, sinon les echantillons voulus
				 * (Config().lissage resolu par la ligne de commande, l'environnement et la plateforme).
				 * @return Le nombre d'échantillons voulu, 0 si le lissage est coupé.
				 */
				int32 Smoothing() const noexcept {
					return mSmoothing;
				}

				/**
				 * @fn ObtainedSamples
				 * @brief Les echantillons du MSAA VRAIMENT obtenus de la fenetre : 1 = sans (dorsal sans MSAA dans
				 *        NKCanvas :
				 * Vulkan, DX12, logiciel ; ou pilote qui l'a refuse). C'est ce chiffre que les bancs comparent.
				 * @return Le nombre d'échantillons obtenu, 1 sans MSAA.
				 */
				int32 ObtainedSamples() const noexcept {
					return mSamples;
				}

				/**
				 * @fn ChangeSmoothing
				 * @brief Change le lissage EN COURS DE ROUTE (un menu, un script). La frange des traits suit tout de
				 *        suite ;
				 * le MSAA aussi sur DX11 et OpenGL de bureau. Rend faux quand une partie attend le prochain demarrage
				 * (le dorsal ne sait pas changer ses echantillons sans recreer la fenetre) : le journal le dit.
				 * @param smoothing Le lissage voulu : un nombre d'échantillons (1 vaut 0, au plus 8), 0 pour couper,
				 *                une valeur négative pour le défaut de la plateforme.
				 * @return Vrai si le changement vaut tout de suite ; faux s'il n'agira qu'au prochain démarrage.
				 */
				bool ChangeSmoothing(int32 smoothing);
				/**
				 * @fn DefaultSmoothing
				 * @brief Le defaut de la plateforme : 4 sur un ordinateur ; 2 sur un telephone (Android, iOS, HarmonyOS
				 *        : un
				 * ecran dense, ou 2 echantillons suffisent a l'oeil, pour la moitie de la memoire de la surface).
				 * @return 4 sur un ordinateur, 2 sur Android, iOS et HarmonyOS.
				 */
				static int32 DefaultSmoothing() noexcept;

				/**
				 * @fn TextSmoothingOff
				 * @brief (03/12/2026) LE TEXTE COUPE EN VIGUEUR (Config().textSmoothingOff resolu par
				 *        la ligne de
				 * commande et l'environnement).
				 * @return Vrai si le texte coupé est en vigueur.
				 */
				bool TextSmoothingOff() const noexcept {
					return mTextSmoothingOff;
				}

				/**
				 * @fn ChangeTextSmoothingOff
				 * @brief Change le texte coupe EN COURS DE ROUTE (un menu, un script) : NkCanvasGuiApp retéléverse ses
				 *        trois
				 * polices tout de suite (OnTextSmoothingOffChange) ; une police que l'application televerse elle-meme
				 *        suit a
				 * son prochain televersement.
				 * @param cut Vrai pour activer le texte coupé, faux pour le couper ; ne fait rien si la valeur ne
				 *              change pas.
				 */
				void ChangeTextSmoothingOff(bool cut) {
					if (cut == mTextSmoothingOff) {
						return;
					}
					mTextSmoothingOff = cut;
					OnTextSmoothingOffChange();
				}

				/**
				 * @fn TextSmoothingOffForBackend
				 * @brief Ce que le dorsal d'interface doit appliquer : TextSmoothingOff(), sauf sous la contre-epreuve
				 *        des bancs
				 * NK_LISSAGE_MUTATION=texte-ignore (le reglage lu, mais jamais transmis : le banc doit rougir).
				 * @return TextSmoothingOff(), sauf si NK_LISSAGE_MUTATION vaut « texte-ignore » : faux alors.
				 */
				bool TextSmoothingOffForBackend() const noexcept;

				/**
				 * @fn RequestedBackend
				 * @brief (04/12/2026) LE DORSAL DEMANDE et LE DORSAL RETENU (valables des OnInit).
				 *        Ils
				 * different seulement apres un REPLI DE DORSAL (Config().backendFallback) : l'application peut alors le
				 * dire dans SON journal (le journal du logger d'une version Release ne garde que les erreurs).
				 * @return L'API demandée par la configuration ou la ligne de commande.
				 */
				NkGraphicsApi RequestedBackend() const noexcept {
					return mRequestedBackend;
				}

				/**
				 * @fn ChosenBackend
				 * @brief L'API retenue au démarrage (valable dès OnInit) ; elle diffère de RequestedBackend seulement
				 *        après un repli de dorsal.
				 * @return L'API du contexte graphique créé.
				 */
				NkGraphicsApi ChosenBackend() const noexcept {
					return mResolvedBackend;
				}

				/**
				 * @fn Time
				 * @brief Secondes ecoulees depuis OnInit, plafond applique.
				 * @return Le temps écoulé depuis OnInit, en secondes (la somme des pas de temps plafonnés).
				 */
				float32 Time() const noexcept {
					return mTime;
				}

				/**
				 * @fn Quit
				 * @brief Demande l'arret. La trame courante se termine proprement.
				 */
				void Quit() noexcept {
					mRunning = false;
				}

				/**
				 * @fn IsSuspended
				 * @brief true entre OnPause et OnResume : la surface native n'existe
				 * pas. Rien ne doit etre dessine dans cet etat.
				 * @return Vrai entre OnPause et OnResume.
				 */
				bool IsSuspended() const noexcept {
					return !mSurfaceAlive;
				}

			protected:
				// --- A remplir par l'application ------------------------------

				/**
				 * Appele AVANT toute creation de fenetre. Rendre une valeur =
				 * le programme s'arrete la avec ce code de sortie.
				 *
				 * C'est ce qui garde un banc lancable partout : pas de fenetre,
				 * pas de GPU, pas d'ecran. Le code de sortie EST le verdict.
				 */
				virtual NkOptional<int> OnCommandLine(const NkVector<NkString> &args) {
					(void)args;
					return NkOptional<int>();
				}

				/**
				 * Fenetre et cible de rendu existent. Rendre false = abandon.
				 */
				virtual bool OnInit() {
					return true;
				}

				virtual void OnUpdate(float32 deltaTime) {
					(void)deltaTime;
				}

				virtual void OnRender(NkRenderWindow &target) {
					(void)target;
				}

				virtual void OnShutdown() {
				}

				/**
				 * Le flux brut. true = consomme, la chaine s'arrete ici.
				 * Rendre false laisse la coquille faire son travail typé.
				 */
				virtual bool OnEvent(const NkEvent &event) {
					(void)event;
					return false;
				}

				/**
				 * Geste unifie souris + doigt. Derive de OnEvent, jamais d'un
				 * second abonnement.
				 */
				virtual bool OnPointer(const NkPointer &pointer) {
					(void)pointer;
					return false;
				}

				virtual bool OnKeyPress(const NkKeyPressEvent &event) {
					(void)event;
					return false;
				}

				/**
				 * Taille, zone sure et densite ont change (redimensionnement,
				 * rotation, retour d'arriere-plan). Appele AU MOINS une fois
				 * avant la premiere trame : jamais besoin de tester "est-ce
				 * que j'ai deja recu ma mise en page ?".
				 */
				virtual void OnLayout(const NkLayoutInfo &layout) {
					(void)layout;
				}

				/**
				 * DEMANDE de fermeture : croix de la fenetre, Alt+F4, geste
				 * systeme. Rendre false REFUSE la fermeture et rend la main a
				 * l'application.
				 *
				 * C'est ce qui permet de poser une confirmation, de sauvegarder,
				 * ou de fermer plus tard soi-meme par Quit(). Sans ce point de
				 * refus, une coquille ferme toujours, et aucune application ne
				 * peut proteger un travail non enregistre.
				 *
				 * ⚠️ Le defaut est `true` : on ferme. Un defaut a `false`
				 * rendrait injouable toute application qui oublie de le
				 * redefinir : elle refuserait de se fermer, et la seule issue
				 * serait de tuer le processus.
				 *
				 *     bool OnCloseRequested() override {
				 *         if (mTravailEnregistre) return true;
				 *         mDialogueQuitter = true;   // on affiche, on ne ferme pas
				 *         return false;
				 *     }
				 */
				virtual bool OnCloseRequested() {
					return true;
				}

				/**
				 * L'application part en arriere-plan ou perd le focus.
				 * C'est ICI que l'on coupe le son : sans cela, il continue de
				 * jouer par-dessus ce que l'utilisateur fait ensuite.
				 */
				virtual void OnPause() {
				}

				virtual void OnResume() {
				}

				// =====================================================
				// (28/11/2026) LA PERTE DU PERIPHERIQUE
				// =====================================================
				// Le contexte se marque invalide (DirectX 11 : Present rend
				// DXGI_ERROR_DEVICE_REMOVED, et la raison est au journal) ; la
				// boucle le voit apres Display et reprend UNE fois :
				//   OnDeviceLost      : lacher les identifiants de
				//                              dorsal, sauver ce qui doit l'etre ;
				//   (la cible est detruite et recreee)
				//   OnDeviceRecreated     : refaire les textures ;
				//   OnDeviceUnrecoverable : la recreation a echoue (ou
				//                              trop de pertes) : le dire ; la
				//                              boucle s'arrete ensuite.
				// NK_SIMULER_PERTE_PERIPHERIQUE=N (DirectX 11) simule la perte a
				// la N-ieme presentation, pour les bancs.
				virtual void OnDeviceLost() {
				}

				virtual void OnDeviceRecreated() {
				}

				virtual void OnDeviceUnrecoverable() {
				}

				/**
				 * (03/12/2026) TextSmoothingOff() vient de changer (ChangeTextSmoothingOff) :
				 *        NkCanvasGuiApp
				 * retéléverse ses polices.
				 */
				virtual void OnTextSmoothingOffChange() {
				}

				int32 DeviceLosses() const {
					return mDeviceLosses;
				}

				// =====================================================
				// CE QUE LE SYSTEME NE LIVRE PAS, IL ACCEPTE DE LE FAIRE
				// =====================================================
				// Aucune plateforme mobile ne livre a une application les
				// touches ACCUEIL, APPLICATIONS RECENTES, POWER, VEILLE.
				// Les trois methodes ci-dessous obtiennent le RESULTAT que
				// l'on cherchait en les demandant -- par une autre porte.
				//
				// ⚠️ Elles rendent `false` quand la cible ne sait pas faire,
				// et le journalisent. Une methode qui rendrait `true` sans
				// rien faire serait pire qu'absente : l'appelant la croirait.

				/**
				 * Empeche l'ecran de s'eteindre. A REMETTRE A `false` en
				 * quittant la partie : sinon on vide la batterie d'un
				 * utilisateur qui a repose son telephone.
				 */
				bool KeepScreenOn(bool active);

				/**
				 * Epingle l'ecran : accueil et applications recentes cessent
				 * de sortir de l'application. C'est la reponse reelle a
				 * « je veux ces boutons » -- non pas les recevoir, mais les
				 * neutraliser.
				 *
				 * ⚠️ Le systeme laisse une sortie deliberee (appui long sur
				 * Retour + Recentes) hors mode proprietaire d'appareil. Une
				 * application qui pourrait sequestrer un telephone serait une
				 * arme : on documente la limite au lieu de la contourner.
				 * Usage prevu : mode enfant, demonstration, examen.
				 */
				bool PinScreen(bool active);

				/**
				 * Pourquoi l'application a perdu le premier plan.
				 */
				enum class Reason {
					NK_Reason_Screen_Off,	   ///< bouton power, ou veille automatique
					NK_Reason_Foreground_Lost, ///< accueil, recentes, ou une autre application
					NK_Reason_Unknown		   ///< la question n'a pas pu etre posee
				};

				/**
				 * ⚠️ NE SEPARE PAS ACCUEIL DE RECENTES : aucune API publique
				 * ne le dit, donc on ne l'invente pas. Rendre « probablement
				 * accueil » serait une supposition que l'appelant croirait.
				 */
				Reason PauseReason() const {
					return mPauseReason;
				}

				/**
				 * (17/12/2026, fenetres-natives, W5) UNE IMAGE HORS DE LA BOUCLE : la mise en page relue (la taille de
				 *        la
				 * fenetre a pu changer), puis effacer, OnRender, presenter -- sans depiler les evenements ni appeler
				 * OnUpdate. Pour le rappel de la boucle MODALE de Windows (deplacer, redimensionner :
				 * NkEventSystem::SetSizeMoveFrameCallback), pendant laquelle la boucle de Run() est bloquee : sans
				 *        image,
				 * la fenetre reste figee ou etiree tant que le bord est tenu. Rend vrai si une image a ete presentee.
				 * Personne ne l'appelle par defaut : une application s'y abonne elle-meme (UnkenyEditor,
				 *        NkEditeurApp.cpp).
				 */
				bool OneFrameOutsideLoop();

			private:
				int Execute(const NkEntryState &state);
				bool CreateWindowAndTarget();
				NkGraphicsApi ResolveBackend(const NkVector<NkString> &args) const;
#if defined(NKENTSEU_PLATFORM_MACOS)
				static NkVector<NkGraphicsApi> MacOSOrder();
#endif
				/**
				 * (03/12/2026) le lissage dans la description du contexte (creation et reprise)
				 */
				static void SetSmoothing(NkContextDesc &desc, int32 smoothing) noexcept;
				void PumpEvents();
				/**
				 * Interroge la cible AU MOMENT de la pause : dix secondes plus
				 * tard, l'ecran a pu s'eteindre pour une autre raison.
				 */
				void MeasurePauseReason();
				bool HandleLifecycle(const NkEvent &event);
				void DispatchTyped(const NkEvent &event);
				void RefreshLayout(bool force);
				/**
				 * recree la cible UNE fois apres une perte du peripherique (voir le .cpp)
				 */
				void ResumeAfterLoss();
				/**
				 * Plafonne la cadence ET rend la main. Voir le .cpp : les deux
				 * branches cedent, et c'est ce qui evite le gel de l'onglet Web.
				 */
				void PaceFrame(NkChrono &chrono);

				NkCanvasAppConfig mConfig;
				NkWindow mWindow;
				NkRenderWindow *mTarget = nullptr;
				NkGraphicsApi mResolvedBackend = NkGraphicsApi::NK_GraphicsApi_None;
				/**
				 * (04/12/2026) le dorsal resolu AVANT les essais (RequestedBackend)
				 */
				NkGraphicsApi mRequestedBackend = NkGraphicsApi::NK_GraphicsApi_None;
				// Vrai quand le dorsal vient du DEFAUT de la plateforme (ni
				// --backend, ni NK_GFX_BACKEND, ni Config().backend) : sur macOS,
				// CreateWindowAndTarget essaie alors l'ordre complet
				// Vulkan -> Metal -> OpenGL -> logiciel (decision du 2026-10-01).
				mutable bool mDefaultBackend = false;

				// --capture=<fichier> [--capture-frame=N] : ecrit une image et sort.
				// ⚠️ CE N'EST PAS UN GADGET. Sans lui, la seule facon de savoir ce
				// qu'une application AFFICHE est de la lancer et de regarder : donc
				// impossible en integration continue, impossible sur une plateforme
				// qu'on n'a pas sous la main, et impossible a comparer d'une version
				// a l'autre. Un banc dit que les regles sont justes ; lui seul dit
				// que l'ecran l'est.
				NkString mCapturePath;
				int32 mCaptureFrame = 30;
				int32 mFrameIndex = 0;
				NkLayoutInfo mLayout;
				// --densite=D et --zone-sure=H,B[,G,D] (19/11/2026) : un TELEPHONE SIMULE sur un bureau. Avec
				// --taille=1170x2532 --densite=3 --zone-sure=141,102, l'application recoit la mise en page d'un
				// telephone 3x a encoche (NkLayoutInfo) et dessine a sa densite reelle : une capture montre ce que le
				// telephone montrera, au lieu d'un rendu 1x. 0 / non pose = ce que la fenetre declare.
				float32 mForcedDensity = 0.f;
				// (03/12/2026) le lissage resolu, et ce que la fenetre a vraiment obtenu
				int32 mSmoothingLine = -2; // --lissage=N lu (-2 : absent)
				int32 mSmoothing = 4;
				int32 mSamples = 1;
				// (03/12/2026) le texte coupe : --texte-coupe lu (-1 : absent), et sa valeur resolue
				int32 mTextSmoothingOffLine = -1;
				bool mTextSmoothingOff = false;
				bool mForcedSafeZone = false;
				NkSafeAreaInsets mZoneSure;

				float32 mTime = 0.f;
				bool mRunning = true;
				bool mSurfaceAlive = true; ///< false = arriere-plan : pas de surface native
				bool mHasFocus = true;
				bool mPaused = false;							 ///< etat courant vu par OnPause/OnResume
				Reason mPauseReason = Reason::NK_Reason_Unknown; ///< renseigne a chaque OnPause
				uint32 mLastWidth = 0;
				uint32 mLastHeight = 0;
				int32 mDeviceLosses = 0; ///< les pertes du peripherique reprises
		};

	} // namespace renderer
} // namespace nkentseu

#endif // __NKENTSEU_NKCANVAS_NKCANVASAPP_H__
