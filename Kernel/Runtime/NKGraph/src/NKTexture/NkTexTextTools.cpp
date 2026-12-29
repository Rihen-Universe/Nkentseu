// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexTextTools.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES APPELS ECRITS DANS LE TEXTE (voir NkTexTools.h). Un modele local sans appels d'outils ecrit ce
// qu'il a appris : un bloc <outil>, un <tool_call>, un objet JSON, « outil({...}) », ou des lignes de
// commande. Tout se lit ; ce qui ne ressemble a rien de cela reste une phrase.

#include "NKTexture/NkTexTools.h"

#include "NKConverse/NkConverseJson.h"
#include "NKCore/Text/NkSnprintf.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool Letter(char c) {
				return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
			}

			bool StartsWith(const char *p, const char *word) {
				while (*word)
					if (*p++ != *word++)
						return false;
				return true;
			}

			const char *Search(const char *p, const char *word) {
				for (; *p; ++p)
					if (StartsWith(p, word))
						return p;
				return nullptr;
			}

			/// La fin d'un objet ou d'un tableau qui commence en `p` (apres sa derniere accolade) ; nullptr : il ne se
			/// ferme pas.
			const char *Closing(const char *p) {
				int32 n = 0;
				char chain = 0;
				for (; *p; ++p) {
					if (chain) {
						if (*p == '\\' && p[1])
							++p;
						else if (*p == chain)
							chain = 0;
					} else if (*p == '"')
						chain = '"';
					else if (*p == '{' || *p == '[')
						++n;
					else if ((*p == '}' || *p == ']') && --n == 0)
						return p + 1;
				}
				return nullptr;
			}

			NkString Between(const char *a, const char *b) {
				NkString s(a, (usize)(b - a));
				s.Trim();
				return s;
			}

			void PushCall(NkVector<NkTexCall> &out, const NkString &name, const NkString &arguments) {
				NkTexCall a;
				char id[24];
				NkSnprintf(id, sizeof(id), "texte_%u", (unsigned)out.Size() + 1u);
				a.id = NkString(id);
				a.name = name;
				a.arguments = arguments.Empty() ? NkString("{}") : arguments;
				out.PushBack(a);
			}

			/// Un objet JSON est-il un appel ? `on` : le modele l'a annonce (une balise), un nom inconnu sera donc
			/// refuse en le disant.
			bool CallOfJson(const converse::NkJsonDoc &j, int32 i, bool on, NkVector<NkTexCall> &out) {
				if (j.IsArray(i)) {
					bool one = false;
					for (uint32 k = 0; k < j.Size(i); ++k)
						one = CallOfJson(j, j.Element(i, k), on, out) || one;
					return one;
				}
				if (!j.IsObject(i))
					return false;
				static const char *const kNames[] = {"name",	  "nom",	  "outil",	  "tool",
													 "tool_name", "function", "fonction", "action"};
				static const char *const kArgs[] = {"arguments", "parameters", "parametres", "paramètres",
													"args",		 "input",	   "entree"};
				int32 args = -1;
				NkString name, key;
				for (const char *k : kNames) {
					const int32 m = j.Member(i, k);
					if (m < 0)
						continue;
					if (j.IsObject(m)) // {"function":{"name":..,"arguments":..}}
						return CallOfJson(j, m, on, out);
					if (!j.IsString(m))
						continue;
					name = j.Text(m);
					key = NkString(k);
					break;
				}
				for (const char *k : kArgs)
					if (args < 0)
						args = j.Member(i, k);
				const NkTexTool *o = NkTexFindTool(name.CStr());
				if (!name.Empty() && (o || args >= 0 || on)) {
					if (args >= 0) {
						PushCall(out, name, j.IsString(args) ? j.Text(args) : j.Write(args));
						return true;
					}
					NkString flat("{"); // les arguments a plat, a cote du nom
					for (uint32 k = 0; k < j.Size(i); ++k) {
						if (NkString(j.Key(i, k)) == key)
							continue;
						flat.Append(flat.Length() > 1 ? "," : "");
						converse::NkJsonString(j.Key(i, k), flat);
						flat.Append(":");
						flat.Append(j.Write(j.Element(i, k)));
					}
					flat.Append("}");
					PushCall(out, name, flat);
					return true;
				}
				if (j.Size(i) >= 1) { // {"regler":{"noeud":...}}
					bool one = false;
					for (uint32 k = 0; k < j.Size(i); ++k)
						if (const NkTexTool *q = NkTexFindTool(j.Key(i, k)); q && j.IsObject(j.Element(i, k))) {
							PushCall(out, NkString(q->name), j.Write(j.Element(i, k)));
							one = true;
						}
					return one;
				}
				return false;
			}

			bool CallOfText(const NkString &t, bool on, NkVector<NkTexCall> &out) {
				converse::NkJsonDoc j;
				if (!j.Read(t) && !j.Read(NkTexRepairJson(t.CStr())))
					return false;
				return CallOfJson(j, j.Root(), on, out);
			}

			/// « regler(noeud="briques", joint=0.05) » -> {"noeud":"briques","joint":0.05}
			NkString ArgumentsCited(const NkString &t) {
				NkString o("{");
				const char *p = t.CStr();
				while (*p) {
					while (*p && !Letter(*p))
						++p;
					const char *a = p;
					while (Letter(*p))
						++p;
					const NkString key(a, (usize)(p - a));
					while (*p == ' ')
						++p;
					if (key.Empty() || (*p != '=' && *p != ':'))
						break;
					++p;
					while (*p == ' ')
						++p;
					NkString v;
					const bool object = *p == '{' || *p == '[';
					const char q = *p == '"' || *p == '\'' ? *p : 0;
					if (object) {
						const char *f = Closing(p);
						f = f ? f : t.CStr() + t.Length();
						v = NkTexRepairJson(Between(p, f).CStr());
						p = f;
					} else {
						p += q ? 1 : 0;
						const char *d = p;
						while (*p && (q ? *p != q : *p != ','))
							++p;
						v = Between(d, p);
						p += q && *p ? 1 : 0;
					}
					o.Append(o.Length() > 1 ? "," : "");
					converse::NkJsonString(key, o);
					o.Append(":");
					float32 x;
					if (object || (!q && NkTexReadNumber(v.CStr(), x)))
						o.Append(v);
					else
						converse::NkJsonString(v, o);
				}
				o.Append("}");
				return o;
			}

			/// Une ligne de commande, et non une phrase : un verbe des commandes, puis un reglage ou un fil.
			bool Command(const NkString &l) {
				NkString word;
				usize i = 0;
				while (i < l.Length() && l[i] >= 'a' && l[i] <= 'z')
					word.Append(l[i++]);
				if (word.Empty() || i >= l.Length() || l[i] != ' ' || !NkTexVerb(word.CStr()))
					return false;
				if (l.Find("->", 0) != NkString::npos)
					return true;
				for (usize k = 1; k + 1 < l.Length(); ++k) // « cle=valeur », sans espace autour
					if (l[k] == '=' && Letter(l[k - 1]) && l[k + 1] != ' ')
						return true;
				return false;
			}
		} // namespace

		NkString NkTexRepairJson(const char *t) {
			NkString o, stack; // les accolades ouvertes
			const char *p = t ? t : "";
			auto Remove = [&]() { // la virgule de trop
				while (!o.Empty() && (o[o.Length() - 1] == ' ' || o[o.Length() - 1] == '\n' ||
									  o[o.Length() - 1] == '\r' || o[o.Length() - 1] == '\t'))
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
							if (q == '\'' && Letter(p[1]) && p > t && Letter(p[-1])) {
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
					stack.Append(*p == '{' ? '}' : ']');
					o.Append(*p++);
					continue;
				}
				if (*p == '}' || *p == ']') {
					if (stack.Empty()) // une de trop : ce qui suit n'est plus l'objet
						break;
					Remove();
					o.Append(stack[stack.Length() - 1]);
					stack.PopBack();
					++p;
					if (stack.Empty())
						break;
					continue;
				}
				if (((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') || *p == '_')) {
					NkString word;
					while (Letter(*p))
						word.Append(*p++);
					const char *q = p;
					while (*q == ' ')
						++q;
					if (*q == ':') // une cle sans guillemets
						converse::NkJsonString(word, o);
					else if (word == NkString("True") || word == NkString("False") || word == NkString("None"))
						o.Append(word[0] == 'T' ? "true" : word[0] == 'F' ? "false" : "null");
					else if (word == NkString("true") || word == NkString("false") || word == NkString("null") ||
							 (!o.Empty() && o[o.Length() - 1] >= '0' && o[o.Length() - 1] <= '9'))
						o.Append(word); // « 1e-3 » reste un nombre
					else
						converse::NkJsonString(word, o);
					continue;
				}
				o.Append(*p++);
			}
			while (!stack.Empty()) {
				Remove();
				o.Append(stack[stack.Length() - 1]);
				stack.PopBack();
			}
			return o;
		}

		void NkTexCallsOfText(const char *text, NkVector<NkTexCall> &out, NkString &prose) {
			out.Clear();
			prose = NkString();
			NkString commands;
			auto Drop = [&]() { // des lignes de commande : un seul appel, a leur place
				if (commands.Empty())
					return;
				NkString a("{\"commandes\":");
				converse::NkJsonString(commands, a);
				a.Append("}");
				PushCall(out, NkString("executer"), a);
				commands = NkString();
			};
			const char *p = text ? text : "";
			bool line = true; // au debut d'une ligne
			while (*p) {
				if (StartsWith(p, "<outil") || StartsWith(p, "<tool_call>") || StartsWith(p, "<function=")) {
					const bool tool = p[1] == 'o', function = p[1] == 'f';
					const char *body = p;
					while (*body && *body != '>')
						++body;
					NkString name;
					if (tool)
						for (const char *q = p; q < body; ++q) // nom="x", name='x'
							if (*q == '"' || *q == '\'') {
								const char *d = ++q;
								while (q < body && *q != '"' && *q != '\'')
									++q;
								name = Between(d, q);
								break;
							}
					if (function)
						name = Between(p + 10, body);
					body += *body ? 1 : 0;
					const char *const closedCount[] = {tool		  ? "</outil>"
													   : function ? "</function>"
																  : "</tool_call>",
													   tool		  ? "<outil"
													   : function ? "<function="
																  : "<tool_call>"};
					const char *end = Search(body, closedCount[0]), *next = Search(body, closedCount[1]);
					const bool closed = end && (!next || end < next);
					const char *after = closed ? end + NkString(closedCount[0]).Length()
										: next ? next
											   : body + NkString(body).Length();
					const NkString inside = Between(body, closed ? end : after);
					Drop();
					if (!name.Empty())
						PushCall(out, name, inside);
					else if (!CallOfText(inside, true, out)) // illisible : il sera refuse en le disant, jamais avale
						PushCall(out, NkString("(illisible)"), inside);
					p = after;
					continue;
				}
				if (StartsWith(p, "```")) {
					const char *d = p + 3;
					while (Letter(*d)) // le langage annonce
						++d;
					const char *end = Search(d, "```");
					const char *after = end ? end + 3 : d + NkString(d).Length();
					const NkString inside = Between(d, end ? end : after);
					bool taken = false;
					if (!inside.Empty() && (inside[0] == '{' || inside[0] == '[')) {
						Drop();
						taken = CallOfText(inside, false, out);
					}
					for (const char *q = inside.CStr();
						 *q && !taken;) { // un bloc de commandes, en entier ou pas du tout
						const char *l = q;
						while (*q && *q != '\n')
							++q;
						const NkString one = Between(l, q);
						q += *q ? 1 : 0;
						if (!one.Empty() && one[0] != '#' && !Command(one))
							break;
						if (!*q) {
							commands.Append(inside);
							commands.Append("\n");
							taken = true;
						}
					}
					if (!taken)
						prose.Append(NkString(p, (usize)(after - p)));
					p = after;
					continue;
				}
				if (line && (*p == '{' || *p == '[')) {
					const char *end = Closing(p);
					const NkString inside = Between(p, end ? end : p + NkString(p).Length());
					if (inside.Find("\"", 0) != NkString::npos) {
						const usize before = out.Size();
						Drop();
						if (CallOfText(inside, false, out) && out.Size() > before) {
							p = end ? end : p + NkString(p).Length();
							continue;
						}
					}
				}
				if (line && Letter(*p)) {
					const char *q = p;
					while (Letter(*q))
						++q;
					const NkString word(p, (usize)(q - p));
					const char *r = q;
					while (*r == ' ' || *r == ':')
						++r;
					const NkTexTool *o = NkTexFindTool(word.CStr());
					if (o && word == NkString(o->name) &&
						(*r == '{' || *q == '(')) { // « regler {..} », « regler({..}) », « regler(a=1) »
						const char *d = *q == '(' ? q + 1 : r;
						while (*d == ' ')
							++d;
						const char *end = nullptr;
						NkString args;
						if (*d == '{') {
							end = Closing(d);
							end = end ? end : d + NkString(d).Length();
							args = Between(d, end);
							while (*end == ' ' || *end == ')')
								++end;
						} else {
							end = d;
							char cited = 0;
							while (*end && (cited || *end != ')')) {
								cited = cited ? (*end == cited ? 0 : cited) : *end == '"' ? '"' : 0;
								++end;
							}
							args = ArgumentsCited(Between(d, end));
							end += *end ? 1 : 0;
						}
						Drop();
						PushCall(out, word, args);
						p = end;
						continue;
					}
					const char *f = p;
					while (*f && *f != '\n')
						++f;
					const NkString l = Between(p, f);
					if (Command(l)) {
						commands.Append(l);
						commands.Append("\n");
						p = f;
						continue;
					}
				}
				line = *p == '\n' || (line && (*p == ' ' || *p == '\t' || *p == '-' || *p == '*' || *p == '`'));
				prose.Append(*p++);
			}
			Drop();
			prose.Trim();
		}

	} // namespace textures
} // namespace nkentseu
