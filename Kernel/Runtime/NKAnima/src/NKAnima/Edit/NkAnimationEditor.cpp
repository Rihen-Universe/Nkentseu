// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkAnimationEditor.cpp — logique d'édition de timeline (sans UI)
// =============================================================================
#include "NkAnimationEditor.h"
#include "NKLogger/NkLog.h"
#include "NKPlatform/NkEnv.h" // (25/12/2026) contre-epreuve NK_MUT_EDITEUR_REMPLACE : env::GetEnvVar

namespace nkentseu {
	namespace anim {

		namespace {
			/// (25/12/2026) LA CONTRE-EPREUVE de l'annulation d'une insertion qui remplace : NK_MUT_EDITEUR_REMPLACE=1,
			/// lu une fois, rend l'ancien comportement (la cle remplacee n'est pas rendue ; banc o5b de NkAnimaEditor).
			bool MutUndoWithoutRestore() {
				static int32 read = -1;
				if (read < 0) {
					const char *v = env::GetEnvVar("NK_MUT_EDITEUR_REMPLACE");
					read = (v != nullptr && v[0] == '1') ? 1 : 0;
				}
				return read == 1;
			}

			/// (25/12/2026) LA CONTRE-EPREUVE de l'annulation d'une suppression : NK_MUT_EDITEUR_SUPPRIME=1, lu une
			/// fois, rend l'ancien comportement (doInsert de capturePose sur TOUTES les pistes : une cle identite sur
			/// chaque piste qui n'en avait pas ; banc o7 de NkAnimaEditor).
			bool MutDeleteWithoutRestore() {
				static int32 read = -1;
				if (read < 0) {
					const char *v = env::GetEnvVar("NK_MUT_EDITEUR_SUPPRIME");
					read = (v != nullptr && v[0] == '1') ? 1 : 0;
				}
				return read == 1;
			}
		} // namespace

		void NkAnimationEditor::SetClip(NkAnimationClip *clip) {
			mClip = clip;
			mCursor = 0.f;
			mSelected.Clear();
			mUndo.Clear();
			mRedo.Clear();
		}

		void NkAnimationEditor::SetCursor(float32 t) {
			if (t < 0.f)
				t = 0.f;
			float32 dur = Duration();
			if (dur > 0.f && t > dur)
				t = dur;
			mCursor = SnapTime(t);
		}

		float32 NkAnimationEditor::SnapTime(float32 t) const {
			if (mSnap <= 1e-6f)
				return t;
			float32 n = t / mSnap;
			// arrondi au plus proche
			float32 f = n - (float32)(int32)n;
			int32 k = (int32)n + ((f >= 0.5f) ? 1 : 0);
			return (float32)k * mSnap;
		}

		// ── Lecture ───────────────────────────────────────────────────────────────
		NkVector<float32> NkAnimationEditor::GetPoseKeyTimes() const {
			NkVector<float32> times;
			if (!mClip)
				return times;
			// Toutes les pistes d'os partagent les mêmes temps (bake) ; on prend la
			// piste qui a le plus de clés comme référence (robuste si édition partielle).
			uint32 best = 0, bestCount = 0;
			for (uint32 b = 0; b < (uint32)mClip->boneTracks.Size(); ++b)
				if (mClip->boneTracks[b].KeyCount() > bestCount) {
					bestCount = mClip->boneTracks[b].KeyCount();
					best = b;
				}
			if (bestCount == 0)
				return times;
			const auto &tr = mClip->boneTracks[best];
			for (uint32 i = 0; i < tr.KeyCount(); ++i)
				times.PushBack(tr.GetKey(i).time);
			return times;
		}

		uint32 NkAnimationEditor::PoseKeyCount() const {
			uint32 best = 0;
			if (mClip)
				for (uint32 b = 0; b < (uint32)mClip->boneTracks.Size(); ++b)
					best = NkMax(best, mClip->boneTracks[b].KeyCount());
			return best;
		}

