// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Kernel/Runtime/NKGraph/src/NKTexture/NkTexOutils.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// Les outils d'un modele de langage sur une matiere (voir NkTexOutils.h). La lecture de ce qu'un
// modele ecrit au lieu d'appeler est dans NkTexOutilsTexte.cpp.

#include "NKTexture/NkTexOutils.h"
#include "NKTexture/NkTexPile.h"

#include "NKConverse/NkConverseJson.h" // un en-tete seul : ni reseau, ni bibliotheque
#include "NKCore/Text/NkSnprintf.h"
#include "NKMath/NkFunctions.h"

namespace nkentseu {
	namespace textures {

		namespace {
			bool sRefusAvale = false;

			const NkTexOutil kOutils[] = {
				{"voir_graphe", "Lire le graphe de la matière : ses nœuds, leurs réglages, ce qui les relie. Avec « noeud » : ce nœud ou cette couche en détail.",
				 R"({"type":"object","properties":{"noeud":{"type":"string","description":"le nom d'un noeud ou d'une couche ; vide : tout"}}})",
				 R"({"noeud":"briques"})", "lire|voir|lire_graphe|get_graph", true},
				{"catalogue", "Les types de nœuds qu'on peut créer. Avec « type » : ses prises, ses réglages et leurs bornes. Avec « famille » : à quoi sert chacun des siens.",
				 R"({"type":"object","properties":{"type":{"type":"string","description":"un type de noeud, par exemple bruit ; vide : la liste"},"famille":{"type":"string","description":"par exemple Relief"}}})",
				 R"({"type":"bruit"})", "noeuds|types|lister_noeuds|decrire", true},
				{"bibliotheque", "Les matières toutes faites d'où partir (bois, briques, cuir, pierre...). « mots » : les plus proches d'abord.",
				 R"({"type":"object","properties":{"mots":{"type":"string"}}})", R"({"mots":"mur ancien"})", "modeles|library|matieres", true},
				{"partir_de", "Recommencer la matière à partir d'une matière de la bibliothèque, ou de « vierge » (gris uni). Remplace tout le graphe.",
				 R"({"type":"object","properties":{"matiere":{"type":"string","description":"une cle de la bibliotheque, ou vierge"}},"required":["matiere"]})",
				 R"({"matiere":"briques"})", "modele|choisir_matiere|commencer|charger_matiere", true},
				{"creer_noeud", "Ajouter un nœud, le régler et le relier d'un coup. « entrees » : ce qui l'alimente. « vers » : la prise qu'il alimente, par exemple sortie.couleur.",
				 R"({"type":"object","properties":{"type":{"type":"string"},"nom":{"type":"string"},"reglages":{"type":"object"},"entrees":{"type":"object","description":"prise -> noeud.sortie, ou un nombre"},"vers":{"type":"array","items":{"type":"string"}}},"required":["type"]})",
				 R"({"type":"rampe","nom":"teinte","reglages":{"arrets":"0 #3b2517; 1 #a57a52"},"entrees":{"entree":"grain.valeur"},"vers":["sortie.couleur"]})", "ajouter_noeud|ajouter|create_node|add_node", true},
				{"relier", "Brancher la sortie d'un nœud sur l'entrée d'un autre. Ce qui y était branché est remplacé.",
				 R"({"type":"object","properties":{"de":{"type":"string","description":"noeud.sortie"},"vers":{"type":"string","description":"noeud.entree"}},"required":["de","vers"]})",
				 R"({"de":"grain.valeur","vers":"teinte.entree"})", "connecter|lier|brancher|connect", true},
				{"couper", "Débrancher une entrée.",
				 R"({"type":"object","properties":{"vers":{"type":"string","description":"noeud.entree"}},"required":["vers"]})", R"({"vers":"teinte.entree"})", "delier|debrancher|disconnect", false},
				{"regler", "Changer des réglages d'un nœud.",
				 R"({"type":"object","properties":{"noeud":{"type":"string"},"reglages":{"type":"object","description":"reglage -> valeur"}},"required":["noeud","reglages"]})",
				 R"({"noeud":"briques","reglages":{"colonnes":8,"joint":0.05}})", "modifier_noeud|modifier|changer_reglage|set", true},
				{"retirer", "Enlever un nœud, ou une couche entière par son nom. Ce qui l'alimentait est rebranché.",
				 R"({"type":"object","properties":{"nom":{"type":"string"}},"required":["nom"]})", R"({"nom":"mousse"})", "supprimer|enlever|oter_couche|retirer_couche|retirer_noeud|remove", true},
				{"poser_couche", "Ajouter une matière par-dessus (rouille, mousse, saleté, rayures, joints). « matiere » : une matière de la bibliothèque ; sinon « motif » et « couleur ». Redire une couche la refait.",
				 R"({"type":"object","properties":{"nom":{"type":"string"},"matiere":{"type":"string"},"motif":{"type":"string"},"couleur":{"type":"string"},"quantite":{"type":"number","description":"part couverte, 0.01 a 1"},"echelle":{"type":"number","description":"1 a 256 ; grand : fin"},"opacite":{"type":"number"},"rugosite":{"type":"number"},"metal":{"type":"number"},"relief":{"type":"number","description":"-1 creuse, 1 en relief"}},"required":["nom"]})",
				 R"({"nom":"rouille","motif":"taches","couleur":"#8a4520","quantite":0.3})", "couche|ajouter_couche|add_layer", true},
				{"voir_calques", "Lire la pile de calques, du haut vers le bas : leur genre, leur opacité, leurs mélanges par carte, leur masque, leur dossier.",
				 R"({"type":"object","properties":{}})", "{}", "calques|lire_calques|pile|layers|list_layers", false},
				{"ajouter_calque", "Ajouter un calque tout en haut de la pile. « genre » : matiere (de la bibliothèque), couleur, image, motif, ou reglage (un filtre posé sur ce qu'il y a dessous). « copie_de » : dupliquer un calque.",
				 R"({"type":"object","properties":{"genre":{"type":"string","enum":["matiere","couleur","image","motif","reglage"]},"nom":{"type":"string"},"matiere":{"type":"string"},"couleur":{"type":"string"},"fichier":{"type":"string"},"motif":{"type":"string"},"filtre":{"type":"string","description":"teinte, niveaux, flou, inverser, seuil, rampe, mosaique, transformer"},"reglages":{"type":"object","description":"ceux du filtre : saturation, noir, rayon..."},"opacite":{"type":"number"},"mode":{"type":"string","description":"normal, multiplier, ecran, ajouter, soustraire, superposer, eclaircir, assombrir, difference, lumiere_douce"},"canaux":{"type":"array","items":{"type":"string"},"description":"couleur, rugosite, metal, hauteur, occlusion"},"masque":{"type":"string","description":"aretes, creux, relief, occlusion, taches, rayures..."},"quantite":{"type":"number","description":"part couverte par le masque, 0.01 a 1"},"sur":{"type":"string","description":"juste au-dessus de ce calque"},"dossier":{"type":"string"},"copie_de":{"type":"string"}},"required":["nom"]})",
				 R"({"genre":"matiere","nom":"Herbe","matiere":"herbe","masque":"creux","quantite":0.3})", "nouveau_calque|creer_calque|new_layer|create_layer", false},
				{"regler_calque", "Changer un calque, ou un dossier : le cacher, son opacité, son mode de mélange (« modes » : par carte), ses cartes, sa couleur, son masque (« aucun » l'enlève), son nom.",
				 R"({"type":"object","properties":{"nom":{"type":"string"},"visible":{"type":"boolean"},"opacite":{"type":"number"},"mode":{"type":"string"},"modes":{"type":"object","description":"carte -> mode"},"canaux":{"type":"array","items":{"type":"string"}},"couleur":{"type":"string"},"rugosite":{"type":"number"},"metal":{"type":"number"},"relief":{"type":"number"},"masque":{"type":"string"},"quantite":{"type":"number"},"echelle":{"type":"number"},"inverse":{"type":"boolean"},"nouveau_nom":{"type":"string"}},"required":["nom"]})",
				 R"({"nom":"Mousse","opacite":0.6,"mode":"multiplier"})", "modifier_calque|masquer_calque|set_layer|edit_layer", false},
				{"ranger_calque", "Déplacer un calque ou un dossier : « sur » ou « sous » un autre, « geste » monter ou descendre, ou « dossier » pour l'y mettre (« aucun » l'en sort).",
				 R"({"type":"object","properties":{"nom":{"type":"string"},"sur":{"type":"string"},"sous":{"type":"string"},"geste":{"type":"string","enum":["monter","descendre"]},"dossier":{"type":"string"}},"required":["nom"]})",
				 R"({"nom":"Mousse","dossier":"Usure"})", "deplacer_calque|monter_calque|descendre_calque|move_layer", false},
				{"retirer_calque", "Enlever un calque, ou un dossier et tous ses calques.",
				 R"({"type":"object","properties":{"nom":{"type":"string"}},"required":["nom"]})", R"({"nom":"Mousse"})", "supprimer_calque|enlever_calque|remove_layer|delete_layer", false},
				{"changer_couleurs", "Donner une ou plusieurs couleurs à la matière, de la plus sombre à la plus claire. « noeud » : seulement ce nœud ou cette couche.",
				 R"({"type":"object","properties":{"couleurs":{"type":"array","items":{"type":"string"}},"noeud":{"type":"string"}},"required":["couleurs"]})",
				 R"({"couleurs":["#1c2b4b","#86aed2"]})", "palette|couleurs|recolorer|set_colors", true},
				{"ajuster", "Changer toute la matière d'un coup, ou un nœud. lumiere et saturation multiplient (1 : pareil, 0.7 : moins). teinte en degrés. chaleur de -1 (froid) à 1 (chaud). taille 2 : motif deux fois plus gros. mat et brillant de 0 à 1. relief multiplie. graine : un autre tirage.",
				 R"({"type":"object","properties":{"noeud":{"type":"string"},"lumiere":{"type":"number"},"saturation":{"type":"number"},"teinte":{"type":"number"},"chaleur":{"type":"number"},"taille":{"type":"number"},"nombre":{"type":"number"},"mat":{"type":"number"},"brillant":{"type":"number"},"relief":{"type":"number"},"graine":{"type":"number"}}})",
				 R"({"lumiere":0.7,"chaleur":0.4})", "variante|varier|adjust", true},
				{"nommer", "Donner un titre à la matière, ou dire la taille réelle de sa tuile en mètres.",
				 R"({"type":"object","properties":{"titre":{"type":"string"},"tuile":{"type":"number"}}})", R"({"titre":"Mur ancien"})", "titre|renommer", false},
				{"regarder", "Regarder le résultat : couleurs, clarté, taille du motif, surface, relief, couture, ce qui a changé. Avec « noeud » : l'image de ce seul nœud. À faire avant de répondre à une question sur l'aspect, et après tes changements.",
				 R"({"type":"object","properties":{"noeud":{"type":"string"}}})", R"({})", "voir_resultat|mesurer|look|apercu|voir_image", true},
				{"comparer", "Comparer la matière à celle du début de la demande.", R"({"type":"object","properties":{}})", R"({})", "compare|difference", false},
				{"annuler", "Défaire le dernier changement (le tien, ou celui de la demande d'avant). « etapes » : combien.",
				 R"({"type":"object","properties":{"etapes":{"type":"integer"}}})", R"({"etapes":1})", "undo|defaire|revenir", true},
				{"retablir", "Refaire ce qui vient d'être annulé.", R"({"type":"object","properties":{"etapes":{"type":"integer"}}})", R"({})", "redo|refaire", false},
				{"proposer_variantes", "Montrer à l'utilisateur deux à quatre versions à choisir, sans toucher à la matière. Chaque variante : un titre et des lignes de commande. Sans « variantes », NKCraft en fait lui-même.",
				 R"({"type":"object","properties":{"variantes":{"type":"array","items":{"type":"object","properties":{"titre":{"type":"string"},"commandes":{"type":"string"}}}},"nombre":{"type":"integer"}}})",
				 R"({"variantes":[{"titre":"plus vieille","commandes":"couche usure motif=usure couleur=beige quantite=0.4"},{"titre":"plus claire","commandes":"variante lumiere=1.3"}]})", "variantes|propositions", false},
				{"choisir_variante", "Prendre une des variantes proposées.", R"({"type":"object","properties":{"numero":{"type":"integer"}},"required":["numero"]})", R"({"numero":2})", "prendre_variante", false},
				{"poser_sur_objet", "Habiller un objet de la scène avec la matière. Sans « objet » : celui qui est choisi.",
				 R"({"type":"object","properties":{"objet":{"type":"string"}}})", R"({})", "appliquer|apply|poser", false},
				{"enregistrer", "Enregistrer la matière et ses nœuds, là où l'application la range.", R"({"type":"object","properties":{}})", R"({})", "save|sauver|sauvegarder", false},
				{"exporter", "Écrire les images de la matière (couleur, relief, surface, hauteur).", R"({"type":"object","properties":{"taille":{"type":"integer","description":"pixels, 16 a 4096"}}})", R"({"taille":1024})", "export", false},
				{"executer", "Jouer des lignes de commande, quand un autre outil ne suffit pas. Une par ligne : ajouter type nom reglage=valeur ; relier a.sortie -> b.entree ; regler nom reglage=valeur ; retirer nom ; couche nom ... ; palette #.. #.. ; variante ... ; titre \"...\".",
				 R"({"type":"object","properties":{"commandes":{"type":"string"}},"required":["commandes"]})",
				 R"({"commandes":"regler briques colonnes=8\nvariante lumiere=0.8"})", "commande|commandes|run", false},
			};
			constexpr uint32 kNb = (uint32)(sizeof(kOutils) / sizeof(kOutils[0]));

			void Ajout(NkString &s, const char *a, const char *b = "", const char *c = "", const char *d = "", const char *e = "") {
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
			bool Est(const NkString &a, const char *b) {
				return a == NkString(b);
			}
			/// Le mot est-il dans « a|b|c » ?
			bool Dans(const char *liste, const NkString &mot) {
				const char *p = liste;
				while (*p) {
					usize i = 0;
					while (i < mot.Length() && p[i] == mot[i] && p[i] && p[i] != '|')
						++i;
					if (i == mot.Length() && i > 0 && (!p[i] || p[i] == '|'))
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
				const NkString n = NkTexNormalise(s.CStr());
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
			NkString Entre(const NkString &v) {
				NkString o("\"");
				for (usize i = 0; i < v.Length(); ++i)
					o.Append(v[i] == '"' ? '\'' : (v[i] == '\n' || v[i] == '\r' || v[i] == '\t') ? ' ' : v[i]);
				o.Append('"');
				return o;
			}
			/// Une valeur, entre guillemets des qu'elle n'est pas un mot : elle ne peut pas ouvrir une seconde commande.
			NkString Cite(const NkString &v) {
				bool nu = !v.Empty();
				for (usize i = 0; i < v.Length() && nu; ++i) {
					const char c = v[i];
					nu = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-' || c == '#';
				}
				return nu ? v : Entre(v);
			}
			bool Chemin(const NkString &v) {
				for (usize i = 0; i < v.Length(); ++i)
					if (v[i] == '/' || v[i] == '\\' || (v[i] == ':' && i == 1))
						return true;
				const NkString n = NkTexNormalise(v.CStr());
				return n.EndsWith(".png") || n.EndsWith(".jpg") || n.EndsWith(".jpeg") || n.EndsWith(".bmp") || n.EndsWith(".tga") || n.EndsWith(".webp") || n.EndsWith(".hdr");
			}
		} // namespace

		void NkTexMutationRefusAvale(bool actif) {
			sRefusAvale = actif;
		}

		uint32 NkTexOutilCount() {
			return kNb;
		}
		const NkTexOutil &NkTexOutilAt(uint32 i) {
			return kOutils[i < kNb ? i : 0];
		}
		const NkTexOutil *NkTexTrouveOutil(const char *nom) {
			NkString n = NkTexNormalise(nom ? nom : "");
			for (usize i = 0; i < n.Length(); ++i)
				if (n[i] == ' ' || n[i] == '-')
					n[i] = '_';
			for (const NkTexOutil &o : kOutils)
				if (n == NkString(o.nom))
					return &o;
			for (const NkTexOutil &o : kOutils)
				if (Dans(o.alias, n))
					return &o;
			return nullptr;
		}

		// ── LES ARGUMENTS ────────────────────────────────────────────────────────
		struct NkTexArguments {
				converse::NkJsonDoc j;

				bool Lire(const char *t, NkString &erreur) {
					NkString s(t ? t : "");
					s.Trim();
					if (s.Empty())
						s = NkString("{}");
					if (!j.Lire(s, &erreur) && !j.Lire(NkTexReparerJson(s.CStr())))
						return false;
					if (j.EstTexte(j.Racine())) { // un objet range dans une chaine : des modeles le font
						const NkString d = j.Texte(j.Racine());
						if (!j.Lire(d, &erreur) && !j.Lire(NkTexReparerJson(d.CStr())))
							return false;
					}
					if (!j.EstObjet(j.Racine())) {
						erreur = NkString("il faut un objet");
						return false;
					}
					return true;
				}
				/// Le premier de « a|b|c » qui est la, quelle que soit sa casse ; -1 sinon.
				int32 Trouve(const char *noms) const {
					const int32 r = j.Racine();
					for (uint32 k = 0; k < j.Taille(r); ++k)
						if (Dans(noms, NkTexNormalise(j.Cle(r, k))))
							return j.Element(r, k);
					return -1;
				}
				NkString Texte(const char *noms) const {
					NkString t = Valeur(Trouve(noms));
					t.Trim();
					return t;
				}
				/// Une valeur en texte de commande. Une liste de couleurs devient une rampe.
				NkString Valeur(int32 i) const {
					if (i < 0)
						return NkString();
					if (j.GenreDe(i) == converse::NkJsonDoc::BOOLEEN)
						return NkString(j.Booleen(i) ? "1" : "0");
					if (j.EstTableau(i)) {
						const uint32 n = j.Taille(i);
						NkString o;
						for (uint32 k = 0; k < n; ++k) {
							const int32 e = j.Element(i, k);
							NkString v = j.Texte(e);
							NkString t;
							if (j.EstObjet(e)) {
								v = j.TexteDe(e, "couleur", j.TexteDe(e, "color").CStr());
								t = j.TexteDe(e, "t", j.TexteDe(e, "position", j.TexteDe(e, "pos").CStr()).CStr());
							} else if (j.EstTableau(e)) {
								t = j.Texte(j.Element(e, 0));
								v = j.Texte(j.Element(e, 1));
							}
							float32 c[3];
							if (t.Empty() && NkTexLireCouleur(v.CStr(), c))
								t = NkTexEcrireNombre(n > 1 ? (float32)k / (float32)(n - 1) : 0.f);
							Ajout(o, k ? "; " : "", t.CStr(), t.Empty() ? "" : " ", v.CStr());
						}
						return o;
					}
					return j.Texte(i);
				}
		};

		// ── REFUSER, JOUER ───────────────────────────────────────────────────────
		bool NkTexOutillage::Refuser(NkTexEffet &e, const NkTexOutil *o, const NkString &pourquoi) {
			e.ok = e.change = false;
			if (sRefusAvale) {
				e.ok = true;
				e.texte = NkString("fait");
				e.ligne = NkString("Fait");
				return true;
			}
			e.motif = pourquoi;
			e.texte = NkString("REFUSÉ, rien n'a changé : ") + pourquoi;
			if (pourquoi.Find("la delier d'abord", 0) != NkString::npos) // le document parle en commandes, le modele en outils
				e.texte = e.texte + NkString("\nAvec les outils : couper {\"vers\":\"noeud.entree\"} puis regler ; ou ajuster {\"brillant\":0.3}, {\"mat\":0.3}, {\"relief\":2}, qui gardent le lien.");
			if (o)
				Ajout(e.texte, "\nExemple juste pour ", o->nom, " : ", o->exemple);
			e.ligne = NkString("Refusé : ");
			usize n = 0;
			const char *p = pourquoi.CStr();
			while (p[n] && p[n] != '\n' && n < 140u)
				++n;
			while (n > 0 && ((uint8)p[n] & 0xC0u) == 0x80u) // ne pas couper une lettre accentuee
				--n;
			e.ligne.Append(p, n);
			if (p[n] && p[n] != '\n')
				e.ligne.Append("…");
			return true;
		}

		bool NkTexOutillage::Jouer(const NkString &lignes, const NkString &ligne, NkTexEffet &e) {
			NkString avant, apres, r;
			mA.doc.Ecrire(avant);
			if (mA.doc.ExecuterTexte(lignes.CStr(), r, true)) {
				mA.Suivre();
				// « ligne 3 : » ne dit rien a qui a appele un outil
				const NkString::SizeType deux = r.StartsWith("ligne ") ? r.Find(" : ", 0) : NkString::npos;
				return Refuser(e, nullptr, deux == NkString::npos ? r : NkString(r.CStr() + deux + 3));
			}
			mA.doc.Ecrire(apres);
			mA.Suivre();
			e.ok = true;
			e.change = !(avant == apres);
			e.ligne = ligne;
			if (!e.change) {
				mA.doc.Annuler(); // un cran vide ne se garde pas
				mA.Suivre();
				e.texte = NkString("accepté, mais rien n'a changé : c'était déjà ainsi.");
				e.ligne.Append(" (déjà ainsi)");
			} else
				e.texte = NkString("fait.");
			return true;
		}

		void NkTexOutillage::Commencer() {
			mDebut = mA.doc.Graphe();
			mTuileDebut = mA.doc.Tuile();
			mVersionDebut = mA.doc.Version();
		}

		// ── LE GRAPHE, EN TEXTE ──────────────────────────────────────────────────
		void NkTexOutillage::Problemes(NkString &o) {
			NkString r;
			if (mA.doc.Executer("erreurs", r) && !(r == NkString("aucune erreur")) && !r.Empty())
				Ajout(o, "\nÀ vérifier : ", r.CStr());
		}

		void NkTexOutillage::VoirGraphe(const NkString &noeud, NkTexEffet &e) {
			const NkTexDocument &d = mA.doc;
			e.ok = true;
			e.ligne = NkString("Lecture du graphe");
			if (noeud.Empty()) {
				Ajout(e.texte, "« ", d.Titre().CStr(), " », tuile de ", NkTexEcrireNombre(d.Tuile()).CStr(), " m. Un nœud par ligne :\n");
				NkTexIADecrire(d, e.texte);
				Problemes(e.texte);
				return;
			}
			const NkString nom = Ref(noeud);
			NkString seul = nom;
			const NkString::SizeType point = nom.Find(".", 0);
			if (point != NkString::npos)
				seul = NkString(nom.CStr(), (usize)point);
			NkString t;
			d.Ecrire(t, false);
			const graph::NkNode *n = d.Graphe().Find(d.Trouve(seul.CStr()));
			NkString vu;
			const NkString prefixe = seul + NkString("_"), mot1 = NkString(" ") + seul + NkString("."), mot2 = NkString(" ") + prefixe, mot3 = NkString(" ") + seul + NkString(" "), mot4 = NkString(" ") + seul + NkString("\n");
			for (const char *p = t.CStr(); *p;) { // les lignes du document qui le nomment, lui ou les noeuds de sa couche
				NkString l;
				while (*p && *p != '\n')
					l.Append(*p++);
				if (*p)
					++p;
				const NkString c = l + NkString("\n");
				if (c.Find(mot1.CStr(), 0) != NkString::npos || c.Find(mot2.CStr(), 0) != NkString::npos || c.Find(mot3.CStr(), 0) != NkString::npos || c.Find(mot4.CStr(), 0) != NkString::npos)
					vu.Append(c);
			}
			if (vu.Empty()) {
				NkString q("pas de nœud ni de couche « ");
				Ajout(q, noeud.CStr(), " ». Les nœuds : ");
				bool premier = true;
				for (uint32 i = 0; i < d.Graphe().RawNodeCount(); ++i)
					if (const graph::NkNode *k = d.Graphe().RawNodeAt(i); k && k->alive) {
						Ajout(q, premier ? "" : ", ", k->label.CStr());
						premier = false;
					}
				Refuser(e, nullptr, q);
				return;
			}
			e.ligne = NkString("Lecture de « ") + seul + NkString(" »");
			Ajout(e.texte, vu.CStr());
			if (n) {
				NkString f;
				if (NkTexFiche(n->type.CStr(), f))
					Ajout(e.texte, "Ce type de nœud :\n", f.CStr());
			}
		}

		// ── REGARDER, COMPARER, PROPOSER ─────────────────────────────────────────
		void NkTexOutillage::Ajouter(const graph::NkNodeGraph &g, float32 tuile, const char *titre) {
			mVues.PushBack(Vue());
			Vue &v = mVues[mVues.Size() - 1];
			v.graphe = g;
			v.tuile = tuile;
			v.titre = NkString(titre);
		}

		bool NkTexOutillage::Regarder(const NkTexArguments &a, NkTexEffet &e) {
			mNoeud = Ref(a.Texte("noeud|nom|node"));
			if (!mNoeud.Empty() && !Est(mNoeud, "sortie") && mA.doc.Trouve(mNoeud.CStr()) == graph::NK_NODE_INVALID) {
				VoirGraphe(mNoeud, e); // le refus et la liste des noeuds
				if (e.ok) {			   // une couche : elle se regarde dans la matiere entiere
					e = NkTexEffet();
					mNoeud = NkString();
				} else
					return true;
			}
			if (Est(mNoeud, "sortie"))
				mNoeud = NkString();
			mGenre = Genre::NK_REGARDER;
			mVersionEnCours = mA.doc.Version();
			Ajouter(mA.doc.Graphe(), mA.doc.Tuile());
			return false;
		}

		bool NkTexOutillage::Comparer(const NkTexArguments &, NkTexEffet &e) {
			if (mA.doc.Version() == mVersionDebut) {
				e.ok = true;
				e.texte = NkString("Rien n'a encore changé depuis le début de la demande.");
				e.ligne = NkString("Comparaison avec le départ : rien n'a changé");
				return true;
			}
			mGenre = Genre::NK_COMPARER;
			mVersionEnCours = mA.doc.Version();
			Ajouter(mDebut, mTuileDebut);
			Ajouter(mA.doc.Graphe(), mA.doc.Tuile());
			return false;
		}

		bool NkTexOutillage::Variantes(const NkTexArguments &a, NkTexEffet &e) {
			static const char *const kAuto[][2] = {{"plus claire", "variante lumiere=1.35"}, {"plus sombre", "variante lumiere=0.6"}, {"plus chaude", "variante chaleur=0.7 saturation=1.1"}, {"un autre tirage", "variante graine=11"}};
			NkVector<NkTexProposition> p;
			const int32 l = a.Trouve("variantes|propositions|versions");
			for (uint32 i = 0; i < a.j.Taille(l) && i < 4u; ++i) {
				const int32 v = a.j.Element(l, i);
				NkTexProposition q;
				q.titre = a.j.TexteDe(v, "titre", a.j.TexteDe(v, "nom").CStr());
				const int32 c = a.j.Membre(v, "commandes") >= 0 ? a.j.Membre(v, "commandes") : a.j.Membre(v, "commande");
				if (a.j.EstTableau(c))
					for (uint32 k = 0; k < a.j.Taille(c); ++k)
						Ajout(q.commandes, a.j.Texte(a.j.Element(c, k)).CStr(), "\n");
				else
					q.commandes = a.j.Texte(c, a.j.EstTexte(v) ? a.j.Texte(v).CStr() : "");
				p.PushBack(q);
			}
			if (p.Empty()) {
				float32 n = 4.f;
				(void)NkTexLireNombre(a.Texte("nombre|combien").CStr(), n);
				for (int32 i = 0; i < 4 && i < (int32)n; ++i) {
					NkTexProposition q;
					q.titre = NkString(kAuto[i][0]);
					q.commandes = NkString(kAuto[i][1]);
					p.PushBack(q);
				}
			}
			NkString refus;
			mA.propositions.Clear();
			mGenre = Genre::NK_VARIANTES;
			mVersionEnCours = mA.doc.Version();
			Ajouter(mA.doc.Graphe(), mA.doc.Tuile());
			for (usize i = 0; i < p.Size(); ++i) {
				NkTexDocument essai;
				NkString t, r;
				mA.doc.Ecrire(t);
				(void)essai.Lire(t.CStr());
				NkVector<NkString> lignes;
				NkString prose, l2;
				NkTexIALire(essai, p[i].commandes.CStr(), lignes, prose);
				for (usize k = 0; k < lignes.Size(); ++k)
					Ajout(l2, lignes[k].CStr(), "\n");
				if (p[i].titre.Empty())
					p[i].titre = NkString("variante ") + Ent((int32)i + 1);
				if (l2.Empty() || Interdit(l2, r) || essai.ExecuterTexte(l2.CStr(), r, true)) {
					Ajout(refus, "« ", p[i].titre.CStr(), " » : ", l2.Empty() ? "aucune commande lisible" : r.CStr(), "\n");
					continue;
				}
				essai.Ecrire(p[i].document);
				mA.propositions.PushBack(p[i]);
				Ajouter(essai.Graphe(), essai.Tuile(), p[i].titre.CStr());
			}
			if (mA.propositions.Empty()) {
				mVues.Clear();
				return Refuser(e, NkTexTrouveOutil("proposer_variantes"), refus);
			}
			e.texte = refus.Empty() ? NkString() : NkString("Écartées : ") + refus;
			return false;
		}

		void NkTexOutillage::Calculer() {
			if (!mDossier.Empty()) { // des images a ecrire, depuis une copie de la matiere
				NkTexDocument d;
				mErreur = NkString();
				mEcrit = d.Lire(mTexteCopie.CStr(), &mErreur) && d.Exporter(mDossier.CStr(), mTaille, mErreur) && (!hote.Cuire || hote.Cuire(d.exporte.base, mErreur));
				mExporte = d.exporte;
				mExporte.cuit = mEcrit && hote.Cuire;
				return;
			}
			mImage = NkString();
			mNoeudVu = false;
			for (usize i = 0; i < mVues.Size(); ++i) {
				Vue &v = mVues[i];
				mMemoire.tuileM = v.tuile;
				v.ok = mMemoire.Calculer(v.graphe, 256, v.cartes, &v.erreur, !mNoeud.Empty());
				if (!v.ok)
					continue;
				NkTexMesurer(v.cartes, v.mesures);
				if (mNoeud.Empty())
					continue;
				// un noeud seul : son image prend la place de la couleur
				for (uint32 k = 0; k < v.graphe.RawNodeCount(); ++k) {
					const graph::NkNode *n = v.graphe.RawNodeAt(k);
					const NkTexImage *im = n && n->alive && Ref(n->label) == mNoeud ? mMemoire.ImageDe(n->id) : nullptr;
					if (!im || !im->Valide())
						continue;
					NkTexCartes c = v.cartes;
					c.couleur.Creer(im->w, im->h, 3);
					for (int32 y = 0; y < im->h; ++y)
						for (int32 x = 0; x < im->w; ++x)
							for (int32 q = 0; q < 3; ++q)
								c.couleur.px[(usize)((y * im->w + x) * 3 + q)] = im->Canal(x, y, q);
					NkTexMesurer(c, mMesuresNoeud);
					mNoeudVu = true;
					if (images)
						(void)NkTexPngBase64(c.couleur, mImage);
				}
			}
			if (!images || !mImage.Empty() || mVues.Empty() || !mVues[mVues.Size() - 1].ok)
				return;
			NkTexImage p;
			if (mGenre == Genre::NK_VARIANTES) { // la matiere de maintenant, puis les variantes, de gauche a droite
				p.Creer((int32)mVues.Size() * 200, 196, 3);
				for (usize i = 0; i < p.px.Size(); ++i)
					p.px[i] = 1.f;
				for (usize i = 0; i < mVues.Size(); ++i) {
					NkTexImage t;
					if (!mVues[i].ok || !NkTexRepete(mVues[i].cartes.couleur, 196, 1, t))
						continue;
					for (int32 y = 0; y < 196; ++y)
						for (int32 x = 0; x < 196; ++x)
							for (int32 k = 0; k < 3; ++k) {
								const float32 q = t.Canal(x, y, k);
								p.px[(usize)((y * p.w + (int32)i * 200 + x) * 3 + k)] = NkTexVersSRGB(q < 0.f ? 0.f : q > 1.f ? 1.f : q);
							}
				}
			} else if (!NkTexPlanche(mVues[mVues.Size() - 1].cartes, mGenre == Genre::NK_COMPARER && mVues[0].ok ? &mVues[0].cartes : nullptr, 256, p))
				return;
			(void)NkTexPngBase64(p, mImage);
		}

		bool NkTexOutillage::Geste(NkTexEffet &e) {
			NkString r;
			bool ok = false;
			if (Est(mGeste.CStr(), "poser_sur_objet")) {
				ok = mA.doc.Executer((NkString("appliquer") + (mObjet.Empty() ? NkString() : NkString(" ") + Cite(mObjet))).CStr(), r);
				e.ligne = NkString("Matière posée sur ") + (mObjet.Empty() ? NkString("l'objet choisi") : NkString("« ") + mObjet + NkString(" »"));
			} else if (Est(mGeste.CStr(), "enregistrer")) {
				ok = !mA.chemin.Empty() ? mA.Enregistrer(mA.chemin.CStr()) : hote.Enregistrer && hote.Enregistrer(hote.donnees, mA, r);
				if (!mA.chemin.Empty() && r.Empty())
					r = mA.message;
				if (!ok && r.Empty())
					r = NkString("cette matière n'a pas encore de fichier : l'utilisateur choisit où, avec le bouton Enregistrer.");
				e.ligne = NkString("Matière enregistrée");
			} else {
				ok = hote.Exporter && hote.Exporter(hote.donnees, mA, mTaille, r);
				if (!ok && r.Empty())
					r = NkString("l'utilisateur choisit le dossier, avec le bouton Exporter les images.");
				e.ligne = NkString("Images exportées");
			}
			if (!ok)
				return Refuser(e, nullptr, r);
			e.ok = true;
			e.texte = r.Empty() ? NkString("fait.") : r;
			return true;
		}

		void NkTexOutillage::Conclure(NkTexEffet &e) {
			if (!mDossier.Empty()) {
				mDossier = mTexteCopie = NkString();
				if (!mEcrit) {
					(void)Refuser(e, nullptr, mErreur);
					return;
				}
				if (mA.doc.Version() == mVersionCopie) { // sinon la main a change la matiere : le geste refait ses images
					mA.doc.exporte = mExporte;
					mA.doc.exporte.version = mVersionCopie;
				}
				(void)Geste(e);
				return;
			}
			const Vue *v = mVues.Empty() ? nullptr : &mVues[mVues.Size() - 1];
			e.ok = v && v->ok;
			if (!e.ok) {
				const NkString erreur = v ? v->erreur : NkString("rien à regarder");
				mVues.Clear();
				mNoeud = NkString();
				(void)Refuser(e, nullptr, NkString("l'image ne se calcule pas : ") + erreur);
				return;
			}
			e.image = mImage;
			if (mGenre == Genre::NK_VARIANTES) {
				for (usize i = 0; i + 1 < mVues.Size() && i < mA.propositions.Size(); ++i) {
					NkTexProposition &p = mA.propositions[i];
					NkString d;
					if (mVues[i + 1].ok) {
						p.image.De(mVues[i + 1].cartes.couleur, true, 128);
						(void)NkTexDireChangement(mVues[0].cartes, mVues[0].mesures, mVues[i + 1].cartes, mVues[i + 1].mesures, d);
					}
					Ajout(e.texte, Ent((int32)i + 1).CStr(), ". « ", p.titre.CStr(), " » : ");
					Ajout(e.texte, d.CStr(), "\n");
				}
				e.texte.Append("L'utilisateur les voit et peut en choisir une. La matière n'a pas changé. Ne choisis pas à sa place : dis-lui ce que tu proposes.");
				e.ligne = Ent((int32)mA.propositions.Size()) + NkString(mA.propositions.Size() > 1u ? " variantes à choisir" : " variante à choisir");
			} else if (mGenre == Genre::NK_COMPARER) {
				e.texte = NkString("Depuis le début de la demande : ");
				NkString d;
				if (mVues[0].ok)
					(void)NkTexDireChangement(mVues[0].cartes, mVues[0].mesures, v->cartes, v->mesures, d);
				e.texte.Append(d);
				e.ligne = NkString("Comparaison avec le départ : ") + d;
				e.texte.Append("\nAvant : ");
				NkTexDireMesures(mVues[0].mesures, e.texte);
				e.texte.Append("\nMaintenant : ");
				NkTexDireMesures(v->mesures, e.texte);
				if (!e.image.Empty())
					e.texte.Append("\nL'image : en haut avant, en bas maintenant ; à gauche la tuile à plat, à droite sur une boule.");
			} else if (!mNoeud.Empty() && mNoeudVu) {
				Ajout(e.texte, "L'image du nœud « ", mNoeud.CStr(), " » seul. ");
				NkString m;
				NkTexDireMesures(mMesuresNoeud, m);
				const NkString::SizeType fin = m.Find(" Surface ", 0); // la surface est celle de la matiere, pas du noeud
				e.texte.Append(m.CStr(), fin == NkString::npos ? m.Length() : fin);
				e.ligne = NkString("Regard sur « ") + mNoeud + NkString(" »");
			} else {
				NkTexDireMesures(v->mesures, e.texte);
				if (mVu.couleur.Valide() && mVersionVue != mVersionEnCours) {
					NkString d;
					(void)NkTexDireChangement(mVu, mMesuresVues, v->cartes, v->mesures, d);
					Ajout(e.texte, "\nDepuis ton dernier regard : ", d.CStr());
				}
				if (!e.image.Empty())
					e.texte.Append("\nL'image : à gauche la tuile à plat, à droite la matière sur une boule.");
				e.ligne = NkString("Regard sur le résultat");
				mVu = v->cartes;
				mMesuresVues = v->mesures;
				mVersionVue = mVersionEnCours;
				Problemes(e.texte);
			}
			mVues.Clear();
			mNoeud = NkString();
			mImage = NkString();
		}

		// ── APPELER ──────────────────────────────────────────────────────────────
		bool NkTexOutillage::Interdit(const NkString &lignes, NkString &pourquoi) const {
			for (const char *p = lignes.CStr(); *p;) {
				NkString l, mot;
				while (*p && *p != '\n')
					l.Append(*p++);
				if (*p)
					++p;
				l.Trim();
				for (usize i = 0; i < l.Length() && l[i] != ' '; ++i)
					mot.Append(l[i]);
				const char *k = NkTexVerbe(NkTexNormalise(mot.CStr()).CStr());
				const NkString v(k ? k : "");
				const char *autre = Est(v, "exporter") || Est(v, "apercu") ? "exporter" : Est(v, "appliquer") ? "poser_sur_objet" : Est(v, "annuler") ? "annuler" : Est(v, "retablir") ? "retablir" : nullptr;
				if (autre) {
					Ajout(pourquoi, "« ", v.CStr(), " » ne se joue pas en ligne de commande : appelle l'outil ", autre, ".");
					return true;
				}
				// un chemin de fichier : seulement s'il vient de l'utilisateur
				if (Est(v, "ajouter") || Est(v, "regler") || Est(v, "palette") || Est(v, "pile")) {
					NkString m;
					bool cite = false;
					for (const char *q = l.CStr();; ++q) {
						if (*q && !(*q == '"') && (cite || !(*q == ' ' || *q == '='))) {
							m.Append(*q);
							continue;
						}
						if (*q == '"')
							cite = !cite;
						if (!m.Empty() && Chemin(m) && parole.Find(m.CStr(), 0) == NkString::npos) {
							Ajout(pourquoi, "« ", m.CStr(), " » est un fichier que l'utilisateur n'a pas donné : demande-lui son chemin.");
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

		bool NkTexOutillage::Appeler(const char *nom, const char *arguments, NkTexEffet &e) {
			e = NkTexEffet();
			mVues.Clear();
			mNoeud = mDossier = NkString();
			const NkTexOutil *o = NkTexTrouveOutil(nom);
			if (!o) {
				NkString q("pas d'outil « ");
				Ajout(q, nom ? nom : "", " ». Les outils : ");
				for (uint32 i = 0; i < kNb; ++i)
					Ajout(q, i ? ", " : "", kOutils[i].nom);
				q.Append(".");
				return Refuser(e, nullptr, q);
			}
			const NkString n(o->nom);
			NkTexArguments a;
			NkString erreur;
			if (!a.Lire(arguments, erreur))
				return Refuser(e, o, NkString("les arguments ne sont pas un objet JSON lisible (") + erreur + NkString(")."));
			auto Manque = [&](const char *quoi) { return Refuser(e, o, NkString("il manque « ") + NkString(quoi) + NkString(" ».")); };
			auto Ferme = [&]() { // rien d'ouvert : lire n'a pas d'objet
				e.ok = true;
				e.texte = NkString("Aucune matière n'est ouverte. partir_de en commence une depuis la bibliothèque ; creer_noeud part d'un gris uni.");
				e.ligne = NkString("Aucune matière ouverte");
				return true;
			};
			/// Les membres d'un objet en « cle=valeur », et la meme chose pour l'utilisateur.
			auto Reglages = [&](int32 objet, const char *sauf, NkString &cmd, NkString &vu) {
				for (uint32 k = 0; k < a.j.Taille(objet); ++k) {
					const NkString c = Ref(NkString(a.j.Cle(objet, k)));
					if (c.Empty() || Dans(sauf, c) || a.j.GenreDe(a.j.Element(objet, k)) == converse::NkJsonDoc::NUL)
						continue;
					const NkString v = a.Valeur(a.j.Element(objet, k));
					Ajout(cmd, " ", c.CStr(), "=", Cite(v).CStr());
					Ajout(vu, vu.Empty() ? "" : ", ", c.CStr(), " = ", v.CStr());
				}
			};

			// ── lire ─────────────────────────────────────────────────────────
			if (Est(n, "catalogue")) {
				const NkString t = a.Texte("type|noeud|nom");
				e.ok = true;
				if (t.Empty()) {
					e.ligne = NkString("Lecture du catalogue des nœuds");
					// (16/12) une centaine de types : la phrase de chacun remplirait la mémoire d'un petit modèle. Les titres, par
					// famille ; les phrases, pour la famille demandée.
					const NkString f = NkTexNormalise(a.Texte("famille|categorie").CStr());
					for (uint32 i = 0; i < NkTexNatureCount(); ++i) {
						const NkTexNature &q = NkTexNatureAt(i);
						bool premier = true; // la première de sa famille ouvre la ligne, et y met toutes les autres
						for (uint32 j = 0; j < i; ++j)
							premier = premier && !Est(NkTexNatureAt(j).categorie, q.categorie);
						const bool voulue = !f.Empty() && NkTexNormalise(q.categorie) == f;
						if (voulue)
							Ajout(e.texte, q.cle, " : ", q.aide, "\n");
						else if (f.Empty() && premier) {
							Ajout(e.texte, q.categorie, " : ");
							for (uint32 j = i; j < NkTexNatureCount(); ++j)
								if (Est(NkTexNatureAt(j).categorie, q.categorie))
									Ajout(e.texte, j == i ? "" : ", ", NkTexNatureAt(j).cle, " (", NkTexNatureAt(j).titre, ")");
							e.texte.Append("\n");
						}
					}
					if (e.texte.Empty()) {
						e.ok = false;
						return Refuser(e, o, NkString("pas de famille « ") + f + NkString(" » : Source, Base, Motif, Bruit, Filtre, Deformer, Relief, Couleur, Melange."));
					}
					e.texte.Append("catalogue avec un type donne ses prises et ses réglages ; avec une famille, à quoi sert chacun.");
					return true;
				}
				NkString f;
				if (!NkTexFiche(t.CStr(), f)) {
					for (uint32 i = 0; i < NkTexNatureCount(); ++i)
						Ajout(f, i ? ", " : " Les types : ", NkTexNatureAt(i).cle);
					return Refuser(e, o, f);
				}
				e.texte = f;
				e.ligne = NkString("Lecture du nœud « ") + NkString(NkTexTrouveNature(t.CStr())->titre) + NkString(" »");
				return true;
			}
			if (Est(n, "bibliotheque")) {
				const NkString m = a.Texte("mots|recherche|matiere|nom|query");
				const NkTexModele *proche = m.Empty() ? nullptr : NkTexModeleProche(m.CStr());
				e.ok = true;
				e.ligne = NkString("Lecture de la bibliothèque");
				if (proche)
					Ajout(e.texte, "La plus proche de « ", m.CStr(), " » : ", proche->cle, ".\n");
				else if (!m.Empty())
					Ajout(e.texte, "Aucune ne s'appelle « ", m.CStr(), " » : prends la plus ressemblante et change-la, ou construis-la nœud par nœud.\n");
				for (uint32 i = 0; i < NkTexModeleCount(); ++i)
					Ajout(e.texte, i ? ", " : "Toutes : ", NkTexModeleAt(i).cle, " (", NkTexModeleAt(i).titre, ")");
				return true;
			}
			if (Est(n, "voir_graphe")) {
				if (!mA.ouvert)
					return Ferme();
				VoirGraphe(a.Texte("noeud|nom|couche|node"), e);
				return true;
			}
			if (Est(n, "regarder"))
				return mA.ouvert ? Regarder(a, e) : Ferme();
			if (Est(n, "comparer"))
				return mA.ouvert ? Comparer(a, e) : Ferme();
			if (Est(n, "proposer_variantes"))
				return mA.ouvert ? Variantes(a, e) : Ferme();

			// ── l'historique ─────────────────────────────────────────────────
			if (Est(n, "annuler") || Est(n, "retablir")) {
				float32 v = 1.f;
				(void)NkTexLireNombre(a.Texte("etapes|nombre|steps|combien").CStr(), v);
				int32 fait = 0;
				while (fait < (int32)v && fait < 100 && (Est(n, "annuler") ? mA.Annuler() : mA.Retablir()))
					++fait;
				if (!fait)
					return Refuser(e, nullptr, NkString(Est(n, "annuler") ? "il n'y a plus rien à annuler." : "il n'y a rien à rétablir."));
				e.ok = e.change = true;
				Ajout(e.texte, Est(n, "annuler") ? "annulé, " : "rétabli, ", Ent(fait).CStr(), fait > 1 ? " changements." : " changement.");
				e.ligne = NkString(Est(n, "annuler") ? "Annulé" : "Rétabli");
				if (fait > 1)
					e.ligne = e.ligne + NkString(", ") + Ent(fait) + NkString(" étapes");
				return true;
			}

			// ── l'application ────────────────────────────────────────────────
			if (Est(n, "poser_sur_objet") || Est(n, "enregistrer") || Est(n, "exporter")) {
				if (!mA.ouvert)
					return Ferme();
				mGeste = NkString(n);
				mObjet = a.Texte("objet|nom|object");
				const bool poser = Est(n, "poser_sur_objet");
				float32 t = 1024.f;
				if (!poser)
					(void)NkTexLireNombre(a.Texte("taille|size|resolution").CStr(), t);
				mTaille = (int32)(t < 16.f ? 16.f : t > 4096.f ? 4096.f : t);
				if (Est(n, "enregistrer") || !hote.Dossier)
					return Geste(e);
				NkString pq;
				if (!hote.Dossier(hote.donnees, mA, poser ? mObjet.CStr() : nullptr, mDossier, pq) || mDossier.Empty()) {
					mDossier = NkString();
					return Refuser(e, nullptr, pq);
				}
				mA.doc.Ecrire(mTexteCopie);
				mVersionCopie = mA.doc.Version();
				return false;
			}

			// ── commencer ────────────────────────────────────────────────────
			if (Est(n, "partir_de")) {
				const NkString m = a.Texte("matiere|modele|nom|cle|material|type");
				if (m.Empty())
					return Manque("matiere");
				const NkString q = NkTexNormalise(m.CStr());
				if (Dans("vierge|vide|rien|zero|gris|neuf|blanc", q)) {
					mA.Vierge();
					e.ok = e.change = true;
					e.texte = NkString("fait : un gris uni. Le nœud « couleur » (uniforme) alimente sortie.couleur.");
					e.ligne = NkString("Départ d'une matière vierge");
					return true;
				}
				const NkTexModele *k = NkTexTrouveModele(m.CStr());
				const NkTexModele *p = k ? k : NkTexModeleProche(m.CStr());
				if (!p) {
					NkString r("pas de matière « ");
					Ajout(r, m.CStr(), " ». Il y a : ");
					for (uint32 i = 0; i < NkTexModeleCount(); ++i)
						Ajout(r, i ? ", " : "", NkTexModeleAt(i).cle);
					r.Append(". Prends la plus ressemblante et change-la, ou pars de vierge.");
					return Refuser(e, nullptr, r);
				}
				if (!mA.Choisir(p->cle))
					return Refuser(e, o, mA.message);
				e.ok = e.change = true;
				e.texte = NkString("fait");
				if (!k)
					Ajout(e.texte, ", avec la plus proche de « ", m.CStr(), " » : ", p->cle);
				e.texte.Append(". Le graphe :\n");
				NkTexIADecrire(mA.doc, e.texte);
				e.ligne = NkString("Départ de la matière « ") + NkString(p->titre) + NkString(" »");
				return true;
			}

			// ── changer ──────────────────────────────────────────────────────
			if (Est(n, "choisir_variante")) {
				float32 v = 0.f;
				if (!NkTexLireNombre(a.Texte("numero|variante|rang|index").CStr(), v) || v < 1.f || v > (float32)mA.propositions.Size())
					return Refuser(e, o, mA.propositions.Empty() ? NkString("aucune variante n'est proposée : proposer_variantes d'abord.") : NkString("un numéro de 1 à ") + Ent((int32)mA.propositions.Size()) + NkString("."));
				const NkString titre = mA.propositions[(usize)v - 1u].titre;
				if (!mA.Prendre((uint32)v - 1u))
					return Refuser(e, o, mA.message);
				e.ok = e.change = true;
				e.texte = NkString("fait : la variante « ") + titre + NkString(" » est la matière.");
				e.ligne = NkString("Variante choisie : ") + titre;
				return true;
			}
			const bool seul = mA.ouvert; // a l'accueil, un outil qui change commence par ouvrir une matiere grise
			NkString cmd, vu;
			if (Est(n, "creer_noeud")) {
				const NkString t = a.Texte("type|genre|kind");
				if (t.Empty())
					return Manque("type");
				const NkTexNature *nat = NkTexTrouveNature(t.CStr());
				if (!nat) {
					NkString r("pas de type de nœud « ");
					Ajout(r, t.CStr(), " ». Il y a : ");
					for (uint32 i = 0; i < NkTexNatureCount(); ++i)
						Ajout(r, i ? ", " : "", NkTexNatureAt(i).cle);
					return Refuser(e, o, r);
				}
				if (!seul)
					mA.Vierge();
				NkString nomme = Ref(a.Texte("nom|name|id"));
				if (nomme.Empty()) { // un nom libre : il faut pouvoir le relier dans la meme demande
					nomme = NkString(nat->cle);
					for (int32 i = 2; mA.doc.Trouve(nomme.CStr()) != graph::NK_NODE_INVALID && i < 999; ++i)
						nomme = NkString(nat->cle) + Ent(i);
				}
				Ajout(cmd, "ajouter ", nat->cle, " ", nomme.CStr());
				const int32 reg = a.Trouve("reglages|parametres|parameters|settings|proprietes|valeurs");
				Reglages(a.j.EstObjet(reg) ? reg : a.j.Racine(), a.j.EstObjet(reg) ? "" : "type|genre|kind|nom|name|id|entrees|inputs|vers|to|reglages|parametres|parameters|settings|proprietes|valeurs", cmd, vu);
				if (a.j.EstTexte(reg) && a.j.Texte(reg).Find("\n", 0) == NkString::npos)
					Ajout(cmd, " ", a.j.Texte(reg).CStr());
				cmd.Append("\n");
				const int32 ent = a.Trouve("entrees|inputs|entree");
				for (uint32 k = 0; k < a.j.Taille(ent); ++k) {
					const NkString prise = Ref(NkString(a.j.Cle(ent, k))), v = a.Valeur(a.j.Element(ent, k));
					float32 x = 0.f, c[3];
					if (prise.Empty() || v.Empty())
						continue;
					if (NkTexLireNombre(v.CStr(), x) || (v[0] == '#' && NkTexLireCouleur(v.CStr(), c)))
						Ajout(cmd, "regler ", (nomme + NkString(" ") + prise).CStr(), "=", Cite(v).CStr(), "\n");
					else
						Ajout(cmd, "relier ", Ref(v).CStr(), " -> ", (nomme + NkString(".") + prise).CStr(), "\n");
				}
				const int32 vers = a.Trouve("vers|to|sortie|alimente");
				for (uint32 k = 0; k < (a.j.EstTableau(vers) ? a.j.Taille(vers) : vers >= 0 ? 1u : 0u); ++k) {
					const NkString v = Ref(a.j.Texte(a.j.EstTableau(vers) ? a.j.Element(vers, k) : vers));
					if (!v.Empty())
						Ajout(cmd, "relier ", nomme.CStr(), " -> ", v.CStr(), "\n");
				}
				NkString r;
				if (Interdit(cmd, r))
					return Refuser(e, o, r);
				NkString l("Nœud « ");
				Ajout(l, nomme.CStr(), " » ajouté (", nat->titre, ")");
				Jouer(cmd, l, e);
				if (e.ok && !sRefusAvale) {
					bool lu = false;
					const graph::NkNodeId id = mA.doc.Trouve(nomme.CStr());
					for (uint32 k = 0; k < mA.doc.Graphe().LinkCount() && !lu; ++k)
						lu = mA.doc.Graphe().LinkAt(k) && mA.doc.Graphe().LinkAt(k)->fromNode == id;
					Ajout(e.texte, " Nom du nœud : ", nomme.CStr(), ".", lu || Est(NkString(nat->cle), "sortie") ? "" : " Il n'alimente encore rien : relie-le, sinon il ne se voit pas.");
				} else if (!e.ok)
					Ajout(e.texte, "\nExemple juste : ", o->exemple);
				return true;
			}
			if (Est(n, "relier") || Est(n, "couper")) {
				const NkString de = Ref(a.Texte("de|from|source|depuis")), vers = Ref(a.Texte("vers|to|cible|destination|prise|entree"));
				if (vers.Empty() || (de.Empty() && Est(n, "relier")))
					return Manque(vers.Empty() ? "vers" : "de");
				if (Est(n, "relier"))
					Ajout(cmd, "relier ", de.CStr(), " -> ", vers.CStr());
				else
					Ajout(cmd, "delier ", vers.CStr());
				Jouer(cmd, Est(n, "relier") ? NkString("Lien : ") + de + NkString(" → ") + vers : NkString("Lien coupé sur ") + vers, e);
				return true;
			}
			if (Est(n, "regler")) {
				const NkString q = Ref(a.Texte("noeud|nom|node|name|id"));
				if (q.Empty())
					return Manque("noeud");
				const int32 reg = a.Trouve("reglages|parametres|parameters|settings|proprietes|valeurs");
				if (a.j.EstTexte(reg)) // « colonnes=8 joint=0.05 », tel quel
					Ajout(cmd, " ", a.j.Texte(reg).CStr());
				else
					Reglages(a.j.EstObjet(reg) ? reg : a.j.Racine(), a.j.EstObjet(reg) ? "" : "noeud|nom|node|name|id", cmd, vu);
				const NkString un = a.Texte("reglage|parametre|setting"); // {"noeud":..,"reglage":"joint","valeur":0.05}
				if (!un.Empty() && a.Trouve("valeur|value") >= 0) {
					const NkString v = a.Texte("valeur|value");
					cmd = NkString(" ") + Ref(un) + NkString("=") + Cite(v);
					vu = Ref(un) + NkString(" = ") + v;
				}
				if (cmd.Empty() || cmd.Find("\n", 0) != NkString::npos)
					return Manque("reglages");
				cmd = NkString("regler ") + q + cmd;
				NkString r;
				if (Interdit(cmd, r))
					return Refuser(e, o, r);
				Jouer(cmd, NkString("Réglage de « ") + q + NkString(vu.Empty() ? " »" : " » : ") + vu, e);
				if (!e.ok)
					Ajout(e.texte, " (catalogue avec le type du nœud donne ses réglages)");
				return true;
			}
			if (Est(n, "retirer")) {
				const NkString q = Ref(a.Texte("nom|noeud|couche|name|node|layer"));
				if (q.Empty())
					return Manque("nom");
				Jouer(NkString("retirer ") + q, NkString("« ") + q + NkString(" » retiré"), e);
				return true;
			}
			if (Est(n, "poser_couche")) {
				NkString q = Ref(a.Texte("nom|name|couche|layer"));
				if (q.Empty())
					q = Ref(a.Texte("matiere|motif|material|type"));
				if (q.Empty())
					return Manque("nom");
				if (!seul)
					mA.Vierge();
				NkString cle;
				for (uint32 k = 0; k < a.j.Taille(a.j.Racine()); ++k) { // « matiere » prend aussi un mot : parquet -> bois
					const NkString c = Ref(NkString(a.j.Cle(a.j.Racine(), k)));
					if (Dans("nom|name|couche|layer", c))
						continue;
					NkString v = a.Valeur(a.j.Element(a.j.Racine(), k));
					if (v.Empty())
						continue;
					if (Dans("matiere|material|modele", c) && !NkTexTrouveModele(v.CStr()))
						if (const NkTexModele *p = NkTexModeleProche(v.CStr()))
							v = NkString(p->cle);
					Ajout(cmd, " ", Est(c, "material") ? "matiere" : c.CStr(), "=", Cite(v).CStr());
				}
				Jouer(NkString("couche ") + q + cmd, NkString("Couche « ") + q + NkString(" » posée"), e);
				if (!e.ok)
					Ajout(e.texte, "\nLes motifs : ", NkTexCoucheMotifs(), ". Exemple juste : ", o->exemple);
				return true;
			}
			if (Est(n, "voir_calques")) {
				e.ok = true;
				e.ligne = NkString("Lecture des calques");
				NkTexPileTexte(mA.doc, e.texte);
				return true;
			}
			if (Est(n, "ajouter_calque") || Est(n, "regler_calque") || Est(n, "ranger_calque") || Est(n, "retirer_calque")) {
				const NkString brut = a.Texte("nom|name|calque|layer|titre"), nom = Cite(brut), copie = a.Texte("copie_de|dupliquer|duplicate");
				if (brut.Empty())
					return Manque("nom");
				const bool ajoute = Est(n, "ajouter_calque"), range = Est(n, "ranger_calque");
				NkString masque, dit, genre = Ref(a.Texte("genre|type|kind"));
				if (Est(n, "retirer_calque"))
					cmd = NkString("pile retirer ") + nom;
				else if (ajoute && !copie.Empty())
					cmd = NkString("pile dupliquer ") + Cite(copie) + NkString(" ") + nom;
				for (uint32 k = 0; k < a.j.Taille(a.j.Racine()) && cmd.Empty(); ++k) {
					const int32 el = a.j.Element(a.j.Racine(), k);
					const NkString c = Ref(NkString(a.j.Cle(a.j.Racine(), k)));
					if (Dans("nom|name|calque|layer|titre|genre|type|kind|copie_de", c) || a.j.GenreDe(el) == converse::NkJsonDoc::NUL)
						continue;
					NkString v = a.Valeur(el);
					if (a.j.EstObjet(el)) { // « reglages » d'un filtre, « modes » par carte
						const bool modes = Dans("modes|mode", c);
						for (uint32 q = 0; q < a.j.Taille(el); ++q)
							Ajout(dit, modes ? " mode." : " ", Ref(NkString(a.j.Cle(el, q))).CStr(), "=", Cite(a.Valeur(a.j.Element(el, q))).CStr());
						continue;
					}
					if (v.Empty())
						continue;
					if (ajoute && Dans("matiere|material|modele", c) && !NkTexTrouveModele(v.CStr()))
						if (const NkTexModele *p = NkTexModeleProche(v.CStr()))
							v = NkString(p->cle);
					if (range && Dans("sur|sous", c))
						Ajout(cmd, "pile ", c.CStr(), " ", nom.CStr(), (NkString(" ") + Cite(v)).CStr());
					else if (range && Dans("geste|sens|direction", c))
						Ajout(cmd, "pile ", Ref(v).CStr(), " ", nom.CStr());
					else if (range && Est(c.CStr(), "dossier"))
						Ajout(cmd, "pile dossier ", nom.CStr(), " ", Cite(v).CStr());
					else if (!ajoute && !range && Est(c.CStr(), "masque"))
						masque = NkString("\npile masque ") + nom + NkString(" ") + Cite(v) + masque;
					else if (!ajoute && !range && Dans("quantite|echelle|inverse|graine", c))
						Ajout(masque, " ", c.CStr(), "=", Cite(v).CStr());
					else if (!ajoute && !range && Dans("nouveau_nom|renommer", c))
						vu = Cite(v);
					else
						Ajout(dit, " ", Est(c.CStr(), "material") || Est(c.CStr(), "modele") ? "matiere" : c.CStr(), "=", Cite(v).CStr());
				}
				if (cmd.Empty() && range)
					return Manque("sur");
				if (cmd.Empty() && ajoute) {
					if (genre.Empty()) // ce qu'il donne dit ce qu'il veut
						genre = NkString(a.Trouve("matiere|material|modele") >= 0 ? "matiere" : a.Trouve("fichier|file") >= 0 ? "image" : a.Trouve("filtre|filter") >= 0 ? "reglage" : a.Trouve("motif|pattern") >= 0 ? "motif" : "couleur");
					cmd = NkString("pile ajouter ") + genre + NkString(" ") + nom + dit;
					if (!seul)
						mA.Vierge();
				} else if (cmd.Empty()) {
					if (!masque.Empty() && !masque.StartsWith("\n"))
						return Refuser(e, o, NkString("« quantite », « echelle » et « inverse » vont avec « masque »."));
					cmd = (dit.Empty() ? NkString() : NkString("pile regler ") + nom + dit) + masque + (vu.Empty() ? NkString() : NkString("\npile renommer ") + nom + NkString(" ") + vu);
					if (cmd.Empty())
						return Manque("opacite");
				}
				NkString r;
				if (Interdit(cmd, r))
					return Refuser(e, o, r);
				Jouer(cmd, NkString("Calque « ") + brut + NkString(ajoute ? " » posé" : range ? " » rangé" : Est(n, "regler_calque") ? " » réglé" : " » retiré"), e);
				if (e.ok) {
					Ajout(e.texte, "\n");
					NkTexPileTexte(mA.doc, e.texte); // la pile d'apres : il voit ce qu'il a fait
				}
				return true;
			}
			if (Est(n, "changer_couleurs")) {
				const int32 l = a.Trouve("couleurs|couleur|colors|color|palette");
				if (l < 0)
					return Manque("couleurs");
				const NkString q = Ref(a.Texte("noeud|couche|nom|node|cible"));
				if (!q.Empty())
					Ajout(cmd, " ", q.CStr());
				NkString seule;
				int32 lues = 0;
				for (uint32 k = 0; k < (a.j.EstTableau(l) ? a.j.Taille(l) : 1u); ++k) {
					const NkString c = a.j.Texte(a.j.EstTableau(l) ? a.j.Element(l, k) : l);
					NkString un;
					for (const char *p = c.CStr();; ++p) { // « #a ; #b » ou « rouge, noir » dans une seule chaine
						if (*p && *p != ',' && *p != ';') {
							un.Append(*p);
							continue;
						}
						un.Trim();
						if (!un.Empty()) {
							float32 x[3];
							const NkString norme = Ref(un);
							const bool nom2 = un[0] != '#' && NkTexLireCouleur(norme.CStr(), x); // « bleu marine » : en un mot
							Ajout(cmd, " ", nom2 ? norme.CStr() : Cite(un).CStr());
							Ajout(vu, vu.Empty() ? "" : ", ", un.CStr());
							seule = ++lues == 1 && (nom2 || NkTexLireCouleur(un.CStr(), x)) ? un : NkString();
						}
						un = NkString();
						if (!*p)
							break;
					}
				}
				float32 c1[3], nu[3];
				if (!seule.Empty() && (NkTexLireCouleur(seule.CStr(), c1) || NkTexLireCouleur(Ref(seule).CStr(), c1))) {
					// une seule couleur : la matiere la prend du sombre au clair, au lieu de devenir un aplat
					cmd = q.Empty() ? NkString() : NkString(" ") + q;
					const float32 kL[3] = {0.55f, 1.f, 1.4f};
					for (float32 l : kL) {
						NkTexTeinter(c1, 0.f, 1.f, l, nu);
						Ajout(cmd, " ", NkTexEcrireCouleur(nu).CStr());
					}
					vu = vu + NkString(" et ses nuances");
				}
				cmd = NkString("palette") + cmd;
				NkString r;
				if (vu.Empty() || Interdit(cmd, r))
					return Refuser(e, o, vu.Empty() ? NkString("aucune couleur lisible.") : r);
				if (!seul)
					mA.Vierge();
				Jouer(cmd, NkString("Couleurs") + (q.Empty() ? NkString() : NkString(" de « ") + q + NkString(" »")) + NkString(" : ") + vu, e);
				return true;
			}
			if (Est(n, "ajuster")) {
				const NkString q = Ref(a.Texte("noeud|couche|nom|node"));
				const int32 reg = a.Trouve("reglages|parametres|settings|valeurs");
				Reglages(a.j.EstObjet(reg) ? reg : a.j.Racine(), "noeud|couche|nom|node", cmd, vu);
				if (cmd.Empty())
					return Refuser(e, o, NkString("rien à ajuster : lumiere, saturation, teinte, chaleur, taille, nombre, mat, brillant, relief ou graine."));
				Jouer((q.Empty() || Est(q, "sortie") ? NkString("variante") : NkString("regler ") + q) + cmd, NkString("Ajusté : ") + vu, e);
				return true;
			}
			if (Est(n, "nommer")) {
				const NkString t = a.Texte("titre|nom|name|title"), tu = a.Texte("tuile|taille");
				if (t.Empty() && tu.Empty())
					return Manque("titre");
				if (!t.Empty())
					Ajout(cmd, "titre ", Entre(t).CStr(), "\n");
				if (!tu.Empty())
					Ajout(cmd, "tuile ", Cite(tu).CStr(), "\n");
				Jouer(cmd, t.Empty() ? NkString("Tuile de ") + tu + NkString(" m") : NkString("Titre : ") + t, e);
				return true;
			}
			if (Est(n, "executer")) {
				const int32 c = a.Trouve("commandes|commande|lignes|texte|commands|script");
				NkString t;
				if (a.j.EstTableau(c))
					for (uint32 k = 0; k < a.j.Taille(c); ++k)
						Ajout(t, a.j.Texte(a.j.Element(c, k)).CStr(), "\n");
				else
					t = a.j.Texte(c);
				NkVector<NkString> lignes;
				NkString prose, r;
				NkTexIALire(mA.doc, t.CStr(), lignes, prose);
				for (usize i = 0; i < lignes.Size(); ++i)
					Ajout(cmd, lignes[i].CStr(), "\n");
				if (cmd.Empty())
					return Refuser(e, o, NkString("aucune commande lisible."));
				if (Interdit(cmd, r))
					return Refuser(e, o, r);
				if (!seul)
					mA.Vierge();
				NkString dit;
				NkTexIARaconter(lignes, dit);
				Jouer(cmd, dit.Empty() ? Ent((int32)lignes.Size()) + NkString(lignes.Size() > 1u ? " commandes jouées" : " commande jouée") : NkString("Commandes : ") + dit, e);
				return true;
			}
			return Refuser(e, nullptr, NkString("outil sans action."));
		}

	} // namespace textures
} // namespace nkentseu
