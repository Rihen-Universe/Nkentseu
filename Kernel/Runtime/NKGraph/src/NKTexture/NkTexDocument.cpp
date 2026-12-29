// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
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
#include "NKTexture/NkTexStack.h"
#include "NKTexture/NkTexSettings.h"

namespace nkentseu {
	namespace textures {

		using graph::NkGraphValue;
		using graph::NkNode;
		using graph::NkNodeGraph;
		using graph::NkNodeId;
		using graph::NkSocketDir;

		namespace {
			constexpr uint32 kHistoryMax = 100;
			bool sJobScatter = false;

			bool Equals(const char *a, const char *b) {
				while (*a && *a == *b) {
					++a;
					++b;
				}
				return *a == *b;
			}

			void Append(NkString &s, const char *a, const char *b = "", const char *c = "", const char *d = "",
						const char *e = "") {
				s.Append(a);
				s.Append(b);
				s.Append(c);
				s.Append(d);
				s.Append(e);
			}

			int32 Length(const char *s) {
				int32 n = 0;
				while (s[n])
					++n;
				return n;
			}

			/// Distance d'edition, bornee a 23 lettres : pour « vouliez-vous dire ».
			int32 Distance(const char *a, const char *b) {
				const int32 n = Length(a), m = Length(b);
				if (n > 23 || m > 23)
					return 99;
				int32 l[24];
				for (int32 j = 0; j <= m; ++j)
					l[j] = j;
				for (int32 i = 1; i <= n; ++i) {
					int32 diag = l[0];
					l[0] = i;
					for (int32 j = 1; j <= m; ++j) {
						const int32 top = l[j], sub = diag + (a[i - 1] == b[j - 1] ? 0 : 1);
						int32 v = top + 1 < l[j - 1] + 1 ? top + 1 : l[j - 1] + 1;
						l[j] = v < sub ? v : sub;
						diag = top;
					}
				}
				return l[m];
			}

			void Propose(NkString &rep, const char *wanted, const char *const *names, uint32 n) {
				int32 better = 99;
				uint32 q = 0;
				for (uint32 i = 0; i < n; ++i) {
					const int32 d = Distance(wanted, names[i]);
					if (d < better) {
						better = d;
						q = i;
					}
				}
				if (better <= 3 && better < Length(wanted))
					Append(rep, " Vouliez-vous dire « ", names[q], " » ?");
				rep.Append(" Permis : ");
				for (uint32 i = 0; i < n; ++i)
					Append(rep, i ? ", " : "", names[i]);
				rep.Append(".");
			}

			/// Un nom de noeud : lettres, chiffres, soulignes.
			NkString NameOwn(const char *s) {
				const NkString n = NkTexNormalize(s);
				NkString o;
				for (const char *p = n.CStr(); *p; ++p)
					o.Append(((*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9')) ? *p : '_');
				return o;
			}

			NkString Quotes(const char *s) {
				NkString o("\"");
				for (; *s; ++s)
					o.Append(*s == '"' ? '\'' : (*s == '\n' ? ' ' : *s));
				o.Append('"');
				return o;
			}

			const NkTexKind *KindOf(const NkNode *n) {
				return n ? NkTexFindKind(n->type.CStr()) : nullptr;
			}

			graph::NkTypeId Type(const NkNodeGraph &g, const char *name) {
				return g.FindType(name);
			}

			void Pending(NkString &rep, const NkTexSetting &r) {
				switch (r.category) {
					case NkTexCategory::NK_TexCategory_Real:
					case NkTexCategory::NK_TexCategory_Integer:
						Append(rep,
							   r.category == NkTexCategory::NK_TexCategory_Integer ? "un entier de " : "un nombre de ",
							   NkTexWriteNumber(r.minimum).CStr(), " a ", NkTexWriteNumber(r.maximum).CStr());
						break;
					case NkTexCategory::NK_TexCategory_Choice:
						Append(rep, "un mot parmi ", r.text);
						break;
					case NkTexCategory::NK_TexCategory_Color:
						rep.Append("une couleur #rrggbb");
						break;
					case NkTexCategory::NK_TexCategory_Ramp:
						rep.Append("une rampe « 0 #101010; 1 #ffffff »");
						break;
					case NkTexCategory::NK_TexCategory_Text:
						rep.Append("un texte entre guillemets");
						break;
				}
			}

			void Defaults(const NkTexSetting &r, NkString &o) {
				if (r.category == NkTexCategory::NK_TexCategory_Real ||
					r.category == NkTexCategory::NK_TexCategory_Integer) {
					o = NkTexWriteNumber(r.fallback);
					return;
				}
				for (const char *p = r.text ? r.text : "";
					 *p && !(r.category == NkTexCategory::NK_TexCategory_Choice && *p == '|'); ++p)
					o.Append(*p);
			}
		} // namespace

		// ── NOMBRES ──────────────────────────────────────────────────────────────
		bool NkTexReadNumber(const char *s, float32 &out) {
			if (!s)
				return false;
			while (*s == ' ')
				++s;
			const bool neg = *s == '-';
			if (*s == '-' || *s == '+')
				++s;
			float64 m = 0.0, div = 1.0;
			bool digit = false, point = false;
			for (; *s; ++s) {
				if (*s >= '0' && *s <= '9') {
					digit = true;
					m = m * 10.0 + (float64)(*s - '0');
					if (point)
						div *= 10.0;
				} else if ((*s == '.' || *s == ',') && !point)
					point = true;
				else
					break;
			}
			if (*s == '%' && digit) {
				div *= 100.0;
				++s;
			}
			if (!digit || *s)
				return false;
			out = (float32)((neg ? -m : m) / div);
			return true;
		}

		NkString NkTexWriteNumber(float32 v) {
			char b[64];
			for (int32 p = 0; p <= 9; ++p) { // le plus court qui se relit a l'identique
				NkSnprintf(b, sizeof(b), "%.*f", (int)p, (double)v);
				float32 w = 0.f;
				if (NkTexReadNumber(b, w) && w == v)
					break;
			}
			return NkString(Equals(b, "-0") ? "0" : b);
		}

		// ── LES MOTS D'UNE LIGNE ─────────────────────────────────────────────────
		/// Les mots, guillemets respectes ; « a = b », « a=b » et « a=b, » se valent ; la
		/// fleche (-> ou →) disparait.
		struct NkTexDocument::Words {
				NkVector<NkString> bare;	   ///< les mots sans « = », dans l'ordre
				NkVector<NkString> key, value; ///< les reglages

				void Read(const char *p) {
					NkVector<NkString> t;
					NkVector<uint8> cited;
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
						if (!q && (Equals(m.CStr(), "->") || Equals(m.CStr(), "=>") ||
								   Equals(m.CStr(), "\xE2\x86\x92") || Equals(m.CStr(), "vers")))
							continue;
						t.PushBack(m);
						cited.PushBack(q);
					}
					for (usize i = 0; i < t.Size(); ++i) {
						const char *s = t[i].CStr();
						int32 e = 0;
						while (s[e] && s[e] != '=')
							++e;
						if (s[e] == '=' && (e || key.Size() || bare.Size())) {
							NkString k = e ? NkString(s, (usize)e) : NkString();
							NkString v(s + e + 1);
							if (!e && bare.Size()) { // « echelle = 8 » : la cle est le mot d'avant
								k = bare[bare.Size() - 1];
								bare.PopBack();
							}
							if (v.Empty() && !cited[i] && i + 1 < t.Size())
								v = t[++i];
							key.PushBack(k);
							value.PushBack(v);
						} else if (key.Size() && !cited[i] &&
								   (s[0] == '#' || s[0] == ';' || (s[0] >= '0' && s[0] <= '9'))) {
							// « arrets=0 #000; 1 #fff » sans guillemets : la suite de la valeur
							value[value.Size() - 1].Append(" ");
							value[value.Size() - 1].Append(t[i]);
						} else
							bare.PushBack(t[i]);
					}
				}

				const char *Bare(uint32 i) const {
					return i < bare.Size() ? bare[i].CStr() : "";
				}
		};

		// ── LE DOCUMENT ──────────────────────────────────────────────────────────
		NkTexDocument::NkTexDocument() {
			New();
			mPass.Clear();
		}

		void NkTexDocument::New() {
			mE = State();
			mE.title = NkString("Texture");
			const graph::NkTypeId gray = mE.g.RegisterType(NK_TT_GRAY), col = mE.g.RegisterType(NK_TT_COLOR);
			mE.g.RegisterType(NK_TT_REAL);
			mE.g.RegisterType(NK_TT_TEXT);
			mE.g.AllowConversion(gray, col);
			mE.g.AllowConversion(col, gray);
			AddNode(*NkTexFindKind("sortie"), "sortie");
			++mVersion;
		}

		NkNodeId NkTexDocument::FindNode(const char *name) const {
			const NkString v = NameOwn(name);
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				if (n && n->alive && Equals(n->label.CStr(), v.CStr()))
					return n->id;
			}
			return graph::NK_NODE_INVALID;
		}

		NkNodeId NkTexDocument::Require(const char *name, NkString &rep) const {
			const NkNodeId n = FindNode(name);
			if (n != graph::NK_NODE_INVALID)
				return n;
			// « regler rampe ... » : le type a la place du nom. S'il n'y en a qu'un, c'est lui.
			if (const NkTexKind *nat = NkTexFindKind(name)) {
				NkNodeId one = graph::NK_NODE_INVALID;
				NkString list;
				uint32 howmany = 0;
				for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
					const NkNode *q = mE.g.RawNodeAt(i);
					if (!q || !q->alive || !Equals(q->type.CStr(), nat->key))
						continue;
					one = q->id;
					Append(list, howmany++ ? ", " : "", q->label.CStr());
				}
				if (howmany == 1)
					return one;
				if (howmany > 1) {
					Append(rep, "« ", name, " » est un type, et plusieurs noeuds le portent : en nommer un parmi ",
						   list.CStr(), ".");
					return graph::NK_NODE_INVALID;
				}
			}
			Append(rep, "aucun noeud nomme « ", name, " ».");
			NkVector<const char *> names;
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i)
				if (const NkNode *q = mE.g.RawNodeAt(i))
					if (q->alive)
						names.PushBack(q->label.CStr());
			Propose(rep, NameOwn(name).CStr(), names.Data(), (uint32)names.Size());
			return n;
		}

		NkNodeId NkTexDocument::AddNode(const NkTexKind &nat, const char *name) {
			const NkNodeId id = mE.g.AddNode(nat.key, name);
			for (uint32 i = 0; i < nat.nInputs; ++i)
				mE.g.AddSocket(id, nat.inputs[i].name, Type(mE.g, nat.inputs[i].color ? NK_TT_COLOR : NK_TT_GRAY),
							   NkSocketDir::NK_SocketDir_Input);
			for (uint32 i = 0; i < nat.nOutputs; ++i)
				mE.g.AddSocket(id, nat.outputs[i].name, Type(mE.g, nat.outputs[i].color ? NK_TT_COLOR : NK_TT_GRAY),
							   NkSocketDir::NK_SocketDir_Output);
			return id;
		}

		void NkTexDocument::SetSockets(NkNodeId id, const char *sockets) {
			const NkTexKind *nat = KindOf(mE.g.Find(id));
			const usize base = (usize)(nat->nInputs + nat->nOutputs);

			struct Thread {
					NkNodeId of;
					NkString output, input;
			};

			NkVector<Thread> child; // les fils tiennent au RANG d'une prise : on les pose a nouveau par leur nom
			for (usize k = base; k < mE.g.Find(id)->sockets.Size(); ++k)
				if (const graph::NkLink *l = mE.g.IncomingOf(id, (int32)k)) {
					child.PushBack(Thread{l->fromNode, mE.g.Find(l->fromNode)->sockets[(usize)l->fromSocket].name,
										  mE.g.Find(id)->sockets[k].name});
					mE.g.Disconnect(l->id);
				}
			NkNode *n = mE.g.Find(id);
			while (n->sockets.Size() > base)
				n->sockets.PopBack();
			if (sockets && *sockets)
				mE.g.SetProp(id, NK_TP_SOCKETS, graph::NkValueText(Type(mE.g, NK_TT_TEXT), sockets));
			else
				mE.g.RemoveProp(id, NK_TP_SOCKETS);
			NkVector<NkTexSocketImage> p;
			NkTexReadSockets(mE.g, id, p);
			for (const NkTexSocketImage &q : p)
				mE.g.AddSocket(id, q.setting.CStr(), Type(mE.g, NK_TT_GRAY), NkSocketDir::NK_SocketDir_Input);
			for (const Thread &f : child)
				if (mE.g.Find(id)->FindSocket(f.input.CStr(), NkSocketDir::NK_SocketDir_Input) >= 0)
					mE.g.Connect(f.of, f.output.CStr(), id, f.input.CStr());
		}