		// ── Primitives non-annulables ───────────────────────────────────────────────
		void NkAnimationEditor::doInsert(float32 t, const NkVector<NkMat4f> &vals, const NkVector<uint8> &interps) {
			if (!mClip)
				return;
			uint32 count = (uint32)mClip->boneTracks.Size();
			for (uint32 b = 0; b < count; ++b) {
				NkMat4f v = (b < (uint32)vals.Size()) ? vals[b] : NkMat4f::Identity();
				NkInterpMode im =
					(b < (uint32)interps.Size()) ? (NkInterpMode)interps[b] : NkInterpMode::NK_InterpMode_Linear;
				// remplace une clé existante au même temps si présente
				int32 ex = mClip->boneTracks[b].FindKeyAtTime(t, mTol);
				if (ex >= 0)
					mClip->boneTracks[b].RemoveKeyAt((uint32)ex);
				mClip->boneTracks[b].AddKey(t, v, im);
			}
			mClip->RecalcDuration();
		}

		NkAnimationEditor::Cmd NkAnimationEditor::capturePose(float32 t) const {
			Cmd c;
			c.type = NkAnimEditKind::NK_AnimEditKind_Delete_Key;
			c.t0 = t;
			if (!mClip)
				return c;
			uint32 count = (uint32)mClip->boneTracks.Size();
			c.values.Resize(count);
			c.interps.Resize(count);
			for (uint32 b = 0; b < count; ++b) {
				int32 i = mClip->boneTracks[b].FindKeyAtTime(t, mTol);
				if (i >= 0) {
					c.values[b] = mClip->boneTracks[b].GetKey((uint32)i).value;
					c.interps[b] = (uint8)mClip->boneTracks[b].GetKey((uint32)i).interp;
				} else {
					c.values[b] = NkMat4f::Identity();
					c.interps[b] = (uint8)NkInterpMode::NK_InterpMode_Linear;
				}
			}
			return c;
		}

		void NkAnimationEditor::doDelete(float32 t) {
			if (!mClip)
				return;
			for (uint32 b = 0; b < (uint32)mClip->boneTracks.Size(); ++b) {
				int32 i = mClip->boneTracks[b].FindKeyAtTime(t, mTol);
				if (i >= 0)
					mClip->boneTracks[b].RemoveKeyAt((uint32)i);
			}
			mClip->RecalcDuration();
		}

		void NkAnimationEditor::doMove(float32 tOld, float32 tNew) {
			if (!mClip)
				return;
			for (uint32 b = 0; b < (uint32)mClip->boneTracks.Size(); ++b) {
				int32 i = mClip->boneTracks[b].FindKeyAtTime(tOld, mTol);
				if (i >= 0)
					mClip->boneTracks[b].MoveKey((uint32)i, tNew);
			}
			mClip->RecalcDuration();
		}

		// (25/12/2026) CE QU'UNE INSERTION REMPLACE. doInsert remplace la cle qu'une piste a deja a ~t (mTol) ; son
		// annulation faisait seulement doDelete(t) : la cle d'avant etait perdue (banc o5b de NkAnimaEditor : 60 cles
		// avant le geste, 60 apres, 59 apres Ctrl+Z). On garde donc, piste par piste, la cle remplacee telle quelle
		// (temps, valeur, interp) et la duree d'avant ; restoreReplaced les remet apres le doDelete.
		void NkAnimationEditor::captureRemplacees(float32 t, Cmd &c) const {
			c.replaced.Clear();
			c.anciennes.Clear();
			c.durationBefore = mClip ? mClip->duration : 0.f;
			if (!mClip)
				return;
			const uint32 count = (uint32)mClip->boneTracks.Size();
			c.replaced.Resize(count);
			c.anciennes.Resize(count);
			for (uint32 b = 0; b < count; ++b) {
				const int32 i = mClip->boneTracks[b].FindKeyAtTime(t, mTol);
				c.replaced[b] = i >= 0 ? 1 : 0;
				if (i >= 0)
					c.anciennes[b] = mClip->boneTracks[b].GetKey((uint32)i);
			}
		}

