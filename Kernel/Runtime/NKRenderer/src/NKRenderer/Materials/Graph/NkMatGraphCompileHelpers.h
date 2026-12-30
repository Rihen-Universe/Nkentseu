/**
 * @file NkMatGraphCompileHelpers.h
 * @brief Compilateur de graphes de matériaux : les aides d'émission et d'évaluation.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

// Morceau de NkMatGraphCompile.h : ne pas l'inclure seul.
#pragma once

namespace nkentseu {
	namespace renderer {
		namespace matgraph {

			namespace detail {

				/// @brief Litteral flottant pour un shader. `%.9g` traverse le texte sans
				/// perdre un bit : mais il peut rendre « 1 », et « float x = 1; »
				/// n'est pas « float x = 1.0; » dans tous les dialectes. On force
				/// donc le point quand il manque.
				///
				/// ⚠️ PRECAUTION NON PROUVEE, et je le dis plutot que de laisser
				/// croire le contraire. Le 2026-08-22, la mutation qui RETIRE ce
				/// forcage a SURVECU : les quatre backends exerces (GL, Vulkan,
				/// DX11, DX12) acceptent « 2 » la ou l'on attend « 2.0 », et aucun
				/// cas du banc n'est passe au rouge. Le forcage reste parce qu'il ne
				/// coute rien et couvre les dialectes qu'on n'exerce PAS encore
				/// (Metal, le backend logiciel) : mais il n'est aujourd'hui appuye
				/// par aucune mesure, et il ne faut pas s'y fier comme a une regle
				/// verifiee.
				inline void PutLit(NkString &out, float32 v) {
					char b[40];
					snprintf(b, sizeof(b), "%.9g", (double)v);
					bool aPoint = false;
					for (const char *p = b; *p; ++p)
						if (*p == '.' || *p == 'e' || *p == 'E' || *p == 'n' || *p == 'i')
							aPoint = true; // nan/inf compris : ne pas leur coller « .0 »
					out.Append(b);
					if (!aPoint)
						out.Append(".0");
				}

				/// @brief Comparaison de cles d'operation. Une fonction plutot qu'un
				/// `strcmp` inline : elle est appelee une douzaine de fois par
				/// noeud et une inversion d'argument y passerait inapercue.
				inline bool OpIs(const char *a, const char *b) {
					while (*a && *a == *b) {
						++a;
						++b;
					}
					return *a == 0 && *b == 0;
				}

				/// @brief Ajoute à un texte l'écriture décimale d'un entier non signé.
				/// @param out Texte complété.
				/// @param v Nombre à écrire.
				inline void PutU(NkString &out, uint32 v) {
					char b[16];
					snprintf(b, sizeof(b), "%u", v);
					out.Append(b);
				}

				/// @brief Nom de locale d'un noeud. On prend l'IDENTIFIANT, jamais le
				/// libelle : un libelle est traduisible, peut contenir des espaces
				/// et change sans prevenir. Un identifiant est stable par contrat.
				inline void PutName(NkString &out, NkNodeId id, const char *suffixe) {
					out.Append("n");
					PutU(out, id);
					out.Append("_");
					out.Append(suffixe);
				}

				/// @brief Les quatre composantes d'un « shader » approxime a la EEVEE.
				/// L'ordre est fixe et cite partout : le changer ici et pas la-bas
				/// donnerait un shader qui compile et rend faux.
				/// ⚠️ CINQ composantes depuis le 2026-08-22 : la NORMALE a rejoint le
				/// lot. Sans elle, `Normal Map` et `Bump` n'avaient nulle part ou
				/// aller : le puits recalculait `normalize(vNormal)` et jetait tout
				/// travail de relief. Un noeud dont la sortie n'est lue par
				/// personne est pire qu'un noeud absent : il donne l'illusion que
				/// la capacite existe.
				static const uint32 kCompCount = 5;
				/// @brief Noms des composantes du matériau, dans l'ordre des sorties.
				static const char *const kComp[5] = {"albedo", "metallic", "roughness", "emission", "normal"};
				/// @brief Types de shader des composantes, dans le même ordre que leurs noms.
				static const char *const kCompType[5] = {"vec3", "float", "float", "vec3", "vec3"};

				/// @brief Litteral d'une valeur, adapte au TYPE ATTENDU par la prise. Une
				/// couleur a 4 reels alimentant un vec3 perd son alpha : c'est
				/// voulu et dit, pas un accident de conversion.
				inline void PutValue(NkString &out, const NkGraphValue &v, const char *expectedType) {
					const uint32 n = (uint32)v.numbers.Size();
					const bool scalaire = expectedType[0] == 'f'; // "float"
					if (scalaire) {
						PutLit(out, n > 0 ? v.numbers[0] : 0.f);
						return;
					}
					out.Append("vec3(");
					for (uint32 i = 0; i < 3; ++i) {
						if (i)
							out.Append(", ");
						// Un seul reel se DIFFUSE sur les trois composantes : c'est
						// la conversion reel -> couleur declaree au registre, et
						// elle doit se comporter ici comme elle se declare la-bas.
						const float32 f = (n == 1) ? v.numbers[0] : (i < n ? v.numbers[i] : 0.f);
						PutLit(out, f);
					}
					out.Append(")");
				}

				// ── LES BRIQUES PROCEDURALES, RECOPIEES VERBATIM ─────────────
				//
				/// @brief ⚠️ POURQUOI RECOPIEES ET NON INCLUSES. Mesure le 2026-08-22 : le
				/// `#include` du dialecte NkSL **ne se resout pas** quand le shader est
				/// compile DEPUIS UNE CHAINE : le compilateur rend « #include not
				/// found: Include/NkNoise.glsli » sur les quatre backends. Un shader
				/// engendre n'existe pas sur disque : il doit donc etre AUTONOME.
				///
				/// ⚠️ ET LA DUPLICATION EST GARDEE. Ce texte est copie MOT POUR MOT de
				/// `Resources/NKRenderer/Shaders/Include/NkNoise.glsli`, et un cas de
				/// banc **lit ce fichier sur le disque** pour verifier que chaque
				/// fonction s'y retrouve a l'identique. Le jour ou quelqu'un corrige
				/// une formule dans le `.glsli`, le banc passe au rouge tant que ce
				/// texte n'a pas suivi. C'est la meme parade que pour les bindings :
				/// comparer le code a une VERITE EXTERNE, faute de pouvoir partager.
				inline void PutBriquesBruit(NkString &out) {
					out.Append("float NkHash2(vec2 p) {\n");
					out.Append("    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);\n");
					out.Append("}\n");
					out.Append("\n");
					out.Append("vec2 NkHash22(vec2 p) {\n");
					out.Append("    vec2 q = vec2(dot(p, vec2(127.1, 311.7)),\n");
					out.Append("                  dot(p, vec2(269.5, 183.3)));\n");
					out.Append("    return fract(sin(q) * 43758.5453);\n");
					out.Append("}\n");
					out.Append("\n");
					out.Append("float NkValueNoise2D(vec2 p) {\n");
					out.Append("    vec2 i = floor(p);\n");
					out.Append("    vec2 f = fract(p);\n");
					out.Append("    vec2 u = f * f * (3.0 - 2.0 * f);  // smoothstep\n");
					out.Append("    float a = NkHash2(i);\n");
					out.Append("    float b = NkHash2(i + vec2(1.0, 0.0));\n");
					out.Append("    float c = NkHash2(i + vec2(0.0, 1.0));\n");
					out.Append("    float d = NkHash2(i + vec2(1.0, 1.0));\n");
					out.Append("    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);\n");
					out.Append("}\n");
					out.Append("\n");
					out.Append("float NkFBM2D(vec2 p, int octaves) {\n");
					out.Append("    float value = 0.0;\n");
					out.Append("    float amp = 0.5;\n");
					out.Append("    for (int i = 0; i < octaves; ++i) {\n");
					out.Append("        value += NkValueNoise2D(p) * amp;\n");
					out.Append("        p *= 2.0;\n");
					out.Append("        amp *= 0.5;\n");
					out.Append("    }\n");
					out.Append("    return value;\n");
					out.Append("}\n");
					out.Append("\n");
				}

				/// @brief La cellule la plus proche, sur le voisinage 3x3. Ecrite ICI et
				/// non recopiee : aucun `.glsli` du depot ne porte de Voronoi
				/// verifie avant d'ecrire. Elle s'appuie en revanche sur
				/// `NkHash22`, qui vient du fichier et reste gardee par le banc.
				///
				/// ⚠️ La boucle est DEROULEE sur un voisinage FIXE de 3x3. Une
				/// borne connue a la compilation est ce qui permet a tous les
				/// backends de la derouler ; un rayon variable ferait de cette
				/// fonction un shader qui compile ici et pas ailleurs.
				inline void PutBriqueVoronoi(NkString &out) {
					out.Append("float NkVoronoiF1(vec2 p) {\n");
					out.Append("    vec2 cell = floor(p);\n");
					out.Append("    vec2 f = fract(p);\n");
					out.Append("    float best = 8.0;\n");
					out.Append("    for (int j = -1; j <= 1; ++j) {\n");
					out.Append("        for (int i = -1; i <= 1; ++i) {\n");
					out.Append("            vec2 g2 = vec2(float(i), float(j));\n");
					out.Append("            vec2 o = NkHash22(cell + g2);\n");
					out.Append("            vec2 d = g2 + o - f;\n");
					out.Append("            best = min(best, dot(d, d));\n");
					out.Append("        }\n");
					out.Append("    }\n");
					out.Append("    return sqrt(best);\n");
					out.Append("}\n");
					out.Append("\n");
				}
			} // namespace detail

			/// @brief Combien de composantes porte un « shader » approxime. Public,
			/// parce que le banc doit lire LA MEME verite que le compilateur :
			/// un nombre recopie dans le banc cesserait de suivre le jour ou une
			/// composante s ajoute, et le cas passerait au vert sans rien prouver.
			inline uint32 NkMatComponentCount() {
				return detail::kCompCount;
			}

			// ── LE COMPILATEUR ───────────────────────────────────────────────
			// Parcours topologique, une locale par sortie, les entrees resolues
			// soit vers la locale qui les alimente, soit vers le DEFAUT de la
			// prise. C'est precisement pour cette derniere branche que les
			// defauts de prise ont ete ajoutes au coeur : sans eux, un
			// `Principled` non cable n'a aucune couleur a emettre.
			// ═════════════════════════════════════════════════════════════════
			//  (a) LES SORTIES NOMMEES EVALUEES SUR LE PROCESSEUR
			// ═════════════════════════════════════════════════════════════════

			namespace detail {

				// ── LA CONTAGION « PAR PIXEL » ───────────────────────────────
				//
				/// @brief Un noeud est par pixel s'il l'est INTRINSEQUEMENT (le registre
				/// le dit) OU si l'une de ses entrees CONNECTEES vient d'un noeud
				/// qui l'est. C'est une contagion, pas une propriete locale : et
				/// c'est tout l'interet : personne ne branche `Texture Coordinate`
				/// directement sur une sortie, on branche trois `Math` d'ecart.
				///
				/// ⚠️ UNE PRISE EXPOSEE NE CONTAMINE PAS. Un parametre expose est
				/// un UNIFORME : il vaut la meme chose pour tous les pixels du
				/// materiau. Il rend la sortie DEPENDANTE : il faudra la reevaluer
				/// quand il change : jamais par pixel. Confondre les deux
				/// interdirait la moitie des usages utiles de l'etage (a).
				struct NkMatContagion {
						NkVector<NkNodeId> ids; ///< Identifiants des nœuds déjà marqués.
						NkVector<uint8> parPixel; ///< Marque « calculé par pixel » du nœud de même rang.

						/// @brief Lit la marque d'un nœud.
						/// @param id Identifiant du nœud.
						/// @return La marque du nœud, faux s'il est inconnu.
						bool Lit(NkNodeId id) const {
							for (uint32 i = 0; i < (uint32)ids.Size(); ++i)
								if (ids[i] == id)
									return parPixel[i] != 0;
							return false;
						}

						/// @brief Écrit la marque d'un nœud.
						/// @param id Identifiant du nœud.
						/// @param v Nouvelle marque.
						void Ecris(NkNodeId id, bool v) {
							ids.PushBack(id);
							parPixel.PushBack(v ? (uint8)1 : (uint8)0);
						}
				};

				/// @brief `ordre` est TOPOLOGIQUE : quand on traite un noeud, tous ses
				/// amonts sont deja decides. C'est ce qui rend la passe lineaire au
				/// lieu de recursive, et surtout ce qui la rend SURE : pas de pile
				/// a borner, pas de cycle a craindre, TopoSort ayant deja echoue si
				/// le graphe en avait un.
				inline void CalculeContagion(const NkMatProtoRegistry &reg, const NkNodeGraph &g,
											 const NkVector<NkNodeId> &order, NkMatContagion &out) {
					for (uint32 i = 0; i < (uint32)order.Size(); ++i) {
						const NkNode *n = g.Find(order[i]);
						if (!n)
							continue;
						bool pp = false;
						const NkMatNodeProto *pr = NkMatFindProto(reg, n->type.CStr());
						if (pr && pr->parPixel)
							pp = true;
						if (!pp) {
							for (uint32 k = 0; k < (uint32)n->sockets.Size() && !pp; ++k) {
								if (n->sockets[k].dir != NkSocketDir::NK_SocketDir_Input)
									continue;
								const graph::NkLink *l = g.IncomingOf(n->id, (int32)k);
								if (l && out.Lit(l->fromNode))
									pp = true;
							}
						}
						out.Ecris(n->id, pp);
					}
				}

				// ── LE PREMIER NOEUD PAR PIXEL EN AMONT, POUR LE NOMMER ──────
				//
				/// @brief Refuser ne suffit pas : « cette sortie depend du pixel » laisse
				/// l'auteur chercher lequel de ses quinze noeuds est coupable. On
				/// remonte donc jusqu'a la SOURCE intrinseque et on la nomme.
				inline NkNodeId FindSourcePerPixel(const NkMatProtoRegistry &reg, const NkNodeGraph &g, NkNodeId start,
												   const NkMatContagion &c, NkVector<NkNodeId> &seen) {
					for (uint32 i = 0; i < (uint32)seen.Size(); ++i)
						if (seen[i] == start)
							return NK_NODE_INVALID;
					seen.PushBack(start);
					const NkNode *n = g.Find(start);
					if (!n)
						return NK_NODE_INVALID;
					const NkMatNodeProto *pr = NkMatFindProto(reg, n->type.CStr());
					// On remonte D'ABORD : la source la plus profonde est la vraie
					// cause. Rendre le noeud courant des qu'il est intrinseque
					// nommerait le dernier maillon plutot que le premier, et
					// l'auteur corrigerait au mauvais endroit.
					for (uint32 k = 0; k < (uint32)n->sockets.Size(); ++k) {
						if (n->sockets[k].dir != NkSocketDir::NK_SocketDir_Input)
							continue;
						const graph::NkLink *l = g.IncomingOf(n->id, (int32)k);
						if (!l || !c.Lit(l->fromNode))
							continue;
						const NkNodeId r = FindSourcePerPixel(reg, g, l->fromNode, c, seen);
						if (r != NK_NODE_INVALID)
							return r;
					}
					return (pr && pr->parPixel) ? start : NK_NODE_INVALID;
				}

				// ── LA VALEUR, SUR LE PROCESSEUR ─────────────────────────────
				/// @brief Valeur calculée sur le processeur, de une à trois composantes.
				struct NkMatCPUValue {
						uint32 n = 0; ///< 1 = reel, 3 = vecteur ou couleur
						float32 v[3] = {0.f, 0.f, 0.f}; ///< Les composantes de la valeur.
				};

				/// @brief ⚠️ CE QUE CET EVALUATEUR DOIT A LA LETTRE : DONNER LE MEME
				/// RESULTAT QUE LE SHADER.
				///
				/// Deux implementations d'une meme formule finissent toujours par
				/// diverger. Ici la divergence serait INVISIBLE : personne ne
				/// compare la valeur rendue au code de jeu avec ce que le pixel a
				/// affiche, et les deux resteraient plausibles chacune de son cote.
				/// La regle de survie est donc simple : toute formule ci-dessous
				/// reproduit celle du shader, division par zero comprise, qui rend
				/// 0 et non un NaN.
				struct NkMatEvalCPU {
						const NkNodeGraph *g = nullptr; ///< Le graphe évalué.
						NkMatTypes t; ///< Les types de données des prises du graphe.
						/// @brief Liste qui reçoit les dépendances rencontrées, nul si on ne la demande pas.
						NkVector<NkString> *dependDe = nullptr;
						NkString error; ///< Message de la première erreur, vide s'il n'y en a pas.

						/// @brief Note l'échec de l'évaluation.
						/// @param what Ce qui a manqué.
						/// @param n Nœud en cause.
						/// @return Toujours faux, pour s'écrire dans un « return ».
						bool Echoue(const char *what, const NkNode *n) {
							if (error.Size() == 0) {
								error = NkString(what);
								if (n) {
									error.Append(" : ");
									error.Append(n->type);
								}
							}
							return false;
						}

						/// @brief reel -> vecteur : on REPLIQUE, comme le shader ecrit
						/// `vec3(x)`. Vecteur -> reel n'arrive jamais ici : la
						/// conversion n'est pas permise et le graphe l'a refusee.
						static void Adapte(const NkMatCPUValue &in, uint32 comp, NkMatCPUValue &out) {
							out.n = comp;
							for (uint32 i = 0; i < 3; ++i)
								out.v[i] = (in.n == 1u) ? in.v[0] : (i < in.n ? in.v[i] : 0.f);
						}

						/// @brief Enregistre qu'une prise d'un nœud a été consultée.
						/// @param n Nœud.
						/// @param socket Nom de la prise.
						void NoteDependance(const NkNode &n, const char *socket) {
							if (!dependDe)
								return;
							NkString key(NK_MPROP_EXPOSE_PREFIX);
							key.Append(socket);
							for (uint32 i = 0; i < (uint32)n.props.Size(); ++i) {
								if (!(n.props[i].name == key))
									continue;
								const NkString &name = n.props[i].value.text;
								if (name.Size() == 0)
									return;
								for (uint32 k = 0; k < (uint32)dependDe->Size(); ++k)
									if ((*dependDe)[k] == name)
										return;
								dependDe->PushBack(name);
								return;
							}
						}

						/// @brief Lit une propriété d'un nœud.
						/// @param n Nœud.
						/// @param key Nom de la propriété.
						/// @param out Reçoit la valeur.
						/// @return Vrai si la propriété existe.
						bool Prop(const NkNode &n, const char *key, const NkGraphValue **out) const {
							for (uint32 i = 0; i < (uint32)n.props.Size(); ++i)
								if (n.props[i].name == NkString(key)) {
									*out = &n.props[i].value;
									return true;
								}
							return false;
						}

						/// @brief Évalue une entrée d'un nœud.
						/// @param n Nœud.
						/// @param socket Nom de l'entrée.
						/// @param comp Nombre de composantes voulu.
						/// @param out Reçoit la valeur.
						/// @return Faux si l'évaluation a échoué.
						bool Entry(const NkNode &n, const char *socket, uint32 comp, NkMatCPUValue &out);
						/// @brief Évalue une sortie d'un nœud.
						/// @param id Identifiant du nœud.
						/// @param socket Rang de la sortie.
						/// @param out Reçoit la valeur.
						/// @return Faux si l'évaluation a échoué.
						bool Output(NkNodeId id, int32 socket, NkMatCPUValue &out);
				};

				inline bool NkMatEvalCPU::Entry(const NkNode &n, const char *socket, uint32 comp, NkMatCPUValue &out) {
					const int32 idx = n.FindSocket(socket, NkSocketDir::NK_SocketDir_Input);
					if (idx < 0)
						return Echoue("prise inconnue a l evaluation", &n);
					const graph::NkLink *l = g->IncomingOf(n.id, idx);
					if (l) {
						NkMatCPUValue amont;
						if (!Output(l->fromNode, l->fromSocket, amont))
							return false;
						Adapte(amont, comp, out);
						return true;
					}
					// Prise non connectee : sa valeur COURANTE est son defaut. Si
					// elle est exposee, ce defaut est aussi la valeur de depart du
					// parametre : et la sortie devient dependante de lui.
					NoteDependance(n, socket);
					const NkGraphValue &d = n.sockets[(uint32)idx].defaultValue;
					NkMatCPUValue raw;
					if (d.IsSet() && d.numbers.Size() > 0) {
						raw.n = (uint32)d.numbers.Size() > 3u ? 3u : (uint32)d.numbers.Size();
						for (uint32 i = 0; i < raw.n; ++i)
							raw.v[i] = d.numbers[i];
					} else {
						raw.n = comp;
						for (uint32 i = 0; i < 3; ++i)
							raw.v[i] = 0.f;
					}
					Adapte(raw, comp, out);
					return true;
				}

			} // namespace detail

			namespace detail {

				/// @brief Mélange linéaire de deux nombres.
				/// @param a Valeur à f = 0.
				/// @param b Valeur à f = 1.
				/// @param f Poids de b.
				/// @return La valeur mélangée.
				inline float32 NkMatMixF(float32 a, float32 b, float32 f) {
					return a + (b - a) * f;
				}

				/// @brief Ramène un nombre dans un intervalle.
				/// @param v Valeur.
				/// @param a Borne basse.
				/// @param b Borne haute.
				/// @return La valeur bornée.
				inline float32 NkMatClampF(float32 v, float32 a, float32 b) {
					return v < a ? a : (v > b ? b : v);
				}

				// La valeur d'une prise de SORTIE. Chaque branche reproduit la
				// ligne de shader citee en commentaire : c'est la seule protection
				// contre une divergence que personne ne verrait.
				inline bool NkMatEvalCPU::Output(NkNodeId id, int32 socket, NkMatCPUValue &out) {
					const NkNode *n = g->Find(id);
					if (!n)
						return Echoue("noeud absent a l evaluation", nullptr);
					const NkString ty = n->type;

					if (ty == NkString(NK_MN_VALUE)) {
						const NkGraphValue *p = nullptr;
						out.n = 1;
						out.v[0] =
							(Prop(*n, NK_MPROP_VALUE, &p) && p->IsSet() && p->numbers.Size() > 0) ? p->numbers[0] : 0.f;
						return true;
					}
					if (ty == NkString(NK_MN_RGB)) {
						const NkGraphValue *p = nullptr;
						out.n = 3;
						const bool ok = Prop(*n, NK_MPROP_COLOR, &p) && p->IsSet() && p->numbers.Size() >= 3;
						for (uint32 i = 0; i < 3; ++i)
							out.v[i] = ok ? p->numbers[i] : 0.f;
						return true;
					}
					if (ty == NkString(NK_MN_MATH)) {
						NkMatCPUValue a, b;
						if (!Entry(*n, "a", 1, a) || !Entry(*n, "b", 1, b))
							return false;
						const NkGraphValue *p = nullptr;
						const char *op = (Prop(*n, NK_MPROP_OPERATION, &p) && p->IsSet()) ? p->text.CStr() : "ajouter";
						if (NkMatFindOperation(false, op) < 0)
							return Echoue("operation inconnue a l evaluation", n);
						out.n = 1;
						if (OpIs(op, "ajouter"))
							out.v[0] = a.v[0] + b.v[0];
						else if (OpIs(op, "soustraire"))
							out.v[0] = a.v[0] - b.v[0];
						else if (OpIs(op, "multiplier"))
							out.v[0] = a.v[0] * b.v[0];
						else if (OpIs(op, "diviser"))
							// ⚠️ REND 0, exactement comme la garde du shader, et
							// pour la meme raison : un NaN contamine tout l'aval.
							// Si cette ligne divisait nue, la valeur rendue au code
							// de jeu serait un NaN la ou le pixel affiche 0 : deux
							// verites differentes pour un seul graphe.
							out.v[0] = (b.v[0] == 0.f) ? 0.f : a.v[0] / b.v[0];
						else if (OpIs(op, "minimum"))
							out.v[0] = a.v[0] < b.v[0] ? a.v[0] : b.v[0];
						else if (OpIs(op, "maximum"))
							out.v[0] = a.v[0] > b.v[0] ? a.v[0] : b.v[0];
						else if (OpIs(op, "puissance")) {
							// `pow` d'une base negative est indefini en GLSL comme
							// en C. Le shader emet `pow` nu ; on rend 0 plutot
							// qu'un NaN, et on le DIT ici pour que la difference
							// soit connue au lieu d'etre subie.
							out.v[0] = (a.v[0] < 0.f) ? 0.f : (float32)powf(a.v[0], b.v[0]);
						} else
							return Echoue("operation non evaluable", n);
						return true;
					}
					if (ty == NkString(NK_MN_MIX_COLOR)) {
						NkMatCPUValue f, c1, c2;
						if (!Entry(*n, "fac", 1, f) || !Entry(*n, "color1", 3, c1) || !Entry(*n, "color2", 3, c2))
							return false;
						const NkGraphValue *p = nullptr;
						const char *op = (Prop(*n, NK_MPROP_OPERATION, &p) && p->IsSet()) ? p->text.CStr() : "melanger";
						if (NkMatFindOperation(true, op) < 0)
							return Echoue("operation de melange inconnue a l evaluation", n);
						// `mix(color1, OP(color1, color2), clamp(fac, 0, 1))` : le
						// facteur melange color1 avec le RESULTAT, pas les deux
						// couleurs. Meme choix que Blender, meme ligne que le
						// shader ; l'inverser donnerait un resultat credible et faux.
						const float32 fc = NkMatClampF(f.v[0], 0.f, 1.f);
						out.n = 3;
						for (uint32 i = 0; i < 3; ++i) {
							float32 r = c2.v[i];
							if (OpIs(op, "melanger"))
								r = c2.v[i];
							else if (OpIs(op, "multiplier"))
								r = c1.v[i] * c2.v[i];
							else if (OpIs(op, "ajouter"))
								r = c1.v[i] + c2.v[i];
							else if (OpIs(op, "soustraire"))
								r = c1.v[i] - c2.v[i];
							else if (OpIs(op, "eclaircir"))
								r = c1.v[i] > c2.v[i] ? c1.v[i] : c2.v[i];
							else if (OpIs(op, "assombrir"))
								r = c1.v[i] < c2.v[i] ? c1.v[i] : c2.v[i];
							else
								return Echoue("operation de melange non evaluable", n);
							out.v[i] = NkMatMixF(c1.v[i], r, fc);
						}
						return true;
					}
					if (ty == NkString(NK_MN_MAPPING)) {
						NkMatCPUValue v, sc, lo;
						if (!Entry(*n, "vector", 3, v) || !Entry(*n, "location", 3, lo))
							return false;
						// L'echelle vaut 1 par defaut, PAS 0 : un Mapping fraichement
						// pose ne doit rien changer. Meme neutre multiplicatif que
						// le shader, et c'est le genre de detail dont l'oubli rend
						// une sortie nulle sans qu'aucune erreur ne le dise.
						const int32 iv = n->FindSocket("scale", NkSocketDir::NK_SocketDir_Input);
						const bool cable = iv >= 0 && g->IncomingOf(n->id, iv) != nullptr;
						const NkGraphValue *d = iv >= 0 ? &n->sockets[(uint32)iv].defaultValue : nullptr;
						if (cable || (d && d->IsSet())) {
							if (!Entry(*n, "scale", 3, sc))
								return false;
						} else {
							sc.n = 3;
							sc.v[0] = sc.v[1] = sc.v[2] = 1.f;
						}
						out.n = 3;
						for (uint32 i = 0; i < 3; ++i)
							out.v[i] = v.v[i] * sc.v[i] + lo.v[i];
						return true;
					}
					if (ty == NkString(NK_MN_SELECT) || ty == NkString(NK_MN_SELECT_COLOR)) {
						// Reproduit EXACTEMENT la ligne du shader :
						//     if ((condition) > NK_SELECT_THRESHOLD) { r = a; } else { r = b; }
						//
						// ⚠️ LE SEUIL VIENT DE LA MEME CONSTANTE DES DEUX COTES, et
						// ce n'est pas de la coquetterie : deux seuils qui
						// divergeraient donneraient une sortie d'etage (a) qui
						// bascule a un endroit et un pixel qui bascule a un autre.
						// Aucune erreur, aucun journal, et l'ecart n'apparait que
						// dans la bande etroite entre les deux seuils.
						//
						// ⚠️ ET IL FALLAIT L'ECRIRE, sinon le repli generique
						// (« noeud non evaluable sur le processeur ») aurait REFUSE
						// toute sortie nommee passant par un `Selectionner`. Le
						// refus etait sur, il n'etait pas juste : une condition
						// pilotee par un parametre expose est precisement ce qu'une
						// sortie d'etage (a) a vocation a suivre.
						const uint32 comp = (ty == NkString(NK_MN_SELECT_COLOR)) ? 3u : 1u;
						NkMatCPUValue c, a, b;
						if (!Entry(*n, "condition", 1, c) || !Entry(*n, "si_vrai", comp, a) ||
							!Entry(*n, "si_faux", comp, b))
							return false;
						// ⚠️ LES DEUX ENTREES SONT LUES DANS TOUS LES CAS, et c'est
						// VOLONTAIRE : `Entree` note les dependances de parametre au
						// passage. N'en lire qu'une figerait `dependDe` sur la
						// branche du jour de la compilation, et la sortie cesserait
						// d'etre reevaluee des que la condition bascule.
						out.n = comp;
						const NkMatCPUValue &taken = (c.v[0] > NK_SELECT_THRESHOLD) ? a : b;
						for (uint32 i = 0; i < comp; ++i)
							out.v[i] = taken.v[i];
						return true;
					}
					if (ty == NkString(NK_MN_SEPARATE_XYZ)) {
						NkMatCPUValue v;
						if (!Entry(*n, "vector", 3, v))
							return false;
						// La composante vient du NUMERO DE PRISE DE SORTIE, pas
						// d'une propriete : x, y, z sont trois prises distinctes.
						const NkSocket *sk =
							(socket >= 0 && socket < (int32)n->sockets.Size()) ? &n->sockets[(uint32)socket] : nullptr;
						if (!sk || sk->dir != NkSocketDir::NK_SocketDir_Output)
							return Echoue("prise de sortie invalide sur separer_xyz", n);
						uint32 c = 0;
						if (sk->name == NkString("y"))
							c = 1;
						else if (sk->name == NkString("z"))
							c = 2;
						else if (!(sk->name == NkString("x")))
							return Echoue("prise inattendue sur separer_xyz", n);
						out.n = 1;
						out.v[0] = v.v[c];
						return true;
					}
					if (ty == NkString(NK_MN_COLOR_RAMP)) {
						NkMatCPUValue f;
						if (!Entry(*n, "fac", 1, f))
							return false;
						// ⚠️ MEME DECOUPAGE QUE LE SHADER, par le MEME appel.
						// Redecouper les arrets a la main ici serait la divergence
						// annoncee : deux lectures d'un meme tableau finissent par
						// ne plus lire la meme chose, et c'est le compilateur qui
						// aurait raison sans que personne le sache.
						const NkGraphValue *ps = g->FindProp(n->id, NK_MPROP_STOPS);
						uint32 stops = 0;
						const NkMatPointsError re = NkMatLisRampe(ps, &stops);
						static const float32 kDefault[8] = {0.f, 0.f, 0.f, 0.f, 1.f, 1.f, 1.f, 1.f};
						const float32 *st = kDefault;
						if (re == NkMatPointsError::NK_MatPointsError_Missing)
							stops = 2;
						else if (re != NkMatPointsError::NK_MatPointsError_OK)
							return Echoue("rampe invalide a l evaluation", n);
						else
							st = ps->numbers.Data();

						const NkGraphValue *pi = g->FindProp(n->id, NK_MPROP_INTERP);
						int32 ii = 0;
						if (pi && pi->IsSet()) {
							ii = NkMatFindInterp(pi->text.CStr());
							if (ii < 0)
								return Echoue("interpolation inconnue a l evaluation", n);
						}
						const NkMatOperation *idd = NkMatInterpAt((uint32)ii);
						if (!idd)
							return Echoue("interpolation hors table a l evaluation", n);
						const bool constante = OpIs(idd->key, "constante");

						const float32 fc = NkMatClampF(f.v[0], 0.f, 1.f);
						out.n = 3;
						for (uint32 c = 0; c < 3; ++c)
							out.v[c] = st[1 + c];
						for (uint32 k = 1; k < stops; ++k) {
							const float32 p0 = st[(k - 1) * NK_RAMP_FLOATS_PER_STOP];
							const float32 p1 = st[k * NK_RAMP_FLOATS_PER_STOP];
							const float32 w =
								constante ? (fc >= p1 ? 1.f : 0.f) : NkMatClampF((fc - p0) / (p1 - p0), 0.f, 1.f);
							for (uint32 c = 0; c < 3; ++c)
								out.v[c] = NkMatMixF(out.v[c], st[k * NK_RAMP_FLOATS_PER_STOP + 1 + c], w);
						}
						return true;
					}

					if (ty == NkString(NK_MN_FLOAT_CURVE)) {
						NkMatCPUValue vin;
						if (!Entry(*n, "value", 1, vin))
							return false;
						// ⚠️ MEME DECOUPAGE QUE LE SHADER, PAR LE MEME APPEL.
						// Redecouper les points a la main ici serait la divergence
						// annoncee -- et cette fois elle serait DOUBLE, puisque la
						// rampe et la courbe partagent deja la lecture.
						const NkGraphValue *pp = g->FindProp(n->id, NK_MPROP_POINTS);
						uint32 pts = 0;
						const NkMatPointsError ce = NkMatReadCurve(pp, &pts);
						static const float32 kDiag[4] = {0.f, 0.f, 1.f, 1.f};
						const float32 *cp = kDiag;
						if (ce == NkMatPointsError::NK_MatPointsError_Missing)
							pts = 2;
						else if (ce != NkMatPointsError::NK_MatPointsError_OK)
							return Echoue("courbe invalide a l evaluation", n);
						else
							cp = pp->numbers.Data();

						const NkGraphValue *pi = g->FindProp(n->id, NK_MPROP_INTERP);
						int32 ii = 0;
						if (pi && pi->IsSet()) {
							ii = NkMatFindInterp(pi->text.CStr());
							if (ii < 0)
								return Echoue("interpolation inconnue a l evaluation", n);
						}
						const NkMatOperation *idc = NkMatInterpAt((uint32)ii);
						if (!idc)
							return Echoue("interpolation hors table a l evaluation", n);
						const bool constanteC = OpIs(idc->key, "constante");

						const float32 cx = NkMatClampF(vin.v[0], cp[0], cp[(pts - 1) * NK_CURVE_FLOATS_PER_POINT]);
						float32 cy = cp[1];
						for (uint32 k = 1; k < pts; ++k) {
							const float32 x0 = cp[(k - 1) * NK_CURVE_FLOATS_PER_POINT];
							const float32 x1 = cp[k * NK_CURVE_FLOATS_PER_POINT];
							const float32 w =
								constanteC ? (cx >= x1 ? 1.f : 0.f) : NkMatClampF((cx - x0) / (x1 - x0), 0.f, 1.f);
							cy = NkMatMixF(cy, cp[k * NK_CURVE_FLOATS_PER_POINT + 1], w);
						}

						// Le meme defaut de `fac` qu au shader, pour la meme
						// raison -- et surtout LU AU MEME ENDROIT : un neutre a 1
						// ici et a 0 la-bas rendrait le processeur et le pixel
						// discordants sur un noeud fraichement pose.
						float32 f = 1.f;
						{
							const int32 iv = n->FindSocket("fac", NkSocketDir::NK_SocketDir_Input);
							const bool cable = iv >= 0 && g->IncomingOf(n->id, iv) != nullptr;
							const NkGraphValue *d = iv >= 0 ? &n->sockets[(uint32)iv].defaultValue : nullptr;
							if (cable || (d && d->IsSet())) {
								NkMatCPUValue fv;
								if (!Entry(*n, "fac", 1, fv))
									return false;
								f = NkMatClampF(fv.v[0], 0.f, 1.f);
							}
						}
						out.n = 1;
						out.v[0] = NkMatMixF(vin.v[0], cy, f);
						return true;
					}

					// ⚠️ TOUT LE RESTE REFUSE EN SE NOMMANT.
					//
					// Il n'y a PAS de repli ici, et c'est deliberé : rendre zero
					// pour un noeud qu'on ne sait pas evaluer donnerait une sortie
					// parfaitement formee, d'une valeur inventee, que le code de
					// jeu utiliserait sans defiance. Un refus qui nomme le type du
					// noeud coute une minute a l'auteur ; une valeur inventee coute
					// la confiance dans toutes les autres.
					return Echoue("noeud non evaluable sur le processeur", n);
				}

			} // namespace detail
		} // namespace matgraph
	} // namespace renderer
} // namespace nkentseu
