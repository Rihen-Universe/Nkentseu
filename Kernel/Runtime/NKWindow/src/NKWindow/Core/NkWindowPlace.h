// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkWindowPlace.h — LA PLACE RETENUE D'UNE FENETRE (21/12/2026, fenetres-place-1)
//
// POURQUOI (Rodolf, 20/12 05:11) : « pourquoi quand vscode [est] ferme sur l'autre ecran, si je l'ouvre il s'ouvre sur
// l'autre ecran, pareil que l'explorateur et plusieurs autres applications, mais c'est pas le cas pour nos
// applications ? », puis « retienne la position et la taille, maximiser ou non etc. ». NKWindow ne retenait rien :
// chaque ouverture recentrait la fenetre sur l'ecran principal (GetWindowPlacement ne servait qu'au plein ecran).
//
// CE QUI EST RETENU, par application et par fenetre principale : l'ecran (son nom systeme et son rectangle), la
// position et la taille NORMALES (celles d'avant l'agrandissement), l'etat agrandi.
//
// OU : <reglages de l'utilisateur>/<application>/fenetre_<cle>.place. C'est le dossier ou nos applications rangent
//   deja leurs reglages : NkDirectory::GetAppDataDirectory (%APPDATA% sous Windows, ~/.config ailleurs), puis le nom
//   de l'application (Unkeny y a %APPDATA%/UnkenyEditor/, le lanceur du kit %APPDATA%/<application>/
//   recents_lanceur.cfg). Jamais dans Documents. <cle> : le `name` de la configuration (deux fenetres principales
//   d'une meme application ont donc deux places si elles ont deux noms).
//
// ⚠️ AUCUN CHAMP NEUF DANS NkWindowConfig NI DANS NkWindowData : leurs en-tetes sont lus par tout le depot, et un champ
//    de plus aurait fait reconstruire chaque application pour une donnee que le dorsal sait garder seul. L'agrandi en
//    attente d'une fenetre nee cachee vit dans une propriete Win32 de la fenetre, comme la place d'avant le plein ecran
//    (NkWin32Window.cpp). Une application qui ne veut pas de place pose NK_PLACE=0 ; une fenetre fixe n'en a pas.
//
// QUAND : enregistree par Close (donc aussi par le destructeur), rendue par Create avant la premiere apparition.
//
// LA GARDE : une place entierement visible sur les ecrans branches est rendue telle quelle. Sinon : si l'ecran retenu
//   n'existe plus, la fenetre revient sur l'ECRAN PRINCIPAL (Rodolf, 28/09 : « quand plusieurs ne sont pas branches, la
//   mettre sur l'ecran principal ») ; s'il existe mais que la fenetre en debordait, elle y est ramenee ENTIEREMENT,
//   bornee a sa zone de travail (sans la barre des taches). `NkPlaceRamener` est une fonction PURE : le banc lui donne
//   une liste d'ecrans simulee (deux, puis un seul).
//
// QUI N'EN A PAS :
//   - une fenetre qui n'est pas principale : externe, enfant, outil, modale, plein ecran, sans activation, transparente,
//     toujours devant, traversee par la souris, ou non redimensionnable (les ecrans de demarrage, les outils fixes) ;
//   - une application qui impose sa taille : `--taille=` sur sa ligne de commande ;
//   - un banc ou une sonde : NK_FENETRE_CACHEE, NK_SONDE, NK_FENETRE_TAILLE. Ils ne lisent ni n'ecrivent la place de
//     l'utilisateur. NK_PLACE_DOSSIER=<dossier> : un banc lit et ecrit SA place dans ce dossier, jamais ailleurs ;
//   - tout le monde si NK_PLACE=0.
//
// CONTRE-EPREUVES (NK_PLACE_MUTATION) : `sans-sauvegarde` (Close n'ecrit rien), `sans-ramener` (la place retenue est
//   rendue telle quelle, meme hors des ecrans).
//
// PAR SYSTEME : Win32 la tient dans son dorsal (GetWindowPlacement, la zone de travail de chaque ecran, l'agrandi
//   rendu a la premiere apparition). X11 et macOS passent par `NkPlaceRendreGenerique` / `NkPlaceRetenirGenerique`,
//   ecrites avec l'interface publique de NkWindow seule (EnumerateMonitors, GetPosition, SetSize...) : la taille y est
//   celle de la zone client, et une fenetre fermee agrandie garde la taille normale de sa place precedente. Wayland
//   n'en a pas : le compositeur place les fenetres, un client ne le peut pas.
// =============================================================================

#include "NKWindow/Core/NkWindowConfig.h"
#include "NKContainers/String/NkString.h"

