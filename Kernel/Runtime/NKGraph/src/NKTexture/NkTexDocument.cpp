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
#include "NKTexture/NkTexPile.h"
#include "NKTexture/NkTexReglages.h"

namespace nkentseu {
	namespace textures {

		using graph::NkGraphValue;
		using graph::NkNode;
		using graph::NkNodeGraph;
		using graph::NkNodeId;
		using graph::NkSocketDir;

		namespace {
			constexpr uint32 kHistoriqueMax = 100;
			bool sChantierEparpille = false;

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
			// « regler rampe ... » : le type a la place du nom. S'il n'y en a qu'un, c'est lui.
			if (const NkTexNature *nat = NkTexTrouveNature(nom)) {
				NkNodeId un = graph::NK_NODE_INVALID;
				NkString liste;
				uint32 combien = 0;
				for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
					const NkNode *q = mE.g.RawNodeAt(i);
					if (!q || !q->alive || !Est(q->type.CStr(), nat->cle))
						continue;
					un = q->id;
					Ajout(liste, combien++ ? ", " : "", q->label.CStr());
				}
				if (combien == 1)
					return un;
				if (combien > 1) {
					Ajout(rep, "« ", nom, " » est un type, et plusieurs noeuds le portent : en nommer un parmi ", liste.CStr(), ".");
					return graph::NK_NODE_INVALID;
				}
			}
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

