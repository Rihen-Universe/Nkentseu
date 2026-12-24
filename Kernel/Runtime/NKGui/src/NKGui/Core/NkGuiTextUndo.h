// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
#pragma once
// =============================================================================
// NkGuiTextUndo.h — ANNULER / REFAIRE D'UN CHAMP DE SAISIE (Ctrl+Z, Ctrl+Maj+Z, Ctrl+Y), 05/11.
//
// Rodolf (05/11) : « vérifie que le copier-coller fonctionne correctement Ctrl+C Ctrl+V Ctrl+X, pareil pour Ctrl+Z et
// Ctrl+Shift+Z, ceci partout dans NKCode ». Les deux champs partages (NkOverlayTextField du kit, InputTextMultiline de
// NKGui) copiaient, coupaient et collaient, mais AUCUN ne savait annuler : Ctrl+Z n'y faisait rien.
//
// Un champ est edite a la fois : l'historique est UN, rattache au tampon qui a le caret (le proprietaire). Il tient des
// INSTANTANES (texte + caret), pas des operations : un instantane avant chaque groupe de modifications. La frappe de
// lettres successives fait UN pas (comme VS Code, un mot a la fois) tant qu'elle se suit sans pause ni saut de caret ;
// tout autre geste (coller, couper, effacer, remplacer) est un pas a lui seul.
//
// Usage, dans le champ, quand il a le focus et avant d'editer :
//     NkGuiTextUndo &u = NkGuiTextUndoDe();
//     u.Debut(buf, buf_proprietaire, caret, temps);      // photographie « avant »
//     ... les editions ...
//     u.Fin(buf, caret, frappe);                          // empile « avant » si le texte a change
// et, sur Ctrl+Z / Ctrl+Maj+Z / Ctrl+Y : u.Annuler(...) / u.Refaire(...) -> le texte et le caret a reprendre.
// =============================================================================
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKPlatform/NkEnv.h" // la contre-epreuve nommee (NK_NKCODE_MUTATION)

namespace nkentseu {
	namespace nkgui {

		/**
		 * @brief Historique d'annulation (Ctrl+Z) et de rétablissement (Ctrl+Maj+Z, Ctrl+Y) d'un champ de texte.
		 * @ingroup NKGuiCore
		 * @note Un seul champ est édité à la fois : l'historique repart à vide quand un autre champ prend la main.
		 *       Les lettres tapées à moins d'une seconde d'écart se regroupent en un seul pas.
		 */
		struct NkGuiTextUndo {
				/** @brief Un pas de l'historique : le texte entier et la position du curseur. */
				struct Etat {
						/** @brief Le texte du champ à ce pas. */
						NkString texte;
						/** @brief Position du curseur, en octets depuis le début du texte. */
						int32 caret = 0;
				};
				/** @brief Nombre de pas gardés ; au-delà, les plus vieux partent. */
				static constexpr int32 kMax = 100;

				/** @brief Le tampon dont c'est l'historique (adresse comparée, jamais lue). */
				const void *proprio = nullptr;
				/** @brief Ce qu'on peut annuler ; le dernier est le plus récent. */
				NkVector<Etat> pile;
				/** @brief Ce qu'on peut refaire ; vidé par toute nouvelle édition. */
				NkVector<Etat> refaire;
				/** @brief Le texte au début de l'image. */
				Etat avant;
				/** @brief Le dernier pas empilé était une frappe. */
				bool frappePrecedente = false;
				/** @brief Instant du dernier pas, en secondes (horloge passée à NkGuiTextUndo::Debut). */
				float32 tempsDernierPas = 0.f;
				/** @brief Position du curseur après le dernier pas de frappe ; -1 = aucun. */
				int32 caretFinPas = -1;

				/**
				 * @brief Photographie le texte « avant » les éditions de l'image.
				 * @param buf Le texte actuel du champ (nul vaut une chaîne vide).
				 * @param champ L'identité du champ édité ; s'il change, l'historique repart à vide.
				 * @param caret Position du curseur, en octets.
				 * @param temps L'instant présent, en secondes ; sert à regrouper les frappes.
				 */
				void Debut(const char *buf, const void *champ, int32 caret, float32 temps) {
					if (proprio != champ) {
						proprio = champ;
						pile.Clear();
						refaire.Clear();
						frappePrecedente = false;
						caretFinPas = -1;
					}
					avant.texte = NkString(buf ? buf : "");
					avant.caret = caret;
					tempsActuel = temps;
				}

