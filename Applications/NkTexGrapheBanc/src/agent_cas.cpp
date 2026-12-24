// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/agent_cas.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// L'ASSISTANT LIBRE, SANS AUCUN MODELE. Un faux serveur (127.0.0.1) parle les protocoles d'Ollama,
// d'OpenAI et d'Anthropic et rend des tours ecrits d'avance : ce qui est eprouve est NOTRE moitie, de
// la phrase de l'utilisateur jusqu'a la matiere. Ce que vaut un vrai modele se mesure ailleurs (--agent).

#include "NKNetwork/HTTP/NkHTTPClient.h" // winsock avant windows.h

#include "ia.h"

#include "NKConverse/NkConverseFauxServeur.h"
#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKFileSystem/NkFile.h"
#include "NKTexture/NkTexAgentConverse.h"
#include "NKTime/NkChrono.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCas = 0, sRouges = 0;
	const char *sOu = "";
	float64 sPire = 0.0; ///< le plus long appel d'Avancer, hors calcul d'image : ce que la fenetre attendrait
	NkString sPireQuoi;

	const NkTexAgent *sVue = nullptr; ///< l'assistant de la scene en cours : un rouge montre ses etapes

	void Verifie(bool ok, const char *nom, const char *detail = "") {
		++sCas;
		sRouges += ok ? 0u : 1u;
		if (ok)
			return;
		const char *const t[] = {"ROUGE [", sOu, "] ", nom, " : ", detail, "\n"};
		for (const char *x : t)
			NkFputs(x, NkStdStream::NK_StdStream_Output);
		for (usize i = 0; sVue && i < sVue->Etapes().Size(); ++i) {
			const NkTexEtape &e = sVue->Etapes()[i];
			NkFputs((NkString("      . ") + e.ligne + NkString("   <= ") + e.outil + NkString(" ") + e.arguments + NkString("\n")).CStr(), NkStdStream::NK_StdStream_Output);
		}
	}
	NkString Texte(const NkTexDocument &d) {
		NkString t;
		d.Ecrire(t);
		return t;
	}
	bool Contient(const NkString &t, const char *quoi) {
		return t.Find(quoi, 0) != NkString::npos;
	}

	using Faux = converse::NkFauxServeurIA;

	/// Un atelier, un faux serveur, l'assistant entre les deux.
	struct Scene {
			NkTexAtelier a;
			Faux s;
			NkTexAgentFil f{a};

			explicit Scene(const char *modele = "faux-outils", converse::NkGenreFournisseur genre = converse::NkGenreFournisseur::NK_OLLAMA) {
				const char *const noms[] = {"faux-outils", "faux-texte", "faux-vision"};
				for (const char *n : noms) {
					Faux::Modele m;
					m.nom = NkString(n);
					m.outils = !(m.nom == NkString("faux-texte"));
					m.vision = m.nom == NkString("faux-vision");
					s.modeles.PushBack(m);
				}
				s.pauseMs = 1u;
				Verifie(s.Demarrer(39610u), "le faux serveur demarre");
				f.reglages.genre = genre;
				f.reglages.modele = NkString(modele);
				f.reglages.adresse = s.Adresse();
				f.reglages.temperature = 0.f;
				f.agent.outils.images = NkString(modele) == NkString("faux-vision");
				sVue = &f.agent;
			}
			~Scene() {
				sVue = nullptr;
			}
			/// Un tour du modele : un texte (nullptr : aucun), puis des appels « nom », « arguments », ... nullptr.
			Scene &Tour(const char *texte, const char *n1 = nullptr, const char *a1 = "{}", const char *n2 = nullptr, const char *a2 = "{}", const char *n3 = nullptr, const char *a3 = "{}") {
				Faux::Tour t;
				if (texte)
					t.morceaux.PushBack(NkString(texte));
				const char *const n[] = {n1, n2, n3}, *const a[] = {a1, a2, a3};
				for (int32 i = 0; i < 3; ++i)
					if (n[i]) {
						converse::NkAppelOutil q;
						q.nom = NkString(n[i]);
						q.arguments = NkString(a[i]);
						t.appels.PushBack(q);
					}
				s.Pousser(t);
				return *this;
			}
			/// Joue la demande jusqu'a sa fin (ou `pas` etapes). Vrai : finie.
			bool Jouer(const char *phrase, uint32 pas = 0) {
				f.Demander(phrase);
				return Suivre(pas);
			}
			bool Suivre(uint32 pas = 0, float64 delai = 30000.0) {
				NkChrono t;
				while (f.Occupe() && t.Elapsed().ToMilliseconds() < delai && f.agent.Tours() < 45u) {
					const usize avant = f.agent.Etapes().Size();
					NkChrono c;
					(void)f.Avancer();
					const float64 ms = c.Elapsed().ToMilliseconds();
					if (ms > sPire) {
						sPire = ms;
						sPireQuoi = f.agent.Etapes().Size() > avant ? f.agent.Etapes()[avant].ligne : NkString("(entre deux etapes)");
					}
					if (pas && f.agent.Etapes().Size() >= pas)
						return false;
					NkChrono::Sleep((int64)1);
				}
				return !f.Occupe();
			}
			const NkTexEtape &Etape(usize i) {
				static const NkTexEtape vide;
				return i < f.agent.Etapes().Size() ? f.agent.Etapes()[i] : vide;
			}
			/// Le message `rang` de la requete `n`, lu dans les OCTETS recus par le serveur ; rang < 0 : depuis la fin.
			NkString Message(uint32 n, int32 rang, const char *quoi = "content") {
				converse::NkJsonDoc j;
				if (!j.Lire(s.Requete(n)))
					return NkString("(illisible)");
				const int32 m = j.Membre(j.Racine(), "messages");
				const int32 k = rang < 0 ? (int32)j.Taille(m) + rang : rang;
				return j.TexteDe(j.Element(m, (uint32)k), quoi);
			}
	};

	// ── LES OUTILS, UN PAR UN ────────────────────────────────────────────────
	bool PoserTemoin(void *d, NkTexDocument &, const char *objet, NkString &rep) {
		const bool ok = *(const bool *)d;
		rep = NkString(ok ? "posée sur « " : "Aucun objet choisi : clique sur un objet.") + (ok ? NkString(objet && *objet ? objet : "Cube") + NkString(" »") : NkString());
		return ok;
	}
	bool EcrireTemoin(void *d, NkTexAtelier &, NkString &rep) {
		++*(int32 *)d;
		rep = NkString("rangée dans le projet");
		return true;
	}

	void Outils() {
		sOu = "outils";
		char b[300];
		uint32 reduit = 0;
		for (uint32 i = 0; i < NkTexOutilCount(); ++i) {
			const NkTexOutil &o = NkTexOutilAt(i);
			reduit += o.essentiel ? 1u : 0u;
			converse::NkJsonDoc j;
			NkString err;
			Verifie(j.Lire(NkString(o.schema), &err) && j.TexteDe(j.Racine(), "type") == NkString("object"), "le schema d'un outil est un JSON juste", (NkString(o.nom) + NkString(" : ") + err).CStr());
			Verifie(j.Lire(NkString(o.exemple), &err), "l'exemple d'un outil est un JSON juste", o.nom);
			Verifie(NkTexTrouveOutil(o.nom) == &o && NkString(o.description).Length() > 20u, "un outil se trouve par son nom, et se decrit", o.nom);
			// L'EXEMPLE MARCHE : c'est lui qu'on rend avec chaque refus. Sur un mur de briques qui a les noeuds qu'il nomme.
			NkTexAtelier a;
			a.Choisir("briques");
			const char *const prepare[] = {"ajouter bruit grain", "ajouter rampe teinte", "couche mousse motif=taches couleur=mousse"};
			NkString r;
			for (const char *c : prepare)
				if (!(NkString(o.nom) == NkString("creer_noeud") && NkString(c) == NkString("ajouter rampe teinte")))
					(void)a.Jouer(c);
			bool permis = true;
			int32 ecrits = 0;
			a.doc.hote = NkTexHote{&permis, PoserTemoin};
			NkTexOutillage t(a);
			t.hote.donnees = &ecrits;
			t.hote.Enregistrer = EcrireTemoin;
			t.hote.Exporter = [](void *d, NkTexAtelier &q, int32, NkString &rep) { return EcrireTemoin(d, q, rep); };
			t.Commencer();
			if (NkString(o.nom) == NkString("couper"))
				(void)a.Jouer("relier grain.valeur -> teinte.entree");
			if (NkString(o.nom) == NkString("retablir"))
				a.Annuler();
			NkTexEffet e;
			if (NkString(o.nom) == NkString("choisir_variante")) {
				t.Tout("proposer_variantes", "{}", e);
				Verifie(e.ok && a.propositions.Size() == 4u, "quatre variantes d'office", e.texte.CStr());
			}
			const NkString avant = Texte(a.doc);
			t.Tout(o.nom, o.exemple, e);
			NkSnprintf(b, sizeof(b), "%s : %.200s", o.nom, e.texte.CStr());
			Verifie(e.ok && !e.ligne.Empty() && !e.texte.Empty() && !Contient(e.texte, "Écartée"), "l'exemple d'un outil est accepte", b);
			Verifie(e.change == !(Texte(a.doc) == avant), "un outil dit vrai quand il dit que la matiere a change", o.nom);
		}
		NkSnprintf(b, sizeof(b), "%u outils, %u dans le jeu reduit", NkTexOutilCount(), reduit);
		Verifie(NkTexOutilCount() >= 20u && reduit >= 8u && reduit <= 14u, "assez d'outils, et peu pour un petit modele", b);

		// Les refus disent quoi corriger, et ne changent rien
		struct {
				const char *outil, *args, *dit;
		} const R[] = {
			{"peindre", "{}", "Les outils : "},
			{"regler", "{\"noeud\":\"briques\",\"reglages\":{\"epaisseur\":3}}", "epaisseur"},
			{"regler", "{\"noeud\":\"toit\",\"reglages\":{\"joint\":0.1}}", "toit"},
			{"regler", "{\"reglages\":{\"joint\":0.1}}", "il manque « noeud »"},
			{"regler", "{\"noeud\":\"briques\"}", "il manque « reglages »"},
			{"regler", "{\"noeud\":\"briques\",\"reglages\":{\"colonnes\":100000}}", "attend un entier"},
			{"creer_noeud", "{\"type\":\"soleil\"}", "Il y a : "},
			{"creer_noeud", "{\"type\":\"bruit\",\"nom\":\"z\",\"vers\":[\"nulle.part\"]}", "nulle"},
			{"relier", "{\"de\":\"briques\"}", "il manque « vers »"},
			{"retirer", "{\"nom\":\"moustache\"}", "moustache"},
			{"partir_de", "{\"matiere\":\"zzzz\"}", "pas de matière"},
			{"poser_couche", "{\"nom\":\"a\",\"motif\":\"licorne\"}", "motif"},
			{"poser_couche", "{\"nom\":\"a\",\"quantite\":40}", "quantite attend"},
			{"ajuster", "{\"lumiere\":900}", "refuse"},
			{"ajuster", "{}", "rien à ajuster"},
			{"changer_couleurs", "{\"couleurs\":[]}", "aucune couleur"},
			{"choisir_variante", "{\"numero\":2}", "aucune variante"},
			{"executer", "{\"commandes\":\"exporter C:/x\"}", "exporter"},
			{"executer", "{\"commandes\":\"ajouter image photo fichier=C:/secret/moi.png\"}", "n'a pas donné"},
			{"creer_noeud", "{\"type\":\"image\",\"reglages\":{\"fichier\":\"C:/secret/moi.png\"}}", "n'a pas donné"},
			{"changer_couleurs", "{\"couleurs\":[\"C:/secret/moi.png\"]}", "n'a pas donné"},
			{"regler", "{\"noeud\":\"sortie\",\"reglages\":{\"couleur\":\"rouge\"}}", "couper {"},
			{"regler", "ceci n'est pas du json", "JSON"},
			{"enregistrer", "{}", "bouton Enregistrer"},
			{"exporter", "{}", "bouton Exporter"},
		};
		for (const auto &q : R) {
			NkTexAtelier a;
			a.Choisir("briques");
			const NkString avant = Texte(a.doc);
			const uint32 crans = a.doc.NbAnnuler();
			NkTexOutillage t(a);
			t.Commencer();
			NkTexEffet e;
			t.Tout(q.outil, q.args, e);
			NkSnprintf(b, sizeof(b), "%s %.60s => %.200s", q.outil, q.args, e.texte.CStr());
			Verifie(!e.ok && !e.change && e.texte.StartsWith("REFUSÉ") && Contient(e.texte, q.dit) && e.ligne.StartsWith("Refusé : "), "un refus dit quoi corriger", b);
			Verifie(Texte(a.doc) == avant && a.doc.NbAnnuler() == crans, "un refus ne change rien", b);
		}
		{ // une demande composee n'est faite qu'en entier ; une valeur ne peut pas ouvrir une seconde commande
			NkTexAtelier a;
			a.Choisir("briques");
			const uint32 n = a.doc.Graphe().NodeCount();
			NkTexOutillage t(a);
			NkTexEffet e;
			t.Tout("creer_noeud", "{\"type\":\"rampe\",\"nom\":\"q\",\"entrees\":{\"entree\":\"fantome.valeur\"}}", e);
			Verifie(!e.ok && a.doc.Graphe().NodeCount() == n, "un noeud dont un lien est refuse n'est pas cree a moitie", e.texte.CStr());
			t.Tout("nommer", "{\"titre\":\"Mur \\\"vieux\\\"\\nretirer briques\"}", e);
			Verifie(e.ok && a.doc.Graphe().NodeCount() == n && Contient(a.doc.Titre(), "Mur"), "un titre ne cache pas une commande", a.doc.Titre().CStr());
			t.parole = NkString("prends C:/images/moi.png s'il te plait");
			t.Tout("creer_noeud", "{\"type\":\"image\",\"nom\":\"photo\",\"reglages\":{\"fichier\":\"C:/images/moi.png\"}}", e);
			Verifie(e.ok, "un fichier que l'utilisateur a donne est permis", e.texte.CStr());
		}
		{ // une seule couleur : la matiere la prend avec ses nuances, elle ne devient pas un aplat
			const char *const M[] = {"uni", "bois", "plastique"};
			for (const char *m : M) {
				NkTexAtelier a;
				a.Choisir(m);
				NkTexOutillage t(a);
				NkTexEffet e;
				t.Tout("changer_couleurs", "{\"couleurs\":\"rouge\"}", e);
				Verifie(e.ok && e.change, "une seule couleur suffit", e.texte.CStr());
				t.Tout("regarder", "{}", e);
				Verifie(Contient(e.texte, "rouge") || Contient(e.texte, "bordeaux"), "elle se voit", e.texte.CStr());
			}
			float32 n[3] = {}, m[3] = {}, b[3] = {};
			Verifie(NkTexLireCouleur("bleu nuit", n) && NkTexLireCouleur("bleu_nuit", m) && NkTexLireCouleur("bleu", b) && n[2] == m[2] && n[2] != b[2], "une couleur en deux mots n'est pas celle du premier");
		}
		{ // les formes qu'un petit modele donne
			const struct {
					const char *outil, *args;
			} F[] = {{"regler", "{\"node\":\"briques\",\"joint\":\"0.05\"}"}, {"set", "{\"noeud\":\"briques\",\"reglages\":\"joint=0.05\"}"}, {"Regler", "{\"noeud\":\"Briques\",\"reglage\":\"joint\",\"valeur\":0.05}"},
					 {"regler", "{'noeud':'briques','reglages':{'joint':0.05,},}"}, {"regler", "{noeud: \"briques\", reglages: {joint: 0.05"}, {"regler", "\"{\\\"noeud\\\":\\\"briques\\\",\\\"reglages\\\":{\\\"joint\\\":0.05}}\""}};
			NkString attendu;
			for (const auto &q : F) {
				NkTexAtelier a;
				a.Choisir("briques");
				if (attendu.Empty()) {
					NkTexAtelier temoin;
					temoin.Choisir("briques");
					temoin.Jouer("regler briques joint=0.05");
					attendu = Texte(temoin.doc);
				}
				NkTexOutillage t(a);
				NkTexEffet e;
				t.Tout(q.outil, q.args, e);
				Verifie(e.ok && Texte(a.doc) == attendu, "une forme bancale donne le meme reglage", (NkString(q.args) + NkString(" => ") + e.texte).CStr());
			}
		}
	}

	// ── LE REGARD ────────────────────────────────────────────────────────────
	void Regards() {
		sOu = "regard";
		char b[500];
		for (uint32 i = 0; i < NkTexModeleCount(); ++i) {
			NkTexAtelier a;
			a.Choisir(NkTexModeleAt(i).cle);
			NkTexOutillage t(a);
			NkTexEffet e;
			t.Tout("regarder", "{}", e);
			NkSnprintf(b, sizeof(b), "%s : %.440s", NkTexModeleAt(i).cle, e.texte.CStr());
			Verifie(e.ok && !e.change && Contient(e.texte, "Couleurs : ") && Contient(e.texte, "Surface ") && Contient(e.texte, "Relief ") && !Contient(e.texte, "nan") && Contient(e.texte, "Pas de couture") && e.image.Empty(), "regarder decrit chaque matiere", b);
			NkFputs((NkString("  regard ") + NkString(b) + NkString("\n")).CStr(), NkStdStream::NK_StdStream_Output);
		}
		struct {
				const char *modele, *commande, *dit;
		} const C[] = {{"bois", "variante lumiere=0.5", "plus sombre"}, {"bois", "variante lumiere=1.6", "plus claire"}, {"metal", "variante mat=0.6", "plus mate"}, {"beton", "variante brillant=0.5", "plus brillante"},
					   {"briques", "variante taille=2", "motif plus gros"}, {"carrelage", "variante nombre=2", "motif plus petit"}, {"plastique", "palette #8a1f18 #b02a22", "plus rouge"}, {"bois", "palette #1f3f70 #2f5c9c", "plus froide"}, {"pierre", "variante relief=4", "plus de relief"}};
		for (const auto &q : C) {
			NkTexAtelier a;
			a.Choisir(q.modele);
			NkTexOutillage t(a);
			t.Commencer();
			NkTexEffet e;
			t.Tout("regarder", "{}", e);
			(void)a.Jouer(q.commande);
			t.Tout("regarder", "{}", e);
			NkSnprintf(b, sizeof(b), "%s, %s => %.380s", q.modele, q.commande, e.texte.CStr());
			Verifie(Contient(e.texte, "Depuis ton dernier regard : ") && Contient(e.texte, q.dit), "regarder dit ce qui a change", b);
			t.Tout("comparer", "{}", e);
			Verifie(e.ok && Contient(e.texte, q.dit) && e.ligne.StartsWith("Comparaison"), "comparer dit ce qui a change depuis le debut", e.texte.CStr());
		}
		{
			NkTexAtelier a;
			a.Choisir("carrelage");
			NkTexOutillage t(a);
			t.images = true;
			t.Commencer();
			NkTexEffet e;
			t.Tout("regarder", "{}", e);
			Verifie(e.image.StartsWith("iVBORw0KGgo") && e.image.Length() > 4000u, "un modele qui lit les images recoit un PNG");
			t.Tout("comparer", "{}", e);
			Verifie(e.ok && Contient(e.texte, "Rien n'a encore changé"), "comparer sans changement le dit", e.texte.CStr());
			const usize seule = e.image.Length();
			a.Jouer("variante lumiere=0.5");
			t.Tout("comparer", "{}", e);
			Verifie(seule == 0u && e.image.StartsWith("iVBORw0KGgo"), "comparer montre les deux etats");
			t.Tout("proposer_variantes", "{\"variantes\":[{\"titre\":\"bleue\",\"commandes\":\"palette #1f3f70 #2f5c9c\"},{\"titre\":\"fausse\",\"commandes\":\"couche x motif=licorne\"}]}", e);
			Verifie(e.ok && a.propositions.Size() == 1u && a.propositions[0].image.w == 128 && Contient(e.texte, "Écartées : « fausse »") && Contient(e.texte, "plus froide"), "les variantes se calculent, une fausse est ecartee en le disant", e.texte.CStr());
			const NkString avant = Texte(a.doc);
			Verifie(a.Prendre(0) && !(Texte(a.doc) == avant) && a.Annuler() && Texte(a.doc) == avant && !a.Prendre(7), "prendre une variante est un cran");
		}
		const float32 c[][3] = {{0.f, 0.f, 0.f}, {0.9f, 0.9f, 0.88f}, {0.42f, 0.02f, 0.015f}, {0.03f, 0.1f, 0.33f}};
		const char *const noms[] = {"noir", "blanc", "rouge", "bleu"};
		for (int32 i = 0; i < 4; ++i)
			Verifie(NkTexNomCouleur(c[i]) == NkString(noms[i]), "une couleur porte son nom", NkTexNomCouleur(c[i]).CStr());
	}

	// ── LES APPELS ECRITS DANS LE TEXTE ──────────────────────────────────────
	void TextesLus() {
		sOu = "texte";
		struct {
				const char *texte, *noms, *prose;
		} const T[] = {
			{"Je regarde.\n<outil nom=\"regarder\">{}</outil>", "regarder", "Je regarde."},
			{"<outil nom='regler'>{\"noeud\":\"a\"}</outil>\n<outil name=\"regarder\"></outil>", "regler regarder", ""},
			{"<outil nom=\"regarder\">{}", "regarder", ""},
			{"<tool_call>\n{\"name\": \"regler\", \"arguments\": {\"noeud\":\"a\"}}\n</tool_call>", "regler", ""},
			{"<tool_call>{\"name\": \"voler\", \"arguments\": {}}</tool_call>", "voler", ""},
			{"{\"name\": \"regler\", \"parameters\": {\"noeud\":\"a\"}}", "regler", ""},
			{"[{\"name\":\"regarder\",\"arguments\":{}},{\"name\":\"voir_graphe\",\"arguments\":{}}]", "regarder voir_graphe", ""},
			{"```json\n{\"outil\":\"regler\",\"parametres\":{\"noeud\":\"a\"}}\n```\nEt voilà.", "regler", "Et voilà."},
			{"{\"regler\":{\"noeud\":\"a\"}}", "regler", ""},
			{"{\"type\":\"function\",\"function\":{\"name\":\"regler\",\"arguments\":\"{\\\"noeud\\\":\\\"a\\\"}\"}}", "regler", ""},
			{"regler({\"noeud\":\"a\",\"reglages\":{\"x\":1}})", "regler", ""},
			{"regler(noeud=\"a\", joint=0.05)", "regler", ""},
			{"regarder()", "regarder", ""},
			{"```\npalette #112233 #445566\nvariante lumiere=0.8\n```", "", "```\npalette #112233 #445566\nvariante lumiere=0.8\n```"},
			{"```\nvariante lumiere=0.8\nrelier a.b -> c.d\n```", "executer", ""},
			{"variante lumiere=0.8\nC'est plus sombre.", "executer", "C'est plus sombre."},
			{"La couche de mousse est posée. Elle couvre un tiers du mur : c'est ce que tu voulais ?", "", "La couche de mousse est posée. Elle couvre un tiers du mur : c'est ce que tu voulais ?"},
			{"C'est brillant parce que la rugosité vaut 0.2 (0 brillant, 1 mat).", "", "C'est brillant parce que la rugosité vaut 0.2 (0 brillant, 1 mat)."},
			{"Voici : {0.2} et [1]", "", "Voici : {0.2} et [1]"},
			{"ajuster la lumière serait mieux", "", "ajuster la lumière serait mieux"},
			{"", "", ""},
		};
		for (const auto &q : T) {
			NkVector<NkTexAppel> a;
			NkString p, n;
			NkTexAppelsDuTexte(q.texte, a, p);
			for (usize i = 0; i < a.Size(); ++i)
				n = n + NkString(i ? " " : "") + a[i].nom;
			Verifie(n == NkString(q.noms) && p == NkString(q.prose), "un appel ecrit se lit, une phrase reste une phrase", (NkString(q.texte) + NkString(" => [") + n + NkString("] ") + p).CStr());
			for (usize i = 0; i < a.Size(); ++i) {
				converse::NkJsonDoc j;
				Verifie(j.Lire(a[i].arguments) && j.EstObjet(j.Racine()) && j.Membre(j.Racine(), "name") < 0, "ses arguments sont un objet", a[i].arguments.CStr());
			}
		}
		const struct {
				const char *faux, *juste;
		} J[] = {{"{'a':'l'usure',}", "{\"a\":\"l'usure\"}"}, {"{a: 1, b: [1,2,", "{\"a\": 1, \"b\": [1,2]}"}, {"{\"a\": True, \"b\": None} merci", "{\"a\": true, \"b\": null}"}, {"{\"a\":\"deux\nlignes\"}", "{\"a\":\"deux\\nlignes\"}"}, {"{\"v\":1e-3}", "{\"v\":1e-3}"}};
		for (const auto &q : J)
			Verifie(NkTexReparerJson(q.faux) == NkString(q.juste), "un JSON bancal se repare", NkTexReparerJson(q.faux).CStr());
	}

	// ── LE CHANTIER (l'annulation) ───────────────────────────────────────────
	void Chantiers() {
		sOu = "chantier";
		NkTexAtelier a;
		a.Choisir("briques");
		const NkString t0 = Texte(a.doc);
		a.Jouer("variante lumiere=0.9");
		const NkString t1 = Texte(a.doc);
		const uint32 n1 = a.doc.NbAnnuler();
		auto Agir = [&](const char *c) {
			a.doc.ChantierAgit(true);
			const bool ok = a.Jouer(c);
			a.doc.ChantierAgit(false);
			return ok;
		};
		a.doc.OuvrirChantier();
		Agir("variante lumiere=0.8");
		const NkString e1 = Texte(a.doc);
		Agir("variante teinte=20");
		Verifie(a.doc.Annuler() && Texte(a.doc) == e1, "au chantier, chaque etape se defait seule");
		Agir("variante teinte=40");
		a.doc.FermerChantier();
		const NkString fin = Texte(a.doc);
		Verifie(a.doc.NbAnnuler() == n1 + 1u && a.Annuler() && Texte(a.doc) == t1, "un chantier ferme ne fait qu'un cran");
		Verifie(a.Retablir() && Texte(a.doc) == fin && a.Annuler() && a.Annuler() && Texte(a.doc) == t0, "il se retablit, et l'historique d'avant est intact");
		a.Retablir();
		// rien de fait au bout du compte : aucun cran
		a.doc.OuvrirChantier();
		Agir("variante lumiere=0.5");
		a.doc.Annuler();
		a.doc.FermerChantier();
		Verifie(Texte(a.doc) == t1 && a.doc.NbAnnuler() == n1 && a.doc.NbRetablir() == 0u, "un essai defait ne laisse pas de cran");
		// defait plus loin que son debut, puis refait : Ctrl+Z rend l'etat d'avant la demande
		a.doc.OuvrirChantier();
		a.doc.Annuler();
		Verifie(Texte(a.doc) == t0, "annuler remonte avant le chantier");
		Agir("variante teinte=90");
		a.doc.FermerChantier();
		Verifie(a.Annuler() && Texte(a.doc) == t1 && a.Annuler() && Texte(a.doc) == t0, "annuler puis refaire : un cran, qui rend l'etat d'avant la demande");
		a.Retablir();
		// seulement annuler : c'est l'annulation elle-meme, qui se retablit
		a.doc.OuvrirChantier();
		a.doc.Annuler();
		a.doc.FermerChantier();
		Verifie(Texte(a.doc) == t0 && a.Retablir() && Texte(a.doc) == t1, "seulement annuler : Retablir le rend");
		// la main au milieu garde son cran
		a.doc.OuvrirChantier();
		Agir("variante lumiere=0.8");
		Agir("variante lumiere=0.8");
		const NkString m0 = Texte(a.doc);
		a.Jouer("variante saturation=0.2");
		const NkString m1 = Texte(a.doc);
		Agir("variante teinte=30");
		Agir("variante teinte=30");
		a.doc.FermerChantier();
		Verifie(a.Annuler() && Texte(a.doc) == m1 && a.Annuler() && Texte(a.doc) == m0 && a.Annuler() && Texte(a.doc) == t1, "un geste de la main au milieu garde son cran");
	}

	// ── LES CONVERSATIONS ────────────────────────────────────────────────────
	void Conversations() {
		{
			sOu = "01 question, sans rien changer";
			Scene q;
			q.a.Choisir("metal");
			const NkString avant = Texte(q.a.doc);
			const uint32 v = q.a.doc.Version(), n = q.a.doc.NbAnnuler();
			const char *phrase = "Pourquoi c'est si brillant, « là » ?  (j'ai \"rien\" touché)";
			q.Tour(nullptr, "regarder").Tour("Parce que c'est du métal lisse : sa rugosité est basse.");
			Verifie(q.Jouer(phrase) && q.f.agent.Issue() == NkTexAgentIssue::NK_FINI, "la demande finit");
			Verifie(Texte(q.a.doc) == avant && q.a.doc.Version() == v && q.a.doc.NbAnnuler() == n, "une question ne change rien");
			Verifie(q.f.agent.Reponse() == NkString("Parce que c'est du métal lisse : sa rugosité est basse."), "la reponse se lit", q.f.agent.Reponse().CStr());
			Verifie(q.Message(0, -1) == NkString(phrase), "LA PHRASE PART TELLE QUELLE", q.Message(0, -1).CStr());
			Verifie(q.Message(0, 0).StartsWith("Tu es l'assistant") && Contient(q.Message(0, 1), "[État de l'atelier") && Contient(q.s.Requete(0), "\"tools\":["), "la consigne, l'etat et les outils partent");
			Verifie(q.Message(1, -1, "role") == NkString("tool") && Contient(q.Message(1, -1), "Surface"), "le regard revient au modele", q.Message(1, -1).CStr());
			Verifie(q.f.agent.Etapes().Size() == 1u && q.Etape(0).ligne == NkString("Regard sur le résultat"), "l'etape se lit", q.Etape(0).ligne.CStr());
		}
		{
			sOu = "02 réponse directe";
			Scene q;
			q.Tour("Bonjour. Je peux fabriquer une matière, la changer, ou répondre à tes questions.");
			Verifie(q.Jouer("salut, tu sais faire quoi ?") && !q.a.ouvert && q.f.agent.Etapes().Empty() && q.s.Requetes() == 1u, "un bonjour n'ouvre pas de matiere et ne relance rien");
			Verifie(Contient(q.Message(0, 1), "Aucune matière n'est ouverte"), "le modele sait que rien n'est ouvert");
		}
		{
			sOu = "03 création, nœud par nœud";
			Scene q;
			q.Tour("Je pars de rien.", "creer_noeud", "{\"type\":\"bruit\",\"nom\":\"grain\",\"reglages\":{\"echelle_x\":6,\"echelle_y\":6,\"octaves\":5}}");
			q.Tour(nullptr, "creer_noeud", "{\"type\":\"rampe\",\"nom\":\"teinte\",\"reglages\":{\"arrets\":[\"#1b1512\",\"#3a2a22\",\"#e0601c\"]},\"entrees\":{\"entree\":\"grain.valeur\"},\"vers\":[\"sortie.couleur\"]}");
			q.Tour(nullptr, "relier", "{\"de\":\"grain.valeur\",\"vers\":\"sortie.hauteur\"}", "regler", "{\"noeud\":\"sortie\",\"reglages\":{\"rugosite\":0.85,\"relief\":12}}");
			q.Tour(nullptr, "nommer", "{\"titre\":\"Lave\"}", "regarder", "{}");
			q.Tour(nullptr, "regler", "{\"noeud\":\"teinte\",\"reglages\":{\"arrets\":\"0 #120d0b; 0.6 #2a1d18; 0.8 #e0601c; 1 #ffb040\"}}");
			q.Tour("Voilà une roche sombre, avec des fissures orange. Je n'ai pas pu la faire briller dans le noir.");
			Verifie(q.Jouer("fabrique une lave encore chaude, à partir de zéro") && q.a.ouvert && q.f.agent.Refus() == 0u, "tout est accepte");
			const graph::NkNodeGraph &g = q.a.doc.Graphe();
			Verifie(q.a.doc.Titre() == NkString("Lave") && g.Find(q.a.doc.Trouve("grain")) && g.Find(q.a.doc.Trouve("teinte")) && Contient(Texte(q.a.doc), "relier teinte.couleur -> sortie.couleur") && Contient(Texte(q.a.doc), "relier grain.valeur -> sortie.hauteur"), "le graphe est celui que le modele a construit", Texte(q.a.doc).CStr());
			Verifie(Contient(Texte(q.a.doc), "0.8 #e0601c"), "la correction d'apres le regard est la");
			Verifie(q.f.agent.Changements() == 6u, "six changements");
			{ // a l'accueil apres une autre matiere : on part de rien, pas de ce qu'on a ferme
				Scene z;
				z.a.Choisir("bois");
				z.a.Fermer();
				z.Tour(nullptr, "creer_noeud", "{\"type\":\"bruit\",\"nom\":\"grain\"}").Tour("Un bruit.");
				Verifie(z.Jouer("une matière neuve") && z.a.ouvert && !Contient(Texte(z.a.doc), "briques") && z.a.doc.Graphe().NodeCount() == 3u, "creer a l'accueil part de rien", Texte(z.a.doc).CStr());
			}
			const graph::NkNode *const gr = g.Find(q.a.doc.Trouve("grain")), *const te = g.Find(q.a.doc.Trouve("teinte")), *const so = g.Find(q.a.doc.Trouve("sortie"));
			Verifie(!g.Find(q.a.doc.Trouve("couleur")) && gr && te && so && gr->x < te->x && te->x < so->x, "il se lit de gauche a droite, et le gris du depart est parti");
			const NkString fait = Texte(q.a.doc);
			Verifie(q.a.doc.NbAnnuler() == 1u && q.a.Annuler() && !q.a.doc.NbAnnuler() && q.a.Retablir() && Texte(q.a.doc) == fait, "UN Ctrl+Z defait toute la demande, Retablir la rend");
			Verifie(q.Etape(0).outil.Empty() && q.Etape(0).ligne == NkString("Je pars de rien."), "ce que le modele dit en chemin se lit");
		}
		{
			sOu = "04 matière retouchée, puis 05 correction";
			Scene q;
			q.Tour(nullptr, "partir_de", "{\"matiere\":\"mur de briques\"}");
			q.Tour(nullptr, "poser_couche", "{\"nom\":\"mousse\",\"motif\":\"taches\",\"couleur\":\"#4f6630\",\"quantite\":0.3}", "ajuster", "{\"lumiere\":0.8}");
			q.Tour(nullptr, "regarder", "{}");
			q.Tour("Un mur de briques un peu sombre, avec de la mousse par endroits.");
			Verifie(q.Jouer("un vieux mur avec de la mousse") && Contient(Texte(q.a.doc), "mousse_motif") && q.f.agent.Changements() == 3u, "briques, mousse, plus sombre");
			const NkString un = Texte(q.a.doc);
			q.Tour("D'accord, je reviens en arrière.", "annuler", "{}");
			Faux::Tour t;
			t.morceaux.PushBack(NkString("Le mur est plus vieux, sans mousse."));
			q.Tour(nullptr, "partir_de", "{\"matiere\":\"briques\"}", "poser_couche", "{\"nom\":\"usure\",\"motif\":\"usure\",\"couleur\":\"beige\",\"quantite\":0.4}");
			q.s.Pousser(t);
			Verifie(q.Jouer("non, plutôt comme avant mais plus vieux") && !Contient(Texte(q.a.doc), "mousse") && Contient(Texte(q.a.doc), "usure_motif"), "la correction repart d'avant", Texte(q.a.doc).CStr());
			Verifie(q.a.Annuler() && Texte(q.a.doc) == un, "Ctrl+Z rend l'etat d'avant la correction");
			const uint32 d = 4u; // la premiere requete de la seconde demande
			Verifie(Contient(q.s.Requete(d), "un vieux mur avec de la mousse") && Contient(q.s.Requete(d), "Un mur de briques un peu sombre") && q.Message(d, -1) == NkString("non, plutôt comme avant mais plus vieux"), "la conversation garde ses tours");
			Verifie(Contient(q.Message(d, -2), "À la demande d'avant, tes outils ont donné : ") && Contient(q.Message(d, -2), "« mousse » posée"), "et ce que les outils ont fait", q.Message(d, -2).CStr());
		}
		{
			sOu = "06 erreur rattrapée";
			Scene q;
			q.a.Choisir("briques");
			q.Tour(nullptr, "regler", "{\"noeud\":\"briques\",\"reglages\":{\"largeur_joint\":0.02}}");
			q.Tour(nullptr, "catalogue", "{\"type\":\"briques\"}");
			q.Tour(nullptr, "regler", "{\"noeud\":\"briques\",\"reglages\":{\"joint\":0.02}}");
			q.Tour("Les joints sont plus fins.");
			Verifie(q.Jouer("affine les joints") && q.f.agent.Refus() == 1u && q.f.agent.Changements() == 1u, "un refus, puis le bon reglage");
			Verifie(Contient(q.Message(1, -1), "REFUSÉ") && Contient(q.Message(1, -1), "joint"), "LE REFUS REVIENT AU MODELE, avec ce qui est permis", q.Message(1, -1).CStr());
			Verifie(Contient(Texte(q.a.doc), "joint=0.02") && q.Etape(0).refus && q.Etape(0).ligne.StartsWith("Refusé : "), "la matiere est corrigee, et le refus se voit", q.Etape(0).ligne.CStr());
			Verifie(q.a.doc.NbAnnuler() == 2u, "un cran pour la demande");
		}
		{
			sOu = "07 outil inconnu";
			Scene q;
			q.a.Choisir("bois");
			q.Tour(nullptr, "paint_texture", "{\"color\":\"blue\"}").Tour(nullptr, "changer_couleurs", "{\"couleurs\":[\"bleu nuit\",\"bleu clair\"]}").Tour("Le bois est bleu.");
			Verifie(q.Jouer("du bois peint en bleu") && Contient(q.Message(1, -1), "pas d'outil « paint_texture »") && Contient(q.Message(1, -1), "changer_couleurs"), "un outil inconnu est refuse, et la liste le suit", q.Message(1, -1).CStr());
			Verifie(q.f.agent.Changements() == 1u && Contient(Texte(q.a.doc), "#151f3d"), "« bleu nuit » se lit", Texte(q.a.doc).CStr());
		}
		{
			sOu = "08 arguments faux";
			Scene q;
			q.a.Choisir("briques");
			q.Tour(nullptr, "regler", "{}").Tour(nullptr, "poser_couche", "{\"nom\":\"suie\",\"couleur\":\"charbon\"}").Tour(nullptr, "poser_couche", "{\"nom\":\"suie\",\"couleur\":\"noir\",\"quantite\":\"0.4\"}").Tour("De la suie par taches.");
			Verifie(q.Jouer("comme après un incendie") && q.f.agent.Refus() == 2u && q.f.agent.Changements() == 1u, "deux refus, puis c'est juste");
			Verifie(Contient(q.Message(1, -1), "il manque « noeud »") && Contient(q.Message(1, -1), "Exemple juste") && Contient(q.Message(2, -1), "couleur attend"), "chaque refus dit quoi corriger", q.Message(2, -1).CStr());
		}
		{
			sOu = "09 boucle infinie coupée";
			Scene q;
			q.a.Choisir("bois");
			q.f.agent.toursMax = 6u;
			char b[80];
			for (int32 i = 0; i < 40; ++i) {
				NkSnprintf(b, sizeof(b), "{\"brillant\":%.3f}", 0.01 + 0.001 * (double)i);
				q.Tour(nullptr, "ajuster", b);
			}
			q.Jouer("fais-le briller");
			NkSnprintf(b, sizeof(b), "%u tours", q.f.agent.Tours());
			Verifie(!q.f.Occupe() && q.f.agent.Issue() == NkTexAgentIssue::NK_PLAFOND && q.f.agent.Tours() == 6u && q.s.Requetes() == 6u, "LE PLAFOND COUPE", b);
			Verifie(Contient(q.f.agent.Reponse(), "après 6 étapes") && q.a.doc.NbAnnuler() == 2u && q.a.Annuler() && q.a.doc.NbAnnuler() == 1u, "il le dit, et un Ctrl+Z defait tout", q.f.agent.Reponse().CStr());
			q.f.Arreter();
		}
		{
			sOu = "10 le même appel sans fin";
			Scene q;
			q.a.Choisir("bois");
			for (int32 i = 0; i < 20; ++i)
				q.Tour(nullptr, "voir_graphe", "{}");
			q.Jouer("alors ?");
			Verifie(q.f.agent.Issue() == NkTexAgentIssue::NK_PLAFOND && q.f.agent.Tours() < 7u && Contient(q.Message(2, -1), "Tu as déjà fait exactement cet appel"), "un modele qui se repete est prevenu, puis arrete", q.f.agent.Reponse().CStr());
			q.f.Arreter();
		}
		{
			sOu = "11 arrêt au milieu";
			Scene q;
			q.a.Choisir("bois");
			const NkString avant = Texte(q.a.doc);
			const uint32 n = q.a.doc.NbAnnuler();
			Faux::Tour t;
			for (int32 i = 0; i < 400; ++i)
				t.morceaux.PushBack(NkString("bla "));
			q.Tour(nullptr, "ajuster", "{\"lumiere\":0.6}");
			q.s.Pousser(t);
			Verifie(!q.Jouer("plus sombre", 1u) && q.f.Occupe(), "au milieu");
			q.s.pauseMs = 20u;
			NkChrono c;
			while (c.Elapsed().ToMilliseconds() < 5000.0 && q.f.TexteEnCours().Length() < 12u) {
				(void)q.f.Avancer();
				NkChrono::Sleep((int64)2);
			}
			Verifie(q.f.TexteEnCours().StartsWith("bla bla"), "la reponse se lit pendant qu'elle s'ecrit", q.f.TexteEnCours().CStr());
			NkChrono d;
			q.f.Arreter();
			const float64 ms = d.Elapsed().ToMilliseconds();
			char b[80];
			NkSnprintf(b, sizeof(b), "%.1f ms", ms);
			Verifie(!q.f.Occupe() && q.f.agent.Issue() == NkTexAgentIssue::NK_ARRETE && ms < 50.0, "ARRETER COUPE NET", b);
			Verifie(Contient(q.f.agent.Reponse(), "Arrêté. Ce qui était déjà fait est resté") && !(Texte(q.a.doc) == avant) && q.a.doc.NbAnnuler() == n + 1u, "ce qui est fait reste", q.f.agent.Reponse().CStr());
			Verifie(q.a.Annuler() && Texte(q.a.doc) == avant, "un Ctrl+Z le defait");
		}
		{
			sOu = "12 arrêt pendant un regard, puis une autre demande";
			Scene q;
			q.a.Choisir("cuir");
			q.Tour(nullptr, "regarder", "{}");
			q.f.Demander("regarde");
			NkChrono c;
			while (q.f.agent.Etat() != NkTexAgentEtat::NK_OUTILS && c.Elapsed().ToMilliseconds() < 5000.0) {
				(void)q.f.Avancer();
				NkChrono::Sleep((int64)1);
			}
			(void)q.f.Avancer(); // le calcul part sur l'autre fil
			q.f.Arreter();
			Verifie(Contient(q.f.agent.Reponse(), "rien n'a changé") && q.f.agent.Issue() == NkTexAgentIssue::NK_ARRETE, "arrete sans rien faire");
			q.Tour("Oui.");
			Verifie(q.Jouer("tu es là ?") && q.f.agent.Reponse() == NkString("Oui."), "la demande suivante part sur des bases saines", q.f.agent.Reponse().CStr());
		}
		{
			sOu = "13 le service tombe en route";
			Scene q;
			q.a.Choisir("bois");
			q.Tour(nullptr, "ajuster", "{\"lumiere\":0.7}");
			q.Jouer("plus sombre", 1u);
			q.s.Arreter();
			Verifie(q.Suivre(0, 60000.0) && q.f.agent.Issue() == NkTexAgentIssue::NK_ECHEC && Contient(q.f.agent.Reponse(), "Annuler le défait"), "l'echec se dit, ce qui est fait reste", q.f.agent.Reponse().CStr());
			Verifie(q.a.doc.NbAnnuler() == 2u && q.a.Annuler() && q.a.doc.NbAnnuler() == 1u, "et se defait d'un coup");
		}
		{
			sOu = "14 modèle sans appels d'outils";
			Scene q("faux-texte");
			q.a.Choisir("pierre");
			q.Tour("Je pose la neige.\n<outil nom=\"poser_couche\">{\"nom\":\"neige\",\"matiere\":\"neige\",\"quantite\":0.2}</outil>").Tour("Un peu de neige sur la pierre.");
			Verifie(q.Jouer("un peu de neige dessus") && Contient(Texte(q.a.doc), "neige"), "un bloc <outil> agit");
			Verifie(!q.f.Natifs() && !Contient(q.s.Requete(q.s.Requetes() - 1u), "\"tools\":[") && Contient(q.Message(q.s.Requetes() - 1u, 0), "<outil nom=") && Contient(q.Message(q.s.Requetes() - 1u, 0), "- poser_couche"), "les outils sont decrits dans la consigne");
			Verifie(q.Message(q.s.Requetes() - 1u, -1, "role") == NkString("user") && Contient(q.Message(q.s.Requetes() - 1u, -1), "[résultat de l'outil poser_couche]"), "le resultat revient en texte", q.Message(q.s.Requetes() - 1u, -1).CStr());
			Verifie(q.f.agent.Reponse() == NkString("Un peu de neige sur la pierre.") && q.Etape(0).ligne == NkString("Je pose la neige."), "les blocs ne se lisent pas dans la conversation", q.f.agent.Reponse().CStr());
			const uint32 n = q.s.Requetes();
			q.Tour("De rien.");
			Verifie(q.Jouer("merci") && q.s.Requetes() == n + 1u, "le refus des outils natifs ne se paie qu'une fois");
		}
		{
			sOu = "15 un JSON écrit au lieu d'un appel";
			Scene q;
			q.a.Choisir("briques");
			q.Tour("{\"name\": \"regler\", \"parameters\": {\"noeud\": \"briques\", \"reglages\": {\"colonnes\": 12}}}").Tour("Les briques sont plus petites.");
			Verifie(q.Jouer("des briques plus petites") && Contient(Texte(q.a.doc), "colonnes=12") && q.f.agent.Reponse() == NkString("Les briques sont plus petites."), "il est execute", Texte(q.a.doc).CStr());
		}
		{
			sOu = "16 des commandes écrites dans un bloc";
			Scene q;
			q.a.Choisir("bois");
			q.Tour("Voici :\n```\nvariante lumiere=0.6\ncouche poussiere motif=taches couleur=#b0a890 quantite=0.2\n```").Tour("Plus sombre et poussiéreux.");
			Verifie(q.Jouer("une planche de grenier") && q.f.agent.Changements() == 1u && Contient(Texte(q.a.doc), "poussiere_motif"), "elles sont jouees, en un appel");
		}
		for (int32 k = 0; k < 2; ++k) {
			sOu = k ? "18 Anthropic" : "17 OpenAI";
			Scene q("faux-vision", k ? converse::NkGenreFournisseur::NK_ANTHROPIC : converse::NkGenreFournisseur::NK_OPENAI);
			q.f.cle = NkString("cle-de-banc");
			q.s.cleAttendue = NkString("cle-de-banc");
			q.a.Choisir("cuir");
			q.Tour("Je regarde d'abord.", "regarder", "{}", "voir_graphe", "{}").Tour(nullptr, "changer_couleurs", "{\"couleurs\":[\"#0f2a1c\",\"#2c5c40\"]}").Tour("Un cuir vert foncé.");
			Verifie(q.Jouer("en vert bouteille") && q.f.agent.Issue() == NkTexAgentIssue::NK_FINI && Contient(Texte(q.a.doc), "#2c5c40"), "la boucle va au bout", q.f.agent.Reponse().CStr());
			const NkString r = q.s.Requete(1);
			Verifie(Contient(r, k ? "\"type\":\"tool_result\",\"tool_use_id\":" : "\"role\":\"tool\"") && Contient(r, k ? "\"type\":\"image\",\"source\":{\"type\":\"base64\",\"media_type\":\"image/png\",\"data\":\"iVBORw0KGgo" : "\"image_url\":{\"url\":\"data:image/png;base64,iVBORw0KGgo"), "les resultats et l'image au format du service");
			converse::NkJsonDoc j;
			Verifie(j.Lire(r) && j.Lire(q.s.Requete(2)), "un corps juste");
		}
		{
			sOu = "19 un modèle qui voit, chez Ollama";
			Scene q("faux-vision");
			q.a.Choisir("carrelage");
			q.Tour(nullptr, "regarder", "{}").Tour(nullptr, "ajuster", "{\"taille\":0.5}").Tour(nullptr, "regarder", "{}").Tour("Les carreaux sont deux fois plus petits.");
			Verifie(q.Jouer("plus petits") && Contient(q.s.Requete(1), "\"images\":[\"iVBORw0KGgo"), "l'apercu part avec le resultat");
			const NkString r = q.s.Requete(3);
			const NkString::SizeType un = r.Find("\"images\":[", 0);
			Verifie(un != NkString::npos && r.Find("\"images\":[", un + 5) == NkString::npos, "une seule image a la fois, la derniere");
			Scene m;
			m.a.Choisir("carrelage");
			m.Tour(nullptr, "regarder", "{}").Tour("Oui.");
			Verifie(m.Jouer("c'est bien ?") && !Contient(m.s.Requete(1), "\"images\":["), "un modele qui ne voit pas ne recoit que les mots");
		}
		{
			sOu = "20 des variantes, puis « la deuxième »";
			Scene q;
			q.a.Choisir("beton");
			const NkString avant = Texte(q.a.doc);
			q.Tour(nullptr, "proposer_variantes", "{\"variantes\":[{\"titre\":\"chaude\",\"commandes\":\"variante chaleur=0.8\"},{\"titre\":\"nuit\",\"commandes\":[\"palette #10131c #39415a\",\"variante lumiere=0.9\"]}]}").Tour("Deux ambiances : chaude, ou nuit. Laquelle ?");
			Verifie(q.Jouer("propose-moi des ambiances") && Texte(q.a.doc) == avant && q.a.propositions.Size() == 2u && q.f.agent.Changements() == 0u, "proposer ne change rien");
			q.Tour(nullptr, "choisir_variante", "{\"numero\":2}").Tour("La nuit est posée.");
			Verifie(q.Jouer("la deuxième") && Contient(q.Message(2, -2), "2. nuit") && !(Texte(q.a.doc) == avant) && q.a.Annuler() && Texte(q.a.doc) == avant, "la deuxieme est posee, en un cran", q.Message(2, -2).CStr());
		}
		{
			sOu = "21 poser sur l'objet";
			Scene q;
			bool permis = false;
			q.a.Choisir("bois");
			q.a.doc.hote = NkTexHote{&permis, PoserTemoin};
			q.f.agent.contexte = NkString("Objet choisi dans la scène : aucun.");
			q.Tour(nullptr, "poser_sur_objet", "{}").Tour("Choisis d'abord un objet, puis redemande-le-moi.");
			Verifie(q.Jouer("mets-la sur la table") && q.f.agent.Refus() == 1u && Contient(q.Message(1, -1), "Aucun objet choisi") && Contient(q.Message(0, 1), "Objet choisi dans la scène : aucun."), "le refus de la scene revient tel quel", q.Message(1, -1).CStr());
			permis = true;
			q.Tour(nullptr, "poser_sur_objet", "{\"objet\":\"Table 1\"}").Tour("C'est posé sur la table.");
			Verifie(q.Jouer("c'est la Table 1") && q.Etape(0).ligne == NkString("Matière posée sur « Table 1 »") && Contient(q.Message(q.s.Requetes() - 1u, -1), "posée sur"), "accepte, il le dit", q.Etape(0).ligne.CStr());
		}
		{
			sOu = "22 il prétend avoir agi";
			Scene q;
			q.a.Choisir("bois");
			q.Tour("J'ai ajouté des rayures à la matière.").Tour(nullptr, "poser_couche", "{\"nom\":\"rayures\",\"motif\":\"rayures\",\"relief\":-0.3}").Tour("Des rayures fines traversent le bois.");
			Verifie(q.Jouer("raye-le") && q.f.agent.Changements() == 1u && Contient(q.Message(1, -1), "Tu n'as appelé aucun outil"), "« j'ai fait » sans rien faire est repris une fois");
			q.Tour("C'est fait !").Tour("C'est fait !");
			const uint32 n = q.s.Requetes();
			Verifie(q.Jouer("encore") && q.s.Requetes() == n + 2u && !q.f.Occupe(), "une fois, pas deux");
		}
		{
			sOu = "23 réponse vide, réflexion visible";
			Scene q;
			q.a.Choisir("bois");
			q.Tour("<think>hmm, variante lumiere=0.1 ?</think>").Tour("<think>bon.\n<outil nom=\"regarder\">{}</outil></think>Le bois est déjà sombre.");
			Verifie(q.Jouer("il est sombre non ?") && q.f.agent.Reponse() == NkString("Le bois est déjà sombre.") && q.f.agent.Etapes().Empty() && Contient(q.Message(1, -1), "Ta réponse est vide"), "la reflexion n'agit pas et ne se lit pas", q.f.agent.Reponse().CStr());
		}
		{
			sOu = "24 la main au milieu";
			Scene q;
			q.a.Choisir("bois");
			const uint32 n = q.a.doc.NbAnnuler();
			q.Tour(nullptr, "ajuster", "{\"lumiere\":0.8}", "ajuster", "{\"lumiere\":0.7}").Tour(nullptr, "ajuster", "{\"teinte\":15}").Tour("Voilà.");
			Verifie(!q.Jouer("plus sombre", 2u), "deux etapes");
			q.a.Jouer("variante saturation=0.3");
			const NkString main = Texte(q.a.doc);
			Verifie(q.Suivre() && Contient(q.Message(2, -1), "L'utilisateur a changé la matière à la main"), "le modele sait que la main a bouge", q.Message(2, -1).CStr());
			Verifie(q.a.doc.NbAnnuler() == n + 3u && q.a.Annuler() && Texte(q.a.doc) == main, "le geste de la main garde son cran");
			// pendant qu'il tire un curseur, l'assistant attend
			q.Tour(nullptr, "ajuster", "{\"lumiere\":0.9}").Tour("Voilà.");
			q.a.Saisir();
			q.f.Demander("encore un peu");
			q.a.Saisir();
			Verifie(!q.Suivre(0, 400.0) && q.f.agent.Etapes().Empty(), "un curseur tenu fait attendre l'assistant");
			q.a.Lacher();
			Verifie(q.Suivre() && q.f.agent.Changements() == 1u, "relache, il reprend");
		}
		{
			sOu = "25 petit modèle";
			Scene q("faux-texte");
			q.f.agent.reduit = true;
			q.f.outilsModele = 0;
			q.a.Choisir("bois");
			q.Tour("ok");
			Verifie(q.Jouer("salut") && q.s.Requetes() == 1u && Contient(q.Message(0, 0), "- poser_couche") && !Contient(q.Message(0, 0), "- exporter"), "les outils essentiels seulement, sans essai perdu en natif");
			char b[80];
			NkSnprintf(b, sizeof(b), "%u octets envoyes", (unsigned)q.s.Requete(0).Length());
			Verifie(q.s.Requete(0).Length() < 14000u, "une invite qui tient dans la fenetre d'un petit modele", b);
			NkFputs((NkString("  invite reduite : ") + NkString(b) + NkString("\n")).CStr(), NkStdStream::NK_StdStream_Output);
		}
		{
			sOu = "26 longue conversation";
			Scene q;
			q.a.Choisir("plaid");
			q.f.agent.budget = 9000u;
			const char *const regards[] = {"{}", "{\"noeud\":\"sortie\"}"};
			for (int32 i = 0; i < 9; ++i) {
				q.Tour(nullptr, "bibliotheque", "{}", "catalogue", i % 2 ? "{\"type\":\"bruit\"}" : "{}", "voir_graphe", regards[i % 2]);
				q.Tour("Réponse longue, pour remplir la place : elle répète, elle répète, elle répète, elle répète, elle répète, elle répète, elle répète.");
				Verifie(q.Jouer("encore une question, sur la même matière ?"), "elle finit");
			}
			uint32 pire = 0;
			for (uint32 i = 0; i < q.s.Requetes(); ++i) {
				converse::NkJsonDoc j;
				if (!j.Lire(q.s.Requete(i)))
					continue;
				uint32 n = 0;
				const int32 m = j.Membre(j.Racine(), "messages");
				for (uint32 k = 0; k < j.Taille(m); ++k)
					n += (uint32)j.TexteDe(j.Element(m, k), "content").Length();
				pire = n > pire ? n : pire;
				Verifie(j.TexteDe(m, "0.content").StartsWith("Tu es l'assistant"), "la consigne reste en tete");
			}
			char b[80];
			NkSnprintf(b, sizeof(b), "%u caracteres au plus", pire);
			Verifie(pire < 13000u, "l'ancien se resume : l'invite ne deborde pas", b);
		}
		{
			sOu = "29 des images à écrire, hors du fil";
			struct Hote {
					NkAtomic<uint32> cuits{0u};
					uint32 exports = 0, refus = 0;
					bool cuitAvant = false;
			};
			static Hote h; // Cuire n'a pas de donnees : il peut tourner sur n'importe quel fil
			Scene q;
			q.a.Choisir("carrelage");
			NkTexOutilsHote &o = q.f.agent.outils.hote;
			o.donnees = &h;
			o.Dossier = [](void *d, NkTexAtelier &, const char *objet, NkString &dossier, NkString &rep) {
				if (objet) {
					++((Hote *)d)->refus;
					rep = NkString("Aucun objet choisi : clique sur un objet.");
					return false;
				}
				dossier = NkString("Build");
				return true;
			};
			o.Cuire = [](const NkString &, NkString &) {
				h.cuits.FetchAdd(1u);
				NkChrono::Sleep((int64)300);
				return true;
			};
			o.Exporter = [](void *d, NkTexAtelier &a, int32 taille, NkString &rep) {
				Hote &k = *(Hote *)d;
				++k.exports;
				k.cuitAvant = a.doc.exporte.cuit && a.doc.exporte.version == a.doc.Version();
				return a.doc.Exporter("Build", taille, rep);
			};
			const float64 avant = sPire;
			sPire = 0.0;
			q.a.Jouer("titre banc_assistant");
			q.Tour(nullptr, "poser_sur_objet", "{}", "exporter", "{\"taille\":256}").Tour("Les images sont écrites.");
			Verifie(q.Jouer("exporte-la") && h.refus == 1u && q.Etape(0).refus && h.exports == 1u && h.cuits.Load() == 1u && h.cuitAvant, "le refus vient avant le calcul ; les images sont pretes quand le geste arrive");
			char b[80];
			NkSnprintf(b, sizeof(b), "%.0f ms", sPire);
			Verifie(sPire < 120.0, "la fenetre n'attend pas les images", b);
			NkString rep;
			NkChrono c;
			Verifie(q.a.doc.Exporter("Build", 256, rep) && Contient(rep, "exporte Build/banc_assistant") && c.Elapsed().ToMilliseconds() < 60.0, "le meme export ne recalcule rien", rep.CStr());
			const char *const kF[] = {"_couleur.png", "_normale.png", "_orm.png", "_hauteur.png", ".nktexg"};
			(void)NkFile::Delete("Build/banc_assistant_orm.png");
			Verifie(q.a.doc.Exporter("Build", 256, rep) && NkFile::Exists("Build/banc_assistant_orm.png"), "un fichier efface se refait");
			// arretee pendant l'ecriture : la demande suivante n'attend pas, et le resultat de l'ancienne se jette
			q.a.Jouer("variante lumiere=0.9");
			q.Tour(nullptr, "exporter", "{\"taille\":256}");
			q.f.Demander("encore");
			NkChrono t;
			while (h.cuits.Load() < 2u && t.Elapsed().ToMilliseconds() < 20000.0) {
				(void)q.f.Avancer();
				NkChrono::Sleep((int64)1);
			}
			NkChrono d;
			q.f.Arreter();
			q.Tour(nullptr, "voir_graphe", "{}").Tour("C'est un carrelage.");
			q.f.Demander("c'est quoi ?");
			const float64 ms = d.Elapsed().ToMilliseconds();
			NkSnprintf(b, sizeof(b), "%.0f ms", ms);
			Verifie(ms < 60.0 && h.cuits.Load() == 2u, "arreter puis redemander n'attend pas l'ecriture", b);
			Verifie(q.Suivre() && q.f.agent.Reponse() == NkString("C'est un carrelage.") && q.f.agent.Etapes().Size() == 1u && h.exports == 1u, "le calcul de la demande arretee se jette", q.f.agent.Reponse().CStr());
			for (const char *f : kF)
				(void)NkFile::Delete((NkString("Build/banc_assistant") + NkString(f)).CStr());
			sPire = sPire > avant ? sPire : avant;
		}
		{
			sOu = "28 une conversation rouverte";
			Scene q;
			q.a.Choisir("bois");
			q.f.agent.Reprendre(NkString("un vieux parquet"), NkString("Voilà un parquet gris."));
			q.Tour("Il est gris.");
			Verifie(q.Jouer("il est comment déjà ?") && Contient(q.s.Requete(0), "un vieux parquet") && Contient(q.s.Requete(0), "Voilà un parquet gris."), "ses tours d'avant reviennent");
			q.f.agent.Oublier();
			q.Tour("Je ne sais pas.");
			Verifie(q.Jouer("et là ?") && !Contient(q.s.Requete(1), "un vieux parquet"), "une conversation neuve les oublie");
			Verifie(NkTexPetitModele(NkString("3.2B")) && NkTexPetitModele(NkString("815M")) && !NkTexPetitModele(NkString("7.6B")) && !NkTexPetitModele(NkString("14B")) && !NkTexPetitModele(NkString("")), "un petit modele se reconnait a sa taille");
		}
		{
			sOu = "27 annuler la demande d'avant, rien d'autre";
			Scene q;
			q.a.Choisir("bois");
			const NkString avant = Texte(q.a.doc);
			q.Tour(nullptr, "ajuster", "{\"lumiere\":0.8}", "poser_couche", "{\"nom\":\"rayures\",\"motif\":\"rayures\",\"couleur\":\"noir\"}").Tour("Plus sombre et rayé.");
			q.Jouer("plus vieux");
			const NkString apres = Texte(q.a.doc);
			q.Tour(nullptr, "annuler", "{}").Tour("Je suis revenu en arrière.");
			Verifie(q.Jouer("non, remets comme avant") && Texte(q.a.doc) == avant, "UN annuler defait toute la demande d'avant");
			Verifie(q.a.Retablir() && Texte(q.a.doc) == apres, "Retablir la rend");
		}
	}
} // namespace

unsigned BancAgent(unsigned *cas) {
	sCas = sRouges = 0;
	Outils();
	TextesLus();
	Chantiers();
	Regards();
	Conversations();
	char b[300];
	NkSnprintf(b, sizeof(b), "  assistant : le plus long temps pris a la fenetre, %.1f ms (%s)\n", sPire, sPireQuoi.CStr());
	NkFputs(b, NkStdStream::NK_StdStream_Output);
	*cas = sCas;
	return sRouges;
}
