// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// Edit/ — le MODELE d'edition (poses-cles, curseur, selection, undo) ; aucune interface ici, elle vit dans
// NkAnimaEditor.
// =============================================================================
// NkAnimationEditor.h — NkAnima M1.c : logique d'édition de timeline (SANS UI)
// -----------------------------------------------------------------------------
// Couche moteur, réutilisable et testable sans interface : édite les poses-clés
// d'un NkAnimationClip squelettique (boneTracks bone-local). Modèle « pose-clé »
// à la Cascadeur : un keyframe = un temps t où TOUS les os ont une clé. Fournit
// curseur (playhead), snap, sélection, insert/delete/move, et undo/redo.
//
// L'UI (panneau NKGui/Editor Kit) n'aura qu'à : lire GetPoseKeyTimes()/GetCursor()
// pour dessiner, et appeler InsertPoseKey/DeletePoseKeyAt/MoveSelected/Undo/Redo
// sur interaction. Aucune dépendance UI ici.
// =============================================================================
#pragma once

#ifndef __NKENTSEU_NKANIMA_NKANIMATIONEDITOR_H__
#define __NKENTSEU_NKANIMA_NKANIMATIONEDITOR_H__

/**
 * @file NkAnimationEditor.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Le modèle d'édition d'une timeline, sans interface : poses-clés, curseur, aimantation, sélection, annuler et
 *        rétablir.
 * @ingroup NKAnima
 */

#include "NKAnima/Clip/NkAnimation.h"
#include "NKContainers/NKContainers.h"
#include "NKMath/NKMath.h"

namespace nkentseu {
	namespace anim {

		/**
		 * @brief L'édition des poses-clés d'un NkAnimationClip squelettique (pistes locales aux os), sans interface.
		 * Une pose-clé est un temps t où tous les os ont une clé. L'interface lit GetPoseKeyTimes et GetCursor pour
		 * dessiner, et appelle InsertPoseKey, DeletePoseKeyAt, MoveSelected, Undo ou Redo. Une instance par clip édité,
		 * utilisée depuis le fil de l'interface.
		 * @ingroup NKAnima
		 */
		class NkAnimationEditor {
			public:
				/**
				 * @brief Attache un clip et vide l'historique et la sélection.
				 * @param clip Le clip, non possédé : il doit vivre tant qu'il est attaché ; nullptr pour détacher.
				 */
				void SetClip(NkAnimationClip *clip);

				/**
				 * @brief Suit le même clip, déplacé en mémoire (la scène de l'éditeur échange ses acteurs) : curseur,
				 * sélection et historique restent.
				 * @param clip La nouvelle adresse du clip, non possédé.
				 */
				void RebindClip(NkAnimationClip *clip) {
					mClip = clip;
				}

				/**
				 * @brief Le clip attaché.
				 * @return Le clip, non possédé ; nullptr sans clip.
				 */
				NkAnimationClip *GetClip() const {
					return mClip;
				}

				// ── Curseur / playhead d'édition ──────────────────────────────────────
				/**
				 * @brief Place le curseur d'édition, borné à [0, durée] puis aimanté.
				 * @param t Le temps, en secondes.
				 */
				void SetCursor(float32 t);

				/**
				 * @brief Le curseur d'édition.
				 * @return Le temps, en secondes.
				 */
				float32 GetCursor() const {
					return mCursor;
				}

				/**
				 * @brief Règle le pas d'aimantation.
				 * @param step Le pas, en secondes ; 0 pour aucune aimantation.
				 */
				void SetSnap(float32 step) {
					mSnap = step;
				} // 0 = pas de snap

				/**
				 * @brief Aimante un temps au pas le plus proche.
				 * @param t Le temps, en secondes.
				 * @return Le temps aimanté ; `t` tel quel sans aimantation.
				 */
				float32 SnapTime(float32 t) const;

				// ── Lecture pour l'UI ─────────────────────────────────────────────────
				/**
				 * @brief Les temps triés des poses-clés, pour dessiner les losanges de la timeline.
				 * @return Les temps, en secondes (copie).
				 */
				NkVector<float32> GetPoseKeyTimes() const;
				/**
				 * @brief Le nombre de poses-clés.
				 * @return Le nombre de temps distincts.
				 */
				uint32 PoseKeyCount() const;

				/**
				 * @brief La durée du clip.
				 * @return La durée, en secondes ; 0 sans clip.
				 */
				float32 Duration() const {
					return mClip ? mClip->duration : 0.f;
				}

				/**
				 * @brief Les images par seconde du clip.
				 * @return Le nombre d'images par seconde ; 30 sans clip.
				 */
				float32 Fps() const {
					return mClip ? mClip->fps : 30.f;
				}

				// ── Opérations sur poses-clés (toutes annulables) ─────────────────────
				/**
				 * @brief Insère une pose-clé au curseur, annulable.
				 * @param boneLocals Une transformation locale par os : la clé de l'os `bone` est boneLocals[bone].
				 */
				void InsertPoseKey(const NkVector<NkMat4f> &boneLocals);
				/**
				 * @brief Supprime la pose-clé au temps `t`, sur toutes les pistes, annulable.
				 * @param t Le temps, en secondes (à la tolérance près).
				 */
				void DeletePoseKeyAt(float32 t);
				/**
				 * @brief Déplace une pose-clé, annulable ; l'aimantation s'applique.
				 * @param tOld Le temps de la pose-clé, en secondes.
				 * @param tNew Le temps visé, en secondes.
				 */
				void MovePoseKey(float32 tOld, float32 tNew);

