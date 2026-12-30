/**
 * @file NkWindowAudit.h
 * @brief Audit des réglages de fenêtre : un réglage demandé mais non tenu par le dorsal sort au journal en refus nommé,
 *        jamais en silence.
 * @details CE QUI NE PEUT PAS AGIR DOIT LE DIRE.
 *
 *          `NkWindowConfig` promet vingt-cinq réglages. Aucun dorsal ne les tient tous
 *          et c'est normal : un téléphone n'a pas de barre de titre, `xdg-shell` n'a pas
 *          de « toujours au-dessus ». Ce qui n'est PAS normal, c'est qu'un réglage non
 *          tenu s'accepte en SILENCE : l'utilisateur pose `resizable = false`, voit sa
 *          fenêtre se redimensionner quand même, et cherche l'erreur chez lui. Une
 *          propriété qui s'accepte sans agir est pire qu'une propriété absente
 *          l'absence se voit à la compilation, le silence se paie en heures perdues.
 *
 *          Chaque dorsal appelle donc `NkWindowAuditConfig` dans son `Create`, en
 *          déclarant ce qu'il TIENT et ce qui est SANS OBJET chez lui. Tout le reste,
 *          s'il a été demandé, sort au journal sous forme de REFUS NOMMÉ.
 *
 *          ⚠️ RÈGLE DU REFUS : il ne se déclenche QUE si la valeur demandée diffère du
 *             défaut. Une application qui ne touche à rien ne doit pas voir une page
 *             d'avertissements au démarrage ; le journal ne parle que de ce qui a été
 *             *demandé* et ne sera pas *livré*. Et il ne parle QU'UNE FOIS par propriété
 *             et par processus : dix fenêtres identiques ne font pas dix lignes.
 *
 *          La table de vérité complète (propriété × dorsal) vit dans
 *          `wiki/Runtime/NKWindow/Proprietes-par-dorsal.md`.
 * @ingroup NKWindow
 * @note Explication détaillée : Docs/reference/fr/NKWindow/NkWindowAudit.md.
 * @note Exemple compilé : Docs/exemples/Runtime/NKWindow/surface_et_reglages.cpp.
 * @note Le refus ne se déclenche que si la valeur demandée diffère du défaut, et une seule fois par propriété et par
 *       processus.
 * @note La table de vérité (propriété par dorsal) vit dans wiki/Runtime/NKWindow/Proprietes-par-dorsal.md.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKWINDOWAUDIT_H__
#define __NKENTSEU_NKWINDOW_NKWINDOWAUDIT_H__

#include "NkTypes.h"

namespace nkentseu {

	struct NkWindowConfig;

	// -------------------------------------------------------------------------
	// NkWindowProp : les réglages auditables. L'ordre fixe le numéro de bit :
	// ne PAS réordonner, seulement ajouter avant `Count`.
	// -------------------------------------------------------------------------
	/**
	 * @enum NkWindowProp
	 * @brief Réglages auditables d'une fenêtre ; l'ordre fixe le numéro de bit.
	 * @note Ne pas réordonner : ajouter seulement avant NK_WindowProp_Count.
	 * @ingroup NKWindow
	 */
	enum class NkWindowProp : uint32 {
		NK_WindowProp_Resizable = 0, ///< Redimensionnable.
		NK_WindowProp_Movable, ///< Déplaçable.
		NK_WindowProp_Closable, ///< Fermable.
		NK_WindowProp_Minimizable, ///< Réductible.
		NK_WindowProp_Maximizable, ///< Agrandissable.
		NK_WindowProp_Can_Fullscreen, ///< Plein écran permis.
		NK_WindowProp_Fullscreen, ///< En plein écran.
		NK_WindowProp_Modal, ///< Modale.
		NK_WindowProp_Centered, ///< Centrée.
		NK_WindowProp_Drop_Enabled, ///< Dépôt de fichiers accepté.
		NK_WindowProp_Frame, ///< Cadre du système.
		NK_WindowProp_Has_Shadow, ///< Ombre.
		NK_WindowProp_Transparent, ///< Transparente.
		NK_WindowProp_Visible, ///< Visible.
		NK_WindowProp_Bg_Color, ///< Couleur de fond.
		NK_WindowProp_Always_On_Top, ///< Toujours au-dessus.
		NK_WindowProp_Click_Through, ///< Traversée par les clics.
		NK_WindowProp_Opacity, ///< Opacité.
		NK_WindowProp_No_Activate, ///< Ne prend pas le focus.
		NK_WindowProp_Min_Size, ///< Taille minimale.
		NK_WindowProp_Max_Size, ///< Taille maximale.
		NK_WindowProp_Screen_Orientation, ///< Orientation de l'écran.
		NK_WindowProp_Respect_Safe_Area, ///< Respect de la zone sûre.
		NK_WindowProp_Hide_System_UI, ///< Interface du système masquée.
		NK_WindowProp_Lock_Orientation, ///< Orientation verrouillée.
		NK_WindowProp_Count ///< Nombre de propriétés ; ce n'en est pas une.
	};

	/**
	 * @fn NkWindowPropBit
	 * @brief Donne le masque d'un bit pour une propriété.
	 * @param p Propriété.
	 * @return Le masque 1 << numéro de la propriété.
	 * @note La macro NK_WPROP(x) l'écrit à partir du nom de l'énumérateur, à composer par | :
	 * NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Frame).
	 */
	inline constexpr uint64 NkWindowPropBit(NkWindowProp p) {
		return 1ull << static_cast<uint32>(p);
	}

