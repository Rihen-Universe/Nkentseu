// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexAIWords.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES MOTS D'UN UTILISATEUR, AVANT TOUTE IA (15/12/2026). « une moquete », « an old rusty metal
// plate », « qui sent la vanille » : la phrase est normalisee, ses fautes d'une lettre corrigees
// vers un mot connu, ses mots anglais traduits (et remis dans l'ordre francais). Puis l'inverse :
// les commandes acceptees redites en francais, pour l'utilisateur.

#include "NKTexture/NkTexAI.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool Equals(const NkString &a, const char *b) {
				return a == NkString(b);
			}

			/// `word` est-il l'un des mots de « a|b|c » ?
			bool In(const NkString &word, const char *list) {
				const char *p = list;
				while (*p) {
					const char *m = word.CStr();
					while (*p && *p != '|' && *p == *m) {
						++p;
						++m;
					}
					if ((!*p || *p == '|') && !*m)
						return true;
					while (*p && *p != '|')
						++p;
					p += *p ? 1 : 0;
				}
				return false;
			}

			/// Les mots qu'une faute d'une lettre doit retrouver, en plus des cles et mots cles des modeles.
			const char *const kKnown =
				"brique|briques|joint|joints|planche|planches|lame|lames|rouille|rouillee|mousse|poussiere|salete|sale|"
				"sales|brillant|brillante|sombre|sombres|fonce|foncee|foncer|"
				"clair|claire|clairs|claires|mate|verni|vernis|epais|epaisse|relief|usure|usee|abime|abimee|rayure|"
				"rayures|fissure|fissures|craquele|craquelee|veine|veines|"
				"mouille|mouillee|humide|humidite|couleur|couleurs|texture|matiere|surface|annule|annuler|enleve|"
				"enlever|retire|retirer|supprime|ajoute|ajouter|"
				"rouge|blanc|blanche|bleue|bleu|verte|violet|violette|orange|jaune|marron|beige|grise|noire|rose|brun|"
				"brune|turquoise|bordeaux|"
				"gros|grosse|petit|petite|petits|petites|large|larges|terne|chaleureux|chaleureuse|froid|froide|comme|"
				"avant|plus|moins|deux|fois|avec|"
				"rendre|fonds|fond|carreaux|motif|motifs|lichen|neige|coulures|taches|tache|vieux|vieille|ancien|"
				"ancienne|lisse|rugueux|rugueuse";

			/// Des mots qui ne disent rien de l'image : ni a corriger, ni a signaler comme incompris.
			const char *const kEmpty =
				"un|une|le|la|les|l|de|des|du|d|a|au|aux|en|et|ou|avec|sans|sur|sous|dans|par|pour|que|qui|quoi|ce|cet|"
				"cette|ces|c|est|sont|etait|etre|il|elle|ils|elles|on|je|j|tu|me|moi|te|toi|se|s|"
				"y|ne|n|pas|plus|moins|tres|trop|peu|bien|bon|bonne|assez|tout|toute|tous|toutes|meme|comme|mais|donc|"
				"alors|si|ca|cela|non|oui|stp|svp|merci|oups|"
				"mets|met|mettre|mettez|fais|fait|faire|faites|rends|rend|rendre|donne|donner|pose|poser|ajoute|"
				"ajouter|cree|creer|genere|generer|change|changer|garde|garder|passe|veux|veut|voudrais|jveux|aimerais|"
				"faut|"
				"truc|chose|quelque|genre|style|sorte|type|texture|matiere|surface|image|couleur|couleurs|motif|deux|"
				"trois|fois|mon|ma|mes|son|sa|ses|notre|nos|vieux|aspect|effet|petit|petits|grand|grande|mur|sol|"
				"plafond|dessus|dessous|"
				"maintenant|encore|juste|seulement|plutot|possible|peux|peut|peu|vraiment|joli|jolie|beau|belle|"
				"nouveau|nouvelle|ici|la|voila|pareil|aussi|puis|ensuite|apres|avant|entre|chez|vers|ses|leur|leurs";

			/// L'anglais courant des matieres. Une phrase n'est traduite que si elle est en anglais (deux mots
			/// anglais au moins) : « or », « mat », « sale » et « pale » sont aussi du francais.
			const char *const kTools = "the|an|of|with|make|for|and|to|in|it|please|is|this|some|want|give|add|put|my|"
									   "more|very|too|less|i|from|into|remove|that|but|not|create";
			const char *const kEnglish[][2] = {{"a", "un"},
											   {"an", "un"},
											   {"the", "le"},
											   {"of", "de"},
											   {"with", "avec"},
											   {"and", "et"},
											   {"on", "sur"},
											   {"in", "en"},
											   {"for", "pour"},
											   {"to", "a"},
											   {"from", "de"},
											   {"without", "sans"},
											   {"no", "sans"},
											   {"make", "fais"},
											   {"create", "cree"},
											   {"generate", "genere"},
											   {"give", "donne"},
											   {"add", "ajoute"},
											   {"put", "mets"},
											   {"remove", "enleve"},
											   {"delete", "enleve"},
											   {"undo", "annule"},
											   {"me", "moi"},
											   {"my", "mon"},
											   {"it", "le"},
											   {"this", "ce"},
											   {"more", "plus"},
											   {"less", "moins"},
											   {"too", "trop"},
											   {"very", "tres"},
											   {"bit", "peu"},
											   {"completely", "completement"},
											   {"dark", "fonce"},
											   {"darker", "fonce"},
											   {"light", "clair"},
											   {"lighter", "clair"},
											   {"bright", "clair"},
											   {"brighter", "clair"},
											   {"pale", "pale"},
											   {"shiny", "brillant"},
											   {"glossy", "brillant"},
											   {"shinier", "brillant"},
											   {"polished", "poli"},
											   {"varnished", "verni"},
											   {"wet", "mouille"},
											   {"matte", "mat"},
											   {"matt", "mat"},
											   {"dry", "sec"},
											   {"dull", "terne"},
											   {"vivid", "vif"},
											   {"old", "vieux"},
											   {"ancient", "ancien"},
											   {"aged", "vieux"},
											   {"worn", "use"},
											   {"dirty", "sale"},
											   {"dusty", "poussiereux"},
											   {"dust", "poussiere"},
											   {"rusty", "rouille"},
											   {"rusted", "rouille"},
											   {"rust", "rouille"},
											   {"mossy", "mousse"},
											   {"moss", "mousse"},
											   {"snowy", "neige"},
											   {"scratched", "raye"},
											   {"scratches", "rayures"},
											   {"cracked", "craquele"},
											   {"cracks", "fissures"},
											   {"veins", "veines"},
											   {"stains", "taches"},
											   {"spots", "taches"},
											   {"rough", "rugueux"},
											   {"smooth", "lisse"},
											   {"thick", "epais"},
											   {"thin", "fin"},
											   {"fine", "fin"},
											   {"coarse", "grossier"},
											   {"big", "gros"},
											   {"bigger", "gros"},
											   {"large", "gros"},
											   {"larger", "gros"},
											   {"small", "petit"},
											   {"smaller", "petit"},
											   {"warm", "chaud"},
											   {"warmer", "chaud"},
											   {"cold", "froid"},
											   {"colder", "froid"},
											   {"wall", "mur"},
											   {"floor", "sol"},
											   {"wooden", "bois"},
											   {"wood", "bois"},
											   {"stone", "pierre"},
											   {"leather", "cuir"},
											   {"grass", "herbe"},
											   {"brick", "brique"},
											   {"fabric", "tissu"},
											   {"roof", "toit"},
											   {"joints", "joints"},
											   {"grout", "joint"},
											   {"planks", "planches"},
											   {"boards", "planches"},
											   {"tiles", "carreaux"},
											   {"stones", "pierres"},
											   {"bricks", "briques"},
											   {"threads", "fils"},
											   {"leaves", "feuilles"},
											   {"plate", "plaque"},
											   {"sheet", "plaque"}};

			bool Letter(char c) {
				return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
			}

			/// « moquette » et « moquete » : pareils une fois les lettres doubles serrees.
			NkString Tight(const NkString &m) {
				NkString o;
				for (usize i = 0; i < m.Length(); ++i)
					if (!i || m[i] != m[i - 1])
						o.Append(m[i]);
				return o;
			}

			/// La distance d'edition (une lettre oubliee, ajoutee, changee, ou deux echangees), bornee a 3.
			uint32 Distance(const NkString &a, const NkString &b) {
				const usize n = a.Length(), m = b.Length();
				if (n > 23 || m > 23 || n > m + 2 || m > n + 2)
					return 3;
				uint32 d[24][24];
				for (usize i = 0; i <= n; ++i)
					for (usize j = 0; j <= m; ++j) {
						if (!i || !j) {
							d[i][j] = (uint32)(i + j);
							continue;
						}
						uint32 v = d[i - 1][j - 1] + (a[i - 1] == b[j - 1] ? 0u : 1u);
						v = d[i - 1][j] + 1 < v ? d[i - 1][j] + 1 : v;
						v = d[i][j - 1] + 1 < v ? d[i][j - 1] + 1 : v;
						if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1])
							v = d[i - 2][j - 2] + 1 < v ? d[i - 2][j - 2] + 1 : v;
						d[i][j] = v;
					}
				return d[n][m] > 3 ? 3 : d[n][m];
			}

			/// Le mot connu le plus proche de `m`, ou `m`.
			NkString Fix(const NkString &m) {
				if (m.Length() < 5 || In(m, kEmpty) ||
					NkTexAIKnownWord(m.CStr())) // « chaud » n'est pas une faute pour « chaux »
					return m;
				const NkString tight = Tight(m);
				const uint32 allowed = m.Length() >= 9 ? 2u : 1u;
				NkString better = m;
				uint32 d = allowed + 1;
				bool known = false;
				auto List = [&](const char *liste) {
					NkString un;
					for (const char *p = liste;; ++p) {
						if (*p && *p != '|') {
							un.Append(*p);
							continue;
						}
						if (un.Length() > 3 && un[0] == m[0]) {
							if (un == m || un + NkString("s") == m || un + NkString("x") == m ||
								un + NkString("e") == m || un + NkString("es") == m)
								known = true;
							else if (Tight(un) == tight && d > 0) {
								d = 0;
								better = un;
							} else if (un.Length() > 4) {
								const uint32 q = Distance(m, un);
								if (q < d) {
									d = q;
									better = un;
								}
							}
						}
						un = NkString();
						if (!*p)
							break;
					}
				};
				List(kKnown);
				for (uint32 i = 0; i < NkTexPresetCount() && !known; ++i) {
					List(NkTexPresetAt(i).key);
					List(NkTexPresetAt(i).wordsKeys);
				}
				float32 c[3];
				return known || NkTexReadColor(m.CStr(), c) ? m : better;
			}

			bool Shade(const NkString &m) {
				return In(m, "fonce|clair|pale");
			}

			bool ModelOrMaterial(const NkString &m) {
				return NkTexNearestPreset(m.CStr()) != nullptr;
			}
		} // namespace

		bool NkTexAIEmptyWord(const char *word) {
			const NkString m(word);
			if (m.Length() < 3 || In(m, kEmpty))
				return true;
			bool digits = true;
			for (usize i = 0; i < m.Length(); ++i)
				digits = digits && m[i] >= '0' && m[i] <= '9';
			return digits;
		}

		NkString NkTexAIReadSentence(const char *sentence) {
			const NkString p = NkTexNormalize(sentence);
			if (NkTexMutationAI())
				return p;
			NkVector<NkString> w, between; // les mots, et ce qui suit chacun (espaces, virgules)
			NkString head, word, end;
			for (const char *s = p.CStr();; ++s) {
				if (*s && Letter(*s)) {
					if (end.Length() && w.Size()) {
						between.PushBack(end);
						end = NkString();
					} else if (end.Length()) {
						head = end;
						end = NkString();
					}
					word.Append(*s);
					continue;
				}
				if (word.Length()) {
					w.PushBack(word);
					word = NkString();
				}
				if (!*s)
					break;
				end.Append(*s);
			}
			between.PushBack(end);

			uint32 tools = 0;
			for (usize i = 0; i < w.Size(); ++i) {
				bool english = In(w[i], kTools);
				for (usize k = 0; k < sizeof(kEnglish) / sizeof(kEnglish[0]) && !english; ++k)
					english =
						Equals(w[i], kEnglish[k][0]) &&
						!In(w[i], "a|an|on|me|pale|large|fine|joints|no|to|in|it"); // ceux-la sont aussi du francais
				tools += english ? 1u : 0u;
			}
			if (tools >= 2) {
				for (usize i = 0; i < w.Size(); ++i)
					for (auto &a : kEnglish)
						if (Equals(w[i], a[0])) {
							w[i] = NkString(a[1]);
							break;
						}
				// l'adjectif vient avant en anglais : « fonce bleu bois » -> « bois bleu fonce »
				float32 c[3];
				auto Color = [&](const NkString &m) {
					// Le mot désigne-t-il une couleur ? Si oui, elle est lue dans c.
					return NkTexReadColor(m.CStr(), c);
				};
				auto Swap = [&](usize i) {
					const NkString t = w[i];
					w[i] = w[i + 1];
					w[i + 1] = t;
				};
				auto Paste = [&](usize i) {
					// Ce qui sépare les deux mots est-il une seule espace ?
					return between[i] == NkString(" ");
				};
				for (usize i = 0; i + 1 < w.Size(); ++i)
					if (Shade(w[i]) && Color(w[i + 1]) && Paste(i))
						Swap(i);
				for (usize i = 0; i + 1 < w.Size(); ++i)
					if (Color(w[i]) && Paste(i)) {
						if (ModelOrMaterial(w[i + 1]) && !Color(w[i + 1]))
							Swap(i);
						else if (i + 2 < w.Size() && Shade(w[i + 1]) && ModelOrMaterial(w[i + 2]) && !Color(w[i + 2]) &&
								 Paste(i + 1)) {
							Swap(i + 1);
							Swap(i);
						}
					}
			} else
				for (usize i = 0; i < w.Size(); ++i)
					w[i] = Fix(w[i]);

			NkString o = head;
			for (usize i = 0; i < w.Size(); ++i) {
				o.Append(w[i]);
				if (i < between.Size())
					o.Append(between[i]);
			}
			return o;
		}

		bool NkTexAIImpossible(const char *sentence, NkString &what) {
			// Une texture se voit et se touche des yeux : ce qui releve des autres sens n'y est pas.
			static const char *const k[][2] = {
				{"sent|sente|sentir|odeur|odeurs|parfum|parfume|parfumee|senteur|pue|smell|smells|scent|scented",
				 "Une texture est une image : elle ne peut pas avoir d'odeur."},
				{"musique|sonore|chante|chanter|klaxonne|melodie|sound|music|entend|entendre",
				 "Une texture est une image : elle ne peut pas faire de son."},
				{"saveur|taste|tastes|manger", "Une texture est une image : elle ne peut pas avoir de goût."},
				// « boucle » n'y est pas : le tissu bouclé existe
				{"bouge|bouger|bougent|bougez|anime|animer|animee|animation|mouvement|video|defile|defiler|defilent|"
				 "clignote|clignoter|moving|animated|animate|blinking",
				 "Une texture est une image fixe : elle ne peut pas bouger toute seule."}};
			const NkString p = NkTexNormalize(sentence);
			NkString word;
			for (const char *s = p.CStr();; ++s) {
				if (*s && Letter(*s)) {
					word.Append(*s);
					continue;
				}
				for (auto &e : k)
					if (word.Length() && In(word, e[0])) {
						what = NkString(e[1]);
						return true;
					}
				word = NkString();
				if (!*s)
					return false;
			}
		}

		// ── REDIRE EN FRANCAIS ───────────────────────────────────────────────────
		void NkTexAINarrate(const NkVector<NkString> &commands, NkString &out) {
			auto Value = [](const NkString &l, const char *key) {
				NkString k(" ");
				k.Append(key);
				k.Append("=");
				const NkString::SizeType i = l.Find(k.CStr(), 0);
				NkString v;
				if (i == NkString::npos)
					return v;
				for (const char *s = l.CStr() + i + k.Length(); *s && *s != ' '; ++s)
					v.Append(*s);
				return v;
			};
			uint32 named = 0, others = 0;
			auto Say = [&](const char *a, const char *b = "", const char *c = "") {
				out.Append(named++ ? ", " : "");
				out.Append(a);
				out.Append(b);
				out.Append(c);
			};
			for (usize i = 0; i < commands.Size(); ++i) {
				const NkString &l = commands[i];
				NkString v, n;
				const char *s = l.CStr();
				for (; *s && *s != ' '; ++s)
					v.Append(*s);
				while (*s == ' ')
					++s;
				for (; *s && *s != ' '; ++s)
					n.Append(*s);
				if (Equals(v, "modele")) {
					const NkTexPreset *m = NkTexFindPreset(n.CStr());
					Say("départ du modèle « ", m ? m->title : n.CStr(), " »");
				} else if (Equals(v, "palette"))
					Say("couleurs changées");
				else if (Equals(v, "annuler"))
					Say("dernière modification annulée");
				else if (Equals(v, "retablir"))
					Say("modification rétablie");
				else if (Equals(v, "couche"))
					Say("couche « ", n.CStr(), " » posée");
				else if (Equals(v, "retirer"))
					Say("« ", n.CStr(), " » retiré");
				else if (Equals(v, "variante")) {
					static const struct {
							const char *key, *plus, *moins;
							float32 neutre;
					} k[] = {{"lumiere", "éclaircie", "assombrie", 1.f},
							 {"brillant", "plus brillante", "", 0.f},
							 {"mat", "plus mate", "", 0.f},
							 {"relief", "relief plus fort", "relief plus doux", 1.f},
							 {"taille", "motif plus gros", "motif plus fin", 1.f},
							 {"nombre", "plus d'éléments", "moins d'éléments", 1.f},
							 {"saturation", "couleurs plus vives", "couleurs plus ternes", 1.f},
							 {"teinte", "teinte tournée", "teinte tournée", 0.f},
							 {"chaleur", "plus chaude", "plus froide", 0.f},
							 {"graine", "autre tirage", "", -1.f}};

					for (auto &e : k) {
						const NkString x = Value(l, e.key);
						float32 f = 0.f;
						if (!x.Empty() && NkTexReadNumber(x.CStr(), f) && f != e.neutre)
							Say(f > e.neutre ? e.plus : e.moins);
					}
				} else if (Equals(v, "regler")) {
					NkString readable; // « avec_joint » : « joint »
					for (const char *q = n.StartsWith("avec_") ? n.CStr() + 5 : n.CStr(); *q; ++q)
						readable.Append(*q == '_' ? ' ' : *q);
					Say("réglage de « ", readable.CStr(), " »");
				} else
					++others;
			}
			if (others)
				Say(named ? "et le graphe ajusté" : "graphe ajusté");
		}

	} // namespace textures
} // namespace nkentseu
