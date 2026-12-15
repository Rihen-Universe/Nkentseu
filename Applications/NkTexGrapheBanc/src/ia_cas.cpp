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
			NkFputs(x, NkFlux::Sortie);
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
			{"", "des galets gris sur du sable", "couche galets motif=taches couleur=#808080 quantite=0.25"},
			{"", "une pierre avec de la mousse jaune", "couche mousse motif=creux couleur=#dcb83c quantite=0.35 rugosite=0.95 relief=0.2"},
			{"", "un mur avec des joints sombres", "regler sortie couleur=#2b2825"},
			{"", "moins de lames", "variante nombre=0.5"},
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
		Verifie(s.Recevoir("regler avec_joint opacite=0.9") == NkTexIAEtat::NK_ENCORE && Contient(s.Defauts(), "PROPOSITIONS") && Contient(s.Messages()[s.Messages().Size() - 1].texte, "variante mat=0.3"), "rien d'utile : les propositions reviennent", s.Defauts().CStr());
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
		s.Commencer(d, "du tissu de lin");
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
		s.prudent = true;
		s.Commencer(d, "plus sombre, avec de la mousse");
		NkString nomme;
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
	if (cas)
		*cas = sCas;
	return sRouges;
}
