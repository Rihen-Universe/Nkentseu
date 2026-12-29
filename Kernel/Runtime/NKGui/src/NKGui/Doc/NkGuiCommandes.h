// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUICOMMANDES_H__
#define __NKENTSEU_NKGUI_NKGUICOMMANDES_H__
// -----------------------------------------------------------------------------
// @File    NkGuiCommandes.h
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------

/**
 * @file NkGuiCommandes.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les commandes : le document est la source du libellé et du raccourci de chaque commande.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-catalogue-commandes.md
 * @ingroup NKGui
 */

#include "NKContainers/String/NkString.h"
#include "NKGui/Doc/NkGuiCoquille.h"

namespace nkentseu {
	namespace nkgui {

		/**
		 * @struct NkGuiNamedCommand
		 * @brief Une commande telle que le DOCUMENT la décrit, prête à être enregistrée.
		 */
		struct NkGuiNamedCommand {
				NkString id;	   ///< l'identifiant du widget dans le document
				NkString label;	   ///< le texte affiché, `@t:` déjà résolu
				NkString shortcut; ///< vide si aucun, ou si le comparateur ne peut le lire
				NkActionFn fn = nullptr;
				void *user = nullptr;
		};

		/**
		 * @fn NkGuiShortcutCanFire
		 * @brief Ce que le comparateur de la coquille sait reconnaître : `Ctrl+X` ou
		 * `Ctrl+Shift+X`, X d'UN caractère. Tout le reste s'affiche et ne part pas.
		 *
		 * ⚠️ ELLE LIT LA FORME **APRÈS** NORMALISATION : appelée sur « Ctrl+Maj+G »
		 *    elle répondrait faux, ce qui est juste — c'est bien ce que le
		 *    comparateur ferait.
		 * @param s Le raccourci, déjà normalisé (NkGuiNormalizedShortcut).
		 * @return Vrai pour `Ctrl+X` ou `Ctrl+Shift+X`, X d'un seul caractère ; faux sinon, et pour nul ou vide.
		 */
		inline bool NkGuiShortcutCanFire(const char *s) noexcept {
			if (!s || !s[0])
				return false;
			const char *p = s;
			auto swallowed = [&p](const char *word) -> bool {
				const char *q = p;
				while (*word && *q == *word) {
					++q;
					++word;
				}
				if (*word)
					return false;
				p = q;
				return true;
			};
			if (!swallowed("Ctrl+"))
				return false;
			(void)swallowed("Shift+");
			// Il doit rester EXACTEMENT un caractère, et ce doit être une lettre :
			// `NkKeyToString` ne rend `NK_X` d'un seul caractère que pour celles-là.
			if (!p[0] || p[1])
				return false;
			return (p[0] >= 'A' && p[0] <= 'Z') || (p[0] >= 'a' && p[0] <= 'z');
		}

		/**
		 * @fn NkGuiNormalizedShortcut
		 * @brief « Maj » → « Shift », en un seul site. Rend la chaîne telle quelle si elle
		 * n'en contient pas.
		 * @param s Le raccourci tel qu'écrit dans le document.
		 * @return Une copie où « Maj » devient « Shift ».
		 */
		inline NkString NkGuiNormalizedShortcut(const NkString &s) noexcept {
			const char *d = s.Data();
			if (!d)
				return NkString();
			NkString out;
			for (const char *p = d; *p;) {
				if (p[0] == 'M' && p[1] == 'a' && p[2] == 'j' && p[3] == '+') {
					out.Append(NkString("Shift+"));
					p += 4;
					continue;
				}
				const char c[2] = {*p, '\0'};
				out.Append(NkString(c));
				++p;
			}
			return out;
		}

		/**
		 * @struct NkGuiCommandsReport
		 * @brief Ce que l'énumération a vu — pour qu'un banc puisse juger, et pour qu'un
		 * rejet ne soit jamais silencieux.
		 */
		struct NkGuiCommandsReport {
				uint32 views = 0u;			   ///< widgets porteurs d'un identifiant servi
				uint32 kept = 0u;			   ///< commandes produites
				uint32 greyed = 0u;			   ///< `enabled = false` — rien à lancer
				uint32 unserved = 0u;		   ///< aucun nom dans la table d'actions
				uint32 boundShortcuts = 0u;	   ///< raccourcis réellement posés
				uint32 rejectedShortcuts = 0u; ///< écrits mais illisibles par le comparateur
				uint32 unboundShortcuts = 0u;  ///< `lierRaccourci = false` — une autre porte
				NkString firstRejected;		   ///< pour le NOMMER, pas seulement le compter
		};

		namespace detail {

