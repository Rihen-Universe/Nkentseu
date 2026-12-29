// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexTools.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Les outils d'un modele de langage sur une matiere (voir NkTexTools.h). La lecture de ce qu'un
// modele ecrit au lieu d'appeler est dans NkTexTextTools.cpp.

#include "NKTexture/NkTexTools.h"
#include "NKTexture/NkTexStack.h"

#include "NKConverse/NkConverseJson.h" // un en-tete seul : ni reseau, ni bibliotheque
#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sRefusalSwallowed = false;

			const NkTexTool kTools[] =
				{
					{"voir_graphe",
					 "Lire le graphe de la matière : ses nœuds, leurs réglages, ce qui les relie. Avec « noeud » : ce "
					 "nœud ou cette couche en détail.",
					 R"({"type":"object","properties":{"noeud":{"type":"string","description":"le nom d'un noeud ou d'une couche ; vide : tout"}}})",
					 R"({"noeud":"briques"})", "lire|voir|lire_graphe|get_graph", true},
					{"catalogue",
					 "Les types de nœuds qu'on peut créer. Avec « type » : ses prises, ses réglages et leurs bornes. "
					 "Avec « famille » : à quoi sert chacun des siens.",
					 R"({"type":"object","properties":{"type":{"type":"string","description":"un type de noeud, par exemple bruit ; vide : la liste"},"famille":{"type":"string","description":"par exemple Relief"}}})",
					 R"({"type":"bruit"})", "noeuds|types|lister_noeuds|decrire", true},
					{"bibliotheque",
					 "Les matières toutes faites d'où partir (bois, briques, cuir, pierre...). « mots » : les plus "
					 "proches d'abord.",
					 R"({"type":"object","properties":{"mots":{"type":"string"}}})", R"({"mots":"mur ancien"})",
					 "modeles|library|matieres", true},
					{"partir_de",
					 "Recommencer la matière à partir d'une matière de la bibliothèque, ou de « vierge » (gris uni). "
					 "Remplace tout le graphe.",
					 R"({"type":"object","properties":{"matiere":{"type":"string","description":"une cle de la bibliotheque, ou vierge"}},"required":["matiere"]})",
					 R"({"matiere":"briques"})", "modele|choisir_matiere|commencer|charger_matiere", true},
					{"creer_noeud",
					 "Ajouter un nœud, le régler et le relier d'un coup. « entrees » : ce qui l'alimente. « vers » : "
					 "la prise qu'il alimente, par exemple sortie.couleur.",
					 R"({"type":"object","properties":{"type":{"type":"string"},"nom":{"type":"string"},"reglages":{"type":"object"},"entrees":{"type":"object","description":"prise -> noeud.sortie, ou un nombre"},"vers":{"type":"array","items":{"type":"string"}}},"required":["type"]})",
					 R"({"type":"rampe","nom":"teinte","reglages":{"arrets":"0 #3b2517; 1 #a57a52"},"entrees":{"entree":"grain.valeur"},"vers":["sortie.couleur"]})",
					 "ajouter_noeud|ajouter|create_node|add_node", true},
					{"relier",
					 "Brancher la sortie d'un nœud sur l'entrée d'un autre. Ce qui y était branché est remplacé.",
					 R"({"type":"object","properties":{"de":{"type":"string","description":"noeud.sortie"},"vers":{"type":"string","description":"noeud.entree"}},"required":["de","vers"]})",
					 R"({"de":"grain.valeur","vers":"teinte.entree"})", "connecter|lier|brancher|connect", true},
					{"couper", "Débrancher une entrée.",
					 R"({"type":"object","properties":{"vers":{"type":"string","description":"noeud.entree"}},"required":["vers"]})",
					 R"({"vers":"teinte.entree"})", "delier|debrancher|disconnect", false},
					{"regler", "Changer des réglages d'un nœud.",
					 R"({"type":"object","properties":{"noeud":{"type":"string"},"reglages":{"type":"object","description":"reglage -> valeur"}},"required":["noeud","reglages"]})",
					 R"({"noeud":"briques","reglages":{"colonnes":8,"joint":0.05}})",
					 "modifier_noeud|modifier|changer_reglage|set", true},
					{"retirer",
					 "Enlever un nœud, ou une couche entière par son nom. Ce qui l'alimentait est rebranché.",
					 R"({"type":"object","properties":{"nom":{"type":"string"}},"required":["nom"]})",
					 R"({"nom":"mousse"})", "supprimer|enlever|oter_couche|retirer_couche|retirer_noeud|remove", true},
					{"poser_couche",
					 "Ajouter une matière par-dessus (rouille, mousse, saleté, rayures, joints). « matiere » : une "
					 "matière de la bibliothèque ; sinon « motif » et « couleur ». Redire une couche la refait.",
					 R"({"type":"object","properties":{"nom":{"type":"string"},"matiere":{"type":"string"},"motif":{"type":"string"},"couleur":{"type":"string"},"quantite":{"type":"number","description":"part couverte, 0.01 a 1"},"echelle":{"type":"number","description":"1 a 256 ; grand : fin"},"opacite":{"type":"number"},"rugosite":{"type":"number"},"metal":{"type":"number"},"relief":{"type":"number","description":"-1 creuse, 1 en relief"}},"required":["nom"]})",
					 R"({"nom":"rouille","motif":"taches","couleur":"#8a4520","quantite":0.3})",
					 "couche|ajouter_couche|add_layer", true},
					{"voir_calques",
					 "Lire la pile de calques, du haut vers le bas : leur genre, leur opacité, leurs mélanges par "
					 "carte, leur masque, leur dossier.",
					 R"({"type":"object","properties":{}})", "{}", "calques|lire_calques|pile|layers|list_layers",
					 false},
					{"ajouter_calque", "Ajouter un calque tout en haut de la pile. « genre » : matiere (de la bibliothèque), couleur, image, motif, ou reglage (un filtre posé sur ce qu'il y a dessous). « copie_de » : dupliquer un calque.", R"({"type":"object","properties":{"genre":{"type":"string","enum":["matiere","couleur","image","motif","reglage"]},"nom":{"type":"string"},"matiere":{"type":"string"},"couleur":{"type":"string"},"fichier":{"type":"string"},"motif":{"type":"string"},"filtre":{"type":"string","description":"teinte, niveaux, flou, inverser, seuil, rampe, mosaique, transformer"},"reglages":{"type":"object","description":"ceux du filtre : saturation, noir, rayon..."},"opacite":{"type":"number"},"mode":{"type":"string","description":"normal, multiplier, ecran, ajouter, soustraire, superposer, eclaircir, assombrir, difference, lumiere_douce"},"canaux":{"type":"array","items":{"type":"string"},"description":"couleur, rugosite, metal, hauteur, occlusion"},"masque":{"type":"string","description":"aretes, creux, relief, occlusion, taches, rayures..."},"quantite":{"type":"number","description":"part couverte par le masque, 0.01 a 1"},"sur":{"type":"string","description":"juste au-dessus de ce calque"},"dossier":{"type":"string"},"copie_de":{"type":"string"}},"required":["nom"]})",
					 R"({"genre":"matiere","nom":"Herbe","matiere":"herbe","masque":"creux","quantite":0.3})",
					 "nouveau_calque|creer_calque|new_layer|create_layer", false},
					{"regler_calque",
					 "Changer un calque, ou un dossier : le cacher, son opacité, son mode de mélange (« modes » : par "
					 "carte), ses cartes, sa couleur, son masque (« aucun » l'enlève), son nom.",
					 R"({"type":"object","properties":{"nom":{"type":"string"},"visible":{"type":"boolean"},"opacite":{"type":"number"},"mode":{"type":"string"},"modes":{"type":"object","description":"carte -> mode"},"canaux":{"type":"array","items":{"type":"string"}},"couleur":{"type":"string"},"rugosite":{"type":"number"},"metal":{"type":"number"},"relief":{"type":"number"},"masque":{"type":"string"},"quantite":{"type":"number"},"echelle":{"type":"number"},"inverse":{"type":"boolean"},"nouveau_nom":{"type":"string"}},"required":["nom"]})",
					 R"({"nom":"Mousse","opacite":0.6,"mode":"multiplier"})",
					 "modifier_calque|masquer_calque|set_layer|edit_layer", false},
					{"ranger_calque",
					 "Déplacer un calque ou un dossier : « sur » ou « sous » un autre, « geste » monter ou descendre, "
					 "ou « dossier » pour l'y mettre (« aucun » l'en sort).",
					 R"({"type":"object","properties":{"nom":{"type":"string"},"sur":{"type":"string"},"sous":{"type":"string"},"geste":{"type":"string","enum":["monter","descendre"]},"dossier":{"type":"string"}},"required":["nom"]})",
					 R"({"nom":"Mousse","dossier":"Usure"})",
					 "deplacer_calque|monter_calque|descendre_calque|move_layer", false},
					{"retirer_calque", "Enlever un calque, ou un dossier et tous ses calques.",
					 R"({"type":"object","properties":{"nom":{"type":"string"}},"required":["nom"]})",
					 R"({"nom":"Mousse"})", "supprimer_calque|enlever_calque|remove_layer|delete_layer", false},
					{"changer_couleurs",
					 "Donner une ou plusieurs couleurs à la matière, de la plus sombre à la plus claire. « noeud » : "
					 "seulement ce nœud ou cette couche.",
					 R"({"type":"object","properties":{"couleurs":{"type":"array","items":{"type":"string"}},"noeud":{"type":"string"}},"required":["couleurs"]})",
					 R"({"couleurs":["#1c2b4b","#86aed2"]})", "palette|couleurs|recolorer|set_colors", true},
					{"ajuster",
					 "Changer toute la matière d'un coup, ou un nœud. lumiere et saturation multiplient (1 : pareil, "
					 "0.7 : moins). teinte en degrés. chaleur de -1 (froid) à 1 (chaud). taille 2 : motif deux fois "
					 "plus gros. mat et brillant de 0 à 1. relief multiplie. graine : un autre tirage.",
					 R"({"type":"object","properties":{"noeud":{"type":"string"},"lumiere":{"type":"number"},"saturation":{"type":"number"},"teinte":{"type":"number"},"chaleur":{"type":"number"},"taille":{"type":"number"},"nombre":{"type":"number"},"mat":{"type":"number"},"brillant":{"type":"number"},"relief":{"type":"number"},"graine":{"type":"number"}}})",
					 R"({"lumiere":0.7,"chaleur":0.4})", "variante|varier|adjust", true},
					{"nommer", "Donner un titre à la matière, ou dire la taille réelle de sa tuile en mètres.",
					 R"({"type":"object","properties":{"titre":{"type":"string"},"tuile":{"type":"number"}}})",
					 R"({"titre":"Mur ancien"})", "titre|renommer", false},
					{"regarder",
					 "Regarder le résultat : couleurs, clarté, taille du motif, surface, relief, couture, ce qui a "
					 "changé. Avec « noeud » : l'image de ce seul nœud. À faire avant de répondre à une question sur "
					 "l'aspect, et après tes changements.",
					 R"({"type":"object","properties":{"noeud":{"type":"string"}}})", R"({})",
					 "voir_resultat|mesurer|look|apercu|voir_image", true},
					{"comparer", "Comparer la matière à celle du début de la demande.",
					 R"({"type":"object","properties":{}})", R"({})", "compare|difference", false},
					{"annuler",
					 "Défaire le dernier changement (le tien, ou celui de la demande d'avant). « etapes » : combien.",
					 R"({"type":"object","properties":{"etapes":{"type":"integer"}}})", R"({"etapes":1})",
					 "undo|defaire|revenir", true},
					{"retablir", "Refaire ce qui vient d'être annulé.",
					 R"({"type":"object","properties":{"etapes":{"type":"integer"}}})", R"({})", "redo|refaire", false},
					{"proposer_variantes",
					 "Montrer à l'utilisateur deux à quatre versions à choisir, sans toucher à la matière. Chaque "
					 "variante : un titre et des lignes de commande. Sans « variantes », NKCraft en fait lui-même.",
					 R"({"type":"object","properties":{"variantes":{"type":"array","items":{"type":"object","properties":{"titre":{"type":"string"},"commandes":{"type":"string"}}}},"nombre":{"type":"integer"}}})",
					 R"({"variantes":[{"titre":"plus vieille","commandes":"couche usure motif=usure couleur=beige quantite=0.4"},{"titre":"plus claire","commandes":"variante lumiere=1.3"}]})",
					 "variantes|propositions", false},
					{"choisir_variante", "Prendre une des variantes proposées.",
					 R"({"type":"object","properties":{"numero":{"type":"integer"}},"required":["numero"]})",
					 R"({"numero":2})", "prendre_variante", false},
					{"poser_sur_objet",
					 "Habiller un objet de la scène avec la matière. Sans « objet » : celui qui est choisi.",
					 R"({"type":"object","properties":{"objet":{"type":"string"}}})", R"({})", "appliquer|apply|poser",
					 false},
					{"enregistrer", "Enregistrer la matière et ses nœuds, là où l'application la range.",
					 R"({"type":"object","properties":{}})", R"({})", "save|sauver|sauvegarder", false},
					{"exporter", "Écrire les images de la matière (couleur, relief, surface, hauteur).",
					 R"({"type":"object","properties":{"taille":{"type":"integer","description":"pixels, 16 a 4096"}}})",
					 R"({"taille":1024})", "export", false},
					{"executer",
					 "Jouer des lignes de commande, quand un autre outil ne suffit pas. Une par ligne : ajouter type "
					 "nom reglage=valeur ; relier a.sortie -> b.entree ; regler nom reglage=valeur ; retirer nom ; "
					 "couche nom ... ; palette #.. #.. ; variante ... ; titre \"...\".",
					 R"({"type":"object","properties":{"commandes":{"type":"string"}},"required":["commandes"]})",
					 R"({"commandes":"regler briques colonnes=8\nvariante lumiere=0.8"})", "commande|commandes|run",
					 false},
			};
			constexpr uint32 kCount = (uint32)(sizeof(kTools) / sizeof(kTools[0]));

			void Append(NkString &s, const char *a, const char *b = "", const char *c = "", const char *d = "",
						const char *e = "") {
				s.Append(a);
				s.Append(b);
				s.Append(c);
				s.Append(d);
				s.Append(e);
			}

			NkString Ent(int32 v) {
				char b[16];
				NkSnprintf(b, sizeof(b), "%d", (int)v);
				return NkString(b);
			}

			bool Equals(const NkString &a, const char *b) {
				return a == NkString(b);
			}

			/// Le mot est-il dans « a|b|c » ?
			bool In(const char *list, const NkString &word) {
				const char *p = list;
				while (*p) {
					usize i = 0;
					while (i < word.Length() && p[i] == word[i] && p[i] && p[i] != '|')
						++i;
					if (i == word.Length() && i > 0 && (!p[i] || p[i] == '|'))
						return true;
					while (*p && *p != '|')
						++p;
					if (*p)
						++p;
				}
				return false;
			}

			/// Un nom de noeud, ou « noeud.prise », tel que les commandes le prennent : rien d'autre n'y entre.
			NkString Ref(const NkString &s) {
				const NkString n = NkTexNormalize(s.CStr());
				NkString o;
				for (usize i = 0; i < n.Length(); ++i) {
					const char c = n[i];
					if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '.')
						o.Append(c);
					else if (!o.Empty())
						o.Append('_');
				}
				while (!o.Empty() && (o[o.Length() - 1] == '_' || o[o.Length() - 1] == '.'))
					o.PopBack();
				return o;
			}

			NkString Between(const NkString &v) {
				NkString o("\"");
				for (usize i = 0; i < v.Length(); ++i)
					o.Append(v[i] == '"' ? '\'' : (v[i] == '\n' || v[i] == '\r' || v[i] == '\t') ? ' ' : v[i]);
				o.Append('"');
				return o;
			}

			/// Une valeur, entre guillemets des qu'elle n'est pas un mot : elle ne peut pas ouvrir une seconde
			/// commande.
			NkString Cited(const NkString &v) {
				bool bare = !v.Empty();
				for (usize i = 0; i < v.Length() && bare; ++i) {
					const char c = v[i];
					bare = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' ||
						   c == '_' || c == '-' || c == '#';
				}
				return bare ? v : Between(v);
			}

			bool Path(const NkString &v) {
				for (usize i = 0; i < v.Length(); ++i)
					if (v[i] == '/' || v[i] == '\\' || (v[i] == ':' && i == 1))
						return true;
				const NkString n = NkTexNormalize(v.CStr());
				return n.EndsWith(".png") || n.EndsWith(".jpg") || n.EndsWith(".jpeg") || n.EndsWith(".bmp") ||
					   n.EndsWith(".tga") || n.EndsWith(".webp") || n.EndsWith(".hdr");
			}
		} // namespace

		void NkTexMutationSwallowedRefusal(bool active) {
			sRefusalSwallowed = active;
		}

		uint32 NkTexToolCount() {
			return kCount;
		}

		const NkTexTool &NkTexToolAt(uint32 i) {
			return kTools[i < kCount ? i : 0];
		}

		const NkTexTool *NkTexFindTool(const char *name) {
			NkString n = NkTexNormalize(name ? name : "");
			for (usize i = 0; i < n.Length(); ++i)
				if (n[i] == ' ' || n[i] == '-')
					n[i] = '_';
			for (const NkTexTool &o : kTools)
				if (n == NkString(o.name))
					return &o;
			for (const NkTexTool &o : kTools)
				if (In(o.alias, n))
					return &o;
			return nullptr;
		}

		// ── LES ARGUMENTS ────────────────────────────────────────────────────────
		struct NkTexArguments {
				converse::NkJsonDoc j;

				bool Read(const char *t, NkString &error) {
					NkString s(t ? t : "");
					s.Trim();
					if (s.Empty())
						s = NkString("{}");
					if (!j.Read(s, &error) && !j.Read(NkTexRepairJson(s.CStr())))
						return false;
					if (j.IsString(j.Root())) { // un objet range dans une chaine : des modeles le font
						const NkString d = j.Text(j.Root());
						if (!j.Read(d, &error) && !j.Read(NkTexRepairJson(d.CStr())))
							return false;
					}
					if (!j.IsObject(j.Root())) {
						error = NkString("il faut un objet");
						return false;
					}
					return true;
				}

				/// Le premier de « a|b|c » qui est la, quelle que soit sa casse ; -1 sinon.
				int32 Find(const char *names) const {
					const int32 r = j.Root();
					for (uint32 k = 0; k < j.Size(r); ++k)
						if (In(names, NkTexNormalize(j.Key(r, k))))
							return j.Element(r, k);
					return -1;
				}

				NkString Text(const char *names) const {
					NkString t = Value(Find(names));
					t.Trim();
					return t;
				}

				/// Une valeur en texte de commande. Une liste de couleurs devient une rampe.
				NkString Value(int32 i) const {
					if (i < 0)
						return NkString();
					if (j.KindOf(i) == converse::NkJsonDoc::NK_JsonDoc_Boolean)
						return NkString(j.Boolean(i) ? "1" : "0");
					if (j.IsArray(i)) {
						const uint32 n = j.Size(i);
						NkString o;
						for (uint32 k = 0; k < n; ++k) {
							const int32 e = j.Element(i, k);
							NkString v = j.Text(e);
							NkString t;
							if (j.IsObject(e)) {
								v = j.TextOf(e, "couleur", j.TextOf(e, "color").CStr());
								t = j.TextOf(e, "t", j.TextOf(e, "position", j.TextOf(e, "pos").CStr()).CStr());
							} else if (j.IsArray(e)) {
								t = j.Text(j.Element(e, 0));
								v = j.Text(j.Element(e, 1));
							}
							float32 c[3];
							if (t.Empty() && NkTexReadColor(v.CStr(), c))
								t = NkTexWriteNumber(n > 1 ? (float32)k / (float32)(n - 1) : 0.f);
							Append(o, k ? "; " : "", t.CStr(), t.Empty() ? "" : " ", v.CStr());
						}
						return o;
					}
					return j.Text(i);
				}
		};

		// ── REFUSER, JOUER ───────────────────────────────────────────────────────
		bool NkTexTooling::Reject(NkTexEffect &e, const NkTexTool *o, const NkString &why) {
			e.ok = e.change = false;
			if (sRefusalSwallowed) {
				e.ok = true;
				e.text = NkString("fait");
				e.line = NkString("Fait");
				return true;
			}
			e.pattern = why;
			e.text = NkString("REFUSÉ, rien n'a changé : ") + why;
			if (why.Find("la delier d'abord", 0) !=
				NkString::npos) // le document parle en commandes, le modele en outils
				e.text =
					e.text + NkString("\nAvec les outils : couper {\"vers\":\"noeud.entree\"} puis regler ; ou ajuster "
									  "{\"brillant\":0.3}, {\"mat\":0.3}, {\"relief\":2}, qui gardent le lien.");
			if (o)
				Append(e.text, "\nExemple juste pour ", o->name, " : ", o->example);
			e.line = NkString("Refusé : ");
			usize n = 0;
			const char *p = why.CStr();
			while (p[n] && p[n] != '\n' && n < 140u)
				++n;
			while (n > 0 && ((uint8)p[n] & 0xC0u) == 0x80u) // ne pas couper une lettre accentuee
				--n;
			e.line.Append(p, n);
			if (p[n] && p[n] != '\n')
				e.line.Append("…");
			return true;
		}

		bool NkTexTooling::Apply(const NkString &lines, const NkString &line, NkTexEffect &e) {
			NkString before, after, r;
			mA.doc.Write(before);
			if (mA.doc.ExecuteText(lines.CStr(), r, true)) {
				mA.SyncCanvas();
				// « ligne 3 : » ne dit rien a qui a appele un outil
				const NkString::SizeType two = r.StartsWith("ligne ") ? r.Find(" : ", 0) : NkString::npos;
				return Reject(e, nullptr, two == NkString::npos ? r : NkString(r.CStr() + two + 3));
			}
			mA.doc.Write(after);
			mA.SyncCanvas();
			e.ok = true;
			e.change = !(before == after);
			e.line = line;
			if (!e.change) {
				mA.doc.Undo(); // un cran vide ne se garde pas
				mA.SyncCanvas();
				e.text = NkString("accepté, mais rien n'a changé : c'était déjà ainsi.");
				e.line.Append(" (déjà ainsi)");
			} else
				e.text = NkString("fait.");
			return true;
		}

		void NkTexTooling::Begin() {
			mStart = mA.doc.Graph();
			mTileStart = mA.doc.Tile();
			mVersionStart = mA.doc.Version();
		}

		// ── LE GRAPHE, EN TEXTE ──────────────────────────────────────────────────
		void NkTexTooling::Problems(NkString &o) {
			NkString r;
			if (mA.doc.Execute("erreurs", r) && !(r == NkString("aucune erreur")) && !r.Empty())
				Append(o, "\nÀ vérifier : ", r.CStr());
		}

		void NkTexTooling::ViewGraph(const NkString &node, NkTexEffect &e) {
			const NkTexDocument &d = mA.doc;
			e.ok = true;
			e.line = NkString("Lecture du graphe");
			if (node.Empty()) {
				Append(e.text, "« ", d.Title().CStr(), " », tuile de ", NkTexWriteNumber(d.Tile()).CStr(),
					   " m. Un nœud par ligne :\n");
				NkTexAIDescribe(d, e.text);
				Problems(e.text);
				return;
			}
			const NkString name = Ref(node);
			NkString single = name;
			const NkString::SizeType point = name.Find(".", 0);
			if (point != NkString::npos)
				single = NkString(name.CStr(), (usize)point);
			NkString t;
			d.Write(t, false);
			const graph::NkNode *n = d.Graph().Find(d.FindNode(single.CStr()));
			NkString seen;
			const NkString prefix = single + NkString("_"), word1 = NkString(" ") + single + NkString("."),
						   word2 = NkString(" ") + prefix, word3 = NkString(" ") + single + NkString(" "),
						   word4 = NkString(" ") + single + NkString("\n");
			for (const char *p = t.CStr();
				 *p;) { // les lignes du document qui le nomment, lui ou les noeuds de sa couche
				NkString l;
				while (*p && *p != '\n')
					l.Append(*p++);
				if (*p)
					++p;
				const NkString c = l + NkString("\n");
				if (c.Find(word1.CStr(), 0) != NkString::npos || c.Find(word2.CStr(), 0) != NkString::npos ||
					c.Find(word3.CStr(), 0) != NkString::npos || c.Find(word4.CStr(), 0) != NkString::npos)
					seen.Append(c);
			}
			if (seen.Empty()) {
				NkString q("pas de nœud ni de couche « ");
				Append(q, node.CStr(), " ». Les nœuds : ");
				bool first = true;
				for (uint32 i = 0; i < d.Graph().RawNodeCount(); ++i)
					if (const graph::NkNode *k = d.Graph().RawNodeAt(i); k && k->alive) {
						Append(q, first ? "" : ", ", k->label.CStr());
						first = false;
					}
				Reject(e, nullptr, q);
				return;
			}
			e.line = NkString("Lecture de « ") + single + NkString(" »");
			Append(e.text, seen.CStr());
			if (n) {
				NkString f;
				if (NkTexKindSheet(n->type.CStr(), f))
					Append(e.text, "Ce type de nœud :\n", f.CStr());
			}
		}

		// ── REGARDER, COMPARER, PROPOSER ─────────────────────────────────────────
		void NkTexTooling::Add(const graph::NkNodeGraph &g, float32 tile, const char *title) {
			mViews.PushBack(View());
			View &v = mViews[mViews.Size() - 1];
			v.graph = g;
			v.tile = tile;
			v.title = NkString(title);
		}

		bool NkTexTooling::Look(const NkTexArguments &a, NkTexEffect &e) {
			mNode = Ref(a.Text("noeud|nom|node"));
			if (!mNode.Empty() && !Equals(mNode, "sortie") && mA.doc.FindNode(mNode.CStr()) == graph::NK_NODE_INVALID) {
				ViewGraph(mNode, e); // le refus et la liste des noeuds
				if (e.ok) {			 // une couche : elle se regarde dans la matiere entiere
					e = NkTexEffect();
					mNode = NkString();
				} else
					return true;
			}
			if (Equals(mNode, "sortie"))
				mNode = NkString();
			mCategory = Category::NK_Category_Look;
			mVersionInProgress = mA.doc.Version();
			Add(mA.doc.Graph(), mA.doc.Tile());
			return false;
		}

		bool NkTexTooling::Compare(const NkTexArguments &, NkTexEffect &e) {
			if (mA.doc.Version() == mVersionStart) {
				e.ok = true;
				e.text = NkString("Rien n'a encore changé depuis le début de la demande.");
				e.line = NkString("Comparaison avec le départ : rien n'a changé");
				return true;
			}
			mCategory = Category::NK_Category_Compare;
			mVersionInProgress = mA.doc.Version();
			Add(mStart, mTileStart);
			Add(mA.doc.Graph(), mA.doc.Tile());
			return false;
		}

		bool NkTexTooling::Variants(const NkTexArguments &a, NkTexEffect &e) {
			static const char *const kAuto[][2] = {{"plus claire", "variante lumiere=1.35"},
												   {"plus sombre", "variante lumiere=0.6"},
												   {"plus chaude", "variante chaleur=0.7 saturation=1.1"},
												   {"un autre tirage", "variante graine=11"}};
			NkVector<NkTexProposal> p;
			const int32 l = a.Find("variantes|propositions|versions");
			for (uint32 i = 0; i < a.j.Size(l) && i < 4u; ++i) {
				const int32 v = a.j.Element(l, i);
				NkTexProposal q;
				q.title = a.j.TextOf(v, "titre", a.j.TextOf(v, "nom").CStr());
				const int32 c =
					a.j.Member(v, "commandes") >= 0 ? a.j.Member(v, "commandes") : a.j.Member(v, "commande");
				if (a.j.IsArray(c))
					for (uint32 k = 0; k < a.j.Size(c); ++k)
						Append(q.commands, a.j.Text(a.j.Element(c, k)).CStr(), "\n");
				else
					q.commands = a.j.Text(c, a.j.IsString(v) ? a.j.Text(v).CStr() : "");
				p.PushBack(q);
			}
			if (p.Empty()) {
				float32 n = 4.f;
				(void)NkTexReadNumber(a.Text("nombre|combien").CStr(), n);
				for (int32 i = 0; i < 4 && i < (int32)n; ++i) {
					NkTexProposal q;
					q.title = NkString(kAuto[i][0]);
					q.commands = NkString(kAuto[i][1]);
					p.PushBack(q);
				}
			}
			NkString refusal;
			mA.proposals.Clear();
			mCategory = Category::NK_Category_Variants;
			mVersionInProgress = mA.doc.Version();
			Add(mA.doc.Graph(), mA.doc.Tile());
			for (usize i = 0; i < p.Size(); ++i) {
				NkTexDocument trial;
				NkString t, r;
				mA.doc.Write(t);
				(void)trial.Read(t.CStr());
				NkVector<NkString> lines;
				NkString prose, l2;
				NkTexAIParseAnswer(trial, p[i].commands.CStr(), lines, prose);
				for (usize k = 0; k < lines.Size(); ++k)
					Append(l2, lines[k].CStr(), "\n");
				if (p[i].title.Empty())
					p[i].title = NkString("variante ") + Ent((int32)i + 1);
				if (l2.Empty() || Forbidden(l2, r) || trial.ExecuteText(l2.CStr(), r, true)) {
					Append(refusal, "« ", p[i].title.CStr(), " » : ", l2.Empty() ? "aucune commande lisible" : r.CStr(),
						   "\n");
					continue;
				}
				trial.Write(p[i].document);
				mA.proposals.PushBack(p[i]);
				Add(trial.Graph(), trial.Tile(), p[i].title.CStr());
			}
			if (mA.proposals.Empty()) {
				mViews.Clear();
				return Reject(e, NkTexFindTool("proposer_variantes"), refusal);
			}
			e.text = refusal.Empty() ? NkString() : NkString("Écartées : ") + refusal;
			return false;
		}

		void NkTexTooling::Compute() {
			if (!mFolder.Empty()) { // des images a ecrire, depuis une copie de la matiere
				NkTexDocument d;
				mError = NkString();
				mWritten = d.Read(mTextCopy.CStr(), &mError) && d.ExportToFolder(mFolder.CStr(), mSize, mError) &&
						   (!host.Bake || host.Bake(d.exported.base, mError));
				mExport = d.exported;
				mExport.baked = mWritten && host.Bake;
				return;
			}
			mImage = NkString();
			mNodeSeen = false;
			for (usize i = 0; i < mViews.Size(); ++i) {
				View &v = mViews[i];
				mMemory.tileM = v.tile;
				v.ok = mMemory.Compute(v.graph, 256, v.maps, &v.error, !mNode.Empty());
				if (!v.ok)
					continue;
				NkTexMeasure(v.maps, v.measures);
				if (mNode.Empty())
					continue;
				// un noeud seul : son image prend la place de la couleur
				for (uint32 k = 0; k < v.graph.RawNodeCount(); ++k) {
					const graph::NkNode *n = v.graph.RawNodeAt(k);
					const NkTexImage *im = n && n->alive && Ref(n->label) == mNode ? mMemory.ImageOf(n->id) : nullptr;
					if (!im || !im->Valid())
						continue;
					NkTexMaps c = v.maps;
					c.color.Create(im->w, im->h, 3);
					for (int32 y = 0; y < im->h; ++y)
						for (int32 x = 0; x < im->w; ++x)
							for (int32 q = 0; q < 3; ++q)
								c.color.px[(usize)((y * im->w + x) * 3 + q)] = im->Channel(x, y, q);
					NkTexMeasure(c, mMeasuresNode);
					mNodeSeen = true;
					if (images)
						(void)NkTexPngBase64(c.color, mImage);
				}
			}
			if (!images || !mImage.Empty() || mViews.Empty() || !mViews[mViews.Size() - 1].ok)
				return;
			NkTexImage p;
			if (mCategory ==
				Category::NK_Category_Variants) { // la matiere de maintenant, puis les variantes, de gauche a droite
				p.Create((int32)mViews.Size() * 200, 196, 3);
				for (usize i = 0; i < p.px.Size(); ++i)
					p.px[i] = 1.f;
				for (usize i = 0; i < mViews.Size(); ++i) {
					NkTexImage t;
					if (!mViews[i].ok || !NkTexRepeat(mViews[i].maps.color, 196, 1, t))
						continue;
					for (int32 y = 0; y < 196; ++y)
						for (int32 x = 0; x < 196; ++x)
							for (int32 k = 0; k < 3; ++k) {
								const float32 q = t.Channel(x, y, k);
								p.px[(usize)((y * p.w + (int32)i * 200 + x) * 3 + k)] = NkTexToSRGB(q < 0.f	  ? 0.f
																									: q > 1.f ? 1.f
																											  : q);
							}
				}
			} else if (!NkTexSheet(mViews[mViews.Size() - 1].maps,
								   mCategory == Category::NK_Category_Compare && mViews[0].ok ? &mViews[0].maps
																							  : nullptr,
								   256, p))
				return;
			(void)NkTexPngBase64(p, mImage);
		}

		bool NkTexTooling::Gesture(NkTexEffect &e) {
			NkString r;
			bool ok = false;
			if (Equals(mGesture.CStr(), "poser_sur_objet")) {
				ok = mA.doc.Execute(
					(NkString("appliquer") + (mObject.Empty() ? NkString() : NkString(" ") + Cited(mObject))).CStr(),
					r);
				e.line = NkString("Matière posée sur ") +
						 (mObject.Empty() ? NkString("l'objet choisi") : NkString("« ") + mObject + NkString(" »"));
			} else if (Equals(mGesture.CStr(), "enregistrer")) {
				ok = !mA.path.Empty() ? mA.Save(mA.path.CStr()) : host.Save && host.Save(host.data, mA, r);
				if (!mA.path.Empty() && r.Empty())
					r = mA.message;
				if (!ok && r.Empty())
					r = NkString("cette matière n'a pas encore de fichier : l'utilisateur choisit où, avec le bouton "
								 "Enregistrer.");
				e.line = NkString("Matière enregistrée");
			} else {
				ok = host.ExportToFolder && host.ExportToFolder(host.data, mA, mSize, r);
				if (!ok && r.Empty())
					r = NkString("l'utilisateur choisit le dossier, avec le bouton Exporter les images.");
				e.line = NkString("Images exportées");
			}
			if (!ok)
				return Reject(e, nullptr, r);
			e.ok = true;
			e.text = r.Empty() ? NkString("fait.") : r;
			return true;
		}

		void NkTexTooling::Conclude(NkTexEffect &e) {
			if (!mFolder.Empty()) {
				mFolder = mTextCopy = NkString();
				if (!mWritten) {
					(void)Reject(e, nullptr, mError);
					return;
				}
				if (mA.doc.Version() ==
					mVersionCopy) { // sinon la main a change la matiere : le geste refait ses images
					mA.doc.exported = mExport;
					mA.doc.exported.version = mVersionCopy;
				}
				(void)Gesture(e);
				return;
			}
			const View *v = mViews.Empty() ? nullptr : &mViews[mViews.Size() - 1];
			e.ok = v && v->ok;
			if (!e.ok) {
				const NkString error = v ? v->error : NkString("rien à regarder");
				mViews.Clear();
				mNode = NkString();
				(void)Reject(e, nullptr, NkString("l'image ne se calcule pas : ") + error);
				return;
			}
			e.image = mImage;
			if (mCategory == Category::NK_Category_Variants) {
				for (usize i = 0; i + 1 < mViews.Size() && i < mA.proposals.Size(); ++i) {
					NkTexProposal &p = mA.proposals[i];
					NkString d;
					if (mViews[i + 1].ok) {
						p.image.From(mViews[i + 1].maps.color, true, 128);
						(void)NkTexTellChange(mViews[0].maps, mViews[0].measures, mViews[i + 1].maps,
											  mViews[i + 1].measures, d);
					}
					Append(e.text, Ent((int32)i + 1).CStr(), ". « ", p.title.CStr(), " » : ");
					Append(e.text, d.CStr(), "\n");
				}
				e.text.Append("L'utilisateur les voit et peut en choisir une. La matière n'a pas changé. Ne choisis "
							  "pas à sa place : dis-lui ce que tu proposes.");
				e.line = Ent((int32)mA.proposals.Size()) +
						 NkString(mA.proposals.Size() > 1u ? " variantes à choisir" : " variante à choisir");
			} else if (mCategory == Category::NK_Category_Compare) {
				e.text = NkString("Depuis le début de la demande : ");
				NkString d;
				if (mViews[0].ok)
					(void)NkTexTellChange(mViews[0].maps, mViews[0].measures, v->maps, v->measures, d);
				e.text.Append(d);
				e.line = NkString("Comparaison avec le départ : ") + d;
				e.text.Append("\nAvant : ");
				NkTexTellMeasures(mViews[0].measures, e.text);
				e.text.Append("\nMaintenant : ");
				NkTexTellMeasures(v->measures, e.text);
				if (!e.image.Empty())
					e.text.Append("\nL'image : en haut avant, en bas maintenant ; à gauche la tuile à plat, à droite "
								  "sur une boule.");
			} else if (!mNode.Empty() && mNodeSeen) {
				Append(e.text, "L'image du nœud « ", mNode.CStr(), " » seul. ");
				NkString m;
				NkTexTellMeasures(mMeasuresNode, m);
				const NkString::SizeType end =
					m.Find(" Surface ", 0); // la surface est celle de la matiere, pas du noeud
				e.text.Append(m.CStr(), end == NkString::npos ? m.Length() : end);
				e.line = NkString("Regard sur « ") + mNode + NkString(" »");
			} else {
				NkTexTellMeasures(v->measures, e.text);
				if (mSeen.color.Valid() && mVersionView != mVersionInProgress) {
					NkString d;
					(void)NkTexTellChange(mSeen, mMeasuresViews, v->maps, v->measures, d);
					Append(e.text, "\nDepuis ton dernier regard : ", d.CStr());
				}
				if (!e.image.Empty())
					e.text.Append("\nL'image : à gauche la tuile à plat, à droite la matière sur une boule.");
				e.line = NkString("Regard sur le résultat");
				mSeen = v->maps;
				mMeasuresViews = v->measures;
				mVersionView = mVersionInProgress;
				Problems(e.text);
			}
			mViews.Clear();
			mNode = NkString();
			mImage = NkString();
		}

		// ── APPELER ──────────────────────────────────────────────────────────────
		bool NkTexTooling::Forbidden(const NkString &lines, NkString &why) const {
			for (const char *p = lines.CStr(); *p;) {
				NkString l, word;
				while (*p && *p != '\n')
					l.Append(*p++);
				if (*p)
					++p;
				l.Trim();
				for (usize i = 0; i < l.Length() && l[i] != ' '; ++i)
					word.Append(l[i]);
				const char *k = NkTexVerb(NkTexNormalize(word.CStr()).CStr());
				const NkString v(k ? k : "");
				const char *other = Equals(v, "exporter") || Equals(v, "apercu") ? "exporter"
									: Equals(v, "appliquer")					 ? "poser_sur_objet"
									: Equals(v, "annuler")						 ? "annuler"
									: Equals(v, "retablir")						 ? "retablir"
																				 : nullptr;
				if (other) {
					Append(why, "« ", v.CStr(), " » ne se joue pas en ligne de commande : appelle l'outil ", other,
						   ".");
					return true;
				}
				// un chemin de fichier : seulement s'il vient de l'utilisateur
				if (Equals(v, "ajouter") || Equals(v, "regler") || Equals(v, "palette") || Equals(v, "pile")) {
					NkString m;
					bool cited = false;
					for (const char *q = l.CStr();; ++q) {
						if (*q && !(*q == '"') && (cited || !(*q == ' ' || *q == '='))) {
							m.Append(*q);
							continue;
						}
						if (*q == '"')
							cited = !cited;
						if (!m.Empty() && Path(m) && speech.Find(m.CStr(), 0) == NkString::npos) {
							Append(why, "« ", m.CStr(),
								   " » est un fichier que l'utilisateur n'a pas donné : demande-lui son chemin.");
							return true;
						}
						m = NkString();
						if (!*q)
							break;
					}
				}
			}
			return false;
		}

		bool NkTexTooling::Call(const char *name, const char *arguments, NkTexEffect &e) {
			e = NkTexEffect();
			mViews.Clear();
			mNode = mFolder = NkString();
			const NkTexTool *o = NkTexFindTool(name);
			if (!o) {
				NkString q("pas d'outil « ");
				Append(q, name ? name : "", " ». Les outils : ");
				for (uint32 i = 0; i < kCount; ++i)
					Append(q, i ? ", " : "", kTools[i].name);
				q.Append(".");
				return Reject(e, nullptr, q);
			}
			const NkString n(o->name);
			NkTexArguments a;
			NkString error;
			if (!a.Read(arguments, error))
				return Reject(e, o,
							  NkString("les arguments ne sont pas un objet JSON lisible (") + error + NkString(")."));
			auto Missing = [&](const char *what) {
				return Reject(e, o, NkString("il manque « ") + NkString(what) + NkString(" »."));
			};
			auto Closed = [&]() { // rien d'ouvert : lire n'a pas d'objet
				e.ok = true;
				e.text = NkString("Aucune matière n'est ouverte. partir_de en commence une depuis la bibliothèque ; "
								  "creer_noeud part d'un gris uni.");
				e.line = NkString("Aucune matière ouverte");
				return true;
			};
			/// Les membres d'un objet en « cle=valeur », et la meme chose pour l'utilisateur.
			auto Settings = [&](int32 objet, const char *sauf, NkString &cmd, NkString &vu) {
				for (uint32 k = 0; k < a.j.Size(objet); ++k) {
					const NkString c = Ref(NkString(a.j.Key(objet, k)));
					if (c.Empty() || In(sauf, c) ||
						a.j.KindOf(a.j.Element(objet, k)) == converse::NkJsonDoc::NK_JsonDoc_Null)
						continue;
					const NkString v = a.Value(a.j.Element(objet, k));
					Append(cmd, " ", c.CStr(), "=", Cited(v).CStr());
					Append(vu, vu.Empty() ? "" : ", ", c.CStr(), " = ", v.CStr());
				}
			};

			// ── lire ─────────────────────────────────────────────────────────
			if (Equals(n, "catalogue")) {
				const NkString t = a.Text("type|noeud|nom");
				e.ok = true;
				if (t.Empty()) {
					e.line = NkString("Lecture du catalogue des nœuds");
					// (16/12) une centaine de types : la phrase de chacun remplirait la mémoire d'un petit modèle. Les
					// titres, par famille ; les phrases, pour la famille demandée.
					const NkString f = NkTexNormalize(a.Text("famille|categorie").CStr());
					for (uint32 i = 0; i < NkTexKindCount(); ++i) {
						const NkTexKind &q = NkTexKindAt(i);
						bool first = true; // la première de sa famille ouvre la ligne, et y met toutes les autres
						for (uint32 j = 0; j < i; ++j)
							first = first && !Equals(NkTexKindAt(j).category, q.category);
						const bool wanted = !f.Empty() && NkTexNormalize(q.category) == f;
						if (wanted)
							Append(e.text, q.key, " : ", q.help, "\n");
						else if (f.Empty() && first) {
							Append(e.text, q.category, " : ");
							for (uint32 j = i; j < NkTexKindCount(); ++j)
								if (Equals(NkTexKindAt(j).category, q.category))
									Append(e.text, j == i ? "" : ", ", NkTexKindAt(j).key, " (", NkTexKindAt(j).title,
										   ")");
							e.text.Append("\n");
						}
					}
					if (e.text.Empty()) {
						e.ok = false;
						return Reject(
							e, o,
							NkString("pas de famille « ") + f +
								NkString(
									" » : Source, Base, Motif, Bruit, Filtre, Deformer, Relief, Couleur, Melange."));
					}
					e.text.Append("catalogue avec un type donne ses prises et ses réglages ; avec une famille, à quoi "
								  "sert chacun.");
					return true;
				}
				NkString f;
				if (!NkTexKindSheet(t.CStr(), f)) {
					for (uint32 i = 0; i < NkTexKindCount(); ++i)
						Append(f, i ? ", " : " Les types : ", NkTexKindAt(i).key);
					return Reject(e, o, f);
				}
				e.text = f;
				e.line = NkString("Lecture du nœud « ") + NkString(NkTexFindKind(t.CStr())->title) + NkString(" »");
				return true;
			}
			if (Equals(n, "bibliotheque")) {
				const NkString m = a.Text("mots|recherche|matiere|nom|query");
				const NkTexPreset *nearby = m.Empty() ? nullptr : NkTexNearestPreset(m.CStr());
				e.ok = true;
				e.line = NkString("Lecture de la bibliothèque");
				if (nearby)
					Append(e.text, "La plus proche de « ", m.CStr(), " » : ", nearby->key, ".\n");
				else if (!m.Empty())
					Append(e.text, "Aucune ne s'appelle « ", m.CStr(),
						   " » : prends la plus ressemblante et change-la, ou construis-la nœud par nœud.\n");
				for (uint32 i = 0; i < NkTexPresetCount(); ++i)
					Append(e.text, i ? ", " : "Toutes : ", NkTexPresetAt(i).key, " (", NkTexPresetAt(i).title, ")");
				return true;
			}
			if (Equals(n, "voir_graphe")) {
				if (!mA.open)
					return Closed();
				ViewGraph(a.Text("noeud|nom|couche|node"), e);
				return true;
			}
			if (Equals(n, "regarder"))
				return mA.open ? Look(a, e) : Closed();
			if (Equals(n, "comparer"))
				return mA.open ? Compare(a, e) : Closed();
			if (Equals(n, "proposer_variantes"))
				return mA.open ? Variants(a, e) : Closed();

			// ── l'historique ─────────────────────────────────────────────────
			if (Equals(n, "annuler") || Equals(n, "retablir")) {
				float32 v = 1.f;
				(void)NkTexReadNumber(a.Text("etapes|nombre|steps|combien").CStr(), v);
				int32 done = 0;
				while (done < (int32)v && done < 100 && (Equals(n, "annuler") ? mA.Undo() : mA.Redo()))
					++done;
				if (!done)
					return Reject(
						e, nullptr,
						NkString(Equals(n, "annuler") ? "il n'y a plus rien à annuler." : "il n'y a rien à rétablir."));
				e.ok = e.change = true;
				Append(e.text, Equals(n, "annuler") ? "annulé, " : "rétabli, ", Ent(done).CStr(),
					   done > 1 ? " changements." : " changement.");
				e.line = NkString(Equals(n, "annuler") ? "Annulé" : "Rétabli");
				if (done > 1)
					e.line = e.line + NkString(", ") + Ent(done) + NkString(" étapes");
				return true;
			}

			// ── l'application ────────────────────────────────────────────────
			if (Equals(n, "poser_sur_objet") || Equals(n, "enregistrer") || Equals(n, "exporter")) {
				if (!mA.open)
					return Closed();
				mGesture = NkString(n);
				mObject = a.Text("objet|nom|object");
				const bool place = Equals(n, "poser_sur_objet");
				float32 t = 1024.f;
				if (!place)
					(void)NkTexReadNumber(a.Text("taille|size|resolution").CStr(), t);
				mSize = (int32)(t < 16.f ? 16.f : t > 4096.f ? 4096.f : t);
				if (Equals(n, "enregistrer") || !host.Folder)
					return Gesture(e);
				NkString pq;
				if (!host.Folder(host.data, mA, place ? mObject.CStr() : nullptr, mFolder, pq) || mFolder.Empty()) {
					mFolder = NkString();
					return Reject(e, nullptr, pq);
				}
				mA.doc.Write(mTextCopy);
				mVersionCopy = mA.doc.Version();
				return false;
			}

			// ── commencer ────────────────────────────────────────────────────
			if (Equals(n, "partir_de")) {
				const NkString m = a.Text("matiere|modele|nom|cle|material|type");
				if (m.Empty())
					return Missing("matiere");
				const NkString q = NkTexNormalize(m.CStr());
				if (In("vierge|vide|rien|zero|gris|neuf|blanc", q)) {
					mA.NewBlank();
					e.ok = e.change = true;
					e.text = NkString("fait : un gris uni. Le nœud « couleur » (uniforme) alimente sortie.couleur.");
					e.line = NkString("Départ d'une matière vierge");
					return true;
				}
				const NkTexPreset *k = NkTexFindPreset(m.CStr());
				const NkTexPreset *p = k ? k : NkTexNearestPreset(m.CStr());
				if (!p) {
					NkString r("pas de matière « ");
					Append(r, m.CStr(), " ». Il y a : ");
					for (uint32 i = 0; i < NkTexPresetCount(); ++i)
						Append(r, i ? ", " : "", NkTexPresetAt(i).key);
					r.Append(". Prends la plus ressemblante et change-la, ou pars de vierge.");
					return Reject(e, nullptr, r);
				}
				if (!mA.ChoosePreset(p->key))
					return Reject(e, o, mA.message);
				e.ok = e.change = true;
				e.text = NkString("fait");
				if (!k)
					Append(e.text, ", avec la plus proche de « ", m.CStr(), " » : ", p->key);
				e.text.Append(". Le graphe :\n");
				NkTexAIDescribe(mA.doc, e.text);
				e.line = NkString("Départ de la matière « ") + NkString(p->title) + NkString(" »");
				return true;
			}

			// ── changer ──────────────────────────────────────────────────────
			if (Equals(n, "choisir_variante")) {
				float32 v = 0.f;
				if (!NkTexReadNumber(a.Text("numero|variante|rang|index").CStr(), v) || v < 1.f ||
					v > (float32)mA.proposals.Size())
					return Reject(e, o,
								  mA.proposals.Empty()
									  ? NkString("aucune variante n'est proposée : proposer_variantes d'abord.")
									  : NkString("un numéro de 1 à ") + Ent((int32)mA.proposals.Size()) +
											NkString("."));
				const NkString title = mA.proposals[(usize)v - 1u].title;
				if (!mA.TakeProposal((uint32)v - 1u))
					return Reject(e, o, mA.message);
				e.ok = e.change = true;
				e.text = NkString("fait : la variante « ") + title + NkString(" » est la matière.");
				e.line = NkString("Variante choisie : ") + title;
				return true;
			}
			const bool single = mA.open; // a l'accueil, un outil qui change commence par ouvrir une matiere grise
			NkString cmd, seen;
			if (Equals(n, "creer_noeud")) {
				const NkString t = a.Text("type|genre|kind");
				if (t.Empty())
					return Missing("type");
				const NkTexKind *nat = NkTexFindKind(t.CStr());
				if (!nat) {
					NkString r("pas de type de nœud « ");
					Append(r, t.CStr(), " ». Il y a : ");
					for (uint32 i = 0; i < NkTexKindCount(); ++i)
						Append(r, i ? ", " : "", NkTexKindAt(i).key);
					return Reject(e, o, r);
				}
				if (!single)
					mA.NewBlank();
				NkString named = Ref(a.Text("nom|name|id"));
				if (named.Empty()) { // un nom libre : il faut pouvoir le relier dans la meme demande
					named = NkString(nat->key);
					for (int32 i = 2; mA.doc.FindNode(named.CStr()) != graph::NK_NODE_INVALID && i < 999; ++i)
						named = NkString(nat->key) + Ent(i);
				}
				Append(cmd, "ajouter ", nat->key, " ", named.CStr());
				const int32 reg = a.Find("reglages|parametres|parameters|settings|proprietes|valeurs");
				Settings(a.j.IsObject(reg) ? reg : a.j.Root(),
						 a.j.IsObject(reg) ? ""
										   : "type|genre|kind|nom|name|id|entrees|inputs|vers|to|reglages|parametres|"
											 "parameters|settings|proprietes|valeurs",
						 cmd, seen);
				if (a.j.IsString(reg) && a.j.Text(reg).Find("\n", 0) == NkString::npos)
					Append(cmd, " ", a.j.Text(reg).CStr());
				cmd.Append("\n");
				const int32 ent = a.Find("entrees|inputs|entree");
				for (uint32 k = 0; k < a.j.Size(ent); ++k) {
					const NkString socket = Ref(NkString(a.j.Key(ent, k))), v = a.Value(a.j.Element(ent, k));
					float32 x = 0.f, c[3];
					if (socket.Empty() || v.Empty())
						continue;
					if (NkTexReadNumber(v.CStr(), x) || (v[0] == '#' && NkTexReadColor(v.CStr(), c)))
						Append(cmd, "regler ", (named + NkString(" ") + socket).CStr(), "=", Cited(v).CStr(), "\n");
					else
						Append(cmd, "relier ", Ref(v).CStr(), " -> ", (named + NkString(".") + socket).CStr(), "\n");
				}
				const int32 to = a.Find("vers|to|sortie|alimente");
				for (uint32 k = 0; k < (a.j.IsArray(to) ? a.j.Size(to) : to >= 0 ? 1u : 0u); ++k) {
					const NkString v = Ref(a.j.Text(a.j.IsArray(to) ? a.j.Element(to, k) : to));
					if (!v.Empty())
						Append(cmd, "relier ", named.CStr(), " -> ", v.CStr(), "\n");
				}
				NkString r;
				if (Forbidden(cmd, r))
					return Reject(e, o, r);
				NkString l("Nœud « ");
				Append(l, named.CStr(), " » ajouté (", nat->title, ")");
				Apply(cmd, l, e);
				if (e.ok && !sRefusalSwallowed) {
					bool read = false;
					const graph::NkNodeId id = mA.doc.FindNode(named.CStr());
					for (uint32 k = 0; k < mA.doc.Graph().LinkCount() && !read; ++k)
						read = mA.doc.Graph().LinkAt(k) && mA.doc.Graph().LinkAt(k)->fromNode == id;
					Append(e.text, " Nom du nœud : ", named.CStr(), ".",
						   read || Equals(NkString(nat->key), "sortie")
							   ? ""
							   : " Il n'alimente encore rien : relie-le, sinon il ne se voit pas.");
				} else if (!e.ok)
					Append(e.text, "\nExemple juste : ", o->example);
				return true;
			}
			if (Equals(n, "relier") || Equals(n, "couper")) {
				const NkString of = Ref(a.Text("de|from|source|depuis")),
							   to = Ref(a.Text("vers|to|cible|destination|prise|entree"));
				if (to.Empty() || (of.Empty() && Equals(n, "relier")))
					return Missing(to.Empty() ? "vers" : "de");
				if (Equals(n, "relier"))
					Append(cmd, "relier ", of.CStr(), " -> ", to.CStr());
				else
					Append(cmd, "delier ", to.CStr());
				Apply(cmd,
					  Equals(n, "relier") ? NkString("Lien : ") + of + NkString(" → ") + to
										  : NkString("Lien coupé sur ") + to,
					  e);
				return true;
			}
			if (Equals(n, "regler")) {
				const NkString q = Ref(a.Text("noeud|nom|node|name|id"));
				if (q.Empty())
					return Missing("noeud");
				const int32 reg = a.Find("reglages|parametres|parameters|settings|proprietes|valeurs");
				if (a.j.IsString(reg)) // « colonnes=8 joint=0.05 », tel quel
					Append(cmd, " ", a.j.Text(reg).CStr());
				else
					Settings(a.j.IsObject(reg) ? reg : a.j.Root(), a.j.IsObject(reg) ? "" : "noeud|nom|node|name|id",
							 cmd, seen);
				const NkString one =
					a.Text("reglage|parametre|setting"); // {"noeud":..,"reglage":"joint","valeur":0.05}
				if (!one.Empty() && a.Find("valeur|value") >= 0) {
					const NkString v = a.Text("valeur|value");
					cmd = NkString(" ") + Ref(one) + NkString("=") + Cited(v);
					seen = Ref(one) + NkString(" = ") + v;
				}
				if (cmd.Empty() || cmd.Find("\n", 0) != NkString::npos)
					return Missing("reglages");
				cmd = NkString("regler ") + q + cmd;
				NkString r;
				if (Forbidden(cmd, r))
					return Reject(e, o, r);
				Apply(cmd, NkString("Réglage de « ") + q + NkString(seen.Empty() ? " »" : " » : ") + seen, e);
				if (!e.ok)
					Append(e.text, " (catalogue avec le type du nœud donne ses réglages)");
				return true;
			}
			if (Equals(n, "retirer")) {
				const NkString q = Ref(a.Text("nom|noeud|couche|name|node|layer"));
				if (q.Empty())
					return Missing("nom");
				Apply(NkString("retirer ") + q, NkString("« ") + q + NkString(" » retiré"), e);
				return true;
			}
			if (Equals(n, "poser_couche")) {
				NkString q = Ref(a.Text("nom|name|couche|layer"));
				if (q.Empty())
					q = Ref(a.Text("matiere|motif|material|type"));
				if (q.Empty())
					return Missing("nom");
				if (!single)
					mA.NewBlank();
				NkString key;
				for (uint32 k = 0; k < a.j.Size(a.j.Root()); ++k) { // « matiere » prend aussi un mot : parquet -> bois
					const NkString c = Ref(NkString(a.j.Key(a.j.Root(), k)));
					if (In("nom|name|couche|layer", c))
						continue;
					NkString v = a.Value(a.j.Element(a.j.Root(), k));
					if (v.Empty())
						continue;
					if (In("matiere|material|modele", c) && !NkTexFindPreset(v.CStr()))
						if (const NkTexPreset *p = NkTexNearestPreset(v.CStr()))
							v = NkString(p->key);
					Append(cmd, " ", Equals(c, "material") ? "matiere" : c.CStr(), "=", Cited(v).CStr());
				}
				Apply(NkString("couche ") + q + cmd, NkString("Couche « ") + q + NkString(" » posée"), e);
				if (!e.ok)
					Append(e.text, "\nLes motifs : ", NkTexOverlayPatterns(), ". Exemple juste : ", o->example);
				return true;
			}
			if (Equals(n, "voir_calques")) {
				e.ok = true;
				e.line = NkString("Lecture des calques");
				NkTexStackText(mA.doc, e.text);
				return true;
			}
			if (Equals(n, "ajouter_calque") || Equals(n, "regler_calque") || Equals(n, "ranger_calque") ||
				Equals(n, "retirer_calque")) {
				const NkString raw = a.Text("nom|name|calque|layer|titre"), name = Cited(raw),
							   copy = a.Text("copie_de|dupliquer|duplicate");
				if (raw.Empty())
					return Missing("nom");
				const bool add = Equals(n, "ajouter_calque"), range = Equals(n, "ranger_calque");
				NkString mask, said, category = Ref(a.Text("genre|type|kind"));
				if (Equals(n, "retirer_calque"))
					cmd = NkString("pile retirer ") + name;
				else if (add && !copy.Empty())
					cmd = NkString("pile dupliquer ") + Cited(copy) + NkString(" ") + name;
				for (uint32 k = 0; k < a.j.Size(a.j.Root()) && cmd.Empty(); ++k) {
					const int32 el = a.j.Element(a.j.Root(), k);
					const NkString c = Ref(NkString(a.j.Key(a.j.Root(), k)));
					if (In("nom|name|calque|layer|titre|genre|type|kind|copie_de", c) ||
						a.j.KindOf(el) == converse::NkJsonDoc::NK_JsonDoc_Null)
						continue;
					NkString v = a.Value(el);
					if (a.j.IsObject(el)) { // « reglages » d'un filtre, « modes » par carte
						const bool modes = In("modes|mode", c);
						for (uint32 q = 0; q < a.j.Size(el); ++q)
							Append(said, modes ? " mode." : " ", Ref(NkString(a.j.Key(el, q))).CStr(), "=",
								   Cited(a.Value(a.j.Element(el, q))).CStr());
						continue;
					}
					if (v.Empty())
						continue;
					if (add && In("matiere|material|modele", c) && !NkTexFindPreset(v.CStr()))
						if (const NkTexPreset *p = NkTexNearestPreset(v.CStr()))
							v = NkString(p->key);
					if (range && In("sur|sous", c))
						Append(cmd, "pile ", c.CStr(), " ", name.CStr(), (NkString(" ") + Cited(v)).CStr());
					else if (range && In("geste|sens|direction", c))
						Append(cmd, "pile ", Ref(v).CStr(), " ", name.CStr());
					else if (range && Equals(c.CStr(), "dossier"))
						Append(cmd, "pile dossier ", name.CStr(), " ", Cited(v).CStr());
					else if (!add && !range && Equals(c.CStr(), "masque"))
						mask = NkString("\npile masque ") + name + NkString(" ") + Cited(v) + mask;
					else if (!add && !range && In("quantite|echelle|inverse|graine", c))
						Append(mask, " ", c.CStr(), "=", Cited(v).CStr());
					else if (!add && !range && In("nouveau_nom|renommer", c))
						seen = Cited(v);
					else
						Append(said, " ",
							   Equals(c.CStr(), "material") || Equals(c.CStr(), "modele") ? "matiere" : c.CStr(), "=",
							   Cited(v).CStr());
				}
				if (cmd.Empty() && range)
					return Missing("sur");
				if (cmd.Empty() && add) {
					if (category.Empty()) // ce qu'il donne dit ce qu'il veut
						category = NkString(a.Find("matiere|material|modele") >= 0 ? "matiere"
											: a.Find("fichier|file") >= 0		   ? "image"
											: a.Find("filtre|filter") >= 0		   ? "reglage"
											: a.Find("motif|pattern") >= 0		   ? "motif"
																				   : "couleur");
					cmd = NkString("pile ajouter ") + category + NkString(" ") + name + said;
					if (!single)
						mA.NewBlank();
				} else if (cmd.Empty()) {
					if (!mask.Empty() && !mask.StartsWith("\n"))
						return Reject(e, o, NkString("« quantite », « echelle » et « inverse » vont avec « masque »."));
					cmd = (said.Empty() ? NkString() : NkString("pile regler ") + name + said) + mask +
						  (seen.Empty() ? NkString() : NkString("\npile renommer ") + name + NkString(" ") + seen);
					if (cmd.Empty())
						return Missing("opacite");
				}
				NkString r;
				if (Forbidden(cmd, r))
					return Reject(e, o, r);
				Apply(cmd,
					  NkString("Calque « ") + raw +
						  NkString(add							? " » posé"
								   : range						? " » rangé"
								   : Equals(n, "regler_calque") ? " » réglé"
																: " » retiré"),
					  e);
				if (e.ok) {
					Append(e.text, "\n");
					NkTexStackText(mA.doc, e.text); // la pile d'apres : il voit ce qu'il a fait
				}
				return true;
			}
			if (Equals(n, "changer_couleurs")) {
				const int32 l = a.Find("couleurs|couleur|colors|color|palette");
				if (l < 0)
					return Missing("couleurs");
				const NkString q = Ref(a.Text("noeud|couche|nom|node|cible"));
				if (!q.Empty())
					Append(cmd, " ", q.CStr());
				NkString alone;
				int32 readItems = 0;
				for (uint32 k = 0; k < (a.j.IsArray(l) ? a.j.Size(l) : 1u); ++k) {
					const NkString c = a.j.Text(a.j.IsArray(l) ? a.j.Element(l, k) : l);
					NkString one;
					for (const char *p = c.CStr();; ++p) { // « #a ; #b » ou « rouge, noir » dans une seule chaine
						if (*p && *p != ',' && *p != ';') {
							one.Append(*p);
							continue;
						}
						one.Trim();
						if (!one.Empty()) {
							float32 x[3];
							const NkString norm = Ref(one);
							const bool name2 =
								one[0] != '#' && NkTexReadColor(norm.CStr(), x); // « bleu marine » : en un mot
							Append(cmd, " ", name2 ? norm.CStr() : Cited(one).CStr());
							Append(seen, seen.Empty() ? "" : ", ", one.CStr());
							alone = ++readItems == 1 && (name2 || NkTexReadColor(one.CStr(), x)) ? one : NkString();
						}
						one = NkString();
						if (!*p)
							break;
					}
				}
				float32 c1[3], bare[3];
				if (!alone.Empty() && (NkTexReadColor(alone.CStr(), c1) || NkTexReadColor(Ref(alone).CStr(), c1))) {
					// une seule couleur : la matiere la prend du sombre au clair, au lieu de devenir un aplat
					cmd = q.Empty() ? NkString() : NkString(" ") + q;
					const float32 kL[3] = {0.55f, 1.f, 1.4f};
					for (float32 l : kL) {
						NkTexTint(c1, 0.f, 1.f, l, bare);
						Append(cmd, " ", NkTexWriteColor(bare).CStr());
					}
					seen = seen + NkString(" et ses nuances");
				}
				cmd = NkString("palette") + cmd;
				NkString r;
				if (seen.Empty() || Forbidden(cmd, r))
					return Reject(e, o, seen.Empty() ? NkString("aucune couleur lisible.") : r);
				if (!single)
					mA.NewBlank();
				Apply(cmd,
					  NkString("Couleurs") + (q.Empty() ? NkString() : NkString(" de « ") + q + NkString(" »")) +
						  NkString(" : ") + seen,
					  e);
				return true;
			}
			if (Equals(n, "ajuster")) {
				const NkString q = Ref(a.Text("noeud|couche|nom|node"));
				const int32 reg = a.Find("reglages|parametres|settings|valeurs");
				Settings(a.j.IsObject(reg) ? reg : a.j.Root(), "noeud|couche|nom|node", cmd, seen);
				if (cmd.Empty())
					return Reject(e, o,
								  NkString("rien à ajuster : lumiere, saturation, teinte, chaleur, taille, nombre, "
										   "mat, brillant, relief ou graine."));
				Apply((q.Empty() || Equals(q, "sortie") ? NkString("variante") : NkString("regler ") + q) + cmd,
					  NkString("Ajusté : ") + seen, e);
				return true;
			}
			if (Equals(n, "nommer")) {
				const NkString t = a.Text("titre|nom|name|title"), tu = a.Text("tuile|taille");
				if (t.Empty() && tu.Empty())
					return Missing("titre");
				if (!t.Empty())
					Append(cmd, "titre ", Between(t).CStr(), "\n");
				if (!tu.Empty())
					Append(cmd, "tuile ", Cited(tu).CStr(), "\n");
				Apply(cmd, t.Empty() ? NkString("Tuile de ") + tu + NkString(" m") : NkString("Titre : ") + t, e);
				return true;
			}
			if (Equals(n, "executer")) {
				const int32 c = a.Find("commandes|commande|lignes|texte|commands|script");
				NkString t;
				if (a.j.IsArray(c))
					for (uint32 k = 0; k < a.j.Size(c); ++k)
						Append(t, a.j.Text(a.j.Element(c, k)).CStr(), "\n");
				else
					t = a.j.Text(c);
				NkVector<NkString> lines;
				NkString prose, r;
				NkTexAIParseAnswer(mA.doc, t.CStr(), lines, prose);
				for (usize i = 0; i < lines.Size(); ++i)
					Append(cmd, lines[i].CStr(), "\n");
				if (cmd.Empty())
					return Reject(e, o, NkString("aucune commande lisible."));
				if (Forbidden(cmd, r))
					return Reject(e, o, r);
				if (!single)
					mA.NewBlank();
				NkString said;
				NkTexAINarrate(lines, said);
				Apply(cmd,
					  said.Empty() ? Ent((int32)lines.Size()) +
										 NkString(lines.Size() > 1u ? " commandes jouées" : " commande jouée")
								   : NkString("Commandes : ") + said,
					  e);
				return true;
			}
			return Reject(e, nullptr, NkString("outil sans action."));
		}

	} // namespace textures
} // namespace nkentseu
