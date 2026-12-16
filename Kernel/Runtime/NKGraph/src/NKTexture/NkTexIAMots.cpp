// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexIAMots.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// LES MOTS D'UN UTILISATEUR, AVANT TOUTE IA (15/12/2026). « une moquete », « an old rusty metal
// plate », « qui sent la vanille » : la phrase est normalisee, ses fautes d'une lettre corrigees
// vers un mot connu, ses mots anglais traduits (et remis dans l'ordre francais). Puis l'inverse :
// les commandes acceptees redites en francais, pour l'utilisateur.

#include "NKTexture/NkTexIA.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool Est(const NkString &a, const char *b) {
				return a == NkString(b);
			}
			/// `mot` est-il l'un des mots de « a|b|c » ?
			bool Dans(const NkString &mot, const char *liste) {
				const char *p = liste;
				while (*p) {
					const char *m = mot.CStr();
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
			const char *const kConnus = "brique|briques|joint|joints|planche|planches|lame|lames|rouille|rouillee|mousse|poussiere|salete|sale|sales|brillant|brillante|sombre|sombres|fonce|foncee|foncer|"
										"clair|claire|clairs|claires|mate|verni|vernis|epais|epaisse|relief|usure|usee|abime|abimee|rayure|rayures|fissure|fissures|craquele|craquelee|veine|veines|"
										"mouille|mouillee|humide|humidite|couleur|couleurs|texture|matiere|surface|annule|annuler|enleve|enlever|retire|retirer|supprime|ajoute|ajouter|"
										"rouge|blanc|blanche|bleue|bleu|verte|violet|violette|orange|jaune|marron|beige|grise|noire|rose|brun|brune|turquoise|bordeaux|"
										"gros|grosse|petit|petite|petits|petites|large|larges|terne|chaleureux|chaleureuse|froid|froide|comme|avant|plus|moins|deux|fois|avec|"
										"rendre|fonds|fond|carreaux|motif|motifs|lichen|neige|coulures|taches|tache|vieux|vieille|ancien|ancienne|lisse|rugueux|rugueuse";

			/// Des mots qui ne disent rien de l'image : ni a corriger, ni a signaler comme incompris.
			const char *const kVides = "un|une|le|la|les|l|de|des|du|d|a|au|aux|en|et|ou|avec|sans|sur|sous|dans|par|pour|que|qui|quoi|ce|cet|cette|ces|c|est|sont|etait|etre|il|elle|ils|elles|on|je|j|tu|me|moi|te|toi|se|s|"
									   "y|ne|n|pas|plus|moins|tres|trop|peu|bien|bon|bonne|assez|tout|toute|tous|toutes|meme|comme|mais|donc|alors|si|ca|cela|non|oui|stp|svp|merci|oups|"
									   "mets|met|mettre|mettez|fais|fait|faire|faites|rends|rend|rendre|donne|donner|pose|poser|ajoute|ajouter|cree|creer|genere|generer|change|changer|garde|garder|passe|veux|veut|voudrais|jveux|aimerais|faut|"
									   "truc|chose|quelque|genre|style|sorte|type|texture|matiere|surface|image|couleur|couleurs|motif|deux|trois|fois|mon|ma|mes|son|sa|ses|notre|nos|vieux|aspect|effet|petit|petits|grand|grande|mur|sol|plafond|dessus|dessous|"
									   "maintenant|encore|juste|seulement|plutot|possible|peux|peut|peu|vraiment|joli|jolie|beau|belle|nouveau|nouvelle|ici|la|voila|pareil|aussi|puis|ensuite|apres|avant|entre|chez|vers|ses|leur|leurs";

			/// L'anglais courant des matieres. Une phrase n'est traduite que si elle est en anglais (deux mots
			/// anglais au moins) : « or », « mat », « sale » et « pale » sont aussi du francais.
			const char *const kOutils = "the|an|of|with|make|for|and|to|in|it|please|is|this|some|want|give|add|put|my|more|very|too|less|i|from|into|remove|that|but|not|create";
			const char *const kAnglais[][2] = {
				{"a", "un"}, {"an", "un"}, {"the", "le"}, {"of", "de"}, {"with", "avec"}, {"and", "et"}, {"on", "sur"}, {"in", "en"}, {"for", "pour"}, {"to", "a"}, {"from", "de"}, {"without", "sans"}, {"no", "sans"},
				{"make", "fais"}, {"create", "cree"}, {"generate", "genere"}, {"give", "donne"}, {"add", "ajoute"}, {"put", "mets"}, {"remove", "enleve"}, {"delete", "enleve"}, {"undo", "annule"}, {"me", "moi"}, {"my", "mon"}, {"it", "le"}, {"this", "ce"},
				{"more", "plus"}, {"less", "moins"}, {"too", "trop"}, {"very", "tres"}, {"bit", "peu"}, {"completely", "completement"},
				{"dark", "fonce"}, {"darker", "fonce"}, {"light", "clair"}, {"lighter", "clair"}, {"bright", "clair"}, {"brighter", "clair"}, {"pale", "pale"},
				{"shiny", "brillant"}, {"glossy", "brillant"}, {"shinier", "brillant"}, {"polished", "poli"}, {"varnished", "verni"}, {"wet", "mouille"}, {"matte", "mat"}, {"matt", "mat"}, {"dry", "sec"}, {"dull", "terne"}, {"vivid", "vif"},
				{"old", "vieux"}, {"ancient", "ancien"}, {"aged", "vieux"}, {"worn", "use"}, {"dirty", "sale"}, {"dusty", "poussiereux"}, {"dust", "poussiere"}, {"rusty", "rouille"}, {"rusted", "rouille"}, {"rust", "rouille"}, {"mossy", "mousse"}, {"moss", "mousse"},
				{"snowy", "neige"}, {"scratched", "raye"}, {"scratches", "rayures"}, {"cracked", "craquele"}, {"cracks", "fissures"}, {"veins", "veines"}, {"stains", "taches"}, {"spots", "taches"}, {"rough", "rugueux"}, {"smooth", "lisse"},
				{"thick", "epais"}, {"thin", "fin"}, {"fine", "fin"}, {"coarse", "grossier"}, {"big", "gros"}, {"bigger", "gros"}, {"large", "gros"}, {"larger", "gros"}, {"small", "petit"}, {"smaller", "petit"}, {"warm", "chaud"}, {"warmer", "chaud"}, {"cold", "froid"}, {"colder", "froid"},
				{"wall", "mur"}, {"floor", "sol"}, {"wooden", "bois"}, {"wood", "bois"}, {"stone", "pierre"}, {"leather", "cuir"}, {"grass", "herbe"}, {"brick", "brique"}, {"fabric", "tissu"}, {"roof", "toit"}, {"joints", "joints"}, {"grout", "joint"}, {"planks", "planches"}, {"boards", "planches"}, {"tiles", "carreaux"}, {"stones", "pierres"}, {"bricks", "briques"}, {"threads", "fils"}, {"leaves", "feuilles"}, {"plate", "plaque"}, {"sheet", "plaque"}};

			bool Lettre(char c) {
				return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_';
			}
			/// « moquette » et « moquete » : pareils une fois les lettres doubles serrees.
			NkString Serre(const NkString &m) {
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
			NkString Corrige(const NkString &m) {
				if (m.Length() < 5 || Dans(m, kVides) || NkTexIAMotConnu(m.CStr())) // « chaud » n'est pas une faute pour « chaux »
					return m;
				const NkString serre = Serre(m);
				const uint32 permis = m.Length() >= 9 ? 2u : 1u;
				NkString mieux = m;
				uint32 d = permis + 1;
				bool connu = false;
				auto Liste = [&](const char *liste) {
					NkString un;
					for (const char *p = liste;; ++p) {
						if (*p && *p != '|') {
							un.Append(*p);
							continue;
						}
						if (un.Length() > 3 && un[0] == m[0]) {
							if (un == m || un + NkString("s") == m || un + NkString("x") == m || un + NkString("e") == m || un + NkString("es") == m)
								connu = true;
							else if (Serre(un) == serre && d > 0) {
								d = 0;
								mieux = un;
							} else if (un.Length() > 4) {
								const uint32 q = Distance(m, un);
								if (q < d) {
									d = q;
									mieux = un;
								}
							}
						}
						un = NkString();
						if (!*p)
							break;
					}
				};
				Liste(kConnus);
				for (uint32 i = 0; i < NkTexModeleCount() && !connu; ++i) {
					Liste(NkTexModeleAt(i).cle);
					Liste(NkTexModeleAt(i).motsCles);
				}
				float32 c[3];
				return connu || NkTexLireCouleur(m.CStr(), c) ? m : mieux;
			}
			bool Nuance(const NkString &m) {
				return Dans(m, "fonce|clair|pale");
			}
			bool ModeleOuMatiere(const NkString &m) {
				return NkTexModeleProche(m.CStr()) != nullptr;
			}
		} // namespace

		bool NkTexIAMotVide(const char *mot) {
			const NkString m(mot);
			if (m.Length() < 3 || Dans(m, kVides))
				return true;
			bool chiffres = true;
			for (usize i = 0; i < m.Length(); ++i)
				chiffres = chiffres && m[i] >= '0' && m[i] <= '9';
			return chiffres;
		}

		NkString NkTexIALirePhrase(const char *phrase) {
			const NkString p = NkTexNormalise(phrase);
			if (NkTexMutationIA())
				return p;
			NkVector<NkString> w, entre; // les mots, et ce qui suit chacun (espaces, virgules)
			NkString tete, mot, fin;
			for (const char *s = p.CStr();; ++s) {
				if (*s && Lettre(*s)) {
					if (fin.Length() && w.Size()) {
						entre.PushBack(fin);
						fin = NkString();
					} else if (fin.Length()) {
						tete = fin;
						fin = NkString();
					}
					mot.Append(*s);
					continue;
				}
				if (mot.Length()) {
					w.PushBack(mot);
					mot = NkString();
				}
				if (!*s)
					break;
				fin.Append(*s);
			}
			entre.PushBack(fin);

			uint32 outils = 0;
			for (usize i = 0; i < w.Size(); ++i) {
				bool anglais = Dans(w[i], kOutils);
				for (usize k = 0; k < sizeof(kAnglais) / sizeof(kAnglais[0]) && !anglais; ++k)
					anglais = Est(w[i], kAnglais[k][0]) && !Dans(w[i], "a|an|on|me|pale|large|fine|joints|no|to|in|it"); // ceux-la sont aussi du francais
				outils += anglais ? 1u : 0u;
			}
			if (outils >= 2) {
				for (usize i = 0; i < w.Size(); ++i)
					for (auto &a : kAnglais)
						if (Est(w[i], a[0])) {
							w[i] = NkString(a[1]);
							break;
						}
				// l'adjectif vient avant en anglais : « fonce bleu bois » -> « bois bleu fonce »
				float32 c[3];
				auto Couleur = [&](const NkString &m) { return NkTexLireCouleur(m.CStr(), c); };
				auto Echange = [&](usize i) {
					const NkString t = w[i];
					w[i] = w[i + 1];
					w[i + 1] = t;
				};
				auto Colle = [&](usize i) { return entre[i] == NkString(" "); };
				for (usize i = 0; i + 1 < w.Size(); ++i)
					if (Nuance(w[i]) && Couleur(w[i + 1]) && Colle(i))
						Echange(i);
				for (usize i = 0; i + 1 < w.Size(); ++i)
					if (Couleur(w[i]) && Colle(i)) {
						if (ModeleOuMatiere(w[i + 1]) && !Couleur(w[i + 1]))
							Echange(i);
						else if (i + 2 < w.Size() && Nuance(w[i + 1]) && ModeleOuMatiere(w[i + 2]) && !Couleur(w[i + 2]) && Colle(i + 1)) {
							Echange(i + 1);
							Echange(i);
						}
					}
			} else
				for (usize i = 0; i < w.Size(); ++i)
					w[i] = Corrige(w[i]);

			NkString o = tete;
			for (usize i = 0; i < w.Size(); ++i) {
				o.Append(w[i]);
				if (i < entre.Size())
					o.Append(entre[i]);
			}
			return o;
		}

		bool NkTexIAImpossible(const char *phrase, NkString &quoi) {
			// Une texture se voit et se touche des yeux : ce qui releve des autres sens n'y est pas.
			static const char *const k[][2] = {
				{"sent|sente|sentir|odeur|odeurs|parfum|parfume|parfumee|senteur|pue|smell|smells|scent|scented", "Une texture est une image : elle ne peut pas avoir d'odeur."},
				{"musique|sonore|chante|chanter|klaxonne|melodie|sound|music|entend|entendre", "Une texture est une image : elle ne peut pas faire de son."},
				{"saveur|taste|tastes|manger", "Une texture est une image : elle ne peut pas avoir de goût."},
				// « boucle » n'y est pas : le tissu bouclé existe
				{"bouge|bouger|bougent|bougez|anime|animer|animee|animation|mouvement|video|defile|defiler|defilent|clignote|clignoter|moving|animated|animate|blinking", "Une texture est une image fixe : elle ne peut pas bouger toute seule."}};
			const NkString p = NkTexNormalise(phrase);
			NkString mot;
			for (const char *s = p.CStr();; ++s) {
				if (*s && Lettre(*s)) {
					mot.Append(*s);
					continue;
				}
				for (auto &e : k)
					if (mot.Length() && Dans(mot, e[0])) {
						quoi = NkString(e[1]);
						return true;
					}
				mot = NkString();
				if (!*s)
					return false;
			}
		}

		// ── REDIRE EN FRANCAIS ───────────────────────────────────────────────────
		void NkTexIARaconter(const NkVector<NkString> &commandes, NkString &out) {
			auto Valeur = [](const NkString &l, const char *cle) {
				NkString k(" ");
				k.Append(cle);
				k.Append("=");
				const NkString::SizeType i = l.Find(k.CStr(), 0);
				NkString v;
				if (i == NkString::npos)
					return v;
				for (const char *s = l.CStr() + i + k.Length(); *s && *s != ' '; ++s)
					v.Append(*s);
				return v;
			};
			uint32 dits = 0, autres = 0;
			auto Dis = [&](const char *a, const char *b = "", const char *c = "") {
				out.Append(dits++ ? ", " : "");
				out.Append(a);
				out.Append(b);
				out.Append(c);
			};
			for (usize i = 0; i < commandes.Size(); ++i) {
				const NkString &l = commandes[i];
				NkString v, n;
				const char *s = l.CStr();
				for (; *s && *s != ' '; ++s)
					v.Append(*s);
				while (*s == ' ')
					++s;
				for (; *s && *s != ' '; ++s)
					n.Append(*s);
				if (Est(v, "modele")) {
					const NkTexModele *m = NkTexTrouveModele(n.CStr());
					Dis("départ du modèle « ", m ? m->titre : n.CStr(), " »");
				} else if (Est(v, "palette"))
					Dis("couleurs changées");
				else if (Est(v, "annuler"))
					Dis("dernière modification annulée");
				else if (Est(v, "retablir"))
					Dis("modification rétablie");
				else if (Est(v, "couche"))
					Dis("couche « ", n.CStr(), " » posée");
				else if (Est(v, "retirer"))
					Dis("« ", n.CStr(), " » retiré");
				else if (Est(v, "variante")) {
					static const struct {
							const char *cle, *plus, *moins;
							float32 neutre;
					} k[] = {{"lumiere", "éclaircie", "assombrie", 1.f}, {"brillant", "plus brillante", "", 0.f}, {"mat", "plus mate", "", 0.f}, {"relief", "relief plus fort", "relief plus doux", 1.f}, {"taille", "motif plus gros", "motif plus fin", 1.f}, {"nombre", "plus d'éléments", "moins d'éléments", 1.f}, {"saturation", "couleurs plus vives", "couleurs plus ternes", 1.f}, {"teinte", "teinte tournée", "teinte tournée", 0.f}, {"chaleur", "plus chaude", "plus froide", 0.f}, {"graine", "autre tirage", "", -1.f}};
					for (auto &e : k) {
						const NkString x = Valeur(l, e.cle);
						float32 f = 0.f;
						if (!x.Empty() && NkTexLireNombre(x.CStr(), f) && f != e.neutre)
							Dis(f > e.neutre ? e.plus : e.moins);
					}
				} else if (Est(v, "regler")) {
					NkString lisible; // « avec_joint » : « joint »
					for (const char *q = n.StartsWith("avec_") ? n.CStr() + 5 : n.CStr(); *q; ++q)
						lisible.Append(*q == '_' ? ' ' : *q);
					Dis("réglage de « ", lisible.CStr(), " »");
				}
				else
					++autres;
			}
			if (autres)
				Dis(dits ? "et le graphe ajusté" : "graphe ajusté");
		}

	} // namespace textures
} // namespace nkentseu
