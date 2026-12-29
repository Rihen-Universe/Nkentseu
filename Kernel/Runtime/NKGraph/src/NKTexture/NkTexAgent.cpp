// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexAgent.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// La conversation et la boucle de l'assistant des textures (voir NkTexAgent.h).

#include "NKTexture/NkTexAgent.h"

#include "NKCore/Text/NkSnprintf.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sWithoutCap = false;

			void Append(NkString &s, const char *a, const char *b = "", const char *c = "", const char *d = "",
						const char *e = "") {
				s.Append(a);
				s.Append(b);
				s.Append(c);
				s.Append(d);
				s.Append(e);
			}

			/// Les `n` premiers octets, sans couper une lettre accentuee.
			NkString Head(const NkString &t, usize n) {
				if (t.Length() <= n)
					return t;
				while (n > 0 && ((uint8)t[n] & 0xC0u) == 0x80u)
					--n;
				return NkString(t.CStr(), n);
			}

			/// Certains modeles ecrivent leur reflexion dans leur reponse : elle ne regarde pas l'utilisateur.
			NkString WithoutReflection(const NkString &t) {
				NkString o;
				NkString::SizeType p = 0;
				for (;;) {
					const NkString::SizeType a = t.Find("<think>", p);
					if (a == NkString::npos) {
						const NkString rest(t.CStr() + p);
						const NkString::SizeType f =
							p == 0 ? rest.Find("</think>", 0)
								   : NkString::npos; // la balise d'ouverture est parfois dans le gabarit
						o.Append(f == NkString::npos ? rest.CStr() : rest.CStr() + f + 8);
						return o;
					}
					o.Append(t.CStr() + p, a - p);
					const NkString::SizeType f = t.Find("</think>", a);
					if (f == NkString::npos)
						return o;
					p = f + 8;
				}
			}

			/// Le modele dit avoir fait quelque chose.
			bool Claims(const NkString &t) {
				const NkString n = NkTexNormalize(t.CStr());
				static const char *const k[] = {"j'ai ",		"j’ai ",		  "c'est fait",	  "c’est fait",
												"voila",		"est maintenant", "a ete ajoute", "a ete appliqu",
												"a ete modifi", "i have ",		  "i've ",		  "done"};
				for (const char *m : k)
					if (n.Find(m, 0) != NkString::npos)
						return true;
				return false;
			}
		} // namespace

		void NkTexMutationNoCap(bool active) {
			sWithoutCap = active;
		}

		void NkTexAgentInstruction(NkString &o) {
			o = NkString(
				"Tu es l'assistant des textures de NKCraft. Tu aides une personne à fabriquer une matière : les images "
				"d'une surface (couleur, relief, brillance), "
				"faites par un graphe de nœuds. Elle t'écrit librement : une demande, une question, une hésitation, "
				"une correction.\n\n"
				"Comment travailler :\n"
				"- Une QUESTION ou un avis (« pourquoi c'est si brillant ? ») : regarde avec tes outils, puis réponds. "
				"Ne change rien.\n"
				"- Une DEMANDE : agis avec les outils, autant de fois qu'il faut, puis regarde le résultat et corrige "
				"s'il ne ressemble pas à ce qu'elle veut. Fais tout ce qu'elle demande, et seulement cela.\n"
				"- Une CORRECTION (« non, plutôt comme avant ») : annuler défait d'un coup ta demande d'avant ; refais "
				"ensuite autrement.\n"
				"- Une matière neuve : pars de la plus proche de la bibliothèque et change-la ; si rien ne ressemble, "
				"construis-la avec creer_noeud.\n"
				"- Si c'est trop vague pour choisir, pose UNE question courte, ou propose des variantes.\n"
				"- Un outil REFUSÉ n'a rien changé : lis pourquoi, corrige et rappelle-le. N'invente ni nœud ni "
				"réglage : voir_graphe et catalogue les donnent.\n"
				"- Un son, une odeur, un mouvement ne sont pas une image fixe : dis que ce n'est pas possible.\n"
				"Quand tu as fini, réponds SANS appeler d'outil : une à trois phrases en français simple, qui disent "
				"ce qui a vraiment changé et ce qui n'a pas pu se faire. Jamais « fait » pour un refus, jamais de "
				"commandes dans ta réponse.\n\n"
				"Le graphe : le nœud « sortie » reçoit couleur, rugosite (0 brillant, 1 mat), metal (0 ou 1), hauteur "
				"(le relief) et occlusion. Les couleurs s'écrivent #rrggbb. "
				"Une couche est une matière posée par-dessus, qu'on enlève avec retirer.");
		}

		// ── LA CONVERSATION ──────────────────────────────────────────────────────
		void NkTexAgent::Say(NkTexAgentRole role, const NkString &text) {
			NkTexAgentMessage m;
			m.role = role;
			m.text = text;
			mCurrent.PushBack(m);
		}

		void NkTexAgent::DescribeState(NkString &o) const {
			o.Append("[État de l'atelier, pour toi seul]\n");
			if (!mA.open)
				o.Append("Aucune matière n'est ouverte : partir_de ou creer_noeud en commence une.\n");
			else {
				Append(o, "La matière ouverte : « ", mA.doc.Title().CStr(), " ». Ses nœuds :\n");
				NkString d;
				NkTexAIDescribe(mA.doc, d);
				if (d.Length() > 3200u) { // un grand graphe se resume : voir_graphe donne le reste
					d = NkString();
					NkTexAIDescribe(mA.doc, d, mSentence.CStr());
				}
				o.Append(d);
			}
			if (!mA.proposals.Empty()) {
				o.Append("Variantes que l'utilisateur a sous les yeux : ");
				for (usize i = 0; i < mA.proposals.Size(); ++i) {
					char b[16];
					NkSnprintf(b, sizeof(b), "%s%u. ", i ? ", " : "", (unsigned)i + 1u);
					Append(o, b, mA.proposals[i].title.CStr());
				}
				o.Append(".\n");
			}
			if (!context.Empty())
				Append(o, context.CStr(), "\n");
			if (!mReport.Empty())
				Append(o, "À la demande d'avant, tes outils ont donné : ", mReport.CStr(), "\n");
		}

		void NkTexAgent::Ask(const char *sentence) {
			if (mState != NkTexAgentState::NK_TexAgentState_Rest)
				Stop();
			mStale = mThread != nullptr; // on n'attend pas la fin de son calcul : la fenetre gelerait
			mA.Release();
			mSentence = NkString(sentence ? sentence : "");
			mAnswer = NkString();
			mIssue = NkTexAgentIssue::NK_TexAgentIssue_Nothing;
			mCurrent.Clear();
			mSteps.Clear();
			mFile.Clear();
			mDone.Clear();
			mRank = 0;
			mTurns = 0;
			mRelaunch = mRotateInRound = mOfNothing = false;
			mImage = NkString();
			NkString state;
			DescribeState(state);
			Say(NkTexAgentRole::NK_TexAgentRole_System, state);
			Say(NkTexAgentRole::NK_TexAgentRole_User, mSentence); // telle quelle
			Append(tools.speech, mSentence.CStr(), "\n");
			tools.Begin();
			mA.doc.OpenJob();
			mVersionOwn = mA.doc.Version();
			mState = NkTexAgentState::NK_TexAgentState_Model;
		}

		void NkTexAgent::Messages(NkVector<NkTexAgentMessage> &out) const {
			out.Clear();
			NkTexAgentMessage c;
			c.role = NkTexAgentRole::NK_TexAgentRole_System;
			NkTexAgentInstruction(c.text);
			usize total = c.text.Length();
			out.PushBack(c);
			usize current = 0;
			for (usize i = 0; i < mCurrent.Size(); ++i)
				current += mCurrent[i].text.Length();
			// les demandes passees, les plus recentes d'abord, dans la moitie de la place qui reste
			const usize place = budget > total + current ? (budget - total - current) / 2u : 0u;
			usize first = mPasses.Size(), taken = 0;
			while (first > 0 && mPasses.Size() - first < 8u) {
				const usize l = mPasses[first - 1].sentence.Length() + mPasses[first - 1].answer.Length();
				if (taken + l > place &&
					!(mPasses.Size() == first && l < 2000u)) // la derniere reste toujours : « non, plutot comme avant »
					break;
				taken += l;
				--first;
			}
			for (usize i = first; i < mPasses.Size(); ++i) {
				NkTexAgentMessage m;
				m.text = mPasses[i].sentence;
				out.PushBack(m);
				m.role = NkTexAgentRole::NK_TexAgentRole_Assistant;
				m.text = mPasses[i].answer.Empty() ? NkString("(interrompu)") : mPasses[i].answer;
				out.PushBack(m);
			}
			// la demande en cours : entiere, ou ses vieux resultats coupes ; une seule image, la derniere
			total += taken + current;
			usize results = 0, image = mCurrent.Size();
			for (usize i = 0; i < mCurrent.Size(); ++i) {
				results += mCurrent[i].nameTool.Empty() ? 0u : 1u;
				image = mCurrent[i].image.Empty() ? image : i;
			}
			for (usize i = 0; i < mCurrent.Size(); ++i) {
				NkTexAgentMessage m = mCurrent[i];
				if (!m.nameTool.Empty()) {
					if (results > 4u && total > budget && m.text.Length() > 200u) {
						total -= m.text.Length() - 200u;
						m.text =
							Head(m.text, 160u) + NkString("… (résultat ancien, coupé : redemande-le s'il te le faut)");
					}
					--results;
				}
				if (!m.image.Empty() && i != image) {
					m.image = NkString();
					m.text = NkString("(une image plus ancienne, retirée)");
				}
				out.PushBack(m);
			}
		}

		// ── LA REPONSE DU MODELE ─────────────────────────────────────────────────
		void NkTexAgent::Receive(const NkString &text, const NkVector<NkTexCall> &calls) {
			if (mState != NkTexAgentState::NK_TexAgentState_Model)
				return;
			++mTurns;
			const NkString own = WithoutReflection(text);
			NkString prose = own;
			mFile = calls;
			mRank = 0;
			mNative = !mFile.Empty();
			if (!mNative)
				NkTexCallsOfText(own.CStr(), mFile, prose);
			prose.Trim();
			NkTexAgentMessage m;
			m.role = NkTexAgentRole::NK_TexAgentRole_Assistant;
			m.text = own;
			if (mNative)
				m.calls = mFile;
			mCurrent.PushBack(m);
			if (!mFile.Empty()) {
				if (!prose.Empty()) { // « Je regarde d'abord le graphe. » : dit en chemin
					NkTexStep e;
					e.line = prose;
					mSteps.PushBack(e);
				}
				mState = NkTexAgentState::NK_TexAgentState_Tools;
				return;
			}
			const bool nothing = Changes() == 0;
			if (!mRelaunch && (prose.Empty() || (nothing && Claims(prose) && (mSteps.Empty() || Refusal())))) {
				mRelaunch = true;
				Say(NkTexAgentRole::NK_TexAgentRole_User,
					NkString(prose.Empty() ? "[message de l'application] Ta réponse est vide : réponds à la personne "
											 "en français, en une à trois phrases."
							 : mSteps.Size()
								 ? "[message de l'application] Tes outils ont été refusés : rien n'a changé. Corrige "
								   "et rappelle-les, ou dis franchement ce qui n'a pas pu se faire."
								 : "[message de l'application] Tu n'as appelé aucun outil : rien n'a changé. Appelle "
								   "maintenant les outils qu'il faut, ou dis franchement que rien n'a changé."));
				return; // le modele est rappele
			}
			if (prose.Empty())
				prose = NkString(nothing ? "Je n'ai rien changé." : "C'est fait.");
			Terminate(NkTexAgentIssue::NK_TexAgentIssue_Finished, prose);
		}

		void NkTexAgent::Fail(const NkString &error) {
			if (mState == NkTexAgentState::NK_TexAgentState_Rest)
				return;
			NkString r(error.Empty() ? NkString("Le modèle n'a pas répondu.") : error);
			if (Changes())
				r.Append(" Ce qui était déjà fait est resté ; Annuler le défait.");
			Terminate(NkTexAgentIssue::NK_TexAgentIssue_Failure, r);
		}

		void NkTexAgent::Stop() {
			if (mState == NkTexAgentState::NK_TexAgentState_Rest)
				return;
			Terminate(NkTexAgentIssue::NK_TexAgentIssue_Stop,
					  NkString(Changes() ? "Arrêté. Ce qui était déjà fait est resté ; Annuler le défait."
										 : "Arrêté : rien n'a changé."));
		}

		void NkTexAgent::Arrange() {
			const bool main = mA.doc.Version() != mVersionOwn; // l'utilisateur y a touche : ses places restent
			if (!mOfNothing || main || !Changes())
				return;
			const graph::NkNodeGraph &g = mA.doc.Graph();
			const graph::NkNodeId gray = mA.doc.FindNode("couleur");
			bool serves = !g.Find(gray);
			for (uint32 i = 0; i < g.LinkCount() && !serves; ++i)
				serves = g.LinkAt(i) && g.LinkAt(i)->fromNode == gray;
			NkString r;
			mA.doc.SetJobActing(true);
			if (!serves) // le gris du depart, que plus rien ne lit
				(void)mA.doc.Execute("retirer couleur", r);
			(void)mA.doc.Execute("ranger", r);
			mA.doc.SetJobActing(false);
		}

		void NkTexAgent::Terminate(NkTexAgentIssue issue, const NkString &answer) {
			mA.doc.SetJobActing(false);
			Arrange();
			mA.doc.CloseJob();
			mA.SyncCanvas();
			mIssue = issue;
			mAnswer = answer;
			mState = NkTexAgentState::NK_TexAgentState_Rest;
			mFile.Clear();
			mRank = 0;
			Turn t;
			t.sentence = mSentence;
			t.answer = answer;
			mPasses.PushBack(t);
			mReport = NkString();
			for (usize i = 0; i < mSteps.Size(); ++i)
				if (mSteps[i].change || mSteps[i].refusal)
					Append(mReport, mReport.Empty() ? "" : " ; ", mSteps[i].line.CStr());
			mReport = Head(mReport, 700u);
			mCurrent.Clear();
		}

		void NkTexAgent::Forget() {
			Stop();
			mStale = mThread != nullptr;
			mPasses.Clear();
			mSteps.Clear();
			mReport = mAnswer = mSentence = NkString();
			mIssue = NkTexAgentIssue::NK_TexAgentIssue_Nothing;
		}

		void NkTexAgent::Resume(const NkString &sentence, const NkString &answer) {
			Turn t;
			t.sentence = sentence;
			t.answer = answer;
			mPasses.PushBack(t);
		}

		uint32 NkTexAgent::Changes() const {
			uint32 n = 0;
			for (usize i = 0; i < mSteps.Size(); ++i)
				n += mSteps[i].change ? 1u : 0u;
			return n;
		}

		uint32 NkTexAgent::Refusal() const {
			uint32 n = 0;
			for (usize i = 0; i < mSteps.Size(); ++i)
				n += mSteps[i].refusal ? 1u : 0u;
			return n;
		}

		// ── LES OUTILS ───────────────────────────────────────────────────────────
		void NkTexAgent::Wait() {
			if (!mThread)
				return;
			mThread->Join();
			delete mThread;
			mThread = nullptr;
		}

		void NkTexAgent::Finish(const NkTexCall &ap, const NkTexEffect &effect) {
			mVersionOwn = mA.doc.Version();
			NkTexStep e;
			e.tool = ap.name;
			e.arguments = ap.arguments;
			e.result = effect.text;
			e.line = effect.line;
			e.refusal = !effect.ok;
			e.change = effect.change;
			mSteps.PushBack(e);
			NkTexAgentMessage m;
			m.nameTool = ap.name;
			m.text = effect.text;
			if (mNative) {
				m.role = NkTexAgentRole::NK_TexAgentRole_Tool;
				m.idCall = ap.id;
			} else { // un appel ecrit dans le texte : son resultat revient en texte
				m.role = NkTexAgentRole::NK_TexAgentRole_User;
				m.text = NkString("[résultat de l'outil ") + ap.name + NkString("]\n") + effect.text;
			}
			mCurrent.PushBack(m);
			if (!effect.image.Empty()) // un message a part : OpenAI ne prend pas d'image dans un resultat d'outil
				mImage = effect.image;
		}

		void NkTexAgent::Execute(const NkTexCall &ap) {
			// Le meme appel, sur la meme matiere, rendrait la meme chose.
			const NkString key = ap.name + NkString("|") + ap.arguments;
			Done *already = nullptr;
			for (usize i = 0; i < mDone.Size(); ++i)
				if (mDone[i].key == key && mDone[i].version == mA.doc.Version())
					already = &mDone[i];
			if (already) {
				++already->times;
				mRotateInRound = mRotateInRound || already->times > 3u;
				NkTexEffect e;
				e.ok = true;
				e.text = NkString("Tu as déjà fait exactement cet appel et rien n'a changé depuis : la réponse serait "
								  "la même. Appelle un autre outil, change les arguments, ou réponds à la personne.");
				e.line = NkString("Même appel que tout à l'heure : sauté");
				Finish(ap, e);
				return;
			}
			Done f;
			f.key = key;
			f.version = mA.doc.Version();
			f.times = 1u;
			mDone.PushBack(f);

			const bool main = mA.doc.Version() != mVersionOwn;
			mA.doc.SetJobActing(true);
			NkTexEffect e;
			const bool closed = !mA.open;
			const bool complete = tools.Call(ap.name.CStr(), ap.arguments.CStr(), e);
			const NkTexTool *o = NkTexFindTool(ap.name.CStr());
			mOfNothing = mOfNothing || (closed && mA.open && o && !(NkString(o->name) == NkString("partir_de")));
			mA.doc.SetJobActing(false);
			if (main)
				e.text =
					NkString("(L'utilisateur a changé la matière à la main pendant que tu travaillais.) ") + e.text;
			if (complete) {
				Finish(ap, e);
				return;
			}
			mInCalc = ap;
			mEffect = e;
			if (inPlace) {
				tools.Compute();
				tools.Conclude(mEffect);
				Finish(ap, mEffect);
				return;
			}
			mFinished.Store(false);
			mThread = new threading::NkThread([this](void *) {
				tools.Compute();
				mFinished.Store(true);
			});
		}

		bool NkTexAgent::Advance() {
			if (mState != NkTexAgentState::NK_TexAgentState_Tools ||
				mA.IsInGesture()) // l'utilisateur tire un curseur : son geste d'abord
				return false;
			if (mThread) {
				if (!mFinished.Load())
					return false;
				Wait();
				if (mStale) {
					mStale = false;
					return false;
				}
				tools.Conclude(mEffect);
				Finish(mInCalc, mEffect);
				++mRank;
				return true;
			}
			if (mRank < mFile.Size()) {
				const NkTexCall ap = mFile[mRank];
				if (mRotateInRound) { // les appels qui restent doivent avoir leur reponse, pas leur effet
					NkTexEffect e;
					e.text = NkString("non exécuté");
					Finish(ap, e);
				} else
					Execute(ap);
				if (!mThread)
					++mRank;
				return !mThread;
			}
			if (!mImage.Empty()) {
				NkTexAgentMessage m;
				m.text = NkString("[l'image du résultat]");
				m.image = mImage;
				mCurrent.PushBack(m);
				mImage = NkString();
			}
			mFile.Clear();
			mRank = 0;
			if ((mTurns >= turnsMax || mRotateInRound) && !sWithoutCap) {
				char b[240];
				NkSnprintf(b, sizeof(b), "Je m'arrête après %u étapes sans avoir fini.", (unsigned)mTurns);
				NkString r(mRotateInRound ? "Je m'arrête : je répétais la même action sans avancer." : b);
				r.Append(Changes()
							 ? " Ce qui est fait est resté ; Annuler le défait. Tu peux me dire la suite autrement."
							 : " Rien n'a changé. Dis-le-moi autrement, ou choisis un autre modèle.");
				Terminate(NkTexAgentIssue::NK_TexAgentIssue_Cap, r);
				return true;
			}
			mState = NkTexAgentState::NK_TexAgentState_Model;
			return true;
		}

	} // namespace textures
} // namespace nkentseu