namespace nkentseu {

	class NkWindow;

	/// Un ecran tel que la place le voit : son nom systeme, son rectangle, sa zone de travail (sans la barre des
	/// taches ; nulle = le rectangle entier), principal ou non. Coordonnees du bureau virtuel.
	struct NkPlaceEcran {
			char nom[64] = {};
			int32 x = 0, y = 0, largeur = 0, hauteur = 0;
			int32 tx = 0, ty = 0, tlargeur = 0, thauteur = 0;
			bool principal = false;
	};

	/// La place d'une fenetre : son rectangle normal (Win32 : exterieur, cadre compris ; ailleurs : position
	/// exterieure, taille client), l'ecran qui le portait et son rectangle a l'enregistrement, l'etat agrandi.
	struct NkPlaceFenetre {
			bool valide = false;
			char ecran[64] = {};
			int32 ex = 0, ey = 0, elargeur = 0, ehauteur = 0;
			int32 x = 0, y = 0, largeur = 0, hauteur = 0;
			bool agrandie = false;
	};

	enum class NkPlaceVerdict : uint8 {
		NK_PLACE_AUCUNE = 0,	///< rien de retenu, ou illisible : la fenetre garde la place de sa configuration
		NK_PLACE_INTACTE,		///< entierement visible sur les ecrans branches : rendue telle quelle
		NK_PLACE_ECRAN_DISPARU, ///< l'ecran retenu n'existe plus : ramenee sur l'ecran principal
		NK_PLACE_RAMENEE		///< l'ecran est la mais la fenetre en debordait : ramenee entierement dessus
	};

	/// Le nom d'un verdict, pour les journaux et les bancs.
	const char *NkPlaceNomVerdict(NkPlaceVerdict v) noexcept;

	/// LA GARDE, PURE : la place a rendre, vu les ecrans branches. `rendue` recoit la place a poser (l'ecran de
	/// destination compris) ; NK_PLACE_AUCUNE si `retenue` est invalide ou s'il n'y a aucun ecran.
	NkPlaceVerdict NkPlaceRamener(const NkPlaceFenetre &retenue, const NkPlaceEcran *ecrans, uint32 nombre,
								  NkPlaceFenetre &rendue) noexcept;

	/// Le texte d'une place (le fichier .place) et sa relecture. `NkPlaceLire` rend faux sur un texte sans
	/// `fenetre=` lisible, d'une autre version, ou de taille nulle.
	NkString NkPlaceEcrire(const NkPlaceFenetre &place) noexcept;
	bool NkPlaceLire(const char *texte, NkPlaceFenetre &place) noexcept;

	/// Vrai si `config` decrit une fenetre principale (voir l'en-tete : qui n'en a pas).
	bool NkPlaceFenetrePrincipale(const NkWindowConfig &config) noexcept;

	/// Vrai si cette fenetre lit et ecrit sa place dans ce processus : principale, et ni banc, ni sonde, ni taille
	/// imposee, ni NK_PLACE=0. `raison` (facultatif) recoit le motif d'un refus.
	bool NkPlaceAutorisee(const NkWindowConfig &config, const char **raison = nullptr) noexcept;

	/// Le fichier de la place de cette fenetre (vide si aucun dossier de reglages n'est connu).
	NkString NkPlaceChemin(const NkWindowConfig &config) noexcept;

	/// Lit la place retenue (faux : aucune, ou illisible).
	bool NkPlaceCharger(const NkWindowConfig &config, NkPlaceFenetre &place) noexcept;

	/// Ecrit la place (cree le dossier). Faux si l'ecriture a echoue ou si la mutation `sans-sauvegarde` est posee.
	bool NkPlaceEnregistrer(const NkWindowConfig &config, const NkPlaceFenetre &place) noexcept;

	/// Vrai si NK_PLACE_MUTATION vaut `nom` (contre-epreuves du banc).
	bool NkPlaceMutation(const char *nom) noexcept;

	/// Le dernier verdict rendu a une ouverture de fenetre dans ce processus (bancs, journal).
	NkPlaceVerdict NkPlaceDernierVerdict() noexcept;
	void NkPlaceNoterVerdict(NkPlaceVerdict v) noexcept;

	/// LA VOIE GENERIQUE (X11, macOS), par l'interface publique de NkWindow seule. `Rendre` a la fin de Create,
	/// `Retenir` au debut de Close. Sans effet si la place n'est pas autorisee.
	void NkPlaceRendreGenerique(NkWindow &fenetre, const NkWindowConfig &config) noexcept;
	void NkPlaceRetenirGenerique(NkWindow &fenetre, const NkWindowConfig &config) noexcept;

} // namespace nkentseu