		void NkTexDocument::PoserPrises(NkNodeId id, const char *prises) {
			const NkTexNature *nat = NatureDe(mE.g.Find(id));
			const usize base = (usize)(nat->nEntrees + nat->nSorties);
			struct Fil {
					NkNodeId de;
					NkString sortie, entree;
			};
			NkVector<Fil> fils; // les fils tiennent au RANG d'une prise : on les pose a nouveau par leur nom
			for (usize k = base; k < mE.g.Find(id)->sockets.Size(); ++k)
				if (const graph::NkLink *l = mE.g.IncomingOf(id, (int32)k)) {
					fils.PushBack(Fil{l->fromNode, mE.g.Find(l->fromNode)->sockets[(usize)l->fromSocket].name, mE.g.Find(id)->sockets[k].name});
					mE.g.Disconnect(l->id);
				}
			NkNode *n = mE.g.Find(id);
			while (n->sockets.Size() > base)
				n->sockets.PopBack();
			if (prises && *prises)
				mE.g.SetProp(id, NK_TP_PRISES, graph::NkValueText(Type(mE.g, NK_TT_TEXTE), prises));
			else
				mE.g.RemoveProp(id, NK_TP_PRISES);
			NkVector<NkTexPriseImage> p;
			NkTexLirePrises(mE.g, id, p);
			for (const NkTexPriseImage &q : p)
				mE.g.AddSocket(id, q.reglage.CStr(), Type(mE.g, NK_TT_GRIS), NkSocketDir::Input);
			for (const Fil &f : fils)
				if (mE.g.Find(id)->FindSocket(f.entree.CStr(), NkSocketDir::Input) >= 0)
					mE.g.Connect(f.de, f.sortie.CStr(), id, f.entree.CStr());
		}
		bool NkTexDocument::OuvrirPrise(NkNodeId id, const char *reglage, NkString &rep) {
			const NkNode *n = mE.g.Find(id);
			const NkTexNature *nat = NatureDe(n);
			const int32 k = nat->TrouveReglage(reglage);
			if (k < 0 || !NkTexEstNombre(nat->reglages[k]) || Est(nat->cle, "sortie")) {
				Ajout(rep, "« ", reglage, " » de ", n->label.CStr(), " ne peut pas recevoir une image : seul un reglage qui est un nombre le peut.");
				return false;
			}
			NkVector<NkTexPriseImage> p;
			NkTexLirePrises(mE.g, id, p);
			for (const NkTexPriseImage &q : p)
				if (Est(q.reglage.CStr(), reglage))
					return true;
			if (p.Size() >= 3u) {
				Ajout(rep, n->label.CStr(), " lit deja une image sur trois reglages : c'est le plus. En fermer un d'abord (« prise ", n->label.CStr());
				Ajout(rep, " ", p[0].reglage.CStr(), " non »).");
				return false;
			}
			NkTexPriseImage q;
			q.reglage = NkString(reglage);
			const NkGraphValue *v = mE.g.FindProp(id, reglage);
			NkTexPlageImage(nat->reglages[k], v && v->numbers.Size() ? v->numbers[0] : nat->reglages[k].defaut, q.noir, q.blanc);
			p.PushBack(q);
			PoserPrises(id, NkTexEcrirePrises(p).CStr());
			return true;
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
					if (!NkTexLireNombre(valeur, v)) { // « regler mur joint=taches1 » : la valeur est un noeud, donc une image
						NkString tete, fil;
						for (const char *p = valeur; *p && *p != '.'; ++p)
							tete.Append(*p);
						const NkNodeId de = Trouve(tete.CStr());
						if (de != graph::NK_NODE_INVALID && de != id) {
							const bool ok = Relier(valeur, (n->label + NkString(".") + NkString(r.nom)).CStr(), fil);
							if (!ok)
								rep.Append(fil);
							return ok;
						}
					}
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

			if (Est(nat->cle, "rampe") && (Est(nom.CStr(), "couleur") || Est(nom.CStr(), "color") || Est(nom.CStr(), "teinte"))) {
				// « regler couleur_bois couleur=#b36c5c » : toute la rampe passe a cette couleur, ses
				// clairs et ses sombres gardes.
				float32 c[3];
				NkVector<NkTexArret> a;
				const NkGraphValue *v = mE.g.FindProp(id, "arrets");
				if (!NkTexLireCouleur(valeur, c)) {
					Ajout(rep, "la couleur de ", n->label.CStr(), " attend #rrggbb ou un nom de couleur (recu « ", valeur, " »).");
					return false;
				}
				NkTexLireRampe(v ? v->text.CStr() : nat->reglages[0].texte, a);
				auto Lum = [](const float32 *x) { return 0.2126f * x[0] + 0.7152f * x[1] + 0.0722f * x[2]; };
				float32 moy = 0.f;
				for (usize i = 0; i < a.Size(); ++i)
					moy += Lum(a[i].c) / (float32)a.Size();
				NkString t;
				for (usize i = 0; i < a.Size(); ++i) {
					for (float32 &x : c)
						x = x < 0.001f ? 0.001f : x;
					const float32 k = moy > 1e-4f ? Lum(a[i].c) / moy : 1.f;
					const float32 q[3] = {c[0] * k, c[1] * k, c[2] * k};
					Ajout(t, i ? "; " : "", NkTexEcrireNombre(a[i].t).CStr(), " ", NkTexEcrireCouleur(q).CStr());
				}
				return mE.g.SetProp(id, "arrets", graph::NkValueText(Type(mE.g, NK_TT_TEXTE), t.CStr()));
			}

			const int32 en = nat->TrouveEntree(nom.CStr());
			if (en >= 0) { // la constante d'une entree libre
				const int32 s = n->FindSocket(nom.CStr(), NkSocketDir::Input);
				{ // « regler avec_joint masque=joint » : la valeur est un noeud, donc un fil
					NkString tete;
					float32 x = 0.f;
					for (const char *p = valeur; *p && *p != '.'; ++p)
						tete.Append(*p);
					const NkNodeId de = NkTexLireNombre(valeur, x) ? graph::NK_NODE_INVALID : Trouve(tete.CStr());
					if (de != graph::NK_NODE_INVALID && de != id) {
						NkString vers = n->label;
						Ajout(vers, ".", nom.CStr());
						NkString fil;
						const bool ok = Relier(valeur, vers.CStr(), fil);
						if (!ok)
							rep.Append(fil);
						return ok;
					}
				}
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
			if (mRelit) { // un fichier ecrit par une version plus recente : on garde ce qu'on ne sait pas lire, et on le recrit tel quel
				const NkGraphValue *const la = mE.g.FindProp(id, NK_TP_INCONNUS);
				NkString t = la ? la->text : NkString();
				Ajout(t, t.Empty() ? "" : " ", nom.CStr(), "=", Guillemets(valeur).CStr());
				mE.g.SetProp(id, NK_TP_INCONNUS, graph::NkValueText(Type(mE.g, NK_TT_TEXTE), t.CStr()));
				return true;
			}
			Ajout(rep, n->label.CStr(), " (", nat->cle, ") n'a pas de reglage « ", nomBrut);
			rep.Append(" ».");
			NkVector<const char *> noms;
			for (uint32 i = 0; i < nat->nReglages; ++i)
				if (!nat->reglages[i].calque)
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
			// un fil vers un REGLAGE ouvre sa prise d'image
			const int32 reg = eb.Empty() || B->TrouveEntree(eb.CStr()) >= 0 ? -1 : B->TrouveReglage(eb.CStr());
			if (reg >= 0 && !OuvrirPrise(b, B->reglages[reg].nom, rep))
				return false;
			if (!B->nEntrees && reg < 0) {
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
			if (B->TrouveEntree(eb.CStr()) < 0 && reg < 0) {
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
										   "mesurer", "apercu", "modeles", "modele", "nouveau", "variante", "palette", "couche", "exporter", "appliquer", "pile", "dessous", "prise", "exposer", "refaire"};
			constexpr uint32 kNbVerbes = (uint32)(sizeof(kVerbes) / sizeof(kVerbes[0]));
			/// Ce qu'un modele (ou une habitude) ecrit a la place.
			const char *const kAlias[][2] = {{"noeud", "ajouter"}, {"creer", "ajouter"}, {"add", "ajouter"}, {"supprimer", "retirer"}, {"effacer", "retirer"}, {"remove", "retirer"},
											 {"lien", "relier"}, {"lier", "relier"}, {"connecter", "relier"}, {"connect", "relier"}, {"deconnecter", "delier"}, {"modifier", "regler"},
											 {"changer", "regler"}, {"set", "regler"}, {"undo", "annuler"}, {"redo", "retablir"}, {"refaire", "retablir"}, {"copier", "dupliquer"}, {"calque", "couche"}, {"layer", "couche"}, {"enlever", "retirer"},
											 {"oter", "retirer"}, {"delete", "retirer"}, {"ajuster", "variante"}, {"couleurs", "palette"}, {"template", "modele"}, {"replace", "remplacer"}, {"calques", "pile"}, {"layers", "pile"}};
		} // namespace

		const char *NkTexVerbe(const char *mot) {
			const NkString v = NkTexNormalise(mot);
			for (const char *k : kVerbes)
				if (Est(v.CStr(), k))
					return k;
			for (auto &a : kAlias)
				if (Est(v.CStr(), a[0]))
					return a[1];
			return nullptr;
		}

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
			if (const char *k = NkTexVerbe(v.CStr()))
				v = NkString(k);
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
					if (mPasse.Size() > kHistoriqueMax && !mChantier)
						mPasse.Erase(mPasse.Begin());
					mFutur.Clear();
					Numeroter();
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
			if (mPasse.Size() > kHistoriqueMax && !mChantier)
				mPasse.Erase(mPasse.Begin());
			mFutur.Clear();
			Numeroter();
		}

		// ── LE CHANTIER ──────────────────────────────────────────────────────────
		void NkTexMutationChantier(bool actif) {
			sChantierEparpille = actif;
		}
		void NkTexDocument::Numeroter() {
			mE.numero = ++mNumero;
			mE.chantier = mAgit ? mChantier : 0;
		}
		void NkTexDocument::OuvrirChantier() {
			FermerChantier();
			mDebut = mE;
			mChantier = ++mChantiers;
		}
		void NkTexDocument::FermerChantier() {
			if (!mChantier)
				return;
			const uint32 c = mChantier;
			mChantier = 0;
			mAgit = false;
			if (mE.chantier == c && !sChantierEparpille) { // refait à l'envers, étape par étape : rien n'a changé, l'historique non plus
				usize k = mPasse.Size();
				while (k > 0 && mPasse[k - 1].chantier == c)
					--k;
				if (k > 0 && mPasse[k - 1].numero == mDebut.numero) {
					NkString a, b;
					Ecrire(b);
					const Etat fin = mE;
					mE = mDebut;
					Ecrire(a);
					if (!(a == b))
						mE = fin;
					else
						while (mPasse.Size() >= k)
							mPasse.PopBack();
				}
			}
			NkVector<Etat> garde;
			bool debut = mE.numero == mDebut.numero;
			for (usize i = 0; i < mPasse.Size() && !sChantierEparpille; ++i) {
				const uint32 apres = i + 1 < mPasse.Size() ? mPasse[i + 1].chantier : mE.chantier;
				const bool sien = mPasse[i].numero == mDebut.numero;
				if (mPasse[i].chantier == c && apres == c)
					continue; // une étape au milieu
				debut = debut || sien;
				garde.PushBack(mPasse[i]);
			}
			if (!sChantierEparpille) {
				if (!debut && mE.chantier == c) // il a défait plus loin que son début, puis a travaillé : le début reste un cran
					garde.PushBack(mDebut);
				mPasse = garde;
				for (usize i = mFutur.Size(); i > 0; --i) // ce qu'il a essayé puis rejeté ne se « rétablit » pas
					if (mFutur[i - 1].chantier == c)
						mFutur.Erase(mFutur.Begin() + (i - 1));
			}
			while (mPasse.Size() > kHistoriqueMax)
				mPasse.Erase(mPasse.Begin());
			mDebut = Etat();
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
			mRelit = true;
			const uint32 refus = ExecuterTexte(texte, r, false);
			mRelit = false;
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
					if (v && v->IsSet() && !(v->numbers.Size() == 1 && v->numbers[0] == nat->entrees[k].defaut)) // le defaut du catalogue se tait
						Ajout(o, " ", nat->entrees[k].nom, "=", v->numbers.Size() >= 3 ? NkTexEcrireCouleur(v->numbers.Data()).CStr() : NkTexEcrireNombre(v->numbers[0]).CStr());
				}
				if (const NkGraphValue *const garde = mE.g.FindProp(n->id, NK_TP_INCONNUS))
					Ajout(o, " ", garde->text.CStr());
				o.Append("\n");
				if (positions && (n->x != 0.f || n->y != 0.f)) {
					Ajout(o, "placer ", n->label.CStr(), " ", NkTexEcrireNombre(n->x).CStr(), " ");
					Ajout(o, NkTexEcrireNombre(n->y).CStr(), "\n");
				}
				NkVector<NkTexPriseImage> p;
				NkTexLirePrises(mE.g, n->id, p);
				for (const NkTexPriseImage &q : p) {
					Ajout(o, "prise ", n->label.CStr(), " ", q.reglage.CStr(), " ");
					Ajout(o, NkTexEcrireNombre(q.noir).CStr(), " ", NkTexEcrireNombre(q.blanc).CStr(), "\n");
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
				if (const NkGraphValue *q = n && n->alive ? mE.g.FindProp(n->id, NK_TP_DESSOUS) : nullptr)
					Ajout(o, "dessous ", n->label.CStr(), " ", q->text.CStr(), "\n");
			}
			NkVector<NkTexExpose> ex;
			NkTexLireExposes(mE.g, ex);
			for (const NkTexExpose &q : ex)
				Ajout(o, "exposer ", mE.g.Find(q.noeud)->label.CStr(), " ", (q.reglage + NkString(" ") + Guillemets(q.nom.CStr())).CStr(), "\n");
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
				// « net=oui » : les fils du noeud meurent avec lui (la touche Suppr d'un canevas).
				const bool net = m.cle.Size() == 1 && Est(m.cle[0].CStr(), "net") && Est(m.valeur[0].CStr(), "oui");
				if (!nb || (m.cle.Size() && !net))
					return Manque("retirer nom [nom...] [net=oui]");
				NkString fait;
				for (uint32 i = 0; i < nb; ++i) {
					// Un nom de groupe retire tout le groupe : « retirer rouille » enleve la couche entiere,
					// meme si un de ses noeuds porte aussi ce nom.
					NkVector<NkNodeId> cibles;
					const NkString voulu = NomPropre(m.Nu(i));
					// La touche Suppr d'un canevas vise LE noeud (la couche « rouille » a un noeud « rouille »).
					const NkNodeId lui = net ? Trouve(voulu.CStr()) : graph::NK_NODE_INVALID;
					if (lui != graph::NK_NODE_INVALID)
						cibles.PushBack(lui);
					for (uint32 k = 0; k < g.RawNodeCount() && lui == graph::NK_NODE_INVALID; ++k) {
						const NkNode *q = g.RawNodeAt(k);
						const NkGraphValue *t = q && q->alive && !Est(q->type.CStr(), "sortie") ? g.FindProp(q->id, NK_TP_GROUPE) : nullptr;
						if (t && NomPropre(t->text.CStr()) == voulu)
							cibles.PushBack(q->id);
					}
					if (!cibles.Size()) {
						const NkNodeId n = Exiger(m.Nu(i), rep);
						if (n == graph::NK_NODE_INVALID)
							return false;
						cibles.PushBack(n);
					}
					for (usize k = 0; k < cibles.Size(); ++k) {
						if (Est(g.Find(cibles[k])->type.CStr(), "sortie")) {
							rep = NkString("la sortie ne se retire pas : elle porte les cartes de la matiere.");
							return false;
						}
						NkString muet; // dans un groupe, les coutures entre noeuds condamnes n'apprennent rien
						if (net)
							g.RemoveNode(cibles[k]);
						else
							Recoudre(cibles[k], cibles.Size() > 1 ? muet : fait);
					}
					if (cibles.Size() > 1) {
						char b[64];
						NkSnprintf(b, sizeof(b), " le groupe (%u noeuds)", (uint32)cibles.Size());
						fait.Append(b);
					}
				}
				Ajout(rep, "retire", fait.CStr());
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
				// Ce que le noeud ne connait pas mais que « variante » sait faire s'applique a LUI SEUL :
				// « regler fils taille=2 », « regler couleur_lin saturation=1.2 ».
				{
					static const char *const kV[][2] = {{"taille", ""}, {"nombre", ""}, {"echelle", "echelle_x"}, {"saturation", ""}, {"lumiere", ""}, {"luminosite", ""}, {"teinte", ""}};
					const NkTexNature *nat = NatureDe(g.Find(n));
					Mots local;
					for (usize i = 0; i < m.cle.Size();) {
						const NkString k = NkTexNormalise(m.cle[i].CStr());
						float32 x = 0.f;
						bool relatif = false;
						for (auto &q : kV)
							relatif = relatif || (Est(k.CStr(), q[0]) && (!q[1][0] || nat->TrouveReglage(q[1]) < 0));
						if (!relatif || nat->TrouveReglage(k.CStr()) >= 0 || nat->TrouveEntree(k.CStr()) >= 0 || !NkTexLireNombre(m.valeur[i].CStr(), x)) {
							++i;
							continue;
						}
						local.cle.PushBack(k);
						local.valeur.PushBack(m.valeur[i]);
						m.cle.Erase(m.cle.Begin() + i);
						m.valeur.Erase(m.valeur.Begin() + i);
					}
					if (local.cle.Size()) {
						if (!Variante(local, rep, n))
							return false;
						rep = NkString();
						change = true;
						if (!m.cle.Size() && nb < 2) {
							Ajout(rep, "regle ", tete.CStr());
							return true;
						}
					}
				}
				if (pt && nb > 1) {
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
			if (Est(v, "prise") || Est(v, "exposer")) {
				const bool prise = v[0] == 'p', non = nb == 3 && Est(NkTexNormalise(m.Nu(2)).CStr(), "non");
				if (nb < 2 || m.cle.Size() || (prise && nb > 2 && nb != 4 && !non) || (!prise && nb > 3))
					return Manque(prise ? "prise nom reglage [noir blanc] ; « non » la ferme" : "exposer nom reglage [\"Nom affiche\"] ; « non » le retire");
				const NkNodeId n = Exiger(m.Nu(0), rep);
				if (n == graph::NK_NODE_INVALID)
					return false;
				const NkTexNature *nat = NatureDe(g.Find(n));
				const NkString lu = NkTexNormalise(m.Nu(1));
				const int32 k = nat->TrouveReglage(lu.CStr());
				if (k < 0 || nat->reglages[k].calque) {
					Ajout(rep, g.Find(n)->label.CStr(), " (", nat->cle, ") n'a pas de reglage « ", m.Nu(1));
					rep.Append(" ».");
					NkVector<const char *> noms;
					for (uint32 i = 0; i < nat->nReglages; ++i)
						if (!nat->reglages[i].calque)
							noms.PushBack(nat->reglages[i].nom);
					Proposer(rep, lu.CStr(), noms.Data(), (uint32)noms.Size());
					return false;
				}
				const NkTexReglage &r = nat->reglages[k];
				if (prise) {
					NkVector<NkTexPriseImage> p;
					if (!non && !OuvrirPrise(n, r.nom, rep))
						return false;
					NkTexLirePrises(g, n, p);
					for (usize i = 0; i < p.Size(); ++i) {
						if (!Est(p[i].reglage.CStr(), r.nom))
							continue;
						if (non)
							p.Erase(p.Begin() + i);
						else if (nb == 4) {
							NkTexPriseImage &q = p[i];
							if (!NkTexLireNombre(m.Nu(2), q.noir) || !NkTexLireNombre(m.Nu(3), q.blanc) || q.noir < r.mini || q.noir > r.maxi || q.blanc < r.mini || q.blanc > r.maxi) {
								Ajout(rep, "les valeurs du noir et du blanc de ", r.nom, " vont de ", NkTexEcrireNombre(r.mini).CStr(), " a ");
								Ajout(rep, NkTexEcrireNombre(r.maxi).CStr(), ".");
								return false;
							}
						}
						break;
					}
					PoserPrises(n, NkTexEcrirePrises(p).CStr());
					Ajout(rep, non ? "prise fermee : " : "prise ouverte : ", g.Find(n)->label.CStr(), ".", r.nom);
					return change = true;
				}
				NkVector<NkTexExpose> ex;
				NkTexLireExposes(g, ex);
				NkString t, nom = nb == 3 ? NkString(m.Nu(2)) : NkTexAffiche(r.nom);
				NkString propre; // « ; » separe les reglages exposes
				for (const char *c = nom.CStr(); *c; ++c)
					if (*c != ';' && *c != '"')
						propre.Append(*c);
				bool la = false;
				for (const NkTexExpose &q : ex) {
					if (q.noeud != n)
						continue;
					const bool lui = Est(q.reglage.CStr(), r.nom);
					la = la || lui;
					if (!lui || !non)
						Ajout(t, t.Empty() ? "" : "; ", q.reglage.CStr(), " ", lui ? propre.CStr() : q.nom.CStr());
				}
				if (!la && !non)
					Ajout(t, t.Empty() ? "" : "; ", r.nom, " ", propre.CStr());
				if (t.Empty())
					g.RemoveProp(n, NK_TP_EXPOSES);
				else
					g.SetProp(n, NK_TP_EXPOSES, graph::NkValueText(Type(g, NK_TT_TEXTE), t.CStr()));
				Ajout(rep, non ? "retire des reglages de la matiere : " : "dans les reglages de la matiere : ", propre.Empty() || non ? r.nom : propre.CStr());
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
				{ // ses prises d'image : celles dont le nouveau type a le reglage
					NkVector<NkTexPriseImage> p, garde;
					for (usize i = 0; i < vieux.props.Size(); ++i)
						if (vieux.props[i].name == NkString(NK_TP_PRISES))
							g.SetProp(id, NK_TP_PRISES, vieux.props[i].value);
					NkTexLirePrises(g, id, p);
					for (const NkTexPriseImage &q : p) {
						const int32 k = nat->TrouveReglage(q.reglage.CStr());
						if (k >= 0 && NkTexEstNombre(nat->reglages[k]))
							garde.PushBack(q);
					}
					PoserPrises(id, NkTexEcrirePrises(garde).CStr());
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
					if (l->toNode == n && NatureDe(b)->TrouveEntree(L.b.CStr()) < 0) { // un reglage lu dans une image
						if (g.Find(id)->FindSocket(L.b.CStr(), NkSocketDir::Input) < 0)
							L.b = NkString();
					} else if (l->toNode == n && nat->TrouveEntree(L.b.CStr()) < 0)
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
				if (const NkGraphValue *q = g.FindProp(id, NK_TP_PRISES))
					PoserPrises(id, NkString(q->text).CStr());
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
				if (Est(m.Nu(0), "neufs")) // sans deplacer ce qui est deja place
					RangerNeufs();
				else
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
				bool sansCouleur = false;
				for (usize k = 0; s && k < 2 && k < s->sockets.Size(); ++k) { // couleur, rugosite
					const NkGraphValue *c0 = g.SocketDefault(s->id, s->sockets[k].name.CStr(), NkSocketDir::Input);
					if (g.IncomingOf(s->id, (int32)k) || (c0 && c0->IsSet()))
						continue; // une valeur POSEE est un choix, pas un oubli
					sansCouleur = sansCouleur || k == 0;
					Ajout(rep, "sortie.", s->sockets[k].name.CStr(), k ? " n'est reliee a rien : une valeur unie.\n" : " n'est reliee a rien : la matiere est grise.\n");
				}
				if (s) { // une hauteur existe, et la sortie ne la lit pas : le relief est perdu
					const int32 h = s->FindSocket("hauteur", NkSocketDir::Input);
					const NkGraphValue *c0 = g.SocketDefault(s->id, "hauteur", NkSocketDir::Input);
					for (uint32 i = 0; i < g.RawNodeCount() && !g.IncomingOf(s->id, h) && !(c0 && c0->IsSet()); ++i) {
						const NkNode *n = g.RawNodeAt(i);
						if (!n || !n->alive || n->FindSocket("hauteur", NkSocketDir::Output) < 0)
							continue;
						Ajout(rep, "sortie.hauteur n'est reliee a rien : pas de relief. « relier ", n->label.CStr(), ".hauteur -> sortie.hauteur » ?\n");
						break;
					}
				}
				for (uint32 i = 0; i < g.RawNodeCount(); ++i) { // un bout de chaine que personne ne lit
					const NkNode *n = g.RawNodeAt(i);
					if (!n || !n->alive || Est(n->type.CStr(), "sortie"))
						continue;
					bool lu = false;
					for (uint32 k = 0; k < g.LinkCount() && !lu; ++k)
						lu = g.LinkAt(k) && g.LinkAt(k)->fromNode == n->id;
					const NkTexNature *nat = NatureDe(n);
					if (!lu) {
						Ajout(rep, n->label.CStr(), " (", nat->cle, ") n'est lu par personne");
						if (sansCouleur && nat->nSorties && nat->sorties[0].couleur)
							Ajout(rep, " : « relier ", n->label.CStr(), " -> sortie.couleur » ?");
						rep.Append(".\n");
					}
				}
				NkVector<graph::NkGraphDiag> diags; // les controles generiques du graphe (prises inconnues, cycles...)
				g.Validate(diags);
				for (usize i = 0; i < diags.Size(); ++i)
					if (diags[i].issue != graph::NkGraphIssue::DefaultTypeMismatch) // un gris sur une entree de couleur est permis ici
						Ajout(rep, "graphe : ", graph::NkGraphIssueName(diags[i].issue), "\n");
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
			if (Est(v, "refaire")) { // « comment c'est fait » : le meme motif a cote, avec les seuls elements de base
				const NkNodeId n = nb ? Exiger(m.Nu(0), rep) : graph::NK_NODE_INVALID;
				if (n == graph::NK_NODE_INVALID)
					return nb ? false : Manque("refaire nom");
				const NkString type = g.Find(n)->type;
				NkString dernier, e;
				const NkString lignes = NkTexRefaireTexte(*this, type.CStr(), dernier);
				if (lignes.Empty()) {
					Ajout(rep, "« ", type.CStr(), " » n'a pas encore sa recette en elements de base.");
					return false;
				}
				++mLot; // un seul cran, celui d'Executer
				const uint32 refus = ExecuterTexte(lignes.CStr(), e);
				--mLot;
				if (refus) {
					Ajout(rep, "recette defectueuse : ", e.CStr());
					return false;
				}
				RangerNeufs();
				Ajout(rep, "refait a cote ; regarde le noeud ", dernier.CStr());
				return change = true;
			}
			if (Est(v, "variante"))
				return change = Variante(m, rep);
			if (Est(v, "palette"))
				return change = Palette(m, rep);
			if (Est(v, "couche"))
				return change = Couche(m, rep);
			if (Est(v, "pile"))
				return Empiler(m.nu, m.cle, m.valeur, rep, change);
			if (Est(v, "dessous")) { // « dessous rouille_flou entree=hauteur » : le fichier garde ce que la pile a note
				const NkNodeId n = nb ? Exiger(m.Nu(0), rep) : graph::NK_NODE_INVALID;
				if (n == graph::NK_NODE_INVALID)
					return nb ? false : Manque("dessous nom entree=carte");
				NkString t;
				for (usize i = 0; i < m.cle.Size(); ++i) {
					if (NatureDe(g.Find(n))->TrouveEntree(m.cle[i].CStr()) < 0 || NatureDe(g.Find(Trouve("sortie")))->TrouveEntree(m.valeur[i].CStr()) < 0)
						return Manque("dessous nom entree=couleur|rugosite|metal|hauteur|occlusion");
					Ajout(t, i ? " " : "", m.cle[i].CStr(), "=", m.valeur[i].CStr());
				}
				if (t.Empty())
					g.RemoveProp(n, NK_TP_DESSOUS);
				else
					g.SetProp(n, NK_TP_DESSOUS, graph::NkValueText(Type(g, NK_TT_TEXTE), t.CStr()));
				rep = NkString("note");
				return change = true;
			}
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

		// (16/12/2026) un noeud porte ses reglages : il est plus haut, et pas le meme d'un type a l'autre. Chaque colonne
		// s'empile donc a la hauteur de SES noeuds (avant : un pas unique de 250, et 230 d'une colonne a l'autre).
		static constexpr float32 kEcartRangee = 36.f;
		static constexpr float32 kPasColonne = NK_TEX_NOEUD_LARGE + 70.f;

		static float32 HauteurDe(const NkNode &n) {
			const NkTexNature *t = NatureDe(&n);
			return t ? NkTexHauteurNoeud(*t) : 200.f;
		}

		/// Un fichier d'avant les reglages sur les noeuds : ses rangees sont trop serrees. Elles s'ecartent toutes du meme
		/// rapport, donc l'ordre et les alignements de son auteur restent. Rien d'autre ne change ; rien a annuler.
		bool NkTexDocument::Desserrer() {
			float32 fois = 1.f, large = 1.f;
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i)
				for (uint32 j = 0; j < mE.g.RawNodeCount(); ++j) {
					const NkNode *a = mE.g.RawNodeAt(i), *b = mE.g.RawNodeAt(j);
					if (i == j || !a || !b || !a->alive || !b->alive)
						continue;
					const float32 dx = b->x - a->x, dy = b->y - a->y, h = HauteurDe(*a) + 16.f;
					if (dx > -120.f && dx < 120.f && dy >= 120.f && dy < h)
						fois = math::NkMax(fois, h / dy);
					if (dy > -60.f && dy < 60.f && dx >= 150.f && dx < NK_TEX_NOEUD_LARGE + 40.f) // deux voisins d'une rangee
						large = math::NkMax(large, (NK_TEX_NOEUD_LARGE + 40.f) / dx);
				}
			if (fois <= 1.f && large <= 1.f)
				return false;
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i)
				if (const NkNode *a = mE.g.RawNodeAt(i))
					if (NkNode *n = a->alive ? mE.g.Find(a->id) : nullptr) {
						n->x *= large;
						n->y *= fois;
					}
			return true;
		}

		void NkTexDocument::Ranger() {
			// la colonne d'un noeud : le plus long chemin qui le mene a un puits
			NkVector<NkNodeId> o;
			if (!mE.g.TopoSort(o))
				return;
			NkVector<int32> col;
			NkVector<float32> bas;
			col.Resize(o.Size(), 0);
			bas.Resize(o.Size() + 1, 0.f);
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
				n->x = -kPasColonne * (float32)col[i];
				n->y = bas[(usize)col[i]];
				bas[(usize)col[i]] += HauteurDe(*n) + kEcartRangee;
			}
		}

		void NkTexDocument::RangerNeufs() {
			// Les noeuds jamais places (en 0, 0) vont SOUS les autres, par colonne ; rien d'autre ne bouge.
			NkVector<NkNodeId> o;
			if (!mE.g.TopoSort(o))
				return;
			float32 bas = 0.f;
			NkVector<NkNodeId> neufs;
			for (usize i = 0; i < o.Size(); ++i) {
				const NkNode *n = mE.g.Find(o[i]);
				if (n->x == 0.f && n->y == 0.f && !Est(n->type.CStr(), "sortie"))
					neufs.PushBack(o[i]);
				else
					bas = math::NkMax(bas, n->y + HauteurDe(*n) + kEcartRangee);
			}
			float32 haute = 0.f; ///< le plus haut noeud de la ligne en cours
			for (usize i = 0; i < neufs.Size(); ++i) { // le plus en amont a gauche, quatre par ligne
				NkNode *n = mE.g.Find(neufs[i]);
				if (i && !(i % 4)) {
					bas += haute + kEcartRangee;
					haute = 0.f;
				}
				n->x = -kPasColonne * (float32)(4 - (int32)(i % 4));
				n->y = bas;
				haute = math::NkMax(haute, HauteurDe(*n));
			}
		}

		void NkTexDocument::Recoudre(NkNodeId id, NkString &rep) {
			const NkNode *n = mE.g.Find(id);
			const NkTexNature *nat = NatureDe(n);
			// L'entree PRINCIPALE : la premiere reliee qui porte une image (un masque, un champ la
			// guident, ils ne la portent pas) ; sinon la premiere constante posee.
			auto Guide = [&](uint32 k) {
				const char *e = nat->entrees[k].nom;
				return Est(e, "masque") || Est(e, "champ") || Est(e, "densite");
			};
			NkNodeId de = graph::NK_NODE_INVALID;
			NkString sortieDe;
			NkGraphValue constante;
			for (uint32 k = 0; k < nat->nEntrees && de == graph::NK_NODE_INVALID; ++k)
				if (!Guide(k))
					if (const graph::NkLink *l = mE.g.IncomingOf(id, n->FindSocket(nat->entrees[k].nom, NkSocketDir::Input))) {
						de = l->fromNode;
						sortieDe = mE.g.Find(de)->sockets[(usize)l->fromSocket].name;
					}
			for (uint32 k = 0; k < nat->nEntrees && de == graph::NK_NODE_INVALID && !constante.IsSet(); ++k)
				if (!Guide(k))
					if (const NkGraphValue *v = mE.g.SocketDefault(id, nat->entrees[k].nom, NkSocketDir::Input))
						constante = *v;
			NkVector<NkNodeId> vers;
			NkVector<NkString> entree;
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
				const NkNode *q = mE.g.RawNodeAt(i);
				for (usize k = 0; q && q->alive && k < q->sockets.Size(); ++k) {
					const graph::NkLink *l = mE.g.IncomingOf(q->id, (int32)k);
					if (l && l->fromNode == id) {
						vers.PushBack(q->id);
						entree.PushBack(q->sockets[k].name);
					}
				}
			}
			mE.g.RemoveNode(id);
			for (usize i = 0; i < vers.Size(); ++i) {
				const NkNode *q = mE.g.Find(vers[i]);
				if (de != graph::NK_NODE_INVALID) {
					if (mE.g.Connect(de, sortieDe.CStr(), vers[i], entree[i].CStr()) == graph::NkLinkError::Ok)
						Ajout(rep, " ; ", mE.g.Find(de)->label.CStr(), " relie a ", q->label.CStr(), (NkString(".") + entree[i]).CStr());
				} else if (constante.IsSet()) {
					// la valeur du catalogue ne s'ecrit pas : le document d'avant la couche revient au bit
					const NkTexNature *nq = NatureDe(q);
					if (nq->TrouveEntree(entree[i].CStr()) < 0)
						continue; // un reglage : il garde son nombre
					const float32 defaut = nq->entrees[nq->TrouveEntree(entree[i].CStr())].defaut;
					const bool meme = constante.numbers.Size() == 1 && constante.numbers[0] == defaut;
					mE.g.SetSocketDefault(vers[i], entree[i].CStr(), NkSocketDir::Input, meme ? NkGraphValue() : constante);
				}
			}
		}

