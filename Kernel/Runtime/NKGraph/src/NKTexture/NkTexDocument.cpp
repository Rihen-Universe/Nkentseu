// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexDocument.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Les commandes du document de texture (voir NkTexDocument.h).

#include "NKTexture/NkTexDocument.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKFileSystem/NkFile.h"
#include "NKImage/Core/NkImage.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace textures {

		using graph::NkGraphValue;
		using graph::NkNode;
		using graph::NkNodeGraph;
		using graph::NkNodeId;
		using graph::NkSocketDir;

		namespace {
			constexpr uint32 kHistoriqueMax = 100;

			bool Est(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}
			void Ajout(NkString &s, const char *a, const char *b = "", const char *c = "", const char *d = "", const char *e = "") {
				s.Append(a);
				s.Append(b);
				s.Append(c);
				s.Append(d);
				s.Append(e);
			}
			int32 Longueur(const char *s) {
				int32 n = 0;
				while (s[n])
					++n;
				return n;
			}
			/// Distance d'edition, bornee a 23 lettres : pour « vouliez-vous dire ».
			int32 Distance(const char *a, const char *b) {
				const int32 n = Longueur(a), m = Longueur(b);
				if (n > 23 || m > 23)
					return 99;
				int32 l[24];
				for (int32 j = 0; j <= m; ++j)
					l[j] = j;
				for (int32 i = 1; i <= n; ++i) {
					int32 diag = l[0];
					l[0] = i;
					for (int32 j = 1; j <= m; ++j) {
						const int32 haut = l[j], sub = diag + (a[i - 1] == b[j - 1] ? 0 : 1);
						int32 v = haut + 1 < l[j - 1] + 1 ? haut + 1 : l[j - 1] + 1;
						l[j] = v < sub ? v : sub;
						diag = haut;
					}
				}
				return l[m];
			}
			void Proposer(NkString &rep, const char *voulu, const char *const *noms, uint32 n) {
				int32 mieux = 99;
				uint32 q = 0;
				for (uint32 i = 0; i < n; ++i) {
					const int32 d = Distance(voulu, noms[i]);
					if (d < mieux) {
						mieux = d;
						q = i;
					}
				}
				if (mieux <= 3 && mieux < Longueur(voulu))
					Ajout(rep, " Vouliez-vous dire « ", noms[q], " » ?");
				rep.Append(" Permis : ");
				for (uint32 i = 0; i < n; ++i)
					Ajout(rep, i ? ", " : "", noms[i]);
				rep.Append(".");
			}
			/// Un nom de noeud : lettres, chiffres, soulignes.
			NkString NomPropre(const char *s) {
				const NkString n = NkTexNormalise(s);
				NkString o;
				for (const char *p = n.CStr(); *p; ++p)
					o.Append(((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) ? *p : '_');
				return o;
			}
			NkString Guillemets(const char *s) {
				NkString o("\"");
				for (; *s; ++s)
					o.Append(*s == '"' ? '\'' : (*s == '\n' ? ' ' : *s));
				o.Append('"');
				return o;
			}
			const NkTexNature *NatureDe(const NkNode *n) {
				return n ? NkTexTrouveNature(n->type.CStr()) : nullptr;
			}
			graph::NkTypeId Type(const NkNodeGraph &g, const char *nom) {
				return g.FindType(nom);
			}
			void Attente(NkString &rep, const NkTexReglage &r) {
				switch (r.genre) {
					case NkTexGenre::NK_REEL:
					case NkTexGenre::NK_ENTIER:
						Ajout(rep, r.genre == NkTexGenre::NK_ENTIER ? "un entier de " : "un nombre de ", NkTexEcrireNombre(r.mini).CStr(), " a ",
							  NkTexEcrireNombre(r.maxi).CStr());
						break;
					case NkTexGenre::NK_CHOIX: Ajout(rep, "un mot parmi ", r.texte); break;
					case NkTexGenre::NK_COULEUR: rep.Append("une couleur #rrggbb"); break;
					case NkTexGenre::NK_RAMPE: rep.Append("une rampe « 0 #101010; 1 #ffffff »"); break;
					case NkTexGenre::NK_TEXTE: rep.Append("un texte entre guillemets"); break;
				}
			}
			void Defauts(const NkTexReglage &r, NkString &o) {
				if (r.genre == NkTexGenre::NK_REEL || r.genre == NkTexGenre::NK_ENTIER) {
					o = NkTexEcrireNombre(r.defaut);
					return;
				}
				for (const char *p = r.texte ? r.texte : ""; *p && !(r.genre == NkTexGenre::NK_CHOIX && *p == '|'); ++p)
					o.Append(*p);
			}
		} // namespace

		// ── NOMBRES ──────────────────────────────────────────────────────────────
		bool NkTexLireNombre(const char *s, float32 &out) {
			if (!s)
				return false;
			while (*s == ' ')
				++s;
			const bool neg = *s == '-';
			if (*s == '-' || *s == '+')
				++s;
			float64 m = 0.0, div = 1.0;
			bool chiffre = false, point = false;
			for (; *s; ++s) {
				if (*s >= '0' && *s <= '9') {
					chiffre = true;
					m = m * 10.0 + (float64)(*s - '0');
					if (point)
						div *= 10.0;
				} else if ((*s == '.' || *s == ',') && !point)
					point = true;
				else
					break;
			}
			if (*s == '%' && chiffre) {
				div *= 100.0;
				++s;
			}
			if (!chiffre || *s)
				return false;
			out = (float32)((neg ? -m : m) / div);
			return true;
		}
		NkString NkTexEcrireNombre(float32 v) {
			char b[64];
			for (int32 p = 0; p <= 9; ++p) { // le plus court qui se relit a l'identique
				NkSnprintf(b, sizeof(b), "%.*f", (int)p, (double)v);
				float32 w = 0.f;
				if (NkTexLireNombre(b, w) && w == v)
					break;
			}
			return NkString(Est(b, "-0") ? "0" : b);
		}

		// ── LES MOTS D'UNE LIGNE ─────────────────────────────────────────────────
		/// Les mots, guillemets respectes ; « a = b », « a=b » et « a=b, » se valent ; la
		/// fleche (-> ou →) disparait.
		struct NkTexDocument::Mots {
				NkVector<NkString> nu;			///< les mots sans « = », dans l'ordre
				NkVector<NkString> cle, valeur; ///< les reglages

				void Lire(const char *p) {
					NkVector<NkString> t;
					NkVector<uint8> cite;
					while (*p) {
						while (*p == ' ' || *p == '\t' || *p == '\r')
							++p;
						if (!*p)
							break;
						NkString m;
						uint8 q = 0;
						while (*p && *p != ' ' && *p != '\t' && *p != '\r') {
							if (*p == '"') {
								q = 1;
								for (++p; *p && *p != '"'; ++p)
									m.Append(*p);
								if (*p)
									++p;
							} else if (*p == ',' && (!p[1] || p[1] == ' '))
								++p; // la virgule qu'un modele met entre deux reglages
							else if (*p == '=' && !m.Empty() && p[1] != ' ' && p[1]) {
								m.Append(*p++);
							} else
								m.Append(*p++);
						}
						if (m.Empty() && !q)
							continue;
						if (!q && (Est(m.CStr(), "->") || Est(m.CStr(), "=>") || Est(m.CStr(), "\xE2\x86\x92") || Est(m.CStr(), "vers")))
							continue;
						t.PushBack(m);
						cite.PushBack(q);
					}
					for (usize i = 0; i < t.Size(); ++i) {
						const char *s = t[i].CStr();
						int32 e = 0;
						while (s[e] && s[e] != '=')
							++e;
						if (s[e] == '=' && (e || cle.Size() || nu.Size())) {
							NkString k = e ? NkString(s, (usize)e) : NkString();
							NkString v(s + e + 1);
							if (!e && nu.Size()) { // « echelle = 8 » : la cle est le mot d'avant
								k = nu[nu.Size() - 1];
								nu.PopBack();
							}
							if (v.Empty() && !cite[i] && i + 1 < t.Size())
								v = t[++i];
							cle.PushBack(k);
							valeur.PushBack(v);
						} else if (cle.Size() && !cite[i] && (s[0] == '#' || s[0] == ';' || (s[0] >= '0' && s[0] <= '9'))) {
							// « arrets=0 #000; 1 #fff » sans guillemets : la suite de la valeur
							valeur[valeur.Size() - 1].Append(" ");
							valeur[valeur.Size() - 1].Append(t[i]);
						} else
							nu.PushBack(t[i]);
					}
				}
				const char *Nu(uint32 i) const {
					return i < nu.Size() ? nu[i].CStr() : "";
				}
		};

		// ── LE DOCUMENT ──────────────────────────────────────────────────────────
		NkTexDocument::NkTexDocument() {
			Nouveau();
			mPasse.Clear();
		}
		void NkTexDocument::Nouveau() {
			mE = Etat();
			mE.titre = NkString("Texture");
			const graph::NkTypeId gris = mE.g.RegisterType(NK_TT_GRIS), coul = mE.g.RegisterType(NK_TT_COULEUR);
			mE.g.RegisterType(NK_TT_REEL);
			mE.g.RegisterType(NK_TT_TEXTE);
			mE.g.AllowConversion(gris, coul);
			mE.g.AllowConversion(coul, gris);
			AjouterNoeud(*NkTexTrouveNature("sortie"), "sortie");
			++mVersion;
		}

		NkNodeId NkTexDocument::Trouve(const char *nom) const {
			const NkString v = NomPropre(nom);
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				if (n && n->alive && Est(n->label.CStr(), v.CStr()))
					return n->id;
			}
			return graph::NK_NODE_INVALID;
		}
		NkNodeId NkTexDocument::Exiger(const char *nom, NkString &rep) const {
			const NkNodeId n = Trouve(nom);
			if (n != graph::NK_NODE_INVALID)
				return n;
			Ajout(rep, "aucun noeud nomme « ", nom, " ».");
			NkVector<const char *> noms;
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i)
				if (const NkNode *q = mE.g.RawNodeAt(i))
					if (q->alive)
						noms.PushBack(q->label.CStr());
			Proposer(rep, NomPropre(nom).CStr(), noms.Data(), (uint32)noms.Size());
			return n;
		}

		NkNodeId NkTexDocument::AjouterNoeud(const NkTexNature &nat, const char *nom) {
			const NkNodeId id = mE.g.AddNode(nat.cle, nom);
			for (uint32 i = 0; i < nat.nEntrees; ++i)
				mE.g.AddSocket(id, nat.entrees[i].nom, Type(mE.g, nat.entrees[i].couleur ? NK_TT_COULEUR : NK_TT_GRIS), NkSocketDir::Input);
			for (uint32 i = 0; i < nat.nSorties; ++i)
				mE.g.AddSocket(id, nat.sorties[i].nom, Type(mE.g, nat.sorties[i].couleur ? NK_TT_COULEUR : NK_TT_GRIS), NkSocketDir::Output);
			return id;
		}

		bool NkTexDocument::PoserReglage(NkNodeId id, const char *nomBrut, const char *valeur, NkString &rep) {
			const NkNode *n = mE.g.Find(id);
			const NkTexNature *nat = NatureDe(n);
			NkString nom = NkTexNormalise(nomBrut);
			if (Est(nom.CStr(), "seed"))
				nom = NkString("graine");
			// « echelle » vaut pour les deux sens
			static const char *const kPaires[][3] = {{"echelle", "echelle_x", "echelle_y"}, {"scale", "echelle_x", "echelle_y"}, {"fils", "fils_x", "fils_y"}, {"repeter", "repeter_x", "repeter_y"}};
			for (auto &p : kPaires)
				if (Est(nom.CStr(), p[0]) && nat->TrouveReglage(p[0]) < 0 && nat->TrouveReglage(p[1]) >= 0)
					return PoserReglage(id, p[1], valeur, rep) && PoserReglage(id, p[2], valeur, rep);

			const int32 k = nat->TrouveReglage(nom.CStr());
			if (k >= 0) {
				const NkTexReglage &r = nat->reglages[k];
				auto Refus = [&]() {
					Ajout(rep, "le reglage ", r.nom, " de ", n->label.CStr(), " attend ");
					Attente(rep, r);
					Ajout(rep, " (recu « ", valeur, " »).");
					return false;
				};
				if (r.genre == NkTexGenre::NK_REEL || r.genre == NkTexGenre::NK_ENTIER) {
					float32 v = 0.f;
					if (!NkTexLireNombre(valeur, v) || v < r.mini || v > r.maxi || (r.genre == NkTexGenre::NK_ENTIER && v != math::NkFloor(v)))
						return Refus();
					return mE.g.SetProp(id, r.nom, graph::NkValueReal(Type(mE.g, NK_TT_REEL), v));
				}
				NkString v(valeur);
				float32 c[3];
				if (r.genre == NkTexGenre::NK_CHOIX) {
					v = NkTexNormalise(valeur);
					bool ok = false;
					NkString mot;
					for (const char *p = r.texte;; ++p) {
						if (*p && *p != '|') {
							mot.Append(*p);
							continue;
						}
						ok = ok || Est(mot.CStr(), v.CStr());
						mot = NkString();
						if (!*p)
							break;
					}
					if (!ok)
						return Refus();
				} else if (r.genre == NkTexGenre::NK_COULEUR) {
					if (!NkTexLireCouleur(valeur, c))
						return Refus();
					v = NkTexEcrireCouleur(c);
				} else if (r.genre == NkTexGenre::NK_RAMPE) {
					NkVector<NkTexArret> a;
					NkString e;
					if (!NkTexLireRampe(valeur, a, &e)) {
						Ajout(rep, n->label.CStr(), ".", r.nom, " : ", e.CStr());
						return false;
					}
					v = NkString(); // forme canonique
					for (usize i = 0; i < a.Size(); ++i)
						Ajout(v, i ? "; " : "", NkTexEcrireNombre(a[i].t).CStr(), " ", NkTexEcrireCouleur(a[i].c).CStr());
				}
				return mE.g.SetProp(id, r.nom, graph::NkValueText(Type(mE.g, NK_TT_TEXTE), v.CStr()));
			}

			const int32 en = nat->TrouveEntree(nom.CStr());
			if (en >= 0) { // la constante d'une entree libre
				const int32 s = n->FindSocket(nom.CStr(), NkSocketDir::Input);
				if (mE.g.IncomingOf(id, s)) {
					Ajout(rep, "l'entree ", nom.CStr(), " de ", n->label.CStr(), " est reliee : la delier d'abord (« delier ");
					Ajout(rep, n->label.CStr(), ".", nom.CStr(), " »).");
					return false;
				}
				float32 v = 0.f, c[3];
				if (NkTexLireNombre(valeur, v) && v >= 0.f && v <= 1.f)
					return mE.g.SetSocketDefault(id, nom.CStr(), NkSocketDir::Input, graph::NkValueReal(Type(mE.g, NK_TT_GRIS), v));
				if (nat->entrees[en].couleur && NkTexLireCouleur(valeur, c))
					return mE.g.SetSocketDefault(id, nom.CStr(), NkSocketDir::Input, graph::NkValueVec(Type(mE.g, NK_TT_COULEUR), c, 3));
				Ajout(rep, "l'entree ", nom.CStr(), " de ", n->label.CStr(), nat->entrees[en].couleur ? " attend un nombre de 0 a 1, ou une couleur #rrggbb" : " attend un nombre de 0 a 1");
				Ajout(rep, " (recu « ", valeur, " »).");
				return false;
			}
			Ajout(rep, n->label.CStr(), " (", nat->cle, ") n'a pas de reglage « ", nomBrut);
			rep.Append(" ».");
			NkVector<const char *> noms;
			for (uint32 i = 0; i < nat->nReglages; ++i)
				noms.PushBack(nat->reglages[i].nom);
			for (uint32 i = 0; i < nat->nEntrees; ++i)
				noms.PushBack(nat->entrees[i].nom);
			Proposer(rep, nom.CStr(), noms.Data(), (uint32)noms.Size());
			return false;
		}

		bool NkTexDocument::Relier(const char *de, const char *vers, NkString &rep) {
			auto Couper = [](const char *s, NkString &a, NkString &b) {
				a = b = NkString();
				bool p = false;
				for (; *s; ++s)
					if (*s == '.' && !p)
						p = true;
					else
						(p ? b : a).Append(*s);
				b = NkTexNormalise(b.CStr());
			};
			NkString na, sa, nb, eb;
			Couper(de, na, sa);
			Couper(vers, nb, eb);
			const NkNodeId a = Exiger(na.CStr(), rep);
			if (a == graph::NK_NODE_INVALID)
				return false;
			const NkNodeId b = Exiger(nb.CStr(), rep);
			if (b == graph::NK_NODE_INVALID)
				return false;
			const NkTexNature *A = NatureDe(mE.g.Find(a)), *B = NatureDe(mE.g.Find(b));
			if (!A->nSorties) {
				Ajout(rep, na.CStr(), " n'a pas de sortie : le lien va d'un motif VERS la sortie (« relier autre -> ", na.CStr(), ".couleur »).");
				return false;
			}
			if (!B->nEntrees) {
				Ajout(rep, nb.CStr(), " (", B->cle, ") n'a pas d'entree : il produit une image, il n'en lit pas.");
				return false;
			}
			if (sa.Empty())
				sa = NkString(A->sorties[0].nom);
			if (A->TrouveSortie(sa.CStr()) < 0) {
				Ajout(rep, na.CStr(), " n'a pas de sortie « ", sa.CStr(), " ».");
				const char *noms[NK_TEX_SORTIES_MAX] = {};
				for (uint32 i = 0; i < A->nSorties; ++i)
					noms[i] = A->sorties[i].nom;
				Proposer(rep, sa.CStr(), noms, A->nSorties);
				return false;
			}
			if (eb.Empty()) { // la premiere entree libre
				eb = NkString(B->entrees[0].nom);
				for (uint32 i = B->nEntrees; i-- > 0;)
					if (!mE.g.IncomingOf(b, mE.g.Find(b)->FindSocket(B->entrees[i].nom, NkSocketDir::Input)))
						eb = NkString(B->entrees[i].nom);
			}
			if (B->TrouveEntree(eb.CStr()) < 0) {
				Ajout(rep, nb.CStr(), " n'a pas d'entree « ", eb.CStr(), " ».");
				const char *noms[NK_TEX_ENTREES_MAX] = {};
				for (uint32 i = 0; i < B->nEntrees; ++i)
					noms[i] = B->entrees[i].nom;
				Proposer(rep, eb.CStr(), noms, B->nEntrees);
				return false;
			}
			const graph::NkLinkError e = mE.g.Connect(a, sa.CStr(), b, eb.CStr());
			if (e != graph::NkLinkError::Ok) {
				if (e == graph::NkLinkError::WouldCycle || e == graph::NkLinkError::SameNode)
					Ajout(rep, "lien refuse : ", nb.CStr(), " nourrit deja ", na.CStr(), " ; un graphe de texture ne boucle pas.");
				else
					Ajout(rep, "lien refuse : ", graph::NkLinkErrorName(e));
				return false;
			}
			Ajout(rep, na.CStr(), ".", sa.CStr(), " -> ", nb.CStr());
			Ajout(rep, ".", eb.CStr());
			return true;
		}

		// ── LES VERBES ───────────────────────────────────────────────────────────
		namespace {
			const char *const kVerbes[] = {"ajouter", "retirer", "relier", "delier", "regler", "remplacer", "dupliquer", "grouper", "degrouper", "renommer",
										   "placer", "ranger", "titre", "taille", "tuile", "annuler", "retablir", "lire", "noeuds", "decrire", "erreurs",
										   "mesurer", "apercu", "modeles", "modele", "nouveau", "variante", "palette", "exporter", "appliquer"};
			constexpr uint32 kNbVerbes = (uint32)(sizeof(kVerbes) / sizeof(kVerbes[0]));
			/// Ce qu'un modele (ou une habitude) ecrit a la place.
			const char *const kAlias[][2] = {{"noeud", "ajouter"}, {"creer", "ajouter"}, {"add", "ajouter"}, {"supprimer", "retirer"}, {"effacer", "retirer"}, {"remove", "retirer"},
											 {"lien", "relier"}, {"lier", "relier"}, {"connecter", "relier"}, {"connect", "relier"}, {"deconnecter", "delier"}, {"modifier", "regler"},
											 {"changer", "regler"}, {"set", "regler"}, {"undo", "annuler"}, {"redo", "retablir"}, {"refaire", "retablir"}, {"copier", "dupliquer"}};
		} // namespace

		bool NkTexDocument::Executer(const char *ligne, NkString &rep) {
			rep = NkString();
			const char *p = ligne ? ligne : "";
			while (*p == ' ' || *p == '\t')
				++p;
			if (!*p || *p == '#' || *p == '\r')
				return true;
			Mots m;
			m.Lire(p);
			if (!m.nu.Size()) {
				rep = NkString("une commande commence par un verbe.");
				Proposer(rep, "", kVerbes, kNbVerbes);
				return false;
			}
			NkString v = NkTexNormalise(m.nu[0].CStr());
			for (auto &a : kAlias)
				if (Est(v.CStr(), a[0]))
					v = NkString(a[1]);
			NkVector<NkString> reste;
			for (usize i = 1; i < m.nu.Size(); ++i)
				reste.PushBack(m.nu[i]);
			m.nu = reste;

			if (Est(v.CStr(), "annuler") || Est(v.CStr(), "retablir")) {
				const bool ann = Est(v.CStr(), "annuler");
				const bool ok = ann ? Annuler() : Retablir();
				rep = NkString(ok ? (ann ? "annule" : "retabli") : (ann ? "rien a annuler" : "rien a retablir"));
				return ok;
			}
			const Etat avant = mE;
			bool change = false;
			if (!Verbe(v, m, rep, change)) {
				mE = avant; // un refus ne laisse RIEN derriere lui, meme a moitie fait
				return false;
			}
			if (change) {
				++mVersion;
				if (mLot)
					mLotChange = true;
				else {
					mPasse.PushBack(avant);
					if (mPasse.Size() > kHistoriqueMax)
						mPasse.Erase(mPasse.Begin());
					mFutur.Clear();
				}
			}
			return true;
		}

		void NkTexDocument::OuvrirLot() {
			if (!mLot++) {
				mAvantLot = mE;
				mLotChange = false;
			}
		}
		void NkTexDocument::FermerLot() {
			if (!mLot || --mLot || !mLotChange)
				return;
			mPasse.PushBack(mAvantLot);
			if (mPasse.Size() > kHistoriqueMax)
				mPasse.Erase(mPasse.Begin());
			mFutur.Clear();
		}
		bool NkTexDocument::Annuler() {
			if (mLot) { // pendant un lot, annuler defait le lot
				const bool ok = mLotChange;
				mE = mAvantLot;
				mLotChange = false;
				++mVersion;
				return ok;
			}
			if (!mPasse.Size())
				return false;
			mFutur.PushBack(mE);
			mE = mPasse[mPasse.Size() - 1];
			mPasse.PopBack();
			++mVersion;
			return true;
		}
		bool NkTexDocument::Retablir() {
			if (mLot || !mFutur.Size())
				return false;
			mPasse.PushBack(mE);
			mE = mFutur[mFutur.Size() - 1];
			mFutur.PopBack();
			++mVersion;
			return true;
		}

		uint32 NkTexDocument::ExecuterTexte(const char *texte, NkString &reponse, bool toutOuRien, uint32 *outFaites) {
			reponse = NkString();
			uint32 refus = 0, no = 0, faites = 0;
			OuvrirLot();
			for (const char *p = texte ? texte : ""; *p;) {
				NkString l;
				while (*p && *p != '\n')
					l.Append(*p++);
				if (*p)
					++p;
				++no;
				NkString r;
				if (Executer(l.CStr(), r)) {
					if (!r.Empty())
						++faites;
					continue;
				}
				++refus;
				char b[32];
				NkSnprintf(b, sizeof(b), "ligne %u : ", no);
				Ajout(reponse, b, r.CStr(), "\n");
				if (toutOuRien) {
					mE = mAvantLot;
					mLotChange = false;
					++mVersion;
					break;
				}
			}
			FermerLot();
			if (outFaites)
				*outFaites = faites;
			return refus;
		}

		bool NkTexDocument::Lire(const char *texte, NkString *erreur) {
			OuvrirLot();
			Nouveau();
			mLotChange = true;
			NkString r;
			const uint32 refus = ExecuterTexte(texte, r, false);
			if (refus) {
				mE = mAvantLot;
				mLotChange = false;
				if (erreur)
					*erreur = r;
			}
			FermerLot();
			return refus == 0;
		}

		void NkTexDocument::Ecrire(NkString &o, bool positions) const {
			o = NkString();
			if (positions)
				o.Append("# texture nodale de Nkentseu, version 1\n");
			Ajout(o, "titre ", Guillemets(mE.titre.CStr()).CStr(), "\ntaille ", NkTexEcrireNombre((float32)mE.taille).CStr());
			Ajout(o, "\ntuile ", NkTexEcrireNombre(mE.tuile).CStr(), "\n");
			const uint32 N = mE.g.RawNodeCount();
			for (uint32 i = 0; i < N; ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				const NkTexNature *nat = n && n->alive ? NatureDe(n) : nullptr;
				if (!nat)
					continue;
				Ajout(o, "ajouter ", nat->cle, " ", n->label.CStr());
				for (uint32 k = 0; k < nat->nReglages; ++k) {
					const NkTexReglage &r = nat->reglages[k];
					const NkGraphValue *v = mE.g.FindProp(n->id, r.nom);
					if (!v)
						continue;
					const bool nombre = r.genre == NkTexGenre::NK_REEL || r.genre == NkTexGenre::NK_ENTIER;
					const bool simple = nombre || r.genre == NkTexGenre::NK_CHOIX || r.genre == NkTexGenre::NK_COULEUR;
					Ajout(o, " ", r.nom, "=", nombre ? NkTexEcrireNombre(v->numbers[0]).CStr() : (simple ? v->text.CStr() : Guillemets(v->text.CStr()).CStr()));
				}
				for (uint32 k = 0; k < nat->nEntrees; ++k) {
					const NkGraphValue *v = mE.g.SocketDefault(n->id, nat->entrees[k].nom, NkSocketDir::Input);
					if (v && v->IsSet())
						Ajout(o, " ", nat->entrees[k].nom, "=", v->numbers.Size() >= 3 ? NkTexEcrireCouleur(v->numbers.Data()).CStr() : NkTexEcrireNombre(v->numbers[0]).CStr());
				}
				o.Append("\n");
				if (positions && (n->x != 0.f || n->y != 0.f)) {
					Ajout(o, "placer ", n->label.CStr(), " ", NkTexEcrireNombre(n->x).CStr(), " ");
					Ajout(o, NkTexEcrireNombre(n->y).CStr(), "\n");
				}
			}
			for (uint32 i = 0; i < N; ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				if (!n || !n->alive)
					continue;
				for (usize k = 0; k < n->sockets.Size(); ++k)
					if (const graph::NkLink *l = mE.g.IncomingOf(n->id, (int32)k)) {
						const NkNode *s = mE.g.Find(l->fromNode);
						Ajout(o, "relier ", s->label.CStr(), ".", s->sockets[(usize)l->fromSocket].name.CStr(), " -> ");
						Ajout(o, n->label.CStr(), ".", n->sockets[k].name.CStr(), "\n");
					}
			}
			for (uint32 i = 0; i < N; ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				const NkGraphValue *v = n && n->alive ? mE.g.FindProp(n->id, NK_TP_GROUPE) : nullptr;
				if (v)
					Ajout(o, "grouper ", Guillemets(v->text.CStr()).CStr(), " ", n->label.CStr(), "\n");
			}
		}

		bool NkTexDocument::Verbe(const NkString &verbe, Mots &m, NkString &rep, bool &change) {
			const char *v = verbe.CStr();
			NkNodeGraph &g = mE.g;
			const uint32 nb = (uint32)m.nu.Size();
			auto Reglages = [&](NkNodeId n) {
				for (usize i = 0; i < m.cle.Size(); ++i)
					if (!PoserReglage(n, m.cle[i].CStr(), m.valeur[i].CStr(), rep))
						return false;
				return true;
			};
			auto Manque = [&](const char *forme) {
				Ajout(rep, "forme attendue : ", forme);
				return false;
			};

			if (Est(v, "ajouter")) {
				if (!nb)
					return Manque("ajouter type [nom] [reglage=valeur...]");
				const NkTexNature *nat = NkTexTrouveNature(m.Nu(0));
				if (!nat) {
					Ajout(rep, "type de noeud inconnu « ", m.Nu(0), " ».");
					NkVector<const char *> noms;
					for (uint32 i = 0; i < NkTexNatureCount(); ++i)
						noms.PushBack(NkTexNatureAt(i).cle);
					Proposer(rep, NkTexNormalise(m.Nu(0)).CStr(), noms.Data(), (uint32)noms.Size());
					return false;
				}
				if (Est(nat->cle, "sortie")) { // une seule, deja la : « ajouter sortie » la regle
					const NkNodeId s = Trouve("sortie");
					if (s != graph::NK_NODE_INVALID) {
						rep = NkString();
						if (!Reglages(s))
							return false;
						rep = NkString("sortie deja presente");
						change = m.cle.Size() > 0;
						return true;
					}
				}
				NkString nom = nb > 1 ? NomPropre(m.Nu(1)) : NkString();
				if (Est(nat->cle, "sortie"))
					nom = NkString("sortie");
				if (!nom.Empty() && Trouve(nom.CStr()) != graph::NK_NODE_INVALID) {
					Ajout(rep, "le nom « ", nom.CStr(), " » est deja pris : en choisir un autre, ou « regler ", nom.CStr(), " ... ».");
					return false;
				}
				for (uint32 i = 1; nom.Empty(); ++i) {
					char b[64];
					NkSnprintf(b, sizeof(b), "%s%u", nat->cle, i);
					if (Trouve(b) == graph::NK_NODE_INVALID)
						nom = NkString(b);
				}
				const NkNodeId id = AjouterNoeud(*nat, nom.CStr());
				if (!Reglages(id))
					return false;
				Ajout(rep, "ajoute ", nom.CStr(), " (", nat->cle, ")");
				return change = true;
			}
			if (Est(v, "retirer")) {
				if (!nb)
					return Manque("retirer nom [nom...]");
				for (uint32 i = 0; i < nb; ++i) {
					const NkNodeId n = Exiger(m.Nu(i), rep);
					if (n == graph::NK_NODE_INVALID)
						return false;
					if (Est(g.Find(n)->type.CStr(), "sortie")) {
						rep = NkString("la sortie ne se retire pas : elle porte les cartes de la matiere.");
						return false;
					}
					g.RemoveNode(n);
				}
				rep = NkString("retire");
				return change = true;
			}
			if (Est(v, "relier")) {
				if (nb != 2)
					return Manque("relier nom.sortie -> nom.entree");
				return change = Relier(m.Nu(0), m.Nu(1), rep);
			}
			if (Est(v, "regler") || Est(v, "delier")) {
				const bool delier = v[0] == 'd';
				// « regler bruit1.octaves=3 », « regler bruit1.octaves 3 », « regler bruit1 octaves=3 »
				NkString nom(m.Nu(0)), suite;
				if (!nb && m.cle.Size())
					nom = m.cle[0];
				NkString tete;
				bool pt = false;
				for (const char *p = nom.CStr(); *p; ++p)
					if (*p == '.' && !pt)
						pt = true;
					else
						(pt ? suite : tete).Append(*p);
				if (tete.Empty())
					return Manque(delier ? "delier nom.entree" : "regler nom reglage=valeur...");
				const NkNodeId n = Exiger(tete.CStr(), rep);
				if (n == graph::NK_NODE_INVALID)
					return false;
				if (delier) {
					NkString e = NkTexNormalise(pt ? suite.CStr() : m.Nu(1));
					const NkNode *q = g.Find(n);
					const int32 s = q->FindSocket(e.CStr(), NkSocketDir::Input);
					const graph::NkLink *l = s >= 0 ? g.IncomingOf(n, s) : nullptr;
					if (!l) {
						Ajout(rep, "aucun lien n'arrive sur « ", tete.CStr(), ".", e.CStr(), " ».");
						return false;
					}
					g.Disconnect(l->id);
					rep = NkString("delie");
					return change = true;
				}
				if (!nb) // « regler bruit1.octaves=3 »
					m.cle[0] = suite;
				else if (pt && nb > 1) {
					if (!PoserReglage(n, suite.CStr(), m.Nu(1), rep))
						return false;
				} else if (nb == 3 && !m.cle.Size()) {
					if (!PoserReglage(n, m.Nu(1), m.Nu(2), rep))
						return false;
				} else if (!m.cle.Size())
					return Manque("regler nom reglage=valeur...");
				if (!Reglages(n))
					return false;
				Ajout(rep, "regle ", tete.CStr());
				return change = true;
			}
			if (Est(v, "remplacer")) {
				const NkNodeId n = nb >= 2 ? Exiger(m.Nu(0), rep) : graph::NK_NODE_INVALID;
				if (nb < 2)
					return Manque("remplacer nom type [reglage=valeur...]");
				if (n == graph::NK_NODE_INVALID)
					return false;
				const NkTexNature *nat = NkTexTrouveNature(m.Nu(1));
				const NkNode vieux = *g.Find(n); // une copie : le noeud va mourir
				if (!nat || Est(nat->cle, "sortie") || Est(vieux.type.CStr(), "sortie")) {
					Ajout(rep, nat ? "la sortie ne se remplace pas." : "type de noeud inconnu : voir « noeuds ».");
					return false;
				}
				const NkNodeId id = AjouterNoeud(*nat, vieux.label.CStr());
				g.Find(id)->x = vieux.x;
				g.Find(id)->y = vieux.y;
				for (usize i = 0; i < vieux.props.Size(); ++i) { // les reglages de meme nom, si la valeur convient
					const int32 k = nat->TrouveReglage(vieux.props[i].name.CStr());
					const NkGraphValue &pv = vieux.props[i].value;
					NkString ignore;
					if (k >= 0)
						PoserReglage(id, nat->reglages[k].nom, pv.numbers.Size() ? NkTexEcrireNombre(pv.numbers[0]).CStr() : pv.text.CStr(), ignore);
				}
				// les liens : meme nom d'abord, sinon meme rang
				struct Lien {
						NkNodeId de, vers;
						NkString a, b;
				};
				NkVector<Lien> aFaire;
				for (uint32 i = 0; i < g.LinkCount(); ++i) {
					const graph::NkLink *l = g.LinkAt(i);
					if (!l || (l->fromNode != n && l->toNode != n))
						continue;
					const NkNode *a = g.Find(l->fromNode), *b = g.Find(l->toNode);
					Lien L{l->fromNode == n ? id : l->fromNode, l->toNode == n ? id : l->toNode, a->sockets[(usize)l->fromSocket].name, b->sockets[(usize)l->toSocket].name};
					if (l->fromNode == n && nat->TrouveSortie(L.a.CStr()) < 0)
						L.a = NkString(nat->nSorties ? nat->sorties[0].nom : "");
					if (l->toNode == n && nat->TrouveEntree(L.b.CStr()) < 0)
						L.b = NkString(nat->nEntrees ? nat->entrees[0].nom : "");
					aFaire.PushBack(L);
				}
				g.RemoveNode(n);
				uint32 gardes = 0;
				for (usize i = 0; i < aFaire.Size(); ++i)
					if (!aFaire[i].a.Empty() && !aFaire[i].b.Empty() &&
						g.Connect(aFaire[i].de, aFaire[i].a.CStr(), aFaire[i].vers, aFaire[i].b.CStr()) == graph::NkLinkError::Ok)
						++gardes;
				if (!Reglages(id))
					return false;
				char b[96];
				NkSnprintf(b, sizeof(b), " ; liens gardes : %u sur %u", gardes, (uint32)aFaire.Size());
				Ajout(rep, vieux.label.CStr(), " devient ", nat->cle, b);
				return change = true;
			}
			if (Est(v, "dupliquer")) {
				const NkNodeId n = nb ? Exiger(m.Nu(0), rep) : graph::NK_NODE_INVALID;
				if (!nb)
					return Manque("dupliquer nom [nouveau]");
				if (n == graph::NK_NODE_INVALID)
					return false;
				const NkNode vieux = *g.Find(n);
				if (Est(vieux.type.CStr(), "sortie")) {
					rep = NkString("une matiere n'a qu'une sortie.");
					return false;
				}
				NkString nom = nb > 1 ? NomPropre(m.Nu(1)) : NkString();
				for (uint32 i = 2; nom.Empty(); ++i) {
					char b[96];
					NkSnprintf(b, sizeof(b), "%s_%u", vieux.label.CStr(), i);
					if (Trouve(b) == graph::NK_NODE_INVALID)
						nom = NkString(b);
				}
				if (Trouve(nom.CStr()) != graph::NK_NODE_INVALID) {
					Ajout(rep, "le nom « ", nom.CStr(), " » est deja pris.");
					return false;
				}
				const NkNodeId id = AjouterNoeud(*NatureDe(&vieux), nom.CStr());
				g.Find(id)->x = vieux.x + 40.f;
				g.Find(id)->y = vieux.y + 40.f;
				g.Find(id)->props = vieux.props;
				for (usize k = 0; k < vieux.sockets.Size(); ++k) {
					g.Find(id)->sockets[k].defaultValue = vieux.sockets[k].defaultValue;
					if (const graph::NkLink *l = g.IncomingOf(n, (int32)k)) {
						const NkNodeId de = l->fromNode;
						const NkString s = g.Find(de)->sockets[(usize)l->fromSocket].name;
						g.Connect(de, s.CStr(), id, vieux.sockets[k].name.CStr());
					}
				}
				Ajout(rep, "copie ", nom.CStr());
				return change = true;
			}
			if (Est(v, "grouper") || Est(v, "degrouper")) {
				const bool lier = v[0] == 'g';
				if (nb < (lier ? 2u : 1u))
					return Manque(lier ? "grouper \"Titre\" nom [nom...]" : "degrouper nom [nom...]");
				for (uint32 i = lier ? 1 : 0; i < nb; ++i) {
					const NkNodeId n = Exiger(m.Nu(i), rep);
					if (n == graph::NK_NODE_INVALID)
						return false;
					if (lier)
						g.SetProp(n, NK_TP_GROUPE, graph::NkValueText(Type(g, NK_TT_TEXTE), m.Nu(0)));
					else
						g.RemoveProp(n, NK_TP_GROUPE);
				}
				rep = NkString(lier ? "groupe" : "degroupe");
				return change = true;
			}
			if (Est(v, "renommer")) {
				if (nb != 2)
					return Manque("renommer nom nouveau");
				const NkNodeId n = Exiger(m.Nu(0), rep);
				const NkString nv = NomPropre(m.Nu(1));
				if (n == graph::NK_NODE_INVALID)
					return false;
				if (Est(g.Find(n)->type.CStr(), "sortie") || nv.Empty() || Trouve(nv.CStr()) != graph::NK_NODE_INVALID) {
					Ajout(rep, "« ", nv.CStr(), " » ne convient pas : nom deja pris, vide, ou noeud sortie (qui garde son nom).");
					return false;
				}
				g.Find(n)->label = nv;
				Ajout(rep, "renomme ", nv.CStr());
				return change = true;
			}
			if (Est(v, "placer")) {
				float32 x = 0.f, y = 0.f;
				if (nb != 3 || !NkTexLireNombre(m.Nu(1), x) || !NkTexLireNombre(m.Nu(2), y))
					return Manque("placer nom x y");
				const NkNodeId n = Exiger(m.Nu(0), rep);
				if (n == graph::NK_NODE_INVALID)
					return false;
				g.Find(n)->x = x;
				g.Find(n)->y = y;
				return change = true;
			}
			if (Est(v, "ranger")) {
				Ranger();
				rep = NkString("range");
				return change = true;
			}
			if (Est(v, "titre")) {
				if (!nb)
					return Manque("titre \"Nom de la matiere\"");
				mE.titre = m.nu[0];
				for (uint32 i = 1; i < nb; ++i)
					Ajout(mE.titre, " ", m.Nu(i));
				return change = true;
			}
			if (Est(v, "taille") || Est(v, "tuile")) {
				float32 x = 0.f;
				const bool t = v[1] == 'a';
				if (!NkTexLireNombre(m.Nu(0), x) || (t ? (x < 16.f || x > 4096.f || x != math::NkFloor(x)) : (x < 0.001f || x > 1000.f)))
					return Manque(t ? "taille N, un entier de 16 a 4096 (pixels)" : "tuile M, de 0.001 a 1000 (metres)");
				if (t)
					mE.taille = (int32)x;
				else
					mE.tuile = x;
				return change = true;
			}
			if (Est(v, "nouveau")) {
				Nouveau();
				rep = NkString("graphe vide");
				return change = true;
			}
			if (Est(v, "lire")) {
				Ecrire(rep, false);
				return true;
			}
			if (Est(v, "noeuds")) {
				NkTexCatalogueTexte(rep);
				return true;
			}
			if (Est(v, "decrire"))
				return NkTexFiche(m.Nu(0), rep);
			if (Est(v, "erreurs")) {
				NkTexCartes c;
				NkString e;
				if (!Calculer(64, c, &e)) {
					rep = e;
					return true;
				}
				const NkNode *s = g.Find(Trouve("sortie"));
				for (usize k = 0; s && k < s->sockets.Size(); ++k)
					if (k < 2 && !g.IncomingOf(s->id, (int32)k))
						Ajout(rep, "sortie.", s->sockets[k].name.CStr(), " n'est reliee a rien : une valeur unie.\n");
				if (rep.Empty())
					rep = NkString("aucune erreur");
				return true;
			}
			if (Est(v, "mesurer"))
				return Mesurer(m.Nu(0), rep);
			if (Est(v, "apercu")) {
				if (nb != 2)
					return Manque("apercu nom fichier.png");
				NkTexCartes c;
				if (!Calculer(256, c, &rep, true))
					return false;
				const NkTexImage *im = nullptr;
				const char *q = m.Nu(0);
				if (Est(q, "normale") || Est(q, "orm") || Est(q, "hauteur") || Est(q, "couleur"))
					im = q[0] == 'n' ? &c.normale : q[0] == 'o' ? &c.orm : q[0] == 'h' ? &c.hauteur : &c.couleur;
				else {
					const NkNodeId n = Exiger(q, rep);
					if (n == graph::NK_NODE_INVALID)
						return false;
					im = calcul.ImageDe(n);
				}
				const bool ok = im && NkTexEcrirePNG(*im, m.Nu(1), im->canaux == 3 && q[0] != 'n' && q[0] != 'o');
				Ajout(rep, ok ? "ecrit " : "ecriture impossible : ", m.Nu(1));
				return ok;
			}
			if (Est(v, "modeles")) {
				for (uint32 i = 0; i < NkTexModeleCount(); ++i)
					Ajout(rep, NkTexModeleAt(i).cle, " : ", NkTexModeleAt(i).titre, "\n");
				return true;
			}
			if (Est(v, "modele")) {
				const NkTexModele *q = NkTexTrouveModele(m.Nu(0));
				if (!q) {
					Ajout(rep, "modele inconnu « ", m.Nu(0), " ».");
					NkVector<const char *> noms;
					for (uint32 i = 0; i < NkTexModeleCount(); ++i)
						noms.PushBack(NkTexModeleAt(i).cle);
					Proposer(rep, NkTexNormalise(m.Nu(0)).CStr(), noms.Data(), (uint32)noms.Size());
					return false;
				}
				// Dans un lot factice : la commande « modele » ne compte que pour UN cran, celui
				// que pose Executer (Lire en poserait un second).
				NkString e;
				++mLot;
				Nouveau();
				const uint32 refus = ExecuterTexte(q->texte, e);
				--mLot;
				if (refus) {
					Ajout(rep, "modele defectueux : ", e.CStr());
					return false;
				}
				Ranger();
				Ajout(rep, "modele ", q->cle, " pose");
				return change = true;
			}
			if (Est(v, "variante"))
				return change = Variante(m, rep);
			if (Est(v, "palette"))
				return change = Palette(m, rep);
			if (Est(v, "exporter")) {
				float32 t = (float32)mE.taille;
				if (!nb || (nb > 1 && (!NkTexLireNombre(m.Nu(1), t) || t < 16.f || t > 4096.f)))
					return Manque("exporter dossier [taille de 16 a 4096]");
				return Exporter(m.Nu(0), (int32)t, rep);
			}
			if (Est(v, "appliquer")) {
				if (!hote.Appliquer) {
					rep = NkString("aucune scene ouverte : rien a qui appliquer la matiere.");
					return false;
				}
				return hote.Appliquer(hote.donnees, *this, m.Nu(0), rep);
			}
			Ajout(rep, "verbe inconnu « ", v, " ».");
			Proposer(rep, v, kVerbes, kNbVerbes);
			return false;
		}

		void NkTexDocument::Ranger() {
			// la colonne d'un noeud : le plus long chemin qui le mene a un puits
			NkVector<NkNodeId> o;
			if (!mE.g.TopoSort(o))
				return;
			NkVector<int32> col, rang;
			col.Resize(o.Size(), 0);
			rang.Resize(o.Size() + 1, 0);
			for (usize i = o.Size(); i-- > 0;)
				for (uint32 l = 0; l < mE.g.LinkCount(); ++l) {
					const graph::NkLink *k = mE.g.LinkAt(l);
					if (!k || k->fromNode != o[i])
						continue;
					for (usize j = i + 1; j < o.Size(); ++j)
						if (o[j] == k->toNode && col[j] + 1 > col[i])
							col[i] = col[j] + 1;
				}
			for (usize i = 0; i < o.Size(); ++i) {
				NkNode *n = mE.g.Find(o[i]);
				n->x = -260.f * (float32)col[i];
				n->y = 190.f * (float32)rang[(usize)col[i]]++;
			}
		}

		bool NkTexDocument::Variante(Mots &m, NkString &rep) {
			float32 graine = 0.f, teinte = 0.f, ech = 1.f, sat = 1.f, lum = 1.f;
			struct {
					const char *nom;
					float32 *v;
					float32 mini, maxi;
			} T[] = {{"graine", &graine, 0.f, 999.f}, {"teinte", &teinte, -180.f, 180.f}, {"echelle", &ech, 0.1f, 8.f}, {"saturation", &sat, 0.f, 4.f}, {"lumiere", &lum, 0.f, 4.f}};
			for (usize i = 0; i < m.cle.Size(); ++i) {
				bool vu = false;
				for (auto &t : T)
					if (Est(t.nom, NkTexNormalise(m.cle[i].CStr()).CStr()))
						vu = NkTexLireNombre(m.valeur[i].CStr(), *t.v) && *t.v >= t.mini && *t.v <= t.maxi;
				if (!vu) {
					Ajout(rep, "variante : « ", m.cle[i].CStr(), "=", m.valeur[i].CStr(), " » refuse. Permis : graine (0 a 999), teinte (-180 a 180), echelle (0.1 a 8), saturation et lumiere (0 a 4).");
					return false;
				}
			}
			if (!m.cle.Size()) {
				rep = NkString("forme attendue : variante graine=3 teinte=20 echelle=2 saturation=1 lumiere=1");
				return false;
			}
			auto Virer = [&](float32 c[3]) {
				float32 q[3] = {c[0], c[1], c[2]};
				NkTexTeinter(q, teinte, sat, lum, c);
			};
			static const char *const kEchelles[] = {"echelle_x", "echelle_y", "colonnes", "rangees", "repeter_x", "repeter_y", "fils_x", "fils_y"};
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				const NkTexNature *nat = n && n->alive ? NatureDe(n) : nullptr;
				if (!nat)
					continue;
				for (uint32 k = 0; k < nat->nReglages; ++k) {
					const NkTexReglage &r = nat->reglages[k];
					const NkGraphValue *pv = mE.g.FindProp(n->id, r.nom);
					if (r.genre == NkTexGenre::NK_ENTIER) {
						float32 x = pv ? pv->numbers[0] : r.defaut, y = x;
						if (Est(r.nom, "graine"))
							y = (float32)(((int32)x + (int32)graine * 1009) % 100000);
						for (const char *e : kEchelles)
							if (ech != 1.f && x > 0.f && Est(r.nom, e)) {
								const float32 pas = Est(nat->cle, "tissage") ? 4.f : (Est(nat->cle, "damier") || Est(nat->cle, "briques")) ? 2.f : 1.f;
								y = pas * math::NkFloor(x * ech / pas + 0.5f);
								y = y < (pas > r.mini ? pas : r.mini) ? (pas > r.mini ? pas : r.mini) : (y > r.maxi ? r.maxi : y);
							}
						if (y != x)
							mE.g.SetProp(n->id, r.nom, graph::NkValueReal(Type(mE.g, NK_TT_REEL), y));
					} else if (teinte != 0.f || sat != 1.f || lum != 1.f) {
						const char *s = pv ? pv->text.CStr() : r.texte;
						NkVector<NkTexArret> a;
						float32 c[3];
						NkString t;
						if (r.genre == NkTexGenre::NK_RAMPE && NkTexLireRampe(s, a)) {
							for (usize j = 0; j < a.Size(); ++j) {
								Virer(a[j].c);
								Ajout(t, j ? "; " : "", NkTexEcrireNombre(a[j].t).CStr(), " ", NkTexEcrireCouleur(a[j].c).CStr());
							}
						} else if (r.genre == NkTexGenre::NK_COULEUR && NkTexLireCouleur(s, c)) {
							Virer(c);
							t = NkTexEcrireCouleur(c);
						}
						if (!t.Empty())
							mE.g.SetProp(n->id, r.nom, graph::NkValueText(Type(mE.g, NK_TT_TEXTE), t.CStr()));
					}
				}
			}
			rep = NkString("variante posee");
			return true;
		}

		bool NkTexDocument::Palette(Mots &m, NkString &rep) {
			// la rampe a teindre : nommee, sinon la premiere trouvee en remontant de sortie.couleur
			NkNodeId cible = graph::NK_NODE_INVALID;
			NkVector<NkTexArret> c;
			const char *photo = nullptr;
			for (usize i = 0; i < m.nu.Size(); ++i) {
				NkTexArret a;
				if (NkTexLireCouleur(m.nu[i].CStr(), a.c))
					c.PushBack(a);
				else if (Trouve(m.nu[i].CStr()) != graph::NK_NODE_INVALID)
					cible = Trouve(m.nu[i].CStr());
				else
					photo = m.nu[i].CStr();
			}
			auto Lum = [](const float32 *x) { return 0.2126f * x[0] + 0.7152f * x[1] + 0.0722f * x[2]; };
			if (photo) {
				NkImage im;
				if (!im.Load(photo, 4) || !im.IsValid()) {
					Ajout(rep, "« ", photo, " » n'est ni une couleur #rrggbb, ni un noeud, ni une image lisible.");
					return false;
				}
				// 4096 points repartis, classes par lumiere, puis cinq groupes egaux : leurs moyennes
				NkVector<NkTexArret> pts;
				for (int32 j = 0; j < 64; ++j)
					for (int32 i = 0; i < 64; ++i) {
						const uint8 *p = im.RowPtr((2 * j + 1) * im.Height() / 128) + (usize)((2 * i + 1) * im.Width() / 128) * (usize)im.BytesPP();
						NkTexArret a;
						for (int32 k = 0; k < 3; ++k)
							a.c[k] = NkTexDepuisSRGB((float32)p[k] / 255.f);
						a.t = Lum(a.c);
						pts.PushBack(a);
					}
				for (usize pas = 1750; pas > 0; pas = pas > 3 ? pas * 4 / 9 : pas - 1) // tri de Shell
					for (usize i = pas; i < pts.Size(); ++i) {
						const NkTexArret t = pts[i];
						usize j = i;
						for (; j >= pas && pts[j - pas].t > t.t; j -= pas)
							pts[j] = pts[j - pas];
						pts[j] = t;
					}
				c.Clear();
				for (usize g5 = 0; g5 < 5; ++g5) {
					NkTexArret a;
					const usize d = g5 * pts.Size() / 5, f = (g5 + 1) * pts.Size() / 5;
					for (usize i = d; i < f; ++i)
						for (int32 k = 0; k < 3; ++k)
							a.c[k] += pts[i].c[k] / (float32)(f - d);
					c.PushBack(a);
				}
			}
			if (c.Size() < 2 || c.Size() > 32) {
				rep = NkString("forme attendue : palette [rampe] #sombre #moyen #clair (de 2 a 32 couleurs), ou palette photo.png");
				return false;
			}
			NkVector<NkNodeId> file;
			if (cible == graph::NK_NODE_INVALID) {
				const NkNode *s = mE.g.Find(Trouve("sortie"));
				if (const graph::NkLink *l = mE.g.IncomingOf(s->id, 0))
					file.PushBack(l->fromNode);
			}
			for (usize i = 0; i < file.Size() && cible == graph::NK_NODE_INVALID; ++i) {
				const NkNode *n = mE.g.Find(file[i]);
				if (Est(n->type.CStr(), "rampe"))
					cible = n->id;
				for (usize k = 0; k < n->sockets.Size() && file.Size() < 256; ++k)
					if (const graph::NkLink *l = mE.g.IncomingOf(n->id, (int32)k))
						file.PushBack(l->fromNode);
			}
			const NkNode *r = mE.g.Find(cible);
			if (!r || !Est(r->type.CStr(), "rampe")) {
				rep = NkString("aucune rampe ne donne la couleur : « ajouter rampe », la relier a sortie.couleur, puis « palette ».");
				return false;
			}
			for (usize i = 1; i < c.Size(); ++i) // du sombre au clair, comme une rampe de matiere
				for (usize j = i; j > 0 && Lum(c[j - 1].c) > Lum(c[j].c); --j) {
					const NkTexArret t = c[j];
					c[j] = c[j - 1];
					c[j - 1] = t;
				}
			NkString t;
			for (usize i = 0; i < c.Size(); ++i)
				Ajout(t, i ? "; " : "", NkTexEcrireNombre(math::NkFloor((float32)i / (float32)(c.Size() - 1) * 100.f + 0.5f) / 100.f).CStr(), " ", NkTexEcrireCouleur(c[i].c).CStr());
			if (!PoserReglage(cible, "arrets", t.CStr(), rep))
				return false;
			Ajout(rep, "palette posee sur ", r->label.CStr(), " : ", t.CStr());
			return true;
		}

		bool NkTexDocument::Mesurer(const char *quoi, NkString &rep) {
			NkTexCartes c;
			if (!Calculer(256, c, &rep, quoi[0] != 0))
				return false;
			auto Une = [&](const char *nom, const NkTexImage &im) {
				for (int32 k = 0; k < im.canaux; ++k) {
					float64 s = 0.0, s2 = 0.0;
					float32 mn = 1e9f, mx = -1e9f;
					uint32 sat = 0;
					const int32 n = im.w * im.h;
					for (int32 i = 0; i < n; ++i) {
						const float32 x = im.px[(usize)(i * im.canaux + k)];
						s += x;
						s2 += (float64)x * (float64)x;
						mn = x < mn ? x : mn;
						mx = x > mx ? x : mx;
						sat += (x <= 0.f || x >= 1.f) ? 1u : 0u;
					}
					const float64 moy = s / n, va = s2 / n - moy * moy;
					char b[200];
					NkSnprintf(b, sizeof(b), "%s%s : moyenne %.3f, de %.3f a %.3f, ecart type %.3f, satures %.1f %%\n", nom,
							   im.canaux == 1 ? "" : (k == 0 ? " rouge" : k == 1 ? " vert" : " bleu"), moy, (double)mn, (double)mx,
							   math::NkSqrt(va > 0.0 ? va : 0.0), 100.0 * (double)sat / (double)n);
					rep.Append(b);
				}
				char b[120];
				const float32 q = NkTexRaccord(im);
				NkSnprintf(b, sizeof(b), "%s : raccord %.2f (%s)\n", nom, (double)q, q < 2.f ? "sans couture" : "COUTURE VISIBLE");
				rep.Append(b);
			};
			if (quoi[0] && !Est(quoi, "couleur") && !Est(quoi, "hauteur") && !Est(quoi, "normale") && !Est(quoi, "orm")) {
				const NkNodeId n = Exiger(quoi, rep);
				const NkTexImage *im = n != graph::NK_NODE_INVALID ? calcul.ImageDe(n) : nullptr;
				if (!im)
					return false;
				Une(quoi, *im);
				return true;
			}
			if (!quoi[0] || Est(quoi, "couleur"))
				Une("couleur", c.couleur);
			if (!quoi[0] || Est(quoi, "hauteur"))
				Une("hauteur", c.hauteur);
			if (!quoi[0] || Est(quoi, "orm"))
				Une("orm", c.orm);
			if (Est(quoi, "normale"))
				Une("normale", c.normale);
			return true;
		}

		bool NkTexDocument::Calculer(int32 taille, NkTexCartes &out, NkString *erreur, bool tout) {
			calcul.tuileM = mE.tuile;
			return calcul.Calculer(mE.g, taille, out, erreur, tout);
		}

		bool NkTexDocument::Exporter(const char *dossier, int32 taille, NkString &rep) {
			rep = NkString(); // Exporter s'appelle aussi sans passer par Executer
			NkTexCartes c;
			if (!Calculer(taille, c, &rep))
				return false;
			NkString base(dossier);
			Ajout(base, "/", NomPropre(mE.titre.CStr()).CStr());
			const struct {
					const char *suffixe;
					const NkTexImage *im;
					bool srgb;
			} T[] = {{"_couleur.png", &c.couleur, true}, {"_normale.png", &c.normale, false}, {"_orm.png", &c.orm, false}, {"_hauteur.png", &c.hauteur, false}};
			for (auto &t : T) {
				NkString f = base;
				f.Append(t.suffixe);
				if (!NkTexEcrirePNG(*t.im, f.CStr(), t.srgb)) {
					Ajout(rep, "ecriture impossible : ", f.CStr(), " (le dossier existe-t-il ?)");
					return false;
				}
			}
			NkString doc, f = base;
			Ecrire(doc);
			f.Append(".nktexg");
			if (!NkFile::WriteAllText(f.CStr(), doc.CStr())) {
				Ajout(rep, "ecriture impossible : ", f.CStr());
				return false;
			}
			Ajout(rep, "exporte ", base.CStr(), "_couleur, _normale, _orm, _hauteur (.png) et .nktexg");
			return true;
		}

		bool NkTexEcrirePNG(const NkTexImage &im, const char *chemin, bool srgb) {
			NkImage o = NkImage::Create((uint32)im.w, (uint32)im.h, 4, 0u);
			if (!o.IsValid())
				return false;
			for (int32 y = 0; y < im.h; ++y) {
				uint8 *l = o.RowPtr(y);
				for (int32 x = 0; x < im.w; ++x) {
					for (int32 k = 0; k < 3; ++k) {
						float32 v = im.Canal(x, y, k);
						v = srgb ? NkTexVersSRGB(v < 0.f ? 0.f : v) : v;
						l[x * 4 + k] = (uint8)(int32)((v < 0.f ? 0.f : (v > 1.f ? 1.f : v)) * 255.f + 0.5f);
					}
					l[x * 4 + 3] = 255;
				}
			}
			return o.SavePNG(chemin);
		}

		void NkTexCatalogueTexte(NkString &o) {
			for (uint32 i = 0; i < NkTexNatureCount(); ++i) {
				const NkTexNature &n = NkTexNatureAt(i);
				Ajout(o, n.cle, " : ", n.aide);
				for (uint32 k = 0; k < n.nEntrees; ++k)
					Ajout(o, k ? ", " : " Entrees : ", n.entrees[k].nom);
				for (uint32 k = 0; k < n.nSorties; ++k)
					Ajout(o, k ? ", " : (n.nEntrees ? ". Sorties : " : " Sorties : "), n.sorties[k].nom);
				for (uint32 k = 0; k < n.nReglages; ++k) {
					NkString d;
					Defauts(n.reglages[k], d);
					Ajout(o, k ? ", " : ". Reglages : ", n.reglages[k].nom, "=", d.CStr());
				}
				o.Append("\n");
			}
		}
		bool NkTexFiche(const char *type, NkString &o) {
			const NkTexNature *n = NkTexTrouveNature(type);
			if (!n) {
				Ajout(o, "type de noeud inconnu « ", type, " » : « noeuds » donne la liste.");
				return false;
			}
			Ajout(o, n->cle, " : ", n->aide, "\n");
			for (uint32 k = 0; k < n->nEntrees; ++k)
				Ajout(o, "entree ", n->entrees[k].nom, n->entrees[k].couleur ? " (couleur ou gris)\n" : " (gris)\n");
			for (uint32 k = 0; k < n->nSorties; ++k)
				Ajout(o, "sortie ", n->sorties[k].nom, n->sorties[k].couleur ? " (couleur)\n" : " (gris)\n");
			for (uint32 k = 0; k < n->nReglages; ++k) {
				Ajout(o, "reglage ", n->reglages[k].nom, " : ");
				Attente(o, n->reglages[k]);
				Ajout(o, " ; ", n->reglages[k].aide ? n->reglages[k].aide : "", "\n");
			}
			return true;
		}

	} // namespace textures
} // namespace nkentseu
