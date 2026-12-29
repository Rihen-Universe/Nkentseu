// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
#pragma once

#ifndef __NKENTSEU_NKGUI_NKGUITEXTUNDO_H__
#define __NKENTSEU_NKGUI_NKGUITEXTUNDO_H__

/**
 * @file NkGuiTextUndo.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Annuler et refaire dans un champ de saisie (Ctrl+Z, Ctrl+Maj+Z, Ctrl+Y).
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-navigation.md
 * @ingroup NKGui
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKPlatform/NkEnv.h" // la contre-epreuve nommee (NK_NKCODE_MUTATION)

namespace nkentseu {
	namespace nkgui {

		/**
		 * @struct NkGuiTextUndo
		 * @brief Historique d'annulation (Ctrl+Z) et de rétablissement (Ctrl+Maj+Z, Ctrl+Y) d'un champ de texte.
		 * @ingroup NKGuiCore
		 * @note Un seul champ est édité à la fois : l'historique repart à vide quand un autre champ prend la main.
		 *       Les lettres tapées à moins d'une seconde d'écart se regroupent en un seul pas.
		 */
		struct NkGuiTextUndo {
				/**
				 * @struct State
				 * @brief Un pas de l'historique : le texte entier et la position du curseur.
				 */
				struct State {
						/** @brief Le texte du champ à ce pas. */
						NkString text;
						/** @brief Position du curseur, en octets depuis le début du texte. */
						int32 caret = 0;
				};

				/** @brief Nombre de pas gardés ; au-delà, les plus vieux partent. */
				static constexpr int32 kMax = 100;

				/** @brief Le tampon dont c'est l'historique (adresse comparée, jamais lue). */
				const void *owner = nullptr;
				/** @brief Ce qu'on peut annuler ; le dernier est le plus récent. */
				NkVector<State> stack;
				/** @brief Ce qu'on peut refaire ; vidé par toute nouvelle édition. */
				NkVector<State> redo;
				/** @brief Le texte au début de l'image. */
				State before;
				/** @brief Le dernier pas empilé était une frappe. */
				bool typedPrevious = false;
				/** @brief Instant du dernier pas, en secondes (horloge passée à NkGuiTextUndo::Debut). */
				float32 lastStepTime = 0.f;
				/** @brief Position du curseur après le dernier pas de frappe ; -1 = aucun. */
				int32 caretEndStep = -1;

				/**
				 * @fn Start
				 * @brief Photographie le texte « avant » les éditions de l'image.
				 * @param buf Le texte actuel du champ (nul vaut une chaîne vide).
				 * @param field L'identité du champ édité ; s'il change, l'historique repart à vide.
				 * @param caret Position du curseur, en octets.
				 * @param time L'instant présent, en secondes ; sert à regrouper les frappes.
				 */
				void Start(const char *buf, const void *field, int32 caret, float32 time) {
					if (owner != field) {
						owner = field;
						stack.Clear();
						redo.Clear();
						typedPrevious = false;
						caretEndStep = -1;
					}
					before.text = NkString(buf ? buf : "");
					before.caret = caret;
					currentTime = time;
				}

				/**
				 * @fn End
				 * @brief Après les éditions : si le texte a changé, « avant » devient un pas annulable.
				 * @param buf Le texte du champ après les éditions (nul vaut une chaîne vide).
				 * @param caret Position du curseur après les éditions, en octets.
				 * @param typed Vrai si le changement n'est que des lettres tapées : elles se regroupent avec le pas
				 *        précédent quand il était aussi une frappe, au même curseur, à moins d'une seconde.
				 * @note Toute édition vide `refaire`.
				 */
				void End(const char *buf, int32 caret, bool typed) {
					const NkString now(buf ? buf : "");
					if (now == before.text)
						return;
					const bool groups = typed && typedPrevious && caretEndStep == before.caret &&
										(currentTime - lastStepTime) < 1.0f && !stack.Empty();
					if (!groups) {
						if (static_cast<int32>(stack.Size()) >= kMax)
							stack.Erase(stack.Begin());
						stack.PushBack(before);
					}
					redo.Clear();
					typedPrevious = typed;
					lastStepTime = currentTime;
					caretEndStep = caret;
				}

				/**
				 * @fn Muted
				 * @brief Contre-épreuve des bancs : vrai quand NK_NKCODE_MUTATION vaut exactement « saisie-sans-annuler
				 * ».
				 * @return Vrai si l'annulation et le rétablissement doivent ne rien faire.
				 */
				static bool Muted() {
					const char *v = env::GetEnvVar("NK_NKCODE_MUTATION");
					const char *m = "saisie-sans-annuler";
					if (!v)
						return false;
					for (; *m && *v == *m; ++m, ++v) {
					}
					return !*m && !*v;
				}

				/**
				 * @fn Cancel
				 * @brief Ctrl+Z : rend le texte d'avant et empile l'actuel dans `refaire`.
				 * @param current Le texte actuel du champ (nul vaut une chaîne vide).
				 * @param caretCurrent Position actuelle du curseur, en octets.
				 * @param text Reçoit le texte à remettre dans le champ.
				 * @param caret Reçoit la position du curseur à remettre.
				 * @return Faux s'il n'y a rien à annuler (ou sous la contre-épreuve) ; `texte` et `caret` restent alors
				 *         inchangés.
				 */
				bool Cancel(const char *current, int32 caretCurrent, NkString &text, int32 &caret) {
					if (stack.Empty() || Muted())
						return false;
					State e = stack[stack.Size() - 1];
					stack.PopBack();
					State cur;
					cur.text = NkString(current ? current : "");
					cur.caret = caretCurrent;
					redo.PushBack(cur);
					text = e.text;
					caret = e.caret;
					typedPrevious = false; // le pas suivant ne se colle pas a un pas annule
					return true;
				}

				/**
				 * @fn Redo
				 * @brief Ctrl+Maj+Z ou Ctrl+Y : rend ce qu'on venait d'annuler et empile l'actuel dans `pile`.
				 * @param current Le texte actuel du champ (nul vaut une chaîne vide).
				 * @param caretCurrent Position actuelle du curseur, en octets.
				 * @param text Reçoit le texte à remettre dans le champ.
				 * @param caret Reçoit la position du curseur à remettre.
				 * @return Faux s'il n'y a rien à refaire (ou sous la contre-épreuve) ; `texte` et `caret` restent alors
				 *         inchangés.
				 */
				bool Redo(const char *current, int32 caretCurrent, NkString &text, int32 &caret) {
					if (redo.Empty() || Muted())
						return false;
					State e = redo[redo.Size() - 1];
					redo.PopBack();
					State cur;
					cur.text = NkString(current ? current : "");
					cur.caret = caretCurrent;
					stack.PushBack(cur);
					text = e.text;
					caret = e.caret;
					typedPrevious = false;
					return true;
				}

			private:
				float32 currentTime = 0.f;
		};

		/**
		 * @fn NkGuiTextUndoOf
		 * @brief L'historique unique du champ en cours d'édition (un seul champ est édité à la fois).
		 * @return Une référence vers l'historique statique, partagé par tout le processus.
		 * @ingroup NKGuiCore
		 * @note Non protégé contre les fils d'exécution : à n'appeler que depuis le fil de l'interface.
		 */
		inline NkGuiTextUndo &NkGuiTextUndoOf() {
			static NkGuiTextUndo s;
			return s;
		}

	} // namespace nkgui
} // namespace nkentseu

#endif // __NKENTSEU_NKGUI_NKGUITEXTUNDO_H__
