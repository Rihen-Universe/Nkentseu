// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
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
			bool sSansPlafond = false;

			void Ajout(NkString &s, const char *a, const char *b = "", const char *c = "", const char *d = "", const char *e = "") {
				s.Append(a);
				s.Append(b);
				s.Append(c);
				s.Append(d);
				s.Append(e);
			}
			/// Les `n` premiers octets, sans couper une lettre accentuee.
			NkString Debut(const NkString &t, usize n) {
				if (t.Length() <= n)
					return t;
				while (n > 0 && ((uint8)t[n] & 0xC0u) == 0x80u)
					--n;
				return NkString(t.CStr(), n);
			}
			/// Certains modeles ecrivent leur reflexion dans leur reponse : elle ne regarde pas l'utilisateur.
			NkString SansReflexion(const NkString &t) {
				NkString o;
				NkString::SizeType p = 0;
				for (;;) {
					const NkString::SizeType a = t.Find("<think>", p);
					if (a == NkString::npos) {
						const NkString reste(t.CStr() + p);
						const NkString::SizeType f = p == 0 ? reste.Find("</think>", 0) : NkString::npos; // la balise d'ouverture est parfois dans le gabarit
						o.Append(f == NkString::npos ? reste.CStr() : reste.CStr() + f + 8);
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
			bool Pretend(const NkString &t) {
				const NkString n = NkTexNormalise(t.CStr());
				static const char *const k[] = {"j'ai ", "j’ai ", "c'est fait", "c’est fait", "voila", "est maintenant", "a ete ajoute", "a ete appliqu", "a ete modifi", "i have ", "i've ", "done"};
				for (const char *m : k)
					if (n.Find(m, 0) != NkString::npos)
						return true;
				return false;
			}
		} // namespace

		void NkTexMutationSansPlafond(bool actif) {
			sSansPlafond = actif;
		}

		void NkTexAgentConsigne(NkString &o) {
			o = NkString("Tu es l'assistant des textures de NKCraft. Tu aides une personne à fabriquer une matière : les images d'une surface (couleur, relief, brillance), "
						 "faites par un graphe de nœuds. Elle t'écrit librement : une demande, une question, une hésitation, une correction.\n\n"
						 "Comment travailler :\n"
						 "- Une QUESTION ou un avis (« pourquoi c'est si brillant ? ») : regarde avec tes outils, puis réponds. Ne change rien.\n"
						 "- Une DEMANDE : agis avec les outils, autant de fois qu'il faut, puis regarde le résultat et corrige s'il ne ressemble pas à ce qu'elle veut. Fais tout ce qu'elle demande, et seulement cela.\n"
						 "- Une CORRECTION (« non, plutôt comme avant ») : annuler défait d'un coup ta demande d'avant ; refais ensuite autrement.\n"
						 "- Une matière neuve : pars de la plus proche de la bibliothèque et change-la ; si rien ne ressemble, construis-la avec creer_noeud.\n"
						 "- Si c'est trop vague pour choisir, pose UNE question courte, ou propose des variantes.\n"
						 "- Un outil REFUSÉ n'a rien changé : lis pourquoi, corrige et rappelle-le. N'invente ni nœud ni réglage : voir_graphe et catalogue les donnent.\n"
						 "- Un son, une odeur, un mouvement ne sont pas une image fixe : dis que ce n'est pas possible.\n"
						 "Quand tu as fini, réponds SANS appeler d'outil : une à trois phrases en français simple, qui disent ce qui a vraiment changé et ce qui n'a pas pu se faire. Jamais « fait » pour un refus, jamais de commandes dans ta réponse.\n\n"
						 "Le graphe : le nœud « sortie » reçoit couleur, rugosite (0 brillant, 1 mat), metal (0 ou 1), hauteur (le relief) et occlusion. Les couleurs s'écrivent #rrggbb. "
						 "Une couche est une matière posée par-dessus, qu'on enlève avec retirer.");
		}

		// ── LA CONVERSATION ──────────────────────────────────────────────────────
		void NkTexAgent::Dire(NkTexAgentRole role, const NkString &texte) {
			NkTexAgentMessage m;
			m.role = role;
			m.texte = texte;
			mCourant.PushBack(m);
		}

		void NkTexAgent::DecrireEtat(NkString &o) const {
			o.Append("[État de l'atelier, pour toi seul]\n");
			if (!mA.ouvert)
				o.Append("Aucune matière n'est ouverte : partir_de ou creer_noeud en commence une.\n");
			else {
				Ajout(o, "La matière ouverte : « ", mA.doc.Titre().CStr(), " ». Ses nœuds :\n");
				NkString d;
				NkTexIADecrire(mA.doc, d);
				if (d.Length() > 3200u) { // un grand graphe se resume : voir_graphe donne le reste
					d = NkString();
					NkTexIADecrire(mA.doc, d, mPhrase.CStr());
				}
				o.Append(d);
			}
			if (!mA.propositions.Empty()) {
				o.Append("Variantes que l'utilisateur a sous les yeux : ");
				for (usize i = 0; i < mA.propositions.Size(); ++i) {
					char b[16];
					NkSnprintf(b, sizeof(b), "%s%u. ", i ? ", " : "", (unsigned)i + 1u);
					Ajout(o, b, mA.propositions[i].titre.CStr());
				}
				o.Append(".\n");
			}
			if (!contexte.Empty())
				Ajout(o, contexte.CStr(), "\n");
			if (!mBilan.Empty())
				Ajout(o, "À la demande d'avant, tes outils ont donné : ", mBilan.CStr(), "\n");
		}

		void NkTexAgent::Demander(const char *phrase) {
			if (mEtat != NkTexAgentEtat::NK_REPOS)
				Arreter();
			mPerime = mFil != nullptr; // on n'attend pas la fin de son calcul : la fenetre gelerait
			mA.Lacher();
			mPhrase = NkString(phrase ? phrase : "");
			mReponse = NkString();
			mIssue = NkTexAgentIssue::NK_RIEN;
			mCourant.Clear();
			mEtapes.Clear();
			mFile.Clear();
			mFaits.Clear();
			mRang = 0;
			mTours = 0;
			mRelance = mTourneEnRond = mDeRien = false;
			mImage = NkString();
			NkString etat;
			DecrireEtat(etat);
			Dire(NkTexAgentRole::NK_SYSTEME, etat);
			Dire(NkTexAgentRole::NK_UTILISATEUR, mPhrase); // telle quelle
			Ajout(outils.parole, mPhrase.CStr(), "\n");
			outils.Commencer();
			mA.doc.OuvrirChantier();
			mVersionSienne = mA.doc.Version();
			mEtat = NkTexAgentEtat::NK_MODELE;
		}

		void NkTexAgent::Messages(NkVector<NkTexAgentMessage> &out) const {
			out.Clear();
			NkTexAgentMessage c;
			c.role = NkTexAgentRole::NK_SYSTEME;
			NkTexAgentConsigne(c.texte);
			usize total = c.texte.Length();
			out.PushBack(c);
			usize courant = 0;
			for (usize i = 0; i < mCourant.Size(); ++i)
				courant += mCourant[i].texte.Length();
			// les demandes passees, les plus recentes d'abord, dans la moitie de la place qui reste
			const usize place = budget > total + courant ? (budget - total - courant) / 2u : 0u;
			usize premier = mPasses.Size(), pris = 0;
			while (premier > 0 && mPasses.Size() - premier < 8u) {
				const usize l = mPasses[premier - 1].phrase.Length() + mPasses[premier - 1].reponse.Length();
				if (pris + l > place && !(mPasses.Size() == premier && l < 2000u)) // la derniere reste toujours : « non, plutot comme avant »
					break;
				pris += l;
				--premier;
			}
			for (usize i = premier; i < mPasses.Size(); ++i) {
				NkTexAgentMessage m;
				m.texte = mPasses[i].phrase;
				out.PushBack(m);
				m.role = NkTexAgentRole::NK_ASSISTANT;
				m.texte = mPasses[i].reponse.Empty() ? NkString("(interrompu)") : mPasses[i].reponse;
				out.PushBack(m);
			}
			// la demande en cours : entiere, ou ses vieux resultats coupes ; une seule image, la derniere
			total += pris + courant;
			usize resultats = 0, image = mCourant.Size();
			for (usize i = 0; i < mCourant.Size(); ++i) {
				resultats += mCourant[i].nomOutil.Empty() ? 0u : 1u;
				image = mCourant[i].image.Empty() ? image : i;
			}
			for (usize i = 0; i < mCourant.Size(); ++i) {
				NkTexAgentMessage m = mCourant[i];
				if (!m.nomOutil.Empty()) {
					if (resultats > 4u && total > budget && m.texte.Length() > 200u) {
						total -= m.texte.Length() - 200u;
						m.texte = Debut(m.texte, 160u) + NkString("… (résultat ancien, coupé : redemande-le s'il te le faut)");
					}
					--resultats;
				}
				if (!m.image.Empty() && i != image) {
					m.image = NkString();
					m.texte = NkString("(une image plus ancienne, retirée)");
				}
				out.PushBack(m);
			}
		}

		// ── LA REPONSE DU MODELE ─────────────────────────────────────────────────
		void NkTexAgent::Recevoir(const NkString &texte, const NkVector<NkTexAppel> &appels) {
			if (mEtat != NkTexAgentEtat::NK_MODELE)
				return;
			++mTours;
			const NkString propre = SansReflexion(texte);
			NkString prose = propre;
			mFile = appels;
			mRang = 0;
			mNatifs = !mFile.Empty();
			if (!mNatifs)
				NkTexAppelsDuTexte(propre.CStr(), mFile, prose);
			prose.Trim();
			NkTexAgentMessage m;
			m.role = NkTexAgentRole::NK_ASSISTANT;
			m.texte = propre;
			if (mNatifs)
				m.appels = mFile;
			mCourant.PushBack(m);
			if (!mFile.Empty()) {
				if (!prose.Empty()) { // « Je regarde d'abord le graphe. » : dit en chemin
					NkTexEtape e;
					e.ligne = prose;
					mEtapes.PushBack(e);
				}
				mEtat = NkTexAgentEtat::NK_OUTILS;
				return;
			}
			const bool rien = Changements() == 0;
			if (!mRelance && (prose.Empty() || (rien && Pretend(prose) && (mEtapes.Empty() || Refus())))) {
				mRelance = true;
				Dire(NkTexAgentRole::NK_UTILISATEUR, NkString(prose.Empty() ? "[message de l'application] Ta réponse est vide : réponds à la personne en français, en une à trois phrases."
																			: mEtapes.Size() ? "[message de l'application] Tes outils ont été refusés : rien n'a changé. Corrige et rappelle-les, ou dis franchement ce qui n'a pas pu se faire."
																			: "[message de l'application] Tu n'as appelé aucun outil : rien n'a changé. Appelle maintenant les outils qu'il faut, ou dis franchement que rien n'a changé."));
				return; // le modele est rappele
			}
			if (prose.Empty())
				prose = NkString(rien ? "Je n'ai rien changé." : "C'est fait.");
			Terminer(NkTexAgentIssue::NK_FINI, prose);
		}

		void NkTexAgent::Echouer(const NkString &erreur) {
			if (mEtat == NkTexAgentEtat::NK_REPOS)
				return;
			NkString r(erreur.Empty() ? NkString("Le modèle n'a pas répondu.") : erreur);
			if (Changements())
				r.Append(" Ce qui était déjà fait est resté ; Annuler le défait.");
			Terminer(NkTexAgentIssue::NK_ECHEC, r);
		}

		void NkTexAgent::Arreter() {
			if (mEtat == NkTexAgentEtat::NK_REPOS)
				return;
			Terminer(NkTexAgentIssue::NK_ARRETE, NkString(Changements() ? "Arrêté. Ce qui était déjà fait est resté ; Annuler le défait." : "Arrêté : rien n'a changé."));
		}

		void NkTexAgent::Ranger() {
			const bool main = mA.doc.Version() != mVersionSienne; // l'utilisateur y a touche : ses places restent
			if (!mDeRien || main || !Changements())
				return;
			const graph::NkNodeGraph &g = mA.doc.Graphe();
			const graph::NkNodeId gris = mA.doc.Trouve("couleur");
			bool sert = !g.Find(gris);
			for (uint32 i = 0; i < g.LinkCount() && !sert; ++i)
				sert = g.LinkAt(i) && g.LinkAt(i)->fromNode == gris;
			NkString r;
			mA.doc.ChantierAgit(true);
			if (!sert) // le gris du depart, que plus rien ne lit
				(void)mA.doc.Executer("retirer couleur", r);
			(void)mA.doc.Executer("ranger", r);
			mA.doc.ChantierAgit(false);
		}

		void NkTexAgent::Terminer(NkTexAgentIssue issue, const NkString &reponse) {
			mA.doc.ChantierAgit(false);
			Ranger();
			mA.doc.FermerChantier();
			mA.Suivre();
			mIssue = issue;
			mReponse = reponse;
			mEtat = NkTexAgentEtat::NK_REPOS;
			mFile.Clear();
			mRang = 0;
			Tour t;
			t.phrase = mPhrase;
			t.reponse = reponse;
			mPasses.PushBack(t);
			mBilan = NkString();
			for (usize i = 0; i < mEtapes.Size(); ++i)
				if (mEtapes[i].change || mEtapes[i].refus)
					Ajout(mBilan, mBilan.Empty() ? "" : " ; ", mEtapes[i].ligne.CStr());
			mBilan = Debut(mBilan, 700u);
			mCourant.Clear();
		}

		void NkTexAgent::Oublier() {
			Arreter();
			mPerime = mFil != nullptr;
			mPasses.Clear();
			mEtapes.Clear();
			mBilan = mReponse = mPhrase = NkString();
			mIssue = NkTexAgentIssue::NK_RIEN;
		}
		void NkTexAgent::Reprendre(const NkString &phrase, const NkString &reponse) {
			Tour t;
			t.phrase = phrase;
			t.reponse = reponse;
			mPasses.PushBack(t);
		}

		uint32 NkTexAgent::Changements() const {
			uint32 n = 0;
			for (usize i = 0; i < mEtapes.Size(); ++i)
				n += mEtapes[i].change ? 1u : 0u;
			return n;
		}
		uint32 NkTexAgent::Refus() const {
			uint32 n = 0;
			for (usize i = 0; i < mEtapes.Size(); ++i)
				n += mEtapes[i].refus ? 1u : 0u;
			return n;
		}

		// ── LES OUTILS ───────────────────────────────────────────────────────────
		void NkTexAgent::Attendre() {
			if (!mFil)
				return;
			mFil->Join();
			delete mFil;
			mFil = nullptr;
		}

		void NkTexAgent::Finir(const NkTexAppel &ap, const NkTexEffet &effet) {
			mVersionSienne = mA.doc.Version();
			NkTexEtape e;
			e.outil = ap.nom;
			e.arguments = ap.arguments;
			e.resultat = effet.texte;
			e.ligne = effet.ligne;
			e.refus = !effet.ok;
			e.change = effet.change;
			mEtapes.PushBack(e);
			NkTexAgentMessage m;
			m.nomOutil = ap.nom;
			m.texte = effet.texte;
			if (mNatifs) {
				m.role = NkTexAgentRole::NK_OUTIL;
				m.idAppel = ap.id;
			} else { // un appel ecrit dans le texte : son resultat revient en texte
				m.role = NkTexAgentRole::NK_UTILISATEUR;
				m.texte = NkString("[résultat de l'outil ") + ap.nom + NkString("]\n") + effet.texte;
			}
			mCourant.PushBack(m);
			if (!effet.image.Empty()) // un message a part : OpenAI ne prend pas d'image dans un resultat d'outil
				mImage = effet.image;
		}

		void NkTexAgent::Executer(const NkTexAppel &ap) {
			// Le meme appel, sur la meme matiere, rendrait la meme chose.
			const NkString cle = ap.nom + NkString("|") + ap.arguments;
			Fait *deja = nullptr;
			for (usize i = 0; i < mFaits.Size(); ++i)
				if (mFaits[i].cle == cle && mFaits[i].version == mA.doc.Version())
					deja = &mFaits[i];
			if (deja) {
				++deja->fois;
				mTourneEnRond = mTourneEnRond || deja->fois > 3u;
				NkTexEffet e;
				e.ok = true;
				e.texte = NkString("Tu as déjà fait exactement cet appel et rien n'a changé depuis : la réponse serait la même. Appelle un autre outil, change les arguments, ou réponds à la personne.");
				e.ligne = NkString("Même appel que tout à l'heure : sauté");
				Finir(ap, e);
				return;
			}
			Fait f;
			f.cle = cle;
			f.version = mA.doc.Version();
			f.fois = 1u;
			mFaits.PushBack(f);

			const bool main = mA.doc.Version() != mVersionSienne;
			mA.doc.ChantierAgit(true);
			NkTexEffet e;
			const bool ferme = !mA.ouvert;
			const bool complet = outils.Appeler(ap.nom.CStr(), ap.arguments.CStr(), e);
			const NkTexOutil *o = NkTexTrouveOutil(ap.nom.CStr());
			mDeRien = mDeRien || (ferme && mA.ouvert && o && !(NkString(o->nom) == NkString("partir_de")));
			mA.doc.ChantierAgit(false);
			if (main)
				e.texte = NkString("(L'utilisateur a changé la matière à la main pendant que tu travaillais.) ") + e.texte;
			if (complet) {
				Finir(ap, e);
				return;
			}
			mEnCalcul = ap;
			mEffet = e;
			if (surPlace) {
				outils.Calculer();
				outils.Conclure(mEffet);
				Finir(ap, mEffet);
				return;
			}
			mFini.Store(false);
			mFil = new threading::NkThread([this](void *) {
				outils.Calculer();
				mFini.Store(true);
			});
		}

		bool NkTexAgent::Avancer() {
			if (mEtat != NkTexAgentEtat::NK_OUTILS || mA.EnGeste()) // l'utilisateur tire un curseur : son geste d'abord
				return false;
			if (mFil) {
				if (!mFini.Load())
					return false;
				Attendre();
				if (mPerime) {
					mPerime = false;
					return false;
				}
				outils.Conclure(mEffet);
				Finir(mEnCalcul, mEffet);
				++mRang;
				return true;
			}
			if (mRang < mFile.Size()) {
				const NkTexAppel ap = mFile[mRang];
				if (mTourneEnRond) { // les appels qui restent doivent avoir leur reponse, pas leur effet
					NkTexEffet e;
					e.texte = NkString("non exécuté");
					Finir(ap, e);
				} else
					Executer(ap);
				if (!mFil)
					++mRang;
				return !mFil;
			}
			if (!mImage.Empty()) {
				NkTexAgentMessage m;
				m.texte = NkString("[l'image du résultat]");
				m.image = mImage;
				mCourant.PushBack(m);
				mImage = NkString();
			}
			mFile.Clear();
			mRang = 0;
			if ((mTours >= toursMax || mTourneEnRond) && !sSansPlafond) {
				char b[240];
				NkSnprintf(b, sizeof(b), "Je m'arrête après %u étapes sans avoir fini.", (unsigned)mTours);
				NkString r(mTourneEnRond ? "Je m'arrête : je répétais la même action sans avancer." : b);
				r.Append(Changements() ? " Ce qui est fait est resté ; Annuler le défait. Tu peux me dire la suite autrement." : " Rien n'a changé. Dis-le-moi autrement, ou choisis un autre modèle.");
				Terminer(NkTexAgentIssue::NK_PLAFOND, r);
				return true;
			}
			mEtat = NkTexAgentEtat::NK_MODELE;
			return true;
		}

	} // namespace textures
} // namespace nkentseu