		bool NkTexDocument::OpenSocket(NkNodeId id, const char *setting, NkString &rep) {
			const NkNode *n = mE.g.Find(id);
			const NkTexKind *nat = KindOf(n);
			const int32 k = nat->FindSetting(setting);
			if (k < 0 || !NkTexIsNumber(nat->settings[k]) || Equals(nat->key, "sortie")) {
				Append(rep, "« ", setting, " » de ", n->label.CStr(),
					   " ne peut pas recevoir une image : seul un reglage qui est un nombre le peut.");
				return false;
			}
			NkVector<NkTexSocketImage> p;
			NkTexReadSockets(mE.g, id, p);
			for (const NkTexSocketImage &q : p)
				if (Equals(q.setting.CStr(), setting))
					return true;
			if (p.Size() >= 3u) {
				Append(rep, n->label.CStr(),
					   " lit deja une image sur trois reglages : c'est le plus. En fermer un d'abord (« prise ",
					   n->label.CStr());
				Append(rep, " ", p[0].setting.CStr(), " non »).");
				return false;
			}
			NkTexSocketImage q;
			q.setting = NkString(setting);
			const NkGraphValue *v = mE.g.FindProp(id, setting);
			NkTexImageRange(nat->settings[k], v && v->numbers.Size() ? v->numbers[0] : nat->settings[k].fallback,
							q.black, q.white);
			p.PushBack(q);
			SetSockets(id, NkTexWriteSockets(p).CStr());
			return true;
		}

		bool NkTexDocument::SetSetting(NkNodeId id, const char *nameRaw, const char *value, NkString &rep) {
			const NkNode *n = mE.g.Find(id);
			const NkTexKind *nat = KindOf(n);
			NkString name = NkTexNormalize(nameRaw);
			if (Equals(name.CStr(), "seed"))
				name = NkString("graine");
			// « echelle » vaut pour les deux sens
			static const char *const kPairs[][3] = {{"echelle", "echelle_x", "echelle_y"},
													{"scale", "echelle_x", "echelle_y"},
													{"fils", "fils_x", "fils_y"},
													{"repeter", "repeter_x", "repeter_y"}};
			for (auto &p : kPairs)
				if (Equals(name.CStr(), p[0]) && nat->FindSetting(p[0]) < 0 && nat->FindSetting(p[1]) >= 0)
					return SetSetting(id, p[1], value, rep) && SetSetting(id, p[2], value, rep);

			const int32 k = nat->FindSetting(name.CStr());
			if (k >= 0) {
				const NkTexSetting &r = nat->settings[k];
				auto Refusal = [&]() {
					Append(rep, "le reglage ", r.name, " de ", n->label.CStr(), " attend ");
					Pending(rep, r);
					Append(rep, " (recu « ", value, " »).");
					return false;
				};
				if (r.category == NkTexCategory::NK_TexCategory_Real ||
					r.category == NkTexCategory::NK_TexCategory_Integer) {
					float32 v = 0.f;
					if (!NkTexReadNumber(value,
										 v)) { // « regler mur joint=taches1 » : la valeur est un noeud, donc une image
						NkString head, thread;
						for (const char *p = value; *p && *p != '.'; ++p)
							head.Append(*p);
						const NkNodeId of = FindNode(head.CStr());
						if (of != graph::NK_NODE_INVALID && of != id) {
							const bool ok = Link(value, (n->label + NkString(".") + NkString(r.name)).CStr(), thread);
							if (!ok)
								rep.Append(thread);
							return ok;
						}
					}
					if (!NkTexReadNumber(value, v) || v < r.minimum || v > r.maximum ||
						(r.category == NkTexCategory::NK_TexCategory_Integer && v != math::NkFloor(v)))
						return Refusal();
					return mE.g.SetProp(id, r.name, graph::NkValueReal(Type(mE.g, NK_TT_REAL), v));
				}
				NkString v(value);
				float32 c[3];
				if (r.category == NkTexCategory::NK_TexCategory_Choice) {
					v = NkTexNormalize(value);
					bool ok = false;
					NkString word;
					for (const char *p = r.text;; ++p) {
						if (*p && *p != '|') {
							word.Append(*p);
							continue;
						}
						ok = ok || Equals(word.CStr(), v.CStr());
						word = NkString();
						if (!*p)
							break;
					}
					if (!ok)
						return Refusal();
				} else if (r.category == NkTexCategory::NK_TexCategory_Color) {
					if (!NkTexReadColor(value, c))
						return Refusal();
					v = NkTexWriteColor(c);
				} else if (r.category == NkTexCategory::NK_TexCategory_Ramp) {
					NkVector<NkTexRampStop> a;
					NkString e;
					if (!NkTexReadRamp(value, a, &e)) {
						Append(rep, n->label.CStr(), ".", r.name, " : ", e.CStr());
						return false;
					}
					v = NkString(); // forme canonique
					for (usize i = 0; i < a.Size(); ++i)
						Append(v, i ? "; " : "", NkTexWriteNumber(a[i].t).CStr(), " ", NkTexWriteColor(a[i].c).CStr());
				}
				return mE.g.SetProp(id, r.name, graph::NkValueText(Type(mE.g, NK_TT_TEXT), v.CStr()));
			}

			if (Equals(nat->key, "rampe") &&
				(Equals(name.CStr(), "couleur") || Equals(name.CStr(), "color") || Equals(name.CStr(), "teinte"))) {
				// « regler couleur_bois couleur=#b36c5c » : toute la rampe passe a cette couleur, ses
				// clairs et ses sombres gardes.
				float32 c[3];
				NkVector<NkTexRampStop> a;
				const NkGraphValue *v = mE.g.FindProp(id, "arrets");
				if (!NkTexReadColor(value, c)) {
					Append(rep, "la couleur de ", n->label.CStr(), " attend #rrggbb ou un nom de couleur (recu « ",
						   value, " »).");
					return false;
				}
				NkTexReadRamp(v ? v->text.CStr() : nat->settings[0].text, a);
				auto Luminance = [](const float32 *x) {
					// La luminance perçue d'une couleur linéaire.
					return 0.2126f * x[0] + 0.7152f * x[1] + 0.0722f * x[2];
				};
				float32 avg = 0.f;
				for (usize i = 0; i < a.Size(); ++i)
					avg += Luminance(a[i].c) / (float32)a.Size();
				NkString t;
				for (usize i = 0; i < a.Size(); ++i) {
					for (float32 &x : c)
						x = x < 0.001f ? 0.001f : x;
					const float32 k = avg > 1e-4f ? Luminance(a[i].c) / avg : 1.f;
					const float32 q[3] = {c[0] * k, c[1] * k, c[2] * k};
					Append(t, i ? "; " : "", NkTexWriteNumber(a[i].t).CStr(), " ", NkTexWriteColor(q).CStr());
				}
				return mE.g.SetProp(id, "arrets", graph::NkValueText(Type(mE.g, NK_TT_TEXT), t.CStr()));
			}

			const int32 in = nat->FindInput(name.CStr());
			if (in >= 0) { // la constante d'une entree libre
				const int32 s = n->FindSocket(name.CStr(), NkSocketDir::NK_SocketDir_Input);
				{ // « regler avec_joint masque=joint » : la valeur est un noeud, donc un fil
					NkString head;
					float32 x = 0.f;
					for (const char *p = value; *p && *p != '.'; ++p)
						head.Append(*p);
					const NkNodeId of = NkTexReadNumber(value, x) ? graph::NK_NODE_INVALID : FindNode(head.CStr());
					if (of != graph::NK_NODE_INVALID && of != id) {
						NkString to = n->label;
						Append(to, ".", name.CStr());
						NkString thread;
						const bool ok = Link(value, to.CStr(), thread);
						if (!ok)
							rep.Append(thread);
						return ok;
					}
				}
				if (mE.g.IncomingOf(id, s)) {
					Append(rep, "l'entree ", name.CStr(), " de ", n->label.CStr(),
						   " est reliee : la delier d'abord (« delier ");
					Append(rep, n->label.CStr(), ".", name.CStr(), " »).");
					return false;
				}
				float32 v = 0.f, c[3];
				if (NkTexReadNumber(value, v) && v >= 0.f && v <= 1.f)
					return mE.g.SetSocketDefault(id, name.CStr(), NkSocketDir::NK_SocketDir_Input,
												 graph::NkValueReal(Type(mE.g, NK_TT_GRAY), v));
				if (nat->inputs[in].color && NkTexReadColor(value, c))
					return mE.g.SetSocketDefault(id, name.CStr(), NkSocketDir::NK_SocketDir_Input,
												 graph::NkValueVec(Type(mE.g, NK_TT_COLOR), c, 3));
				Append(rep, "l'entree ", name.CStr(), " de ", n->label.CStr(),
					   nat->inputs[in].color ? " attend un nombre de 0 a 1, ou une couleur #rrggbb"
											 : " attend un nombre de 0 a 1");
				Append(rep, " (recu « ", value, " »).");
				return false;
			}
			if (mReload) { // un fichier ecrit par une version plus recente : on garde ce qu'on ne sait pas lire, et on
						   // le recrit tel quel
				const NkGraphValue *const la = mE.g.FindProp(id, NK_TP_UNKNOWN);
				NkString t = la ? la->text : NkString();
				Append(t, t.Empty() ? "" : " ", name.CStr(), "=", Quotes(value).CStr());
				mE.g.SetProp(id, NK_TP_UNKNOWN, graph::NkValueText(Type(mE.g, NK_TT_TEXT), t.CStr()));
				return true;
			}
			Append(rep, n->label.CStr(), " (", nat->key, ") n'a pas de reglage « ", nameRaw);
			rep.Append(" ».");
			NkVector<const char *> names;
			for (uint32 i = 0; i < nat->nSettings; ++i)
				if (!nat->settings[i].layer)
					names.PushBack(nat->settings[i].name);
			for (uint32 i = 0; i < nat->nInputs; ++i)
				names.PushBack(nat->inputs[i].name);
			Propose(rep, name.CStr(), names.Data(), (uint32)names.Size());
			return false;
		}

		bool NkTexDocument::Link(const char *of, const char *to, NkString &rep) {
			auto Cut = [](const char *s, NkString &a, NkString &b) {
				a = b = NkString();
				bool p = false;
				for (; *s; ++s)
					if (*s == '.' && !p)
						p = true;
					else
						(p ? b : a).Append(*s);
				b = NkTexNormalize(b.CStr());
			};
			NkString na, sa, count, eb;
			Cut(of, na, sa);
			Cut(to, count, eb);
			const NkNodeId a = Require(na.CStr(), rep);
			if (a == graph::NK_NODE_INVALID)
				return false;
			const NkNodeId b = Require(count.CStr(), rep);
			if (b == graph::NK_NODE_INVALID)
				return false;
			const NkTexKind *A = KindOf(mE.g.Find(a)), *B = KindOf(mE.g.Find(b));
			if (!A->nOutputs) {
				Append(rep, na.CStr(), " n'a pas de sortie : le lien va d'un motif VERS la sortie (« relier autre -> ",
					   na.CStr(), ".couleur »).");
				return false;
			}
			// un fil vers un REGLAGE ouvre sa prise d'image
			const int32 reg = eb.Empty() || B->FindInput(eb.CStr()) >= 0 ? -1 : B->FindSetting(eb.CStr());
			if (reg >= 0 && !OpenSocket(b, B->settings[reg].name, rep))
				return false;
			if (!B->nInputs && reg < 0) {
				Append(rep, count.CStr(), " (", B->key, ") n'a pas d'entree : il produit une image, il n'en lit pas.");
				return false;
			}
			if (sa.Empty())
				sa = NkString(A->outputs[0].name);
			if (A->FindOutput(sa.CStr()) < 0) {
				Append(rep, na.CStr(), " n'a pas de sortie « ", sa.CStr(), " ».");
				const char *names[NK_TEX_OUTPUTS_MAX] = {};
				for (uint32 i = 0; i < A->nOutputs; ++i)
					names[i] = A->outputs[i].name;
				Propose(rep, sa.CStr(), names, A->nOutputs);
				return false;
			}
			if (eb.Empty()) { // la premiere entree libre
				eb = NkString(B->inputs[0].name);
				for (uint32 i = B->nInputs; i-- > 0;)
					if (!mE.g.IncomingOf(b,
										 mE.g.Find(b)->FindSocket(B->inputs[i].name, NkSocketDir::NK_SocketDir_Input)))
						eb = NkString(B->inputs[i].name);
			}
			if (B->FindInput(eb.CStr()) < 0 && reg < 0) {
				Append(rep, count.CStr(), " n'a pas d'entree « ", eb.CStr(), " ».");
				const char *names[NK_TEX_INPUTS_MAX] = {};
				for (uint32 i = 0; i < B->nInputs; ++i)
					names[i] = B->inputs[i].name;
				Propose(rep, eb.CStr(), names, B->nInputs);
				return false;
			}
			const graph::NkLinkError e = mE.g.Connect(a, sa.CStr(), b, eb.CStr());
			if (e != graph::NkLinkError::NK_LinkError_OK) {
				if (e == graph::NkLinkError::NK_LinkError_Would_Cycle ||
					e == graph::NkLinkError::NK_LinkError_Same_Node)
					Append(rep, "lien refuse : ", count.CStr(), " nourrit deja ", na.CStr(),
						   " ; un graphe de texture ne boucle pas.");
				else
					Append(rep, "lien refuse : ", graph::NkLinkErrorName(e));
				return false;
			}
			Append(rep, na.CStr(), ".", sa.CStr(), " -> ", count.CStr());
			Append(rep, ".", eb.CStr());
			return true;
		}

