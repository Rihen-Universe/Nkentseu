#pragma once

#ifndef __NKENTSEU_NKANIMA_NKCLIPEVENTS_H__
#define __NKENTSEU_NKANIMA_NKCLIPEVENTS_H__
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// Clip/NkClipEvents.h : LES EVENEMENTS D'UN CLIP (un pas, un son, une etincelle),
// traverses entre deux temps de lecture (14/10/2026).
//
// D'OU VIENT CE FICHIER. Le lecteur NkAnimationPlayer a des « markers », mais chacun
// ne tire qu'UNE fois par Play() : son drapeau `fired` n'est jamais remis a zero
// quand le clip boucle (NkAnimation.cpp, NkAnimationPlayer::Update). Une marche en
// boucle ne fait donc entendre que son premier pas (mesure dans le banc, EV1). Et la
// machine a etats, les arbres de melange, le sequenceur de Noge ne passent pas par
// ce lecteur. Ici, une piste d'evenements SANS ETAT : deux temps de lecture donnent
// la liste des evenements traverses, dans l'ordre ou on les rencontre.
//
// LA REGLE. Un evenement au temps te d'un clip de duree D qui boucle se produit aux
// temps de lecture te + k D. En avant, on rend ceux de ]e0, e1] : des intervalles
// d'image successifs se touchent sans se recouvrir, donc chaque evenement tire UNE
// fois, meme pose pile sur une image (et `includeStart` ajoute ceux de e0 lui-meme,
// pour la premiere image d'une lecture). A rebours (e1 < e0) : ceux de [e1, e0[,
// du plus tard au plus tot. Un clip qui ne boucle pas : ses evenements dans [0, D].
// =============================================================================

/**
 * @file NkClipEvents.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Les événements d'un clip (un pas, un son, une étincelle), traversés entre deux temps de lecture, sans état.
 * @ingroup NKAnima
 */

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

namespace nkentseu {
	namespace anim {

		// ── Les MUTATIONS des bancs (le negatif dans le meme binaire) ─────────────
		/**
		 * @brief Les mutations des bancs : un défaut volontaire, allumé dans le même binaire, que le banc doit voir (le
		 *        négatif).
		 * Hors des bancs, la valeur reste NK_ClipEventMutation_None.
		 * @ingroup NKAnima
		 */
		enum NkClipEventMutation : uint32 {
			NK_ClipEventMutation_None = 0u,
			NK_ClipEventMutation_Closed =
				1u << 0, ///< l'intervalle est ferme des deux cotes (un evenement pose sur une image tire deux fois)
			NK_ClipEventMutation_No_Loop = 1u << 1, ///< les temps sont replies, les cycles ne sont pas parcourus (le
													///< passage de la boucle perd des evenements)
		};

		/**
		 * @brief Allume des mutations (bancs seulement) pour toutes les pistes du processus.
		 * @param bits Une combinaison de NkClipEventMutation ; 0 les éteint toutes.
		 * @note État global, sans verrou : à poser avant de lancer les fils qui lisent les pistes.
		 * @ingroup NKAnima
		 */
		void NkClipEventSetMutations(uint32 bits) noexcept;
		/**
		 * @brief Les mutations allumées.
		 * @return La combinaison de NkClipEventMutation en vigueur (0 hors des bancs).
		 * @ingroup NKAnima
		 */
		[[nodiscard]] uint32 NkClipEventMutations() noexcept;

		/**
		 * @brief Un événement nommé, posé à un temps du clip.
		 * @ingroup NKAnima
		 */
		struct NkClipEvent {
				float32 time = 0.f; ///< temps du clip (secondes)
				NkString name;
		};

		/**
		 * @brief Une piste d'événements sans état : deux temps de lecture donnent la liste des événements traversés.
		 * En avant, elle rend ceux de ]e0, e1] : des intervalles d'image successifs se touchent sans se recouvrir, donc
		 * chaque événement tire une fois, même posé pile sur une image. À rebours (e1 < e0), ceux de [e1, e0[, du plus
		 * tard au plus tôt. Un clip qui boucle rejoue l'événement au temps te à chaque te + k D.
		 * @ingroup NKAnima
		 */
		class NkClipEventTrack {
			public:
				NkVector<NkClipEvent> events; ///< tries par temps (Add les range)

				/**
				 * @brief Ajoute un événement, inséré à sa place dans l'ordre des temps ; deux événements au même temps
				 * gardent leur ordre d'ajout.
				 * @param time Le temps du clip, en secondes.
				 * @param name Le nom de l'événement (copié).
				 */
				void Add(float32 time, const NkString &name);

				/**
				 * @brief Les événements traversés en jouant de `elapsed0` à `elapsed1`, dans l'ordre de rencontre.
				 * Les temps sont des temps de lecture non repliés : un clip qui boucle parcourt chaque cycle traversé.
				 * @param duration La durée du clip, en secondes.
				 * @param loop true si le clip boucle ; sinon seuls les événements de [0, duration] comptent.
				 * @param elapsed0 Le temps de lecture de l'image précédente, en secondes.
				 * @param elapsed1 Le temps de lecture de l'image courante, en secondes ; plus petit que `elapsed0` pour
				 * une lecture à rebours.
				 * @param out Reçoit les indices des événements dans `events`, ajoutés à la suite de son contenu.
				 * @param includeStart true pour compter aussi les événements posés à `elapsed0` (la première image
				 * d'une lecture).
				 * @return Le nombre d'indices ajoutés.
				 */
				uint32 Collect(float32 duration, bool loop, float32 elapsed0, float32 elapsed1, NkVector<uint32> &out,
							   bool includeStart = false) const;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKCLIPEVENTS_H__