		bool NkTexDocument::Couche(Mots &m, NkString &rep) {
			NkTexCouche c;
			static const char *const kCles[] = {"motif", "couleur", "quantite", "echelle", "opacite", "rugosite", "metal", "relief", "graine", "matiere"};
			static const char *const kAutres[][2] = {{"color", "couleur"}, {"teinte", "couleur"}, {"densite", "quantite"}, {"presence", "quantite"}, {"quantity", "quantite"},
													 {"scale", "echelle"}, {"echelle_x", "echelle"}, {"opacity", "opacite"}, {"roughness", "rugosite"}, {"hauteur", "relief"}, {"seed", "graine"}, {"type", "motif"}};
			for (usize i = 0; i < m.nu.Size(); ++i) // « couche rouille taches », « couche rayures » : le motif sans sa cle
				if (const char *k = NkTexCoucheMotif(m.nu[i].CStr())) {
					c.motif = NkString(k);
					if (m.nu.Size() > 1)
						m.nu.Erase(m.nu.Begin() + i);
					break;
				}
			c.nom = m.nu.Size() ? NomPropre(m.Nu(0)) : NkString();
			for (usize i = 0; i < m.cle.Size(); ++i) {
				NkString k = NkTexNormalise(m.cle[i].CStr());
				for (auto &a : kAutres)
					if (Est(k.CStr(), a[0]))
						k = NkString(a[1]);
				const char *v = m.valeur[i].CStr();
				if (Est(k.CStr(), "motif")) {
					c.motif = NkTexNormalise(v);
					continue;
				}
				if (Est(k.CStr(), "matiere") || Est(k.CStr(), "modele")) {
					const NkTexModele *mo = NkTexTrouveModele(v);
					if (!mo) {
						NkVector<const char *> noms;
						for (uint32 q = 0; q < NkTexModeleCount(); ++q)
							noms.PushBack(NkTexModeleAt(q).cle);
						Ajout(rep, "couche : pas de modele « ", v, " ».");
						Proposer(rep, NkTexNormalise(v).CStr(), noms.Data(), (uint32)noms.Size());
						return false;
					}
					c.matiere = NkString(mo->cle);
					continue;
				}
				if (Est(k.CStr(), "couleur")) {
					if (!NkTexLireCouleur(v, c.couleur)) {
						Ajout(rep, "couche : couleur attend #rrggbb ou un nom de couleur (recu « ", v, " »).");
						return false;
					}
					c.aCouleur = true;
					continue;
				}
				float32 x = 0.f;
				const bool nombre = NkTexLireNombre(v, x);
				struct {
						const char *nom;
						float32 mini, maxi;
						float32 *ou;
				} T[] = {{"quantite", 0.01f, 1.f, &c.quantite}, {"echelle", 1.f, 256.f, &c.echelle}, {"opacite", 0.f, 1.f, &c.opacite}, {"rugosite", 0.f, 1.f, &c.rugosite}, {"metal", 0.f, 1.f, &c.metal}, {"relief", -1.f, 1.f, &c.relief}};
				bool connu = false, bon = false;
				for (auto &t : T)
					if (Est(k.CStr(), t.nom)) {
						connu = true;
						bon = nombre && x >= t.mini && x <= t.maxi;
						if (bon)
							*t.ou = x;
						else
							Ajout(rep, "couche : ", t.nom, " attend un nombre de ", NkTexEcrireNombre(t.mini).CStr(), (NkString(" a ") + NkTexEcrireNombre(t.maxi)).CStr());
					}
				c.aRelief = c.aRelief || (bon && Est(k.CStr(), "relief"));
				if (Est(k.CStr(), "graine")) {
					connu = true;
					bon = nombre && x >= 0.f && x <= 99999.f;
					c.graine = (int32)x;
					if (!bon)
						rep.Append("couche : graine attend un entier de 0 a 99999");
				}
				if (!connu) {
					Ajout(rep, "couche n'a pas de reglage « ", m.cle[i].CStr(), " ».");
					Proposer(rep, k.CStr(), kCles, (uint32)(sizeof(kCles) / sizeof(kCles[0])));
					return false;
				}
				if (!bon) {
					Ajout(rep, " (recu « ", v, " »).");
					return false;
				}
			}
			NkString lignes, e;
			// Redire une couche la REFAIT : « couche rouille quantite=0.6 ... » n'en empile pas une seconde.
			bool refaite = false;
			{
				NkString mot = c.nom.Empty() ? c.motif : c.nom;
				for (uint32 i = 0; i < mE.g.RawNodeCount() && !refaite; ++i) {
					const NkNode *q = mE.g.RawNodeAt(i);
					const NkGraphValue *t = q && q->alive ? mE.g.FindProp(q->id, NK_TP_GROUPE) : nullptr;
					refaite = t && NomPropre(t->text.CStr()) == mot;
				}
				if (refaite) {
					if (!NkTexCoucheTexte(*this, c, lignes, rep)) // fausse : l'ancienne reste
						return false;
					lignes = NkString("retirer ");
					lignes.Append(mot);
					++mLot;
					ExecuterTexte(lignes.CStr(), e);
					--mLot;
					lignes = NkString();
				}
			}
			if (!NkTexCoucheTexte(*this, c, lignes, rep))
				return false;
			++mLot; // un lot factice, comme « modele » : un seul cran, celui d'Executer
			const uint32 refus = ExecuterTexte(lignes.CStr(), e);
			--mLot;
			if (refus) {
				Ajout(rep, "couche impossible : ", e.CStr());
				return false;
			}
			RangerNeufs();
			Ajout(rep, "couche ", c.nom.Empty() ? c.motif.CStr() : c.nom.CStr(), refaite ? " refaite (motif " : " posee (motif ", c.motif.CStr(), ")");
			return true;
		}