				// ── Sélection (par temps de pose-clé) ─────────────────────────────────
				/**
				 * @brief Sélectionne la pose-clé au temps `t`.
				 * @param t Le temps, en secondes.
				 * @param addToSelection true pour l'ajouter à la sélection, false pour la remplacer.
				 */
				void SelectKey(float32 t, bool addToSelection = false);

				/**
				 * @brief Vide la sélection.
				 */
				void ClearSelection() {
					mSelected.Clear();
				}

				/**
				 * @brief Les temps des poses-clés sélectionnées.
				 * @return Les temps, possédés par l'instance.
				 */
				const NkVector<float32> &Selection() const {
					return mSelected;
				}

				/**
				 * @brief La pose-clé au temps `t` est-elle sélectionnée ?
				 * @param t Le temps, en secondes (à la tolérance près).
				 * @return true si elle l'est.
				 */
				bool IsSelected(float32 t) const;
				/**
				 * @brief Supprime les poses-clés sélectionnées, puis vide la sélection.
				 */
				void DeleteSelected();
				/**
				 * @brief Déplace les poses-clés sélectionnées, dans l'ordre qui évite les collisions.
				 * @param dt Le décalage, en secondes (négatif vers le début).
				 */
				void MoveSelected(float32 dt);

				// ── Undo / Redo ───────────────────────────────────────────────────────
				/**
				 * @brief Une opération peut-elle être annulée ?
				 * @return true si la pile d'annulation n'est pas vide.
				 */
				bool CanUndo() const {
					return !mUndo.Empty();
				}

				/**
				 * @brief Une opération peut-elle être rétablie ?
				 * @return true si la pile de rétablissement n'est pas vide.
				 */
				bool CanRedo() const {
					return !mRedo.Empty();
				}

				/**
				 * @brief Annule la dernière opération.
				 */
				void Undo();
				/**
				 * @brief Rétablit la dernière opération annulée.
				 */
				void Redo();

				/**
				 * @brief La profondeur de la pile d'annulation : le journal d'annulation commun de l'éditeur
				 * (poses-clés et rig 3D) y voit ce qui vient d'être empilé.
				 * @return Le nombre d'opérations annulables.
				 */
				uint32 UndoDepth() const {
					return (uint32)mUndo.Size();
				}

				/**
				 * @brief La profondeur de la pile de rétablissement.
				 * @return Le nombre d'opérations rétablissables.
				 */
				uint32 RedoDepth() const {
					return (uint32)mRedo.Size();
				}

			private:
				// Type d'opération d'édition (valeurs en UPPER_SNAKE_CASE ; suffixe _KEY
				// pour éviter la collision avec la macro Windows DELETE).
				enum class NkAnimEditKind : uint8 {
					NK_AnimEditKind_Insert_Key,
					NK_AnimEditKind_Delete_Key,
					NK_AnimEditKind_Move_Key
				};

				struct Cmd {
						NkAnimEditKind type = NkAnimEditKind::NK_AnimEditKind_Insert_Key;
						float32 t0 = 0.f, t1 = 0.f; // INSERT/DELETE: t0 ; MOVE: t0->t1
						NkVector<NkMat4f> values;	// valeur par os (insert/delete)
						NkVector<uint8> interps;	// interp par os (insert/delete)
						// (25/12/2026) INSERT_KEY : ce que l'insertion a REMPLACE. remplacee[b] = 1 si la piste b avait
						// une cle a ~t0 (anciennes[b] : son temps, sa valeur, son interp, au bit) ; durationBefore : la
						// duree du clip avant l'insertion. L'annulation les rend (avant : la cle remplacee etait
						// perdue).
						NkVector<uint8> replaced;
						NkVector<NkKeyframe<NkMat4f>> anciennes;
						float32 durationBefore = 0.f;
				};

				// Primitives non-annulables (utilisées par les ops + undo/redo).
				void doInsert(float32 t, const NkVector<NkMat4f> &vals, const NkVector<uint8> &interps);
				void doDelete(float32 t);
				void doMove(float32 tOld, float32 tNew);
				Cmd capturePose(float32 t) const; // valeurs+interps des clés à ~t
				// (25/12/2026) Les clés qu'une insertion à ~t va remplacer, et la durée d'avant (dans c).
				void captureRemplacees(float32 t, Cmd &c) const;
				// (25/12/2026) Rend les clés remplacées par l'insertion annulée (après doDelete), et la durée d'avant.
				void restoreReplaced(const Cmd &c);
				void pushUndo(const Cmd &c);

				NkAnimationClip *mClip = nullptr;
				float32 mCursor = 0.f;
				float32 mSnap = 0.f;
				float32 mTol = 1e-3f; // tolérance "même temps"
				NkVector<float32> mSelected;
				NkVector<Cmd> mUndo, mRedo;
		};

	} // namespace anim
} // namespace nkentseu

#endif // __NKENTSEU_NKANIMA_NKANIMATIONEDITOR_H__
