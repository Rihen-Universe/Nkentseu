/**
 * @file NkClipRegistry.h
 * @brief Le registre des clips : une poignée numérique stable par clip, pour qu'une piste désigne un clip sans en
 *        posséder le pointeur.
 * @details rendre `clipHandle` honnête.
 *
 *          POURQUOI CE FICHIER EXISTE.
 *
 *          `NkClipOnTrack::clipHandle` (Noge/Sequencer/NkSequencer.h) est un `nk_uint64`
 *          dont le commentaire annonce « Handle du NkAnimationClip ». Mesure du
 *          2026-09-13, sur tout `Kernel/` et `Engine/` : **aucune fonction, nulle part, ne
 *          transforme ce nombre en `NkAnimationClip *`**. Chaque application construit ses
 *          clips et les tient elle-même (NkAnimaEditor, NkAnimaTest, NkLocomotionDemo,
 *          Sandbox). Le même motif attend ailleurs sans être résolu non plus :
 *          `Noge/Anim/NkLocomotion.h:156` prend un `clipHandle`,
 *          `Noge/ECS/Components/Audio/NkAudioComponents.h:14` en déclare un.
 *
 *          Une poignée qui ne se résout pas est une promesse écrite et jamais tenue.
 *
 *          ── CE QUE CE REGISTRE EST, ET SURTOUT CE QU'IL N'EST PAS ────────────────────
 *
 *          **Il DÉSIGNE, il ne POSSÈDE PAS.** Les applications continuent de tenir leurs
 *          clips et de décider quand ils meurent. On ne trouvera donc ici ni allocation,
 *          ni destruction, ni compteur de références, ni `delete` : le registre ne gère
 *          aucune durée de vie. C'est ce qui le distingue de `NkPool`
 *          (NKContainers/CacheFriendly), qui lui possède sa mémoire et ne convenait pas.
 *
 *          **Un handle invalide se résout en RIEN, et le dit.** Jamais en un clip par
 *          défaut, jamais en « le premier de la liste ». Un repli silencieux sur un objet
 *          de substitution a déjà coûté une journée d'enquête à ce dépôt : on cherche
 *          pourquoi l'animation est fausse, alors que le problème est qu'elle n'a jamais
 *          été trouvée.
 *
 *          **Un numéro n'est JAMAIS réutilisé.** Le compteur est monotone et ne redescend
 *          pas quand on retire une entrée. Sans cela, un handle retiré finirait par
 *          résoudre le clip d'un VOISIN : c'est-à-dire le pire des échecs possibles :
 *          silencieux, plausible, et faux.
 *
 *          **Le handle 0 n'est jamais valide.** C'est la valeur par défaut de
 *          `NkClipOnTrack::clipHandle` ; une piste qu'on n'a pas remplie ne doit pas
 *          tomber par hasard sur le premier clip enregistré.
 *
 *          ── LE CONTRAT QUI COMPTE POUR LA SÉRIALISATION ──────────────────────────────
 *
 *          Un handle est un nombre : il s'écrit dans un fichier, un pointeur non. C'est la
 *          raison pour laquelle cette forme a été retenue plutôt que des pointeurs directs
 *          dans le séquenceur : le format `.nkseq` livré le même jour serait mort à la
 *          naissance.
 *
 *          ⚠️ **Dans un processus neuf, le registre est vide.** Les handles ne sont donc
 *          stables d'une exécution à l'autre que si les clips sont **réenregistrés dans le
 *          même ordre**. C'est exactement le contrat que `NkEntityId` impose déjà au monde
 *          ECS (une entité créée en premier dans un monde neuf reprend le même
 *          identifiant), et il se vérifie de la même façon : en comparant, pas en
 *          espérant.
 * @ingroup NKAnima
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef __NKENTSEU_NKANIMA_NKCLIPREGISTRY_H__
#define __NKENTSEU_NKANIMA_NKCLIPREGISTRY_H__

#include "NKAnima/Clip/NkAnimation.h"
#include "NKContainers/Sequential/NkVector.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief Le registre des clips : enregistre, résout et retire des poignées, sans jamais posséder ni détruire un
		 *        clip.
		 * Une poignée n'est jamais recyclée : une poignée retirée ne résout plus rien, et ne désigne jamais un voisin.
		 * @ingroup NKAnima
		 */
		class NkClipRegistry {
			public:
				/**
				 * @brief La poignée invalide (0) : jamais rendue pour un clip enregistré.
				 */
				static constexpr nk_uint64 kInvalid = 0ull;

				/**
				 * @brief Enregistre un clip et rend sa poignée.
				 * Enregistrer deux fois le même pointeur rend deux poignées différentes, volontairement : un retrait
				 * n'invalide jamais une poignée que l'appelant croit à lui.
				 * @param clip Le clip ; le registre n'en prend pas la propriété, il doit rester vivant tant qu'on veut
				 * le résoudre.
				 * @return La poignée (jamais 0) ; kInvalid (0) si `clip` est nul.
				 */
				nk_uint64 Register(const NkAnimationClip *clip) noexcept {
					mRejection = "";
					if (clip == nullptr) {
						mRejection = "clip nul : rien a designer";
						return kInvalid;
					}
					Entry e;
					e.handle = mNext++;
					e.clip = clip;
					mEntries.PushBack(static_cast<Entry &&>(e));
					return e.handle;
				}

				/**
				 * @brief Résout une poignée.
				 * @param handle La poignée.
				 * @return Le clip ; nullptr si la poignée est nulle, inconnue ou retirée, jamais un clip de
				 * substitution (la raison se lit par LastRejection()).
				 */
				const NkAnimationClip *Resolve(nk_uint64 handle) const noexcept {
					mRejection = "";
					if (handle == kInvalid) {
						mRejection = "poignee 0 : jamais valide (valeur par defaut d'une piste vide)";
						return nullptr;
					}
					for (uint32 i = 0; i < (uint32)mEntries.Size(); ++i)
						if (mEntries[i].handle == handle)
							return mEntries[i].clip;
					// Distinguer « jamais enregistrée » de « retirée » aide à
					// diagnostiquer : la première accuse l'appelant, la seconde
					// accuse l'ordre des opérations.
					mRejection = (handle < mNext) ? "poignee retiree du registre" : "poignee jamais enregistree";
					return nullptr;
				}

				/**
				 * @brief Retire une entrée ; son numéro n'est pas recyclé.
				 * @param handle La poignée à retirer.
				 * @return true si la poignée était enregistrée ; false sinon (la raison se lit par LastRejection()).
				 */
				bool Unregister(nk_uint64 handle) noexcept {
					mRejection = "";
					for (uint32 i = 0; i < (uint32)mEntries.Size(); ++i) {
						if (mEntries[i].handle == handle) {
							mEntries.Erase(mEntries.Begin() + i);
							return true;
						}
					}
					mRejection = "poignee inconnue : rien a retirer";
					return false;
				}

				/**
				 * @brief Vide les désignations, sans détruire aucun clip ; le compteur des poignées ne redescend pas.
				 */
				void Clear() noexcept {
					mEntries.Clear();
					mRejection = "";
				}

				/**
				 * @brief Le nombre de clips désignés.
				 * @return Le nombre d'entrées.
				 */
				[[nodiscard]] uint32 Count() const noexcept {
					return (uint32)mEntries.Size();
				}

				/**
				 * @brief Dit si une poignée désigne un clip.
				 * @param handle La poignée.
				 * @return true si elle est enregistrée ; false pour 0, une poignée inconnue ou retirée.
				 */
				[[nodiscard]] bool Contains(nk_uint64 handle) const noexcept {
					if (handle == kInvalid)
						return false;
					for (uint32 i = 0; i < (uint32)mEntries.Size(); ++i)
						if (mEntries[i].handle == handle)
							return true;
					return false;
				}

				/**
				 * @brief La raison du dernier refus, en clair.
				 * @return Un texte constant, jamais nul ; vide si la dernière opération a réussi.
				 */
				[[nodiscard]] const char *LastRejection() const noexcept {
					return mRejection;
				}

			private:
				struct Entry {
						nk_uint64 handle = kInvalid;
						const NkAnimationClip *clip = nullptr;
				};

				NkVector<Entry> mEntries;
				// Monotone, et il commence à 1 : le 0 reste l'absence.
				nk_uint64 mNext = 1ull;
				// `mutable` parce que `Resolve` est `const` et doit pourtant
				// pouvoir nommer son refus. L'alternative : rendre `Resolve` non
				// const : obligerait tous les appelants à tenir un registre
				// modifiable pour une simple lecture.
				mutable const char *mRejection = "";
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKCLIPREGISTRY_H__