		bool NkTexDocument::Variante(Mots &m, NkString &rep, NkNodeId seul) {
			float32 graine = 0.f, teinte = 0.f, ech = 1.f, sat = 1.f, lum = 1.f, rug = 0.f, relief = 1.f;
			float32 mat = 0.f, brillant = 0.f;	// l'adjectif dit le sens : un petit modele se trompe de signe sur « rugosite »
			float32 chaleur = 0.f;				// -1 froid, 1 chaud : du rouge contre du bleu, a luminance egale
			float32 taille = 1.f, nombre = 1.f; // « taille=2 » : deux fois plus gros ; « nombre=2 » : deux fois plus d'elements
			static const char *const kAutres[][2] = {{"luminosite", "lumiere"}, {"clarte", "lumiere"}, {"seed", "graine"}, {"scale", "echelle"}, {"couleur", "teinte"}, {"rugosity", "rugosite"}, {"grosseur", "taille"}, {"size", "taille"}, {"quantite", "nombre"}, {"brillance", "brillant"}, {"brillante", "brillant"}, {"mate", "mat"}, {"chaud", "chaleur"}, {"temperature", "chaleur"}};
			struct {
					const char *nom;
					float32 *v;
					float32 mini, maxi;
			} T[] = {{"graine", &graine, 0.f, 999.f}, {"teinte", &teinte, -180.f, 180.f}, {"echelle", &ech, 0.1f, 8.f}, {"saturation", &sat, 0.f, 4.f}, {"lumiere", &lum, 0.f, 4.f}, {"rugosite", &rug, -1.f, 1.f}, {"relief", &relief, 0.f, 20.f}, {"taille", &taille, 0.125f, 10.f}, {"nombre", &nombre, 0.1f, 8.f}, {"mat", &mat, 0.f, 1.f}, {"brillant", &brillant, 0.f, 1.f}, {"chaleur", &chaleur, -1.f, 1.f}};
			for (usize i = 0; i < m.cle.Size(); ++i) {
				bool vu = false;
				for (auto &a : kAutres)
					if (Est(NkTexNormalise(m.cle[i].CStr()).CStr(), a[0]))
						m.cle[i] = NkString(a[1]);
				for (auto &t : T)
					if (Est(t.nom, NkTexNormalise(m.cle[i].CStr()).CStr()))
						vu = NkTexLireNombre(m.valeur[i].CStr(), *t.v) && *t.v >= t.mini && *t.v <= t.maxi;
				if (!vu) {
					Ajout(rep, "variante : « ", m.cle[i].CStr(), "=", m.valeur[i].CStr(), " » refuse. Permis : graine (0 a 999), teinte (-180 a 180), taille (0.125 a 10, 2 : plus gros), nombre (0.1 a 8, 2 : plus d'elements), saturation et lumiere (0 a 4), chaleur (-1 froid a 1 chaud), mat et brillant (0 a 1), rugosite (-1 brillant a 1 mat), relief (0 a 20, multiplie).");
					return false;
				}
			}
			if (!m.cle.Size()) {
				rep = NkString("forme attendue : variante graine=3 teinte=20 echelle=2 saturation=1 lumiere=1 rugosite=0.2 relief=2");
				return false;
			}
			ech *= nombre / taille;
			rug += mat - brillant;
			rug = rug < -1.f ? -1.f : (rug > 1.f ? 1.f : rug);
			auto Virer = [&](float32 c[3]) {
				float32 q[3] = {c[0], c[1], c[2]};
				NkTexTeinter(q, teinte, sat, lum, c);
				if (chaleur != 0.f) {
					const float32 avant = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
					c[0] *= 1.f + 0.45f * chaleur;
					c[2] *= 1.f - 0.45f * chaleur;
					const float32 apres = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
					for (int32 k = 0; k < 3 && apres > 1e-6f; ++k)
						c[k] *= avant / apres;
				}
			};
			static const char *const kEchelles[] = {"echelle_x", "echelle_y", "colonnes", "rangees", "repeter_x", "repeter_y", "fils_x", "fils_y"};
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				const NkTexNature *nat = n && n->alive ? NatureDe(n) : nullptr;
				if (!nat || (seul != graph::NK_NODE_INVALID && n->id != seul))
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
					} else if (teinte != 0.f || sat != 1.f || lum != 1.f || chaleur != 0.f) {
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
			const NkNodeId so = Trouve("sortie");
			if (relief != 1.f) {
				const NkGraphValue *pv = mE.g.FindProp(so, "relief");
				const float32 r = (pv ? pv->numbers[0] : 2.f) * relief;
				mE.g.SetProp(so, "relief", graph::NkValueReal(Type(mE.g, NK_TT_REEL), r > 100.f ? 100.f : r));
			}
			if (rug != 0.f) {
				const int32 s = mE.g.Find(so)->FindSocket("rugosite", NkSocketDir::Input);
				const graph::NkLink *l = mE.g.IncomingOf(so, s);
				auto Borner = [](float32 x) { return x < 0.f ? 0.f : (x > 1.f ? 1.f : x); };
				if (!l) {
					const NkGraphValue *c = mE.g.SocketDefault(so, "rugosite", NkSocketDir::Input);
					mE.g.SetSocketDefault(so, "rugosite", NkSocketDir::Input, graph::NkValueReal(Type(mE.g, NK_TT_GRIS), Borner((c && c->numbers.Size() ? c->numbers[0] : 0.5f) + rug)));
				} else {
					// Un noeud de calcul a nous, entre la source et la sortie ; une seconde variante le regle.
					NkNodeId a = Trouve("ajuste_rugosite");
					float32 d = rug;
					if (a == graph::NK_NODE_INVALID) {
						const NkNodeId de = l->fromNode;
						const NkString sn = mE.g.Find(de)->sockets[(usize)l->fromSocket].name;
						a = AjouterNoeud(*NkTexTrouveNature("math"), "ajuste_rugosite");
						mE.g.Find(a)->x = mE.g.Find(so)->x - 130.f;
						mE.g.Find(a)->y = mE.g.Find(so)->y + 95.f;
						mE.g.Connect(de, sn.CStr(), a, "a");
						mE.g.Connect(a, "valeur", so, "rugosite");
					} else if (const NkGraphValue *b = mE.g.SocketDefault(a, "b", NkSocketDir::Input)) {
						const NkGraphValue *op = mE.g.FindProp(a, "operation");
						d += op && Est(op->text.CStr(), "soustraire") ? -b->numbers[0] : b->numbers[0];
					}
					mE.g.SetProp(a, "operation", graph::NkValueText(Type(mE.g, NK_TT_TEXTE), d < 0.f ? "soustraire" : "ajouter"));
					mE.g.SetSocketDefault(a, "b", NkSocketDir::Input, graph::NkValueReal(Type(mE.g, NK_TT_GRIS), Borner(d < 0.f ? -d : d)));
				}
			}
			rep = NkString("variante posee");
			return true;
		}