		// ── LES VERBES ───────────────────────────────────────────────────────────
		namespace {
			const char *const kVerbs[] = {"ajouter",   "retirer", "relier",	   "delier",   "regler",   "remplacer",
										  "dupliquer", "grouper", "degrouper", "renommer", "placer",   "ranger",
										  "titre",	   "taille",  "tuile",	   "annuler",  "retablir", "lire",
										  "noeuds",	   "decrire", "erreurs",   "mesurer",  "apercu",   "modeles",
										  "modele",	   "nouveau", "variante",  "palette",  "couche",   "exporter",
										  "appliquer", "pile",	  "dessous",   "prise",	   "exposer",  "refaire"};
			constexpr uint32 kCountVerbs = (uint32)(sizeof(kVerbs) / sizeof(kVerbs[0]));
			/// Ce qu'un modele (ou une habitude) ecrit a la place.
			const char *const kAlias[][2] = {
				{"noeud", "ajouter"},	 {"creer", "ajouter"},	  {"add", "ajouter"},		 {"supprimer", "retirer"},
				{"effacer", "retirer"},	 {"remove", "retirer"},	  {"lien", "relier"},		 {"lier", "relier"},
				{"connecter", "relier"}, {"connect", "relier"},	  {"deconnecter", "delier"}, {"modifier", "regler"},
				{"changer", "regler"},	 {"set", "regler"},		  {"undo", "annuler"},		 {"redo", "retablir"},
				{"refaire", "retablir"}, {"copier", "dupliquer"}, {"calque", "couche"},		 {"layer", "couche"},
				{"enlever", "retirer"},	 {"oter", "retirer"},	  {"delete", "retirer"},	 {"ajuster", "variante"},
				{"couleurs", "palette"}, {"template", "modele"},  {"replace", "remplacer"},	 {"calques", "pile"},
				{"layers", "pile"}};
		} // namespace

		const char *NkTexVerb(const char *word) {
			const NkString v = NkTexNormalize(word);
			for (const char *k : kVerbs)
				if (Equals(v.CStr(), k))
					return k;
			for (auto &a : kAlias)
				if (Equals(v.CStr(), a[0]))
					return a[1];
			return nullptr;
		}

		bool NkTexDocument::Execute(const char *line, NkString &rep) {
			rep = NkString();
			const char *p = line ? line : "";
			while (*p == ' ' || *p == '\t')
				++p;
			if (!*p || *p == '#' || *p == '\r')
				return true;
			Words m;
			m.Read(p);
			if (!m.bare.Size()) {
				rep = NkString("une commande commence par un verbe.");
				Propose(rep, "", kVerbs, kCountVerbs);
				return false;
			}
			NkString v = NkTexNormalize(m.bare[0].CStr());
			if (const char *k = NkTexVerb(v.CStr()))
				v = NkString(k);
			NkVector<NkString> rest;
			for (usize i = 1; i < m.bare.Size(); ++i)
				rest.PushBack(m.bare[i]);
			m.bare = rest;

			if (Equals(v.CStr(), "annuler") || Equals(v.CStr(), "retablir")) {
				const bool ann = Equals(v.CStr(), "annuler");
				const bool ok = ann ? Undo() : Redo();
				rep = NkString(ok ? (ann ? "annule" : "retabli") : (ann ? "rien a annuler" : "rien a retablir"));
				return ok;
			}
			const State before = mE;
			bool change = false;
			if (!Verb(v, m, rep, change)) {
				mE = before; // un refus ne laisse RIEN derriere lui, meme a moitie fait
				return false;
			}
			if (change) {
				++mVersion;
				if (mBatch)
					mBatchChange = true;
				else {
					mPass.PushBack(before);
					if (mPass.Size() > kHistoryMax && !mJob)
						mPass.Erase(mPass.Begin());
					mFuture.Clear();
					Number();
				}
			}
			return true;
		}

		void NkTexDocument::OpenBatch() {
			if (!mBatch++) {
				mBeforeBatch = mE;
				mBatchChange = false;
			}
		}

		void NkTexDocument::CloseBatch() {
			if (!mBatch || --mBatch || !mBatchChange)
				return;
			mPass.PushBack(mBeforeBatch);
			if (mPass.Size() > kHistoryMax && !mJob)
				mPass.Erase(mPass.Begin());
			mFuture.Clear();
			Number();
		}

		// ── LE CHANTIER ──────────────────────────────────────────────────────────
		void NkTexMutationJob(bool active) {
			sJobScatter = active;
		}

		void NkTexDocument::Number() {
			mE.number = ++mNumber;
			mE.job = mActs ? mJob : 0;
		}

		void NkTexDocument::OpenJob() {
			CloseJob();
			mStart = mE;
			mJob = ++mJobs;
		}

		void NkTexDocument::CloseJob() {
			if (!mJob)
				return;
			const uint32 c = mJob;
			mJob = 0;
			mActs = false;
			if (mE.job == c &&
				!sJobScatter) { // refait à l'envers, étape par étape : rien n'a changé, l'historique non plus
				usize k = mPass.Size();
				while (k > 0 && mPass[k - 1].job == c)
					--k;
				if (k > 0 && mPass[k - 1].number == mStart.number) {
					NkString a, b;
					Write(b);
					const State end = mE;
					mE = mStart;
					Write(a);
					if (!(a == b))
						mE = end;
					else
						while (mPass.Size() >= k)
							mPass.PopBack();
				}
			}
			NkVector<State> keep;
			bool start = mE.number == mStart.number;
			for (usize i = 0; i < mPass.Size() && !sJobScatter; ++i) {
				const uint32 after = i + 1 < mPass.Size() ? mPass[i + 1].job : mE.job;
				const bool own = mPass[i].number == mStart.number;
				if (mPass[i].job == c && after == c)
					continue; // une étape au milieu
				start = start || own;
				keep.PushBack(mPass[i]);
			}
			if (!sJobScatter) {
				if (!start &&
					mE.job == c) // il a défait plus loin que son début, puis a travaillé : le début reste un cran
					keep.PushBack(mStart);
				mPass = keep;
				for (usize i = mFuture.Size(); i > 0; --i) // ce qu'il a essayé puis rejeté ne se « rétablit » pas
					if (mFuture[i - 1].job == c)
						mFuture.Erase(mFuture.Begin() + (i - 1));
			}
			while (mPass.Size() > kHistoryMax)
				mPass.Erase(mPass.Begin());
			mStart = State();
		}

		bool NkTexDocument::Undo() {
			if (mBatch) { // pendant un lot, annuler defait le lot
				const bool ok = mBatchChange;
				mE = mBeforeBatch;
				mBatchChange = false;
				++mVersion;
				return ok;
			}
			if (!mPass.Size())
				return false;
			mFuture.PushBack(mE);
			mE = mPass[mPass.Size() - 1];
			mPass.PopBack();
			++mVersion;
			return true;
		}

		bool NkTexDocument::Redo() {
			if (mBatch || !mFuture.Size())
				return false;
			mPass.PushBack(mE);
			mE = mFuture[mFuture.Size() - 1];
			mFuture.PopBack();
			++mVersion;
			return true;
		}

		uint32 NkTexDocument::ExecuteText(const char *text, NkString &answer, bool allOrNothing, uint32 *outDone) {
			answer = NkString();
			uint32 refusal = 0, no = 0, done = 0;
			OpenBatch();
			for (const char *p = text ? text : ""; *p;) {
				NkString l;
				while (*p && *p != '\n')
					l.Append(*p++);
				if (*p)
					++p;
				++no;
				NkString r;
				if (Execute(l.CStr(), r)) {
					if (!r.Empty())
						++done;
					continue;
				}
				++refusal;
				char b[32];
				NkSnprintf(b, sizeof(b), "ligne %u : ", no);
				Append(answer, b, r.CStr(), "\n");
				if (allOrNothing) {
					mE = mBeforeBatch;
					mBatchChange = false;
					++mVersion;
					break;
				}
			}
			CloseBatch();
			if (outDone)
				*outDone = done;
			return refusal;
		}

		bool NkTexDocument::Read(const char *text, NkString *error) {
			OpenBatch();
			New();
			mBatchChange = true;
			NkString r;
			mReload = true;
			const uint32 refusal = ExecuteText(text, r, false);
			mReload = false;
			if (refusal) {
				mE = mBeforeBatch;
				mBatchChange = false;
				if (error)
					*error = r;
			}
			CloseBatch();
			return refusal == 0;
		}

		void NkTexDocument::Write(NkString &o, bool positions) const {
			o = NkString();
			if (positions)
				o.Append("# texture nodale de Nkentseu, version 1\n");
			Append(o, "titre ", Quotes(mE.title.CStr()).CStr(), "\ntaille ", NkTexWriteNumber((float32)mE.size).CStr());
			Append(o, "\ntuile ", NkTexWriteNumber(mE.tile).CStr(), "\n");
			const uint32 N = mE.g.RawNodeCount();
			for (uint32 i = 0; i < N; ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				const NkTexKind *nat = n && n->alive ? KindOf(n) : nullptr;
				if (!nat)
					continue;
				Append(o, "ajouter ", nat->key, " ", n->label.CStr());
				for (uint32 k = 0; k < nat->nSettings; ++k) {
					const NkTexSetting &r = nat->settings[k];
					const NkGraphValue *v = mE.g.FindProp(n->id, r.name);
					if (!v)
						continue;
					const bool count = r.category == NkTexCategory::NK_TexCategory_Real ||
									   r.category == NkTexCategory::NK_TexCategory_Integer;
					const bool simple = count || r.category == NkTexCategory::NK_TexCategory_Choice ||
										r.category == NkTexCategory::NK_TexCategory_Color;
					Append(o, " ", r.name, "=",
						   count ? NkTexWriteNumber(v->numbers[0]).CStr()
								 : (simple ? v->text.CStr() : Quotes(v->text.CStr()).CStr()));
				}
				for (uint32 k = 0; k < nat->nInputs; ++k) {
					const NkGraphValue *v =
						mE.g.SocketDefault(n->id, nat->inputs[k].name, NkSocketDir::NK_SocketDir_Input);
					if (v && v->IsSet() &&
						!(v->numbers.Size() == 1 &&
						  v->numbers[0] == nat->inputs[k].fallback)) // le defaut du catalogue se tait
						Append(o, " ", nat->inputs[k].name, "=",
							   v->numbers.Size() >= 3 ? NkTexWriteColor(v->numbers.Data()).CStr()
													  : NkTexWriteNumber(v->numbers[0]).CStr());
				}
				if (const NkGraphValue *const keep = mE.g.FindProp(n->id, NK_TP_UNKNOWN))
					Append(o, " ", keep->text.CStr());
				o.Append("\n");
				if (positions && (n->x != 0.f || n->y != 0.f)) {
					Append(o, "placer ", n->label.CStr(), " ", NkTexWriteNumber(n->x).CStr(), " ");
					Append(o, NkTexWriteNumber(n->y).CStr(), "\n");
				}
				NkVector<NkTexSocketImage> p;
				NkTexReadSockets(mE.g, n->id, p);
				for (const NkTexSocketImage &q : p) {
					Append(o, "prise ", n->label.CStr(), " ", q.setting.CStr(), " ");
					Append(o, NkTexWriteNumber(q.black).CStr(), " ", NkTexWriteNumber(q.white).CStr(), "\n");
				}
			}
			for (uint32 i = 0; i < N; ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				if (!n || !n->alive)
					continue;
				for (usize k = 0; k < n->sockets.Size(); ++k)
					if (const graph::NkLink *l = mE.g.IncomingOf(n->id, (int32)k)) {
						const NkNode *s = mE.g.Find(l->fromNode);
						Append(o, "relier ", s->label.CStr(), ".", s->sockets[(usize)l->fromSocket].name.CStr(),
							   " -> ");
						Append(o, n->label.CStr(), ".", n->sockets[k].name.CStr(), "\n");
					}
			}
			for (uint32 i = 0; i < N; ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				const NkGraphValue *v = n && n->alive ? mE.g.FindProp(n->id, NK_TP_GROUP) : nullptr;
				if (v)
					Append(o, "grouper ", Quotes(v->text.CStr()).CStr(), " ", n->label.CStr(), "\n");
				if (const NkGraphValue *q = n && n->alive ? mE.g.FindProp(n->id, NK_TP_BELOW) : nullptr)
					Append(o, "dessous ", n->label.CStr(), " ", q->text.CStr(), "\n");
			}
			NkVector<NkTexExpose> ex;
			NkTexReadExposed(mE.g, ex);
			for (const NkTexExpose &q : ex)
				Append(o, "exposer ", mE.g.Find(q.node)->label.CStr(), " ",
					   (q.setting + NkString(" ") + Quotes(q.name.CStr())).CStr(), "\n");
		}

