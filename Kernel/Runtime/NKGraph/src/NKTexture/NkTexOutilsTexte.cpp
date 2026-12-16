// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexOutilsTexte.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES APPELS ECRITS DANS LE TEXTE (voir NkTexOutils.h). Un modele local sans appels d'outils ecrit ce
// qu'il a appris : un bloc <outil>, un <tool_call>, un objet JSON, « outil({...}) », ou des lignes de
// commande. Tout se lit ; ce qui ne ressemble a rien de cela reste une phrase.

#include "NKTexture/NkTexOutils.h"

#include "NKConverse/NkConverseJson.h"
#include "NKCore/Text/NkSnprintf.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool Lettre(char c) {
				return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
			}
			bool Debute(const char *p, const char *mot) {
				while (*mot)
					if (*p++ != *mot++)
						return false;
				return true;
			}
			const char *Cherche(const char *p, const char *mot) {
				for (; *p; ++p)
					if (Debute(p, mot))
						return p;
				return nullptr;
			}
			/// La fin d'un objet ou d'un tableau qui commence en `p` (apres sa derniere accolade) ; nullptr : il ne se ferme pas.
			const char *Fermeture(const char *p) {
				int32 n = 0;
				char chaine = 0;
				for (; *p; ++p) {
					if (chaine) {
						if (*p == '\\' && p[1])
							++p;
						else if (*p == chaine)
							chaine = 0;
					} else if (*p == '"')
						chaine = '"';
					else if (*p == '{' || *p == '[')
						++n;
					else if ((*p == '}' || *p == ']') && --n == 0)
						return p + 1;
				}
				return nullptr;
			}
			NkString Entre(const char *a, const char *b) {
				NkString s(a, (usize)(b - a));
				s.Trim();
				return s;
			}
			void Pousser(NkVector<NkTexAppel> &out, const NkString &nom, const NkString &arguments) {
				NkTexAppel a;
				char id[24];
				NkSnprintf(id, sizeof(id), "texte_%u", (unsigned)out.Size() + 1u);
				a.id = NkString(id);
				a.nom = nom;
				a.arguments = arguments.Empty() ? NkString("{}") : arguments;
				out.PushBack(a);
			}
			/// Un objet JSON est-il un appel ? `sur` : le modele l'a annonce (une balise), un nom inconnu sera donc refuse en le disant.
			bool AppelDuJson(const converse::NkJsonDoc &j, int32 i, bool sur, NkVector<NkTexAppel> &out) {
				if (j.EstTableau(i)) {
					bool un = false;
					for (uint32 k = 0; k < j.Taille(i); ++k)
						un = AppelDuJson(j, j.Element(i, k), sur, out) || un;
					return un;
				}
				if (!j.EstObjet(i))
					return false;
				static const char *const kNoms[] = {"name", "nom", "outil", "tool", "tool_name", "function", "fonction", "action"};
				static const char *const kArgs[] = {"arguments", "parameters", "parametres", "paramètres", "args", "input", "entree"};
				int32 args = -1;
				NkString nom, cle;
				for (const char *k : kNoms) {
					const int32 m = j.Membre(i, k);
					if (m < 0)
						continue;
					if (j.EstObjet(m)) // {"function":{"name":..,"arguments":..}}
						return AppelDuJson(j, m, sur, out);
					if (!j.EstTexte(m))
						continue;
					nom = j.Texte(m);
					cle = NkString(k);
					break;
				}
				for (const char *k : kArgs)
					if (args < 0)
						args = j.Membre(i, k);
				const NkTexOutil *o = NkTexTrouveOutil(nom.CStr());
				if (!nom.Empty() && (o || args >= 0 || sur)) {
					if (args >= 0) {
						Pousser(out, nom, j.EstTexte(args) ? j.Texte(args) : j.Ecrire(args));
						return true;
					}
					NkString plats("{"); // les arguments a plat, a cote du nom
					for (uint32 k = 0; k < j.Taille(i); ++k) {
						if (NkString(j.Cle(i, k)) == cle)
							continue;
						plats.Append(plats.Length() > 1 ? "," : "");
						converse::NkJsonChaine(j.Cle(i, k), plats);
						plats.Append(":");
						plats.Append(j.Ecrire(j.Element(i, k)));
					}
					plats.Append("}");
					Pousser(out, nom, plats);
					return true;
				}
				if (j.Taille(i) >= 1) { // {"regler":{"noeud":...}}
					bool un = false;
					for (uint32 k = 0; k < j.Taille(i); ++k)
						if (const NkTexOutil *q = NkTexTrouveOutil(j.Cle(i, k)); q && j.EstObjet(j.Element(i, k))) {
							Pousser(out, NkString(q->nom), j.Ecrire(j.Element(i, k)));
							un = true;
						}
					return un;
				}
				return false;
			}
			bool AppelDuTexte(const NkString &t, bool sur, NkVector<NkTexAppel> &out) {
				converse::NkJsonDoc j;
				if (!j.Lire(t) && !j.Lire(NkTexReparerJson(t.CStr())))
					return false;
				return AppelDuJson(j, j.Racine(), sur, out);
			}
			/// « regler(noeud="briques", joint=0.05) » -> {"noeud":"briques","joint":0.05}
			NkString ArgumentsCites(const NkString &t) {
				NkString o("{");
				const char *p = t.CStr();
				while (*p) {
					while (*p && !Lettre(*p))
						++p;
					const char *a = p;
					while (Lettre(*p))
						++p;
					const NkString cle(a, (usize)(p - a));
					while (*p == ' ')
						++p;
					if (cle.Empty() || (*p != '=' && *p != ':'))
						break;
					++p;
					while (*p == ' ')
						++p;
					NkString v;
					const bool objet = *p == '{' || *p == '[';
					const char q = *p == '"' || *p == '\'' ? *p : 0;
					if (objet) {
						const char *f = Fermeture(p);
						f = f ? f : t.CStr() + t.Length();
						v = NkTexReparerJson(Entre(p, f).CStr());
						p = f;
					} else {
						p += q ? 1 : 0;
						const char *d = p;
						while (*p && (q ? *p != q : *p != ','))
							++p;
						v = Entre(d, p);
						p += q && *p ? 1 : 0;
					}
					o.Append(o.Length() > 1 ? "," : "");
					converse::NkJsonChaine(cle, o);
					o.Append(":");
					float32 x;
					if (objet || (!q && NkTexLireNombre(v.CStr(), x)))
						o.Append(v);
					else
						converse::NkJsonChaine(v, o);
				}
				o.Append("}");
				return o;
			}
			/// Une ligne de commande, et non une phrase : un verbe des commandes, puis un reglage ou un fil.
			bool Commande(const NkString &l) {
				NkString mot;
				usize i = 0;
				while (i < l.Length() && l[i] >= 'a' && l[i] <= 'z')
					mot.Append(l[i++]);
				if (mot.Empty() || i >= l.Length() || l[i] != ' ' || !NkTexVerbe(mot.CStr()))
					return false;
				if (l.Find("->", 0) != NkString::npos)
					return true;
				for (usize k = 1; k + 1 < l.Length(); ++k) // « cle=valeur », sans espace autour
					if (l[k] == '=' && Lettre(l[k - 1]) && l[k + 1] != ' ')
						return true;
				return false;
			}
		} // namespace

		NkString NkTexReparerJson(const char *t) {
			NkString o, pile; // les accolades ouvertes
			const char *p = t ? t : "";
			auto Retirer = [&]() { // la virgule de trop
				while (!o.Empty() && (o[o.Length() - 1] == ' ' || o[o.Length() - 1] == '\n' || o[o.Length() - 1] == '\r' || o[o.Length() - 1] == '\t'))
					o.PopBack();
				if (!o.Empty() && o[o.Length() - 1] == ',')
					o.PopBack();
			};
			while (*p) {
				if (*p == '"' || *p == '\'') {
					const char q = *p++;
					o.Append('"');
					for (; *p; ++p) {
						if (*p == '\\' && p[1]) {
							if (p[1] == '\'') // \' n'existe pas en JSON
								o.Append('\'');
							else {
								o.Append('\\');
								o.Append(p[1]);
							}
							++p;
							continue;
						}
						if (*p == q) {
							// une apostrophe DANS un mot (« l'usure ») ne ferme pas la chaine
							if (q == '\'' && Lettre(p[1]) && p > t && Lettre(p[-1])) {
								o.Append('\'');
								continue;
							}
							break;
						}
						if (*p == '"')
							o.Append("\\\"");
						else if (*p == '\n')
							o.Append("\\n");
						else if (*p != '\r')
							o.Append(*p == '\t' ? ' ' : *p);
					}
					if (*p)
						++p;
					o.Append('"');
					continue;
				}
				if (*p == '/' && p[1] == '/') { // un commentaire
					while (*p && *p != '\n')
						++p;
					continue;
				}
				if (*p == '{' || *p == '[') {
					pile.Append(*p == '{' ? '}' : ']');
					o.Append(*p++);
					continue;
				}
				if (*p == '}' || *p == ']') {
					if (pile.Empty()) // une de trop : ce qui suit n'est plus l'objet
						break;
					Retirer();
					o.Append(pile[pile.Length() - 1]);
					pile.PopBack();
					++p;
					if (pile.Empty())
						break;
					continue;
				}
				if (((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || *p == '_')) {
					NkString mot;
					while (Lettre(*p))
						mot.Append(*p++);
					const char *q = p;
					while (*q == ' ')
						++q;
					if (*q == ':') // une cle sans guillemets
						converse::NkJsonChaine(mot, o);
					else if (mot == NkString("True") || mot == NkString("False") || mot == NkString("None"))
						o.Append(mot[0] == 'T' ? "true" : mot[0] == 'F' ? "false" : "null");
					else if (mot == NkString("true") || mot == NkString("false") || mot == NkString("null") || (!o.Empty() && o[o.Length() - 1] >= '0' && o[o.Length() - 1] <= '9'))
						o.Append(mot); // « 1e-3 » reste un nombre
					else
						converse::NkJsonChaine(mot, o);
					continue;
				}
				o.Append(*p++);
			}
			while (!pile.Empty()) {
				Retirer();
				o.Append(pile[pile.Length() - 1]);
				pile.PopBack();
			}
			return o;
		}

		void NkTexAppelsDuTexte(const char *texte, NkVector<NkTexAppel> &out, NkString &prose) {
			out.Clear();
			prose = NkString();
			NkString commandes;
			auto Deposer = [&]() { // des lignes de commande : un seul appel, a leur place
				if (commandes.Empty())
					return;
				NkString a("{\"commandes\":");
				converse::NkJsonChaine(commandes, a);
				a.Append("}");
				Pousser(out, NkString("executer"), a);
				commandes = NkString();
			};
			const char *p = texte ? texte : "";
			bool ligne = true; // au debut d'une ligne
			while (*p) {
				if (Debute(p, "<outil") || Debute(p, "<tool_call>") || Debute(p, "<function=")) {
					const bool outil = p[1] == 'o', fonction = p[1] == 'f';
					const char *corps = p;
					while (*corps && *corps != '>')
						++corps;
					NkString nom;
					if (outil)
						for (const char *q = p; q < corps; ++q) // nom="x", name='x'
							if (*q == '"' || *q == '\'') {
								const char *d = ++q;
								while (q < corps && *q != '"' && *q != '\'')
									++q;
								nom = Entre(d, q);
								break;
							}
					if (fonction)
						nom = Entre(p + 10, corps);
					corps += *corps ? 1 : 0;
					const char *const fermes[] = {outil ? "</outil>" : fonction ? "</function>" : "</tool_call>", outil ? "<outil" : fonction ? "<function=" : "<tool_call>"};
					const char *fin = Cherche(corps, fermes[0]), *suivant = Cherche(corps, fermes[1]);
					const bool ferme = fin && (!suivant || fin < suivant);
					const char *apres = ferme ? fin + NkString(fermes[0]).Length() : suivant ? suivant : corps + NkString(corps).Length();
					const NkString dedans = Entre(corps, ferme ? fin : apres);
					Deposer();
					if (!nom.Empty())
						Pousser(out, nom, dedans);
					else if (!AppelDuTexte(dedans, true, out)) // illisible : il sera refuse en le disant, jamais avale
						Pousser(out, NkString("(illisible)"), dedans);
					p = apres;
					continue;
				}
				if (Debute(p, "```")) {
					const char *d = p + 3;
					while (Lettre(*d)) // le langage annonce
						++d;
					const char *fin = Cherche(d, "```");
					const char *apres = fin ? fin + 3 : d + NkString(d).Length();
					const NkString dedans = Entre(d, fin ? fin : apres);
					bool pris = false;
					if (!dedans.Empty() && (dedans[0] == '{' || dedans[0] == '[')) {
						Deposer();
						pris = AppelDuTexte(dedans, false, out);
					}
					for (const char *q = dedans.CStr(); *q && !pris;) { // un bloc de commandes, en entier ou pas du tout
						const char *l = q;
						while (*q && *q != '\n')
							++q;
						const NkString une = Entre(l, q);
						q += *q ? 1 : 0;
						if (!une.Empty() && une[0] != '#' && !Commande(une))
							break;
						if (!*q) {
							commandes.Append(dedans);
							commandes.Append("\n");
							pris = true;
						}
					}
					if (!pris)
						prose.Append(NkString(p, (usize)(apres - p)));
					p = apres;
					continue;
				}
				if (ligne && (*p == '{' || *p == '[')) {
					const char *fin = Fermeture(p);
					const NkString dedans = Entre(p, fin ? fin : p + NkString(p).Length());
					if (dedans.Find("\"", 0) != NkString::npos) {
						const usize avant = out.Size();
						Deposer();
						if (AppelDuTexte(dedans, false, out) && out.Size() > avant) {
							p = fin ? fin : p + NkString(p).Length();
							continue;
						}
					}
				}
				if (ligne && Lettre(*p)) {
					const char *q = p;
					while (Lettre(*q))
						++q;
					const NkString mot(p, (usize)(q - p));
					const char *r = q;
					while (*r == ' ' || *r == ':')
						++r;
					const NkTexOutil *o = NkTexTrouveOutil(mot.CStr());
					if (o && mot == NkString(o->nom) && (*r == '{' || *q == '(')) { // « regler {..} », « regler({..}) », « regler(a=1) »
						const char *d = *q == '(' ? q + 1 : r;
						while (*d == ' ')
							++d;
						const char *fin = nullptr;
						NkString args;
						if (*d == '{') {
							fin = Fermeture(d);
							fin = fin ? fin : d + NkString(d).Length();
							args = Entre(d, fin);
							while (*fin == ' ' || *fin == ')')
								++fin;
						} else {
							fin = d;
							char cite = 0;
							while (*fin && (cite || *fin != ')')) {
								cite = cite ? (*fin == cite ? 0 : cite) : *fin == '"' ? '"' : 0;
								++fin;
							}
							args = ArgumentsCites(Entre(d, fin));
							fin += *fin ? 1 : 0;
						}
						Deposer();
						Pousser(out, mot, args);
						p = fin;
						continue;
					}
					const char *f = p;
					while (*f && *f != '\n')
						++f;
					const NkString l = Entre(p, f);
					if (Commande(l)) {
						commandes.Append(l);
						commandes.Append("\n");
						p = f;
						continue;
					}
				}
				ligne = *p == '\n' || (ligne && (*p == ' ' || *p == '\t' || *p == '-' || *p == '*' || *p == '`'));
				prose.Append(*p++);
			}
			Deposer();
			prose.Trim();
		}

	} // namespace textures
} // namespace nkentseu
