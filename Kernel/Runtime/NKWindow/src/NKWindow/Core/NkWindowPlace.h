/**
 * @file NkWindowPlace.h
 * @brief Place retenue d'une fenêtre principale : écran, position et taille normales, état agrandi, enregistrés à la
 *        fermeture et rendus à l'ouverture.
 * @details LA PLACE RETENUE D'UNE FENETRE (21/12/2026)
 *
 *          POURQUOI (Rodolf, 20/12 05:11) : « pourquoi quand vscode [est] ferme sur l'autre ecran, si je l'ouvre il s'ouvre sur
 *          l'autre ecran, pareil que l'explorateur et plusieurs autres applications, mais c'est pas le cas pour nos
 *          applications ? », puis « retienne la position et la taille, maximiser ou non etc. ». NKWindow ne retenait rien :
 *          chaque ouverture recentrait la fenetre sur l'ecran principal (GetWindowPlacement ne servait qu'au plein ecran).
 *
 *          CE QUI EST RETENU, par application et par fenetre principale : l'ecran (son nom systeme et son rectangle), la
 *          position et la taille NORMALES (celles d'avant l'agrandissement), l'etat agrandi.
 *
 *          OU : <reglages de l'utilisateur>/<application>/fenetre_<cle>.place. C'est le dossier ou nos applications rangent
 *            deja leurs reglages : NkDirectory::GetAppDataDirectory (%APPDATA% sous Windows, ~/.config ailleurs), puis le nom
 *            de l'application (Unkeny y a %APPDATA%/UnkenyEditor/, le lanceur du kit %APPDATA%/<application>/
 *            recents_lanceur.cfg). Jamais dans Documents. <cle> : le `name` de la configuration (deux fenetres principales
 *            d'une meme application ont donc deux places si elles ont deux noms).
 *
 *          ⚠️ AUCUN CHAMP NEUF DANS NkWindowConfig NI DANS NkWindowData : leurs en-tetes sont lus par tout le depot, et un champ
 *             de plus aurait fait reconstruire chaque application pour une donnee que le dorsal sait garder seul. L'agrandi en
 *             attente d'une fenetre nee cachee vit dans une propriete Win32 de la fenetre, comme la place d'avant le plein ecran
 *             (NkWin32Window.cpp). Une application qui ne veut pas de place pose NK_PLACE=0 ; une fenetre fixe n'en a pas.
 *
 *          QUAND : enregistree par Close (donc aussi par le destructeur), rendue par Create avant la premiere apparition.
 *
 *          LA GARDE : une place entierement visible sur les ecrans branches est rendue telle quelle. Sinon : si l'ecran retenu
 *            n'existe plus, la fenetre revient sur l'ECRAN PRINCIPAL (Rodolf, 28/09 : « quand plusieurs ne sont pas branches, la
 *            mettre sur l'ecran principal ») ; s'il existe mais que la fenetre en debordait, elle y est ramenee ENTIEREMENT,
 *            bornee a sa zone de travail (sans la barre des taches). `NkPlaceRestore` est une fonction PURE : le banc lui donne
 *            une liste d'ecrans simulee (deux, puis un seul).
 *
 *          QUI N'EN A PAS :
 *            - une fenetre qui n'est pas principale : externe, enfant, outil, modale, plein ecran, sans activation,
 *            transparente,
 *              toujours devant, traversee par la souris, ou non redimensionnable (les ecrans de demarrage, les outils fixes) ;
 *            - une application qui impose sa taille : `--taille=` sur sa ligne de commande ;
 *            - un banc ou une sonde : NK_FENETRE_CACHEE, NK_SONDE, NK_FENETRE_TAILLE. Ils ne lisent ni n'ecrivent la place de
 *              l'utilisateur. NK_PLACE_DOSSIER=<dossier> : un banc lit et ecrit SA place dans ce dossier, jamais ailleurs ;
 *            - tout le monde si NK_PLACE=0.
 *
 *          CONTRE-EPREUVES (NK_PLACE_MUTATION) : `sans-sauvegarde` (Close n'ecrit rien), `sans-ramener` (la place retenue est
 *            rendue telle quelle, meme hors des ecrans).
 *
 *          PAR SYSTEME : Win32 la tient dans son dorsal (GetWindowPlacement, la zone de travail de chaque ecran, l'agrandi
 *            rendu a la premiere apparition). X11 et macOS passent par `NkPlaceReturnGeneric` / `NkPlaceRetainGeneric`,
 *            ecrites avec l'interface publique de NkWindow seule (EnumerateMonitors, GetPosition, SetSize...) : la taille y est
 *            celle de la zone client, et une fenetre fermee agrandie garde la taille normale de sa place precedente. Wayland
 *            n'en a pas : le compositeur place les fenetres, un client ne le peut pas.
 * @ingroup NKWindow
 * @note Explication détaillée : Docs/reference/fr/NKWindow/NkWindowPlace.md.
 * @note Exemple compilé : Docs/exemples/Runtime/NKWindow/place.cpp.
 * @note Fichier : <réglages de l'utilisateur>/<application>/fenetre_<clé>.place, la clé étant le name de la
 *       configuration.
 * @note Garde : une place entièrement visible est rendue telle quelle ; sinon la fenêtre revient sur l'écran principal
 *       si l'écran retenu n'existe plus, ou est ramenée entièrement dans la zone de travail de son écran.
 * @note N'ont pas de place : les fenêtres non principales (externe, enfant, outil, modale, plein écran, sans
 *       activation, transparente, toujours devant, traversée par la souris, non redimensionnable), les applications qui
 *       imposent leur taille (--taille=), les bancs et sondes (NK_FENETRE_CACHEE, NK_SONDE, NK_FENETRE_TAILLE), et tout le
 *       monde si NK_PLACE=0 ; NK_PLACE_DOSSIER=<dossier> envoie la place d'un banc dans ce dossier.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWINDOWPLACE_H__
#define __NKENTSEU_NKWINDOW_NKWINDOWPLACE_H__

#include "NKWindow/Core/NkWindowConfig.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	class NkWindow;

	/**
	 * @struct NkPlaceScreen
	 * @brief Un écran tel que la place le voit : nom système, rectangle, zone de travail (sans la barre des tâches ;
	 * nulle = le rectangle entier) et caractère principal.
	 * @note Coordonnées du bureau virtuel.
	 * @ingroup NKWindow
	 */
	struct NkPlaceScreen {
			char name[64] = {}; ///< Nom système de l'écran.
			int32 x = 0, y = 0, width = 0, height = 0; ///< Rectangle de l'écran, dans le bureau virtuel.
			/// @brief Zone de travail (sans la barre des tâches) ; nulle : le rectangle entier.
			int32 tx = 0, ty = 0, twidth = 0, theight = 0;
			bool main = false; ///< Vrai pour l'écran principal.
	};

	/**
	 * @struct NkPlaceWindow
	 * @brief Place d'une fenêtre : rectangle normal (Win32 : extérieur, cadre compris ; ailleurs : position extérieure
	 * et taille client), écran qui le portait, rectangle de cet écran à l'enregistrement et état agrandi.
	 * @ingroup NKWindow
	 */
	struct NkPlaceWindow {
			bool valid = false; ///< Vrai si la place a été lue ou enregistrée.
			char screen[64] = {}; ///< Nom de l'écran qui portait la fenêtre.
			int32 ex = 0, ey = 0, ewidth = 0, eheight = 0; ///< Rectangle de cet écran à l'enregistrement.
			int32 x = 0, y = 0, width = 0, height = 0; ///< Rectangle normal de la fenêtre.
			bool maximized = false; ///< Vrai si la fenêtre était agrandie.
	};

	/**
	 * @enum NkPlaceVerdict
	 * @brief Verdict de la garde sur une place retenue.
	 * @note None : rien de retenu ou illisible, la fenêtre garde la place de sa configuration. Intact : entièrement
	 * visible, rendue telle quelle. Screen_Gone : l'écran retenu n'existe plus, ramenée sur l'écran principal. Restored
	 * : l'écran est là mais la fenêtre en débordait, ramenée entièrement dessus.
	 * @ingroup NKWindow
	 */
	enum class NkPlaceVerdict : uint8 {
		NK_PlaceVerdict_None = 0,	 ///< rien de retenu, ou illisible : la fenetre garde la place de sa configuration
		NK_PlaceVerdict_Intact,		 ///< entierement visible sur les ecrans branches : rendue telle quelle
		NK_PlaceVerdict_Screen_Gone, ///< l'ecran retenu n'existe plus : ramenee sur l'ecran principal
		NK_PlaceVerdict_Restored	 ///< l'ecran est la mais la fenetre en debordait : ramenee entierement dessus
	};

	/**
	 * @fn NkPlaceVerdictName
	 * @brief Donne le nom d'un verdict, pour les journaux et les bancs.
	 * @param v Verdict.
	 * @return Le nom du verdict.
	 */
	const char *NkPlaceVerdictName(NkPlaceVerdict v) noexcept;

	/**
	 * @fn NkPlaceRestore
	 * @brief La garde, fonction pure : calcule la place à rendre, vu les écrans branchés.
	 * @param retained Place retenue.
	 * @param screens Écrans branchés.
	 * @param count Nombre d'écrans.
	 * @param returned Reçoit la place à poser, écran de destination compris.
	 * @return Le verdict ; NK_PlaceVerdict_None si retained est invalide ou s'il n'y a aucun écran.
	 * @note Pure, donc le banc lui donne une liste d'écrans simulée (deux, puis un seul).
	 */
	NkPlaceVerdict NkPlaceRestore(const NkPlaceWindow &retained, const NkPlaceScreen *screens, uint32 count,
								  NkPlaceWindow &returned) noexcept;

	/**
	 * @fn NkPlaceWrite
	 * @brief Écrit le texte d'une place (le contenu du fichier .place).
	 * @param place Place à écrire.
	 * @return Le texte de la place.
	 */
	NkString NkPlaceWrite(const NkPlaceWindow &place) noexcept;
	/**
	 * @fn NkPlaceRead
	 * @brief Relit une place depuis son texte.
	 * @param text Texte du fichier .place.
	 * @param place Reçoit la place lue.
	 * @return false sur un texte sans « fenetre= » lisible, d'une autre version, ou de taille nulle.
	 */
	bool NkPlaceRead(const char *text, NkPlaceWindow &place) noexcept;

	/**
	 * @fn NkPlaceMainWindow
	 * @brief Dit si la configuration décrit une fenêtre principale (voir l'en-tête : qui n'a pas de place).
	 * @param config Configuration de la fenêtre.
	 * @return true si la fenêtre est principale.
	 */
	bool NkPlaceMainWindow(const NkWindowConfig &config) noexcept;

	/**
	 * @fn NkPlaceAllowed
	 * @brief Dit si cette fenêtre lit et écrit sa place dans ce processus : principale, et ni banc, ni sonde, ni taille
	 * imposée, ni NK_PLACE=0.
	 * @param config Configuration de la fenêtre.
	 * @param reason Reçoit le motif d'un refus ; peut être nullptr.
	 * @return true si la place est autorisée.
	 */
	bool NkPlaceAllowed(const NkWindowConfig &config, const char **reason = nullptr) noexcept;

	/**
	 * @fn NkPlacePath
	 * @brief Donne le fichier de la place de cette fenêtre.
	 * @param config Configuration de la fenêtre.
	 * @return Le chemin, vide si aucun dossier de réglages n'est connu.
	 */
	NkString NkPlacePath(const NkWindowConfig &config) noexcept;

	/**
	 * @fn NkPlaceLoad
	 * @brief Lit la place retenue.
	 * @param config Configuration de la fenêtre.
	 * @param place Reçoit la place lue.
	 * @return false si aucune place n'est retenue ou si elle est illisible.
	 */
	bool NkPlaceLoad(const NkWindowConfig &config, NkPlaceWindow &place) noexcept;

	/**
	 * @fn NkPlaceSave
	 * @brief Écrit la place, en créant le dossier au besoin.
	 * @param config Configuration de la fenêtre.
	 * @param place Place à écrire.
	 * @return false si l'écriture a échoué ou si la mutation « sans-sauvegarde » est posée.
	 */
	bool NkPlaceSave(const NkWindowConfig &config, const NkPlaceWindow &place) noexcept;

	/**
	 * @fn NkPlaceMutation
	 * @brief Dit si NK_PLACE_MUTATION vaut name (contre-épreuves du banc : « sans-sauvegarde », « sans-ramener »).
	 * @param name Nom de la mutation.
	 * @return true si la mutation est posée.
	 */
	bool NkPlaceMutation(const char *name) noexcept;

	/**
	 * @fn NkPlaceLastVerdict
	 * @brief Donne le dernier verdict rendu à une ouverture de fenêtre dans ce processus (bancs, journal).
	 * @return Le dernier verdict.
	 */
	NkPlaceVerdict NkPlaceLastVerdict() noexcept;
	/**
	 * @fn NkPlaceRecordVerdict
	 * @brief Enregistre le verdict d'une ouverture, que NkPlaceLastVerdict rendra.
	 * @param v Verdict à enregistrer.
	 */
	void NkPlaceRecordVerdict(NkPlaceVerdict v) noexcept;

	/**
	 * @fn NkPlaceReturnGeneric
	 * @brief Voie générique (X11, macOS) : rend la place à la fenêtre par la seule interface publique de NkWindow ; à
	 * appeler à la fin de Create.
	 * @param window Fenêtre qui vient d'être créée.
	 * @param config Configuration de la fenêtre.
	 * @note Sans effet si la place n'est pas autorisée.
	 */
	void NkPlaceReturnGeneric(NkWindow &window, const NkWindowConfig &config) noexcept;
	/**
	 * @fn NkPlaceRetainGeneric
	 * @brief Voie générique (X11, macOS) : retient la place de la fenêtre par la seule interface publique de NkWindow ;
	 * à appeler au début de Close.
	 * @param window Fenêtre qui se ferme.
	 * @param config Configuration de la fenêtre.
	 * @note Sans effet si la place n'est pas autorisée. Une fenêtre fermée agrandie garde la taille normale de sa place
	 * précédente.
	 */
	void NkPlaceRetainGeneric(NkWindow &window, const NkWindowConfig &config) noexcept;

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKWINDOWPLACE_H__
