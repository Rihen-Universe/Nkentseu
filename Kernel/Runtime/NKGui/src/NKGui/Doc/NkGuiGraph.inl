/**
 * @file NkGuiGraph.inl
 * @brief La compilation d'un graphe nodal vers le script.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-graphe-images.md
 * @ingroup NKGui
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

namespace nkentseu {
	namespace nkgui {

		namespace detail {

			inline bool NkGGSpace(char c) noexcept {
				return c == ' ' || c == '\t' || c == '\r' || c == '\n';
			}

			inline bool NkGGWordEqual(const NkString &a, const char *b) noexcept {
				uint32 i = 0;
				for (; i < (uint32)a.Size(); ++i)
					if (b[i] == '\0' || a.CStr()[i] != b[i])
						return false;
				return b[i] == '\0';
			}

			/// Un nœud lu : son nom, son type, et ses broches écrites.
			struct NkGGPin {
					NkString name;
					NkString value; ///< telle qu'écrite : `"nom"`, `12`, `n2.value`
			};

			struct NkGGNode {
					NkString name;
					NkString type;
					NkVector<NkGGPin> pins;
					/// ⚠️ MARQUE D'EXPANSION EN COURS, et elle existe pour les
					///    cycles : un nœud pur qui se lit lui-même bouclerait
					///    indéfiniment. §6.2 nomme ce refus (« cycle de nœuds
					///    purs »).
					bool inProgress = false;
			};

			/// Un fil : `de.broche -> vers.broche`.
			struct NkGGWire {
					NkString ofNode, ofPin, toNode, toPin;
			};

			struct NkGGGraph {
					NkVector<NkGGNode> nodes;
					NkVector<NkGGWire> children;

					NkGGNode *Find(const NkString &n) noexcept {
						for (uint32 i = 0; i < (uint32)nodes.Size(); ++i)
							if (nodes[i].name.Compare(n) == 0)
								return &nodes[i];
						return nullptr;
					}

					/// La valeur écrite d'une broche d'entrée, ou vide.
					const NkString *Pin(const NkGGNode &n, const char *name) const noexcept {
						for (uint32 i = 0; i < (uint32)n.pins.Size(); ++i)
							if (NkGGWordEqual(n.pins[i].name, name))
								return &n.pins[i].value;
						return nullptr;
					}

					/// Le nœud branché SUR cette entrée de données, s'il y en a un.
					const NkGGWire *WireTo(const NkString &node, const char *pin) const noexcept {
						for (uint32 i = 0; i < (uint32)children.Size(); ++i)
							if (children[i].toNode.Compare(node) == 0 && NkGGWordEqual(children[i].toPin, pin))
								return &children[i];
						return nullptr;
					}

					/// La suite d'exécution partant de cette sortie.
					const NkGGWire *WireFrom(const NkString &node, const char *pin) const noexcept {
						for (uint32 i = 0; i < (uint32)children.Size(); ++i)
							if (children[i].ofNode.Compare(node) == 0 && NkGGWordEqual(children[i].ofPin, pin))
								return &children[i];
						return nullptr;
					}
			};

			/// Le lecteur de la tranche : `behavior "nom" (Evt)? graph { … }`.
			class NkGGReader {
				public:
					NkGGReader(NkStringView s) noexcept : mS(s), mI(0) {
					}

					void SkipSpaces() noexcept {
						while (mI < mS.Size() && NkGGSpace(mS.Data()[mI]))
							++mI;
					}

					bool Word(const char *m) noexcept {
						SkipSpaces();
						uint32 k = 0;
						while (m[k] && mI + k < mS.Size() && mS.Data()[mI + k] == m[k])
							++k;
						if (m[k] != '\0')
							return false;
						// Un mot ne doit pas se confondre avec le début d'un autre.
						if (mI + k < mS.Size()) {
							const char c = mS.Data()[mI + k];
							if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_')
								return false;
						}
						mI += k;
						return true;
					}

					bool Car(char c) noexcept {
						SkipSpaces();
						if (mI < mS.Size() && mS.Data()[mI] == c) {
							++mI;
							return true;
						}
						return false;
					}

					char Look() noexcept {
						SkipSpaces();
						return mI < mS.Size() ? mS.Data()[mI] : '\0';
					}

					/// Un identifiant nu.
					bool Identifier(NkString &out) noexcept {
						SkipSpaces();
						out = NkString();
						while (mI < mS.Size()) {
							const char c = mS.Data()[mI];
							const bool ok = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
											(c >= '0' && c <= '9') || c == '_' || c == '.';
							if (!ok)
								break;
							const char d[2] = {c, '\0'};
							out += d;
							++mI;
						}
						return out.Size() > 0u;
					}

					/// Une chaîne entre guillemets, GUILLEMETS COMPRIS : c'est ce que
					/// le script attend, et les retirer ici obligerait à les remettre.
					/// @param out Reçoit le résultat.
					bool String(NkString &out) noexcept {
						SkipSpaces();
						if (mI >= mS.Size() || mS.Data()[mI] != '"')
							return false;
						out = NkString("\"");
						++mI;
						while (mI < mS.Size() && mS.Data()[mI] != '"') {
							const char d[2] = {mS.Data()[mI], '\0'};
							out += d;
							++mI;
						}
						if (mI < mS.Size())
							++mI;
						out += "\"";
						return true;
					}

					/// La valeur d'une broche : chaîne, nombre, identifiant ou
					/// référence `n2.value`. Rendue TELLE QU'ÉCRITE.
					bool Value(NkString &out) noexcept {
						SkipSpaces();
						if (Look() == '"')
							return String(out);
						out = NkString();
						while (mI < mS.Size()) {
							const char c = mS.Data()[mI];
							if (c == ',' || c == '}' || NkGGSpace(c))
								break;
							const char d[2] = {c, '\0'};
							out += d;
							++mI;
						}
						return out.Size() > 0u;
					}

					bool Finished() noexcept {
						SkipSpaces();
						return mI >= mS.Size();
					}

				private:
					NkStringView mS;
					usize mI;
			};

			/// `n2.value` coupé en `n2` et `value`.
			///
			/// ⚠️ AU PREMIER POINT, ET NON AU DERNIER. Un nom de nœud est un
			///    identifiant simple (`n1`, `n2`) ; la broche est ce qui suit.
			///    C'est l'inverse du résolveur de chemins du script, qui coupe au
			///    DERNIER point parce qu'un chemin de modèle en contient
			///    plusieurs. Deux règles opposées pour deux grammaires : et les
			///    confondre ferait chercher un nœud nommé `n2.value`.
			/// @param ref Référence à couper.
			/// @param node Noeud traité.
			/// @param pin Nom de la broche.
			inline bool NkGGCut(const NkString &ref, NkString &node, NkString &pin) noexcept {
				const char *p = ref.CStr();
				uint32 i = 0;
				while (p[i] && p[i] != '.')
					++i;
				if (!p[i])
					return false;
				node = NkString();
				for (uint32 k = 0; k < i; ++k) {
					const char d[2] = {p[k], '\0'};
					node += d;
				}
				pin = NkString();
				for (uint32 k = i + 1u; p[k]; ++k) {
					const char d[2] = {p[k], '\0'};
					pin += d;
				}
				return node.Size() > 0u && pin.Size() > 0u;
			}

			/// La liste FERMÉE des nœuds purs que ce compilateur sait traduire.
			///
			/// ⚠️ ELLE EST FERMÉE, ET C'EST LE POINT. Traduire « ce qui ressemble
			///    à » produirait un script que personne n'a écrit. Un type absent
			///    d'ici fait refuser le graphe ENTIER, avec son nom.
			inline bool NkGGIsPure(const NkString &t) noexcept {
				static const char *kPure[] = {"Literal",	 "GetWidgetValue",
											  "GetVariable", "IsEmpty",
											  "Length",		 "Contains",
											  "Matches",	 "Not",
											  "And",		 "Or",
											  "Compare",	 "Add",
											  "Subtract",	 "Multiply",
											  "Divide"};
				for (uint32 i = 0; i < (uint32)(sizeof(kPure) / sizeof(char *)); ++i)
					if (NkGGWordEqual(t, kPure[i]))
						return true;
				return false;
			}

			/// Compile une SORTIE DE DONNÉE en expression de script.
			///
			/// ⚠️ ELLE EST RÉCURSIVE, ET LE CYCLE EST REFUSÉ, PAS BORNÉ. Une
			///    profondeur maximale donnerait un graphe à moitié compilé : un
			///    défaut silencieux, exactement ce que §6.2 interdit.
			/// @param g Le graphe.
			/// @param node Noeud traité.
			/// @param pin Nom de la broche.
			/// @param out Reçoit le résultat.
			/// @param report Bilan, mis à jour.
			inline bool NkGGExpression(NkGGGraph &g, const NkString &node, const char *pin, NkString &out,
									   NkGuiGraphReport &report) noexcept;

			/// La valeur d'une ENTRÉE de données : le fil s'il existe, sinon la
			/// valeur écrite, sinon le défaut demandé.
			inline bool NkGGInput(NkGGGraph &g, const NkGGNode &n, const char *pin, const char *fallback, NkString &out,
								  NkGuiGraphReport &report) noexcept {
				const NkGGWire *f = g.WireTo(n.name, pin);
				if (f)
					return NkGGExpression(g, f->ofNode, f->ofPin.CStr(), out, report);
				const NkString *v = g.Pin(n, pin);
				if (v) {
					// 🔴 UNE VALEUR ÉCRITE `n3.result` EST UNE LIAISON, PAS DU TEXTE.
					//    C'est la graphie du §6.5 : `node n4 Branch { cond =
					//    n3.result }` : et la traiter littéralement produisait le
					//    script `if n3.result { … }`. L'évaluateur n'y trouvait aucun
					//    widget nommé `n3`, en faisait un JETON non vide, donc VRAI :
					//    la branche vraie était prise **par accident**.
					//
					//    Trouvé parce que le cycle de nœuds purs n'était pas détecté
					//    et en le cherchant, j'ai vu que mon témoin d'équivalence
					//    passait pour la mauvaise raison : le graphe et le script
					//    donnaient le même état par coïncidence. *Un vert obtenu pour
					//    une raison fausse est plus coûteux qu'un rouge.*
					NkString ref, pinRef;
					if (NkGGCut(*v, ref, pinRef) && g.Find(ref))
						return NkGGExpression(g, ref, pinRef.CStr(), out, report);
					out = *v;
					return true;
				}
				if (fallback) {
					out = NkString(fallback);
					return true;
				}
				NkString c("E-GRAPHE ");
				c += n.name;
				c += " (";
				c += n.type;
				c += ") : l'entree `";
				c += pin;
				c += "` n'est ni reliee ni ecrite";
				report.causes.PushBack(c);
				return false;
			}

			inline bool NkGGExpression(NkGGGraph &g, const NkString &node, const char *pin, NkString &out,
									   NkGuiGraphReport &report) noexcept {
				(void)pin;
				NkGGNode *n = g.Find(node);
				if (!n) {
					NkString c("E-GRAPHE : un fil part du noeud inconnu `");
					c += node;
					c += "`";
					report.causes.PushBack(c);
					return false;
				}
				if (!NkGGIsPure(n->type)) {
					NkString c("E-GRAPHE ");
					c += n->name;
					c += " (";
					c += n->type;
					c += ") : ce type n'a pas d'equivalent d'EXPRESSION dans le script";
					report.causes.PushBack(c);
					return false;
				}
				if (n->inProgress) {
					NkString c("E-GRAPHE ");
					c += n->name;
					c += " : cycle de noeuds purs";
					report.causes.PushBack(c);
					return false;
				}
				n->inProgress = true;
				bool ok = true;
				NkString a, b;

				if (NkGGWordEqual(n->type, "Literal")) {
					ok = NkGGInput(g, *n, "value", nullptr, out, report);
				} else if (NkGGWordEqual(n->type, "GetVariable")) {
					ok = NkGGInput(g, *n, "name", nullptr, out, report);
					// Le nom d'une variable s'ecrit nu dans le script : on retire
					// les guillemets s'il en porte.
					if (ok && out.Size() >= 2u && out.CStr()[0] == '"') {
						NkString bare;
						for (uint32 k = 1u; k + 1u < (uint32)out.Size(); ++k) {
							const char d[2] = {out.CStr()[k], '\0'};
							bare += d;
						}
						out = bare;
					}
				} else if (NkGGWordEqual(n->type, "GetWidgetValue")) {
					// `GetWidgetValue { target = "nom", field = text }` devient
					// `"nom".text` : la graphie EXACTE du script, guillemets
					// compris, parce qu'un identifiant peut contenir un point.
					ok = NkGGInput(g, *n, "target", nullptr, a, report) && NkGGInput(g, *n, "field", "value", b, report);
					if (ok) {
						out = a;
						out += ".";
						// `field` peut être écrit `text` ou `"text"`.
						if (b.Size() >= 2u && b.CStr()[0] == '"') {
							for (uint32 k = 1u; k + 1u < (uint32)b.Size(); ++k) {
								const char d[2] = {b.CStr()[k], '\0'};
								out += d;
							}
						} else {
							out += b;
						}
					}
				} else if (NkGGWordEqual(n->type, "IsEmpty") || NkGGWordEqual(n->type, "Length")) {
					ok = NkGGInput(g, *n, "value", nullptr, a, report);
					if (ok) {
						out = NkString(NkGGWordEqual(n->type, "IsEmpty") ? "empty(" : "length(");
						out += a;
						out += ")";
					}
				} else if (NkGGWordEqual(n->type, "Contains") || NkGGWordEqual(n->type, "Matches")) {
					ok = NkGGInput(g, *n, "a", nullptr, a, report) && NkGGInput(g, *n, "b", nullptr, b, report);
					if (ok) {
						out = NkString(NkGGWordEqual(n->type, "Contains") ? "contains(" : "matches(");
						out += a;
						out += ", ";
						out += b;
						out += ")";
					}
				} else if (NkGGWordEqual(n->type, "Not")) {
					ok = NkGGInput(g, *n, "a", nullptr, a, report);
					if (ok) {
						out = NkString("not (");
						out += a;
						out += ")";
					}
				} else if (NkGGWordEqual(n->type, "Compare")) {
					NkString op;
					ok = NkGGInput(g, *n, "a", nullptr, a, report) && NkGGInput(g, *n, "op", "\"==\"", op, report) &&
						 NkGGInput(g, *n, "b", nullptr, b, report);
					if (ok) {
						NkString bare;
						if (op.Size() >= 2u && op.CStr()[0] == '"') {
							for (uint32 k = 1u; k + 1u < (uint32)op.Size(); ++k) {
								const char d[2] = {op.CStr()[k], '\0'};
								bare += d;
							}
						} else {
							bare = op;
						}
						out = NkString("(");
						out += a;
						out += " ";
						out += bare;
						out += " ";
						out += b;
						out += ")";
					}
				} else {
					// And / Or / Add / Subtract / Multiply / Divide : deux entrées,
					// un opérateur, et rien d'autre.
					const char *sym = NkGGWordEqual(n->type, "And")		   ? "&&"
									  : NkGGWordEqual(n->type, "Or")	   ? "||"
									  : NkGGWordEqual(n->type, "Add")	   ? "+"
									  : NkGGWordEqual(n->type, "Subtract") ? "-"
									  : NkGGWordEqual(n->type, "Multiply") ? "*"
																		   : "/";
					ok = NkGGInput(g, *n, "a", nullptr, a, report) && NkGGInput(g, *n, "b", nullptr, b, report);
					if (ok) {
						out = NkString("(");
						out += a;
						out += " ";
						out += sym;
						out += " ";
						out += b;
						out += ")";
					}
				}
				n->inProgress = false;
				return ok;
			}

			/// Compile une CHAÎNE D'EXÉCUTION en instructions de script.
			inline bool NkGGString(NkGGGraph &g, const NkString &start, NkString &out, NkGuiGraphReport &report,
								   uint32 depth) noexcept {
				// ⚠️ UNE PROFONDEUR MAXIMALE ICI N'EST PAS UNE APPROXIMATION : un
				//    fil d'exécution qui REMONTE est une boucle hors des nœuds de
				//    boucle, et §6.6 la nomme comme non traduisible en script. La
				//    borne l'attrape ; le refus la nomme.
				if (depth > 256u) {
					report.causes.PushBack(NkString("E-GRAPHE : un fil d'execution remonte (boucle hors "
												 "des noeuds de boucle) — intraduisible en script"));
					return false;
				}
				NkString current = start;
				while (current.Size() > 0u) {
					NkGGNode *n = g.Find(current);
					if (!n) {
						NkString c("E-GRAPHE : un fil d'execution arrive au noeud inconnu `");
						c += current;
						c += "`";
						report.causes.PushBack(c);
						return false;
					}
					NkString a, b, v;
					const NkString type = n->type;

					if (NkGGWordEqual(type, "Comment") || NkGGWordEqual(type, "Reroute")) {
						// Sans effet à l'exécution (§6.3, « Organisation »).
					} else if (NkGGWordEqual(type, "Branch")) {
						if (!NkGGInput(g, *n, "cond", nullptr, a, report))
							return false;
						out += "if ";
						out += a;
						out += " {\n";
						const NkGGWire *trueValue = g.WireFrom(n->name, "true");
						if (trueValue && !NkGGString(g, trueValue->toNode, out, report, depth + 1u))
							return false;
						out += "} else {\n";
						const NkGGWire *falseValue = g.WireFrom(n->name, "false");
						if (falseValue && !NkGGString(g, falseValue->toNode, out, report, depth + 1u))
							return false;
						out += "}\n";
						// ⚠️ UN `Branch` NE CONTINUE PAS APRÈS LUI. Ses deux sorties
						//    SONT sa suite ; chercher un `exec` de plus produirait
						//    des instructions exécutées dans les deux branches.
						return true;
					} else if (NkGGWordEqual(type, "Sequence")) {
						// `then1…thenN`, dans l'ordre écrit.
						for (uint32 k = 1; k <= 9u; ++k) {
							char name[8] = {'t', 'h', 'e', 'n', (char)('0' + (char)k), '\0'};
							const NkGGWire *f = g.WireFrom(n->name, name);
							if (f && !NkGGString(g, f->toNode, out, report, depth + 1u))
								return false;
						}
						return true;
					} else if (NkGGWordEqual(type, "SetVariable")) {
						if (!NkGGInput(g, *n, "name", nullptr, a, report) || !NkGGInput(g, *n, "value", nullptr, b, report))
							return false;
						NkString bare;
						if (a.Size() >= 2u && a.CStr()[0] == '"') {
							for (uint32 k = 1u; k + 1u < (uint32)a.Size(); ++k) {
								const char d[2] = {a.CStr()[k], '\0'};
								bare += d;
							}
						} else {
							bare = a;
						}
						out += "set ";
						out += bare;
						out += " = ";
						out += b;
						out += "\n";
					} else if (NkGGWordEqual(type, "SetWidgetProperty")) {
						if (!NkGGInput(g, *n, "target", nullptr, a, report) ||
							!NkGGInput(g, *n, "prop", nullptr, b, report) || !NkGGInput(g, *n, "value", nullptr, v, report))
							return false;
						NkString prop;
						if (b.Size() >= 2u && b.CStr()[0] == '"') {
							for (uint32 k = 1u; k + 1u < (uint32)b.Size(); ++k) {
								const char d[2] = {b.CStr()[k], '\0'};
								prop += d;
							}
						} else {
							prop = b;
						}
						out += "set ";
						out += a;
						out += ".";
						out += prop;
						out += " = ";
						out += v;
						out += "\n";
					} else if (NkGGWordEqual(type, "Show") || NkGGWordEqual(type, "Hide") ||
							   NkGGWordEqual(type, "Toggle") || NkGGWordEqual(type, "Enable") ||
							   NkGGWordEqual(type, "Focus")) {
						if (!NkGGInput(g, *n, "target", nullptr, a, report))
							return false;
						out += NkGGWordEqual(type, "Show")	   ? "show "
							   : NkGGWordEqual(type, "Hide")   ? "hide "
							   : NkGGWordEqual(type, "Toggle") ? "toggle "
							   : NkGGWordEqual(type, "Enable") ? "enable "
															   : "focus ";
						out += a;
						out += "\n";
					} else if (NkGGWordEqual(type, "Disable")) {
						if (!NkGGInput(g, *n, "target", nullptr, a, report))
							return false;
						out += "disable ";
						out += a;
						if (NkGGInput(g, *n, "because", "\"\"", b, report) && b.Size() > 2u) {
							out += " because ";
							out += b;
						}
						out += "\n";
					} else if (NkGGWordEqual(type, "Toast") || NkGGWordEqual(type, "SetTheme")) {
						if (!NkGGInput(g, *n, NkGGWordEqual(type, "Toast") ? "text" : "name", nullptr, a, report))
							return false;
						out += NkGGWordEqual(type, "Toast") ? "toast " : "theme ";
						out += a;
						out += "\n";
					} else if (NkGGWordEqual(type, "OpenScreen")) {
						if (!NkGGInput(g, *n, "screen", nullptr, a, report))
							return false;
						out += "open ";
						out += a;
						if (NkGGInput(g, *n, "modal", "false", b, report) && NkGGWordEqual(b, "true"))
							out += " as modal";
						out += "\n";
					} else if (NkGGWordEqual(type, "CloseScreen")) {
						out += "close";
						if (NkGGInput(g, *n, "screen", "", a, report) && a.Size() > 0u) {
							out += " ";
							out += a;
						}
						out += "\n";
					} else if (NkGGWordEqual(type, "Back")) {
						out += "back\n";
					} else if (NkGGWordEqual(type, "CallCallback") || NkGGWordEqual(type, "Emit")) {
						if (!NkGGInput(g, *n, "name", nullptr, a, report))
							return false;
						out += NkGGWordEqual(type, "Emit") ? "emit " : "Callback ";
						out += a;
						out += "(";
						// ⚠️ LES ARGUMENTS SONT LES BROCHES ÉCRITES AUTRES QUE `name`,
						//    DANS L'ORDRE DU FICHIER. Le graphe ne porte pas la
						//    signature ; inventer un ordre ferait passer le mauvais
						//    argument à la bonne fonction.
						bool first = true;
						for (uint32 k = 0; k < (uint32)n->pins.Size(); ++k) {
							if (NkGGWordEqual(n->pins[k].name, "name"))
								continue;
							if (!first)
								out += ", ";
							out += n->pins[k].value;
							first = false;
						}
						out += ")\n";
					} else if (NkGGWordEqual(type, "Log")) {
						if (!NkGGInput(g, *n, "message", nullptr, a, report))
							return false;
						out += "toast ";
						out += a;
						out += "\n";
					} else {
						NkString c("E-GRAPHE ");
						c += n->name;
						c += " (";
						c += type;
						c += ") : ce type n'est pas compile vers le script";
						report.causes.PushBack(c);
						return false;
					}

					const NkGGWire *next = g.WireFrom(n->name, "exec");
					if (!next)
						break;
					current = next->toNode;
					++depth;
					if (depth > 256u) {
						report.causes.PushBack(NkString("E-GRAPHE : un fil d'execution remonte (boucle hors "
													 "des noeuds de boucle) — intraduisible en script"));
						return false;
					}
				}
				return true;
			}

		} // namespace detail

		inline bool NkGuiCompileGraph(NkStringView slice, NkString &nameOut, NkString &eventOut, NkString &scriptOut,
									  NkGuiGraphReport &report) noexcept {
			using namespace detail;
			NkGGReader l(slice);
			if (!l.Word("behavior"))
				return false;
			if (!l.String(nameOut))
				return false;
			// Les guillemets du nom s'en vont : l'appelant compare a des noms nus.
			if (nameOut.Size() >= 2u) {
				NkString bare;
				for (uint32 k = 1u; k + 1u < (uint32)nameOut.Size(); ++k) {
					const char d[2] = {nameOut.CStr()[k], '\0'};
					bare += d;
				}
				nameOut = bare;
			}
			eventOut = NkString();
			if (l.Car('(')) {
				(void)l.Identifier(eventOut);
				(void)l.Car(')');
			}
			if (!l.Word("graph"))
				return false; // ce n'est pas un graphe : l'appelant fera comme avant
			++report.graphs;
			if (!l.Car('{')) {
				report.causes.PushBack(NkString("E-GRAPHE : `graph` sans corps"));
				++report.rejected;
				return false;
			}

			NkGGGraph g;
			for (;;) {
				if (l.Car('}') || l.Finished())
					break;
				if (l.Word("node")) {
					NkGGNode n;
					if (!l.Identifier(n.name) || !l.Identifier(n.type)) {
						report.causes.PushBack(NkString("E-GRAPHE : `node` sans nom ou sans type"));
						++report.rejected;
						return false;
					}
					if (l.Car('{')) {
						for (;;) {
							if (l.Car('}'))
								break;
							NkGGPin b;
							if (!l.Identifier(b.name))
								break;
							if (!l.Car('='))
								break;
							if (!l.Value(b.value))
								break;
							n.pins.PushBack(b);
							(void)l.Car(',');
						}
					}
					++report.nodes;
					g.nodes.PushBack(n);
					continue;
				}
				if (l.Word("wire")) {
					// `wire a.x -> b.y -> c.z` : une CHAÎNE, donc N-1 fils.
					NkString previous;
					for (;;) {
						NkString ref;
						if (!l.Identifier(ref))
							break;
						if (previous.Size() > 0u) {
							NkGGWire f;
							if (!NkGGCut(previous, f.ofNode, f.ofPin) || !NkGGCut(ref, f.toNode, f.toPin)) {
								report.causes.PushBack(NkString("E-GRAPHE : `wire` attend `noeud.broche`"));
								++report.rejected;
								return false;
							}
							g.children.PushBack(f);
							++report.children;
						}
						previous = ref;
						// Le `->` suivant, s'il y en a un.
						if (!(l.Car('-') && l.Car('>')))
							break;
					}
					continue;
				}
				// Ni `node` ni `wire` : on ne devine pas.
				report.causes.PushBack(NkString("E-GRAPHE : une ligne du graphe n'est ni `node` ni `wire`"));
				++report.rejected;
				return false;
			}

			// ── LE POINT D'ENTRÉE : un nœud d'événement ─────────────────────
			//  ⚠️ IL EN FAUT UN ET UN SEUL. Zéro : le graphe ne démarre jamais et
			//     le dire vaut mieux que de le compiler en un script vide. Deux :
			//     l'ordre d'exécution ne serait pas écrit, il serait choisi par
			//     l'outil : et il changerait sans que le fichier change.
			const NkGGNode *input = nullptr;
			uint32 inputs = 0u;
			for (uint32 i = 0; i < (uint32)g.nodes.Size(); ++i) {
				const NkString &t = g.nodes[i].type;
				if (NkGGWordEqual(t, "EventClick") || NkGGWordEqual(t, "EventChanged") ||
					NkGGWordEqual(t, "EventHover") || NkGGWordEqual(t, "EventTick") ||
					NkGGWordEqual(t, "EventEmitted")) {
					input = &g.nodes[i];
					++inputs;
				}
			}
			if (inputs != 1u) {
				report.causes.PushBack(NkString(inputs == 0u ? "E-GRAPHE : aucun noeud d'evenement — le "
															"graphe ne demarre jamais"
														  : "E-GRAPHE : plusieurs noeuds d'evenement — "
															"l'ordre d'execution ne serait pas ECRIT"));
				++report.rejected;
				return false;
			}

			const NkGGWire *first = g.WireFrom(input->name, "exec");
			scriptOut = NkString();
			if (first && !NkGGString(g, first->toNode, scriptOut, report, 0u)) {
				++report.rejected;
				return false;
			}
			++report.compiled;
			return true;
		}

	} // namespace nkgui
} // namespace nkentseu
