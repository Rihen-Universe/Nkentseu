/**
 * @file structure_main.cpp
 * @brief NKPlanStructureBanc : le banc du modèle de structure et de la descente de charges (28/12/2026).
 * @details Chaque calcul se juge contre un cas d'école dont la solution est connue de tout cours de résistance des
 *          matériaux (poutre sur deux appuis, dalle carrée, charges équivalentes du trapèze et du triangle, surfaces
 *          d'influence), sur des plans INVENTÉS écrits ici, puis contre un calcul indépendant de l'exemple livré
 *          (banc/structure_witness.py).
 *
 *          À lancer depuis la racine du dépôt :
 *            Build/Bin/<config>-<système>/NKPlan/NKPlanStructureBanc        le banc (code 0 : tout est vert)
 *            ... NKPlanStructureBanc --releve <plan.nkplan> <batiment>      le relevé texte d'un bâtiment
 *            ... NKPlanStructureBanc --note <plan.nkplan> <sortie.html>     la note de descente de charges
 *          Contre-épreuves : NK_PLAN_STRUCTURE_MUTATION (banc/structure_counter_tests.sh), chacune doit rougir.
 * @note NKPlan prépare et vérifie. Pour construire, une note de calcul signée par un ingénieur structure reste
 *       nécessaire.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPlan/NkPlanDocument.h"
#include "NKPlan/NkPlanStructure.h"
#include "NKPlan/NkPlanLoads.h"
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

	/// Écrit une ligne sur la sortie standard, sans bibliothèque standard.
	void Say(const NkString &line) {
		const NkString text = line + "\n";
#if defined(_WIN32)
		HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
		if (handle == nullptr || handle == INVALID_HANDLE_VALUE) {
			return;
		}
		DWORD written = 0;
		WriteFile(handle, text.CStr(), static_cast<DWORD>(text.Length()), &written, nullptr);
#else
		const char *cursor = text.CStr();
		nk_size left = text.Length();
		while (left > 0) {
			const ssize_t count = write(1, cursor, left);
			if (count <= 0) {
				return;
			}
			cursor += count;
			left -= static_cast<nk_size>(count);
		}
#endif
	}

	int gOk = 0;
	int gRed = 0;

	/// Un verdict : une ligne « OK » ou « ROUGE », avec son détail.
	void Verdict(bool ok, const char *name, const NkString &detail) {
		if (ok) {
			++gOk;
		} else {
			++gRed;
		}
		NkString line(ok ? "OK     " : "ROUGE  ");
		line += name;
		if (!detail.Empty()) {
			line += " : ";
			line += detail;
		}
		Say(line);
	}

	/// Deux forces sont égales à « tolerance » newtons près.
	bool Near(nk_float64 a, nk_float64 b, nk_float64 tolerance) {
		const nk_float64 gap = a > b ? a - b : b - a;
		return gap <= tolerance;
	}

	/// Des mètres entiers ou demi-entiers, en unités du plan.
	nk_int64 Units(nk_float64 meters) {
		return static_cast<nk_int64>(meters * static_cast<nk_float64>(NK_PLAN_UNITS_PER_METER) + 0.5);
	}

	/// Le texte « obtenu / attendu » d'une force, en newtons.
	NkString Pair(nk_float64 got, nk_float64 wanted) {
		return NkPlanNewtonText(got) + " N (attendu " + NkPlanNewtonText(wanted) + ")";
	}

	/// Le sous-texte « needle » est dans « text ».
	bool Contains(const NkString &text, const char *needle) {
		const char *p = text.CStr();
		nk_size n = 0;
		while (needle[n] != 0) {
			++n;
		}
		if (n == 0) {
			return true;
		}
		for (nk_size i = 0; i + n <= text.Length(); ++i) {
			nk_size k = 0;
			while (k < n && p[i + k] == needle[k]) {
				++k;
			}
			if (k == n) {
				return true;
			}
		}
		return false;
	}

	/// Le nombre de fois où « needle » est dans « text ».
	nk_int32 Count(const NkString &text, const char *needle) {
		const char *p = text.CStr();
		nk_size n = 0;
		while (needle[n] != 0) {
			++n;
		}
		nk_int32 found = 0;
		for (nk_size i = 0; n > 0 && i + n <= text.Length(); ++i) {
			nk_size k = 0;
			while (k < n && p[i + k] == needle[k]) {
				++k;
			}
			if (k == n) {
				++found;
			}
		}
		return found;
	}

	/// Un plan lu, le modèle et la descente de charges d'un de ses bâtiments.
	struct Case {
			NkPlanDocument doc;
			NkPlanStructure structure;
			NkPlanLoadSettings settings;
			NkPlanLoadResult result;
			bool read = false;
	};

	/// Calcule un bâtiment d'un plan déjà lu.
	void Compute(Case &c, nk_size building) {
		NkPlanReadLoadSettings(c.doc, c.settings);
		NkPlanBuildStructure(c.doc, c.doc.buildings[building], c.structure);
		NkPlanLoadTakedown(c.doc, c.structure, c.settings, c.result);
	}

	/// Lit un plan écrit dans le banc et calcule son premier bâtiment.
	void Load(Case &c, const char *name, const char *text) {
		nk_size length = 0;
		while (text[length] != 0) {
			++length;
		}
		NkPlanError error;
		c.read = NkPlanRead(text, length, c.doc, error);
		if (!c.read) {
			Verdict(false, name, NkString("plan du banc refusé : ") + error.message);
			return;
		}
		Compute(c, 0);
	}

	/// La travée d'un plan qui commence au point donné, sur la ligne donnée ; -1 si elle n'existe pas.
	nk_int32 BeamAt(const Case &c, nk_int32 plane, NkPlanOrientation orientation, nk_float64 pos, nk_float64 start) {
		for (nk_size b = 0; b < c.structure.beams.Size(); ++b) {
			const NkPlanStructBeam &beam = c.structure.beams[b];
			if (beam.plane == plane && beam.orientation == orientation && beam.pos == Units(pos) &&
				beam.a == Units(start)) {
				return static_cast<nk_int32>(b);
			}
		}
		return -1;
	}

	/// La semelle au point donné ; -1 si elle n'existe pas.
	nk_int32 FootingAt(const Case &c, nk_float64 x, nk_float64 y) {
		for (nk_size f = 0; f < c.structure.footings.Size(); ++f) {
			if (c.structure.footings[f].p.x == Units(x) && c.structure.footings[f].p.y == Units(y)) {
				return static_cast<nk_int32>(f);
			}
		}
		return -1;
	}

	/// E5 : la somme des semelles égale la somme des charges appliquées, en G et en Q, à 1e-9 près en relatif.
	void CheckBalance(const Case &c, const char *name) {
		const nk_float64 toleranceG = 1e-9 * c.result.applied.g + 1e-6;
		const nk_float64 toleranceQ = 1e-9 * c.result.applied.q + 1e-6;
		const bool ok = Near(c.result.footingSum.g, c.result.applied.g, toleranceG) &&
						Near(c.result.footingSum.q, c.result.applied.q, toleranceQ);
		Verdict(ok, name,
				NkString("semelles G ") + Pair(c.result.footingSum.g, c.result.applied.g) + ", Q " +
					Pair(c.result.footingSum.q, c.result.applied.q));
	}

// Les réglages qui ne laissent que la dalle : 5 kN/m2 de charge permanente partout (0,20 m de béton), aucun mur,
// aucun poids propre de poutre ni de poteau. Les solutions des cas d'école se calculent alors de tête.
#define NK_BENCH_SLAB_ONLY                                                                                             \
	"regle maconnerie_poids 0\nregle enduit_poids 0\nregle poutre_largeur 0\nregle poteau_cote 0\n"                    \
	"regle dalle_ep 0.2\nregle sol_revetement 0\nregle toiture_revetement 0\n"

#define NK_BENCH_HEAD                                                                                                  \
	"nkplan 3\ntitre \"Cas du banc (inventé)\"\netat \"BANC\"\ndate \"28/12/2026\"\nmurs ext 0.2 int 0.12\n"

	/// E1 : une pièce de 6 x 2 m, alpha 0,33 : la dalle porte dans un seul sens ; chaque grande poutre reçoit la
	/// moitié de la charge et rend q L / 2 à chaque bout (poutre sur deux appuis, charge uniforme).
	void BenchOneWay() {
		Case c;
		Load(
			c, "e1_plan",
			NK_BENCH_HEAD NK_BENCH_SLAB_ONLY
			"batiment b \"Banc\"\n  niveau n0 \"Niveau\" court \"N\" z 0 h 3\n    piece a sejour \"A\" rect 0 0 6 2\n");
		if (!c.read) {
			return;
		}
		const nk_int32 longBeam = BeamAt(c, 1, NkPlanOrientation::NK_PlanOrientation_H, 0.0, 0.0);
		const nk_int32 shortBeam = BeamAt(c, 1, NkPlanOrientation::NK_PlanOrientation_V, 0.0, 0.0);
		if (longBeam < 0 || shortBeam < 0) {
			Verdict(false, "e1_poutres", NkString("les poutres du plan 1 sont introuvables"));
			return;
		}
		const NkPlanBeamLoad &loaded = c.result.beams[static_cast<nk_size>(longBeam)];
		const NkPlanBeamLoad &idle = c.result.beams[static_cast<nk_size>(shortBeam)];
		Verdict(!c.result.panels[0].twoWay, "e1_un_seul_sens", NkString("alpha 0,33 sous le seuil 0,40"));
		Verdict(Near(loaded.slab.g, 30000.0, 0.5), "e1_grande_poutre", Pair(loaded.slab.g, 30000.0));
		Verdict(Near(loaded.reactionA.g, 15000.0, 0.5) && Near(loaded.reactionB.g, 15000.0, 0.5),
				"e1_reactions_qL_sur_2", Pair(loaded.reactionA.g, 15000.0));
		Verdict(Near(idle.slab.g, 0.0, 0.5), "e1_petite_poutre_libre", Pair(idle.slab.g, 0.0));
		Verdict(Near(c.result.applied.g, 60000.0, 0.5) && Near(c.result.applied.q, 12000.0, 0.5), "e1_total",
				NkString("G ") + Pair(c.result.applied.g, 60000.0) + ", Q " + Pair(c.result.applied.q, 12000.0));
		CheckBalance(c, "e5_equilibre_e1");
	}

	/// E2 : une dalle carrée de 4 x 4 m : chaque bord reçoit le quart de la charge, chaque angle le quart.
	void BenchSquare() {
		Case c;
		Load(
			c, "e2_plan",
			NK_BENCH_HEAD NK_BENCH_SLAB_ONLY
			"batiment b \"Banc\"\n  niveau n0 \"Niveau\" court \"N\" z 0 h 3\n    piece a sejour \"A\" rect 0 0 4 4\n");
		if (!c.read) {
			return;
		}
		bool quarter = c.structure.beams.Size() >= 4;
		for (nk_size b = 0; b < c.structure.beams.Size(); ++b) {
			if (c.structure.beams[b].plane == 1 && !Near(c.result.beams[b].slab.g, 20000.0, 0.5)) {
				quarter = false;
			}
		}
		Verdict(quarter, "e2_un_quart_par_bord", NkString("80 kN sur quatre bords, 20 kN chacun"));
		const nk_int32 corner = FootingAt(c, 0.0, 0.0);
		const nk_float64 got = corner >= 0 ? c.result.footings[static_cast<nk_size>(corner)].load.g : -1.0;
		Verdict(Near(got, 20000.0, 0.5), "e2_un_quart_par_angle", Pair(got, 20000.0));
		CheckBalance(c, "e5_equilibre_e2");
	}

	/// E3 : une dalle de 4 x 6 m : le grand bord reçoit p lx / 2 (1 - alpha / 2) ly = 40 kN, le petit p lx / 4 lx =
	/// 20 kN (charges équivalentes du trapèze et du triangle).
	void BenchTrapezoid() {
		Case c;
		Load(
			c, "e3_plan",
			NK_BENCH_HEAD NK_BENCH_SLAB_ONLY
			"batiment b \"Banc\"\n  niveau n0 \"Niveau\" court \"N\" z 0 h 3\n    piece a sejour \"A\" rect 0 0 4 6\n");
		if (!c.read) {
			return;
		}
		const nk_int32 longBeam = BeamAt(c, 1, NkPlanOrientation::NK_PlanOrientation_V, 0.0, 0.0);
		const nk_int32 shortBeam = BeamAt(c, 1, NkPlanOrientation::NK_PlanOrientation_H, 0.0, 0.0);
		if (longBeam < 0 || shortBeam < 0) {
			Verdict(false, "e3_poutres", NkString("les poutres du plan 1 sont introuvables"));
			return;
		}
		const nk_float64 trapezoid = c.result.beams[static_cast<nk_size>(longBeam)].slab.g;
		const nk_float64 triangle = c.result.beams[static_cast<nk_size>(shortBeam)].slab.g;
		Verdict(Near(trapezoid, 40000.0, 0.5), "e3_trapeze", Pair(trapezoid, 40000.0));
		Verdict(Near(triangle, 20000.0, 0.5), "e3_triangle", Pair(triangle, 20000.0));
		CheckBalance(c, "e5_equilibre_e3");
	}

	/// E3 bis : un bord coupé par un noeud. La pièce A (4 x 6) et la pièce B (4 x 3) partagent la ligne x = 4 ; la
	/// travée de y = 0 à y = 3 porte un bout du trapèze de A (20 kN, dont 12,778 kN vont en y = 3) et le triangle de B
	/// (11,25 kN, la moitié à chaque bout) : les deux réactions ne sont pas égales.
	void BenchSplitEdge() {
		Case c;
		Load(c, "e3b_plan",
			 NK_BENCH_HEAD NK_BENCH_SLAB_ONLY
			 "batiment b \"Banc\"\n  niveau n0 \"Niveau\" court \"N\" z 0 h 3\n"
			 "    piece a sejour \"A\" rect 0 0 4 6\n    piece b chambre \"B\" rect 4 0 8 3\n");
		if (!c.read) {
			return;
		}
		const nk_int32 beam = BeamAt(c, 1, NkPlanOrientation::NK_PlanOrientation_V, 4.0, 0.0);
		if (beam < 0) {
			Verdict(false, "e3b_travee", NkString("la travée x = 4, y de 0 à 3, est introuvable"));
			return;
		}
		const NkPlanBeamLoad &load = c.result.beams[static_cast<nk_size>(beam)];
		Verdict(c.structure.beams[static_cast<nk_size>(beam)].b == Units(3.0), "e3b_coupee_au_noeud",
				NkString("la travée s'arrête en y = 3"));
		Verdict(Near(load.slab.g, 31250.0, 0.5), "e3b_charge", Pair(load.slab.g, 31250.0));
		Verdict(Near(load.reactionA.g, 12847.2, 0.5), "e3b_reaction_debut", Pair(load.reactionA.g, 12847.2));
		Verdict(Near(load.reactionB.g, 18402.8, 0.5), "e3b_reaction_fin", Pair(load.reactionB.g, 18402.8));
		CheckBalance(c, "e5_equilibre_e3b");
	}

	/// E4 et E10 : quatre pièces de 4 x 5 m en deux rangées, deux niveaux. Sous le plancher, le poteau central reçoit
	/// lx x ly = 20 m2, un poteau de rive 10 m2, un poteau d'angle 5 m2 (surfaces d'influence). La chambre B a sa
	/// charge d'exploitation écrite dans le plan (2 kN/m2).
	void BenchInfluence() {
		Case c;
		Load(c, "e4_plan",
			 NK_BENCH_HEAD NK_BENCH_SLAB_ONLY
			 "regle charge_chambre 2\n"
			 "batiment b \"Banc\"\n"
			 "  niveau n0 \"Bas\" court \"B\" z 0 h 3\n"
			 "    piece a sejour \"A\" rect 0 0 4 5\n    piece b sejour \"B\" rect 4 0 8 5\n"
			 "    piece c sejour \"C\" rect 0 5 4 10\n    piece d sejour \"D\" rect 4 5 8 10\n"
			 "  niveau n1 \"Haut\" court \"H\" z 3 h 3\n"
			 "    piece a sejour \"A\" rect 0 0 4 5\n    piece b chambre \"B\" rect 4 0 8 5\n"
			 "    piece c sejour \"C\" rect 0 5 4 10\n    piece d sejour \"D\" rect 4 5 8 10\n");
		if (!c.read) {
			return;
		}
		const nk_int32 center = NkPlanStructNodeAt(c.structure, 1, Units(4.0), Units(5.0));
		const nk_int32 edge = NkPlanStructNodeAt(c.structure, 1, Units(0.0), Units(5.0));
		const nk_int32 corner = NkPlanStructNodeAt(c.structure, 1, Units(0.0), Units(10.0));
		if (center < 0 || edge < 0 || corner < 0) {
			Verdict(false, "e4_noeuds", NkString("les noeuds du plan 1 sont introuvables"));
			return;
		}
		const nk_float64 centerG = c.result.nodes[static_cast<nk_size>(center)].g;
		const nk_float64 edgeG = c.result.nodes[static_cast<nk_size>(edge)].g;
		const nk_float64 cornerG = c.result.nodes[static_cast<nk_size>(corner)].g;
		Verdict(Near(centerG, 100000.0, 0.5), "e4_poteau_central", Pair(centerG, 100000.0));
		Verdict(Near(edgeG, 50000.0, 0.5), "e4_poteau_de_rive", Pair(edgeG, 50000.0));
		Verdict(Near(cornerG, 25000.0, 0.5), "e4_poteau_d_angle", Pair(cornerG, 25000.0));
		// la semelle centrale : deux plans de 100 kN en G ; en Q, le plancher (3 pièces à 1,5 et une à 2, 5 m2
		// chacune : 32,5 kN) et la toiture (20 m2 à 1,0 : 20 kN)
		const nk_int32 footing = FootingAt(c, 4.0, 5.0);
		const nk_float64 footingG = footing >= 0 ? c.result.footings[static_cast<nk_size>(footing)].load.g : -1.0;
		const nk_float64 footingQ = footing >= 0 ? c.result.footings[static_cast<nk_size>(footing)].load.q : -1.0;
		Verdict(Near(footingG, 200000.0, 0.5), "e4_semelle_centrale_G", Pair(footingG, 200000.0));
		Verdict(Near(footingQ, 52500.0, 0.5), "e4_semelle_centrale_Q", Pair(footingQ, 52500.0));

		// E10 : le réglage du plan ne touche que la chambre, et la note le dit
		nk_float64 livingQ = -1.0;
		nk_float64 bedroomQ = -1.0;
		for (nk_size i = 0; i < c.structure.panels.Size(); ++i) {
			if (c.structure.panels[i].plane != 1) {
				continue;
			}
			if (c.structure.panels[i].room == "a") {
				livingQ = c.result.panels[i].total.q;
			}
			if (c.structure.panels[i].room == "b") {
				bedroomQ = c.result.panels[i].total.q;
			}
		}
		Verdict(Near(bedroomQ, 40000.0, 0.5), "e10_reglage_de_la_chambre", Pair(bedroomQ, 40000.0));
		Verdict(Near(livingQ, 30000.0, 0.5), "e10_sejour_inchange", Pair(livingQ, 30000.0));
		bool said = false;
		for (nk_size i = 0; i < c.result.remarks.Size(); ++i) {
			if (Contains(c.result.remarks[i], "chambre") && Contains(c.result.remarks[i], "plan")) {
				said = true;
			}
		}
		Verdict(said, "e10_source_dite", NkString("la remarque dit que la charge de la chambre vient du plan"));
		CheckBalance(c, "e5_equilibre_e4");
	}

	/// E5 et E6, réglages par défaut : une pièce de 4 x 4 m, un niveau de 3 m. À la main : dalle de toiture
	/// 16 x (25 x 0,15 + 1,5) = 84 kN ; murs 16 m x (13,5 x 0,20 + 0,54) x 3 = 155,52 kN ; poutres 4 x 25 x 0,20 x
	/// (0,40 - 0,15) x 4 = 20 kN ; longrines 4 x 25 x 0,20 x 0,40 x 4 = 32 kN ; poteaux 4 x 25 x 0,04 x 3 = 12 kN ;
	/// total 303,52 kN, soit 75,88 kN par semelle ; Q = 16 x 1,0 = 16 kN, soit 4 kN par semelle.
	void BenchDefaults() {
		Case c;
		Load(
			c, "e5_plan",
			NK_BENCH_HEAD
			"batiment b \"Banc\"\n  niveau n0 \"Niveau\" court \"N\" z 0 h 3\n    piece a sejour \"A\" rect 0 0 4 4\n");
		if (!c.read) {
			return;
		}
		Verdict(Near(c.result.applied.g, 303520.0, 0.5), "e5_total_a_la_main_G", Pair(c.result.applied.g, 303520.0));
		Verdict(Near(c.result.applied.q, 16000.0, 0.5), "e5_total_a_la_main_Q", Pair(c.result.applied.q, 16000.0));
		const nk_int32 footing = FootingAt(c, 4.0, 4.0);
		if (footing < 0) {
			Verdict(false, "e5_semelle", NkString("la semelle (4 ; 4) est introuvable"));
			return;
		}
		const NkPlanSupportLoad &load = c.result.footings[static_cast<nk_size>(footing)];
		Verdict(Near(load.load.g, 75880.0, 0.5), "e5_semelle_G", Pair(load.load.g, 75880.0));
		Verdict(Near(load.load.q, 4000.0, 0.5), "e5_semelle_Q", Pair(load.load.q, 4000.0));
		Verdict(Near(load.sls, 79880.0, 0.5), "e6_els_G_plus_Q", Pair(load.sls, 79880.0));
		Verdict(Near(load.uls, 108438.0, 0.5), "e6_elu_1_35_G_plus_1_5_Q", Pair(load.uls, 108438.0));
		CheckBalance(c, "e5_equilibre_defauts");
	}

	/// E7 : trois niveaux, le dernier en retrait (6 m au lieu de 8). Les poteaux qui portent son bord, en x = 6,
	/// traversent le niveau du milieu, puis celui du bas sans y porter de poutre : deux poteaux de continuité, qui
	/// arrivent chacun sur une semelle.
	void BenchContinuity() {
		Case c;
		Load(c, "e7_plan",
			 NK_BENCH_HEAD "batiment b \"Banc\"\n"
						   "  niveau n0 \"Bas\" court \"B\" z 0 h 3\n    piece a sejour \"A\" rect 0 0 8 4\n"
						   "  niveau n1 \"Milieu\" court \"M\" z 3 h 3\n    piece a sejour \"A\" rect 0 0 8 4\n"
						   "  niveau n2 \"Haut\" court \"H\" z 6 h 3\n    piece c sejour \"C\" rect 0 0 6 4\n");
		if (!c.read) {
			return;
		}
		nk_int32 continuity = 0;
		for (nk_size i = 0; i < c.structure.columns.Size(); ++i) {
			if (c.structure.columns[i].continuity) {
				++continuity;
			}
		}
		Verdict(continuity == 2, "e7_deux_poteaux_de_continuite",
				NkPlanNewtonText(static_cast<nk_float64>(continuity)) + " trouvés");
		Verdict(c.structure.remarks.Size() == 2, "e7_signales",
				NkPlanNewtonText(static_cast<nk_float64>(c.structure.remarks.Size())) + " remarques");
		const nk_int32 footing = FootingAt(c, 6.0, 0.0);
		const nk_float64 got = footing >= 0 ? c.result.footings[static_cast<nk_size>(footing)].load.g : -1.0;
		Verdict(got > 1000.0, "e7_descend_jusqu_a_une_semelle", NkPlanNewtonText(got) + " N sur la semelle (6 ; 0)");
		CheckBalance(c, "e5_equilibre_e7");
	}

	/// E8 : une pièce fermée sans rien au-dessus porte une dalle de toiture ; sous une forme « toit », une charpente,
	/// sans dalle ; une terrasse (pièce ouverte) n'a aucune toiture.
	void BenchRoof() {
		Case c;
		Load(c, "e8_plan",
			 NK_BENCH_HEAD "ouverts porche loggia terrasse vide\nbatiment b \"Banc\"\n"
						   "  niveau n0 \"Niveau\" court \"N\" z 0 h 3\n"
						   "    piece a sejour \"A\" rect 0 0 4 4\n    piece t terrasse \"T\" rect 4 0 8 4\n"
						   "    piece g garage \"G\" rect 0 4 4 8\n"
						   "    forme tg toit deux_pans 0 4 4 8 pente 30 faitage y debord 0.3\n");
		if (!c.read) {
			return;
		}
		bool flat = false;
		bool framed = false;
		bool terrace = false;
		nk_float64 framedG = -1.0;
		for (nk_size i = 0; i < c.structure.panels.Size(); ++i) {
			const NkPlanStructPanel &panel = c.structure.panels[i];
			if (panel.room == "a" && panel.kind == NkPlanPanelKind::NK_PlanPanelKind_Flat_Roof) {
				flat = true;
			}
			if (panel.room == "g" && panel.kind == NkPlanPanelKind::NK_PlanPanelKind_Framed_Roof) {
				framed = true;
				framedG = c.result.panels[i].total.g;
			}
			if (panel.room == "t") {
				terrace = true;
			}
		}
		Verdict(flat, "e8_dalle_de_toiture", NkString("la pièce fermée A a sa dalle de toiture"));
		Verdict(framed && Near(framedG, 16000.0, 0.5), "e8_charpente_sans_dalle", Pair(framedG, 16000.0));
		Verdict(!terrace, "e8_terrasse_sans_toit", NkString("la terrasse T n'a aucun panneau"));
		CheckBalance(c, "e5_equilibre_e8");
	}

	/// E9 : le panneau au-dessus d'une pièce « escalier » porte la volée : 12 m2 x (25 x 0,15 + 1,0) = 57 kN de
	/// plancher, plus 12 m2 x 6,0 = 72 kN de volée, soit 129 kN.
	void BenchFlight() {
		Case c;
		Load(c, "e9_plan",
			 NK_BENCH_HEAD
			 "batiment b \"Banc\"\n"
			 "  niveau n0 \"Bas\" court \"B\" z 0 h 3\n    piece e escalier \"Escalier\" rect 0 0 4 3 monte +x\n"
			 "  niveau n1 \"Haut\" court \"H\" z 3 h 3\n    piece p circ \"Palier\" rect 0 0 4 3\n");
		if (!c.read) {
			return;
		}
		nk_float64 got = -1.0;
		for (nk_size i = 0; i < c.structure.panels.Size(); ++i) {
			if (c.structure.panels[i].plane == 1 && c.structure.panels[i].room == "p") {
				got = c.result.panels[i].total.g;
			}
		}
		Verdict(Near(got, 129000.0, 0.5), "e9_volee_comptee", Pair(got, 129000.0));
		CheckBalance(c, "e5_equilibre_e9");
	}

	/// Le nombre de remarques « grande portée » d'un cas, et celui de ses travées marquées.
	void CountLongSpans(const Case &c, nk_int32 &remarks, nk_int32 &beams) {
		remarks = 0;
		beams = 0;
		for (nk_size i = 0; i < c.result.remarks.Size(); ++i) {
			if (Contains(c.result.remarks[i], "grande portée")) {
				++remarks;
			}
		}
		for (nk_size i = 0; i < c.result.beams.Size(); ++i) {
			if (c.result.beams[i].longSpan) {
				++beams;
			}
		}
	}

	/// E14 (30/12/2026) : une grande portée se dit. Une pièce de 8 x 3 m, un niveau : les deux poutres de 8 m du
	/// plancher haut et les deux longrines de 8 m dépassent « portee_max » (6 m par défaut) et sont citées, les
	/// travées de 3 m ne le sont pas. Une portée ÉGALE au seuil (6 x 2 m) n'est pas citée. Le même plan de 8 m avec
	/// « regle portee_max 9 » ne cite plus rien : le seuil est un réglage du plan.
	void BenchLongSpan() {
		Case c;
		Load(c, "e14_plan",
			 NK_BENCH_HEAD "batiment b \"Banc\"\n"
						   "  niveau n0 \"Bas\" court \"B\" z 0 h 3\n    piece s sejour \"Séjour\" rect 0 0 8 3\n");
		if (!c.read) {
			return;
		}
		nk_int32 remarks = 0;
		nk_int32 beams = 0;
		CountLongSpans(c, remarks, beams);
		bool named = false;
		for (nk_size i = 0; i < c.result.remarks.Size(); ++i) {
			if (Contains(c.result.remarks[i], "8,00 m au-delà de 6,00 m")) {
				named = true;
			}
		}
		Verdict(remarks == 4 && beams == 4 && named, "e14_grande_portee_dite",
				NkPlanNewtonText(static_cast<nk_float64>(remarks)) + " remarques, " +
					NkPlanNewtonText(static_cast<nk_float64>(beams)) + " travées marquées (attendu 4 et 4)");
		const NkString html = NkPlanLoadReportHtml(c.doc);
		Verdict(Count(html, "<tr class=\"alerte\">") == 4, "e14_grande_portee_marquee_dans_la_note",
				NkPlanNewtonText(static_cast<nk_float64>(Count(html, "<tr class=\"alerte\">"))) +
					" lignes (attendu 4)");
		Verdict(Count(html, "<p class=\"legende-alerte\">En rouge : grande portée, au-delà de 6,00 m") == 1,
				"e14_legende_sous_le_tableau", NkString("une légende, avec le seuil"));
		// E15 (30/12/2026) : les cinq tableaux de la note ont leur ligne d'en-tête dans un thead, que l'impression
		// répète en haut de page quand le tableau est coupé
		Verdict(Count(html, "<thead><tr><th>") == 5 && Count(html, "</th></tr></thead>") == 5,
				"e15_entetes_de_tableau_repetes",
				NkPlanNewtonText(static_cast<nk_float64>(Count(html, "<thead><tr><th>"))) + " en-têtes (attendu 5)");

		Case atLimit;
		Load(atLimit, "e14_plan_seuil",
			 NK_BENCH_HEAD "batiment b \"Banc\"\n"
						   "  niveau n0 \"Bas\" court \"B\" z 0 h 3\n    piece s sejour \"Séjour\" rect 0 0 6 2\n");
		if (!atLimit.read) {
			return;
		}
		CountLongSpans(atLimit, remarks, beams);
		Verdict(remarks == 0 && beams == 0, "e14_portee_egale_au_seuil_non_citee",
				NkPlanNewtonText(static_cast<nk_float64>(beams)) + " travées marquées (attendu 0)");

		Case tuned;
		Load(tuned, "e14_plan_regle",
			 NK_BENCH_HEAD "regle portee_max 9\n"
						   "batiment b \"Banc\"\n"
						   "  niveau n0 \"Bas\" court \"B\" z 0 h 3\n    piece s sejour \"Séjour\" rect 0 0 8 3\n");
		if (!tuned.read) {
			return;
		}
		CountLongSpans(tuned, remarks, beams);
		Verdict(remarks == 0 && beams == 0 && tuned.settings.beamMaxSpan.fromPlan, "e14_seuil_regle_dans_le_plan",
				NkPlanNewtonText(static_cast<nk_float64>(beams)) + " travées marquées (attendu 0)");
	}

	/// Une semelle du témoin : son point, en mètres, et ses charges, en newtons.
	struct WitnessFooting {
			nk_float64 x;
			nk_float64 y;
			nk_float64 g;
			nk_float64 q;
	};

	/// E11, E12, E13 : l'exemple livré. Le banc lit SA copie (banc/structure_example.nkplan, md5
	/// a5bceee2535bf85988bf327a3ba2f1ec, copie du 28/12/2026 de l'exemple inventé de l'application) : un changement
	/// de l'exemple de l'application ne change pas le banc. Les valeurs attendues sont celles du témoin
	/// banc/structure_witness.py (calcul indépendant, en fractions exactes), relevées le 28/12/2026 sur cette copie,
	/// avec les réglages par défaut. Si la copie change, relancer le témoin et regraver.
	/// NK_PLAN_STRUCTURE_EXAMPLE donne un autre chemin à la copie (banc lancé hors de la racine du dépôt).
	void BenchExample() {
		const char *path = "Kernel/Runtime/NKPlan/banc/structure_example.nkplan";
		const char *other = env::GetEnvVar("NK_PLAN_STRUCTURE_EXAMPLE");
		if (other != nullptr && other[0] != 0) {
			path = other;
		}
		Case c;
		NkPlanError error;
		c.read = NkPlanReadFile(path, c.doc, error);
		if (!c.read || c.doc.buildings.Size() < 2) {
			Verdict(false, "e13_exemple_lu",
					NkString(path) + " : " + error.message + " (le banc se lance depuis la racine du dépôt)");
			return;
		}
		Compute(c, 0);
		const WitnessFooting expected[] = {
			{6.0, 8.0, 300740.0, 35000.0},	 {6.0, 15.0, 304270.0, 41000.0},  {6.0, 17.0, 112130.0, 9000.0},
			{12.0, 15.0, 49880.0, 0.0},		 {12.0, 17.0, 48880.0, 0.0},	  {14.0, 8.0, 287163.0, 36328.0},
			{14.0, 12.0, 201993.0, 37734.0}, {14.0, 15.0, 266340.0, 39938.0}, {18.0, 8.0, 121968.0, 10000.0},
			{18.0, 12.0, 177378.0, 17500.0}, {18.0, 15.0, 130072.0, 10500.0}, {18.0, 17.0, 63250.0, 9000.0}};
		const nk_size expectedCount = sizeof(expected) / sizeof(expected[0]);
		Verdict(c.structure.footings.Size() == expectedCount, "e13_nombre_de_semelles",
				NkPlanNewtonText(static_cast<nk_float64>(c.structure.footings.Size())) + " (attendu 12)");
		nk_int32 wrong = 0;
		NkString first;
		for (nk_size i = 0; i < expectedCount; ++i) {
			const nk_int32 footing = FootingAt(c, expected[i].x, expected[i].y);
			const nk_float64 gotG = footing >= 0 ? c.result.footings[static_cast<nk_size>(footing)].load.g : -1.0;
			const nk_float64 gotQ = footing >= 0 ? c.result.footings[static_cast<nk_size>(footing)].load.q : -1.0;
			if (Near(gotG, expected[i].g, 1.0) && Near(gotQ, expected[i].q, 1.0)) {
				continue;
			}
			++wrong;
			if (first.Empty()) {
				first = NkString("semelle (") + NkPlanNewtonText(expected[i].x) + " ; " +
						NkPlanNewtonText(expected[i].y) + ") G " + Pair(gotG, expected[i].g) + ", Q " +
						Pair(gotQ, expected[i].q);
			}
		}
		Verdict(wrong == 0, "e13_semelles_egales_au_temoin", wrong == 0 ? NkString("12 semelles à 1 N près") : first);
		Verdict(Near(c.result.applied.g, 2064064.0, 2.0) && Near(c.result.applied.q, 246000.0, 2.0),
				"e13_total_egal_au_temoin",
				NkString("G ") + Pair(c.result.applied.g, 2064064.0) + ", Q " + Pair(c.result.applied.q, 246000.0));
		CheckBalance(c, "e5_equilibre_exemple");

		// E11 : les formes de la maison ne sont pas calculées, et chacune est citée
		const char *shapes[] = {"tour0", "vis0", "tour1", "vis1", "tour2", "dome"};
		nk_int32 cited = 0;
		for (nk_size s = 0; s < sizeof(shapes) / sizeof(shapes[0]); ++s) {
			for (nk_size i = 0; i < c.structure.untreated.Size(); ++i) {
				if (Contains(c.structure.untreated[i], shapes[s])) {
					++cited;
					break;
				}
			}
		}
		Verdict(cited == 6 && c.structure.untreated.Size() == 6, "e11_formes_citees",
				NkPlanNewtonText(static_cast<nk_float64>(cited)) + " sur 6");

		// le second bâtiment, contre le total du témoin (relevé le même jour : G 1 044 320 N, Q 64 000 N)
		Case annex;
		annex.doc = c.doc;
		annex.read = true;
		Compute(annex, 1);
		Verdict(Near(annex.result.applied.g, 1044320.0, 2.0) && Near(annex.result.applied.q, 64000.0, 2.0),
				"e13_annexe_total_egal_au_temoin",
				NkString("G ") + Pair(annex.result.applied.g, 1044320.0) + ", Q " +
					Pair(annex.result.applied.q, 64000.0));
		CheckBalance(annex, "e5_equilibre_annexe");

		// E14 sur l'exemple : la travée A4-D4 de la terrasse (12 m sans appui) est citée par son nom
		bool terrace = false;
		for (nk_size i = 0; i < c.result.remarks.Size(); ++i) {
			if (Contains(c.result.remarks[i], "grande portée") && Contains(c.result.remarks[i], "A4-D4") &&
				Contains(c.result.remarks[i], "12,00 m")) {
				terrace = true;
			}
		}
		Verdict(terrace, "e14_travee_de_la_terrasse_citee", NkString("A4-D4, 12,00 m"));

		// E12 : la phrase de garde, dans l'en-tête et le pied du cadre de chaque bâtiment, et en fin de relevé
		const NkString html = NkPlanLoadReportHtml(c.doc);
		const nk_int32 frames = Count(html, "<table class=\"cadre\"");
		const nk_int32 guards = Count(html, NkPlanStructSafeguardText());
		const nk_int32 defaults = Count(html, "Valeurs par défaut, à faire vérifier par un ingénieur.");
		Verdict(defaults == guards && guards > 0, "e12_valeurs_par_defaut_dites",
				NkPlanNewtonText(static_cast<nk_float64>(defaults)) + " mentions");
		Verdict(frames == 2 && guards == 2 * frames && Contains(html, "<thead><tr><td><p class=\"garde\">") &&
					Contains(html, "<tfoot><tr><td><p class=\"garde\">"),
				"e12_garde_sur_chaque_page",
				NkPlanNewtonText(static_cast<nk_float64>(guards)) + " phrases pour " +
					NkPlanNewtonText(static_cast<nk_float64>(frames)) + " cadres");
		const NkString report = NkPlanLoadReportText(c.doc.buildings[0], c.structure, c.result);
		Verdict(Contains(report, "GARDE NKPlan prépare et vérifie."), "e12_garde_dans_le_releve",
				NkString("dernière ligne du relevé"));
	}

	/// Le mode « --releve » : le relevé texte d'un bâtiment d'un fichier.
	int ReportMode(const char *path, const char *buildingId) {
		Case c;
		NkPlanError error;
		if (!NkPlanReadFile(path, c.doc, error)) {
			Say(NkString("refusé : ") + error.message);
			return 1;
		}
		for (nk_size b = 0; b < c.doc.buildings.Size(); ++b) {
			if (c.doc.buildings[b].id == buildingId) {
				Compute(c, b);
				Say(NkPlanLoadReportText(c.doc.buildings[b], c.structure, c.result));
				return 0;
			}
		}
		Say(NkString("bâtiment introuvable : ") + buildingId);
		return 1;
	}

	/// Le mode « --note » : la note de descente de charges d'un fichier, en HTML.
	int NoteMode(const char *path, const char *output) {
		NkPlanDocument doc;
		NkPlanError error;
		if (!NkPlanReadFile(path, doc, error)) {
			Say(NkString("refusé : ") + error.message);
			return 1;
		}
		const NkString html = NkPlanLoadReportHtml(doc);
		NkVector<nk_uint8> bytes;
		bytes.Resize(html.Length());
		for (nk_size i = 0; i < html.Length(); ++i) {
			bytes[i] = static_cast<nk_uint8>(html.CStr()[i]);
		}
		if (!NkFile::WriteAllBytes(output, bytes)) {
			Say(NkString("note NON écrite : ") + output);
			return 1;
		}
		Say(NkString("note écrite : ") + output);
		return 0;
	}

} // namespace

int main(int argc, char **argv) {
	if (argc == 4 && NkString(argv[1]) == "--releve") {
		return ReportMode(argv[2], argv[3]);
	}
	if (argc == 4 && NkString(argv[1]) == "--note") {
		return NoteMode(argv[2], argv[3]);
	}
	Say("NKPlanStructureBanc : le modèle de structure et la descente de charges (plans inventés, exemple livré)");
	BenchOneWay();
	BenchSquare();
	BenchTrapezoid();
	BenchSplitEdge();
	BenchInfluence();
	BenchDefaults();
	BenchContinuity();
	BenchRoof();
	BenchFlight();
	BenchLongSpan();
	BenchExample();
	Say(NkString("BILAN : ") + NkPlanNewtonText(static_cast<nk_float64>(gOk)) + " OK, " +
		NkPlanNewtonText(static_cast<nk_float64>(gRed)) + " ROUGE");
	Say(NkString(NkPlanStructSafeguardText()));
	return gRed == 0 ? 0 : 1;
}
