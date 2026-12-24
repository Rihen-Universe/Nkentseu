// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen
// -----------------------------------------------------------------------------
// @File    Applications/NkTexGrapheBanc/src/ia_cas.cpp
// @License Proprietary - All Rights Reserved (see LICENSE)
// -----------------------------------------------------------------------------
// CE QUE L'IA FAIT AU DOCUMENT, SANS IA : des reponses ecrites a la main, telles qu'un petit
// modele les rend (puces, phrases, fautes), jouees par la vraie session. Plus la couche, les
// couleurs par leur nom et le retrait qui recoud, dont l'IA se sert.

#include "ia.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkSortie.h"
#include "NKMath/NkFunctions.h"
#include "NKTexture/NkTexIA.h"

using namespace nkentseu;
using namespace nkentseu::textures;

namespace {
	uint32 sCas = 0, sRouges = 0;

	void Verifie(bool ok, const char *nom, const char *detail = "") {
		++sCas;
		sRouges += ok ? 0u : 1u;
		if (ok)
			return;
		const char *const t[] = {"ROUGE ", nom, " : ", detail, "\n"};
		for (const char *x : t)
			NkFputs(x, NkStdStream::NK_StdStream_Output);
	}
	bool Contient(const NkString &s, const char *m) {
		return s.Find(m, 0) != NkString::npos;
	}
	NkString Texte(const NkTexDocument &d) {
		NkString t;
		d.Ecrire(t, false);
		return t;
	}
	/// Une reponse brute -> les lignes lues, separees par « | ».
	void Lecture(const char *brut, const char *attendu) {
		NkTexDocument d;
		NkString r, p, o;
		d.ExecuterTexte("ajouter bruit veines\najouter rampe teinte_bois", r);
		NkVector<NkString> l;
		NkTexIALire(d, brut, l, p);
		for (usize i = 0; i < l.Size(); ++i) {
			o.Append(i ? "|" : "");
			o.Append(l[i]);
		}
		NkString det("lu « ");
		det.Append(o);
		det.Append(" », attendu « ");
		det.Append(attendu);
		det.Append(" »");
		Verifie(o == NkString(attendu), "lecture d'une reponse", det.CStr());
	}
} // namespace

