/**
 * @file NkXLibClipboard.h
 * @brief Le presse-papiers X11 (sélection CLIPBOARD), avec Xlib seule.
 * @details Un apprenant (Ubuntu 24.04, GNOME en session Wayland, NKCode 1.4.0) : « Ctrl+C et Ctrl+V ne
 *          marchent pas ». La cause, lue : hors de Windows, NkWindow::GetClipboardText/SetClipboardText
 *          (Core/NkWindowClipboard.cpp) n'etaient qu'une chaine INTERNE au processus. Copier dans NKCode
 *          et coller dans NKCode marchait ; copier ailleurs et coller dans NKCode, ou l'inverse, jamais.
 *          La 1.5.2 ne change rien a ce fichier : elle ne corrige pas le defaut.
 *
 *          Ce fichier parle le protocole des selections d'X11 (ICCCM 2.6) pour la selection CLIPBOARD,
 *          celle de Ctrl+C / Ctrl+V. Sous GNOME en session Wayland, NKCode (dorsal XLib, le defaut)
 *          tourne sous XWayland, qui relie CLIPBOARD au presse-papiers de Wayland : le meme code sert.
 *            - POSSEDER : XSetSelectionOwner ; puis repondre a chaque SelectionRequest (TARGETS,
 *              UTF8_STRING, STRING, TEXT) en ecrivant la propriete demandee chez le demandeur.
 *            - LIRE : XConvertSelection vers UTF8_STRING (repli STRING), attendre SelectionNotify
 *              (delai borne, `select` sur la connexion), lire la propriete.
 *          Limite ecrite : le transfert INCR (texte plus gros que la requete maximale du serveur, des
 *          Mo) n'est pas lu ; la lecture rend alors faux, comme avant le texte n'est pas colle.
 *          Aucune dependance hors de Xlib et de <sys/select.h> : un banc l'eprouve seul, sous Xvfb
 *          (Applications/NKCode/tools/banc_presse_papiers_x11.sh).
 * @ingroup NKWindow
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKWINDOW_NKXLIBCLIPBOARD_H__
#define __NKENTSEU_NKWINDOW_NKXLIBCLIPBOARD_H__
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <sys/select.h>
#include <sys/time.h>

namespace nkentseu {
	namespace xlibpp {

		// (22/10) LE « None » D'X11, SOUS UN NOM A NOUS. X.h le definit en macro (#define None 0L) ;
		// NKPlatform/NkX11Clean.h la RETIRE (#undef None : collision avec NkGuiInteract::None...). Inclus
		// par NkXLibWindow.h apres lui, ce fichier ne voyait plus None : son second #include <X11/Xlib.h>
		// ne redefinit rien (garde d'inclusion). La construction Linux de NKCode 1.5.3 s'arretait sur
		// 15 erreurs « use of undeclared identifier 'None' » (NKEditorKit, 3 fichiers). Le banc isole
		// (banc_presse_papiers_x11.sh) incluait Xlib seule : il ne pouvait pas le voir.
		// Atom et Window sont des unsigned long (XID) : la constante a leur type, valeur 0L comme None.
		/// @brief Valeur « aucun » d'un atome ou d'une fenêtre X, à la place de la macro None.
		constexpr unsigned long NkPpNone = 0L;

		/**
		 * @struct NkPpAtoms
		 * @brief Les atomes X11 du presse-papiers : CLIPBOARD, UTF8_STRING, TARGETS, TEXT, STRING, la propriété
		 * d'échange et INCR.
		 */
		struct NkPpAtoms {
				/// @brief Atomes du protocole, dans l'ordre de la description de la structure.
				::Atom clipboard = 0, utf8 = 0, targets = 0, text = 0, string = 0, property = 0, incr = 0;
		};

		/**
		 * @fn NkPpInit
		 * @brief Interne les atomes du presse-papiers auprès du serveur X.
		 * @param d La connexion au serveur X.
		 * @param a Reçoit les atomes.
		 */
		inline void NkPpInit(::Display *d, NkPpAtoms &a) {
			a.clipboard = XInternAtom(d, "CLIPBOARD", False);
			a.utf8 = XInternAtom(d, "UTF8_STRING", False);
			a.targets = XInternAtom(d, "TARGETS", False);
			a.text = XInternAtom(d, "TEXT", False);
			a.string = XA_STRING;
			a.property = XInternAtom(d, "NK_PRESSE_PAPIERS", False);
			a.incr = XInternAtom(d, "INCR", False);
		}

		/**
		 * @fn NkPpTake
		 * @brief Devenir le proprietaire de CLIPBOARD. Rend vrai si le serveur l'a bien donne.
		 * @param d La connexion au serveur X.
		 * @param w La fenêtre qui devient propriétaire.
		 * @param a Les atomes du presse-papiers.
		 * @return Vrai si le serveur a bien donné la propriété à `w`, faux sinon.
		 */
		inline bool NkPpTake(::Display *d, ::Window w, const NkPpAtoms &a) {
			XSetSelectionOwner(d, a.clipboard, w, CurrentTime);
			XFlush(d);
			return XGetSelectionOwner(d, a.clipboard) == w;
		}

		/**
		 * @fn NkPpReply
		 * @brief Repondre a une demande (on POSSEDE la selection) avec le texte UTF-8 [text, text+n).
		 * Rend vrai si la demande visait CLIPBOARD (traitee, acceptee ou refusee).
		 * @param d La connexion au serveur X.
		 * @param req La demande de sélection reçue.
		 * @param a Les atomes du presse-papiers.
		 * @param text Le texte UTF-8 à servir.
		 * @param n Le nombre d'octets de `text`.
		 * @return Vrai si la demande visait CLIPBOARD (traitée, acceptée ou refusée), faux sinon.
		 */
		inline bool NkPpReply(::Display *d, const XSelectionRequestEvent &req, const NkPpAtoms &a, const char *text,
							  unsigned long n) {
			if (req.selection != a.clipboard)
				return false;
			XSelectionEvent rep = {};
			rep.type = SelectionNotify;
			rep.display = req.display;
			rep.requestor = req.requestor;
			rep.selection = req.selection;
			rep.target = req.target;
			rep.time = req.time;
			// un demandeur d'avant l'ICCCM met None : on ecrit alors dans la propriete du nom de la cible
			const ::Atom prop = req.property != NkPpNone ? req.property : req.target;
			rep.property = NkPpNone; // refus, sauf si une cible connue est servie
			if (req.target == a.targets) {
				const ::Atom targets[4] = {a.targets, a.utf8, a.string, a.text};
				XChangeProperty(d, req.requestor, prop, XA_ATOM, 32, PropModeReplace,
								reinterpret_cast<const unsigned char *>(targets), 4);
				rep.property = prop;
			} else if (req.target == a.utf8 || req.target == a.text || req.target == a.string) {
				// STRING est du Latin-1 au sens strict ; les applications actuelles lisent UTF8_STRING.
				// Pour STRING on donne les memes octets (ce que font GLFW et SDL).
				XChangeProperty(d, req.requestor, prop, req.target == a.text ? a.utf8 : req.target, 8, PropModeReplace,
								reinterpret_cast<const unsigned char *>(text), static_cast<int>(n));
				rep.property = prop;
			}
			XSendEvent(d, req.requestor, False, NoEventMask, reinterpret_cast<XEvent *>(&rep));
			XFlush(d);
			return true;
		}

		/**
		 * @fn NkPpWait
		 * @brief Attendre (au plus `delayMs`) l'evenement SelectionNotify de CLIPBOARD destine a `w`.
		 * @param d La connexion au serveur X.
		 * @param w La fenêtre destinataire de l'événement.
		 * @param a Les atomes du presse-papiers.
		 * @param delayMs Le délai maximal, en millisecondes.
		 * @param output Reçoit l'événement SelectionNotify.
		 * @return Vrai si l'événement est arrivé dans le délai, faux sinon.
		 */
		inline bool NkPpWait(::Display *d, ::Window w, const NkPpAtoms &a, int delayMs, XSelectionEvent &output) {
			const int fd = ConnectionNumber(d);
			int rest = delayMs;
			for (;;) {
				XEvent ev;
				while (XCheckTypedWindowEvent(d, w, SelectionNotify, &ev)) {
					if (ev.xselection.selection == a.clipboard) {
						output = ev.xselection;
						return true;
					}
					// une autre selection (le glisser-deposer : XdndSelection) : on la laisse a la boucle
					XPutBackEvent(d, &ev);
					break;
				}
				if (rest <= 0)
					return false;
				fd_set fds;
				FD_ZERO(&fds);
				FD_SET(fd, &fds);
				timeval tv;
				const int step = rest < 20 ? rest : 20;
				tv.tv_sec = 0;
				tv.tv_usec = step * 1000;
				select(fd + 1, &fds, nullptr, nullptr, &tv);
				XFlush(d);
				rest -= step;
			}
		}

		/**
		 * @fn NkPpRead
		 * @brief Lire CLIPBOARD (d'une AUTRE application : si `w` la possede, l'appelant rend son propre
		 * texte). Le contenu est rendu a `receive(ctx, bytes, n)` UNE fois. Rend faux si personne
		 * ne possede la selection, si le proprietaire refuse, ne repond pas dans le delai, ou passe
		 * par INCR (non pris en charge, voir l'en-tete).
		 * @param d La connexion au serveur X.
		 * @param w La fenêtre qui reçoit la réponse.
		 * @param a Les atomes du presse-papiers.
		 * @param delayMs Le délai maximal d'attente de la réponse, en millisecondes.
		 * @param receive Reçoit le contenu : `ctx`, les octets, leur nombre.
		 * @param ctx Pointeur transmis tel quel à `receive`.
		 * @return Vrai si le contenu a été rendu à `receive`, faux dans les cas de refus décrits ci-dessus.
		 */
		inline bool NkPpRead(::Display *d, ::Window w, const NkPpAtoms &a, int delayMs,
							 void (*receive)(void *ctx, const unsigned char *bytes, unsigned long n), void *ctx) {
			if (XGetSelectionOwner(d, a.clipboard) == NkPpNone)
				return false;
			const ::Atom targets[2] = {a.utf8, a.string};
			for (int k = 0; k < 2; ++k) {
				XDeleteProperty(d, w, a.property);
				XConvertSelection(d, a.clipboard, targets[k], a.property, w, CurrentTime);
				XFlush(d);
				XSelectionEvent rep;
				if (!NkPpWait(d, w, a, delayMs, rep))
					return false;
				if (rep.property == NkPpNone)
					continue; // cible refusee : la suivante
				::Atom type = NkPpNone;
				int format = 0;
				unsigned long nb = 0, after = 0;
				unsigned char *data = nullptr;
				// longueur en mots de 32 bits : jusqu'a 64 Mo, la limite d'une propriete lue d'un coup
				if (XGetWindowProperty(d, w, a.property, 0, 0x1000000L, True, AnyPropertyType, &type, &format, &nb,
									   &after, &data) != Success)
					return false;
				const bool incr = type == a.incr;
				if (!incr && data && format == 8)
					receive(ctx, data, nb);
				if (data)
					XFree(data);
				return !incr && format == 8;
			}
			return false;
		}

	} // namespace xlibpp
} // namespace nkentseu

#endif // __NKENTSEU_NKWINDOW_NKXLIBCLIPBOARD_H__