				/**
				 * @brief Après les éditions : si le texte a changé, « avant » devient un pas annulable.
				 * @param buf Le texte du champ après les éditions (nul vaut une chaîne vide).
				 * @param caret Position du curseur après les éditions, en octets.
				 * @param frappe Vrai si le changement n'est que des lettres tapées : elles se regroupent avec le pas
				 *        précédent quand il était aussi une frappe, au même curseur, à moins d'une seconde.
				 * @note Toute édition vide `refaire`.
				 */
				void Fin(const char *buf, int32 caret, bool frappe) {
					const NkString maintenant(buf ? buf : "");
					if (maintenant == avant.texte)
						return;
					const bool regroupe = frappe && frappePrecedente && caretFinPas == avant.caret &&
										  (tempsActuel - tempsDernierPas) < 1.0f && !pile.Empty();
					if (!regroupe) {
						if (static_cast<int32>(pile.Size()) >= kMax)
							pile.Erase(pile.Begin());
						pile.PushBack(avant);
					}
					refaire.Clear();
					frappePrecedente = frappe;
					tempsDernierPas = tempsActuel;
					caretFinPas = caret;
				}

				/**
				 * @brief Contre-épreuve des bancs : vrai quand NK_NKCODE_MUTATION vaut exactement « saisie-sans-annuler ».
				 * @return Vrai si l'annulation et le rétablissement doivent ne rien faire.
				 */
				static bool Muet() {
					const char *v = env::GetEnvVar("NK_NKCODE_MUTATION");
					const char *m = "saisie-sans-annuler";
					if (!v)
						return false;
					for (; *m && *v == *m; ++m, ++v) {
					}
					return !*m && !*v;
				}

				/**
				 * @brief Ctrl+Z : rend le texte d'avant et empile l'actuel dans `refaire`.
				 * @param actuel Le texte actuel du champ (nul vaut une chaîne vide).
				 * @param caretActuel Position actuelle du curseur, en octets.
				 * @param texte Reçoit le texte à remettre dans le champ.
				 * @param caret Reçoit la position du curseur à remettre.
				 * @return Faux s'il n'y a rien à annuler (ou sous la contre-épreuve) ; `texte` et `caret` restent alors
				 *         inchangés.
				 */
				bool Annuler(const char *actuel, int32 caretActuel, NkString &texte, int32 &caret) {
					if (pile.Empty() || Muet())
						return false;
					Etat e = pile[pile.Size() - 1];
					pile.PopBack();
					Etat cur;
					cur.texte = NkString(actuel ? actuel : "");
					cur.caret = caretActuel;
					refaire.PushBack(cur);
					texte = e.texte;
					caret = e.caret;
					frappePrecedente = false; // le pas suivant ne se colle pas a un pas annule
					return true;
				}

				/**
				 * @brief Ctrl+Maj+Z ou Ctrl+Y : rend ce qu'on venait d'annuler et empile l'actuel dans `pile`.
				 * @param actuel Le texte actuel du champ (nul vaut une chaîne vide).
				 * @param caretActuel Position actuelle du curseur, en octets.
				 * @param texte Reçoit le texte à remettre dans le champ.
				 * @param caret Reçoit la position du curseur à remettre.
				 * @return Faux s'il n'y a rien à refaire (ou sous la contre-épreuve) ; `texte` et `caret` restent alors
				 *         inchangés.
				 */
				bool Refaire(const char *actuel, int32 caretActuel, NkString &texte, int32 &caret) {
					if (refaire.Empty() || Muet())
						return false;
					Etat e = refaire[refaire.Size() - 1];
					refaire.PopBack();
					Etat cur;
					cur.texte = NkString(actuel ? actuel : "");
					cur.caret = caretActuel;
					pile.PushBack(cur);
					texte = e.texte;
					caret = e.caret;
					frappePrecedente = false;
					return true;
				}

			private:
				float32 tempsActuel = 0.f;
		};

		/**
		 * @brief L'historique unique du champ en cours d'édition (un seul champ est édité à la fois).
		 * @return Une référence vers l'historique statique, partagé par tout le processus.
		 * @ingroup NKGuiCore
		 * @note Non protégé contre les fils d'exécution : à n'appeler que depuis le fil de l'interface.
		 */
		inline NkGuiTextUndo &NkGuiTextUndoDe() {
			static NkGuiTextUndo s;
			return s;
		}

	} // namespace nkgui
} // namespace nkentseu
