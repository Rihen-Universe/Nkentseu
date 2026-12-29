// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexWorkshop.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'atelier de textures sans son ecran (voir NkTexWorkshop.h).

#include "NKTexture/NkTexWorkshop.h"

#include "NKFileSystem/NkFile.h"
#include "NKMath/NkFunctions.h"
#include "NKTime/NkChrono.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sWithoutGroup = false;
		}

		void NkTexMutationWorkshop(bool active) {
			sWithoutGroup = active;
		}

		// ── COMMENCER ────────────────────────────────────────────────────────────
		bool NkTexWorkshop::Say(bool ok, const NkString &text) {
			message = text;
			refusal = !ok;
			return ok;
		}

		void NkTexWorkshop::SyncCanvas() {
			canvas = doc.Graph();
		}

		bool NkTexWorkshop::ChoosePreset(const char *model) {
			const NkTexPreset *m = NkTexFindPreset(model);
			NkString r;
			const bool ok = m && doc.Execute((NkString("modele ") + NkString(m->key)).CStr(), r);
			if (!ok)
				return Say(false, m ? r : NkString("ce modele n'existe pas."));
			open = true;
			path = NkString();
			mVersionFile = doc.Version(); // une matiere de la bibliotheque, intacte : rien a perdre
			SyncCanvas();
			return Say(true, NkString("Matière « ") + NkString(m->title) +
								 NkString(" » : change-la avec les boutons, une phrase ou ses nœuds."));
		}

		void NkTexWorkshop::NewBlank() {
			doc.Read("ajouter uniforme couleur couleur=#b4b4b4\nrelier couleur -> sortie.couleur");
			NkString r;
			doc.Execute("titre \"Ma matiere\"", r);
			open = true;
			path = NkString();
			mVersionFile = doc.Version();
			SyncCanvas();
			Say(true, NkString("Une matière grise : ajoute des nœuds, ou écris ce que tu veux."));
		}

		void NkTexWorkshop::Close() {
			Release();
			mWait = false;
			open = false;
			proposals.Clear(); // elles parlaient de la matiere qu'on quitte
		}

		// ── MODIFIER ─────────────────────────────────────────────────────────────
		bool NkTexWorkshop::Apply(const char *command) {
			NkString r;
			const bool ok = doc.Execute(command, r);
			if (ok)
				SyncCanvas();
			return Say(ok, ok ? NkString() : r);
		}

		bool NkTexWorkshop::ApplyCanvas() {
			NkString r;
			const bool ok = NkTexApplyDiff(doc, canvas, r);
			SyncCanvas(); // refusee ou non, la toile montre le document
			return Say(ok || r.Empty(), r);
		}

		void NkTexWorkshop::Grab() {
			if (mGesture)
				return;
			mGesture = true;
			if (!sWithoutGroup)
				doc.OpenBatch();
		}

		void NkTexWorkshop::Release() {
			if (!mGesture)
				return;
			mGesture = false;
			if (!sWithoutGroup)
				doc.CloseBatch();
		}

		bool NkTexWorkshop::Adjust(graph::NkNodeId n, const char *setting, const char *value) {
			const graph::NkNode *q = doc.Graph().Find(n);
			if (!q)
				return false;
			NkString v(value);
			bool bare = !v.Empty();
			for (usize i = 0; i < v.Length(); ++i)
				bare = bare && v[i] != ' ' && v[i] != ';';
			if (!bare)
				v = NkString("\"") + v + NkString("\"");
			return Apply(
				(NkString("regler ") + q->label + NkString(" ") + NkString(setting) + NkString("=") + v).CStr());
		}

		bool NkTexWorkshop::Undo() {
			Release();
			const bool ok = doc.Undo();
			SyncCanvas();
			return Say(ok, NkString(ok ? "Annulé." : "Rien à annuler."));
		}

		bool NkTexWorkshop::Redo() {
			Release();
			const bool ok = doc.Redo();
			SyncCanvas();
			return Say(ok, NkString(ok ? "Rétabli." : "Rien à rétablir."));
		}

		bool NkTexWorkshop::TakeProposal(uint32 rank) {
			Release();
			if (rank >= (uint32)proposals.Size())
				return Say(false, NkString("cette variante n'existe pas."));
			NkString e;
			if (!doc.Read(proposals[rank].document.CStr(), &e))
				return Say(false, NkString("Cette variante ne se relit pas : ") + e);
			open = true;
			SyncCanvas();
			return Say(true, NkString("Variante choisie : ") + proposals[rank].title);
		}

		// ── LES COULEURS ─────────────────────────────────────────────────────────
		uint32 NkTexWorkshop::Colors(NkVector<NkTexRampStop> &out) const {
			out.Clear();
			const graph::NkNode *n = doc.Graph().Find(doc.ColorNode());
			const graph::NkGraphValue *v =
				n ? doc.Graph().FindProp(n->id, n->type == NkString("rampe") ? "arrets" : "couleur") : nullptr;
			if (!v)
				return 0;
			if (n->type == NkString("rampe"))
				NkTexReadRamp(v->text.CStr(), out);
			else {
				NkTexRampStop a;
				if (NkTexReadColor(v->text.CStr(), a.c))
					out.PushBack(a);
			}
			return (uint32)out.Size();
		}

		bool NkTexWorkshop::SetColor(uint32 rank, const float32 lin[3]) {
			NkVector<NkTexRampStop> a;
			const graph::NkNodeId n = doc.ColorNode();
			if (rank >= Colors(a))
				return Say(false, NkString("cette matière n'a pas cette couleur."));
			for (int32 k = 0; k < 3; ++k)
				a[rank].c[k] = lin[k];
			if (doc.Graph().Find(n)->type == NkString("uniforme"))
				return Adjust(n, "couleur", NkTexWriteColor(a[0].c).CStr());
			NkString t;
			for (usize i = 0; i < a.Size(); ++i)
				t = t + NkString(i ? "; " : "") + NkTexWriteNumber(a[i].t) + NkString(" ") + NkTexWriteColor(a[i].c);
			return Adjust(n, "arrets", t.CStr());
		}

		// ── LE FICHIER ───────────────────────────────────────────────────────────
		bool NkTexWorkshop::Save(const char *file) {
			NkString t;
			doc.Write(t);
			if (!file || !*file || !NkFile::WriteAllText(file, t.CStr()))
				return Say(false, NkString("Enregistrement impossible : ") + NkString(file ? file : ""));
			path = NkString(file);
			mVersionFile = doc.Version();
			return Say(true, NkString("Enregistré : ") + path);
		}

		bool NkTexWorkshop::Open(const char *file) {
			if (!file || !NkFile::Exists(file))
				return Say(false, NkString("Fichier introuvable : ") + NkString(file ? file : ""));
			const NkString t = NkFile::ReadAllText(file);
			NkString e;
			if (t.Empty() || !doc.Read(t.CStr(), &e))
				return Say(false, NkString("Ce fichier n'est pas une matière : ") + (e.Empty() ? NkString(file) : e));
			open = true;
			path = NkString(file);
			proposals.Clear();
			(void)doc.SpreadOut(); // un fichier d'avant les reglages sur les noeuds
			mVersionFile = doc.Version();
			SyncCanvas();
			return Say(true, NkString("Ouvert : ") + path);
		}

		bool NkTexWorkshop::ExportToFolder(const char *folder, int32 size) {
			NkString r;
			const bool ok = doc.ExportToFolder(folder, size, r);
			return Say(ok, r);
		}

		// ── LA PHRASE ────────────────────────────────────────────────────────────
		void NkTexWorkshop::Ask(const char *sentence) {
			Release();
			mSentence = NkString(sentence);
			mAI = NkTexAISession();
			// A l'accueil, on cree : la matiere d'avant ne se melange pas a la nouvelle.
			mAI.Begin(doc, sentence, open ? NkTexAIMode::NK_TexAIMode_Auto : NkTexAIMode::NK_TexAIMode_Create);
			mWait = true;
			Say(true, NkString());
		}

		NkTexAIState NkTexWorkshop::ReceiveAnswer(const char *answer) {
			if (!mWait)
				return NkTexAIState::NK_TexAIState_Failure;
			const NkTexAIState e = mAI.Receive(answer);
			if (e == NkTexAIState::NK_TexAIState_Still)
				return e;
			mWait = false;
			NkString r;
			const bool place = e == NkTexAIState::NK_TexAIState_Finished && mAI.Apply(doc, r);
			if (place) {
				if (!open)
					path = NkString();
				open = true;
				SyncCanvas();
			}
			Say(place || mAI.AsksQuestion(),
				mAI.Message().Empty()
					? (place ? NkString("C'est fait.")
							 : NkString(
								   "Je n'ai rien pu faire de cette phrase : dis-la autrement, ou choisis un modèle."))
					: mAI.Message());
			return e;
		}

		bool NkTexWorkshop::SolveWithoutModel() {
			if (!mWait)
				return false;
			NkString p;
			mAI.Proposals(p);
			mAI.answersMax = 1; // personne ne corrigera
			return ReceiveAnswer(p.CStr()) == NkTexAIState::NK_TexAIState_Finished && !refusal;
		}

		// ── LES IMAGES ───────────────────────────────────────────────────────────
		void NkTexPixels::From(const NkTexImage &im, bool srgb, int32 side) {
			w = h = 0;
			if (!im.Valid())
				return;
			const int32 l = side > 0 && side < im.w ? side : im.w, ht = side > 0 && side < im.h ? side : im.h;
			px.Resize((usize)l * (usize)ht * 4u);
			for (int32 y = 0; y < ht; ++y)
				for (int32 x = 0; x < l; ++x) {
					// la moyenne des pixels couverts : une reduction par saut ferait scintiller un tissage
					const int32 x0 = x * im.w / l, x1 = (x + 1) * im.w / l, y0 = y * im.h / ht,
								y1 = (y + 1) * im.h / ht;
					uint8 *o = px.Data() + ((usize)y * (usize)l + (usize)x) * 4u;
					for (int32 k = 0; k < 3; ++k) {
						float32 s = 0.f;
						for (int32 j = y0; j < y1; ++j)
							for (int32 i = x0; i < x1; ++i)
								s += im.Channel(i, j, k);
						s /= (float32)((x1 - x0) * (y1 - y0));
						s = s < 0.f ? 0.f : s;
						s = srgb ? NkTexToSRGB(s) : s;
						o[k] = (uint8)(int32)((s > 1.f ? 1.f : s) * 255.f + 0.5f);
					}
					o[3] = 255;
				}
			w = l;
			h = ht;
		}

		void NkTexRenderWorker::Start() {
			if (mRun)
				return;
			mRun = true;
			mThread.Start([this](void *) {
				// Le fil de l'atelier tourne sur sa boucle.
				RunLoop();
			});
		}

		void NkTexRenderWorker::Stop() {
			if (!mRun)
				return;
			{
				threading::NkScopedLockMutex l(mLock);
				mEnd = true;
			}
			mWake.NotifyAll();
			mThread.Join();
			mRun = mEnd = false;
		}

		void NkTexRenderWorker::Request(const NkTexDocument &doc, const NkTexView &view) {
			if (doc.Version() == mWanted && view == mView)
				return;
			{
				threading::NkScopedLockMutex l(mLock);
				mGraph = doc.Graph();
				mTile = doc.Tile();
				mWanted = doc.Version();
				mView = view;
				++mTurn;
				mBusy = true;
			}
			Start();
			mWake.NotifyOne();
		}

		void NkTexRenderWorker::SetThumbnailSize(int32 side) {
			threading::NkScopedLockMutex l(mLock);
			if (side == sizeThumbnail)
				return;
			sizeThumbnail = side;
			if (mTurn) { // une matiere est deja montree
				++mTurn;
				mBusy = true;
				mWake.NotifyOne();
			}
		}

		bool NkTexRenderWorker::Receive(NkTexRenderResult &out) {
			threading::NkScopedLockMutex l(mLock);
			if (!mReady.Size())
				return false;
			out = mReady[0];
			mReady.Erase(mReady.Begin());
			return true;
		}

		void NkTexRenderWorker::LibraryThumbnails(int32 side) {
			if (mSideModels)
				return;
			{
				threading::NkScopedLockMutex l(mLock);
				mSideModels = side;
			}
			Start();
			mWake.NotifyOne();
		}

		bool NkTexRenderWorker::ReceivePreset(uint32 &index, NkTexPixels &out) {
			threading::NkScopedLockMutex l(mLock);
			if (mModelsRendered >= mModels.Size())
				return false;
			index = mModelsRendered++;
			out = mModels[index];
			mModels[index].px = NkVector<uint8>(); // l'hote l'a : elle n'est pas gardee deux fois
			return true;
		}

		void NkTexRenderWorker::CatalogThumbnails(int32 side) {
			if (mSideKinds)
				return;
			{
				threading::NkScopedLockMutex l(mLock);
				mSideKinds = side;
			}
			Start();
			mWake.NotifyOne();
		}

		bool NkTexRenderWorker::ReceiveKind(uint32 &index, NkTexPixels &out) {
			threading::NkScopedLockMutex l(mLock);
			if (mKindsRendered >= mKinds.Size())
				return false;
			index = mKindsRendered++;
			out = mKinds[index];
			mKinds[index].px = NkVector<uint8>();
			return true;
		}

		void NkTexRenderWorker::RunLoop() {
			for (;;) {
				graph::NkNodeGraph g;
				float32 tile = 1.f;
				uint32 version = 0, turn = 0;
				int32 side = 0, kind = 0, thumbnail = 0;
				NkTexView view;
				{
					threading::NkScopedLockMutex l(mLock);
					while (!mEnd && mTurn == mTaken && !(mSideModels && mModel < NkTexPresetCount()) &&
						   !(mSideKinds && mKind < NkTexKindCount())) {
						mBusy = false;
						mWake.Wait(l);
					}
					if (mEnd)
						return;
					if (mTurn != mTaken) {
						g = mGraph;
						tile = mTile;
						version = mWanted;
						view = mView;
						turn = mTaken = mTurn;
						thumbnail = sizeThumbnail;
					} else if (mSideKinds && mKind < NkTexKindCount())
						kind = mSideKinds;
					else
						side = mSideModels;
				}
				if (kind) { // un type de noeud, montre par lui-meme : le catalogue de l'editeur passe avant la
							// bibliotheque
					NkTexDocument d;
					NkTexMaps c;
					NkTexPixels p;
					graph::NkNodeId n = graph::NK_NODE_INVALID;
					if (NkTexKindExample(NkTexKindAt(mKind), d, n) && d.Compute(kind, c, nullptr, true))
						if (const NkTexImage *im = d.evaluator.ImageOf(n))
							p.From(*im,
								   im->channels >= 3 && !(NkString(NkTexKindAt(mKind).key) == NkString("normale")));
					threading::NkScopedLockMutex l(mLock);
					mKinds.PushBack(p);
					++mKind;
					continue;
				}
				if (side) { // un modele de la bibliotheque, puis on regarde a nouveau si la matiere a change
					NkTexDocument d;
					NkString r;
					NkTexMaps c;
					NkTexImage b;
					NkTexPixels p;
					if (d.Execute((NkString("modele ") + NkString(NkTexPresetAt(mModel).key)).CStr(), r) &&
						d.Compute(side * 2, c, &r) && NkTexSphere(c, side, 2.f, b))
						p.From(b, true);
					threading::NkScopedLockMutex l(mLock);
					mModels.PushBack(p);
					++mModel;
					continue;
				}
				auto Stale = [&]() {
					threading::NkScopedLockMutex l(mLock);
					return mEnd || mTurn != turn;
				};
				for (int32 pass = 0; pass < 2 && !Stale(); ++pass) {
					NkChrono t;
					NkTexRenderResult r;
					NkTexMaps c;
					NkTexImage im;
					NkTexEvaluator &k = pass ? mBig : mSmall;
					const int32 n = pass ? sizeFine : thumbnail;
					r.version = version;
					r.sketch = pass == 0;
					r.view = view;
					k.tileM = tile;
					if (k.Compute(g, n, c, &r.error, pass == 0 || view.node != graph::NK_NODE_INVALID)) {
						NkTexImage maps[NK_TEX_CHANNELS];
						for (uint32 q = 1; q < NK_TEX_CHANNELS; ++q) { // l'ORM rendue a ses trois cartes
							if (pass && (int32)q != view.map)
								continue; // la fine ne refait que celle qu'on regarde
							static const int32 kOr[NK_TEX_CHANNELS] = {
								0, 1, 2, 0, 0}; // rugosite : vert ; metal : bleu ; occlusion : rouge
							maps[q].Create(n, n, 1);
							for (int32 i = 0; i < n * n; ++i)
								maps[q].px[(usize)i] =
									q == 3 ? c.height.px[(usize)i] : c.orm.px[(usize)i * 3u + (usize)kOr[q]];
						}
						const NkTexImage *seen = view.map > 0 && view.map < (int32)NK_TEX_CHANNELS ? &maps[view.map]
												 : view.node != graph::NK_NODE_INVALID ? k.ImageOf(view.node)
																					   : &c.color;
						seen = seen && seen->Valid() ? seen : &c.color; // le noeud vu vient d'etre retire
						r.flat.From(*seen, seen->channels >= 3);
						if (NkTexRepeat(*seen, pass ? 510 : 192, 3, im))
							r.repeat.From(im, im.channels >= 3);
						for (uint32 q = 0; q < NK_TEX_CHANNELS && pass == 0; ++q)
							r.maps[q].From(q ? maps[q] : c.color, q == 0);
						if (NkTexSphere(c, pass ? 400 : 160, 2.f, im))
							r.object.From(im, true);
						for (uint32 i = 0; pass == 0 && i < g.RawNodeCount(); ++i) {
							const graph::NkNode *q = g.RawNodeAt(i);
							const NkTexImage *v = !q || !q->alive				  ? nullptr
												  : q->type == NkString("sortie") ? &c.color
																				  : k.ImageOf(q->id);
							if (!v || !v->Valid())
								continue;
							NkTexThumbnail vg;
							vg.node = q->id;
							vg.im.From(*v, v->channels >= 3);
							r.thumbnails.PushBack(vg);
						}
					}
					r.ms = (float32)t.Elapsed().ToMilliseconds();
					const bool failure = !r.error.Empty();
					threading::NkScopedLockMutex l(mLock);
					mReady.PushBack(r);
					if (failure)
						break;
				}
			}
		}

	} // namespace textures
} // namespace nkentseu