		// (25/12/2026, suite) Sert aussi a l'annulation d'une SUPPRESSION (DELETE_KEY) : `remplacee` y dit quelles
		// pistes avaient une cle a ~t0, `anciennes` ces cles telles quelles ; seules ces pistes la retrouvent. Chaque
		// appelant teste sa contre-epreuve (MutUndoWithoutRestore pour INSERT_KEY, MutDeleteWithoutRestore pour
		// DELETE_KEY). Avant : if (!mClip || c.remplacee.Empty() || MutUndoWithoutRestore()) return;
		void NkAnimationEditor::restoreReplaced(const Cmd &c) {
			if (!mClip || c.replaced.Empty())
				return;
			const uint32 count = (uint32)mClip->boneTracks.Size();
			for (uint32 b = 0; b < count && b < (uint32)c.replaced.Size() && b < (uint32)c.anciennes.Size(); ++b) {
				if (c.replaced[b] != 0) {
					const NkKeyframe<NkMat4f> &k = c.anciennes[b];
					mClip->boneTracks[b].AddKey(k.time, k.value, k.interp);
				}
			}
			mClip->duration = c.durationBefore; // la duree d'avant l'insertion, au bit (doDelete l'a recalculee)
		}

		void NkAnimationEditor::pushUndo(const Cmd &c) {
			mUndo.PushBack(c);
			mRedo.Clear(); // toute nouvelle action invalide le redo
			if (mUndo.Size() > 256)
				mUndo.Erase(mUndo.Begin()); // borne mémoire
		}

		// ── Opérations publiques (annulables) ───────────────────────────────────────
		void NkAnimationEditor::InsertPoseKey(const NkVector<NkMat4f> &boneLocals) {
			if (!mClip)
				return;
			float32 t = mCursor;
			uint32 count = (uint32)mClip->boneTracks.Size();
			NkVector<uint8> interps;
			interps.Resize(count);
			for (uint32 b = 0; b < count; ++b)
				interps[b] = (uint8)NkInterpMode::NK_InterpMode_Linear;
			// (25/12/2026) Ancien ordre, sans rien garder de ce que l'insertion remplace :
			// doInsert(t, boneLocals, interps); Cmd c; c.type = NK_AnimEditKind_Insert_Key; c.t0 = t; // undo =
			// delete(t)
			Cmd c;
			c.type = NkAnimEditKind::NK_AnimEditKind_Insert_Key;
			c.t0 = t;				 // undo = delete(t), puis les cles remplacees rendues
			captureRemplacees(t, c); // AVANT doInsert
			doInsert(t, boneLocals, interps);
			pushUndo(c);
		}

		void NkAnimationEditor::DeletePoseKeyAt(float32 t) {
			if (!mClip)
				return;
			Cmd c = capturePose(t);	 // mémorise pour l'undo (re-insert)
			captureRemplacees(t, c); // (25/12/2026) QUELLES pistes avaient une clé à ~t, et ces clés au bit
			doDelete(t);
			pushUndo(c);
		}

		void NkAnimationEditor::MovePoseKey(float32 tOld, float32 tNew) {
			if (!mClip)
				return;
			tNew = SnapTime(tNew);
			if (tNew < 0.f)
				tNew = 0.f;
			doMove(tOld, tNew);
			Cmd c;
			c.type = NkAnimEditKind::NK_AnimEditKind_Move_Key;
			c.t0 = tOld;
			c.t1 = tNew;
			pushUndo(c);
			// suit la sélection
			for (uint32 i = 0; i < (uint32)mSelected.Size(); ++i) {
				float32 d = mSelected[i] - tOld;
				if (d < 0)
					d = -d;
				if (d <= mTol)
					mSelected[i] = tNew;
			}
		}

		// ── Sélection ───────────────────────────────────────────────────────────────
		bool NkAnimationEditor::IsSelected(float32 t) const {
			for (uint32 i = 0; i < (uint32)mSelected.Size(); ++i) {
				float32 d = mSelected[i] - t;
				if (d < 0)
					d = -d;
				if (d <= mTol)
					return true;
			}
			return false;
		}

		void NkAnimationEditor::SelectKey(float32 t, bool addToSelection) {
			if (!addToSelection)
				mSelected.Clear();
			if (!IsSelected(t))
				mSelected.PushBack(t);
		}

		void NkAnimationEditor::DeleteSelected() {
			NkVector<float32> sel = mSelected; // copie (DeletePoseKeyAt ne touche pas mSelected)
			for (uint32 i = 0; i < (uint32)sel.Size(); ++i)
				DeletePoseKeyAt(sel[i]);
			mSelected.Clear();
		}