		bool NkTexDocument::Verb(const NkString &verb, Words &m, NkString &rep, bool &change) {
			const char *v = verb.CStr();
			NkNodeGraph &g = mE.g;
			const uint32 count = (uint32)m.bare.Size();
			auto Settings = [&](NkNodeId n) {
				for (usize i = 0; i < m.key.Size(); ++i)
					if (!SetSetting(n, m.key[i].CStr(), m.value[i].CStr(), rep))
						return false;
				return true;
			};
			auto Missing = [&](const char *shape) {
				Append(rep, "forme attendue : ", shape);
				return false;
			};

			if (Equals(v, "ajouter")) {
				if (!count)
					return Missing("ajouter type [nom] [reglage=valeur...]");
				const NkTexKind *nat = NkTexFindKind(m.Bare(0));
				if (!nat) {
					Append(rep, "type de noeud inconnu « ", m.Bare(0), " ».");
					NkVector<const char *> names;
					for (uint32 i = 0; i < NkTexKindCount(); ++i)
						names.PushBack(NkTexKindAt(i).key);
					Propose(rep, NkTexNormalize(m.Bare(0)).CStr(), names.Data(), (uint32)names.Size());
					return false;
				}
				if (Equals(nat->key, "sortie")) { // une seule, deja la : « ajouter sortie » la regle
					const NkNodeId s = FindNode("sortie");
					if (s != graph::NK_NODE_INVALID) {
						rep = NkString();
						if (!Settings(s))
							return false;
						rep = NkString("sortie deja presente");
						change = m.key.Size() > 0;
						return true;
					}
				}
				NkString name = count > 1 ? NameOwn(m.Bare(1)) : NkString();
				if (Equals(nat->key, "sortie"))
					name = NkString("sortie");
				if (!name.Empty() && FindNode(name.CStr()) != graph::NK_NODE_INVALID) {
					Append(rep, "le nom « ", name.CStr(), " » est deja pris : en choisir un autre, ou « regler ",
						   name.CStr(), " ... ».");
					return false;
				}
				for (uint32 i = 1; name.Empty(); ++i) {
					char b[64];
					NkSnprintf(b, sizeof(b), "%s%u", nat->key, i);
					if (FindNode(b) == graph::NK_NODE_INVALID)
						name = NkString(b);
				}
				const NkNodeId id = AddNode(*nat, name.CStr());
				if (!Settings(id))
					return false;
				Append(rep, "ajoute ", name.CStr(), " (", nat->key, ")");
				return change = true;
			}
			if (Equals(v, "retirer")) {
				// « net=oui » : les fils du noeud meurent avec lui (la touche Suppr d'un canevas).
				const bool net =
					m.key.Size() == 1 && Equals(m.key[0].CStr(), "net") && Equals(m.value[0].CStr(), "oui");
				if (!count || (m.key.Size() && !net))
					return Missing("retirer nom [nom...] [net=oui]");
				NkString done;
				for (uint32 i = 0; i < count; ++i) {
					// Un nom de groupe retire tout le groupe : « retirer rouille » enleve la couche entiere,
					// meme si un de ses noeuds porte aussi ce nom.
					NkVector<NkNodeId> targets;
					const NkString wanted = NameOwn(m.Bare(i));
					// La touche Suppr d'un canevas vise LE noeud (la couche « rouille » a un noeud « rouille »).
					const NkNodeId lui = net ? FindNode(wanted.CStr()) : graph::NK_NODE_INVALID;
					if (lui != graph::NK_NODE_INVALID)
						targets.PushBack(lui);
					for (uint32 k = 0; k < g.RawNodeCount() && lui == graph::NK_NODE_INVALID; ++k) {
						const NkNode *q = g.RawNodeAt(k);
						const NkGraphValue *t = q && q->alive && !Equals(q->type.CStr(), "sortie")
													? g.FindProp(q->id, NK_TP_GROUP)
													: nullptr;
						if (t && NameOwn(t->text.CStr()) == wanted)
							targets.PushBack(q->id);
					}
					if (!targets.Size()) {
						const NkNodeId n = Require(m.Bare(i), rep);
						if (n == graph::NK_NODE_INVALID)
							return false;
						targets.PushBack(n);
					}
					for (usize k = 0; k < targets.Size(); ++k) {
						if (Equals(g.Find(targets[k])->type.CStr(), "sortie")) {
							rep = NkString("la sortie ne se retire pas : elle porte les cartes de la matiere.");
							return false;
						}
						NkString mute; // dans un groupe, les coutures entre noeuds condamnes n'apprennent rien
						if (net)
							g.RemoveNode(targets[k]);
						else
							Restitch(targets[k], targets.Size() > 1 ? mute : done);
					}
					if (targets.Size() > 1) {
						char b[64];
						NkSnprintf(b, sizeof(b), " le groupe (%u noeuds)", (uint32)targets.Size());
						done.Append(b);
					}
				}
				Append(rep, "retire", done.CStr());
				return change = true;
			}
			if (Equals(v, "relier")) {
				if (count != 2)
					return Missing("relier nom.sortie -> nom.entree");
				return change = Link(m.Bare(0), m.Bare(1), rep);
			}
			if (Equals(v, "regler") || Equals(v, "delier")) {
				const bool unlink = v[0] == 'd';
				// « regler bruit1.octaves=3 », « regler bruit1.octaves 3 », « regler bruit1 octaves=3 »
				NkString name(m.Bare(0)), rest;
				if (!count && m.key.Size())
					name = m.key[0];
				NkString head;
				bool pt = false;
				for (const char *p = name.CStr(); *p; ++p)
					if (*p == '.' && !pt)
						pt = true;
					else
						(pt ? rest : head).Append(*p);
				if (head.Empty())
					return Missing(unlink ? "delier nom.entree" : "regler nom reglage=valeur...");
				const NkNodeId n = Require(head.CStr(), rep);
				if (n == graph::NK_NODE_INVALID)
					return false;
				if (unlink) {
					NkString e = NkTexNormalize(pt ? rest.CStr() : m.Bare(1));
					const NkNode *q = g.Find(n);
					const int32 s = q->FindSocket(e.CStr(), NkSocketDir::NK_SocketDir_Input);
					const graph::NkLink *l = s >= 0 ? g.IncomingOf(n, s) : nullptr;
					if (!l) {
						Append(rep, "aucun lien n'arrive sur « ", head.CStr(), ".", e.CStr(), " ».");
						return false;
					}
					g.Disconnect(l->id);
					rep = NkString("delie");
					return change = true;
				}
				if (!count) // « regler bruit1.octaves=3 »
					m.key[0] = rest;
				// Ce que le noeud ne connait pas mais que « variante » sait faire s'applique a LUI SEUL :
				// « regler fils taille=2 », « regler couleur_lin saturation=1.2 ».
				{
					static const char *const kV[][2] = {{"taille", ""},		{"nombre", ""},	 {"echelle", "echelle_x"},
														{"saturation", ""}, {"lumiere", ""}, {"luminosite", ""},
														{"teinte", ""}};
					const NkTexKind *nat = KindOf(g.Find(n));
					Words local;
					for (usize i = 0; i < m.key.Size();) {
						const NkString k = NkTexNormalize(m.key[i].CStr());
						float32 x = 0.f;
						bool relative = false;
						for (auto &q : kV)
							relative = relative || (Equals(k.CStr(), q[0]) && (!q[1][0] || nat->FindSetting(q[1]) < 0));
						if (!relative || nat->FindSetting(k.CStr()) >= 0 || nat->FindInput(k.CStr()) >= 0 ||
							!NkTexReadNumber(m.value[i].CStr(), x)) {
							++i;
							continue;
						}
						local.key.PushBack(k);
						local.value.PushBack(m.value[i]);
						m.key.Erase(m.key.Begin() + i);
						m.value.Erase(m.value.Begin() + i);
					}
					if (local.key.Size()) {
						if (!Variant(local, rep, n))
							return false;
						rep = NkString();
						change = true;
						if (!m.key.Size() && count < 2) {
							Append(rep, "regle ", head.CStr());
							return true;
						}
					}
				}
				if (pt && count > 1) {
					if (!SetSetting(n, rest.CStr(), m.Bare(1), rep))
						return false;
				} else if (count == 3 && !m.key.Size()) {
					if (!SetSetting(n, m.Bare(1), m.Bare(2), rep))
						return false;
				} else if (!m.key.Size())
					return Missing("regler nom reglage=valeur...");
				if (!Settings(n))
					return false;
				Append(rep, "regle ", head.CStr());
				return change = true;
			}
			if (Equals(v, "prise") || Equals(v, "exposer")) {
				const bool socket = v[0] == 'p',
						   negated = count == 3 && Equals(NkTexNormalize(m.Bare(2)).CStr(), "non");
				if (count < 2 || m.key.Size() || (socket && count > 2 && count != 4 && !negated) ||
					(!socket && count > 3))
					return Missing(socket ? "prise nom reglage [noir blanc] ; « non » la ferme"
										  : "exposer nom reglage [\"Nom affiche\"] ; « non » le retire");
				const NkNodeId n = Require(m.Bare(0), rep);
				if (n == graph::NK_NODE_INVALID)
					return false;
				const NkTexKind *nat = KindOf(g.Find(n));
				const NkString read = NkTexNormalize(m.Bare(1));
				const int32 k = nat->FindSetting(read.CStr());
				if (k < 0 || nat->settings[k].layer) {
					Append(rep, g.Find(n)->label.CStr(), " (", nat->key, ") n'a pas de reglage « ", m.Bare(1));
					rep.Append(" ».");
					NkVector<const char *> names;
					for (uint32 i = 0; i < nat->nSettings; ++i)
						if (!nat->settings[i].layer)
							names.PushBack(nat->settings[i].name);
					Propose(rep, read.CStr(), names.Data(), (uint32)names.Size());
					return false;
				}
				const NkTexSetting &r = nat->settings[k];
				if (socket) {
					NkVector<NkTexSocketImage> p;
					if (!negated && !OpenSocket(n, r.name, rep))
						return false;
					NkTexReadSockets(g, n, p);
					for (usize i = 0; i < p.Size(); ++i) {
						if (!Equals(p[i].setting.CStr(), r.name))
							continue;
						if (negated)
							p.Erase(p.Begin() + i);
						else if (count == 4) {
							NkTexSocketImage &q = p[i];
							if (!NkTexReadNumber(m.Bare(2), q.black) || !NkTexReadNumber(m.Bare(3), q.white) ||
								q.black < r.minimum || q.black > r.maximum || q.white < r.minimum ||
								q.white > r.maximum) {
								Append(rep, "les valeurs du noir et du blanc de ", r.name, " vont de ",
									   NkTexWriteNumber(r.minimum).CStr(), " a ");
								Append(rep, NkTexWriteNumber(r.maximum).CStr(), ".");
								return false;
							}
						}
						break;
					}
					SetSockets(n, NkTexWriteSockets(p).CStr());
					Append(rep, negated ? "prise fermee : " : "prise ouverte : ", g.Find(n)->label.CStr(), ".", r.name);
					return change = true;
				}
				NkVector<NkTexExpose> ex;
				NkTexReadExposed(g, ex);
				NkString t, name = count == 3 ? NkString(m.Bare(2)) : NkTexDisplay(r.name);
				NkString own; // « ; » separe les reglages exposes
				for (const char *c = name.CStr(); *c; ++c)
					if (*c != ';' && *c != '"')
						own.Append(*c);
				bool la = false;
				for (const NkTexExpose &q : ex) {
					if (q.node != n)
						continue;
					const bool lui = Equals(q.setting.CStr(), r.name);
					la = la || lui;
					if (!lui || !negated)
						Append(t, t.Empty() ? "" : "; ", q.setting.CStr(), " ", lui ? own.CStr() : q.name.CStr());
				}
				if (!la && !negated)
					Append(t, t.Empty() ? "" : "; ", r.name, " ", own.CStr());
				if (t.Empty())
					g.RemoveProp(n, NK_TP_EXPOSED);
				else
					g.SetProp(n, NK_TP_EXPOSED, graph::NkValueText(Type(g, NK_TT_TEXT), t.CStr()));
				Append(rep, negated ? "retire des reglages de la matiere : " : "dans les reglages de la matiere : ",
					   own.Empty() || negated ? r.name : own.CStr());
				return change = true;
			}
			if (Equals(v, "remplacer")) {
				const NkNodeId n = count >= 2 ? Require(m.Bare(0), rep) : graph::NK_NODE_INVALID;
				if (count < 2)
					return Missing("remplacer nom type [reglage=valeur...]");
				if (n == graph::NK_NODE_INVALID)
					return false;
				const NkTexKind *nat = NkTexFindKind(m.Bare(1));
				const NkNode old = *g.Find(n); // une copie : le noeud va mourir
				if (!nat || Equals(nat->key, "sortie") || Equals(old.type.CStr(), "sortie")) {
					Append(rep, nat ? "la sortie ne se remplace pas." : "type de noeud inconnu : voir « noeuds ».");
					return false;
				}
				const NkNodeId id = AddNode(*nat, old.label.CStr());
				g.Find(id)->x = old.x;
				g.Find(id)->y = old.y;
				for (usize i = 0; i < old.props.Size(); ++i) { // les reglages de meme nom, si la valeur convient
					const int32 k = nat->FindSetting(old.props[i].name.CStr());
					const NkGraphValue &pv = old.props[i].value;
					NkString ignore;
					if (k >= 0)
						SetSetting(id, nat->settings[k].name,
								   pv.numbers.Size() ? NkTexWriteNumber(pv.numbers[0]).CStr() : pv.text.CStr(), ignore);
				}
				{ // ses prises d'image : celles dont le nouveau type a le reglage
					NkVector<NkTexSocketImage> p, keep;
					for (usize i = 0; i < old.props.Size(); ++i)
						if (old.props[i].name == NkString(NK_TP_SOCKETS))
							g.SetProp(id, NK_TP_SOCKETS, old.props[i].value);
					NkTexReadSockets(g, id, p);
					for (const NkTexSocketImage &q : p) {
						const int32 k = nat->FindSetting(q.setting.CStr());
						if (k >= 0 && NkTexIsNumber(nat->settings[k]))
							keep.PushBack(q);
					}
					SetSockets(id, NkTexWriteSockets(keep).CStr());
				}

				// les liens : meme nom d'abord, sinon meme rang
				struct Link {
						NkNodeId of, to;
						NkString a, b;
				};

				NkVector<Link> aMake;
				for (uint32 i = 0; i < g.LinkCount(); ++i) {
					const graph::NkLink *l = g.LinkAt(i);
					if (!l || (l->fromNode != n && l->toNode != n))
						continue;
					const NkNode *a = g.Find(l->fromNode), *b = g.Find(l->toNode);
					Link L{l->fromNode == n ? id : l->fromNode, l->toNode == n ? id : l->toNode,
						   a->sockets[(usize)l->fromSocket].name, b->sockets[(usize)l->toSocket].name};
					if (l->fromNode == n && nat->FindOutput(L.a.CStr()) < 0)
						L.a = NkString(nat->nOutputs ? nat->outputs[0].name : "");
					if (l->toNode == n && KindOf(b)->FindInput(L.b.CStr()) < 0) { // un reglage lu dans une image
						if (g.Find(id)->FindSocket(L.b.CStr(), NkSocketDir::NK_SocketDir_Input) < 0)
							L.b = NkString();
					} else if (l->toNode == n && nat->FindInput(L.b.CStr()) < 0)
						L.b = NkString(nat->nInputs ? nat->inputs[0].name : "");
					aMake.PushBack(L);
				}
				g.RemoveNode(n);
				uint32 kept = 0;
				for (usize i = 0; i < aMake.Size(); ++i)
					if (!aMake[i].a.Empty() && !aMake[i].b.Empty() &&
						g.Connect(aMake[i].of, aMake[i].a.CStr(), aMake[i].to, aMake[i].b.CStr()) ==
							graph::NkLinkError::NK_LinkError_OK)
						++kept;
				if (!Settings(id))
					return false;
				char b[96];
				NkSnprintf(b, sizeof(b), " ; liens gardes : %u sur %u", kept, (uint32)aMake.Size());
				Append(rep, old.label.CStr(), " devient ", nat->key, b);
				return change = true;
			}
			if (Equals(v, "dupliquer")) {
				const NkNodeId n = count ? Require(m.Bare(0), rep) : graph::NK_NODE_INVALID;
				if (!count)
					return Missing("dupliquer nom [nouveau]");
				if (n == graph::NK_NODE_INVALID)
					return false;
				const NkNode old = *g.Find(n);
				if (Equals(old.type.CStr(), "sortie")) {
					rep = NkString("une matiere n'a qu'une sortie.");
					return false;
				}
				NkString name = count > 1 ? NameOwn(m.Bare(1)) : NkString();
				for (uint32 i = 2; name.Empty(); ++i) {
					char b[96];
					NkSnprintf(b, sizeof(b), "%s_%u", old.label.CStr(), i);
					if (FindNode(b) == graph::NK_NODE_INVALID)
						name = NkString(b);
				}
				if (FindNode(name.CStr()) != graph::NK_NODE_INVALID) {
					Append(rep, "le nom « ", name.CStr(), " » est deja pris.");
					return false;
				}
				const NkNodeId id = AddNode(*KindOf(&old), name.CStr());
				g.Find(id)->x = old.x + 40.f;
				g.Find(id)->y = old.y + 40.f;
				g.Find(id)->props = old.props;
				if (const NkGraphValue *q = g.FindProp(id, NK_TP_SOCKETS))
					SetSockets(id, NkString(q->text).CStr());
				for (usize k = 0; k < old.sockets.Size(); ++k) {
					g.Find(id)->sockets[k].defaultValue = old.sockets[k].defaultValue;
					if (const graph::NkLink *l = g.IncomingOf(n, (int32)k)) {
						const NkNodeId of = l->fromNode;
						const NkString s = g.Find(of)->sockets[(usize)l->fromSocket].name;
						g.Connect(of, s.CStr(), id, old.sockets[k].name.CStr());
					}
				}
				Append(rep, "copie ", name.CStr());
				return change = true;
			}
			if (Equals(v, "grouper") || Equals(v, "degrouper")) {
				const bool link = v[0] == 'g';
				if (count < (link ? 2u : 1u))
					return Missing(link ? "grouper \"Titre\" nom [nom...]" : "degrouper nom [nom...]");
				for (uint32 i = link ? 1 : 0; i < count; ++i) {
					const NkNodeId n = Require(m.Bare(i), rep);
					if (n == graph::NK_NODE_INVALID)
						return false;
					if (link)
						g.SetProp(n, NK_TP_GROUP, graph::NkValueText(Type(g, NK_TT_TEXT), m.Bare(0)));
					else
						g.RemoveProp(n, NK_TP_GROUP);
				}
				rep = NkString(link ? "groupe" : "degroupe");
				return change = true;
			}
			if (Equals(v, "renommer")) {
				if (count != 2)
					return Missing("renommer nom nouveau");
				const NkNodeId n = Require(m.Bare(0), rep);
				const NkString nv = NameOwn(m.Bare(1));
				if (n == graph::NK_NODE_INVALID)
					return false;
				if (Equals(g.Find(n)->type.CStr(), "sortie") || nv.Empty() ||
					FindNode(nv.CStr()) != graph::NK_NODE_INVALID) {
					Append(rep, "« ", nv.CStr(),
						   " » ne convient pas : nom deja pris, vide, ou noeud sortie (qui garde son nom).");
					return false;
				}
				g.Find(n)->label = nv;
				Append(rep, "renomme ", nv.CStr());
				return change = true;
			}
			if (Equals(v, "placer")) {
				float32 x = 0.f, y = 0.f;
				if (count != 3 || !NkTexReadNumber(m.Bare(1), x) || !NkTexReadNumber(m.Bare(2), y))
					return Missing("placer nom x y");
				const NkNodeId n = Require(m.Bare(0), rep);
				if (n == graph::NK_NODE_INVALID)
					return false;
				g.Find(n)->x = x;
				g.Find(n)->y = y;
				return change = true;
			}
			if (Equals(v, "ranger")) {
				if (Equals(m.Bare(0), "neufs")) // sans deplacer ce qui est deja place
					ArrangeNew();
				else
					Arrange();
				rep = NkString("range");
				return change = true;
			}
			if (Equals(v, "titre")) {
				if (!count)
					return Missing("titre \"Nom de la matiere\"");
				mE.title = m.bare[0];
				for (uint32 i = 1; i < count; ++i)
					Append(mE.title, " ", m.Bare(i));
				return change = true;
			}
			if (Equals(v, "taille") || Equals(v, "tuile")) {
				float32 x = 0.f;
				const bool t = v[1] == 'a';
				if (!NkTexReadNumber(m.Bare(0), x) ||
					(t ? (x < 16.f || x > 4096.f || x != math::NkFloor(x)) : (x < 0.001f || x > 1000.f)))
					return Missing(t ? "taille N, un entier de 16 a 4096 (pixels)"
									 : "tuile M, de 0.001 a 1000 (metres)");
				if (t)
					mE.size = (int32)x;
				else
					mE.tile = x;
				return change = true;
			}
			if (Equals(v, "nouveau")) {
				New();
				rep = NkString("graphe vide");
				return change = true;
			}
			if (Equals(v, "lire")) {
				Write(rep, false);
				return true;
			}
			if (Equals(v, "noeuds")) {
				NkTexCatalogText(rep);
				return true;
			}
			if (Equals(v, "decrire"))
				return NkTexKindSheet(m.Bare(0), rep);
			if (Equals(v, "erreurs")) {
				NkTexMaps c;
				NkString e;
				if (!Compute(64, c, &e)) {
					rep = e;
					return true;
				}
				const NkNode *s = g.Find(FindNode("sortie"));
				bool withoutColor = false;
				for (usize k = 0; s && k < 2 && k < s->sockets.Size(); ++k) { // couleur, rugosite
					const NkGraphValue *c0 =
						g.SocketDefault(s->id, s->sockets[k].name.CStr(), NkSocketDir::NK_SocketDir_Input);
					if (g.IncomingOf(s->id, (int32)k) || (c0 && c0->IsSet()))
						continue; // une valeur POSEE est un choix, pas un oubli
					withoutColor = withoutColor || k == 0;
					Append(rep, "sortie.", s->sockets[k].name.CStr(),
						   k ? " n'est reliee a rien : une valeur unie.\n"
							 : " n'est reliee a rien : la matiere est grise.\n");
				}
				if (s) { // une hauteur existe, et la sortie ne la lit pas : le relief est perdu
					const int32 h = s->FindSocket("hauteur", NkSocketDir::NK_SocketDir_Input);
					const NkGraphValue *c0 = g.SocketDefault(s->id, "hauteur", NkSocketDir::NK_SocketDir_Input);
					for (uint32 i = 0; i < g.RawNodeCount() && !g.IncomingOf(s->id, h) && !(c0 && c0->IsSet()); ++i) {
						const NkNode *n = g.RawNodeAt(i);
						if (!n || !n->alive || n->FindSocket("hauteur", NkSocketDir::NK_SocketDir_Output) < 0)
							continue;
						Append(rep, "sortie.hauteur n'est reliee a rien : pas de relief. « relier ", n->label.CStr(),
							   ".hauteur -> sortie.hauteur » ?\n");
						break;
					}
				}
				for (uint32 i = 0; i < g.RawNodeCount(); ++i) { // un bout de chaine que personne ne lit
					const NkNode *n = g.RawNodeAt(i);
					if (!n || !n->alive || Equals(n->type.CStr(), "sortie"))
						continue;
					bool read = false;
					for (uint32 k = 0; k < g.LinkCount() && !read; ++k)
						read = g.LinkAt(k) && g.LinkAt(k)->fromNode == n->id;
					const NkTexKind *nat = KindOf(n);
					if (!read) {
						Append(rep, n->label.CStr(), " (", nat->key, ") n'est lu par personne");
						if (withoutColor && nat->nOutputs && nat->outputs[0].color)
							Append(rep, " : « relier ", n->label.CStr(), " -> sortie.couleur » ?");
						rep.Append(".\n");
					}
				}
				NkVector<graph::NkGraphDiag> diags; // les controles generiques du graphe (prises inconnues, cycles...)
				g.Validate(diags);
				for (usize i = 0; i < diags.Size(); ++i)
					if (diags[i].issue !=
						graph::NkGraphIssue::NK_GraphIssue_Default_Type_Mismatch) // un gris sur une entree de couleur
																				  // est permis ici
						Append(rep, "graphe : ", graph::NkGraphIssueName(diags[i].issue), "\n");
				if (rep.Empty())
					rep = NkString("aucune erreur");
				return true;
			}
			if (Equals(v, "mesurer"))
				return Measure(m.Bare(0), rep);
			if (Equals(v, "apercu")) {
				if (count != 2)
					return Missing("apercu nom fichier.png");
				NkTexMaps c;
				if (!Compute(256, c, &rep, true))
					return false;
				const NkTexImage *im = nullptr;
				const char *q = m.Bare(0);
				if (Equals(q, "normale") || Equals(q, "orm") || Equals(q, "hauteur") || Equals(q, "couleur"))
					im = q[0] == 'n' ? &c.normal : q[0] == 'o' ? &c.orm : q[0] == 'h' ? &c.height : &c.color;
				else {
					const NkNodeId n = Require(q, rep);
					if (n == graph::NK_NODE_INVALID)
						return false;
					im = evaluator.ImageOf(n);
				}
				const bool ok = im && NkTexWritePNG(*im, m.Bare(1), im->channels == 3 && q[0] != 'n' && q[0] != 'o');
				Append(rep, ok ? "ecrit " : "ecriture impossible : ", m.Bare(1));
				return ok;
			}
			if (Equals(v, "modeles")) {
				for (uint32 i = 0; i < NkTexPresetCount(); ++i)
					Append(rep, NkTexPresetAt(i).key, " : ", NkTexPresetAt(i).title, "\n");
				return true;
			}
			if (Equals(v, "modele")) {
				const NkTexPreset *q = NkTexFindPreset(m.Bare(0));
				if (!q) {
					Append(rep, "modele inconnu « ", m.Bare(0), " ».");
					NkVector<const char *> names;
					for (uint32 i = 0; i < NkTexPresetCount(); ++i)
						names.PushBack(NkTexPresetAt(i).key);
					Propose(rep, NkTexNormalize(m.Bare(0)).CStr(), names.Data(), (uint32)names.Size());
					return false;
				}
				// Dans un lot factice : la commande « modele » ne compte que pour UN cran, celui
				// que pose Execute (Read en poserait un second).
				NkString e;
				++mBatch;
				New();
				const uint32 refusal = ExecuteText(q->text, e);
				--mBatch;
				if (refusal) {
					Append(rep, "modele defectueux : ", e.CStr());
					return false;
				}
				Arrange();
				Append(rep, "modele ", q->key, " pose");
				return change = true;
			}
			if (Equals(v,
					   "refaire")) { // « comment c'est fait » : le meme motif a cote, avec les seuls elements de base
				const NkNodeId n = count ? Require(m.Bare(0), rep) : graph::NK_NODE_INVALID;
				if (n == graph::NK_NODE_INVALID)
					return count ? false : Missing("refaire nom");
				const NkString type = g.Find(n)->type;
				NkString last, e;
				const NkString lines = NkTexRemakeText(*this, type.CStr(), last);
				if (lines.Empty()) {
					Append(rep, "« ", type.CStr(), " » n'a pas encore sa recette en elements de base.");
					return false;
				}
				++mBatch; // un seul cran, celui d'Execute
				const uint32 refusal = ExecuteText(lines.CStr(), e);
				--mBatch;
				if (refusal) {
					Append(rep, "recette defectueuse : ", e.CStr());
					return false;
				}
				ArrangeNew();
				Append(rep, "refait a cote ; regarde le noeud ", last.CStr());
				return change = true;
			}
			if (Equals(v, "variante"))
				return change = Variant(m, rep);
			if (Equals(v, "palette"))
				return change = Palette(m, rep);
			if (Equals(v, "couche"))
				return change = Overlay(m, rep);
			if (Equals(v, "pile"))
				return Push(m.bare, m.key, m.value, rep, change);
			if (Equals(v,
					   "dessous")) { // « dessous rouille_flou entree=hauteur » : le fichier garde ce que la pile a note
				const NkNodeId n = count ? Require(m.Bare(0), rep) : graph::NK_NODE_INVALID;
				if (n == graph::NK_NODE_INVALID)
					return count ? false : Missing("dessous nom entree=carte");
				NkString t;
				for (usize i = 0; i < m.key.Size(); ++i) {
					if (KindOf(g.Find(n))->FindInput(m.key[i].CStr()) < 0 ||
						KindOf(g.Find(FindNode("sortie")))->FindInput(m.value[i].CStr()) < 0)
						return Missing("dessous nom entree=couleur|rugosite|metal|hauteur|occlusion");
					Append(t, i ? " " : "", m.key[i].CStr(), "=", m.value[i].CStr());
				}
				if (t.Empty())
					g.RemoveProp(n, NK_TP_BELOW);
				else
					g.SetProp(n, NK_TP_BELOW, graph::NkValueText(Type(g, NK_TT_TEXT), t.CStr()));
				rep = NkString("note");
				return change = true;
			}
			if (Equals(v, "exporter")) {
				float32 t = (float32)mE.size;
				if (!count || (count > 1 && (!NkTexReadNumber(m.Bare(1), t) || t < 16.f || t > 4096.f)))
					return Missing("exporter dossier [taille de 16 a 4096]");
				return ExportToFolder(m.Bare(0), (int32)t, rep);
			}
			if (Equals(v, "appliquer")) {
				if (!host.Apply) {
					rep = NkString("aucune scene ouverte : rien a qui appliquer la matiere.");
					return false;
				}
				return host.Apply(host.data, *this, m.Bare(0), rep);
			}
			Append(rep, "verbe inconnu « ", v, " ».");
			Propose(rep, v, kVerbs, kCountVerbs);
			return false;
		}