/// « variante chaleur=1 » sur un gris : r x 1.45, b x 0.55, puis la luminance d'avant.
static void Valeur3();
unsigned BancIASansModele(unsigned *cas) {
	char b[600];

	// ── LES COULEURS PAR LEUR NOM ────────────────────────────────────────────
	{
		float32 a[3], c[3];
		Verifie(NkTexLireCouleur("Bleu_Nuit", a) && NkTexLireCouleur("#151f3d", c) && a[2] == c[2] && a[0] == c[0], "une couleur par son nom");
		Verifie(!NkTexLireCouleur("chouette", a), "un mot qui n'est pas une couleur");
		NkTexDocument d;
		NkString r;
		Verifie(d.Executer("ajouter rampe t arrets=\"0 brun_fonce; 1 creme\"", r) && Contient(Texte(d), "0 #3b2517; 1 #e9dfc6"), "une rampe en noms", Texte(d).CStr());
	}

	// ── LA COUCHE : la quantite dite est la quantite couverte, et « retirer » rend le document ──
	static const char *const kMotifs[] = {"taches", "rayures", "coulures", "creux", "aretes", "grain", "points"};
	for (const char *m : kMotifs)
		for (float32 q : {0.15f, 0.4f}) {
			NkTexDocument d;
			NkString r, cmd;
			d.Executer("modele pierre", r);
			NkSnprintf(b, sizeof(b), "couche essai motif=%s couleur=rouille quantite=%.2f rugosite=0.9 relief=0.2", m, (double)q);
			const bool ok = d.Executer(b, r);
			NkTexCartes c;
			d.Calculer(512, c, &r, true);
			const NkTexImage *im = d.calcul.ImageDe(d.Trouve("essai_masque"));
			uint32 n = 0;
			for (usize i = 0; im && i < im->px.Size(); ++i)
				n += im->px[i] > 0.5f ? 1u : 0u;
			const float32 part = im ? (float32)n / (float32)im->px.Size() : -1.f;
			// 3 points : le seuil est mesure a 256, l'image est a 512
			char det[400];
			NkSnprintf(det, sizeof(det), "%s : couvert %.3f pour %.2f ; raccord %.2f ; %s", m, (double)part, (double)q, (double)NkTexRaccord(c.couleur), r.CStr());
			Verifie(ok && part > q - 0.03f && part < q + 0.03f, "la quantite d'une couche est mesuree", det);
			Verifie(NkTexRaccord(c.couleur) < 2.f, "une couche se raccorde", det);
		}
	{
		NkString liste(NkTexCoucheMotifs()), m;
		for (uint32 k = 0; k < NkTexModeleCount(); ++k) {
			for (const char *p = liste.CStr();; ++p) {
				if (*p && *p != '|') {
					m.Append(*p);
					continue;
				}
				NkTexDocument d;
				NkString r, cmd("modele ");
				cmd.Append(NkTexModeleAt(k).cle);
				d.Executer(cmd.CStr(), r);
				const NkString t0 = Texte(d);
				cmd = NkString("couche rouille couleur=#8a4520 rugosite=0.9 relief=-0.2 metal=0.1 motif=");
				cmd.Append(m);
				const bool ok = d.Executer(cmd.CStr(), r);
				const uint32 crans = d.NbAnnuler();
				const bool bouge = !(Texte(d) == t0);
				cmd.Append(" sur ");
				cmd.Append(NkTexModeleAt(k).cle);
				cmd.Append(" : ");
				cmd.Append(r);
				const bool retire = d.Executer("retirer rouille", r);
				cmd.Append(Texte(d));
				Verifie(ok && bouge && crans == 2 && retire && Texte(d) == t0, "couche puis retirer : le document d'avant", cmd.CStr());
				m = NkString();
				if (!*p)
					break;
			}
		}
	}
	{ // les refus d'une couche ne laissent rien
		static const char *const kR[][2] = {{"couche x motif=zebre couleur=rouge", "motif inconnu"}, {"couche x motif=taches", "change au moins une chose"}, {"couche x couleur=chouette", "couleur attend"}, {"couche x couleur=rouge quantite=3", "0.01 a 1"}, {"couche x couleur=rouge force=3", "n'a pas de reglage"}, {"couche x motif=creux couleur=rouge", "rien n'est relie a sortie.hauteur"}};
		for (auto &x : kR) {
			NkTexDocument d;
			NkString r;
			const NkString t0 = Texte(d);
			const bool ok = d.Executer(x[0], r);
			Verifie(!ok && Contient(r, x[1]) && Texte(d) == t0 && d.NbAnnuler() == 0, x[0], r.CStr());
		}
	}

	// ── LE TYPE A LA PLACE DU NOM ; LA COULEUR D'UNE RAMPE ───────────────────
	{
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("ajouter bruit veines\najouter rampe teinte_bois arrets=\"0 #404040; 1 #c0c0c0\"", r);
		Verifie(d.Executer("regler rampe lissage=lisse", r) && Contient(Texte(d), "lissage=lisse"), "le seul noeud de ce type", r.CStr());
		Verifie(d.Executer("regler teinte_bois couleur=#ff0000", r), "la couleur d'une rampe", r.CStr());
		const graph::NkGraphValue *v = d.Graphe().FindProp(d.Trouve("teinte_bois"), "arrets");
		NkVector<NkTexArret> a;
		NkTexLireRampe(v->text.CStr(), a);
		Verifie(a.Size() == 2 && a[0].c[0] > 10.f * a[0].c[1] && a[1].c[0] > 5.f * a[0].c[0], "la rampe garde ses clairs et ses sombres", v->text.CStr());
		d.Executer("ajouter bruit cernes", r);
		Verifie(!d.Executer("regler bruit octaves=2", r) && Contient(r, "veines, cernes"), "deux noeuds de ce type : en nommer un", r.CStr());
	}

	// ── RETIRER RECOUD ; « net » ne recoud pas ───────────────────────────────
	{
		const char *P = "ajouter bruit b\najouter niveaux n\najouter rampe r\nrelier b -> n\nrelier n -> r\nrelier r -> sortie.couleur";
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte(P, r);
		d.Executer("retirer n", r);
		Verifie(Contient(Texte(d), "relier b.valeur -> r.entree") && Contient(r, "b relie a r.entree"), "retirer recoud", r.CStr());
		NkTexDocument e;
		e.ExecuterTexte(P, r);
		e.Executer("retirer n net=oui", r);
		Verifie(!Contient(Texte(e), "-> r.entree"), "retirer net ne recoud pas", Texte(e).CStr());
	}

	// ── VARIANTE : rugosite et relief ────────────────────────────────────────
	{
		NkTexDocument d;
		NkString r;
		NkTexCartes c;
		d.ExecuterTexte("regler sortie rugosite=0.4\nvariante rugosite=0.25 relief=2", r);
		d.Calculer(16, c);
		Verifie(c.orm.px[1] > 0.6499f && c.orm.px[1] < 0.6501f && Contient(Texte(d), "relief=4"), "variante sur une rugosite posee", Texte(d).CStr());
		NkTexDocument e;
		e.ExecuterTexte("ajouter valeur v valeur=0.5\nrelier v -> sortie.rugosite\nvariante rugosite=0.3\nvariante rugosite=-0.4", r);
		e.Calculer(16, c);
		Verifie(c.orm.px[1] > 0.3999f && c.orm.px[1] < 0.4001f && e.Graphe().NodeCount() == 3, "deux variantes, un seul noeud", Texte(e).CStr());
	}

	{
		NkTexDocument d;
		NkString r;
		NkTexCartes c;
		d.ExecuterTexte("regler sortie rugosite=0.4\nvariante mat=0.3\nvariante brillant=0.5", r);
		d.Calculer(16, c);
		Verifie(c.orm.px[1] > 0.1999f && c.orm.px[1] < 0.2001f, "mat puis brillant", Texte(d).CStr());
	}
	{ // taille et nombre, pour toute la matiere ou pour un noeud
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("ajouter briques a colonnes=4 rangees=8\najouter tissage t fils_x=64 fils_y=32\najouter rampe c arrets=\"0 #404040; 1 #808080\"", r);
		Verifie(d.Executer("variante nombre=2", r) && Contient(Texte(d), "colonnes=8 rangees=16") && Contient(Texte(d), "fils_x=128 fils_y=64"), "variante nombre", Texte(d).CStr());
		Verifie(d.Executer("variante taille=2", r) && Contient(Texte(d), "colonnes=4 rangees=8") && Contient(Texte(d), "fils_x=64 fils_y=32"), "variante taille", Texte(d).CStr());
		Verifie(d.Executer("regler t taille=2 irregulier=0.2", r) && Contient(Texte(d), "fils_x=32 fils_y=16 irregulier=0.2") && Contient(Texte(d), "colonnes=4"), "regler un noeud, en taille", Texte(d).CStr());
		Verifie(d.Executer("regler c lumiere=0", r) && Contient(Texte(d), "0 #000000; 1 #000000"), "regler une rampe, en lumiere", Texte(d).CStr());
	}
	{ // redire une couche la refait ; fausse, l'ancienne reste
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("modele pierre\ncouche rouille couleur=rouille quantite=0.2", r);
		const uint32 n = d.Graphe().NodeCount();
		const NkString t0 = Texte(d);
		Verifie(d.Executer("couche rouille couleur=rouille quantite=0.6", r) && d.Graphe().NodeCount() == n && Contient(r, "refaite"), "une couche redite est refaite", r.CStr());
		d.Annuler();
		Verifie(!d.Executer("couche rouille couleur=rouille motif=zebre", r) && Texte(d) == t0, "une couche fausse laisse l'ancienne", r.CStr());
		Verifie(d.Executer("couche voile couleur=blanc quantite=1", r) && (d.Executer("erreurs", r), r == NkString("aucune erreur")), "une couche pleine n'a pas de noeud inutile", r.CStr());
	}

	// ── « ERREURS » ──────────────────────────────────────────────────────────
	for (uint32 i = 0; i < NkTexModeleCount(); ++i) {
		NkTexDocument d;
		NkString r, cmd("modele ");
		cmd.Append(NkTexModeleAt(i).cle);
		d.Executer(cmd.CStr(), r);
		d.Executer("erreurs", r);
		cmd.Append(" : ");
		cmd.Append(r);
		Verifie(r == NkString("aucune erreur"), "un modele de la bibliotheque n'a pas de defaut", cmd.CStr());
	}
	{
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("modele bois\ndelier sortie.couleur", r);
		d.Executer("erreurs", r);
		Verifie(Contient(r, "la matiere est grise") && Contient(r, "relier avec_joint -> sortie.couleur"), "erreurs : le fil manquant est nomme", r.CStr());
	}

	{
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("modele lin\ndelier sortie.hauteur", r);
		d.Executer("erreurs", r);
		Verifie(Contient(r, "relier fils.hauteur -> sortie.hauteur"), "erreurs : le relief perdu", r.CStr());
		d.ExecuterTexte("nouveau\najouter bruit b\najouter melange m\nregler m masque=b fond=0.2", r);
		Verifie(Contient(Texte(d), "relier b.valeur -> m.masque") && Contient(Texte(d), "fond=0.2"), "regler une entree par un noeud : un fil", Texte(d).CStr());
	}

	// ── LE MODELE LE PLUS PROCHE D'UNE PHRASE ────────────────────────────────
	{
		static const char *const kP[][2] = {{"Des planches de chêne", "bois"}, {"un parquet", "bois"}, {"Du tissu pour un rideau", "lin"}, {"une roche", "pierre"}, {"des carreaux blancs", "carrelage"}, {"de la lave en fusion", ""}};
		for (auto &x : kP) {
			const NkTexModele *m = NkTexModeleProche(x[0]);
			Verifie(NkString(m ? m->cle : "") == NkString(x[1]), x[0], m ? m->cle : "aucun");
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
			{"", "une pierre avec de la mousse jaune", "couche mousse motif=creux couleur=#dcb83c quantite=0.35 rugosite=0.95 relief=0.2"},
			{"", "un mur avec des joints sombres", "regler sortie couleur=#2b2825"},
			{"", "moins de lames", "variante nombre=0.5"},
			{"modele carrelage", "des taches de rouille", "couche rouille motif=taches couleur=#8a4520 quantite=0.25 rugosite=0.9"},
			{"modele carrelage", "un peu sale", "couche salete motif=taches couleur=#6f6650 quantite=0.21 rugosite=0.95 opacite=0.5"},
			{"", "bonjour", ""},
			{"modele carrelage", "retire les joints", "regler carreaux joint=0"},
			{"modele pierre\ncouche lichen motif=taches couleur=#b9a53a", "enlève le lichen", "retirer lichen"},
			{"modele lin\ndelier sortie.hauteur", "le relief a disparu", "relier fils.hauteur -> sortie.hauteur"},
		};
		for (auto &x : kC) {
			NkTexDocument d;
			NkString r, t;
			d.ExecuterTexte(x[0], r);
			NkVector<NkString> l;
			NkTexIAConseils(d, x[1], l);
			for (usize i = 0; i < l.Size(); ++i) {
				t.Append(i ? "|" : "");
				t.Append(l[i]);
			}
			Verifie(t == NkString(x[2]), x[1], t.CStr());
		}
		// chaque proposition se joue : une commande refusee serait une mauvaise lecon
		NkTexDocument d;
		NkString r;
		d.Executer("modele bois", r);
		NkVector<NkString> l;
		NkTexIAConseils(d, "sombre, huile, mat, vif, terne, grossier, relief, use, sale, rouille, mousse, lichen, neige, rayures, coulures, briques, bleu", l);
		for (usize i = 0; i < l.Size(); ++i)
			Verifie(d.Executer(l[i].CStr(), r), l[i].CStr(), r.CStr());
		char b[40];
		NkSnprintf(b, sizeof(b), "%u lignes", (uint32)l.Size());
		Verifie(l.Size() == 16, "chaque mot a sa commande (vif et terne : la meme cle, une seule ligne)", b);
	}

	// ── LIRE CE QU'UN PETIT MODELE ECRIT ─────────────────────────────────────
	Lecture("variante lumiere=0.5", "variante lumiere=0.5");
	Lecture("Voici les commandes :\n\n```\n1. variante lumiere=0.5\n2) palette #102030, #405060\n```\nJ'espère que cela vous aide !", "variante lumiere=0.5|palette #102030, #405060");
	Lecture("- **variante** lumiere=0.5\n* `relier veines -> teinte_bois.entree`", "variante lumiere=0.5|relier veines -> teinte_bois.entree");
	Lecture("variante: lumiere=0.5 (plus sombre)\nvariante rugosite=-0.2 # huilé", "variante lumiere=0.5|variante rugosite=-0.2");
	Lecture("veines -> teinte_bois.entree\nveines octaves=3\ncellules pierres echelle_x=4\nlumiere=0.5", "relier veines -> teinte_bois.entree|regler veines octaves=3|ajouter cellules pierres echelle_x=4 lumiere=0.5");
	Lecture("couche mousse\n  motif=creux\n  couleur=#4f6630", "couche mousse motif=creux couleur=#4f6630");
	Lecture("variante lumiere=0.5; retirer veines", "variante lumiere=0.5|retirer veines");
	Lecture("regler teinte_bois arrets=\"0 #111111; 1 #ffffff\".", "regler teinte_bois arrets=\"0 #111111; 1 #ffffff\"");
	Lecture("Ajouter de la mousse dans les creux du mur", "");
	Lecture("", "");
	Lecture("retirer veines\nretirer veines\nretirer veines", "retirer veines");

	// ── LA SESSION ───────────────────────────────────────────────────────────
	{ // « couche » sur un noeud du graphe : un reglage de ce noeud, ce que la couche ne connait pas s'oublie
		NkTexDocument d;
		NkString r;
		d.Executer("modele bois", r);
		NkTexIASession s;
		s.Commencer(d, "deux fois plus de lames");
		Verifie(Contient(s.Messages()[s.Messages().Size() - 1].texte, "variante nombre=2\n"), "la proposition est dans la demande");
		s.Recevoir("couche lames motif=briques colonnes=10 rangees=1 couleur=#ffffff");
		s.Poser(d, r);
		NkTexDocument d2;
		NkString r2;
		d2.Executer("modele bois", r2);
		NkTexIASession s2;
		s2.Commencer(d2, "rends le bois plus clair et mets deux fois plus de lames");
		s2.Recevoir("variante lumiere=1.5\ncouche bois motif=taches couleur=#f5f5dc quantite=0.8\najouter lames type=briques colonnes=10 rangees=1");
		s2.Poser(d2, r2);
		Verifie(Contient(r2, "regler lames colonnes=10 rangees=1 :") && !Contient(r2, "couche bois") && s2.Reponses() == 1, "« ajouter lames type=briques » regle le noeud lames, et le bois ne se recouvre pas", r2.CStr());
		Verifie(Contient(r, "regler lames colonnes=10 rangees=1 :") && !Contient(Texte(d), "lames_motif"), "une couche sur un noeud devient un reglage", r.CStr());
	}
	{ // le geste de trop : la proposition est jouee, le reste est ecarte, et un modele de confiance garde tout
		for (int32 sur = 0; sur < 2; ++sur) {
			NkTexDocument d;
			NkString r;
			d.Executer("modele carrelage", r);
			NkTexIASession s;
			s.prudent = sur == 0;
			s.Commencer(d, "Ajoute des taches de rouille sur le carrelage.");
			const NkTexIAEtat e = s.Recevoir("couche rouille motif=taches couleur=#8a4520 quantite=0.25 rugosite=0.9\nregler avec_joint mode=ajouter");
			s.Poser(d, r);
			Verifie(e == NkTexIAEtat::NK_FINI && Contient(r, "couche rouille posee") && Contient(r, "regler avec_joint") == (sur == 1), sur ? "modele de confiance : tout passe" : "le geste de trop est ecarte", r.CStr());
		}
		NkTexDocument d;
		NkString r;
		d.ExecuterTexte("modele bois\ndelier sortie.couleur", r);
		NkTexIASession s;
		s.Commencer(d, "La matière est devenue toute grise, corrige-la.");
		const NkTexIAEtat e = s.Recevoir("relier avec_joint -> sortie.couleur\nregler sortie couleur=#808080 rugosite=0.95");
		s.Poser(d, r);
		Verifie(e == NkTexIAEtat::NK_FINI && Contient(Texte(d), "relier avec_joint.sortie -> sortie.couleur"), "reparer, sans le geste de trop", r.CStr());
		s.Commencer(d, "rends-la mate");
		Verifie(s.Recevoir("regler avec_joint opacite=0.9") == NkTexIAEtat::NK_FINI && s.Commandes().Size() == 1 && s.Commandes()[0] == NkString("variante mat=0.3") && Contient(s.Message(), "plus mate"), "rien d'utile : la proposition est jouee, et dite", s.Message().CStr());
	}
	{ // personne n'a nomme de couleur : la palette inventee s'ecarte, la couche proposee garde la sienne
		NkTexDocument d;
		NkString r;
		NkTexIASession s;
		s.Commencer(d, "un bois sombre, un peu usé");
		s.Recevoir("modele bois\npalette #2f4f4f #3a3a3a\nvariante lumiere=0.5\ncouche usure motif=aretes couleur=#964b00 quantite=0.1");
		s.Poser(d, r);
		Verifie(!Contient(r, "palette") && Contient(r, "couche usure motif=aretes couleur=#9a8c78 quantite=0.1 :") && Contient(s.Prose(), "#2f4f4f"), "aucune couleur nommee : la matiere garde les siennes", r.CStr());
	}
	{ // dans une creation, une couche du nom de la matiere posee la cacherait : ecartee
		NkTexDocument d;
		NkString r;
		NkTexIASession s;
		s.Commencer(d, "du tissu de lin avec de la poussière");
		s.Recevoir("modele lin\ncouche tissu motif=tissage couleur=#0d152c quantite=0.8\ncouche poussiere motif=taches couleur=#8c8064 quantite=0.2");
		s.Poser(d, r);
		Verifie(!Contient(r, "couche tissu") && Contient(r, "couche poussiere"), "la matiere ne se recouvre pas elle-meme", r.CStr());
	}
	{ // une faute revient au modele, sa correction passe, et le tout fait UN cran
		NkTexDocument d;
		NkString r;
		d.Executer("modele pierre", r);
		const NkString t0 = Texte(d);
		const uint32 crans = d.NbAnnuler();
		NkTexIASession s;
		s.Commencer(d, "plus sombre, avec de la mousse");
		Verifie(s.Mode() == NkTexIAMode::NK_MODIFIER && Contient(s.Messages()[s.Messages().Size() - 1].texte, "autres nœuds (« noeuds » les nomme)"), "le graphe est dans la demande, compte");
		s.prudent = false;
		s.Commencer(d, "plus sombre, avec de la mousse");
		Verifie(Contient(s.Messages()[s.Messages().Size() - 1].texte, "pierres (cellules)"), "un modele de confiance recoit les noms");
		NkString nomme; // la suite aussi sans garde-fou : prudente, la session jouerait elle-meme la mousse (cas plus bas)
		NkTexIADecrire(d, nomme, "des pierres plus grosses");
		Verifie(Contient(nomme, "pierres : cellules echelle_x=") && Contient(nomme, "detail (bruit)"), "un noeud nomme garde ses reglages", nomme.CStr());
		const NkTexIAEtat e1 = s.Recevoir("variante lumiere=0.5\ncouche mousse motif=creu couleur=mousse");
		const NkString &retour = s.Messages()[s.Messages().Size() - 1].texte;
		Verifie(e1 == NkTexIAEtat::NK_ENCORE && Contient(retour, "motif inconnu « creu »") && Contient(retour, "creux"), "le refus revient au modele", retour.CStr());
		Verifie(Texte(d) == t0, "le document ne bouge pas avant « Poser »");
		const NkTexIAEtat e2 = s.Recevoir("couche mousse motif=creux couleur=mousse");
		const bool pose = s.Poser(d, r);
		Verifie(e2 == NkTexIAEtat::NK_FINI && s.Defauts().Empty() && pose && d.NbAnnuler() == crans + 1 && Contient(Texte(d), "mousse_masque"), "corrige, pose en un cran", r.CStr());
		d.Annuler();
		Verifie(Texte(d) == t0, "annuler rend le document d'avant l'IA");
	}
	{ // un noeud relie a rien, une image qui n'a pas change : dits au modele
		NkTexDocument d;
		NkString r;
		d.Executer("modele pierre", r);
		NkTexIASession s;
		s.Commencer(d, "ajoute du grain");
		s.Recevoir("ajouter bruit grain echelle_x=200 echelle_y=200");
		Verifie(Contient(s.Defauts(), "« grain » n'est relié à rien") && Contient(s.Defauts(), "n'a pas changé"), "ce qui ne se voit pas est dit", s.Defauts().CStr());
	}
	{ // pas d'effacement par surprise ; pas de fichier ; deux reponses au plus
		NkTexDocument d;
		NkString r;
		d.Executer("modele pierre", r);
		const NkString t0 = Texte(d);
		NkTexIASession s;
		s.prudent = false;
		s.Commencer(d, "mets de la mousse");
		const NkTexIAEtat e1 = s.Recevoir("modele bois\nexporter C:/ailleurs");
		Verifie(e1 == NkTexIAEtat::NK_ENCORE && Contient(s.Defauts(), "ce serait tout effacer") && Contient(s.Defauts(), "geste de l'utilisateur"), "ni effacer, ni ecrire un fichier", s.Defauts().CStr());
		const NkTexIAEtat e2 = s.Recevoir("Je ne sais pas.");
		Verifie(e2 == NkTexIAEtat::NK_ECHEC && !s.Poser(d, r) && Texte(d) == t0, "un echec ne touche a rien", r.CStr());
	}
	{ // la seconde reponse ne refait pas, et ne defait pas, ce que la premiere a reussi
		NkTexDocument d;
		NkString r;
		d.Executer("modele pierre", r);
		NkTexIASession s;
		s.Commencer(d, "mets de la neige");
		s.Recevoir("couche neige motif=creux couleur=blanc quantite=0.3\nregler joint entree=creux");
		const uint32 n = (uint32)s.Commandes().Size();
		const NkTexIAEtat e = s.Recevoir("couche neige motif=creux couleur=blanc quantite=0.3\nretirer neige\nannuler");
		s.Poser(d, r);
		Verifie(n == 1 && e == NkTexIAEtat::NK_FINI && s.Commandes().Size() == 1 && Contient(Texte(d), "neige_masque"), "la correction ne defait pas l'acquis", r.CStr());
		NkTexIASession t;
		t.Commencer(d, "plus sombre");
		t.Recevoir("variante lumiere=0.5\nregler joint entree=creux");
		t.Recevoir("Rien.");
		Verifie(t.Defauts().Empty() && t.Commandes().Size() == 1, "« rien » clot la demande", t.Defauts().CStr());
	}
	{ // creer par-dessus un document : l'ancien revient d'un cran
		NkTexDocument d;
		NkString r;
		d.Executer("modele pierre", r);
		const NkString t0 = Texte(d);
		NkTexIASession s;
		s.Commencer(d, "Crée un bois clair");
		Verifie(s.Mode() == NkTexIAMode::NK_CREER && Contient(s.Messages()[s.Messages().Size() - 1].texte, "modele bois"), "creer propose le modele proche");
		s.Recevoir("modele bois\nvariante lumiere=1.5");
		s.Poser(d, r);
		Verifie(Contient(Texte(d), "cernes") && !Contient(Texte(d), "pierres"), "creer remplace", r.CStr());
		d.Annuler();
		Verifie(Texte(d) == t0, "l'ancien document revient d'un cran", Texte(d).CStr());
	}
	{ // « annuler » par l'IA defait le dernier geste de l'utilisateur
		NkTexDocument d;
		NkString r;
		d.Executer("modele lin", r);
		const NkString t0 = Texte(d);
		d.Executer("variante teinte=90", r);
		NkTexIASession s;
		s.Commencer(d, "annule");
		const NkTexIAEtat e = s.Recevoir("annuler");
		s.Poser(d, r);
		Verifie(e == NkTexIAEtat::NK_FINI && Texte(d) == t0, "l'IA annule", r.CStr());
	}

	// ── LES PHRASES D'UN VRAI UTILISATEUR (nkcraft-textures-3, 15/12) ─────────
	{ // fautes, anglais remis en ordre ; un mot juste ne bouge pas
		static const char *const kL[][2] = {{"une moquete violette", "une moquette violette"}, {"du plastic rouge, vernni", "du plastic rouge, verni"}, {"la table est verte", "la table est verte"}, {"un livre ouvert", "un livre ouvert"},
											{"A light green wood with old scratches", "un bois green clair avec vieux rayures"}, {"Make the stone darker and shiny", "fais le pierre fonce et brillant"}, {"un mat et un or", "un mat et un or"}};
		for (auto &x : kL) {
			const NkString l = NkTexIALirePhrase(x[0]);
			Verifie(l == NkString(x[1]), x[0], l.CStr());
		}
		static const char *const kP[][2] = {{"une moquete", "moquette"}, {"Un sol en marbre", "marbre"}, {"une plaque de métal", "metal"}, {"un toit de tuiles", "tuiles"}, {"de la peinture écaillée sur un béton", "beton"}, {"a brick wall of the house", "briques"}};
		for (auto &x : kP) {
			const NkTexModele *m = NkTexModeleProche(NkTexIALirePhrase(x[0]).CStr());
			Verifie(NkString(m ? m->cle : "") == NkString(x[1]), x[0], m ? m->cle : "aucun");
		}
	}
	{ // les conseils d'une CREATION lisent le modele de depart
		static const char *const kC[][3] = {
			{"modele marbre", "un marbre blanc aux veines grises", "palette #f2f2f0 #c4c4c3 #808080"}, // deux couleurs, une palette
			{"modele carrelage", "un carrelage bleu avec des joints blancs", "regler avec_joint fond=#f2f2f0|palette"},
			{"modele craquele", "une terre craquelée", ""}, // elle l'est deja
			{"modele pierre", "une pierre avec du gravier dans les creux", "couche gravier matiere=gravier motif=creux quantite=0.4"},
			{"modele uni", "une nappe rouge", "palette"}, // un nom inconnu : la couleur est celle de la matiere
		};
		for (auto &x : kC) {
			NkTexDocument d;
			NkString r, t;
			d.ExecuterTexte(x[0], r);
			NkVector<NkString> l;
			NkTexIAConseils(d, x[1], l, true);
			for (usize i = 0; i < l.Size(); ++i) {
				t.Append(i ? "|" : "");
				t.Append(l[i]);
			}
			Verifie(x[2][0] ? Contient(t, x[2]) : t.Empty(), x[1], t.CStr());
		}
		NkVector<NkString> l;
		bool approche = false;
		NkTexDocument d;
		NkTexIAConseils(d, "du vert cresson", l, true, &approche);
		Verifie(approche, "« vert cresson » : la couleur proposee n'est qu'approchee");
		NkTexIAConseils(d, "du vert olive", l, true, &approche);
		Verifie(!approche, "« vert olive » est connu");
		NkTexIAConseils(d, "remets comme avant", l);
		Verifie(l.Size() == 1 && l[0] == NkString("annuler"), "« comme avant » : annuler, et rien d'autre");
		NkVector<NkString> inc;
		NkTexIAInconnus("fais-moi un bois bleu qui ressemble à une girafe", inc);
		Verifie(inc.Size() == 2 && inc[1] == NkString("girafe"), "les mots inconnus", inc.Size() ? inc[inc.Size() - 1].CStr() : "");
	}
	{ // une vraie matiere par-dessus une autre : elle se pose, se raccorde, se retire ; ses voisins gardent la leur
		NkTexDocument d;
		NkString r;
		d.Executer("modele pierre", r);
		const NkString t0 = Texte(d);
		NkTexCartes a, b;
		d.Calculer(128, a, &r);
		Verifie(d.Executer("couche lierre matiere=feuillage motif=taches quantite=0.5", r), "couche de matiere", r.CStr());
		d.Calculer(128, b, &r);
		uint32 pareils = 0, verts = 0;
		for (usize i = 0; i < a.couleur.px.Size(); i += 3) {
			const bool p = a.couleur.px[i] == b.couleur.px[i] && a.couleur.px[i + 1] == b.couleur.px[i + 1];
			pareils += p ? 1u : 0u;
			verts += !p && b.couleur.px[i + 1] > b.couleur.px[i] ? 1u : 0u;
		}
		char n[120];
		NkSnprintf(n, sizeof(n), "pareils %u, verts %u sur 16384, raccord %.2f", pareils, verts, (double)NkTexRaccord(b.couleur));
		Verifie(pareils > 16384u * 35 / 100 && pareils < 16384u * 60 / 100 && verts > 16384u * 30 / 100 && NkTexRaccord(b.couleur) < 2.f, "la moitie est de pierre, l'autre de feuilles", n);
		// la palette vise la matiere, sous la couche
		d.Executer("palette #202020 #404040 #606060", r);
		Verifie(Contient(r, "couleur_pierre"), "palette sous une couche : la pierre, pas le lierre", r.CStr());
		d.Annuler();
		d.Executer("retirer lierre", r);
		Verifie(Texte(d) == t0, "retirer la couche de matiere rend la pierre", r.CStr());
		Verifie(!d.Executer("couche x matiere=licorne", r) && Contient(r, "pas de modele"), "matiere inconnue : refus motive", r.CStr());
	}
	{ // veines et craquelures : la part demandee, en traits fins
		for (const char *m : {"veines", "craquelures"}) {
			NkTexDocument d;
			NkString r;
			d.ExecuterTexte("modele uni\npalette #ffffff #ffffff", r);
			Verifie(d.Executer((NkString("couche v motif=") + NkString(m) + NkString(" couleur=#000000 quantite=0.1")).CStr(), r), m, r.CStr());
			NkTexCartes c;
			d.Calculer(256, c, &r);
			uint32 noirs = 0, bords = 0;
			for (int32 i = 0; i < 65536; ++i) {
				const bool n = c.couleur.px[(usize)i * 3] < 0.5f;
				noirs += n ? 1u : 0u;
				bords += n != (c.couleur.px[(usize)((i & ~255) | ((i + 1) & 255)) * 3] < 0.5f) ? 1u : 0u;
			}
			char n[80];
			NkSnprintf(n, sizeof(n), "noirs %u, passages %u", noirs, bords);
			Verifie(noirs > 65536u * 6 / 100 && noirs < 65536u * 14 / 100 && bords * 5u > noirs, m, n); // moins de dix pixels de large en moyenne
		}
	}
	Valeur3();
	{ // L'IMPOSSIBLE et la QUESTION se disent ; une excuse ne passe pas devant ce que nos mots savent faire
		NkTexDocument d;
		NkString r;
		NkTexIASession s;
		s.Commencer(d, "une texture qui sent la vanille");
		NkTexIAEtat e = s.Recevoir("dire Je ne peux pas.");
		Verifie(e == NkTexIAEtat::NK_ECHEC && s.Impossible() && Contient(s.Message(), "odeur") && Contient(s.Message(), "Rien n'a changé"), "une odeur : dite impossible", s.Message().CStr());
		s.Commencer(d, "fais-le tourner sur lui-même");
		e = s.Recevoir("dire Une texture ne tourne pas toute seule.");
		Verifie(e == NkTexIAEtat::NK_ECHEC && s.Impossible() && Contient(s.Message(), "ne tourne pas"), "l'IA dit l'impossible", s.Message().CStr());
		s.Commencer(d, "quelque chose de joli");
		e = s.Recevoir("demander Plutôt du bois ou de la pierre ?");
		Verifie(e == NkTexIAEtat::NK_ECHEC && s.Interroge() && Contient(s.Message(), "bois ou de la pierre"), "l'IA pose une question", s.Message().CStr());
		s.Commencer(d, "un bois sombre");
		e = s.Recevoir("dire Je ne sais pas faire du bois.");
		Verifie(e == NkTexIAEtat::NK_FINI && !s.Impossible() && s.Commandes().Size() == 2 && Contient(s.Message(), "assombrie"), "une excuse ne remplace pas ce que nos mots savent faire", s.Message().CStr());
		s.Commencer(d, "un truc zarbi");
		s.Recevoir("");
		e = s.Recevoir("");
		Verifie(e == NkTexIAEtat::NK_ECHEC && Contient(s.Message(), "Rien n'a changé") && Contient(s.Message(), "un truc zarbi"), "rien compris : c'est dit", s.Message().CStr());
		s.Commencer(d, "un cuir rouge façon girafe");
		s.Recevoir("");
		Verifie(Contient(s.Message(), "Pas compris : ") && Contient(s.Message(), "girafe"), "un mot non compris est cite", s.Message().CStr());
	}
	{ // UNE TUILE REPETEE NE MONTRE PAS SES NUAGES : les grandes plages (un huitieme de tuile) restent egales
		auto Plages = [](const char *commandes) {
			NkTexDocument d;
			NkString r;
			for (const char *p = commandes; *p;) {
				NkString l;
				for (; *p && *p != '\n'; ++p)
					l.Append(*p);
				p += *p ? 1 : 0;
				d.Executer(l.CStr(), r);
			}
			NkTexCartes c;
			d.Calculer(256, c, &r);
			float32 moy = 0.f, q = 0.f, bloc[64] = {};
			for (int32 i = 0; i < 65536 && c.couleur.px.Size() >= 65536u * 3u; ++i) {
				const float32 *x = &c.couleur.px[(usize)i * 3];
				bloc[((i >> 13) << 3) | ((i & 255) >> 5)] += (0.2126f * x[0] + 0.7152f * x[1] + 0.0722f * x[2]) / 1024.f;
			}
			for (float32 b : bloc)
				moy += b / 64.f;
			for (float32 b : bloc)
				q += (b - moy) * (b - moy) / 64.f;
			return moy > 1e-5f ? math::NkSqrt(q) / moy : 1.f;
		};
		const char *const kAvant[2] = {"modele velours\nregler ecrase echelle_x=5 echelle_y=5 octaves=5\nregler pli echelle_x=4 echelle_y=4\nregler moire force=0.07",
									   "modele cuir\nregler plis echelle_x=5 echelle_y=3 octaves=5\nregler patine echelle_x=5 echelle_y=6 octaves=5"};
		const char *const kCle[2] = {"velours", "cuir"};
		for (int32 i = 0; i < 2; ++i) {
			const float32 neuf = Plages((NkString("modele ") + NkString(kCle[i])).CStr()), vieux = Plages(kAvant[i]);
			char n[120];
			NkSnprintf(n, sizeof(n), "%s : plages %.4f, avant %.4f", kCle[i], (double)neuf, (double)vieux);
			NkPrintfOutput("  %s\n", n);
			Verifie(neuf <= 0.6f * vieux, "la repetition se voit moins qu'avant", n);
		}
	}
	{ // APRES L'EXAMEN DU 16/12 : cinq facons de mal entendre une demande
		auto Suite = [](const char *modele, const char *avant, const char *demande, const char *reponse, NkString &message) {
			NkTexDocument d;
			NkString r, o;
			if (modele[0])
				d.Executer((NkString("modele ") + NkString(modele)).CStr(), r);
			if (avant[0])
				d.Executer(avant, r);
			NkTexIASession s;
			s.Commencer(d, demande);
			if (s.Recevoir(reponse) == NkTexIAEtat::NK_ENCORE)
				s.Recevoir("rien");
			for (usize i = 0; i < s.Commandes().Size(); ++i)
				o = o + s.Commandes()[i] + NkString("\n");
			message = s.Message();
			return o;
		};
		const char *const kUsure = "couche usure motif=aretes couleur=#9a8c78 quantite=0.2 rugosite=0.8";
		NkString m;
		NkString o = Suite("bois", kUsure, "dégage-moi cette usure", "couche usure motif=aretes couleur=#9a8c78", m);
		Verifie(Contient(o, "retirer usure") && !Contient(o, "couche usure"), "ce qu'on enleve n'est pas remis par la reponse", o.CStr());
		o = Suite("pierre", "", "sans rouille ni tache", "", m);
		Verifie(!Contient(o, "couche "), "« sans tache » n'en pose pas", o.CStr());
		o = Suite("metal", "", "il est trop propre", "", m);
		Verifie(Contient(o, "couche salete"), "« trop propre » veut des salissures", o.CStr());
		o = Suite("bois", kUsure, "rends-le comme neuf", "", m);
		Verifie(Contient(o, "retirer usure") && !Contient(o, "couche"), "« comme neuf » retire l'usure", o.CStr());
		o = Suite("carrelage", "", "les carreaux, je les voudrais rouges", "", m);
		Verifie(Contient(o, "palette ") && !Contient(o, "couche "), "un verbe n'est pas une couche", o.CStr());
		o = Suite("bois", "", "passe une couche de vernis", "couche vernis matiere=peinture motif=taches", m);
		Verifie(Contient(o, "variante brillant=0.3") && !Contient(o, "couche "), "un vernis est un eclat, pas une peinture", o.CStr());
		o = Suite("bois", "", "mets du vernis par dessus", "", m);
		Verifie(Contient(o, "variante brillant=0.3") && !Contient(o, "couche "), "un vernis sans modele : le meme eclat", o.CStr());
		o = Suite("pierre", "", "ajoute de la mousse dans les joints et rends la plus sombre", "", m);
		Verifie(Contient(o, "couche mousse") && Contient(o, "variante lumiere=0.5"), "deux demandes dans une phrase : les deux", o.CStr());
		o = Suite("", "", "un velours bleu pour un canapé de star", "modele velours\nvariante teinte=90", m);
		Verifie(Contient(o, "palette ") && !Contient(o, "teinte="), "une couleur dite ne se retourne pas", o.CStr());
		o = Suite("", "", "un ciel étoilé", "", m);
		Verifie(Contient(o, "modele ciel_etoile") && !Contient(m, "Pas compris"), "deux mots font une matiere : ciel étoilé", o.CStr());
		o = Suite("", "", "un velours bleu ciel", "", m);
		Verifie(Contient(o, "modele velours"), "« bleu ciel » reste une couleur", o.CStr());
		o = Suite("", "", "une carapace de tortue", "modele uni\ncouche tortue motif=cellules couleur=#336644 quantite=0.4", m);
		Verifie(Contient(o, "palette ") && !Contient(o, "couche tortue") && Contient(m, "pas de modèle"), "la couleur d'un sujet inconnu est celle de la matiere, et le message le dit", (o + m).CStr());
		// le deuxieme tour : cinq formes de phrases lues dans le jeu 3, sur d'autres matieres
		o = Suite("", "", "des dalles de liège", "", m);
		Verifie(Contient(o, "modele liege") && Contient(o, "motif=quadrillage"), "« des dalles de X » : X et les joints du dallage", o.CStr());
		o = Suite("", "", "un lin blanc comme neige", "", m);
		Verifie(Contient(o, "modele lin") && Contient(o, "palette ") && !Contient(o, "couche "), "« blanc comme neige » est une couleur", o.CStr());
		o = Suite("", "", "un cuir chaud", "", m);
		Verifie(Contient(o, "modele cuir") && Contient(o, "chaleur="), "« chaud » n'est pas une faute pour « chaux »", o.CStr());
		o = Suite("", "", "du goudron avec des galets", "", m);
		Verifie(Contient(o, "modele goudron"), "a points egaux, la premiere matiere nommee", o.CStr());
		o = Suite("metal", "", "je le veux entièrement rouillé", "", m);
		Verifie(Contient(o, "couche rouille") && !Contient(o, "quantite=0.25"), "« entierement rouille » : bien plus de rouille", o.CStr());
		o = Suite("bois", "variante lumiere=0.4", "retire ce que tu as fait", "", m);
		Verifie(o == NkString("annuler\n"), "« retire ce que tu as fait » : annuler", o.CStr());
		o = Suite("", "", "du marbre pour le hall de mon immeuble", "modele marbre\npalette #aa8833 #ddbb66 #ffee99", m);
		Verifie(!Contient(o, "palette "), "« pour ... » dit l'usage : aucune couleur n'est demandee", o.CStr());
		o = Suite("", "", "un velours verdâtre", "", m);
		Verifie(Contient(o, "palette "), "« verdâtre » est un vert", o.CStr());
		o = Suite("bois", "", "une animation où le bois défile", "", m);
		Verifie(Contient(m, "ne peut pas bouger"), "un mouvement est impossible, et c'est dit", m.CStr());
	}
	{ // LE CAS DU TISSU BORDEAUX : le modele regle une couleur a cote, la demande est faite quand meme
		NkTexDocument d;
		NkString r;
		d.Executer("modele lin", r);
		NkTexIASession s;
		s.Commencer(d, "Teins ce tissu en rouge bordeaux.");
		const NkTexIAEtat e = s.Recevoir("regler fils couleur=#8d7f68\ncouche lin motif=tissage couleur=#964b00 quantite=0.8");
		s.Poser(d, r);
		Verifie(e == NkTexIAEtat::NK_FINI && Contient(Texte(d), "#5c1a24") && !Contient(Texte(d), "lin_motif"), "tissu bordeaux : fait par nos mots", r.CStr());
	}
	{ // les quatre garde-fous du relais
		NkTexDocument d;
		NkString r;
		d.Executer("modele metal", r);
		NkTexIASession s;
		s.Commencer(d, "rends le métal plus brillant");
		s.Recevoir("regler couleur_metal brillant=0.7");
		Verifie(s.Commandes().Size() == 1 && s.Commandes()[0] == NkString("variante brillant=0.7"), "« regler noeud brillant » devient une variante", s.Commandes().Size() ? s.Commandes()[0].CStr() : "");
		s.Commencer(d, "peins-le en rouge");
		s.Recevoir("palette #3f4a38 #7d8c6c #b4c0a0");
		Verifie(s.Commandes().Size() == 1 && Contient(s.Commandes()[0], "#b02a22"), "la couleur nommee, pas celle d'un exemple", s.Commandes().Size() ? s.Commandes()[0].CStr() : "");
		s.Commencer(d, "plus sombre");
		s.Recevoir("variante lumiere=1.8 relief=2");
		Verifie(s.Commandes().Size() == 1 && Contient(s.Commandes()[0], "lumiere=0.5"), "une variante a contresens est redressee", s.Commandes().Size() ? s.Commandes()[0].CStr() : "");
		NkTexDocument b2;
		b2.Executer("modele bois", r);
		s.Commencer(b2, "les planches sont trop larges");
		s.Recevoir("regler avec_joint taille=0.5\nregler rugosite taille=0.5\nregler relief taille=0.5");
		Verifie(s.Commandes().Size() == 1 && s.Commandes()[0] == NkString("variante taille=0.5"), "un reglage dit trois fois n'est fait qu'une");
		NkTexDocument neuf;
		s.Commencer(neuf, "un sol en marbre blanc avec des veines grises");
		s.Recevoir("modele marbre\npalette #f2f2f0 #c4c4c3 #808080\ncouche sol motif=veines couleur=#808080 quantite=0.8\nvariante relief=4");
		Verifie(s.Commandes().Size() == 2, "tous les mots sont connus : ni couche ni reglage de trop", s.Message().CStr());
		s.Commencer(d, "mets de la rouille");
		NkString t("couche rouille motif=taches couleur=#8a4520 quantite=0.3\n");
		for (int32 i = 0; i < 12; ++i) {
			char b[96];
			NkSnprintf(b, sizeof(b), "couche rouille%d motif=taches couleur=#8a4520 quantite=0.3\n", i);
			t.Append(b);
		}
		s.Recevoir(t.CStr());
		Verifie(s.Commandes().Size() <= 3, "un modele qui enfile les couches : trois au plus");
	}
	if (cas)
		*cas = sCas;
	return sRouges;
}

static void Valeur3() {
	NkTexDocument d;
	NkString r;
	d.ExecuterTexte("ajouter uniforme u couleur=#808080\nrelier u -> sortie.couleur\nvariante chaleur=1", r);
	NkTexCartes c;
	d.Calculer(16, c, &r);
	// #808080 = 0.215861 ; l = 0.2126 x 1.45 + 0.7152 + 0.0722 x 0.55 = 1.06318 ; r = 0.215861 x 1.45 / l = 0.294399, b = 0.111669
	const float32 *p = c.couleur.px.Data();
	char n[120];
	NkSnprintf(n, sizeof(n), "%.4f %.4f %.4f", (double)p[0], (double)p[1], (double)p[2]);
	Verifie(p[0] > 0.2912f && p[0] < 0.2976f && p[2] > 0.1090f && p[2] < 0.1143f, "variante chaleur=1 sur un gris", n);
}