			inline void NkGuiWalkCommands(const NkArchive &block, const NkNamedAction *actions, uint32 nActions,
										  NkGuiNamedCommand *out, uint32 max, uint32 &n,
										  NkGuiCommandsReport &rap) noexcept {
				const NkArchiveNode *body = NkGMountBody(block);
				if (!body)
					return;
				for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
					if (!body->array[i].IsObject() || !body->array[i].object)
						continue;
					const NkArchive &w = *body->array[i].object;
					const NkStringView type = NkGuiArchive::TypeOf(w);
					// Récursif : une entrée vit dans un menu, un bouton dans une boîte.
					NkGuiWalkCommands(w, actions, nActions, out, max, n, rap);
					const bool isEntry = NkGWordEqual(type, "MenuItem");
					if (!isEntry)
						continue;
					const NkString id(NkGuiArchive::IdOf(w));
					if (id.Size() == 0u)
						continue;
					++rap.views;
					// ⚠️ UNE ENTRÉE GRISÉE NE DEVIENT PAS UNE COMMANDE. Elle
					//    s'affiche (§5bis.1 : ça existe, pas encore ici), mais une
					//    commande dans la palette est une promesse d'exécution.
					bool active = true;
					(void)w.GetBool(NkStringView("enabled"), active);
					if (!active) {
						++rap.greyed;
						continue;
					}
					const NkNamedAction *act = nullptr;
					for (uint32 a = 0; a < nActions; ++a)
						if (actions[a].name && id.Compare(NkString(actions[a].name)) == 0) {
							act = &actions[a];
							break;
						}
					if (!act || !act->fn) {
						++rap.unserved;
						continue;
					}
					if (n >= max)
						continue;
					NkGuiNamedCommand &c = out[n];
					c.id = id;
					c.label = NkGLabel(w, id);
					c.fn = act->fn;
					c.user = act->user;
					NkString raw;
					(void)w.GetString(NkStringView("shortcut"), raw);
					bool bind = true;
					(void)w.GetBool(NkStringView("lierRaccourci"), bind);
					if (raw.Size() == 0u) {
						// rien d'écrit : rien à lier, et rien à signaler
					} else if (!bind) {
						++rap.unboundShortcuts;
					} else {
						const NkString norm = NkGuiNormalizedShortcut(raw);
						if (NkGuiShortcutCanFire(norm.CStr())) {
							c.shortcut = norm;
							++rap.boundShortcuts;
						} else {
							++rap.rejectedShortcuts;
							if (rap.firstRejected.Size() == 0u) {
								rap.firstRejected = id;
								rap.firstRejected.Append(NkString(" ("));
								rap.firstRejected.Append(raw);
								rap.firstRejected.Append(NkString(")"));
							}
						}
					}
					++n;
					++rap.kept;
				}
			}

		} // namespace detail

		/**
		 * @fn NkGuiEnumerateCommands
		 * @brief Énumère les commandes que le DOCUMENT décrit : une par entrée de menu
		 * active dont l'identifiant est servi par la table d'actions.
		 *
		 * Rend le nombre écrit dans `out` (au plus `max`). `rap` dit ce qui a été
		 * écarté et pourquoi — un écart sans motif serait un repli muet.
		 *
		 * ⚠️ ELLE NE TOUCHE À AUCUNE COQUILLE. NKGui est SOUS NKEditorKit dans le
		 *    graphe : c'est l'appelant qui transforme chaque ligne en commande de
		 *    son hôte. La partie difficile (parcours, `@t:`, normalisation,
		 *    filtres) est ici ; il reste cinq lignes à l'application.
		 * @param doc Le document .nkgui lu.
		 * @param actions La table d'actions nommées de l'application.
		 * @param nActions Le nombre d'actions de la table ; 0 : rien n'est énuméré.
		 * @param out Reçoit les commandes, une par entrée de menu retenue.
		 * @param max Capacité de `out` ; 0 : rien n'est énuméré.
		 * @param rap Le rapport, remis à zéro puis complété de ce qui a été écarté et pourquoi.
		 * @return Le nombre de commandes écrites dans `out`, au plus `max`.
		 */
		inline uint32 NkGuiEnumerateCommands(const NkArchive &doc, const NkNamedAction *actions, uint32 nActions,
											 NkGuiNamedCommand *out, uint32 max, NkGuiCommandsReport &rap) noexcept {
			rap = NkGuiCommandsReport();
			uint32 n = 0u;
			if (!out || max == 0u || !actions || nActions == 0u)
				return 0u;
			const NkArchiveNode *body = NkGMountBody(doc);
			if (!body)
				return 0u;
			// Les sections de premier niveau (`widgets "menu"`, `widgets "panneau"`…)
			// puis, sous chacune, l'arbre entier.
			for (uint32 i = 0; i < (uint32)body->array.Size(); ++i) {
				if (!body->array[i].IsObject() || !body->array[i].object)
					continue;
				const NkArchive &sec = *body->array[i].object;
				if (!NkGWordEqual(NkGuiArchive::TypeOf(sec), "widgets"))
					continue;
				detail::NkGuiWalkCommands(sec, actions, nActions, out, max, n, rap);
			}
			return n;
		}

	} // namespace nkgui
} // namespace nkentseu

// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================

#endif // __NKENTSEU_NKGUI_NKGUICOMMANDES_H__