		// (16/12/2026) un noeud porte ses reglages : il est plus haut, et pas le meme d'un type a l'autre. Chaque
		// colonne s'empile donc a la hauteur de SES noeuds (avant : un pas unique de 250, et 230 d'une colonne a
		// l'autre).
		static constexpr float32 kDiffRow = 36.f;
		static constexpr float32 kStepColumn = NK_TEX_NODE_LARGE + 70.f;

		static float32 HeightOf(const NkNode &n) {
			const NkTexKind *t = KindOf(&n);
			return t ? NkTexNodeHeight(*t) : 200.f;
		}

		/// Un fichier d'avant les reglages sur les noeuds : ses rangees sont trop serrees. Elles s'ecartent toutes du
		/// meme rapport, donc l'ordre et les alignements de son auteur restent. Rien d'autre ne change ; rien a
		/// annuler.
		bool NkTexDocument::SpreadOut() {
			float32 times = 1.f, large = 1.f;
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i)
				for (uint32 j = 0; j < mE.g.RawNodeCount(); ++j) {
					const NkNode *a = mE.g.RawNodeAt(i), *b = mE.g.RawNodeAt(j);
					if (i == j || !a || !b || !a->alive || !b->alive)
						continue;
					const float32 dx = b->x - a->x, dy = b->y - a->y, h = HeightOf(*a) + 16.f;
					if (dx > -120.f && dx < 120.f && dy >= 120.f && dy < h)
						times = math::NkMax(times, h / dy);
					if (dy > -60.f && dy < 60.f && dx >= 150.f &&
						dx < NK_TEX_NODE_LARGE + 40.f) // deux voisins d'une rangee
						large = math::NkMax(large, (NK_TEX_NODE_LARGE + 40.f) / dx);
				}
			if (times <= 1.f && large <= 1.f)
				return false;
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i)
				if (const NkNode *a = mE.g.RawNodeAt(i))
					if (NkNode *n = a->alive ? mE.g.Find(a->id) : nullptr) {
						n->x *= large;
						n->y *= times;
					}
			return true;
		}

		void NkTexDocument::Arrange() {
			// la colonne d'un noeud : le plus long chemin qui le mene a un puits
			NkVector<NkNodeId> o;
			if (!mE.g.TopoSort(o))
				return;
			NkVector<int32> col;
			NkVector<float32> bottom;
			col.Resize(o.Size(), 0);
			bottom.Resize(o.Size() + 1, 0.f);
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
				n->x = -kStepColumn * (float32)col[i];
				n->y = bottom[(usize)col[i]];
				bottom[(usize)col[i]] += HeightOf(*n) + kDiffRow;
			}
		}

		void NkTexDocument::ArrangeNew() {
			// Les noeuds jamais places (en 0, 0) vont SOUS les autres, par colonne ; rien d'autre ne bouge.
			NkVector<NkNodeId> o;
			if (!mE.g.TopoSort(o))
				return;
			float32 bottom = 0.f;
			NkVector<NkNodeId> fresh;
			for (usize i = 0; i < o.Size(); ++i) {
				const NkNode *n = mE.g.Find(o[i]);
				if (n->x == 0.f && n->y == 0.f && !Equals(n->type.CStr(), "sortie"))
					fresh.PushBack(o[i]);
				else
					bottom = math::NkMax(bottom, n->y + HeightOf(*n) + kDiffRow);
			}
			float32 high = 0.f;						   ///< le plus haut noeud de la ligne en cours
			for (usize i = 0; i < fresh.Size(); ++i) { // le plus en amont a gauche, quatre par ligne
				NkNode *n = mE.g.Find(fresh[i]);
				if (i && !(i % 4)) {
					bottom += high + kDiffRow;
					high = 0.f;
				}
				n->x = -kStepColumn * (float32)(4 - (int32)(i % 4));
				n->y = bottom;
				high = math::NkMax(high, HeightOf(*n));
			}
		}

		void NkTexDocument::Restitch(NkNodeId id, NkString &rep) {
			const NkNode *n = mE.g.Find(id);
			const NkTexKind *nat = KindOf(n);
			// L'entree PRINCIPALE : la premiere reliee qui porte une image (un masque, un champ la
			// guident, ils ne la portent pas) ; sinon la premiere constante posee.
			auto Guide = [&](uint32 k) {
				const char *e = nat->inputs[k].name;
				return Equals(e, "masque") || Equals(e, "champ") || Equals(e, "densite");
			};
			NkNodeId of = graph::NK_NODE_INVALID;
			NkString outputOf;
			NkGraphValue constant;
			for (uint32 k = 0; k < nat->nInputs && of == graph::NK_NODE_INVALID; ++k)
				if (!Guide(k))
					if (const graph::NkLink *l =
							mE.g.IncomingOf(id, n->FindSocket(nat->inputs[k].name, NkSocketDir::NK_SocketDir_Input))) {
						of = l->fromNode;
						outputOf = mE.g.Find(of)->sockets[(usize)l->fromSocket].name;
					}
			for (uint32 k = 0; k < nat->nInputs && of == graph::NK_NODE_INVALID && !constant.IsSet(); ++k)
				if (!Guide(k))
					if (const NkGraphValue *v =
							mE.g.SocketDefault(id, nat->inputs[k].name, NkSocketDir::NK_SocketDir_Input))
						constant = *v;
			NkVector<NkNodeId> to;
			NkVector<NkString> input;
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
				const NkNode *q = mE.g.RawNodeAt(i);
				for (usize k = 0; q && q->alive && k < q->sockets.Size(); ++k) {
					const graph::NkLink *l = mE.g.IncomingOf(q->id, (int32)k);
					if (l && l->fromNode == id) {
						to.PushBack(q->id);
						input.PushBack(q->sockets[k].name);
					}
				}
			}
			mE.g.RemoveNode(id);
			for (usize i = 0; i < to.Size(); ++i) {
				const NkNode *q = mE.g.Find(to[i]);
				if (of != graph::NK_NODE_INVALID) {
					if (mE.g.Connect(of, outputOf.CStr(), to[i], input[i].CStr()) ==
						graph::NkLinkError::NK_LinkError_OK)
						Append(rep, " ; ", mE.g.Find(of)->label.CStr(), " relie a ", q->label.CStr(),
							   (NkString(".") + input[i]).CStr());
				} else if (constant.IsSet()) {
					// la valeur du catalogue ne s'ecrit pas : le document d'avant la couche revient au bit
					const NkTexKind *nq = KindOf(q);
					if (nq->FindInput(input[i].CStr()) < 0)
						continue; // un reglage : il garde son nombre
					const float32 fallback = nq->inputs[nq->FindInput(input[i].CStr())].fallback;
					const bool same = constant.numbers.Size() == 1 && constant.numbers[0] == fallback;
					mE.g.SetSocketDefault(to[i], input[i].CStr(), NkSocketDir::NK_SocketDir_Input,
										  same ? NkGraphValue() : constant);
				}
			}
		}

		bool NkTexDocument::Overlay(Words &m, NkString &rep) {
			NkTexOverlay c;
			static const char *const kKeys[] = {"motif",	"couleur", "quantite", "echelle", "opacite",
												"rugosite", "metal",   "relief",   "graine",  "matiere"};
			static const char *const kOthers[][2] = {
				{"color", "couleur"},	   {"teinte", "couleur"}, {"densite", "quantite"},	{"presence", "quantite"},
				{"quantity", "quantite"},  {"scale", "echelle"},  {"echelle_x", "echelle"}, {"opacity", "opacite"},
				{"roughness", "rugosite"}, {"hauteur", "relief"}, {"seed", "graine"},		{"type", "motif"}};
			for (usize i = 0; i < m.bare.Size();
				 ++i) // « couche rouille taches », « couche rayures » : le motif sans sa cle
				if (const char *k = NkTexOverlayPattern(m.bare[i].CStr())) {
					c.pattern = NkString(k);
					if (m.bare.Size() > 1)
						m.bare.Erase(m.bare.Begin() + i);
					break;
				}
			c.name = m.bare.Size() ? NameOwn(m.Bare(0)) : NkString();
			for (usize i = 0; i < m.key.Size(); ++i) {
				NkString k = NkTexNormalize(m.key[i].CStr());
				for (auto &a : kOthers)
					if (Equals(k.CStr(), a[0]))
						k = NkString(a[1]);
				const char *v = m.value[i].CStr();
				if (Equals(k.CStr(), "motif")) {
					c.pattern = NkTexNormalize(v);
					continue;
				}
				if (Equals(k.CStr(), "matiere") || Equals(k.CStr(), "modele")) {
					const NkTexPreset *mo = NkTexFindPreset(v);
					if (!mo) {
						NkVector<const char *> names;
						for (uint32 q = 0; q < NkTexPresetCount(); ++q)
							names.PushBack(NkTexPresetAt(q).key);
						Append(rep, "couche : pas de modele « ", v, " ».");
						Propose(rep, NkTexNormalize(v).CStr(), names.Data(), (uint32)names.Size());
						return false;
					}
					c.material = NkString(mo->key);
					continue;
				}
				if (Equals(k.CStr(), "couleur")) {
					if (!NkTexReadColor(v, c.color)) {
						Append(rep, "couche : couleur attend #rrggbb ou un nom de couleur (recu « ", v, " »).");
						return false;
					}
					c.aColor = true;
					continue;
				}
				float32 x = 0.f;
				const bool count = NkTexReadNumber(v, x);

				struct {
						const char *name;
						float32 mini, maxi;
						float32 *ou;
				} T[] = {{"quantite", 0.01f, 1.f, &c.quantity}, {"echelle", 1.f, 256.f, &c.scale},
						 {"opacite", 0.f, 1.f, &c.opacity},		{"rugosite", 0.f, 1.f, &c.roughness},
						 {"metal", 0.f, 1.f, &c.metal},			{"relief", -1.f, 1.f, &c.relief}};

				bool known = false, good = false;
				for (auto &t : T)
					if (Equals(k.CStr(), t.name)) {
						known = true;
						good = count && x >= t.mini && x <= t.maxi;
						if (good)
							*t.ou = x;
						else
							Append(rep, "couche : ", t.name, " attend un nombre de ", NkTexWriteNumber(t.mini).CStr(),
								   (NkString(" a ") + NkTexWriteNumber(t.maxi)).CStr());
					}
				c.aRelief = c.aRelief || (good && Equals(k.CStr(), "relief"));
				if (Equals(k.CStr(), "graine")) {
					known = true;
					good = count && x >= 0.f && x <= 99999.f;
					c.seed = (int32)x;
					if (!good)
						rep.Append("couche : graine attend un entier de 0 a 99999");
				}
				if (!known) {
					Append(rep, "couche n'a pas de reglage « ", m.key[i].CStr(), " ».");
					Propose(rep, k.CStr(), kKeys, (uint32)(sizeof(kKeys) / sizeof(kKeys[0])));
					return false;
				}
				if (!good) {
					Append(rep, " (recu « ", v, " »).");
					return false;
				}
			}
			NkString lines, e;
			// Redire une couche la REFAIT : « couche rouille quantite=0.6 ... » n'en empile pas une seconde.
			bool redone = false;
			{
				NkString word = c.name.Empty() ? c.pattern : c.name;
				for (uint32 i = 0; i < mE.g.RawNodeCount() && !redone; ++i) {
					const NkNode *q = mE.g.RawNodeAt(i);
					const NkGraphValue *t = q && q->alive ? mE.g.FindProp(q->id, NK_TP_GROUP) : nullptr;
					redone = t && NameOwn(t->text.CStr()) == word;
				}
				if (redone) {
					if (!NkTexOverlayText(*this, c, lines, rep)) // fausse : l'ancienne reste
						return false;
					lines = NkString("retirer ");
					lines.Append(word);
					++mBatch;
					ExecuteText(lines.CStr(), e);
					--mBatch;
					lines = NkString();
				}
			}
			if (!NkTexOverlayText(*this, c, lines, rep))
				return false;
			++mBatch; // un lot factice, comme « modele » : un seul cran, celui d'Execute
			const uint32 refusal = ExecuteText(lines.CStr(), e);
			--mBatch;
			if (refusal) {
				Append(rep, "couche impossible : ", e.CStr());
				return false;
			}
			ArrangeNew();
			Append(rep, "couche ", c.name.Empty() ? c.pattern.CStr() : c.name.CStr(),
				   redone ? " refaite (motif " : " posee (motif ", c.pattern.CStr(), ")");
			return true;
		}

		bool NkTexDocument::Variant(Words &m, NkString &rep, NkNodeId single) {
			float32 seed = 0.f, hue = 0.f, ech = 1.f, sat = 1.f, light = 1.f, rough = 0.f, relief = 1.f;
			float32 mat = 0.f,
					shiny = 0.f; // l'adjectif dit le sens : un petit modele se trompe de signe sur « rugosite »
			float32 heat = 0.f;	 // -1 froid, 1 chaud : du rouge contre du bleu, a luminance egale
			float32 size = 1.f,
					count = 1.f; // « taille=2 » : deux fois plus gros ; « nombre=2 » : deux fois plus d'elements
			static const char *const kOthers[][2] = {
				{"luminosite", "lumiere"}, {"clarte", "lumiere"},	  {"seed", "graine"},		 {"scale", "echelle"},
				{"couleur", "teinte"},	   {"rugosity", "rugosite"},  {"grosseur", "taille"},	 {"size", "taille"},
				{"quantite", "nombre"},	   {"brillance", "brillant"}, {"brillante", "brillant"}, {"mate", "mat"},
				{"chaud", "chaleur"},	   {"temperature", "chaleur"}};

			struct {
					const char *name;
					float32 *v;
					float32 mini, maxi;
			} T[] = {{"graine", &seed, 0.f, 999.f},	 {"teinte", &hue, -180.f, 180.f}, {"echelle", &ech, 0.1f, 8.f},
					 {"saturation", &sat, 0.f, 4.f}, {"lumiere", &light, 0.f, 4.f},	  {"rugosite", &rough, -1.f, 1.f},
					 {"relief", &relief, 0.f, 20.f}, {"taille", &size, 0.125f, 10.f}, {"nombre", &count, 0.1f, 8.f},
					 {"mat", &mat, 0.f, 1.f},		 {"brillant", &shiny, 0.f, 1.f},  {"chaleur", &heat, -1.f, 1.f}};

			for (usize i = 0; i < m.key.Size(); ++i) {
				bool seen = false;
				for (auto &a : kOthers)
					if (Equals(NkTexNormalize(m.key[i].CStr()).CStr(), a[0]))
						m.key[i] = NkString(a[1]);
				for (auto &t : T)
					if (Equals(t.name, NkTexNormalize(m.key[i].CStr()).CStr()))
						seen = NkTexReadNumber(m.value[i].CStr(), *t.v) && *t.v >= t.mini && *t.v <= t.maxi;
				if (!seen) {
					Append(rep, "variante : « ", m.key[i].CStr(), "=", m.value[i].CStr(),
						   " » refuse. Permis : graine (0 a 999), teinte (-180 a 180), taille (0.125 a 10, 2 : plus "
						   "gros), nombre (0.1 a 8, 2 : plus d'elements), saturation et lumiere (0 a 4), chaleur (-1 "
						   "froid a 1 chaud), mat et brillant (0 a 1), rugosite (-1 brillant a 1 mat), relief (0 a 20, "
						   "multiplie).");
					return false;
				}
			}
			if (!m.key.Size()) {
				rep = NkString("forme attendue : variante graine=3 teinte=20 echelle=2 saturation=1 lumiere=1 "
							   "rugosite=0.2 relief=2");
				return false;
			}
			ech *= count / size;
			rough += mat - shiny;
			rough = rough < -1.f ? -1.f : (rough > 1.f ? 1.f : rough);
			auto Shift = [&](float32 c[3]) {
				float32 q[3] = {c[0], c[1], c[2]};
				NkTexTint(q, hue, sat, light, c);
				if (heat != 0.f) {
					const float32 before = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
					c[0] *= 1.f + 0.45f * heat;
					c[2] *= 1.f - 0.45f * heat;
					const float32 after = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
					for (int32 k = 0; k < 3 && after > 1e-6f; ++k)
						c[k] *= before / after;
				}
			};
			static const char *const kScales[] = {"echelle_x", "echelle_y", "colonnes", "rangees",
												  "repeter_x", "repeter_y", "fils_x",	"fils_y"};
			for (uint32 i = 0; i < mE.g.RawNodeCount(); ++i) {
				const NkNode *n = mE.g.RawNodeAt(i);
				const NkTexKind *nat = n && n->alive ? KindOf(n) : nullptr;
				if (!nat || (single != graph::NK_NODE_INVALID && n->id != single))
					continue;
				for (uint32 k = 0; k < nat->nSettings; ++k) {
					const NkTexSetting &r = nat->settings[k];
					const NkGraphValue *pv = mE.g.FindProp(n->id, r.name);
					if (r.category == NkTexCategory::NK_TexCategory_Integer) {
						float32 x = pv ? pv->numbers[0] : r.fallback, y = x;
						if (Equals(r.name, "graine"))
							y = (float32)(((int32)x + (int32)seed * 1009) % 100000);
						for (const char *e : kScales)
							if (ech != 1.f && x > 0.f && Equals(r.name, e)) {
								const float32 step = Equals(nat->key, "tissage") ? 4.f
													 : (Equals(nat->key, "damier") || Equals(nat->key, "briques"))
														 ? 2.f
														 : 1.f;
								y = step * math::NkFloor(x * ech / step + 0.5f);
								y = y < (step > r.minimum ? step : r.minimum) ? (step > r.minimum ? step : r.minimum)
																			  : (y > r.maximum ? r.maximum : y);
							}
						if (y != x)
							mE.g.SetProp(n->id, r.name, graph::NkValueReal(Type(mE.g, NK_TT_REAL), y));
					} else if (hue != 0.f || sat != 1.f || light != 1.f || heat != 0.f) {
						const char *s = pv ? pv->text.CStr() : r.text;
						NkVector<NkTexRampStop> a;
						float32 c[3];
						NkString t;
						if (r.category == NkTexCategory::NK_TexCategory_Ramp && NkTexReadRamp(s, a)) {
							for (usize j = 0; j < a.Size(); ++j) {
								Shift(a[j].c);
								Append(t, j ? "; " : "", NkTexWriteNumber(a[j].t).CStr(), " ",
									   NkTexWriteColor(a[j].c).CStr());
							}
						} else if (r.category == NkTexCategory::NK_TexCategory_Color && NkTexReadColor(s, c)) {
							Shift(c);
							t = NkTexWriteColor(c);
						}
						if (!t.Empty())
							mE.g.SetProp(n->id, r.name, graph::NkValueText(Type(mE.g, NK_TT_TEXT), t.CStr()));
					}
				}
			}
			const NkNodeId so = FindNode("sortie");
			if (relief != 1.f) {
				const NkGraphValue *pv = mE.g.FindProp(so, "relief");
				const float32 r = (pv ? pv->numbers[0] : 2.f) * relief;
				mE.g.SetProp(so, "relief", graph::NkValueReal(Type(mE.g, NK_TT_REAL), r > 100.f ? 100.f : r));
			}
			if (rough != 0.f) {
				const int32 s = mE.g.Find(so)->FindSocket("rugosite", NkSocketDir::NK_SocketDir_Input);
				const graph::NkLink *l = mE.g.IncomingOf(so, s);
				auto Clamp = [](float32 x) {
					// Ramène la valeur dans [0, 1].
					return x < 0.f ? 0.f : (x > 1.f ? 1.f : x);
				};
				if (!l) {
					const NkGraphValue *c = mE.g.SocketDefault(so, "rugosite", NkSocketDir::NK_SocketDir_Input);
					mE.g.SetSocketDefault(
						so, "rugosite", NkSocketDir::NK_SocketDir_Input,
						graph::NkValueReal(Type(mE.g, NK_TT_GRAY),
										   Clamp((c && c->numbers.Size() ? c->numbers[0] : 0.5f) + rough)));
				} else {
					// Un noeud de calcul a nous, entre la source et la sortie ; une seconde variante le regle.
					NkNodeId a = FindNode("ajuste_rugosite");
					float32 d = rough;
					if (a == graph::NK_NODE_INVALID) {
						const NkNodeId of = l->fromNode;
						const NkString sn = mE.g.Find(of)->sockets[(usize)l->fromSocket].name;
						a = AddNode(*NkTexFindKind("math"), "ajuste_rugosite");
						mE.g.Find(a)->x = mE.g.Find(so)->x - 130.f;
						mE.g.Find(a)->y = mE.g.Find(so)->y + 95.f;
						mE.g.Connect(of, sn.CStr(), a, "a");
						mE.g.Connect(a, "valeur", so, "rugosite");
					} else if (const NkGraphValue *b = mE.g.SocketDefault(a, "b", NkSocketDir::NK_SocketDir_Input)) {
						const NkGraphValue *op = mE.g.FindProp(a, "operation");
						d += op && Equals(op->text.CStr(), "soustraire") ? -b->numbers[0] : b->numbers[0];
					}
					mE.g.SetProp(a, "operation",
								 graph::NkValueText(Type(mE.g, NK_TT_TEXT), d < 0.f ? "soustraire" : "ajouter"));
					mE.g.SetSocketDefault(a, "b", NkSocketDir::NK_SocketDir_Input,
										  graph::NkValueReal(Type(mE.g, NK_TT_GRAY), Clamp(d < 0.f ? -d : d)));
				}
			}
			rep = NkString("variante posee");
			return true;
		}

		NkNodeId NkTexDocument::ColorNode(bool ramp) const {
			NkVector<NkNodeId> file;
			NkNodeId target = graph::NK_NODE_INVALID;
			const NkNode *s = mE.g.Find(FindNode("sortie"));
			if (const graph::NkLink *l = s ? mE.g.IncomingOf(s->id, 0) : nullptr)
				file.PushBack(l->fromNode);
			NkVector<NkTexLayer> stack;
			NkTexReadStack(*this, stack);
			for (usize i = 0; i < file.Size() && target == graph::NK_NODE_INVALID; ++i) {
				const NkNode *n = mE.g.Find(file[i]);
				if (Equals(n->type.CStr(), "rampe") || (!ramp && Equals(n->type.CStr(), "uniforme")))
					target = n->id;
				// Sous une couche (rouille, mousse), la matiere est au FOND : la rampe de la couche n'est pas la
				// sienne.
				const NkGraphValue *gr = mE.g.FindProp(n->id, NK_TP_GROUP);
				bool overlay =
					gr && Equals(n->type.CStr(), "melange") &&
					(FindNode((NameOwn(gr->text.CStr()) + NkString("_teinte")).CStr()) != graph::NK_NODE_INVALID ||
					 FindNode((NameOwn(gr->text.CStr()) + NkString("_motif")).CStr()) != graph::NK_NODE_INVALID);
				for (usize k = 0; k < stack.Size(); ++k)
					overlay = overlay || stack[k].channels[0].node == n->id;
				const int32 background = overlay ? n->FindSocket("fond", NkSocketDir::NK_SocketDir_Input) : -1;
				for (usize k = 0; k < n->sockets.Size() && file.Size() < 256; ++k)
					if (const graph::NkLink *l =
							background < 0 || (int32)k == background ? mE.g.IncomingOf(n->id, (int32)k) : nullptr)
						file.PushBack(l->fromNode);
			}
			return target;
		}

		bool NkTexDocument::Palette(Words &m, NkString &rep) {
			// la rampe a teindre : nommee, sinon la premiere trouvee en remontant de sortie.couleur
			NkNodeId target = graph::NK_NODE_INVALID;
			NkVector<NkTexRampStop> c;
			const char *photo = nullptr;
			for (usize i = 0; i < m.bare.Size(); ++i) {
				NkTexRampStop a;
				const NkNode *q = mE.g.Find(FindNode(m.bare[i].CStr()));
				if (q && Equals(q->type.CStr(), "rampe")) // une rampe nommee « mousse » passe avant la couleur mousse
					target = q->id;
				else if (NkTexReadColor(m.bare[i].CStr(), a.c))
					c.PushBack(a);
				else if (FindNode(m.bare[i].CStr()) != graph::NK_NODE_INVALID)
					target = FindNode(m.bare[i].CStr());
				else
					photo = m.bare[i].CStr();
			}
			auto Luminance = [](const float32 *x) {
				// La luminance perçue d'une couleur linéaire.
				return 0.2126f * x[0] + 0.7152f * x[1] + 0.0722f * x[2];
			};
			if (photo) {
				NkImage im;
				if (!im.Load(photo, 4) || !im.IsValid()) {
					Append(rep, "« ", photo, " » n'est ni une couleur #rrggbb, ni un noeud, ni une image lisible.");
					return false;
				}
				// 4096 points repartis, classes par lumiere, puis cinq groupes egaux : leurs moyennes
				NkVector<NkTexRampStop> pts;
				for (int32 j = 0; j < 64; ++j)
					for (int32 i = 0; i < 64; ++i) {
						const uint8 *p = im.RowPtr((2 * j + 1) * im.Height() / 128) +
										 (usize)((2 * i + 1) * im.Width() / 128) * (usize)im.BytesPP();
						NkTexRampStop a;
						for (int32 k = 0; k < 3; ++k)
							a.c[k] = NkTexFromSRGB((float32)p[k] / 255.f);
						a.t = Luminance(a.c);
						pts.PushBack(a);
					}
				for (usize step = 1750; step > 0; step = step > 3 ? step * 4 / 9 : step - 1) // tri de Shell
					for (usize i = step; i < pts.Size(); ++i) {
						const NkTexRampStop t = pts[i];
						usize j = i;
						for (; j >= step && pts[j - step].t > t.t; j -= step)
							pts[j] = pts[j - step];
						pts[j] = t;
					}
				c.Clear();
				for (usize g5 = 0; g5 < 5; ++g5) {
					NkTexRampStop a;
					const usize d = g5 * pts.Size() / 5, f = (g5 + 1) * pts.Size() / 5;
					for (usize i = d; i < f; ++i)
						for (int32 k = 0; k < 3; ++k)
							a.c[k] += pts[i].c[k] / (float32)(f - d);
					c.PushBack(a);
				}
			}
			if (c.Size() < 2 || c.Size() > 32) {
				rep = NkString("forme attendue : palette [rampe] #sombre #moyen #clair (de 2 a 32 couleurs), ou "
							   "palette photo.png");
				return false;
			}
			if (target == graph::NK_NODE_INVALID)
				target = ColorNode(true);
			const NkNode *r = mE.g.Find(target);
			if (!r || !Equals(r->type.CStr(), "rampe")) {
				rep = NkString("aucune rampe ne donne la couleur : « ajouter rampe », la relier a sortie.couleur, puis "
							   "« palette ».");
				return false;
			}
			for (usize i = 1; i < c.Size(); ++i) // du sombre au clair, comme une rampe de matiere
				for (usize j = i; j > 0 && Luminance(c[j - 1].c) > Luminance(c[j].c); --j) {
					const NkTexRampStop t = c[j];
					c[j] = c[j - 1];
					c[j - 1] = t;
				}
			{ // une rampe qui allait du clair au sombre (le marbre et ses veines) garde son sens
				const NkGraphValue *pv = mE.g.FindProp(target, "arrets");
				NkVector<NkTexRampStop> a;
				if (pv && NkTexReadRamp(pv->text.CStr(), a) && a.Size() > 1 &&
					Luminance(a[0].c) > Luminance(a[a.Size() - 1].c) + 0.02f)
					for (usize i = 0, j = c.Size() - 1; i < j; ++i, --j) {
						const NkTexRampStop q = c[i];
						c[i] = c[j];
						c[j] = q;
					}
			}
			NkString t;
			for (usize i = 0; i < c.Size(); ++i)
				Append(
					t, i ? "; " : "",
					NkTexWriteNumber(math::NkFloor((float32)i / (float32)(c.Size() - 1) * 100.f + 0.5f) / 100.f).CStr(),
					" ", NkTexWriteColor(c[i].c).CStr());
			if (!SetSetting(target, "arrets", t.CStr(), rep))
				return false;
			Append(rep, "palette posee sur ", r->label.CStr(), " : ", t.CStr());
			return true;
		}

		bool NkTexDocument::Measure(const char *what, NkString &rep) {
			NkTexMaps c;
			if (!Compute(256, c, &rep, what[0] != 0))
				return false;
			auto One = [&](const char *name, const NkTexImage &im) {
				for (int32 k = 0; k < im.channels; ++k) {
					float64 s = 0.0, s2 = 0.0;
					float32 mn = 1e9f, mx = -1e9f;
					uint32 sat = 0;
					const int32 n = im.w * im.h;
					for (int32 i = 0; i < n; ++i) {
						const float32 x = im.px[(usize)(i * im.channels + k)];
						s += x;
						s2 += (float64)x * (float64)x;
						mn = x < mn ? x : mn;
						mx = x > mx ? x : mx;
						sat += (x <= 0.f || x >= 1.f) ? 1u : 0u;
					}
					const float64 moy = s / n, va = s2 / n - moy * moy;
					char b[200];
					NkSnprintf(b, sizeof(b), "%s%s : moyenne %.3f, de %.3f a %.3f, ecart type %.3f, satures %.1f %%\n",
							   name,
							   im.channels == 1 ? ""
												: (k == 0	? " rouge"
												   : k == 1 ? " vert"
															: " bleu"),
							   moy, (double)mn, (double)mx, math::NkSqrt(va > 0.0 ? va : 0.0),
							   100.0 * (double)sat / (double)n);
					rep.Append(b);
				}
				char b[120];
				const float32 q = NkTexSeam(im);
				NkSnprintf(b, sizeof(b), "%s : raccord %.2f (%s)\n", name, (double)q,
						   q < 2.f ? "sans couture" : "COUTURE VISIBLE");
				rep.Append(b);
			};
			if (what[0] && !Equals(what, "couleur") && !Equals(what, "hauteur") && !Equals(what, "normale") &&
				!Equals(what, "orm")) {
				const NkNodeId n = Require(what, rep);
				const NkTexImage *im = n != graph::NK_NODE_INVALID ? evaluator.ImageOf(n) : nullptr;
				if (!im)
					return false;
				One(what, *im);
				return true;
			}
			if (!what[0] || Equals(what, "couleur"))
				One("couleur", c.color);
			if (!what[0] || Equals(what, "hauteur"))
				One("hauteur", c.height);
			if (!what[0] || Equals(what, "orm"))
				One("orm", c.orm);
			if (Equals(what, "normale"))
				One("normale", c.normal);
			return true;
		}

		bool NkTexDocument::Compute(int32 size, NkTexMaps &out, NkString *error, bool all) {
			evaluator.tileM = mE.tile;
			return evaluator.Compute(mE.g, size, out, error, all);
		}

		bool NkTexDocument::ExportToFolder(const char *folder, int32 size, NkString &rep) {
			rep = NkString(); // ExportToFolder s'appelle aussi sans passer par Execute
			NkString base(folder);
			Append(base, "/", NameOwn(mE.title.CStr()).CStr());
			if (exported.version == mVersion && exported.size == size && exported.base == base) {
				bool la = true;
				const char *const kF[] = {"_couleur.png", "_normale.png", "_orm.png", "_hauteur.png", ".nktexg"};
				for (const char *f : kF)
					la = la && NkFile::Exists((base + NkString(f)).CStr());
				if (la) {
					rep = exported.answer;
					return true;
				}
			}
			NkTexMaps c;
			if (!Compute(size, c, &rep))
				return false;

			const struct {
					const char *suffixe;
					const NkTexImage *im;
					bool srgb;
			} T[] = {{"_couleur.png", &c.color, true},
					 {"_normale.png", &c.normal, false},
					 {"_orm.png", &c.orm, false},
					 {"_hauteur.png", &c.height, false}};

			for (auto &t : T) {
				NkString f = base;
				f.Append(t.suffixe);
				if (!NkTexWritePNG(*t.im, f.CStr(), t.srgb, &t == &T[0] ? &c.opacity : nullptr)) {
					Append(rep, "ecriture impossible : ", f.CStr(), " (le dossier existe-t-il ?)");
					return false;
				}
			}
			if (c.opacity.Valid() && !NkTexWritePNG(c.opacity, (base + NkString("_opacite.png")).CStr(), false)) {
				Append(rep, "ecriture impossible : ", base.CStr(), "_opacite.png");
				return false;
			}
			NkString doc, f = base;
			Write(doc);
			f.Append(".nktexg");
			if (!NkFile::WriteAllText(f.CStr(), doc.CStr())) {
				Append(rep, "ecriture impossible : ", f.CStr());
				return false;
			}
			Append(rep, "exporte ", base.CStr(), "_couleur, _normale, _orm, _hauteur (.png) et .nktexg");
			if (c.opacity.Valid())
				Append(rep, " ; la decoupe est dans la transparence de _couleur et dans _opacite.png");
			exported = Export();
			exported.version = mVersion;
			exported.size = size;
			exported.base = base;
			exported.answer = rep;
			return true;
		}

		bool NkTexWritePNG(const NkTexImage &im, const char *path, bool srgb, const NkTexImage *opacity) {
			const bool hole = opacity && opacity->w == im.w && opacity->h == im.h && opacity->Valid();
			NkImage o = NkImage::Create((uint32)im.w, (uint32)im.h, 4, 0u);
			if (!o.IsValid())
				return false;
			for (int32 y = 0; y < im.h; ++y) {
				uint8 *l = o.RowPtr(y);
				for (int32 x = 0; x < im.w; ++x) {
					for (int32 k = 0; k < 3; ++k) {
						float32 v = im.Channel(x, y, k);
						v = srgb ? NkTexToSRGB(v < 0.f ? 0.f : v) : v;
						l[x * 4 + k] = (uint8)(int32)((v < 0.f ? 0.f : (v > 1.f ? 1.f : v)) * 255.f + 0.5f);
					}
					l[x * 4 + 3] = hole ? (uint8)(int32)(opacity->Gray(x, y) * 255.f + 0.5f) : (uint8)255;
				}
			}
			return o.SavePNG(path);
		}

		void NkTexCatalogText(NkString &o) {
			for (uint32 i = 0; i < NkTexKindCount(); ++i) {
				const NkTexKind &n = NkTexKindAt(i);
				Append(o, n.key, " : ", n.help);
				for (uint32 k = 0; k < n.nInputs; ++k)
					Append(o, k ? ", " : " Entrees : ", n.inputs[k].name);
				for (uint32 k = 0; k < n.nOutputs; ++k)
					Append(o, k ? ", " : (n.nInputs ? ". Sorties : " : " Sorties : "), n.outputs[k].name);
				for (uint32 k = 0; k < n.nSettings; ++k) {
					if (n.settings[k].layer)
						continue;
					NkString d;
					Defaults(n.settings[k], d);
					Append(o, k ? ", " : ". Reglages : ", n.settings[k].name, "=", d.CStr());
				}
				o.Append("\n");
			}
		}

		bool NkTexKindSheet(const char *type, NkString &o) {
			const NkTexKind *n = NkTexFindKind(type);
			if (!n) {
				Append(o, "type de noeud inconnu « ", type, " » : « noeuds » donne la liste.");
				return false;
			}
			Append(o, n->key, " : ", n->help, "\n");
			for (uint32 k = 0; k < n->nInputs; ++k)
				Append(o, "entree ", n->inputs[k].name, n->inputs[k].color ? " (couleur ou gris)\n" : " (gris)\n");
			for (uint32 k = 0; k < n->nOutputs; ++k)
				Append(o, "sortie ", n->outputs[k].name, n->outputs[k].color ? " (couleur)\n" : " (gris)\n");
			for (uint32 k = 0; k < n->nSettings; ++k) {
				if (n->settings[k].layer)
					continue;
				Append(o, "reglage ", n->settings[k].name, " : ");
				Pending(o, n->settings[k]);
				Append(o, " ; ", n->settings[k].help ? n->settings[k].help : "", "\n");
			}
			return true;
		}

	} // namespace textures
} // namespace nkentseu