/**
 * @brief Masque d'une propriété, à composer par | : NK_WPROP(NK_WindowProp_Resizable) | NK_WPROP(NK_WindowProp_Frame).
 * @param x Nom complet de l'énumérateur de NkWindowProp (la macro ajoute le préfixe NkWindowProp::).
 */
#define NK_WPROP(x) (::nkentseu::NkWindowPropBit(::nkentseu::NkWindowProp::x))

	/**
	 * @fn NkWindowPropName
	 * @brief Donne le nom lisible de la propriété, tel qu'il apparaît dans NkWindowConfig.
	 * @param p Propriété.
	 * @return Le nom de la propriété.
	 */
	const char *NkWindowPropName(NkWindowProp p);

	// -------------------------------------------------------------------------
	// NkWindowAuditConfig
	//
	// À appeler UNE FOIS par `NkWindow::Create`, une fois la fenêtre native
	// obtenue (ou juste avant de rendre `false`).
	//
	// @param config      la configuration telle que l'appelant l'a écrite
	// @param plateforme  le nom du dorsal, tel qu'il doit apparaître au journal
	//                    (« Win32 », « Wayland », « Android »…)
	// @param tenues      masque des propriétés que ce dorsal HONORE vraiment.
	//                    Écrire ici une propriété qu'on ne tient pas, c'est
	//                    remettre le silence en place par la porte de service.
	// @param withoutObject   masque des propriétés qui n'ont pas de sens sur cette
	//                    plateforme. Elles sont dites aussi, mais avec leurs
	//                    mots à elles : « sans objet » n'est pas « pas encore
	//                    fait », et l'appelant n'a pas la même décision à
	//                    prendre dans les deux cas.
	// -------------------------------------------------------------------------
	/**
	 * @fn NkWindowAuditConfig
	 * @brief Audite la configuration : toute propriété demandée que le dorsal ne tient pas sort au journal en refus
	 * nommé.
	 * @param config Configuration telle que l'appelant l'a écrite.
	 * @param platform Nom du dorsal, tel qu'il doit apparaître au journal (« Win32 », « Wayland », « Android »).
	 * @param held Masque des propriétés que ce dorsal honore vraiment ; y écrire une propriété non tenue remet le
	 * silence en place.
	 * @param withoutObject Masque des propriétés sans objet sur cette plateforme ; elles sont dites aussi, avec leurs
	 * mots, car « sans objet » n'est pas « pas encore fait ».
	 * @note À appeler une fois par NkWindow::Create, une fois la fenêtre native obtenue (ou juste avant de rendre
	 * false).
	 */
	void NkWindowAuditConfig(const NkWindowConfig &config, const char *platform, uint64 held, uint64 withoutObject = 0);

	// -------------------------------------------------------------------------
	// NkWindowRefuseOnce
	//
	// Refus ponctuel, hors audit de création : un SETTER qui ne peut rien faire
	// (`SetScreenOrientation` sur un bureau, `SetAlwaysOnTop` sous Wayland). Il
	// parle une fois par propriété et par processus, comme l'audit.
	// -------------------------------------------------------------------------
	// -------------------------------------------------------------------------
	// NkWindowAuditCurrentBackend
	//
	// L'audit du dorsal REELLEMENT compile, masques compris. Appele une fois par
	// fenetre depuis `NkWESystem::RegisterWindow` : le seul point que les douze
	// `NkWindow::Create` traversent tous. Les masques vivent dans
	// NkWindowAudit.cpp : un seul endroit dit ce que chaque dorsal tient.
	// -------------------------------------------------------------------------
	/**
	 * @fn NkWindowAuditCurrentBackend
	 * @brief Audite la configuration pour le dorsal réellement compilé, masques compris.
	 * @param config Configuration de la fenêtre.
	 * @note Appelée une fois par fenêtre depuis NkWESystem::RegisterWindow ; les masques vivent dans NkWindowAudit.cpp,
	 * seul endroit qui dit ce que chaque dorsal tient.
	 */
	void NkWindowAuditCurrentBackend(const NkWindowConfig &config);

	/**
	 * @fn NkWindowRefuseOnce
	 * @brief Refus ponctuel, hors audit de création : un setter qui ne peut rien faire (SetScreenOrientation sur un
	 * bureau, SetAlwaysOnTop sous Wayland).
	 * @param p Propriété refusée.
	 * @param platform Nom du dorsal.
	 * @param reason Raison du refus, écrite au journal.
	 * @note Parle une fois par propriété et par processus, comme l'audit.
	 */
	void NkWindowRefuseOnce(NkWindowProp p, const char *platform, const char *reason);

	// ── LE REFUS NOMME DES METHODES, a cote de celui des PROPRIETES ─────────
	// Une propriete se declare a la construction ; une METHODE s'appelle a tout
	// moment. Le refus ne peut donc pas passer par l'audit de config -- il n'y a
	// pas de config a auditer quand on appelle `SetCursor` au milieu d'une image.
	//
	// POURQUOI IL EXISTE (utilisateur reel, 26/09) : « les methodes pour curseur
	// dans NKWindow ne fonctionnent pas ». Elles ne fonctionnaient pas sur SON
	// dorsal, en silence -- `SetCursor` n'est implemente que sur Win32,
	// `CaptureMouse` est vide sur XLib et XCB, et Wayland range deux booleens que
	// personne ne lit. Il a cherche l'erreur chez lui.
	//
	// ⚠️ UNE FOIS PAR METHODE ET PAR PROCESSUS. Ces methodes s'appellent souvent
	//    a chaque image : un message par appel noierait le journal et se ferait
	//    couper par le premier lecteur presse.
	// ⚠️ ET SEULEMENT SI ON A APPELE. Une application qui ne touche pas au
	//    curseur ne doit voir aucun avertissement -- meme regle que les
	//    proprietes : le journal ne parle que de ce qui a ete DEMANDE.
	/**
	 * @fn NkWindowRefuseMethod
	 * @brief Refus nommé d'une méthode non tenue par le dorsal (par exemple SetCursor hors Win32, CaptureMouse sous
	 * XLib et XCB).
	 * @param method Nom de la méthode refusée.
	 * @param platform Nom du dorsal.
	 * @param reason Raison du refus, écrite au journal.
	 * @note Une fois par méthode et par processus, et seulement si la méthode a été appelée : une application qui n'y
	 * touche pas ne voit aucun avertissement.
	 */
	void NkWindowRefuseMethod(const char *method, const char *platform, const char *reason);

	/**
	 * @fn NkWindowAuditReset
	 * @brief Remet à zéro les compteurs « déjà dit » de l'audit.
	 * @note Réservé aux bancs : une sonde qui mesure plusieurs configurations dans un seul processus doit pouvoir
	 * réentendre les refus de la suivante.
	 */
	void NkWindowAuditReset();

} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKWINDOWAUDIT_H__
