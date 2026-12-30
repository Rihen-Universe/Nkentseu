/**
 * @file stack_cases.cpp
 * @brief @File    Applications/NkTexGrapheBanc/src/stack_cases.cpp
 * @details LA PILE DE CALQUES (NkTexPile) : chaque mode de mélange contre un calcul écrit ici, l'ordre, l'œil, le dossier, le
 *          masque qui lit ce qu'il y a dessous, la matière posée en calque, le fichier, l'annulation, les refus, et une
 *          marche au hasard de deux cents commandes.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "ai.h"

#include "NKCore/Text/NkSnprintf.h"
#include "NKCore/Text/NkOutput.h"
#include "NKTexture/NkTexTools.h"
#include "NKTexture/NkTexStack.h"
#include "NKTime/NkChrono.h"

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

	NkString Text(const NkTexDocument &d, bool positions = true) {
		NkString t;
		d.Write(t, positions);
		return t;
	}

	NkString Stack(const NkTexDocument &d) {
		NkString t;
		NkTexStackText(d, t);
		return t;
	}

	/// Joue des lignes ; chacune doit être acceptée.
	void Jouer(NkTexDocument &d, const char *lines, const char *name) {
		NkString r;
		Verified(d.ExecuteText(lines, r) == 0u, name, r.CStr());
	}

	float32 Gap(const NkTexImage &a, const NkTexImage &b) {
		if (a.w != b.w || a.h != b.h || a.px.Size() == 0)
			return 1e9f;
		float32 worst = 0.f;
		for (int32 y = 0; y < a.h; ++y)
			for (int32 x = 0; x < a.w; ++x)
				for (int32 c = 0; c < 3; ++c) {
					const float32 e = a.Channel(x, y, c) - b.Channel(x, y, c);
					worst = e > worst ? e : -e > worst ? -e : worst;
				}
		return worst;
	}

	/// Les quatre cartes de deux documents ; `seuil` 0 : au bit.
	void SameMaps(NkTexDocument &a, NkTexDocument &b, const char *name, float32 threshold = 0.f, bool normal = true) {
		NkTexMaps x, y;
		NkString e;
		const bool ok = a.Compute(64, x, &e) && b.Compute(64, y, &e);
		const float32 p[4] = {Gap(x.color, y.color), Gap(x.orm, y.orm), Gap(x.height, y.height),
							  normal ? Gap(x.normal, y.normal) : 0.f};
		char t[160];
		NkSnprintf(t, sizeof(t), "couleur %g, orm %g, hauteur %g, normale %g %s", (double)p[0], (double)p[1],
				   (double)p[2], (double)p[3], e.CStr());
		Verified(ok && p[0] <= threshold && p[1] <= threshold && p[2] <= threshold && p[3] <= threshold, name, t);
	}

	/// Une base qui a du relief : des briques, leur couleur, leur hauteur.
	const char *const kBase = "titre \"Base\"\n"
							  "ajouter briques mur colonnes=4 rangees=8\n"
							  "ajouter rampe terre arrets=\"0 #503020; 1 #b06040\"\n"
							  "relier mur.profil -> terre.entree\n"
							  "relier terre -> sortie.couleur\n"
							  "relier mur.profil -> sortie.hauteur\n"
							  "relier mur.masque -> sortie.rugosite\n";

	// ── les modes, écrits une seconde fois, sans regarder le moteur ──────────
	float32 Expected(const char *mode, float32 f, float32 d) {
		const NkString m(mode);
		auto Serre = [](float32 v) {
			// Borne la valeur entre 0 et 1.
			return v < 0.f ? 0.f : v > 1.f ? 1.f : v;
		};
		if (m == NkString("multiplier"))
			return d * f;
		if (m == NkString("ecran"))
			return f + d - f * d;
		if (m == NkString("ajouter"))
			return Serre(f + d);
		if (m == NkString("soustraire"))
			return Serre(f - d);
		if (m == NkString("superposer"))
			return f < 0.5f ? 2.f * d * f : 1.f - 2.f * (1.f - d) * (1.f - f);
		if (m == NkString("eclaircir"))
			return f < d ? d : f;
		if (m == NkString("assombrir"))
			return f < d ? f : d;
		if (m == NkString("difference"))
			return f < d ? d - f : f - d;
		if (m == NkString("lumiere_douce")) {
			if (d < 0.5f)
				return f - (1.f - 2.f * d) * f * (1.f - f);
			float32 r = f > 0.f ? f : 1.f; // la racine, par la methode de Newton
			for (int32 i = 0; i < 40; ++i)
				r = 0.5f * (r + f / r);
			return f + (2.f * d - 1.f) * ((f > 0.f ? r : 0.f) - f);
		}
		return d;
	}

	void Modes() {
		static const char *const kModes[] = {"normal",	   "multiplier", "ecran",	  "ajouter",	"soustraire",
											 "superposer", "eclaircir",	 "assombrir", "difference", "lumiere_douce"};

		static const struct {
				const char *channel, *noeud;
		} kCartes[] = {{"couleur", "essai"},
					   {"rugosite", "essai_rugosite"},
					   {"metal", "essai_metal"},
					   {"hauteur", "essai_relief"},
					   {"occlusion", "essai_occlusion"}};

		for (const char *mode : kModes)
			for (const auto &k : kCartes) {
				NkTexDocument d;
				NkString r;
				Jouer(d, kBase, "modes : la base");
				Jouer(d,
					  "ajouter bruit dessus echelle=6 graine=9\nrelier mur.identite -> sortie.metal\nrelier "
					  "mur.identite -> sortie.occlusion",
					  "modes : ses autres cartes");
				const NkString c(k.channel);
				Jouer(d,
					  (NkString("pile ajouter couleur Essai canaux=") + c +
					   NkString("\npile masque Essai taches quantite=0.5\npile regler Essai opacite=0.8 opacite.") + c +
					   NkString("=0.5 mode.") + c + NkString("=") + NkString(mode) + NkString("\nrelier dessus -> ") +
					   NkString(k.noeud) + NkString(".dessus"))
						  .CStr(),
					  "modes : le calque");
				NkTexMaps x;
				const bool ok = d.Compute(64, x, &r, true);
				const graph::NkNodeGraph &g = d.Graph();
				const graph::NkNodeId id = d.FindNode(k.noeud);
				auto Im = [&](const char *socket) {
					const graph::NkLink *l =
						g.IncomingOf(id, g.Find(id)->FindSocket(socket, graph::NkSocketDir::NK_SocketDir_Input));
					const NkTexKind *nat = l ? NkTexFindKind(g.Find(l->fromNode)->type.CStr()) : nullptr;
					return l ? d.evaluator.ImageOf(l->fromNode,
												   (uint32)nat->FindOutput(
													   g.Find(l->fromNode)->sockets[(usize)l->fromSocket].name.CStr()))
							 : nullptr;
				};
				const NkTexImage *f = Im("fond"), *de = Im("dessus"), *m = Im("masque"), *o = d.evaluator.ImageOf(id);
				float32 worst = f && de && m && o ? 0.f : 1e9f;
				for (int32 y = 0; y < 64 && worst < 1e8f; ++y)
					for (int32 i = 0; i < 64; ++i)
						for (int32 q = 0; q < o->channels; ++q) {
							const float32 a = f->Channel(i, y, q), part = 0.8f * 0.5f * m->Gray(i, y),
										  v = a * (1.f - part) + Expected(mode, a, de->Channel(i, y, q)) * part;
							const float32 e = v - o->Channel(i, y, q);
							worst = e > worst ? e : -e > worst ? -e : worst;
						}
				char t[96];
				NkSnprintf(t, sizeof(t), "%s sur %s : ecart %g %s", mode, k.channel, (double)worst, r.CStr());
				Verified(ok && worst < 2e-5f, "chaque mode vaut le calcul ecrit a part", t);
			}
	}

	void Order() {
		// trois calques qui se recouvrent en partie : rangés à la main, ou posés dans cet ordre
		const char *const kA =
			"pile ajouter motif Ocre motif=taches couleur=#c08030 quantite=0.6 graine=11 relief=0.4\n";
		const char *const kB = "pile ajouter motif Bleu motif=cellules couleur=#2040a0 graine=12 rugosite=0.2\n";
		const char *const kC =
			"pile ajouter motif Blanc motif=rayures couleur=#e0e0e0 quantite=0.5 graine=13 rugosite=0.9\n";
		NkTexDocument a, b;
		Jouer(a, (NkString(kBase) + NkString(kA) + NkString(kB) + NkString(kC)).CStr(), "ordre : trois calques");
		Jouer(b, (NkString(kBase) + NkString(kC) + NkString(kA) + NkString(kB)).CStr(), "ordre : les memes, autrement");
		const NkString before = Text(a);
		NkTexMaps x, y;
		a.Compute(64, x);
		Jouer(a, "pile sous Blanc Ocre", "ordre : glisser sous");
		a.Compute(64, y);
		Verified(Gap(x.color, y.color) > 0.05f, "ranger change l'image");
		SameMaps(a, b, "ranger vaut avoir pose dans cet ordre");
		Jouer(a, "pile sur Blanc Bleu", "ordre : glisser sur");
		a.Compute(64, y);
		Verified(Gap(x.color, y.color) == 0.f && Gap(x.orm, y.orm) == 0.f, "remettre a sa place rend l'image d'avant");
		Jouer(a, "pile descendre Blanc\npile monter Blanc", "ordre : monter et descendre");
		NkVector<NkTexLayer> p;
		NkTexReadStack(a, p);
		Verified(p.Size() == 3 && p[0].name == NkString("Ocre") && p[1].name == NkString("Bleu") &&
					 p[2].name == NkString("Blanc"),
				 "la liste dit l'ordre", Stack(a).CStr());
		NkString r;
		Verified(!a.Execute("pile monter Blanc", r) && r.Find("tout en haut", 0) != NkString::npos,
				 "tout en haut : le dire", r.CStr());
		Verified(a.Execute("annuler", r) && a.Execute("annuler", r) && a.Execute("annuler", r) && Text(a) == before,
				 "trois commandes, trois crans, le texte d'avant");
		// deux calques sans carte commune : le fil ne dit rien, le rang tient
		NkTexDocument c;
		Jouer(c,
			  (NkString(kBase) + NkString("pile ajouter couleur Un couleur=#102030\npile ajouter couleur Deux "
										  "canaux=metal metal=1\npile sous Deux Un"))
				  .CStr(),
			  "ordre : sans carte commune");
		NkTexReadStack(c, p);
		Verified(p.Size() == 2 && p[0].name == NkString("Deux"), "deux calques sans carte commune gardent leur rang",
				 Stack(c).CStr());
	}

	void EyeAndFolder() {
		NkTexDocument a, b;
		const char *const kTwo =
			"pile ajouter motif Sale motif=coulures couleur=#302010 quantite=0.5 graine=5\n"
			"pile ajouter motif Usure motif=aretes couleur=#d0d0c0 quantite=0.4 metal=0.5 graine=6\n";
		Jouer(a, (NkString(kBase) + NkString(kTwo)).CStr(), "oeil : deux calques");
		Jouer(b, kBase, "oeil : la base");
		const NkString before = Text(a);
		Jouer(a, "pile regler Sale visible=non\npile regler Usure visible=non", "oeil : fermes");
		SameMaps(a, b, "deux calques caches : la base, au bit");
		Jouer(a, "pile regler Sale visible=oui\npile regler Usure visible=oui", "oeil : rouverts");
		Verified(Text(a) == before, "fermer puis rouvrir l'oeil rend le meme texte");
		Jouer(a, "pile dossier Sale Vieux\npile dossier Usure Vieux", "dossier : deux calques dedans");
		NkVector<NkTexLayer> p;
		NkTexReadStack(a, p);
		Verified(p.Size() == 2 && p[0].folder == NkString("Vieux") && p[1].folder == NkString("Vieux"),
				 "le dossier tient ses calques", Stack(a).CStr());
		Jouer(a, "pile regler Vieux visible=non", "dossier : ferme");
		SameMaps(a, b, "un dossier cache : la base, au bit");
		Jouer(a, "pile regler Vieux visible=oui opacite=0.5\npile regler Sale opacite=0.5", "dossier : a moitie");
		Jouer(b, (NkString(kTwo) + NkString("pile regler Sale opacite=0.25\npile regler Usure opacite=0.5")).CStr(),
			  "dossier : les memes, sans dossier");
		SameMaps(a, b, "l'opacite du dossier multiplie celle de ses calques", 1e-6f);
		Jouer(a, "pile ajouter couleur Voile couleur=#ffffff opacite=0.1\npile descendre Voile",
			  "dossier : un voisin y entre");
		NkTexReadStack(a, p);
		Verified(p.Size() == 3 && p[2].name == NkString("Voile") && p[2].folder == NkString("Vieux") &&
					 p[2].folderOpacity == 0.5f,
				 "descendre fait entrer dans le dossier voisin", Stack(a).CStr());
		Jouer(a, "pile monter Voile\npile dossier Sale aucun", "dossier : en sortir");
		NkTexReadStack(a, p);
		Verified(p[0].name == NkString("Usure") && p[1].name == NkString("Sale") && p[1].folder.Empty() &&
					 p[2].name == NkString("Voile") && p[2].folder.Empty(),
				 "sortir du dossier pose le calque juste au-dessus", Stack(a).CStr());
		Jouer(a, "pile dossier Sale Vieux\npile sur Vieux Voile\npile renommer Vieux \"Très vieux\"",
			  "dossier : ranger et renommer le dossier entier");
		NkTexReadStack(a, p);
		Verified(p[0].name == NkString("Voile") && p[2].folder == NkString("Très vieux"),
				 "un dossier se range d'un bloc", Stack(a).CStr());
		NkTexDocument c;
		Verified(c.Read(Text(a).CStr()) && Text(c) == Text(a) && Stack(c) == Stack(a),
				 "enregistrer et rouvrir : la meme pile, le meme texte");
		SameMaps(a, c, "enregistrer et rouvrir : la meme image, au bit");
	}

	void Masks() {
		// un masque qui lit le relief lit ce qu'il y a SOUS lui, et suit quand la pile change
		const char *const kBump = "pile ajouter motif Bosses motif=cellules couleur=#707070 relief=0.8 graine=21\n";
		const char *const kUse = "pile ajouter couleur Use couleur=#f0f0e0 masque=aretes quantite=0.35 graine=22\n";
		NkTexDocument a, b;
		Jouer(a, (NkString(kBase) + NkString(kBump) + NkString(kUse)).CStr(), "masque : sur les bosses");
		Jouer(a, "pile sous Use Bosses", "masque : passe dessous");
		Jouer(b, (NkString(kBase) + NkString(kUse)).CStr(), "masque : sur la base seule");
		NkTexMaps x, y;
		a.Compute(64, x, nullptr, true);
		b.Compute(64, y, nullptr, true);
		const NkTexImage *ma = a.evaluator.ImageOf(a.FindNode("use_mq_motif")),
						 *mb = b.evaluator.ImageOf(b.FindNode("use_mq_motif"));
		Verified(ma && mb && Gap(*ma, *mb) == 0.f, "un masque descendu lit le relief qu'il a maintenant dessous");
		Jouer(a, "pile sur Use Bosses", "masque : remonte");
		NkTexDocument c;
		Jouer(c, (NkString(kBase) + NkString(kBump) + NkString(kUse)).CStr(), "masque : le temoin");
		SameMaps(a, c, "descendre puis remonter rend l'image d'avant");
		Jouer(a, "pile retirer Bosses", "masque : le relief du dessous s'en va");
		a.Compute(64, x, nullptr, true);
		ma = a.evaluator.ImageOf(a.FindNode("use_mq_motif"));
		Verified(ma && mb && Gap(*ma, *mb) == 0.f, "le calque du dessous retire, le masque lit la base");

		static const char *const kAll[] = {"taches",   "rayures",	  "coulures", "veines",	  "craquelures",
										   "creux",	   "aretes",	  "grain",	  "points",	  "briques",
										   "carreaux", "quadrillage", "lames",	  "damier",	  "bandes",
										   "cellules", "tissage",	  "relief",	  "occlusion"};
		NkTexDocument d;
		Jouer(d, (NkString(kBase) + NkString("pile ajouter couleur Voile couleur=#ffffff")).CStr(),
			  "masque : un voile");
		const uint32 bare = d.Graph().NodeCount();
		for (const char *m : kAll) {
			NkString r;
			const bool pose =
				d.Execute((NkString("pile masque Voile ") + NkString(m) + NkString(" quantite=0.4")).CStr(), r);
			NkTexMaps q;
			const bool calc = d.Compute(128, q, &r, true);
			const graph::NkLink *l = d.Graph().IncomingOf(d.FindNode("voile"), 2);
			const NkTexKind *nat = l ? NkTexFindKind(d.Graph().Find(l->fromNode)->type.CStr()) : nullptr;
			const NkTexImage *im =
				nat ? d.evaluator.ImageOf(l->fromNode,
										  (uint32)nat->FindOutput(
											  d.Graph().Find(l->fromNode)->sockets[(usize)l->fromSocket].name.CStr()))
					: nullptr;
			float64 part = 0.0;
			for (int32 i = 0; im && i < im->w * im->h; ++i)
				part += (float64)im->Gray(i % im->w, i / im->w) / (float64)(im->w * im->h);
			char t[128];
			NkSnprintf(t, sizeof(t), "%s : couvre %.3f %s", m, part, r.CStr());
			const bool net = NkString("briques carreaux quadrillage lames damier bandes cellules tissage").Find(m, 0) !=
							 NkString::npos; // un motif net a sa propre surface
			Verified(pose && calc && im && (net ? part > 0.005 && part < 0.999 : part > 0.3 && part < 0.5),
					 "chaque masque se pose et couvre ce qu'on demande", t);
		}
		Jouer(d, "pile masque Voile aucun", "masque : retire");
		Verified(d.Graph().NodeCount() == bare, "un masque remplace ne laisse aucun noeud");
		{ // le calque se souvient de ce qu'on a demande ; changer la quantite garde le meme tirage
			auto Lu = [&](const NkTexDocument &q) {
				NkVector<NkTexLayer> p;
				NkTexReadStack(q, p);
				return p.Empty() ? NkTexLayer() : p[0];
			};
			Verified(Lu(d).pattern.Empty(), "sans masque, rien n'est retenu");
			Jouer(d, "pile masque Voile taches quantite=0.2", "masque : retenu");
			{ // mesure d'avance sur une copie (ce que fait l'editeur, sur un autre fil) : la meme commande ne mesure
			  // plus rien
				NkTexDocument a, b;
				NkString t, ta, tb, r;
				d.Write(t);
				const char *const kCmd = "pile masque Voile aretes quantite=0.37";
				a.Read(t.CStr());
				b.Read(t.CStr());
				const uint32 n0 = NkTexOverlayMeasures();
				const bool ok = a.Execute(kCmd, r);
				const uint32 n1 = NkTexOverlayMeasures();
				Verified(ok && b.Execute(kCmd, r) && n1 > n0 && NkTexOverlayMeasures() == n1,
						 "un masque mesure d'avance ne se mesure pas deux fois");
				a.Write(ta);
				b.Write(tb);
				Verified(ta == tb, "et donne la meme matiere");
				// la vraie pile de l'editeur : l'ORIGINAL profite de ce que la copie a mesure
				NkTexDocument orig;
				Jouer(orig,
					  "modele briques\npile ajouter matiere Herbe matiere=herbe\npile masque Herbe creux "
					  "quantite=0.3\npile ajouter couleur Teinte couleur=#a05a30 sur=Herbe",
					  "masque : la pile de l'editeur");
				NkTexDocument copy;
				copy.TakeState(orig);
				const char *const kOn = "pile masque Teinte aretes quantite=0.3";
				NkChrono h;
				const bool ok2 = copy.Execute(kOn, r);
				const float64 ms1 = h.Elapsed().ToMilliseconds();
				const uint32 n2 = NkTexOverlayMeasures();
				(void)h.Reset();
				const bool ok3 = orig.Execute(kOn, r);
				const float64 ms2 = h.Elapsed().ToMilliseconds();
				Verified(ok2 && ok3 && NkTexOverlayMeasures() == n2,
						 "l'original profite de la mesure faite sur la copie");
				NkPrintfOutput("  masque d'aretes sur l'herbe : mesure %.1f ms, puis rejoue %.1f ms\n", ms1, ms2);
			}
			const NkTexLayer un = Lu(d);
			NkTexMaps g, h;
			d.Compute(96, g, nullptr, true);
			Jouer(d, "pile masque Voile taches quantite=0.6 inverse=non", "masque : plus");
			const NkTexLayer two = Lu(d);
			d.Compute(96, h, nullptr, true);
			Verified(un.pattern == NkString("taches") && un.quantity == 0.2f && un.seed >= 0,
					 "le motif et la quantite sont retenus", un.pattern.CStr());
			Verified(two.quantity == 0.6f && two.seed == un.seed, "changer la quantite garde le tirage");
			uint32 moved_back = 0; // blanc sur la base : ce qui etait couvert le reste
			for (int32 i = 0; i < g.color.w * g.color.h; ++i)
				moved_back += h.color.Gray(i % 96, i / 96) < g.color.Gray(i % 96, i / 96) - 0.02f ? 1u : 0u;
			Verified(moved_back * 100u < (uint32)(g.color.w * g.color.h),
					 "plus de masque couvre tout ce qui l'etait deja");
			Jouer(d, "pile regler Voile canal.relief=oui", "masque : une carte de plus");
			NkTexDocument reread;
			NkString r;
			Verified(reread.Read(Text(d).CStr(), &r) && Lu(reread).pattern == NkString("taches") &&
						 Lu(reread).quantity == 0.6f && Lu(reread).seed == un.seed,
					 "le fichier garde le masque demande", r.CStr());
			Jouer(d, "pile dupliquer Voile", "masque : copie");
			NkVector<NkTexLayer> p;
			NkTexReadStack(d, p);
			Verified(p.Size() == 2u && p[1].pattern == NkString("taches") && p[1].seed == un.seed,
					 "la copie garde son masque");
			Jouer(d, "pile retirer \"Voile copie\"\npile masque Voile aucun\npile regler Voile canal.relief=non",
				  "masque : rendu");
			Verified(Lu(d).pattern.Empty() && Lu(d).mask == graph::NK_NODE_INVALID, "retire, il est oublie");
		}
		NkTexMaps q, w;
		Jouer(d, "pile masque Voile taches quantite=0.3 graine=4", "masque : droit");
		d.Compute(64, q);
		Jouer(d, "pile masque Voile taches quantite=0.3 graine=4 inverse=oui", "masque : inverse");
		d.Compute(64, w);
		NkTexDocument e;
		Jouer(e, kBase, "masque : la base");
		NkTexMaps z;
		e.Compute(64, z);
		float32 worst = 0.f; // droit + inverse = voile entier + base
		for (int32 i = 0; i < 64 * 64; ++i)
			for (int32 k = 0; k < 3; ++k) {
				const float32 s = q.color.Channel(i % 64, i / 64, k) + w.color.Channel(i % 64, i / 64, k) - 1.f -
								  z.color.Channel(i % 64, i / 64, k);
				worst = s > worst ? s : -s > worst ? -s : worst;
			}
		Verified(worst < 1e-5f, "le masque inverse est le complement");
	}

	void Kinds() {
		// une matière posée en calque plein EST cette matière
		for (uint32 i = 0; i < NkTexPresetCount(); ++i) {
			const char *key = NkTexPresetAt(i).key;
			NkTexDocument a, b;
			Jouer(a, (NkString("pile ajouter matiere \"Posée\" matiere=") + NkString(key)).CStr(),
				  "matiere : en calque");
			Jouer(b, (NkString("modele ") + NkString(key)).CStr(), "matiere : seule");
			SameMaps(a, b, key, 1e-7f, false); // un dernier bit (le melange plein arrondit) ; sans les normales : leur
											   // pente depend de la tuile et du relief du document
			NkVector<NkTexLayer> p;
			NkTexReadStack(a, p);
			Verified(p.Size() == 1 && p[0].category == NkTexLayerCategory::NK_TexLayerCategory_Material &&
						 p[0].content != graph::NK_NODE_INVALID,
					 "une matiere posee est un calque de matiere", Stack(a).CStr());
		}
		NkTexDocument d;
		Jouer(d, (NkString(kBase) + NkString("ranger")).CStr(), "genres : la base");
		const NkString base = Text(d);
		// un réglage agit sur ce qu'il y a dessous, où qu'il soit
		NkTexDocument t;
		Jouer(t,
			  (NkString(kBase) +
			   NkString("ajouter teinte gris saturation=0\nrelier terre -> gris.entree\nrelier gris -> sortie.couleur"))
				  .CStr(),
			  "reglage : a la main");
		Jouer(d, "pile ajouter reglage Gris filtre=teinte saturation=0", "reglage : en calque");
		SameMaps(d, t, "un reglage en calque vaut le noeud branche a la main");
		Jouer(d, "pile ajouter couleur Rouge couleur=#c02020 masque=damier echelle=4\npile sur Gris Rouge",
			  "reglage : passe au-dessus du rouge");
		NkTexMaps q;
		d.Compute(64, q);
		float32 worst = 0.f;
		for (int32 i = 0; i < 64 * 64; ++i) {
			const float32 e = q.color.Channel(i % 64, i / 64, 0) - q.color.Channel(i % 64, i / 64, 2);
			worst = e > worst ? e : -e > worst ? -e : worst;
		}
		Verified(worst < 1e-5f, "un reglage remonte dessature aussi le calque qu'il a maintenant dessous");
		Jouer(d, "pile regler Gris saturation=2\npile regler Rouge couleur=#20c020 rugosite=0.1 relief=-0.3",
			  "les reglages d'un calque");
		NkVector<NkTexLayer> p;
		NkTexReadStack(d, p);
		Verified(p.Size() == 2 && p[1].category == NkTexLayerCategory::NK_TexLayerCategory_Setting &&
					 p[0].category == NkTexLayerCategory::NK_TexLayerCategory_Color && p[0].plain[1] > p[0].plain[0] &&
					 p[0].channels[3].mode == 4,
				 "les genres se lisent", Stack(d).CStr());
		// dupliquer, renommer, retirer
		Jouer(d,
			  "pile dupliquer Rouge\npile renommer \"Rouge copie\" \"Vert d'eau\"\npile regler \"Vert d'eau\" "
			  "opacite=0.5",
			  "dupliquer et renommer");
		NkTexReadStack(d, p);
		Verified(p.Size() == 3 && p[1].name == NkString("Vert d'eau") && p[1].nodes == p[0].nodes &&
					 p[0].opacity == 1.f && p[1].opacity == 0.5f,
				 "la copie est juste au-dessus, et a ses propres reglages", Stack(d).CStr());
		Jouer(d, "pile retirer \"vert d'eau\"\npile retirer Gris\npile retirer Rouge", "retirer");
		Verified(Text(d) == base, "tout retirer rend le document d'avant, au caractere pres", Text(d).CStr());
		// les couches de l'assistant sont des calques
		Jouer(d,
			  "couche rouille motif=taches couleur=#8a4a20 quantite=0.3 rugosite=0.9\ncouche mousse motif=creux "
			  "couleur=#406020 quantite=0.4 relief=0.3",
			  "les couches de l'assistant");
		const NkString couches = Text(d);
		NkTexReadStack(d, p);
		Verified(p.Size() == 2 && p[0].name == NkString("rouille") && p[1].name == NkString("mousse") &&
					 p[1].channels[3].node != graph::NK_NODE_INVALID,
				 "une couche de l'assistant est un calque", Stack(d).CStr());
		Verified(Text(d) == couches, "lire la pile n'ecrit rien");
		NkTexMaps x, y;
		d.Compute(64, x);
		Jouer(d, "pile sous mousse rouille\npile sur mousse rouille", "les couches se rangent");
		d.Compute(64, y);
		Verified(Gap(x.color, y.color) == 0.f && Gap(x.height, y.height) == 0.f && Gap(x.orm, y.orm) == 0.f,
				 "ranger une couche d'avant et la remettre rend son image");
		// la couleur de la matière se cherche sous les calques, quel que soit leur titre
		Jouer(d, "pile renommer rouille \"Rouille des bords\"\npile ajouter couleur Voile couleur=#ffffff opacite=0.2",
			  "des titres quelconques");
		Verified(d.Graph().Find(d.ColorNode()) && d.Graph().Find(d.ColorNode())->label == NkString("terre"),
				 "la couleur de la matiere est sous ses calques");
		// l'image, et la peinture à venir : une image par carte, une image pour le masque
		NkTexMaps im;
		d.Compute(32, im);
		const bool written = NkTexWritePNG(im.color, "Build/pile_cas_peinture.png", true);
		Jouer(d,
			  "pile ajouter image Photo fichier=\"Build/pile_cas_peinture.png\"\npile ajouter peinture Trait "
			  "fichier=\"Build/pile_cas_peinture.png\" opacite=0.5",
			  "image et peinture");
		Jouer(d,
			  "ajouter image trait_mq_peint fichier=\"Build/pile_cas_peinture.png\"\ngrouper Trait "
			  "trait_mq_peint\nrelier trait_mq_peint -> trait.masque",
			  "un masque peint");
		NkTexDocument f;
		Verified(written && f.Read(Text(d).CStr()) && Text(f) == Text(d),
				 "un calque de peinture s'enregistre et se rouvre");
		NkTexReadStack(f, p);
		const int32 ip = NkTexFindLayer(p, "Photo"), it = NkTexFindLayer(p, "Trait");
		Verified(ip >= 0 && it >= 0 && p[(usize)ip].category == NkTexLayerCategory::NK_TexLayerCategory_Image &&
					 p[(usize)it].category == NkTexLayerCategory::NK_TexLayerCategory_Paint &&
					 p[(usize)it].mask == f.FindNode("trait_mq_peint"),
				 "photo et peinture ne se confondent pas", Stack(f).CStr());
		NkString r;
		Verified(f.Compute(32, im, &r), "un calque de peinture se calcule", r.CStr());
	}

	void Refusal() {
		NkTexDocument d;
		Jouer(d,
			  (NkString(kBase) + NkString("pile ajouter couleur Voile couleur=#ffffff\npile ajouter motif Taches2 "
										  "motif=taches couleur=#202020\npile dossier Voile Boite"))
				  .CStr(),
			  "refus : la pile");
		const NkString before = Text(d);

		static const struct {
				const char *line, *dit;
		} kR[] = {{"pile regler Voil opacite=0.5", "Voile"},
				  {"pile regler Voile opacite=2", "0 a 1"},
				  {"pile regler Voile opacite.metal=0.5", "canal.metal=oui"},
				  {"pile regler Voile mode=fondu", "multiplier"},
				  {"pile regler Voile truc=1", "opacite"},
				  {"pile regler Voile", "forme attendue"},
				  {"pile ajouter nuage X", "matiere"},
				  {"pile ajouter matiere X matiere=zzz", "modeles"},
				  {"pile ajouter image X", "fichier"},
				  {"pile ajouter reglage X filtre=bruit", "teinte"},
				  {"pile masque Voile zzz", "occlusion"},
				  {"pile masque Boite taches", "dossier"},
				  {"pile sur Voile Voile", "lui-meme"},
				  {"pile renommer Voile taches2", "pris"},
				  {"pile renommer Voile boite", "pris"},
				  {"pile dossier Boite Autre", "deja un dossier"},
				  {"pile dossier Voile Taches2", "deja le nom"},
				  {"pile danser Voile", "Permis"},
				  {"pile regler Boite mode=multiplier", "dossier"},
				  {"pile ajouter couleur X couleur=#12", "#rrggbb"},
				  {"pile ajouter motif X motif=zzz couleur=#102030", "motif"},
				  {"pile dupliquer Boite", "un par un"},
				  {"pile regler Voile canaux=couleur,zzz", "carte inconnue"}};

		for (const auto &k : kR) {
			NkString r;
			const bool ok = d.Execute(k.line, r);
			Verified(!ok && Text(d) == before && r.Find(k.dit, 0) != NkString::npos, k.line, r.CStr());
		}
		NkTexDocument flat;
		NkString r;
		Jouer(flat, "pile ajouter couleur Voile couleur=#ffffff", "refus : une matiere plate");
		Verified(!flat.Execute("pile masque Voile relief", r) && r.Find("relief", 0) != NkString::npos,
				 "un masque de relief sans relief le dit", r.CStr());
	}

	/// L'assistant : les cinq outils, et ce qu'un petit modèle écrit à peu près.
	void Outils() {
		NkTexWorkshop a;
		NkTexTooling o(a);
		a.ChoosePreset("briques");

		static const struct {
				const char *outil, *args;
				bool ok;
				const char *stack; ///< ce que la pile doit dire ensuite
		} kA[] = {
			{"voir_calques", "{}", true, "aucun calque"},
			{"ajouter_calque",
			 R"({"genre":"matiere","nom":"Mousse","matiere":"herbe","masque":"creux","quantite":0.3})", true,
			 "\"Mousse\" matiere"},
			{"ajouter_calque",
			 R"({"nom":"Saleté des bords","genre":"motif","motif":"taches","couleur":"#302418","quantite":0.4,"opacite":0.7,"dossier":"Usure"})",
			 true, "dossier \"Usure\""},
			{"ajouter_calque",
			 R"({"nom":"Terne","filtre":"teinte","reglages":{"saturation":0.5},"canaux":["couleur"]})", true,
			 "\"Terne\" reglage"},
			{"regler_calque", R"({"nom":"mousse","opacite":0.6,"modes":{"couleur":"superposer"},"visible":true})", true,
			 "couleur superposer"},
			{"regler_calque",
			 R"({"nom":"Mousse","masque":"relief","quantite":0.5,"inverse":true,"nouveau_nom":"Mousse sèche"})", true,
			 "\"Mousse sèche\""},
			{"regler_calque", R"({"nom":"Usure","visible":false})", true, "(cache)"},
			{"regler_calque", R"({"nom":"Usure"})", false, "\"Terne\""},
			{"regler_calque", R"({"nom":"Terne","quantite":0.5})", false, "\"Terne\""},
			{"ranger_calque", R"({"nom":"Terne","sous":"Mousse seche"})", true, "\"Mousse sèche\""},
			{"ranger_calque", R"({"nom":"Terne","geste":"monter"})", true, "\"Terne\""},
			{"ranger_calque", R"({"nom":"Terne"})", false, "\"Terne\""},
			{"ajouter_calque", R"({"nom":"Terne 2","copie_de":"Terne"})", true, "\"Terne 2\" reglage"},
			{"ajouter_calque", R"({"nom":"Photo","genre":"image","fichier":"C:/secret/plan.png"})", false,
			 "\"Terne 2\""},
			{"retirer_calque", R"({"nom":"Usure"})", true, "\"Terne 2\""},
			{"delete_layer", R"({"name":"Terne 2"})", true, "\"Terne\" reglage"},
			{"retirer_calque", R"({"nom":"Usure"})", false, "\"Terne\""}};

		for (const auto &k : kA) {
			const uint32 crans = a.doc.UndoCount();
			const NkString before = Text(a.doc);
			NkTexEffect e;
			o.All(k.outil, k.args, e);
			const bool same = Text(a.doc) == before;
			Verified(e.ok == k.ok && Stack(a.doc).Find(k.stack, 0) != NkString::npos && (k.ok || same) &&
						 a.doc.UndoCount() - crans == (k.ok && !same ? 1u : 0u),
					 "les outils de calque de l'assistant",
					 (NkString(k.outil) + NkString(" ") + NkString(k.args) + NkString(" : ") + e.text).CStr());
		}
		NkVector<NkTexLayer> p;
		NkTexReadStack(a.doc, p);
		Verified(p.Size() == 2 && p[0].name == NkString("Mousse sèche") && p[0].channels[0].mode == 5,
				 "l'assistant a range la pile", Stack(a.doc).CStr());
	}

	/// Les vignettes du catalogue, celles des cartes, et l'œil qui montre un nœud ou une carte.
	void Vignettes() {
		NkVector<NkTexPixels> views;
		for (uint32 i = 0; i < NkTexKindCount(); ++i) {
			const NkTexKind &n = NkTexKindAt(i);
			NkTexDocument d;
			graph::NkNodeId id = graph::NK_NODE_INVALID;
			NkTexMaps c;
			NkString r;
			const bool ok = NkTexKindExample(n, d, id) && d.Compute(96, c, &r, true) && d.evaluator.ImageOf(id);
			if (NkString(n.key) == NkString("image")) {
				Verified(!ok, "une image sans fichier n'a pas de vignette"); // l'ecran y met une icone
				continue;
			}
			Verified(ok, "chaque type de noeud se montre lui-meme", (NkString(n.key) + NkString(" ") + r).CStr());
			if (!ok)
				continue;
			NkTexPixels p;
			p.From(*d.evaluator.ImageOf(id), d.evaluator.ImageOf(id)->channels >= 3);
			int32 mini = 255, maxi = 0;
			for (usize k = 0; k < p.px.Size(); k += 4) {
				mini = p.px[k] < mini ? p.px[k] : mini;
				maxi = p.px[k] > maxi ? p.px[k] : maxi;
			}
			const bool uni = NkString(n.key) == NkString("uniforme") || NkString(n.key) == NkString("valeur");
			Verified(uni ? maxi == mini : maxi - mini > 60, "sa vignette montre quelque chose", n.key);
			for (usize v = 0; v < views.Size(); ++v) {
				uint64 e = 0;
				for (usize k = 0; k < p.px.Size(); ++k)
					e += (uint64)(p.px[k] > views[v].px[k] ? p.px[k] - views[v].px[k] : views[v].px[k] - p.px[k]);
				char t[80];
				NkSnprintf(t, sizeof(t), "%s et le n %u : %.1f", n.key, (uint32)v, (double)e / (double)p.px.Size());
				Verified(e > (uint64)p.px.Size() * 4u, "deux types de noeuds ne se ressemblent pas", t);
			}
			views.PushBack(p);
		}

		NkTexDocument d;
		Jouer(d,
			  (NkString(kBase) + NkString("pile ajouter couleur Voile couleur=#3050c0 masque=damier echelle=4 metal=1"))
				  .CStr(),
			  "vignettes : une matiere");
		NkTexRenderWorker f;
		f.sizeFine = 128;
		NkTexRenderResult r;
		auto Attendre = [&](bool esquisse) {
			NkChrono t;
			while (t.Elapsed().ToMilliseconds() < 30000.0)
				if (f.Receive(r) && r.sketch == esquisse)
					return true;
			return false;
		};
		NkTexMaps c;
		d.Compute(f.sizeThumbnail, c);
		auto Same = [&](const NkTexPixels &p, const NkTexImage &im, int32 channel, bool srgb) {
			bool ok = p.w == im.w && p.px.Size() > 0u;
			for (int32 i = 0; i < im.w * im.h && ok; ++i) {
				const float32 v = im.Channel(i % im.w, i / im.w, channel);
				const int32 a = (int32)((srgb ? NkTexToSRGB(v) : v) * 255.f + 0.5f), b = p.px[(usize)i * 4u];
				ok = a - b <= 1 && b - a <= 1;
			}
			return ok;
		};
		f.Request(d);
		Verified(Attendre(true) && Same(r.flat, c.color, 0, true) && Same(r.maps[0], c.color, 0, true) &&
					 Same(r.maps[1], c.orm, 1, false) && Same(r.maps[2], c.orm, 2, false) &&
					 Same(r.maps[3], c.height, 0, false) && Same(r.maps[4], c.orm, 0, false),
				 "les cinq cartes ont leur vignette");
		NkTexView v;
		Verified(r.view == v, "le premier rendu montre la matiere");
		NkTexMaps fine;
		d.Compute(f.sizeFine, fine);
		for (int32 q = 1; q < (int32)NK_TEX_CHANNELS; ++q) {
			static const int32 kOu[] = {0, 1, 2, 0, 0};
			v.map = q;
			f.Request(d, v);
			Verified(Attendre(true) && r.view == v && Same(r.flat, q == 3 ? c.height : c.orm, kOu[q], false),
					 "l'oeil d'une carte la montre a plat", NkTexChannel((uint32)q));
			Verified(Attendre(false) && r.view == v && r.flat.w == 128 &&
						 Same(r.flat, q == 3 ? fine.height : fine.orm, kOu[q], false) && r.object.w > 0,
					 "et la fine suit, la matiere reste sur l'objet", NkTexChannel((uint32)q));
		}
		v = NkTexView();
		v.node = d.FindNode("mur");
		f.Request(d, v);
		d.Compute(f.sizeThumbnail, c, nullptr, true);
		Verified(Attendre(true) && r.view == v && Same(r.flat, *d.evaluator.ImageOf(v.node), 0, false),
				 "l'oeil d'un noeud montre son image");
		Jouer(d, "pile retirer Voile\nretirer mur net=oui", "vignettes : le noeud vu s'en va");
		f.Request(d, v);
		Verified(Attendre(true) && r.error.Empty() && r.flat.w > 0, "le noeud vu est retire : la matiere revient");
		f.Stop();
		NkTexRenderWorker k; // le catalogue entier, sur son fil
		NkChrono t;
		k.CatalogThumbnails(96);
		uint32 i = 0, received = 0;
		NkTexPixels p;
		while (received < NkTexKindCount() && t.Elapsed().ToMilliseconds() < 60000.0)
			if (k.ReceiveKind(i, p)) {
				Verified(i == received && (p.w == 96) == !(NkString(NkTexKindAt(i).key) == NkString("image")),
						 "le catalogue arrive dans l'ordre", NkTexKindAt(i).key);
				++received;
			}
		Verified(received == NkTexKindCount(), "le catalogue est complet");
	}

	/// Deux cents commandes tirées au hasard : la matière reste calculable, la liste et les fils disent la même chose.
	void Marche() {
		NkTexDocument d;
		Jouer(d, kBase, "marche : la base");
		uint32 h = 12345u;
		auto De = [&](uint32 n) {
			h = h * 1664525u + 1013904223u;
			return (h >> 16) % n;
		};
		static const char *const kModes[] = {"normal", "multiplier", "ajouter", "superposer"};
		static const char *const kMasks[] = {"taches", "aretes", "creux", "relief", "occlusion", "damier", "aucun"};
		uint32 faites = 0;
		for (uint32 i = 0; i < 200; ++i) {
			NkVector<NkTexLayer> p;
			NkTexReadStack(d, p);
			const NkString n = NkString("\"C") + NkTexWriteNumber((float32)i) + NkString("\"");
			auto Un = [&]() {
				return NkString("\"") + (p.Size() ? p[De((uint32)p.Size())].name : NkString("rien")) + NkString("\"");
			};
			NkString l;
			switch (p.Size() < 2 ? 0u : p.Size() > 7 ? 9u : De(12)) {
				case 0:
					l = NkString("pile ajouter couleur ") + n + NkString(" couleur=#3060a0 opacite=0.5");
					break;
				case 1:
					l = NkString("pile ajouter motif ") + n +
						NkString(" motif=taches couleur=#804020 relief=0.2 rugosite=0.7");
					break;
				case 2:
					l = NkString("pile ajouter reglage ") + n +
						NkString(" filtre=niveaux canaux=couleur,relief noir=0.1");
					break;
				case 3:
					l = NkString("pile sur ") + Un() + NkString(" ") + Un();
					break;
				case 4:
					l = NkString("pile sous ") + Un() + NkString(" ") + Un();
					break;
				case 5:
					l = NkString(De(2) ? "pile monter " : "pile descendre ") + Un();
					break;
				case 6:
					l = NkString("pile dossier ") + Un() + NkString(De(3) ? " Boite" : " aucun");
					break;
				case 7:
					l = NkString("pile regler ") + Un() + NkString(" mode=") + NkString(kModes[De(4)]) +
						NkString(De(2) ? " visible=non" : " visible=oui canal.metal=oui");
					break;
				case 8:
					l = NkString("pile masque ") + Un() + NkString(" ") + NkString(kMasks[De(7)]);
					break;
				case 9:
					l = NkString("pile retirer ") + Un();
					break;
				case 10:
					l = NkString("pile dupliquer ") + Un();
					break;
				default:
					l = NkString("couche ") + NkString("c") + NkTexWriteNumber((float32)i) +
						NkString(" motif=aretes couleur=#a0a0a0 relief=0.1");
					break;
			}
			const NkString before = Text(d);
			NkString r;
			const bool ok = d.Execute(l.CStr(), r);
			faites += ok ? 1u : 0u;
			if (!ok)
				Verified(Text(d) == before, "marche : un refus ne change rien", (l + NkString(" : ") + r).CStr());
			NkTexReadStack(d, p);
			// la liste relue doit contenir chaque mélange de calque, et chaque calque tous ses fonds sous lui
			bool juste = true;
			for (usize k = 0; k < p.Size(); ++k)
				for (uint32 q = 0; q < NK_TEX_CHANNELS; ++q) {
					if (p[k].channels[q].node == graph::NK_NODE_INVALID)
						continue;
					const graph::NkLink *f = d.Graph().IncomingOf(p[k].channels[q].node, 0);
					for (usize z = k; z < p.Size() && f; ++z)
						juste = juste && f->fromNode != p[z].channels[q].node;
				}
			NkTexMaps c;
			const bool calc = d.Compute(16, c, &r);
			Verified(juste && calc, "marche : la liste et les fils s'accordent", (l + NkString(" : ") + r).CStr());
			if (i % 20 == 19) {
				NkTexDocument e;
				Verified(e.Read(Text(d).CStr(), &r) && Text(e) == Text(d) && Stack(e) == Stack(d),
						 "marche : le fichier rend la pile", r.CStr());
				SameMaps(d, e, "marche : le fichier rend l'image");
			}
		}
		char t[48];
		NkSnprintf(t, sizeof(t), "%u acceptees sur 200", faites);
		Verified(faites > 150u, "marche : les commandes passent", t);
	}
} // namespace

unsigned BenchStack(unsigned *cas) {
	Modes();
	Order();
	EyeAndFolder();
	Masks();
	Kinds();
	Refusal();
	Outils();
	Vignettes();
	Marche();
	if (cas)
		*cas = sCase;
	return sRed;
}