		void NkAnimationEditor::MoveSelected(float32 dt) {
			// déplace de droite à gauche ou inverse selon le signe pour éviter collisions
			NkVector<float32> sel = mSelected;
			if (dt >= 0.f) {
				for (int32 i = (int32)sel.Size() - 1; i >= 0; --i)
					MovePoseKey(sel[(uint32)i], sel[(uint32)i] + dt);
			} else {
				for (uint32 i = 0; i < (uint32)sel.Size(); ++i)
					MovePoseKey(sel[i], sel[i] + dt);
			}
		}

		// ── Undo / Redo ─────────────────────────────────────────────────────────────
		void NkAnimationEditor::Undo() {
			if (mUndo.Empty() || !mClip)
				return;
			Cmd c = mUndo[mUndo.Size() - 1];
			mUndo.Erase(mUndo.End() - 1);
			Cmd inv; // commande inverse, poussée dans redo
			switch (c.type) {
				case NkAnimEditKind::NK_AnimEditKind_Insert_Key: // annuler insert = capturer, delete, puis rendre ce
																 // qu'il remplacait
					inv = capturePose(c.t0);
					inv.type = NkAnimEditKind::NK_AnimEditKind_Insert_Key; // pour redo : re-insert
					inv.t0 = c.t0;
					doDelete(c.t0);
					if (!MutUndoWithoutRestore())
						restoreReplaced(c); // (25/12/2026) avant : rien, la cle remplacee etait perdue
					break;
				case NkAnimEditKind::NK_AnimEditKind_Delete_Key: // annuler delete = re-insert les valeurs mémorisées
					// (25/12/2026) Seules les pistes qui avaient une clé la retrouvent, au bit (temps, valeur, interp),
					// et la durée d'avant. Avant : doInsert(c.t0, c.values, c.interps) sur TOUTES les pistes,
					// capturePose mettant l'identité là où une piste n'avait pas de clé (une clé identité inventée ;
					// banc o7).
					if (c.replaced.Empty() || MutDeleteWithoutRestore())
						doInsert(c.t0, c.values, c.interps);
					else
						restoreReplaced(c);
					inv = c;
					inv.type = NkAnimEditKind::NK_AnimEditKind_Delete_Key; // pour redo : delete
					break;
				case NkAnimEditKind::NK_AnimEditKind_Move_Key: // annuler move = move retour
					doMove(c.t1, c.t0);
					inv = c;
					inv.type = NkAnimEditKind::NK_AnimEditKind_Move_Key;
					inv.t0 = c.t1;
					inv.t1 = c.t0;
					break;
			}
			mRedo.PushBack(inv);
		}

		void NkAnimationEditor::Redo() {
			if (mRedo.Empty() || !mClip)
				return;
			Cmd c = mRedo[mRedo.Size() - 1];
			mRedo.Erase(mRedo.End() - 1);
			Cmd inv;
			switch (c.type) {
				case NkAnimEditKind::NK_AnimEditKind_Insert_Key: { // refaire insert (valeurs mémorisées par l'undo)
					// (25/12/2026) ce que la ré-insertion remplace (les clés rendues par l'undo), gardé AVANT doInsert
					Cmd before;
					captureRemplacees(c.t0, before);
					doInsert(c.t0, c.values, c.interps);
					inv = capturePose(c.t0);
					inv.type = NkAnimEditKind::NK_AnimEditKind_Insert_Key;
					inv.t0 = c.t0;
					inv.replaced = before.replaced;
					inv.anciennes = before.anciennes;
					inv.durationBefore = before.durationBefore;
					break;
				}
				case NkAnimEditKind::NK_AnimEditKind_Delete_Key:
					inv = capturePose(c.t0);
					inv.type = NkAnimEditKind::NK_AnimEditKind_Delete_Key;
					inv.t0 = c.t0;
					captureRemplacees(c.t0, inv); // (25/12/2026) l'undo suivant rend ces clés-là, au bit
					doDelete(c.t0);
					break;
				case NkAnimEditKind::NK_AnimEditKind_Move_Key:
					doMove(c.t0, c.t1);
					inv = c;
					inv.type = NkAnimEditKind::NK_AnimEditKind_Move_Key;
					inv.t0 = c.t1;
					inv.t1 = c.t0;
					break;
			}
			mUndo.PushBack(inv);
		}

	} // namespace anim
} // namespace nkentseu