		NkNodeId NkTexDocument::NoeudCouleur(bool rampe) const {
			NkVector<NkNodeId> file;
			NkNodeId cible = graph::NK_NODE_INVALID;
			const NkNode *s = mE.g.Find(Trouve("sortie"));
			if (const graph::NkLink *l = s ? mE.g.IncomingOf(s->id, 0) : nullptr)
				file.PushBack(l->fromNode);
			NkVector<NkTexCalque> pile;
			NkTexLirePile(*this, pile);
			for (usize i = 0; i < file.Size() && cible == graph::NK_NODE_INVALID; ++i) {
				const NkNode *n = mE.g.Find(file[i]);
				if (Est(n->type.CStr(), "rampe") || (!rampe && Est(n->type.CStr(), "uniforme")))
					cible = n->id;
				// Sous une couche (rouille, mousse), la matiere est au FOND : la rampe de la couche n'est pas la sienne.
				const NkGraphValue *gr = mE.g.FindProp(n->id, NK_TP_GROUPE);
				bool couche = gr && Est(n->type.CStr(), "melange") && (Trouve((NomPropre(gr->text.CStr()) + NkString("_teinte")).CStr()) != graph::NK_NODE_INVALID || Trouve((NomPropre(gr->text.CStr()) + NkString("_motif")).CStr()) != graph::NK_NODE_INVALID);
				for (usize k = 0; k < pile.Size(); ++k)
					couche = couche || pile[k].canaux[0].noeud == n->id;
				const int32 fond = couche ? n->FindSocket("fond", NkSocketDir::Input) : -1;
				for (usize k = 0; k < n->sockets.Size() && file.Size() < 256; ++k)
					if (const graph::NkLink *l = fond < 0 || (int32)k == fond ? mE.g.IncomingOf(n->id, (int32)k) : nullptr)
						file.PushBack(l->fromNode);
			}
			return cible;
		}

