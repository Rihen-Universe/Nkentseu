/**
 * @file ai_cases.cpp
 * @brief @File    Applications/NkTexGrapheBanc/src/ai_cases.cpp
 * @details CE QUE L'IA FAIT AU DOCUMENT, SANS IA : des reponses ecrites a la main, telles qu'un petit
 *          modele les rend (puces, phrases, fautes), jouees par la vraie session. Plus la couche, les
 *          couleurs par leur nom et le retrait qui recoud, dont l'IA se sert.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "ai.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexAI.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCase = 0, sRed = 0;

	void Verified(bool ok, const char *name, const char *detail = "") {
		++sCase;
		sRed += ok ? 0u : 1u;
		if (ok)
			return;
		const char *const t[] = {"ROUGE ", name, " : ", detail, "\n"};
		for (const char *x : t)
			NkFputs(x, NkStdStream::NK_StdStream_Output);
	}

	bool Contains(const NkString &s, const char *m) {
		return s.Find(m, 0) != NkString::npos;
	}

	NkString Text(const NkTexDocument &d) {
		NkString t;
		d.Write(t, false);
		return t;
	}

	/// Une reponse brute -> les lignes lues, separees par « | ».
	void Reading(const char *raw, const char *expected) {
		NkTexDocument d;
		NkString r, p, o;
		d.ExecuteText("ajouter bruit veines\najouter rampe teinte_bois", r);
		NkVector<NkString> l;
		NkTexAIParseAnswer(d, raw, l, p);
		for (usize i = 0; i < l.Size(); ++i) {
			o.Append(i ? "|" : "");
			o.Append(l[i]);
		}
		NkString det("lu « ");
		det.Append(o);
		det.Append(" », attendu « ");
		det.Append(expected);
		det.Append(" »");
		Verified(o == NkString(expected), "lecture d'une reponse", det.CStr());
	}
} // namespace

/// « variante chaleur=1 » sur un gris : r x 1.45, b x 0.55, puis la luminance d'avant.
static void Value3();

unsigned BenchAINoModel(unsigned *cas) {
	char b[600];

	// ── LES COULEURS PAR LEUR NOM ────────────────────────────────────────────
	{
		float32 a[3], c[3];
		Verified(NkTexReadColor("Bleu_Nuit", a) && NkTexReadColor("#151f3d", c) && a[2] == c[2] && a[0] == c[0],
				 "une couleur par son nom");
		Verified(!NkTexReadColor("chouette", a), "un mot qui n'est pas une couleur");
		NkTexDocument d;
		NkString r;
		Verified(d.Execute("ajouter rampe t arrets=\"0 brun_fonce; 1 creme\"", r) &&
					 Contains(Text(d), "0 #3b2517; 1 #e9dfc6"),
				 "une rampe en noms", Text(d).CStr());
	}

	// ── LA COUCHE : la quantite dite est la quantite couverte, et « retirer » rend le document ──
	static const char *const kPatterns[] = {"taches", "rayures", "coulures", "creux", "aretes", "grain", "points"};
	for (const char *m : kPatterns)
		for (float32 q : {0.15f, 0.4f}) {
			NkTexDocument d;
			NkString r, cmd;
			d.Execute("modele pierre", r);
			NkSnprintf(b, sizeof(b), "couche essai motif=%s couleur=rouille quantite=%.2f rugosite=0.9 relief=0.2", m,
					   (double)q);
			const bool ok = d.Execute(b, r);
			NkTexMaps c;
			d.Compute(512, c, &r, true);
			const NkTexImage *im = d.evaluator.ImageOf(d.FindNode("essai_masque"));
			uint32 n = 0;
			for (usize i = 0; im && i < im->px.Size(); ++i)
				n += im->px[i] > 0.5f ? 1u : 0u;
			const float32 part = im ? (float32)n / (float32)im->px.Size() : -1.f;
			// 3 points : le seuil est mesure a 256, l'image est a 512
			char det[400];
			NkSnprintf(det, sizeof(det), "%s : couvert %.3f pour %.2f ; raccord %.2f ; %s", m, (double)part, (double)q,
					   (double)NkTexSeam(c.color), r.CStr());
			Verified(ok && part > q - 0.03f && part < q + 0.03f, "la quantite d'une couche est mesuree", det);
			Verified(NkTexSeam(c.color) < 2.f, "une couche se raccorde", det);
		}
	{
		NkString liste(NkTexOverlayPatterns()), m;
		for (uint32 k = 0; k < NkTexPresetCount(); ++k) {
			for (const char *p = liste.CStr();; ++p) {
				if (*p && *p != '|') {
					m.Append(*p);
					continue;
				}
				NkTexDocument d;
				NkString r, cmd("modele ");
				cmd.Append(NkTexPresetAt(k).key);
				d.Execute(cmd.CStr(), r);
				const NkString t0 = Text(d);
				cmd = NkString("couche rouille couleur=#8a4520 rugosite=0.9 relief=-0.2 metal=0.1 motif=");
				cmd.Append(m);
				const bool ok = d.Execute(cmd.CStr(), r);
				const uint32 crans = d.UndoCount();
				const bool bouge = !(Text(d) == t0);
				cmd.Append(" sur ");
				cmd.Append(NkTexPresetAt(k).key);
				cmd.Append(" : ");
				cmd.Append(r);
				const bool retire = d.Execute("retirer rouille", r);
				cmd.Append(Text(d));
				Verified(ok && bouge && crans == 2 && retire && Text(d) == t0,
						 "couche puis retirer : le document d'avant", cmd.CStr());
				m = NkString();
				if (!*p)
					break;
			}
		}
	}
	{ // les refus d'une couche ne laissent rien
		static const char *const kR[][2] = {
			{"couche x motif=zebre couleur=rouge", "motif inconnu"},
			{"couche x motif=taches", "change au moins une chose"},
			{"couche x couleur=chouette", "couleur attend"},
			{"couche x couleur=rouge quantite=3", "0.01 a 1"},
			{"couche x couleur=rouge force=3", "n'a pas de reglage"},
			{"couche x motif=creux couleur=rouge", "rien n'est relie a sortie.hauteur"}};
		for (auto &x : kR) {
			NkTexDocument d;
			NkString r;
			const NkString t0 = Text(d);
			const bool ok = d.Execute(x[0], r);
			Verified(!ok && Contains(r, x[1]) && Text(d) == t0 && d.UndoCount() == 0, x[0], r.CStr());
		}
	}

	// ── LE TYPE A LA PLACE DU NOM ; LA COULEUR D'UNE RAMPE ───────────────────
	{
		NkTexDocument d;
		NkString r;
		d.ExecuteText("ajouter bruit veines\najouter rampe teinte_bois arrets=\"0 #404040; 1 #c0c0c0\"", r);
		Verified(d.Execute("regler rampe lissage=lisse", r) && Contains(Text(d), "lissage=lisse"),
				 "le seul noeud de ce type", r.CStr());
		Verified(d.Execute("regler teinte_bois couleur=#ff0000", r), "la couleur d'une rampe", r.CStr());
		const graph::NkGraphValue *v = d.Graph().FindProp(d.FindNode("teinte_bois"), "arrets");
		NkVector<NkTexRampStop> a;
		NkTexReadRamp(v->text.CStr(), a);
		Verified(a.Size() == 2 && a[0].c[0] > 10.f * a[0].c[1] && a[1].c[0] > 5.f * a[0].c[0],
				 "la rampe garde ses clairs et ses sombres", v->text.CStr());
		d.Execute("ajouter bruit cernes", r);
		Verified(!d.Execute("regler bruit octaves=2", r) && Contains(r, "veines, cernes"),
				 "deux noeuds de ce type : en nommer un", r.CStr());
	}

	// ── RETIRER RECOUD ; « net » ne recoud pas ───────────────────────────────
	{
		const char *P = "ajouter bruit b\najouter niveaux n\najouter rampe r\nrelier b -> n\nrelier n -> r\nrelier r "
						"-> sortie.couleur";
		NkTexDocument d;
		NkString r;
		d.ExecuteText(P, r);
		d.Execute("retirer n", r);
		Verified(Contains(Text(d), "relier b.valeur -> r.entree") && Contains(r, "b relie a r.entree"),
				 "retirer recoud", r.CStr());
		NkTexDocument e;
		e.ExecuteText(P, r);
		e.Execute("retirer n net=oui", r);
		Verified(!Contains(Text(e), "-> r.entree"), "retirer net ne recoud pas", Text(e).CStr());
	}

	// ── VARIANTE : rugosite et relief ────────────────────────────────────────
	{
		NkTexDocument d;
		NkString r;
		NkTexMaps c;
		d.ExecuteText("regler sortie rugosite=0.4\nvariante rugosite=0.25 relief=2", r);
		d.Compute(16, c);
		Verified(c.orm.px[1] > 0.6499f && c.orm.px[1] < 0.6501f && Contains(Text(d), "relief=4"),
				 "variante sur une rugosite posee", Text(d).CStr());
		NkTexDocument e;
		e.ExecuteText(
			"ajouter valeur v valeur=0.5\nrelier v -> sortie.rugosite\nvariante rugosite=0.3\nvariante rugosite=-0.4",
			r);
		e.Compute(16, c);
		Verified(c.orm.px[1] > 0.3999f && c.orm.px[1] < 0.4001f && e.Graph().NodeCount() == 3,
				 "deux variantes, un seul noeud", Text(e).CStr());
	}

	{
		NkTexDocument d;
		NkString r;
		NkTexMaps c;
		d.ExecuteText("regler sortie rugosite=0.4\nvariante mat=0.3\nvariante brillant=0.5", r);
		d.Compute(16, c);
		Verified(c.orm.px[1] > 0.1999f && c.orm.px[1] < 0.2001f, "mat puis brillant", Text(d).CStr());
	}
	{ // taille et nombre, pour toute la matiere ou pour un noeud
		NkTexDocument d;
		NkString r;
		d.ExecuteText("ajouter briques a colonnes=4 rangees=8\najouter tissage t fils_x=64 fils_y=32\najouter rampe c "
					  "arrets=\"0 #404040; 1 #808080\"",
					  r);
		Verified(d.Execute("variante nombre=2", r) && Contains(Text(d), "colonnes=8 rangees=16") &&
					 Contains(Text(d), "fils_x=128 fils_y=64"),
				 "variante nombre", Text(d).CStr());
		Verified(d.Execute("variante taille=2", r) && Contains(Text(d), "colonnes=4 rangees=8") &&
					 Contains(Text(d), "fils_x=64 fils_y=32"),
				 "variante taille", Text(d).CStr());
		Verified(d.Execute("regler t taille=2 irregulier=0.2", r) &&
					 Contains(Text(d), "fils_x=32 fils_y=16 irregulier=0.2") && Contains(Text(d), "colonnes=4"),
				 "regler un noeud, en taille", Text(d).CStr());
		Verified(d.Execute("regler c lumiere=0", r) && Contains(Text(d), "0 #000000; 1 #000000"),
				 "regler une rampe, en lumiere", Text(d).CStr());
	}
	{ // redire une couche la refait ; fausse, l'ancienne reste
		NkTexDocument d;
		NkString r;
		d.ExecuteText("modele pierre\ncouche rouille couleur=rouille quantite=0.2", r);
		const uint32 n = d.Graph().NodeCount();
		const NkString t0 = Text(d);
		Verified(d.Execute("couche rouille couleur=rouille quantite=0.6", r) && d.Graph().NodeCount() == n &&
					 Contains(r, "refaite"),
				 "une couche redite est refaite", r.CStr());
		d.Undo();
		Verified(!d.Execute("couche rouille couleur=rouille motif=zebre", r) && Text(d) == t0,
				 "une couche fausse laisse l'ancienne", r.CStr());
		Verified(d.Execute("couche voile couleur=blanc quantite=1", r) &&
					 (d.Execute("erreurs", r), r == NkString("aucune erreur")),
				 "une couche pleine n'a pas de noeud inutile", r.CStr());
	}

	// ── « ERREURS » ──────────────────────────────────────────────────────────
	for (uint32 i = 0; i < NkTexPresetCount(); ++i) {
		NkTexDocument d;
		NkString r, cmd("modele ");
		cmd.Append(NkTexPresetAt(i).key);
		d.Execute(cmd.CStr(), r);
		d.Execute("erreurs", r);
		cmd.Append(" : ");
		cmd.Append(r);
		Verified(r == NkString("aucune erreur"), "un modele de la bibliotheque n'a pas de defaut", cmd.CStr());
	}
	{
		NkTexDocument d;
		NkString r;
		d.ExecuteText("modele bois\ndelier sortie.couleur", r);
		d.Execute("erreurs", r);
		Verified(Contains(r, "la matiere est grise") && Contains(r, "relier avec_joint -> sortie.couleur"),
				 "erreurs : le fil manquant est nomme", r.CStr());
	}

	{
		NkTexDocument d;
		NkString r;
		d.ExecuteText("modele lin\ndelier sortie.hauteur", r);
		d.Execute("erreurs", r);
		Verified(Contains(r, "relier fils.hauteur -> sortie.hauteur"), "erreurs : le relief perdu", r.CStr());
		d.ExecuteText("nouveau\najouter bruit b\najouter melange m\nregler m masque=b fond=0.2", r);
		Verified(Contains(Text(d), "relier b.valeur -> m.masque") && Contains(Text(d), "fond=0.2"),
				 "regler une entree par un noeud : un fil", Text(d).CStr());
	}

	// ── LE MODELE LE PLUS PROCHE D'UNE PHRASE ────────────────────────────────
	{
		static const char *const kP[][2] = {{"Des planches de chêne", "bois"},	  {"un parquet", "bois"},
											{"Du tissu pour un rideau", "lin"},	  {"une roche", "pierre"},
											{"des carreaux blancs", "carrelage"}, {"de la lave en fusion", ""}};
		for (auto &x : kP) {
			const NkTexPreset *m = NkTexNearestPreset(x[0]);
			Verified(NkString(m ? m->key : "") == NkString(x[1]), x[0], m ? m->key : "aucun");
		}
	}

	// ── LES PROPOSITIONS : des mots vers des commandes ───────────────────────
	{
		static const char *const kC[][3] = {
			{"", "un bois sombre, verni", "variante lumiere=0.5|variante brillant=0.3"},
			{"", "le sol est trop brillant", "variante mat=0.3"},
			{"", "complètement mat", "variante mat=1"},
			{"", "du lin vert olive", "palette #505024 #6b6a32 #81803e"},
			{"", "un cuir marron foncé", "palette #2f1b0d #402715 #4f311b"},
			{"", "des confettis gris sur du sable", "couche confettis motif=taches couleur=#808080 quantite=0.25"},
			{"", "une pierre avec de la mousse jaune",
			 "couche mousse motif=creux couleur=#dcb83c quantite=0.35 rugosite=0.95 relief=0.2"},
			{"", "un mur avec des joints sombres", "regler sortie couleur=#2b2825"},
			{"", "moins de lames", "variante nombre=0.5"},
			{"modele carrelage", "des taches de rouille",
			 "couche rouille motif=taches couleur=#8a4520 quantite=0.25 rugosite=0.9"},
			{"modele carrelage", "un peu sale",
			 "couche salete motif=taches couleur=#6f6650 quantite=0.21 rugosite=0.95 opacite=0.5"},
			{"", "bonjour", ""},
			{"modele carrelage", "retire les joints", "regler carreaux joint=0"},
			{"modele pierre\ncouche lichen motif=taches couleur=#b9a53a", "enlève le lichen", "retirer lichen"},
			{"modele lin\ndelier sortie.hauteur", "le relief a disparu", "relier fils.hauteur -> sortie.hauteur"},
		};
		for (auto &x : kC) {
			NkTexDocument d;
			NkString r, t;
			d.ExecuteText(x[0], r);
			NkVector<NkString> l;
			NkTexAISuggestions(d, x[1], l);
			for (usize i = 0; i < l.Size(); ++i) {
				t.Append(i ? "|" : "");
				t.Append(l[i]);
			}
			Verified(t == NkString(x[2]), x[1], t.CStr());
		}
		// chaque proposition se joue : une commande refusee serait une mauvaise lecon
		NkTexDocument d;
		NkString r;
		d.Execute("modele bois", r);
		NkVector<NkString> l;
		NkTexAISuggestions(d,
						   "sombre, huile, mat, vif, terne, grossier, relief, use, sale, rouille, mousse, lichen, "
						   "neige, rayures, coulures, briques, bleu",
						   l);
		for (usize i = 0; i < l.Size(); ++i)
			Verified(d.Execute(l[i].CStr(), r), l[i].CStr(), r.CStr());
		char b[40];
		NkSnprintf(b, sizeof(b), "%u lignes", (uint32)l.Size());
		Verified(l.Size() == 16, "chaque mot a sa commande (vif et terne : la meme cle, une seule ligne)", b);
	}

	// ── LIRE CE QU'UN PETIT MODELE ECRIT ─────────────────────────────────────
	Reading("variante lumiere=0.5", "variante lumiere=0.5");
	Reading("Voici les commandes :\n\n```\n1. variante lumiere=0.5\n2) palette #102030, #405060\n```\nJ'espère que "
			"cela vous aide !",
			"variante lumiere=0.5|palette #102030, #405060");
	Reading("- **variante** lumiere=0.5\n* `relier veines -> teinte_bois.entree`",
			"variante lumiere=0.5|relier veines -> teinte_bois.entree");
	Reading("variante: lumiere=0.5 (plus sombre)\nvariante rugosite=-0.2 # huilé",
			"variante lumiere=0.5|variante rugosite=-0.2");
	Reading(
		"veines -> teinte_bois.entree\nveines octaves=3\ncellules pierres echelle_x=4\nlumiere=0.5",
		"relier veines -> teinte_bois.entree|regler veines octaves=3|ajouter cellules pierres echelle_x=4 lumiere=0.5");
	Reading("couche mousse\n  motif=creux\n  couleur=#4f6630", "couche mousse motif=creux couleur=#4f6630");
	Reading("variante lumiere=0.5; retirer veines", "variante lumiere=0.5|retirer veines");
	Reading("regler teinte_bois arrets=\"0 #111111; 1 #ffffff\".",
			"regler teinte_bois arrets=\"0 #111111; 1 #ffffff\"");
	Reading("Ajouter de la mousse dans les creux du mur", "");
	Reading("", "");
	Reading("retirer veines\nretirer veines\nretirer veines", "retirer veines");

	// ── LA SESSION ───────────────────────────────────────────────────────────
	{ // « couche » sur un noeud du graphe : un reglage de ce noeud, ce que la couche ne connait pas s'oublie
		NkTexDocument d;
		NkString r;
		d.Execute("modele bois", r);
		NkTexAISession s;
		s.Begin(d, "deux fois plus de lames");
		Verified(Contains(s.Messages()[s.Messages().Size() - 1].text, "variante nombre=2\n"),
				 "la proposition est dans la demande");
		s.Receive("couche lames motif=briques colonnes=10 rangees=1 couleur=#ffffff");
		s.Apply(d, r);
		NkTexDocument d2;
		NkString r2;
		d2.Execute("modele bois", r2);
		NkTexAISession s2;
		s2.Begin(d2, "rends le bois plus clair et mets deux fois plus de lames");
		s2.Receive("variante lumiere=1.5\ncouche bois motif=taches couleur=#f5f5dc quantite=0.8\najouter lames "
				   "type=briques colonnes=10 rangees=1");
		s2.Apply(d2, r2);
		Verified(Contains(r2, "regler lames colonnes=10 rangees=1 :") && !Contains(r2, "couche bois") &&
					 s2.AnswerCount() == 1,
				 "« ajouter lames type=briques » regle le noeud lames, et le bois ne se recouvre pas", r2.CStr());
		Verified(Contains(r, "regler lames colonnes=10 rangees=1 :") && !Contains(Text(d), "lames_motif"),
				 "une couche sur un noeud devient un reglage", r.CStr());
	}
	{ // le geste de trop : la proposition est jouee, le reste est ecarte, et un modele de confiance garde tout
		for (int32 on = 0; on < 2; ++on) {
			NkTexDocument d;
			NkString r;
			d.Execute("modele carrelage", r);
			NkTexAISession s;
			s.careful = on == 0;
			s.Begin(d, "Ajoute des taches de rouille sur le carrelage.");
			const NkTexAIState e = s.Receive("couche rouille motif=taches couleur=#8a4520 quantite=0.25 "
											 "rugosite=0.9\nregler avec_joint mode=ajouter");
			s.Apply(d, r);
			Verified(e == NkTexAIState::NK_TexAIState_Finished && Contains(r, "couche rouille posee") &&
						 Contains(r, "regler avec_joint") == (on == 1),
					 on ? "modele de confiance : tout passe" : "le geste de trop est ecarte", r.CStr());
		}
		NkTexDocument d;
		NkString r;
		d.ExecuteText("modele bois\ndelier sortie.couleur", r);
		NkTexAISession s;
		s.Begin(d, "La matière est devenue toute grise, corrige-la.");
		const NkTexAIState e =
			s.Receive("relier avec_joint -> sortie.couleur\nregler sortie couleur=#808080 rugosite=0.95");
		s.Apply(d, r);
		Verified(e == NkTexAIState::NK_TexAIState_Finished &&
					 Contains(Text(d), "relier avec_joint.sortie -> sortie.couleur"),
				 "reparer, sans le geste de trop", r.CStr());
		s.Begin(d, "rends-la mate");
		Verified(s.Receive("regler avec_joint opacite=0.9") == NkTexAIState::NK_TexAIState_Finished &&
					 s.Commands().Size() == 1 && s.Commands()[0] == NkString("variante mat=0.3") &&
					 Contains(s.Message(), "plus mate"),
				 "rien d'utile : la proposition est jouee, et dite", s.Message().CStr());
	}
	{ // personne n'a nomme de couleur : la palette inventee s'ecarte, la couche proposee garde la sienne
		NkTexDocument d;
		NkString r;
		NkTexAISession s;
		s.Begin(d, "un bois sombre, un peu usé");
		s.Receive("modele bois\npalette #2f4f4f #3a3a3a\nvariante lumiere=0.5\ncouche usure motif=aretes "
				  "couleur=#964b00 quantite=0.1");
		s.Apply(d, r);
		Verified(!Contains(r, "palette") && Contains(r, "couche usure motif=aretes couleur=#9a8c78 quantite=0.1 :") &&
					 Contains(s.Prose(), "#2f4f4f"),
				 "aucune couleur nommee : la matiere garde les siennes", r.CStr());
	}
	{ // dans une creation, une couche du nom de la matiere posee la cacherait : ecartee
		NkTexDocument d;
		NkString r;
		NkTexAISession s;
		s.Begin(d, "du tissu de lin avec de la poussière");
		s.Receive("modele lin\ncouche tissu motif=tissage couleur=#0d152c quantite=0.8\ncouche poussiere motif=taches "
				  "couleur=#8c8064 quantite=0.2");
		s.Apply(d, r);
		Verified(!Contains(r, "couche tissu") && Contains(r, "couche poussiere"),
				 "la matiere ne se recouvre pas elle-meme", r.CStr());
	}
	{ // une faute revient au modele, sa correction passe, et le tout fait UN cran
		NkTexDocument d;
		NkString r;
		d.Execute("modele pierre", r);
		const NkString t0 = Text(d);
		const uint32 crans = d.UndoCount();
		NkTexAISession s;
		s.Begin(d, "plus sombre, avec de la mousse");
		Verified(s.Mode() == NkTexAIMode::NK_TexAIMode_Modify &&
					 Contains(s.Messages()[s.Messages().Size() - 1].text, "autres nœuds (« noeuds » les nomme)"),
				 "le graphe est dans la demande, compte");
		s.careful = false;
		s.Begin(d, "plus sombre, avec de la mousse");
		Verified(Contains(s.Messages()[s.Messages().Size() - 1].text, "pierres (cellules)"),
				 "un modele de confiance recoit les noms");
		NkString
			nomme; // la suite aussi sans garde-fou : prudente, la session jouerait elle-meme la mousse (cas plus bas)
		NkTexAIDescribe(d, nomme, "des pierres plus grosses");
		Verified(Contains(nomme, "pierres : cellules echelle_x=") && Contains(nomme, "detail (bruit)"),
				 "un noeud nomme garde ses reglages", nomme.CStr());
		const NkTexAIState e1 = s.Receive("variante lumiere=0.5\ncouche mousse motif=creu couleur=mousse");
		const NkString &result = s.Messages()[s.Messages().Size() - 1].text;
		Verified(e1 == NkTexAIState::NK_TexAIState_Still && Contains(result, "motif inconnu « creu »") &&
					 Contains(result, "creux"),
				 "le refus revient au modele", result.CStr());
		Verified(Text(d) == t0, "le document ne bouge pas avant « Poser »");
		const NkTexAIState e2 = s.Receive("couche mousse motif=creux couleur=mousse");
		const bool pose = s.Apply(d, r);
		Verified(e2 == NkTexAIState::NK_TexAIState_Finished && s.Issues().Empty() && pose &&
					 d.UndoCount() == crans + 1 && Contains(Text(d), "mousse_masque"),
				 "corrige, pose en un cran", r.CStr());
		d.Undo();
		Verified(Text(d) == t0, "annuler rend le document d'avant l'IA");
	}
	{ // un noeud relie a rien, une image qui n'a pas change : dits au modele
		NkTexDocument d;
		NkString r;
		d.Execute("modele pierre", r);
		NkTexAISession s;
		s.Begin(d, "ajoute du grain");
		s.Receive("ajouter bruit grain echelle_x=200 echelle_y=200");
		Verified(Contains(s.Issues(), "« grain » n'est relié à rien") && Contains(s.Issues(), "n'a pas changé"),
				 "ce qui ne se voit pas est dit", s.Issues().CStr());
	}
	{ // pas d'effacement par surprise ; pas de fichier ; deux reponses au plus
		NkTexDocument d;
		NkString r;
		d.Execute("modele pierre", r);
		const NkString t0 = Text(d);
		NkTexAISession s;
		s.careful = false;
		s.Begin(d, "mets de la mousse");
		const NkTexAIState e1 = s.Receive("modele bois\nexporter C:/ailleurs");
		Verified(e1 == NkTexAIState::NK_TexAIState_Still && Contains(s.Issues(), "ce serait tout effacer") &&
					 Contains(s.Issues(), "geste de l'utilisateur"),
				 "ni effacer, ni ecrire un fichier", s.Issues().CStr());
		const NkTexAIState e2 = s.Receive("Je ne sais pas.");
		Verified(e2 == NkTexAIState::NK_TexAIState_Failure && !s.Apply(d, r) && Text(d) == t0,
				 "un echec ne touche a rien", r.CStr());
	}
	{ // la seconde reponse ne refait pas, et ne defait pas, ce que la premiere a reussi
		NkTexDocument d;
		NkString r;
		d.Execute("modele pierre", r);
		NkTexAISession s;
		s.Begin(d, "mets de la neige");
		s.Receive("couche neige motif=creux couleur=blanc quantite=0.3\nregler joint entree=creux");
		const uint32 n = (uint32)s.Commands().Size();
		const NkTexAIState e = s.Receive("couche neige motif=creux couleur=blanc quantite=0.3\nretirer neige\nannuler");
		s.Apply(d, r);
		Verified(n == 1 && e == NkTexAIState::NK_TexAIState_Finished && s.Commands().Size() == 1 &&
					 Contains(Text(d), "neige_masque"),
				 "la correction ne defait pas l'acquis", r.CStr());
		NkTexAISession t;
		t.Begin(d, "plus sombre");
		t.Receive("variante lumiere=0.5\nregler joint entree=creux");
		t.Receive("Rien.");
		Verified(t.Issues().Empty() && t.Commands().Size() == 1, "« rien » clot la demande", t.Issues().CStr());
	}
	{ // creer par-dessus un document : l'ancien revient d'un cran
		NkTexDocument d;
		NkString r;
		d.Execute("modele pierre", r);
		const NkString t0 = Text(d);
		NkTexAISession s;
		s.Begin(d, "Crée un bois clair");
		Verified(s.Mode() == NkTexAIMode::NK_TexAIMode_Create &&
					 Contains(s.Messages()[s.Messages().Size() - 1].text, "modele bois"),
				 "creer propose le modele proche");
		s.Receive("modele bois\nvariante lumiere=1.5");
		s.Apply(d, r);
		Verified(Contains(Text(d), "cernes") && !Contains(Text(d), "pierres"), "creer remplace", r.CStr());
		d.Undo();
		Verified(Text(d) == t0, "l'ancien document revient d'un cran", Text(d).CStr());
	}
	{ // « annuler » par l'IA defait le dernier geste de l'utilisateur
		NkTexDocument d;
		NkString r;
		d.Execute("modele lin", r);
		const NkString t0 = Text(d);
		d.Execute("variante teinte=90", r);
		NkTexAISession s;
		s.Begin(d, "annule");
		const NkTexAIState e = s.Receive("annuler");
		s.Apply(d, r);
		Verified(e == NkTexAIState::NK_TexAIState_Finished && Text(d) == t0, "l'IA annule", r.CStr());
	}

	// ── LES PHRASES D'UN VRAI UTILISATEUR (15/12) ─────────
	{ // fautes, anglais remis en ordre ; un mot juste ne bouge pas
		static const char *const kL[][2] = {
			{"une moquete violette", "une moquette violette"},
			{"du plastic rouge, vernni", "du plastic rouge, verni"},
			{"la table est verte", "la table est verte"},
			{"un livre ouvert", "un livre ouvert"},
			{"A light green wood with old scratches", "un bois green clair avec vieux rayures"},
			{"Make the stone darker and shiny", "fais le pierre fonce et brillant"},
			{"un mat et un or", "un mat et un or"}};
		for (auto &x : kL) {
			const NkString l = NkTexAIReadSentence(x[0]);
			Verified(l == NkString(x[1]), x[0], l.CStr());
		}
		static const char *const kP[][2] = {{"une moquete", "moquette"},
											{"Un sol en marbre", "marbre"},
											{"une plaque de métal", "metal"},
											{"un toit de tuiles", "tuiles"},
											{"de la peinture écaillée sur un béton", "beton"},
											{"a brick wall of the house", "briques"}};
		for (auto &x : kP) {
			const NkTexPreset *m = NkTexNearestPreset(NkTexAIReadSentence(x[0]).CStr());
			Verified(NkString(m ? m->key : "") == NkString(x[1]), x[0], m ? m->key : "aucun");
		}
	}
	{ // les conseils d'une CREATION lisent le modele de depart
		static const char *const kC[][3] = {
			{"modele marbre", "un marbre blanc aux veines grises",
			 "palette #f2f2f0 #c4c4c3 #808080"}, // deux couleurs, une palette
			{"modele carrelage", "un carrelage bleu avec des joints blancs", "regler avec_joint fond=#f2f2f0|palette"},
			{"modele craquele", "une terre craquelée", ""}, // elle l'est deja
			{"modele pierre", "une pierre avec du gravier dans les creux",
			 "couche gravier matiere=gravier motif=creux quantite=0.4"},
			{"modele uni", "une nappe rouge", "palette"}, // un nom inconnu : la couleur est celle de la matiere
		};
		for (auto &x : kC) {
			NkTexDocument d;
			NkString r, t;
			d.ExecuteText(x[0], r);
			NkVector<NkString> l;
			NkTexAISuggestions(d, x[1], l, true);
			for (usize i = 0; i < l.Size(); ++i) {
				t.Append(i ? "|" : "");
				t.Append(l[i]);
			}
			Verified(x[2][0] ? Contains(t, x[2]) : t.Empty(), x[1], t.CStr());
		}
		NkVector<NkString> l;
		bool approche = false;
		NkTexDocument d;
		NkTexAISuggestions(d, "du vert cresson", l, true, &approche);
		Verified(approche, "« vert cresson » : la couleur proposee n'est qu'approchee");
		NkTexAISuggestions(d, "du vert olive", l, true, &approche);
		Verified(!approche, "« vert olive » est connu");
		NkTexAISuggestions(d, "remets comme avant", l);
		Verified(l.Size() == 1 && l[0] == NkString("annuler"), "« comme avant » : annuler, et rien d'autre");
		NkVector<NkString> inc;
		NkTexAIUnknownWords("fais-moi un bois bleu qui ressemble à une girafe", inc);
		Verified(inc.Size() == 2 && inc[1] == NkString("girafe"), "les mots inconnus",
				 inc.Size() ? inc[inc.Size() - 1].CStr() : "");
	}
	{ // une vraie matiere par-dessus une autre : elle se pose, se raccorde, se retire ; ses voisins gardent la leur
		NkTexDocument d;
		NkString r;
		d.Execute("modele pierre", r);
		const NkString t0 = Text(d);
		NkTexMaps a, b;
		d.Compute(128, a, &r);
		Verified(d.Execute("couche lierre matiere=feuillage motif=taches quantite=0.5", r), "couche de matiere",
				 r.CStr());
		d.Compute(128, b, &r);
		uint32 alike = 0, greens = 0;
		for (usize i = 0; i < a.color.px.Size(); i += 3) {
			const bool p = a.color.px[i] == b.color.px[i] && a.color.px[i + 1] == b.color.px[i + 1];
			alike += p ? 1u : 0u;
			greens += !p && b.color.px[i + 1] > b.color.px[i] ? 1u : 0u;
		}
		char n[120];
		NkSnprintf(n, sizeof(n), "pareils %u, verts %u sur 16384, raccord %.2f", alike, greens,
				   (double)NkTexSeam(b.color));
		Verified(alike > 16384u * 35 / 100 && alike < 16384u * 60 / 100 && greens > 16384u * 30 / 100 &&
					 NkTexSeam(b.color) < 2.f,
				 "la moitie est de pierre, l'autre de feuilles", n);
		// la palette vise la matiere, sous la couche
		d.Execute("palette #202020 #404040 #606060", r);
		Verified(Contains(r, "couleur_pierre"), "palette sous une couche : la pierre, pas le lierre", r.CStr());
		d.Undo();
		d.Execute("retirer lierre", r);
		Verified(Text(d) == t0, "retirer la couche de matiere rend la pierre", r.CStr());
		Verified(!d.Execute("couche x matiere=licorne", r) && Contains(r, "pas de modele"),
				 "matiere inconnue : refus motive", r.CStr());
	}
	{ // veines et craquelures : la part demandee, en traits fins
		for (const char *m : {"veines", "craquelures"}) {
			NkTexDocument d;
			NkString r;
			d.ExecuteText("modele uni\npalette #ffffff #ffffff", r);
			Verified(
				d.Execute(
					(NkString("couche v motif=") + NkString(m) + NkString(" couleur=#000000 quantite=0.1")).CStr(), r),
				m, r.CStr());
			NkTexMaps c;
			d.Compute(256, c, &r);
			uint32 blacks = 0, bords = 0;
			for (int32 i = 0; i < 65536; ++i) {
				const bool n = c.color.px[(usize)i * 3] < 0.5f;
				blacks += n ? 1u : 0u;
				bords += n != (c.color.px[(usize)((i & ~255) | ((i + 1) & 255)) * 3] < 0.5f) ? 1u : 0u;
			}
			char n[80];
			NkSnprintf(n, sizeof(n), "noirs %u, passages %u", blacks, bords);
			Verified(blacks > 65536u * 6 / 100 && blacks < 65536u * 14 / 100 && bords * 5u > blacks, m,
					 n); // moins de dix pixels de large en moyenne
		}
	}
	Value3();
	{ // L'IMPOSSIBLE et la QUESTION se disent ; une excuse ne passe pas devant ce que nos mots savent faire
		NkTexDocument d;
		NkString r;
		NkTexAISession s;
		s.Begin(d, "une texture qui sent la vanille");
		NkTexAIState e = s.Receive("dire Je ne peux pas.");
		Verified(e == NkTexAIState::NK_TexAIState_Failure && s.Impossible() && Contains(s.Message(), "odeur") &&
					 Contains(s.Message(), "Rien n'a changé"),
				 "une odeur : dite impossible", s.Message().CStr());
		s.Begin(d, "fais-le tourner sur lui-même");
		e = s.Receive("dire Une texture ne tourne pas toute seule.");
		Verified(e == NkTexAIState::NK_TexAIState_Failure && s.Impossible() && Contains(s.Message(), "ne tourne pas"),
				 "l'IA dit l'impossible", s.Message().CStr());
		s.Begin(d, "quelque chose de joli");
		e = s.Receive("demander Plutôt du bois ou de la pierre ?");
		Verified(e == NkTexAIState::NK_TexAIState_Failure && s.AsksQuestion() &&
					 Contains(s.Message(), "bois ou de la pierre"),
				 "l'IA pose une question", s.Message().CStr());
		s.Begin(d, "un bois sombre");
		e = s.Receive("dire Je ne sais pas faire du bois.");
		Verified(e == NkTexAIState::NK_TexAIState_Finished && !s.Impossible() && s.Commands().Size() == 2 &&
					 Contains(s.Message(), "assombrie"),
				 "une excuse ne remplace pas ce que nos mots savent faire", s.Message().CStr());
		s.Begin(d, "un truc zarbi");
		s.Receive("");
		e = s.Receive("");
		Verified(e == NkTexAIState::NK_TexAIState_Failure && Contains(s.Message(), "Rien n'a changé") &&
					 Contains(s.Message(), "un truc zarbi"),
				 "rien compris : c'est dit", s.Message().CStr());
		s.Begin(d, "un cuir rouge façon girafe");
		s.Receive("");
		Verified(Contains(s.Message(), "Pas compris : ") && Contains(s.Message(), "girafe"),
				 "un mot non compris est cite", s.Message().CStr());
	}
	{ // UNE TUILE REPETEE NE MONTRE PAS SES NUAGES : les grandes plages (un huitieme de tuile) restent egales
		auto Ranges = [](const char *commandes) {
			NkTexDocument d;
			NkString r;
			for (const char *p = commandes; *p;) {
				NkString l;
				for (; *p && *p != '\n'; ++p)
					l.Append(*p);
				p += *p ? 1 : 0;
				d.Execute(l.CStr(), r);
			}
			NkTexMaps c;
			d.Compute(256, c, &r);
			float32 moy = 0.f, q = 0.f, block[64] = {};
			for (int32 i = 0; i < 65536 && c.color.px.Size() >= 65536u * 3u; ++i) {
				const float32 *x = &c.color.px[(usize)i * 3];
				block[((i >> 13) << 3) | ((i & 255) >> 5)] +=
					(0.2126f * x[0] + 0.7152f * x[1] + 0.0722f * x[2]) / 1024.f;
			}
			for (float32 b : block)
				moy += b / 64.f;
			for (float32 b : block)
				q += (b - moy) * (b - moy) / 64.f;
			return moy > 1e-5f ? math::NkSqrt(q) / moy : 1.f;
		};
		const char *const kBefore[2] = {"modele velours\nregler ecrase echelle_x=5 echelle_y=5 octaves=5\nregler pli "
										"echelle_x=4 echelle_y=4\nregler moire force=0.07",
										"modele cuir\nregler plis echelle_x=5 echelle_y=3 octaves=5\nregler patine "
										"echelle_x=5 echelle_y=6 octaves=5"};
		const char *const kKey[2] = {"velours", "cuir"};
		for (int32 i = 0; i < 2; ++i) {
			const float32 neuf = Ranges((NkString("modele ") + NkString(kKey[i])).CStr()), vieux = Ranges(kBefore[i]);
			char n[120];
			NkSnprintf(n, sizeof(n), "%s : plages %.4f, avant %.4f", kKey[i], (double)neuf, (double)vieux);
			NkPrintfOutput("  %s\n", n);
			Verified(neuf <= 0.6f * vieux, "la repetition se voit moins qu'avant", n);
		}
	}
	{ // APRES L'EXAMEN DU 16/12 : cinq facons de mal entendre une demande
		auto Rest = [](const char *model, const char *before, const char *request, const char *reponse,
					   NkString &message) {
			NkTexDocument d;
			NkString r, o;
			if (model[0])
				d.Execute((NkString("modele ") + NkString(model)).CStr(), r);
			if (before[0])
				d.Execute(before, r);
			NkTexAISession s;
			s.Begin(d, request);
			if (s.Receive(reponse) == NkTexAIState::NK_TexAIState_Still)
				s.Receive("rien");
			for (usize i = 0; i < s.Commands().Size(); ++i)
				o = o + s.Commands()[i] + NkString("\n");
			message = s.Message();
			return o;
		};
		const char *const kWear = "couche usure motif=aretes couleur=#9a8c78 quantite=0.2 rugosite=0.8";
		NkString m;
		NkString o = Rest("bois", kWear, "dégage-moi cette usure", "couche usure motif=aretes couleur=#9a8c78", m);
		Verified(Contains(o, "retirer usure") && !Contains(o, "couche usure"),
				 "ce qu'on enleve n'est pas remis par la reponse", o.CStr());
		o = Rest("pierre", "", "sans rouille ni tache", "", m);
		Verified(!Contains(o, "couche "), "« sans tache » n'en pose pas", o.CStr());
		o = Rest("metal", "", "il est trop propre", "", m);
		Verified(Contains(o, "couche salete"), "« trop propre » veut des salissures", o.CStr());
		o = Rest("bois", kWear, "rends-le comme neuf", "", m);
		Verified(Contains(o, "retirer usure") && !Contains(o, "couche"), "« comme neuf » retire l'usure", o.CStr());
		o = Rest("carrelage", "", "les carreaux, je les voudrais rouges", "", m);
		Verified(Contains(o, "palette ") && !Contains(o, "couche "), "un verbe n'est pas une couche", o.CStr());
		o = Rest("bois", "", "passe une couche de vernis", "couche vernis matiere=peinture motif=taches", m);
		Verified(Contains(o, "variante brillant=0.3") && !Contains(o, "couche "),
				 "un vernis est un eclat, pas une peinture", o.CStr());
		o = Rest("bois", "", "mets du vernis par dessus", "", m);
		Verified(Contains(o, "variante brillant=0.3") && !Contains(o, "couche "),
				 "un vernis sans modele : le meme eclat", o.CStr());
		o = Rest("pierre", "", "ajoute de la mousse dans les joints et rends la plus sombre", "", m);
		Verified(Contains(o, "couche mousse") && Contains(o, "variante lumiere=0.5"),
				 "deux demandes dans une phrase : les deux", o.CStr());
		o = Rest("", "", "un velours bleu pour un canapé de star", "modele velours\nvariante teinte=90", m);
		Verified(Contains(o, "palette ") && !Contains(o, "teinte="), "une couleur dite ne se retourne pas", o.CStr());
		o = Rest("", "", "un ciel étoilé", "", m);
		Verified(Contains(o, "modele ciel_etoile") && !Contains(m, "Pas compris"),
				 "deux mots font une matiere : ciel étoilé", o.CStr());
		o = Rest("", "", "un velours bleu ciel", "", m);
		Verified(Contains(o, "modele velours"), "« bleu ciel » reste une couleur", o.CStr());
		o = Rest("", "", "une carapace de tortue",
				 "modele uni\ncouche tortue motif=cellules couleur=#336644 quantite=0.4", m);
		Verified(Contains(o, "palette ") && !Contains(o, "couche tortue") && Contains(m, "pas de modèle"),
				 "la couleur d'un sujet inconnu est celle de la matiere, et le message le dit", (o + m).CStr());
		// le deuxieme tour : cinq formes de phrases lues dans le jeu 3, sur d'autres matieres
		o = Rest("", "", "des dalles de liège", "", m);
		Verified(Contains(o, "modele liege") && Contains(o, "motif=quadrillage"),
				 "« des dalles de X » : X et les joints du dallage", o.CStr());
		o = Rest("", "", "un lin blanc comme neige", "", m);
		Verified(Contains(o, "modele lin") && Contains(o, "palette ") && !Contains(o, "couche "),
				 "« blanc comme neige » est une couleur", o.CStr());
		o = Rest("", "", "un cuir chaud", "", m);
		Verified(Contains(o, "modele cuir") && Contains(o, "chaleur="), "« chaud » n'est pas une faute pour « chaux »",
				 o.CStr());
		o = Rest("", "", "du goudron avec des galets", "", m);
		Verified(Contains(o, "modele goudron"), "a points egaux, la premiere matiere nommee", o.CStr());
		o = Rest("metal", "", "je le veux entièrement rouillé", "", m);
		Verified(Contains(o, "couche rouille") && !Contains(o, "quantite=0.25"),
				 "« entierement rouille » : bien plus de rouille", o.CStr());
		o = Rest("bois", "variante lumiere=0.4", "retire ce que tu as fait", "", m);
		Verified(o == NkString("annuler\n"), "« retire ce que tu as fait » : annuler", o.CStr());
		o = Rest("", "", "du marbre pour le hall de mon immeuble", "modele marbre\npalette #aa8833 #ddbb66 #ffee99", m);
		Verified(!Contains(o, "palette "), "« pour ... » dit l'usage : aucune couleur n'est demandee", o.CStr());
		o = Rest("", "", "un velours verdâtre", "", m);
		Verified(Contains(o, "palette "), "« verdâtre » est un vert", o.CStr());
		o = Rest("bois", "", "une animation où le bois défile", "", m);
		Verified(Contains(m, "ne peut pas bouger"), "un mouvement est impossible, et c'est dit", m.CStr());
	}
	{ // LE CAS DU TISSU BORDEAUX : le modele regle une couleur a cote, la demande est faite quand meme
		NkTexDocument d;
		NkString r;
		d.Execute("modele lin", r);
		NkTexAISession s;
		s.Begin(d, "Teins ce tissu en rouge bordeaux.");
		const NkTexAIState e =
			s.Receive("regler fils couleur=#8d7f68\ncouche lin motif=tissage couleur=#964b00 quantite=0.8");
		s.Apply(d, r);
		Verified(e == NkTexAIState::NK_TexAIState_Finished && Contains(Text(d), "#5c1a24") &&
					 !Contains(Text(d), "lin_motif"),
				 "tissu bordeaux : fait par nos mots", r.CStr());
	}
	{ // les quatre garde-fous du relais
		NkTexDocument d;
		NkString r;
		d.Execute("modele metal", r);
		NkTexAISession s;
		s.Begin(d, "rends le métal plus brillant");
		s.Receive("regler couleur_metal brillant=0.7");
		Verified(s.Commands().Size() == 1 && s.Commands()[0] == NkString("variante brillant=0.7"),
				 "« regler noeud brillant » devient une variante", s.Commands().Size() ? s.Commands()[0].CStr() : "");
		s.Begin(d, "peins-le en rouge");
		s.Receive("palette #3f4a38 #7d8c6c #b4c0a0");
		Verified(s.Commands().Size() == 1 && Contains(s.Commands()[0], "#b02a22"),
				 "la couleur nommee, pas celle d'un exemple", s.Commands().Size() ? s.Commands()[0].CStr() : "");
		s.Begin(d, "plus sombre");
		s.Receive("variante lumiere=1.8 relief=2");
		Verified(s.Commands().Size() == 1 && Contains(s.Commands()[0], "lumiere=0.5"),
				 "une variante a contresens est redressee", s.Commands().Size() ? s.Commands()[0].CStr() : "");
		NkTexDocument b2;
		b2.Execute("modele bois", r);
		s.Begin(b2, "les planches sont trop larges");
		s.Receive("regler avec_joint taille=0.5\nregler rugosite taille=0.5\nregler relief taille=0.5");
		Verified(s.Commands().Size() == 1 && s.Commands()[0] == NkString("variante taille=0.5"),
				 "un reglage dit trois fois n'est fait qu'une");
		NkTexDocument neuf;
		s.Begin(neuf, "un sol en marbre blanc avec des veines grises");
		s.Receive("modele marbre\npalette #f2f2f0 #c4c4c3 #808080\ncouche sol motif=veines couleur=#808080 "
				  "quantite=0.8\nvariante relief=4");
		Verified(s.Commands().Size() == 2, "tous les mots sont connus : ni couche ni reglage de trop",
				 s.Message().CStr());
		s.Begin(d, "mets de la rouille");
		NkString t("couche rouille motif=taches couleur=#8a4520 quantite=0.3\n");
		for (int32 i = 0; i < 12; ++i) {
			char b[96];
			NkSnprintf(b, sizeof(b), "couche rouille%d motif=taches couleur=#8a4520 quantite=0.3\n", i);
			t.Append(b);
		}
		s.Receive(t.CStr());
		Verified(s.Commands().Size() <= 3, "un modele qui enfile les couches : trois au plus");
	}
	if (cas)
		*cas = sCase;
	return sRed;
}

static void Value3() {
	NkTexDocument d;
	NkString r;
	d.ExecuteText("ajouter uniforme u couleur=#808080\nrelier u -> sortie.couleur\nvariante chaleur=1", r);
	NkTexMaps c;
	d.Compute(16, c, &r);
	// #808080 = 0.215861 ; l = 0.2126 x 1.45 + 0.7152 + 0.0722 x 0.55 = 1.06318 ; r = 0.215861 x 1.45 / l = 0.294399, b
	// = 0.111669
	const float32 *p = c.color.px.Data();
	char n[120];
	NkSnprintf(n, sizeof(n), "%.4f %.4f %.4f", (double)p[0], (double)p[1], (double)p[2]);
	Verified(p[0] > 0.2912f && p[0] < 0.2976f && p[2] > 0.1090f && p[2] < 0.1143f, "variante chaleur=1 sur un gris", n);
}
