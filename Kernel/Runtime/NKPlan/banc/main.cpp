/**
 * @file main.cpp
 * @brief NKPlanBanc : le banc du cœur de NKPlan (étape 1 : le format, les surfaces nettes, le contrôle « pieces »).
 * @details NKPlanBanc                      les bancs sur une maison INVENTÉE (jamais un plan réel) ; code 0 si tout passe
 *            NKPlanBanc --fichier <f.nkplan> [--ecrire <sortie.nkplan>]
 *                                            relit un plan, prouve son aller-retour, écrit ses surfaces nettes pièce par pièce
 *                                            et les écarts aux règles (pour comparer un plan à son dossier d'origine)
 *          Les contre-épreuves : NK_PLAN_MUTATION=<nom> (voir NkPlanMutation) doit rendre ce banc ROUGE
 *          (banc/contre_epreuves.sh).
 *          Découpé le 30/12/2026 (aucun fichier au-delà de 3 000 lignes) : ce fichier garde les aides communes, le mode
 *          fichier et main ; les bancs sont dans les morceaux NkPlanBench*.inl, inclus dans l'espace de noms anonyme.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanSurfaces.h"
#include "NKPlan/NkPlanRules.h"
#include "NKPlan/NkPlanDrawing.h"
#include "NKPlan/NkPlanModel.h"
#include "NKPlan/NkPlanElevations.h"
#include "NKPlan/NkPlanShapes.h" // (FORMES-2) les côtés d'une salle polygonale
#include "NKFileSystem/NkFile.h"
#include "NKPlatform/NkEnv.h"

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

using namespace nkentseu;
using namespace nkentseu::plan;

namespace {
	void Say(const NkString &s) {
		const NkString t = s + "\n";
#if defined(_WIN32)
		HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
		if (h == nullptr || h == INVALID_HANDLE_VALUE)
			return;
		DWORD written = 0;
		WriteFile(h, t.CStr(), static_cast<DWORD>(t.Length()), &written, nullptr);
#else
		const char *p = t.CStr();
		nk_size remaining = t.Length();
		while (remaining > 0) {
			const ssize_t n = write(1, p, remaining);
			if (n <= 0)
				return;
			p += n;
			remaining -= static_cast<nk_size>(n);
		}
#endif
	}

	int gOk = 0, gRed = 0;

	void Verdict(bool ok, const char *name, const NkString &detail) {
		if (ok)
			++gOk;
		else
			++gRed;
		Say(NkString(ok ? "OK     " : "ROUGE  ") + name + (detail.Empty() ? NkString() : NkString(" : ") + detail));
	}

	bool Contains(const NkString &s, const char *f) {
		const char *p = s.CStr();
		nk_size n = 0;
		while (f[n])
			++n;
		if (n == 0)
			return true;
		for (nk_size i = 0; i + n <= s.Length(); ++i) {
			nk_size k = 0;
			while (k < n && p[i + k] == f[k])
				++k;
			if (k == n)
				return true;
		}
		return false;
	}

	nk_size Length(const char *s) {
		nk_size n = 0;
		while (s[n])
			++n;
		return n;
	}

	NkString Integer(nk_int64 v) {
		return NkPlanNumberText(v * NK_PLAN_UNITS_PER_METER);
	}

	/// Un entier écrit chiffre par chiffre, pour les grands nombres (les volumes en 6 × demi-unités cubes) : Entier
	/// les multiplie par 10 000 et déborde au-delà de 9,2e14 (vu le 23/12 : « murs -840514407370955.1616 »).
	NkString Raw(nk_int64 v) {
		char t[24];
		int i = 23;
		t[i] = 0;
		const bool neg = v < 0;
		nk_uint64 u = neg ? static_cast<nk_uint64>(-(v + 1)) + 1u : static_cast<nk_uint64>(v);
		do {
			t[--i] = static_cast<char>('0' + static_cast<int>(u % 10u));
			u /= 10u;
		} while (u && i > 1);
		if (neg)
			t[--i] = '-';
		return NkString(t + i);
	}

	// ---------------------------------------------------------------------------------------------------------------
	// La maison INVENTÉE des bancs (terrain de 20 x 30 m, maison de 10 x 10 m). Rien d'un plan réel.
	// ---------------------------------------------------------------------------------------------------------------
	const char *kHouse =
		"nkplan 1\n"
		"# une maison inventée pour les bancs\n"
		"titre \"Maison d'exemple (inventée)\"\n"
		"etat \"ESQUISSE\"\n"
		"date \"23/12/2026\"\n"
		"terrain largeur 20 profondeur 30 rue 8 nord 12.5\n"
		"murs ext 0.2 int 0.12\n"
		"ouverts porche loggia terrasse vide galerie\n"
		"besoin chambres 1\n"
		"besoin surface_habitable 150\n"
		"regle chambre_min 10\n"
		"regle douche_min 3\n"
		"regle wc_min 1.5\n"
		"regle couloir 1.2\n"
		"regle blondel 0.6 0.64\n"
		"batiment maison \"La maison\" emprise 5 5 15 15\n"
		"  niveau rdc \"Rez-de-chaussée\" court \"Rez\" z 0 h 3\n"
		"    piece sejour sejour \"Séjour\" rect 5 5 11 13\n"
		"    piece ch chambre \"Chambre\" rect 11 5 15 9\n"
		"    piece sdb eau \"Salle\\nd'eau\" rect 11 9 13 13 chambre ch\n"
		"    piece wc eau \"WC\" rect 13 9 15 11 wc\n"
		"    piece deg circ \"Dégagement\" rect 13 11 15 13\n"
		"    piece ter terrasse \"Terrasse\" rect 5 13 15 15 etiquette 10 14 matiere pierre\n"
		"    porte battant entre sejour ch mur v pos 11 centre 7 largeur 0.9 vers ch charniere min\n"
		"    porte battant entre sejour dehors mur h pos 5 centre 8 largeur 1 vers sejour charniere max nom \"entrée "
		"\\\"famille\\\"\" cle\n"
		"    porte coulissante entre deg sdb mur v pos 13 centre 12 largeur 0.8\n"
		"    porte battant entre deg wc mur h pos 11 centre 14 largeur 0.7 vers wc charniere min\n"
		"    porte baie entre sejour ter mur h pos 13 centre 8 largeur 2.4 public\n"
		"    fenetre ch mur v pos 15 centre 7 largeur 1.4 allege 0.9 hauteur 1.2 vers dehors nom \"fenêtre de la "
		"chambre\"\n"
		"    fenetre sejour mur v pos 5 centre 9 largeur 2 allege 0.4 hauteur 1.8 vers dehors\n"
		// (23/12) des fenêtres au sud et aux étages : une maison de trois niveaux sans fenêtres n'était pas crédible
		// (vu sur le rendu de la maquette dans NKCraft)
		"    fenetre sejour mur h pos 5 centre 6.2 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre ch mur h pos 5 centre 13 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    cote 5 5 15 5 decalage -1\n"
		"    cote 5 5 5 15 decalage -1.25 \"10,00\"\n"
		"  niveau r1 \"Étage\" court \"Étage\" z 3 h 2.8\n"
		"    piece bur bureau \"Bureau\" rect 5 5 10 13\n"
		"    piece salon sejour \"Salon\" rect 10 5 15 13\n"
		"    piece bal1 terrasse \"Balcon ouest\" rect 5 13 10 14 courbe balcon\n"
		"    piece bal2 terrasse \"Balcon est\" rect 10 13 15 14 muet\n"
		"    sans_mur bur salon\n"
		"    muret bal1 bal2\n"
		"    plein bal1 v 5\n"
		"    porte baie entre bur bal1 mur h pos 13 centre 7.5 largeur 2\n"
		"    porte baie entre salon bal2 mur h pos 13 centre 12.5 largeur 2\n"
		"    fenetre bur mur h pos 5 centre 7.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre bur mur v pos 5 centre 9 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre salon mur h pos 5 centre 12.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre salon mur v pos 15 centre 9 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"  niveau r2 \"Appartements\" court \"Appart.\" z 5.8 h 2.8\n"
		"    piece a_sej sejour \"Logement A\" rect 5 5 10 13 logement A\n"
		"    piece b_sej sejour \"Logement B\" rect 10 5 15 13 logement B\n"
		"    piece gal galerie \"Galerie\" rect 5 13 15 14 logement commun\n"
		"    porte battant entre a_sej gal mur h pos 13 centre 7.5 largeur 0.9 vers a_sej charniere min\n"
		"    porte battant entre b_sej gal mur h pos 13 centre 12.5 largeur 0.9 vers b_sej charniere max\n"
		"    fenetre a_sej mur h pos 5 centre 7.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre a_sej mur v pos 5 centre 9 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre b_sej mur h pos 5 centre 12.5 largeur 1.6 allege 0.9 hauteur 1.3 vers dehors\n"
		"    fenetre b_sej mur v pos 15 centre 9 largeur 1.2 allege 0.9 hauteur 1.3 vers dehors\n";

	/// Une surface attendue, CALCULÉE À LA MAIN (voir le détail de chaque ligne), en dix-millièmes de mètre par côté.
	struct NkExpected {
			const char *level, *room;
			nk_int64 width, depth; ///< le rectangle net, en dix-millièmes de mètre
	};

	// Murs 0,20 (demi 0,10) et cloisons 0,12 (demi 0,06) :
	//  sejour [5,11]x[5,13] : mur à gauche, en bas, en haut (terrasse ouverte) ; cloison à droite -> 5,84 x 7,80
	//  ch     [11,15]x[5,9] : cloison à gauche et en haut, murs à droite et en bas           -> 3,84 x 3,84
	//  sdb    [11,13]x[9,13]: cloisons à gauche, à droite, en bas ; mur en haut (terrasse)   -> 1,88 x 3,84
	//  wc     [13,15]x[9,11]: cloisons à gauche, en bas, en haut ; mur à droite             -> 1,84 x 1,88
	//  deg    [13,15]x[11,13]: cloison à gauche et en bas ; murs à droite et en haut        -> 1,84 x 1,84
	//  ter    [5,15]x[13,15]: ouverte ; seul le mur côté maison (0,10) la mord              -> 10,00 x 1,90
	//  bur et salon (sans_mur entre eux) : murs à gauche ou à droite, en bas, en haut      -> 4,90 x 7,80 chacun
	//  bal1 [5,10]x[13,14] : plein à gauche (0,10), muret à droite (0,10), mur en bas      -> 4,80 x 0,90
	//  bal2 [10,15]x[13,14]: muret à gauche (0,10), mur en bas, ouvert ailleurs              -> 4,90 x 0,90
	//  a_sej et b_sej (logements A et B) : entre eux un MUR (0,10 de chaque côté), pas une cloison -> 4,80 x 7,80
	//  gal [5,15]x[13,14] : « galerie » déclarée ouverte ; seul le mur côté logements la mord      -> 10,00 x 0,90
	const NkExpected kExpected[] = {
		{"rdc", "sejour", 58400, 78000}, {"rdc", "ch", 38400, 38400},	{"rdc", "sdb", 18800, 38400},
		{"rdc", "wc", 18400, 18800},	 {"rdc", "deg", 18400, 18400},	{"rdc", "ter", 100000, 19000},
		{"r1", "bur", 49000, 78000},	 {"r1", "salon", 49000, 78000}, {"r1", "bal1", 48000, 9000},
		{"r1", "bal2", 49000, 9000},	 {"r2", "a_sej", 48000, 78000}, {"r2", "b_sej", 48000, 78000},
		{"r2", "gal", 100000, 9000},
	};

	bool ReadText(const char *text, NkPlanDocument &doc, NkPlanError &err) {
		return NkPlanRead(text, Length(text), doc, err);
	}

	const NkPlanLevel *Level(const NkPlanDocument &doc, const char *id) {
		for (nk_size b = 0; b < doc.buildings.Size(); ++b)
			for (nk_size n = 0; n < doc.buildings[b].levels.Size(); ++n)
				if (doc.buildings[b].levels[n].id == id)
					return &doc.buildings[b].levels[n];
		return nullptr;
	}

#include "NkPlanBenchFormat.inl"        // 1 à 4 : l'aller-retour du format, les refus, les surfaces, le contrôle « pieces »
#include "NkPlanBenchDrawing.inl"       // 5 : le dessin 2D relu
#include "NkPlanBenchModel.inl"         // 6 : la maquette 3D (OBJ relu), la version 2 du format, les usages
#include "NkPlanBenchViews.inl"         // 7 : les façades et les coupes relues
#include "NkPlanBenchShapeMeasures.inl" // 8 : les mesures de la maison aux formes (tour ronde, coupole...)
#include "NkPlanBenchShapes.inl"        // 8 : le banc des formes

	// ---------------------------------------------------------------------------------------------------------------
	// Le mode fichier : un plan réel, relu, réécrit, mesuré (ses chiffres ne vont dans aucun banc livré)
	// ---------------------------------------------------------------------------------------------------------------
	int FileMode(const char *path, const char *output, const char *drawing, const char *model) {
		NkPlanDocument d, d2;
		NkPlanError e;
		if (!NkPlanReadFile(path, d, e)) {
			Say(NkString("REFUS ") + e.message);
			return 2;
		}
		int rc = 0;
		const NkString t1 = NkPlanWrite(d);
		NkString ou;
		const bool reread = NkPlanRead(t1.CStr(), t1.Length(), d2, e);
		const bool equal = reread && NkPlanEqual(d, d2, ou);
		const bool stable = reread && NkPlanWrite(d2) == t1;
		Say(NkString(equal && stable ? "ALLER-RETOUR OK" : "ALLER-RETOUR ROUGE") +
			(ou.Empty() ? NkString() : NkString(" (") + ou + ")"));
		if (!(equal && stable))
			rc = 1;
		// le texte canonique est-il celui du fichier ?
		const NkVector<nk_uint8> raw = NkFile::ReadAllBytes(path);
		bool identical = raw.Size() == t1.Length();
		for (nk_size i = 0; identical && i < raw.Size(); ++i)
			identical = static_cast<char>(raw[i]) == t1.CStr()[i];
		Say(NkString("FORME CANONIQUE ") + (identical ? "oui (le fichier est exactement ce que NKPlan écrit)" : "non"));
		for (nk_size b = 0; b < d.buildings.Size(); ++b)
			for (nk_size in = 0; in < d.buildings[b].levels.Size(); ++in) {
				const NkPlanLevel &n = d.buildings[b].levels[in];
				NkVector<nk_int64> S;
				NkPlanSurfaces(d, n, S);
				for (nk_size i = 0; i < n.rooms.Size(); ++i)
					Say(NkString("surface ") + n.id + " " + n.rooms[i].id + " " + NkPlanQuartersText(S[i]));
			}
		NkVector<NkPlanDeviation> E;
		NkString summary;
		NkPlanCheckRooms(d, E, summary);
		for (nk_size i = 0; i < E.Size(); ++i)
			Say(NkString("ECART ") + E[i].rule + " " + E[i].sentence);
		Say(NkString(E.Empty() ? "REGLES OK " : "REGLES ROUGE ") + summary);
		if (output) {
			const bool ok = NkPlanWriteFile(output, d);
			Say(NkString(ok ? "ECRIT " : "ECRITURE IMPOSSIBLE ") + output);
			if (!ok)
				rc = 1;
		}
		if (drawing) {
			NkString detail;
			nk_size read = 0;
			const bool ok = CheckDrawing(d, detail, read);
			Say(NkString(ok ? "DESSIN OK " : "DESSIN ROUGE ") + Integer(static_cast<nk_int64>(read)) +
				" surfaces écrites relues" +
				(ok ? NkString(", égales aux surfaces calculées") : NkString(" ; écarts :") + detail));
			// (23/12) les façades et les coupes du dossier, relues
			NkPlanModel mv;
			NkPlanBuildModel(d, mv);
			NkString dv, survey;
			const bool okV = CheckViews(d, mv, NkPlanModelObj(d, mv), dv, survey);
			Say(NkString(okV ? "VUES OK " : "VUES ROUGE ") + survey +
				(okV ? NkString(" ; hauteurs = plan et OBJ, ouvertures = plan") : NkString(" ; écarts :") + dv));
			if (!okV)
				rc = 1;
			const NkString h = NkPlanHtmlDrawingSet(d);
			NkVector<nk_uint8> o;
			o.Resize(h.Length());
			for (nk_size i = 0; i < h.Length(); ++i)
				o[i] = static_cast<nk_uint8>(h.CStr()[i]);
			const bool writes = NkFile::WriteAllBytes(drawing, o);
			Say(NkString(writes ? "DOSSIER HTML " : "DOSSIER HTML IMPOSSIBLE ") + drawing);
			if (!ok || !writes)
				rc = 1;
		}
		if (model) {
			NkPlanModel m;
			NkPlanBuildModel(d, m);
			const NkString obj = NkPlanModelObj(d, m, (BaseName(model) + ".mtl").CStr());
			NkString detail, materials;
			nk_int64 total6 = 0;
			const bool ok = CheckModel(d, m, obj, detail, total6);
			DistinctMaterials(m, materials);
			Say(NkString(ok ? "MAQUETTE OK " : "MAQUETTE ROUGE ") + Integer(static_cast<nk_int64>(m.boxes.Size())) +
				" boîtes, " + Integer(m.openings) + " ouvertures percées (par niveau dans l'OBJ : " + openingsPerLevel +
				Integer(m.glazings) + " vitrages)" +
				(ok ? NkString(" ; murs = calcul à chaque niveau ; maillage fermé ; façades sans rainure, aucun toit "
							   "ouvert ; ") +
						  materials
					: NkString(" ; écarts :") + detail));
			for (nk_size i = 0; i < m.unplacedOpenings.Size(); ++i)
				Say(NkString("SANS MUR ") + m.unplacedOpenings[i]);
			const bool e1 = WriteText((NkString(model) + ".obj").CStr(), obj);
			const bool e2 = WriteText((NkString(model) + "_vues.html").CStr(), NkPlanModelViews(d, m));
			const bool e3 = WriteText((NkString(model) + ".mtl").CStr(), NkPlanModelMtl(m));
			Say(NkString(e1 && e2 && e3 ? "MAQUETTE ECRITE " : "MAQUETTE IMPOSSIBLE ") + model + ".obj (et .mtl)");
			if (!ok || !e1 || !e2 || !e3)
				rc = 1;
		}
		return rc;
	}
} // namespace

int main(int argc, char **argv) {
	const char *file = nullptr, *output = nullptr, *drawing = nullptr, *model = nullptr;
	for (int i = 1; i + 1 < argc; ++i) {
		const NkString a(argv[i]);
		if (a == "--fichier")
			file = argv[++i];
		else if (a == "--ecrire")
			output = argv[++i];
		else if (a == "--dessin")
			drawing = argv[++i];
		else if (a == "--maquette") // `--maquette <base>` : <base>.obj et <base>_vues.html
			model = argv[++i];
	}
	if (file)
		return FileMode(file, output, drawing, model);
	Say("NKPlanBanc : le format .nkplan, les surfaces nettes, le contrôle « pieces » (maison inventée)");
	BenchRoundTrip();
	BenchRejections();
	BenchSurfaces();
	BenchRules();
	BenchDrawing();
	BenchModel();
	BenchViews();
	BenchVersion2();
	BenchWallHeight();
	BenchUses();
	BenchShapes();
	Say(NkString("BILAN : ") + Integer(gOk) + " OK, " + Integer(gRed) + " ROUGE");
	return gRed == 0 ? 0 : 1;
}