		bool NkTexDocument::Palette(Mots &m, NkString &rep) {
			// la rampe a teindre : nommee, sinon la premiere trouvee en remontant de sortie.couleur
			NkNodeId cible = graph::NK_NODE_INVALID;
			NkVector<NkTexArret> c;
			const char *photo = nullptr;
			for (usize i = 0; i < m.nu.Size(); ++i) {
				NkTexArret a;
				const NkNode *q = mE.g.Find(Trouve(m.nu[i].CStr()));
				if (q && Est(q->type.CStr(), "rampe")) // une rampe nommee « mousse » passe avant la couleur mousse
					cible = q->id;
				else if (NkTexLireCouleur(m.nu[i].CStr(), a.c))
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
			if (cible == graph::NK_NODE_INVALID)
				cible = NoeudCouleur(true);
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
			{ // une rampe qui allait du clair au sombre (le marbre et ses veines) garde son sens
				const NkGraphValue *pv = mE.g.FindProp(cible, "arrets");
				NkVector<NkTexArret> a;
				if (pv && NkTexLireRampe(pv->text.CStr(), a) && a.Size() > 1 && Lum(a[0].c) > Lum(a[a.Size() - 1].c) + 0.02f)
					for (usize i = 0, j = c.Size() - 1; i < j; ++i, --j) {
						const NkTexArret q = c[i];
						c[i] = c[j];
						c[j] = q;
					}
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
			NkString base(dossier);
			Ajout(base, "/", NomPropre(mE.titre.CStr()).CStr());
			if (exporte.version == mVersion && exporte.taille == taille && exporte.base == base) {
				bool la = true;
				const char *const kF[] = {"_couleur.png", "_normale.png", "_orm.png", "_hauteur.png", ".nktexg"};
				for (const char *f : kF)
					la = la && NkFile::Exists((base + NkString(f)).CStr());
				if (la) {
					rep = exporte.reponse;
					return true;
				}
			}
			NkTexCartes c;
			if (!Calculer(taille, c, &rep))
				return false;
			const struct {
					const char *suffixe;
					const NkTexImage *im;
					bool srgb;
			} T[] = {{"_couleur.png", &c.couleur, true}, {"_normale.png", &c.normale, false}, {"_orm.png", &c.orm, false}, {"_hauteur.png", &c.hauteur, false}};
			for (auto &t : T) {
				NkString f = base;
				f.Append(t.suffixe);
				if (!NkTexEcrirePNG(*t.im, f.CStr(), t.srgb, &t == &T[0] ? &c.opacite : nullptr)) {
					Ajout(rep, "ecriture impossible : ", f.CStr(), " (le dossier existe-t-il ?)");
					return false;
				}
			}
			if (c.opacite.Valide() && !NkTexEcrirePNG(c.opacite, (base + NkString("_opacite.png")).CStr(), false)) {
				Ajout(rep, "ecriture impossible : ", base.CStr(), "_opacite.png");
				return false;
			}
			NkString doc, f = base;
			Ecrire(doc);
			f.Append(".nktexg");
			if (!NkFile::WriteAllText(f.CStr(), doc.CStr())) {
				Ajout(rep, "ecriture impossible : ", f.CStr());
				return false;
			}
			Ajout(rep, "exporte ", base.CStr(), "_couleur, _normale, _orm, _hauteur (.png) et .nktexg");
			if (c.opacite.Valide())
				Ajout(rep, " ; la decoupe est dans la transparence de _couleur et dans _opacite.png");
			exporte = Export();
			exporte.version = mVersion;
			exporte.taille = taille;
			exporte.base = base;
			exporte.reponse = rep;
			return true;
		}

		bool NkTexEcrirePNG(const NkTexImage &im, const char *chemin, bool srgb, const NkTexImage *opacite) {
			const bool trouee = opacite && opacite->w == im.w && opacite->h == im.h && opacite->Valide();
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
					l[x * 4 + 3] = trouee ? (uint8)(int32)(opacite->Gris(x, y) * 255.f + 0.5f) : (uint8)255;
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
					if (n.reglages[k].calque)
						continue;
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
				if (n->reglages[k].calque)
					continue;
				Ajout(o, "reglage ", n->reglages[k].nom, " : ");
				Attente(o, n->reglages[k]);
				Ajout(o, " ; ", n->reglages[k].aide ? n->reglages[k].aide : "", "\n");
			}
			return true;
		}

	} // namespace textures
} // namespace nkentseu
