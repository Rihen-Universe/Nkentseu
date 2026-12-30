/**
 * @file NkPlanLoads.cpp
 * @brief La descente de charges (voir l'en-tête pour la loi).
 * @details Ordre du calcul : la charge de chaque panneau, sa répartition sur ses quatre bords, l'intégration de chaque
 *          bord sur les travées qu'il recouvre, les murs, les poids propres, les réactions de chaque travée, puis les
 *          noeuds, les poteaux et les semelles, du plan le plus haut vers le sol.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKPlan/NkPlanLoads.h"

namespace nkentseu {
	namespace plan {

		namespace {

			/// Une longueur du plan (unités de 0,1 mm), en mètres.
			nk_float64 Meters(nk_int64 units) {
				return static_cast<nk_float64>(units) / static_cast<nk_float64>(NK_PLAN_UNITS_PER_METER);
			}

			/// Un réglage : la ligne « regle » du plan si elle existe, sinon la valeur par défaut. « scale » passe de
			/// l'unité écrite (kN, m) à l'unité SI (N, m).
			NkPlanLoadValue Setting(const NkPlanDocument &doc, const char *key, nk_float64 defaultValue,
									nk_float64 scale) {
				NkPlanLoadValue setting;
				setting.value = defaultValue * scale;
				setting.fromPlan = false;
				if (NkPlanStructActiveMutation() == NkPlanStructMutation::NK_PlanStructMutation_Setting_Ignored) {
					return setting;
				}
				nk_int64 written = 0;
				if (NkPlanRule(doc, key, written)) {
					setting.value = static_cast<nk_float64>(written) / 10000.0 * scale;
					setting.fromPlan = true;
				}
				return setting;
			}

			/// La charge d'exploitation par défaut d'un type, en kN/m2 ; faux si le type n'est pas dans la table.
			/// Famille NF P 06-001, à confirmer par l'ingénieur.
			bool DefaultLiveLoad(const NkString &type, nk_float64 &kiloNewtons) {
				if (type == "escalier" || type == "escalier_ext") {
					kiloNewtons = 2.5;
					return true;
				}
				if (type == "balcon") {
					kiloNewtons = 3.5;
					return true;
				}
				if (type == "garage" || type == "parking") {
					kiloNewtons = 2.5;
					return true;
				}
				if (type == "commerce" || type == "boutique") {
					kiloNewtons = 5.0;
					return true;
				}
				if (type == "toiture" || type == "charpente") {
					kiloNewtons = 1.0;
					return true;
				}
				const char *dwelling[] = {"sejour",	  "chambre",  "cuisine", "cuisine_ext", "eau",	"wc",
										  "dressing", "bureau",	  "magasin", "circ",		"tech", "studio",
										  "gaine",	  "terrasse", "loggia",	 "porche"};
				for (nk_size i = 0; i < sizeof(dwelling) / sizeof(dwelling[0]); ++i) {
					if (type == dwelling[i]) {
						kiloNewtons = 1.5;
						return true;
					}
				}
				kiloNewtons = 1.5;
				return false;
			}

			/// L'arrondi au plus proche d'un nombre flottant, en entier.
			nk_int64 RoundToInteger(nk_float64 value) {
				if (value >= 0.0) {
					return static_cast<nk_int64>(value + 0.5);
				}
				return -static_cast<nk_int64>(-value + 0.5);
			}

			/// Un entier écrit chiffre par chiffre, avec son signe.
			NkString IntegerText(nk_int64 value) {
				char digits[24];
				nk_int32 i = 23;
				digits[i] = 0;
				const bool negative = value < 0;
				nk_uint64 rest = negative ? static_cast<nk_uint64>(-(value + 1)) + 1u : static_cast<nk_uint64>(value);
				do {
					--i;
					digits[i] = static_cast<char>('0' + static_cast<nk_int32>(rest % 10u));
					rest /= 10u;
				} while (rest > 0u && i > 1);
				if (negative) {
					--i;
					digits[i] = '-';
				}
				return NkString(&digits[i]);
			}

			/// Un nombre à décimales fixes (« 12.35 » ; avec « comma », « 12,35 »), arrondi au plus proche.
			NkString FixedText(nk_float64 value, nk_int32 decimals, bool comma) {
				nk_float64 scale = 1.0;
				for (nk_int32 i = 0; i < decimals; ++i) {
					scale *= 10.0;
				}
				const nk_int64 scaled = RoundToInteger(value * scale);
				const bool negative = scaled < 0;
				const nk_int64 magnitude = negative ? -scaled : scaled;
				const nk_int64 unit = static_cast<nk_int64>(scale);
				NkString text;
				if (negative) {
					text += '-';
				}
				text += IntegerText(magnitude / unit);
				if (decimals > 0) {
					text += comma ? ',' : '.';
					NkString fraction = IntegerText(magnitude % unit);
					while (static_cast<nk_int32>(fraction.Length()) < decimals) {
						fraction = NkString("0") + fraction;
					}
					text += fraction;
				}
				return text;
			}

			/// Une force en kilonewtons à deux décimales, à la française (« 12,35 »).
			NkString KiloNewtonText(nk_float64 newtons) {
				return FixedText(newtons / 1000.0, 2, true);
			}

			/// Ce qu'une travée accumule avant le calcul de ses réactions : forces et moments par rapport à son début.
			struct BeamSum {
					NkPlanForce slab;
					NkPlanForce wall;
					NkPlanForce moment; ///< en N.m, par rapport au début de la travée
			};

			/// L'intégrale d'une charge linéaire qui varie en ligne droite de w0 (en t0) à w1 (en t1) : sa force et son
			/// moment par rapport au point « origin ».
			void IntegratePiece(nk_float64 t0, nk_float64 t1, nk_float64 w0, nk_float64 w1, nk_float64 origin,
								nk_float64 &force, nk_float64 &moment) {
				const nk_float64 d = t1 - t0;
				if (d <= 0.0) {
					return;
				}
				const nk_float64 arm = t0 - origin;
				force += (w0 + w1) * 0.5 * d;
				moment += d * (w0 * (arm + d / 3.0) + w1 * (arm + 2.0 * d / 3.0)) * 0.5;
			}

			/// La forme d'une charge le long d'un bord de longueur « length », de sommet 1 : elle monte sur « ramp »,
			/// reste à 1, puis redescend sur « ramp » (ramp = 0 : uniforme ; ramp = length / 2 : un triangle).
			nk_float64 ShapeAt(nk_float64 t, nk_float64 length, nk_float64 ramp) {
				if (ramp <= 0.0) {
					return 1.0;
				}
				if (t < ramp) {
					return t / ramp;
				}
				if (t > length - ramp) {
					return (length - t) / ramp;
				}
				return 1.0;
			}

			/// L'intégrale de cette forme entre t0 et t1 : la force et le moment par rapport à « origin », pour un
			/// sommet de 1. La forme est linéaire par morceaux : on coupe à ses deux cassures.
			void IntegrateShape(nk_float64 t0, nk_float64 t1, nk_float64 length, nk_float64 ramp, nk_float64 origin,
								nk_float64 &force, nk_float64 &moment) {
				nk_float64 cuts[4];
				cuts[0] = t0;
				cuts[1] = ramp;
				cuts[2] = length - ramp;
				cuts[3] = t1;
				for (nk_int32 i = 1; i <= 2; ++i) {
					if (cuts[i] < t0) {
						cuts[i] = t0;
					}
					if (cuts[i] > t1) {
						cuts[i] = t1;
					}
				}
				if (cuts[2] < cuts[1]) {
					cuts[2] = cuts[1];
				}
				for (nk_int32 i = 0; i < 3; ++i) {
					const nk_float64 w0 = ShapeAt(cuts[i], length, ramp);
					const nk_float64 w1 = ShapeAt(cuts[i + 1], length, ramp);
					IntegratePiece(cuts[i], cuts[i + 1], w0, w1, origin, force, moment);
				}
			}

			/// Pose une charge linéaire sur les travées d'une ligne : de e0 à e1, de forme (ramp) et de sommets peakG
			/// et peakQ en N/m. « onWall » range la force dans la part des murs, sinon dans celle des panneaux.
			void SpreadOnBeams(const NkPlanStructure &structure, nk_int32 plane, NkPlanOrientation orientation,
							   nk_int64 pos, nk_int64 e0, nk_int64 e1, nk_float64 ramp, nk_float64 peakG,
							   nk_float64 peakQ, bool onWall, NkVector<BeamSum> &sums) {
				const nk_float64 length = Meters(e1 - e0);
				for (nk_size b = 0; b < structure.beams.Size(); ++b) {
					const NkPlanStructBeam &beam = structure.beams[b];
					if (beam.plane != plane || beam.orientation != orientation || beam.pos != pos) {
						continue;
					}
					const nk_int64 s0 = beam.a > e0 ? beam.a : e0;
					const nk_int64 s1 = beam.b < e1 ? beam.b : e1;
					if (s1 <= s0) {
						continue;
					}
					nk_float64 force = 0.0;
					nk_float64 moment = 0.0;
					IntegrateShape(Meters(s0 - e0), Meters(s1 - e0), length, ramp, Meters(beam.a - e0), force, moment);
					if (onWall) {
						sums[b].wall.g += peakG * force;
						sums[b].wall.q += peakQ * force;
					} else {
						sums[b].slab.g += peakG * force;
						sums[b].slab.q += peakQ * force;
					}
					sums[b].moment.g += peakG * moment;
					sums[b].moment.q += peakQ * moment;
				}
			}

			/// La hauteur de pré-dimensionnement d'une poutre : portée / élancement, arrondie aux 5 cm du dessus,
			/// 0,20 m au moins.
			nk_float64 BeamDepth(nk_float64 span, nk_float64 slenderness) {
				nk_float64 depth = 0.20;
				if (slenderness > 0.0) {
					const nk_float64 steps = span / slenderness / 0.05;
					nk_int64 whole = static_cast<nk_int64>(steps);
					if (static_cast<nk_float64>(whole) < steps - 1e-9) {
						++whole;
					}
					const nk_float64 rounded = static_cast<nk_float64>(whole) * 0.05;
					if (rounded > depth) {
						depth = rounded;
					}
				}
				return depth;
			}

			/// Les deux combinaisons d'une charge.
			NkPlanSupportLoad Combine(const NkPlanForce &load, const NkPlanLoadSettings &settings) {
				NkPlanSupportLoad support;
				support.load = load;
				support.sls = load.g + load.q;
				if (NkPlanStructActiveMutation() == NkPlanStructMutation::NK_PlanStructMutation_Uls_Without_Factors) {
					support.uls = load.g + load.q;
				} else {
					support.uls = settings.ulsG.value * load.g + settings.ulsQ.value * load.q;
				}
				return support;
			}

			/// Ajoute une remarque si elle n'y est pas déjà.
			void AddRemark(NkVector<NkString> &remarks, const NkString &line) {
				for (nk_size i = 0; i < remarks.Size(); ++i) {
					if (remarks[i] == line) {
						return;
					}
				}
				remarks.PushBack(line);
			}

			/// Le nom français d'un genre de panneau.
			const char *PanelKindName(NkPlanPanelKind kind) {
				switch (kind) {
					case NkPlanPanelKind::NK_PlanPanelKind_Floor:
						return "plancher";
					case NkPlanPanelKind::NK_PlanPanelKind_Flat_Roof:
						return "toiture";
					default:
						return "charpente";
				}
			}

			/// L'identifiant du niveau de rang « rank » dans le bâtiment.
			const NkString &LevelId(const NkPlanBuilding &building, const NkPlanStructure &structure, nk_int32 rank) {
				return building.levels[static_cast<nk_size>(structure.levelOrder[static_cast<nk_size>(rank)])].id;
			}

			/// Un texte rendu sûr pour le HTML.
			NkString Escape(const NkString &text) {
				NkString safe;
				const char *p = text.CStr();
				for (nk_size i = 0; i < text.Length(); ++i) {
					if (p[i] == '&') {
						safe += "&amp;";
					} else if (p[i] == '<') {
						safe += "&lt;";
					} else if (p[i] == '>') {
						safe += "&gt;";
					} else {
						safe += p[i];
					}
				}
				return safe;
			}

			/// Une ligne du tableau des hypothèses : le nom, la valeur écrite dans son unité, sa source.
			NkString SettingRow(const char *label, const NkPlanLoadValue &setting, nk_float64 scale, nk_int32 decimals,
								const char *unit) {
				NkString row("<tr><td>");
				row += label;
				row += "</td><td class=\"n\">";
				row += FixedText(setting.value / scale, decimals, true);
				row += " ";
				row += unit;
				row += "</td><td>";
				row += setting.fromPlan ? "plan" : "défaut";
				row += "</td></tr>\n";
				return row;
			}

			/// Quatre cellules de nombres : G, Q, ELS, ELU, en kN.
			NkString SupportCells(const NkPlanSupportLoad &support) {
				NkString cells("<td class=\"n\">");
				cells += KiloNewtonText(support.load.g);
				cells += "</td><td class=\"n\">";
				cells += KiloNewtonText(support.load.q);
				cells += "</td><td class=\"n\">";
				cells += KiloNewtonText(support.sls);
				cells += "</td><td class=\"n\">";
				cells += KiloNewtonText(support.uls);
				cells += "</td>";
				return cells;
			}

			/// La ligne d'en-tête d'un tableau de la note. Elle est dans un thead : l'impression la répète en haut de
			/// la page suivante quand le tableau est coupé (30/12/2026 : vu sur la note de l'exemple, tableau des
			/// panneaux). « cells » : les cellules th, déjà écrites en HTML.
			NkString TableHead(const char *cells) {
				const bool repeated =
					NkPlanStructActiveMutation() != NkPlanStructMutation::NK_PlanStructMutation_Table_Head_Not_Repeated;
				NkString head(repeated ? "<thead><tr>" : "<tr>");
				head += cells;
				head += repeated ? "</tr></thead>\n" : "</tr>\n";
				return head;
			}

			/// La phrase de garde dans un paragraphe, ou rien sous la contre-épreuve.
			NkString SafeguardParagraph() {
				if (NkPlanStructActiveMutation() == NkPlanStructMutation::NK_PlanStructMutation_Safeguard_Missing) {
					return NkString();
				}
				NkString paragraph("<p class=\"garde\">");
				paragraph += NkPlanStructSafeguardText();
				// (28/12) chaque page imprimée dit aussi que les valeurs par défaut sont à faire vérifier
				paragraph += " Valeurs par défaut, à faire vérifier par un ingénieur.";
				paragraph += "</p>\n";
				return paragraph;
			}

		} // namespace

		void NkPlanReadLoadSettings(const NkPlanDocument &doc, NkPlanLoadSettings &settings) {
			settings.concreteWeight = Setting(doc, "beton_poids", 25.0, 1000.0);
			settings.masonryWeight = Setting(doc, "maconnerie_poids", 13.5, 1000.0);
			settings.renderWeight = Setting(doc, "enduit_poids", 0.54, 1000.0);
			settings.slabThickness = Setting(doc, "dalle_ep", 0.15, 1.0);
			settings.floorFinish = Setting(doc, "sol_revetement", 1.0, 1000.0);
			settings.spreadPartitions = Setting(doc, "cloisons_reparties", 0.0, 1000.0);
			settings.roofFinish = Setting(doc, "toiture_revetement", 1.5, 1000.0);
			settings.framedRoofWeight = Setting(doc, "charpente_poids", 1.0, 1000.0);
			settings.flightWeight = Setting(doc, "volee_poids", 6.0, 1000.0);
			settings.beamWidth = Setting(doc, "poutre_largeur", 0.20, 1.0);
			settings.beamSlenderness = Setting(doc, "poutre_elancement", 10.0, 1.0);
			settings.beamMaxSpan = Setting(doc, "portee_max", 6.0, 1.0);
			settings.columnSide = Setting(doc, "poteau_cote", 0.20, 1.0);
			settings.slabAlpha = Setting(doc, "dalle_alpha", 0.40, 1.0);
			settings.ulsG = Setting(doc, "elu_g", 1.35, 1.0);
			settings.ulsQ = Setting(doc, "elu_q", 1.5, 1.0);
		}

		nk_float64 NkPlanLiveLoad(const NkPlanDocument &doc, const NkString &type, bool &known, bool &fromPlan) {
			known = true;
			fromPlan = false;
			if (NkPlanStructActiveMutation() == NkPlanStructMutation::NK_PlanStructMutation_Single_Usage) {
				return 1500.0;
			}
			const NkString key = NkString("charge_") + type;
			const NkPlanLoadValue written = Setting(doc, key.CStr(), 0.0, 1000.0);
			if (written.fromPlan) {
				fromPlan = true;
				return written.value;
			}
			nk_float64 kiloNewtons = 0.0;
			known = DefaultLiveLoad(type, kiloNewtons);
			return kiloNewtons * 1000.0;
		}

		void NkPlanLoadTakedown(const NkPlanDocument &doc, const NkPlanStructure &structure,
								const NkPlanLoadSettings &settings, NkPlanLoadResult &result) {
			result = NkPlanLoadResult();
			const NkPlanStructMutation mutation = NkPlanStructActiveMutation();
			const nk_float64 slab = settings.slabThickness.value;
			const nk_float64 concrete = settings.concreteWeight.value;
			NkVector<BeamSum> sums;
			sums.Resize(structure.beams.Size());
			result.beams.Resize(structure.beams.Size());
			result.nodes.Resize(structure.nodes.Size());
			result.columns.Resize(structure.columns.Size());
			result.footings.Resize(structure.footings.Size());

			// 1. et 2. chaque panneau : sa charge, puis sa répartition sur ses quatre bords
			for (nk_size i = 0; i < structure.panels.Size(); ++i) {
				const NkPlanStructPanel &panel = structure.panels[i];
				const nk_float64 width = Meters(panel.rect.x1 - panel.rect.x0);
				const nk_float64 height = Meters(panel.rect.y1 - panel.rect.y0);
				const nk_float64 area = width * height;
				NkPlanPanelLoad load;
				if (panel.kind == NkPlanPanelKind::NK_PlanPanelKind_Framed_Roof) {
					load.total.g = area * settings.framedRoofWeight.value;
				} else if (panel.kind == NkPlanPanelKind::NK_PlanPanelKind_Flat_Roof) {
					load.total.g = area * (concrete * slab + settings.roofFinish.value);
				} else {
					load.total.g =
						area * (concrete * slab + settings.floorFinish.value + settings.spreadPartitions.value);
				}
				if (mutation != NkPlanStructMutation::NK_PlanStructMutation_Flight_Forgotten) {
					const nk_float64 flightArea =
						static_cast<nk_float64>(panel.flightQuarters) /
						static_cast<nk_float64>(4 * NK_PLAN_UNITS_PER_METER * NK_PLAN_UNITS_PER_METER);
					load.total.g += flightArea * settings.flightWeight.value;
				}
				bool known = true;
				bool fromPlan = false;
				const nk_float64 live = NkPlanLiveLoad(doc, panel.usage, known, fromPlan);
				load.total.q = area * live;
				if (!known) {
					AddRemark(result.remarks, NkString("type inconnu « ") + panel.usage +
												  " » : la charge du logement est prise par défaut");
				}
				if (fromPlan) {
					AddRemark(result.remarks,
							  NkString("charge d'exploitation de « ") + panel.usage + " » : écrite dans le plan");
				}
				const bool widthIsShort = width <= height;
				const nk_float64 shortSide = widthIsShort ? width : height;
				const nk_float64 longSide = widthIsShort ? height : width;
				load.alpha = longSide > 0.0 ? shortSide / longSide : 0.0;
				load.twoWay = load.alpha >= settings.slabAlpha.value &&
							  mutation != NkPlanStructMutation::NK_PlanStructMutation_Slab_Always_One_Way;
				result.panels.PushBack(load);
				result.applied.g += load.total.g;
				result.applied.q += load.total.q;
				if (area <= 0.0) {
					continue;
				}

				// le sommet de la charge linéaire d'un bord : la pression fois la demi-petite portée
				const nk_float64 peakG = load.total.g / area * shortSide * 0.5;
				const nk_float64 peakQ = load.total.q / area * shortSide * 0.5;
				// les bords le long de x (horizontaux) ont la longueur « width » ; ils sont les petits bords si la
				// largeur est le petit côté
				const bool horizontalLoaded = load.twoWay || !widthIsShort;
				const bool verticalLoaded = load.twoWay || widthIsShort;
				const nk_float64 ramp = load.twoWay ? shortSide * 0.5 : 0.0;
				if (horizontalLoaded) {
					SpreadOnBeams(structure, panel.plane, NkPlanOrientation::NK_PlanOrientation_H, panel.rect.y0,
								  panel.rect.x0, panel.rect.x1, ramp, peakG, peakQ, false, sums);
					SpreadOnBeams(structure, panel.plane, NkPlanOrientation::NK_PlanOrientation_H, panel.rect.y1,
								  panel.rect.x0, panel.rect.x1, ramp, peakG, peakQ, false, sums);
				}
				if (verticalLoaded) {
					SpreadOnBeams(structure, panel.plane, NkPlanOrientation::NK_PlanOrientation_V, panel.rect.x0,
								  panel.rect.y0, panel.rect.y1, ramp, peakG, peakQ, false, sums);
					SpreadOnBeams(structure, panel.plane, NkPlanOrientation::NK_PlanOrientation_V, panel.rect.x1,
								  panel.rect.y0, panel.rect.y1, ramp, peakG, peakQ, false, sums);
				}
			}

			// 4. les murs : une charge uniforme sur les travées de leur ligne (ouvertures non déduites)
			for (nk_size i = 0;
				 i < structure.walls.Size() && mutation != NkPlanStructMutation::NK_PlanStructMutation_Wall_Forgotten;
				 ++i) {
				const NkPlanStructWall &wall = structure.walls[i];
				const nk_float64 perMeter =
					(settings.masonryWeight.value * Meters(wall.thickness) + settings.renderWeight.value) *
					Meters(wall.height);
				result.applied.g += perMeter * Meters(wall.b - wall.a);
				SpreadOnBeams(structure, wall.plane, wall.orientation, wall.pos, wall.a, wall.b, 0.0, perMeter, 0.0,
							  true, sums);
			}

			// 5. le poids propre de chaque travée, puis ses deux réactions (poutre sur deux appuis)
			const bool noSelfWeight = mutation == NkPlanStructMutation::NK_PlanStructMutation_Self_Weight_Forgotten;
			for (nk_size b = 0; b < structure.beams.Size(); ++b) {
				const NkPlanStructBeam &beam = structure.beams[b];
				const nk_float64 span = Meters(beam.b - beam.a);
				NkPlanBeamLoad &load = result.beams[b];
				load.depth = BeamDepth(span, settings.beamSlenderness.value);
				// (30/12/2026) une grande portée se dit : le pré-dimensionnement au dixième donne une hauteur, mais une
				// poutre de 12 m sans appui ne se décide pas ici. La marge d'un dixième de millimètre laisse passer une
				// portée égale au seuil.
				load.longSpan = mutation != NkPlanStructMutation::NK_PlanStructMutation_Long_Span_Silent &&
								span > settings.beamMaxSpan.value + 0.0001;
				if (load.longSpan) {
					NkString line("grande portée : travée ");
					line += beam.name;
					line += " du plan ";
					line += IntegerText(beam.plane);
					line += ", ";
					line += FixedText(span, 2, true);
					line += " m au-delà de ";
					line += FixedText(settings.beamMaxSpan.value, 2, true);
					// le conseil est dit une fois, sous le tableau des travées : ici, une ligne courte par travée
					line += " m (portee_max)";
					AddRemark(result.remarks, line);
				}
				nk_float64 drop = load.depth;
				if (beam.plane > 0) {
					// sous une dalle, seule la retombée pèse en plus : la dalle est déjà comptée entre axes
					drop = load.depth > slab ? load.depth - slab : 0.0;
				}
				if (!noSelfWeight) {
					load.self.g = concrete * settings.beamWidth.value * drop * span;
				}
				result.applied.g += load.self.g;
				load.slab = sums[b].slab;
				load.wall = sums[b].wall;
				load.total.g = load.slab.g + load.wall.g + load.self.g;
				load.total.q = load.slab.q + load.wall.q;
				const nk_float64 momentG = sums[b].moment.g + load.self.g * span * 0.5;
				const nk_float64 momentQ = sums[b].moment.q;
				if (mutation == NkPlanStructMutation::NK_PlanStructMutation_Equal_Reactions || span <= 0.0) {
					load.reactionB.g = load.total.g * 0.5;
					load.reactionB.q = load.total.q * 0.5;
				} else {
					load.reactionB.g = momentG / span;
					load.reactionB.q = momentQ / span;
				}
				load.reactionA.g = load.total.g - load.reactionB.g;
				load.reactionA.q = load.total.q - load.reactionB.q;
				result.nodes[static_cast<nk_size>(beam.nodeA)].g += load.reactionA.g;
				result.nodes[static_cast<nk_size>(beam.nodeA)].q += load.reactionA.q;
				result.nodes[static_cast<nk_size>(beam.nodeB)].g += load.reactionB.g;
				result.nodes[static_cast<nk_size>(beam.nodeB)].q += load.reactionB.q;
			}

			// 6. du plan le plus haut vers le sol : chaque noeud donne sa charge à son poteau, qui la descend
			NkVector<NkPlanForce> carried;
			carried.Resize(structure.nodes.Size());
			const nk_int32 topPlane = static_cast<nk_int32>(structure.planeZ.Size()) - 1;
			for (nk_int32 plane = topPlane; plane >= 0; --plane) {
				for (nk_size n = 0; n < structure.nodes.Size(); ++n) {
					const NkPlanStructNode &node = structure.nodes[n];
					if (node.plane != plane) {
						continue;
					}
					NkPlanForce total;
					total.g = result.nodes[n].g + carried[n].g;
					total.q = result.nodes[n].q + carried[n].q;
					if (node.column >= 0) {
						const NkPlanStructColumn &column = structure.columns[static_cast<nk_size>(node.column)];
						nk_float64 self = 0.0;
						if (!noSelfWeight) {
							self = concrete * settings.columnSide.value * settings.columnSide.value *
								   Meters(column.height);
						}
						result.applied.g += self;
						total.g += self;
						result.columns[static_cast<nk_size>(node.column)] = Combine(total, settings);
						if (column.bottomNode >= 0) {
							carried[static_cast<nk_size>(column.bottomNode)].g += total.g;
							carried[static_cast<nk_size>(column.bottomNode)].q += total.q;
						}
					}
					if (node.footing >= 0) {
						result.footings[static_cast<nk_size>(node.footing)] = Combine(total, settings);
						result.footingSum.g += total.g;
						result.footingSum.q += total.q;
					}
				}
			}
		}

		NkString NkPlanNewtonText(nk_float64 newtons) {
			return IntegerText(RoundToInteger(newtons));
		}

		NkString NkPlanLoadReportText(const NkPlanBuilding &building, const NkPlanStructure &structure,
									  const NkPlanLoadResult &result) {
			NkString o("STRUCTURE ");
			o += structure.building;
			o += " plans ";
			o += IntegerText(static_cast<nk_int64>(structure.planeZ.Size()));
			o += " panneaux ";
			o += IntegerText(static_cast<nk_int64>(structure.panels.Size()));
			o += " travees ";
			o += IntegerText(static_cast<nk_int64>(structure.beams.Size()));
			o += " poteaux ";
			o += IntegerText(static_cast<nk_int64>(structure.columns.Size()));
			o += " semelles ";
			o += IntegerText(static_cast<nk_int64>(structure.footings.Size()));
			o += "\n";
			for (nk_size i = 0; i < structure.axes.Size(); ++i) {
				const NkPlanStructAxis &axis = structure.axes[i];
				o += "AXE ";
				o += axis.name;
				o += axis.orientation == NkPlanOrientation::NK_PlanOrientation_V ? " x " : " y ";
				o += NkPlanNumberText(axis.pos);
				o += "\n";
			}
			for (nk_size i = 0; i < structure.panels.Size(); ++i) {
				const NkPlanStructPanel &panel = structure.panels[i];
				o += "PANNEAU plan ";
				o += IntegerText(panel.plane);
				o += " ";
				o += panel.room;
				o += " ";
				o += PanelKindName(panel.kind);
				o += " ";
				o += panel.usage;
				o += " rect ";
				o += NkPlanNumberText(panel.rect.x0);
				o += " ";
				o += NkPlanNumberText(panel.rect.y0);
				o += " ";
				o += NkPlanNumberText(panel.rect.x1);
				o += " ";
				o += NkPlanNumberText(panel.rect.y1);
				o += " G ";
				o += NkPlanNewtonText(result.panels[i].total.g);
				o += " Q ";
				o += NkPlanNewtonText(result.panels[i].total.q);
				o += result.panels[i].twoWay ? " sens 2" : " sens 1";
				o += "\n";
			}
			for (nk_size i = 0; i < structure.beams.Size(); ++i) {
				const NkPlanStructBeam &beam = structure.beams[i];
				const NkPlanBeamLoad &load = result.beams[i];
				o += "TRAVEE plan ";
				o += IntegerText(beam.plane);
				o += " ";
				o += beam.name;
				o += " portee ";
				o += NkPlanNumberText(beam.b - beam.a);
				o += " hauteur ";
				o += FixedText(load.depth, 2, false);
				o += " dalle_G ";
				o += NkPlanNewtonText(load.slab.g);
				o += " dalle_Q ";
				o += NkPlanNewtonText(load.slab.q);
				o += " mur_G ";
				o += NkPlanNewtonText(load.wall.g);
				o += " propre_G ";
				o += NkPlanNewtonText(load.self.g);
				o += " A_G ";
				o += NkPlanNewtonText(load.reactionA.g);
				o += " A_Q ";
				o += NkPlanNewtonText(load.reactionA.q);
				o += " B_G ";
				o += NkPlanNewtonText(load.reactionB.g);
				o += " B_Q ";
				o += NkPlanNewtonText(load.reactionB.q);
				o += "\n";
			}
			for (nk_size i = 0; i < structure.columns.Size(); ++i) {
				const NkPlanStructColumn &column = structure.columns[i];
				const NkPlanSupportLoad &load = result.columns[i];
				o += "POTEAU niveau ";
				o += LevelId(building, structure, column.level);
				o += " ";
				o += column.name;
				o += " G ";
				o += NkPlanNewtonText(load.load.g);
				o += " Q ";
				o += NkPlanNewtonText(load.load.q);
				o += " ELS ";
				o += NkPlanNewtonText(load.sls);
				o += " ELU ";
				o += NkPlanNewtonText(load.uls);
				o += column.continuity ? " continuite" : "";
				o += "\n";
			}
			for (nk_size i = 0; i < structure.footings.Size(); ++i) {
				const NkPlanStructFooting &footing = structure.footings[i];
				const NkPlanSupportLoad &load = result.footings[i];
				o += "SEMELLE ";
				o += footing.name;
				o += " x ";
				o += NkPlanNumberText(footing.p.x);
				o += " y ";
				o += NkPlanNumberText(footing.p.y);
				o += " G ";
				o += NkPlanNewtonText(load.load.g);
				o += " Q ";
				o += NkPlanNewtonText(load.load.q);
				o += " ELS ";
				o += NkPlanNewtonText(load.sls);
				o += " ELU ";
				o += NkPlanNewtonText(load.uls);
				o += "\n";
			}
			o += "TOTAL applique_G ";
			o += NkPlanNewtonText(result.applied.g);
			o += " applique_Q ";
			o += NkPlanNewtonText(result.applied.q);
			o += " semelles_G ";
			o += NkPlanNewtonText(result.footingSum.g);
			o += " semelles_Q ";
			o += NkPlanNewtonText(result.footingSum.q);
			o += "\n";
			for (nk_size i = 0; i < structure.untreated.Size(); ++i) {
				o += "NON_TRAITE ";
				o += structure.untreated[i];
				o += "\n";
			}
			for (nk_size i = 0; i < structure.remarks.Size(); ++i) {
				o += "REMARQUE ";
				o += structure.remarks[i];
				o += "\n";
			}
			for (nk_size i = 0; i < result.remarks.Size(); ++i) {
				o += "REMARQUE ";
				o += result.remarks[i];
				o += "\n";
			}
			if (NkPlanStructActiveMutation() != NkPlanStructMutation::NK_PlanStructMutation_Safeguard_Missing) {
				o += "GARDE ";
				o += NkPlanStructSafeguardText();
				o += "\n";
			}
			return o;
		}

		NkString NkPlanLoadReportHtml(const NkPlanDocument &doc) {
			NkPlanLoadSettings settings;
			NkPlanReadLoadSettings(doc, settings);

			NkString h(
				"<!DOCTYPE html>\n<html lang=\"fr\">\n<head>\n<meta charset=\"utf-8\">\n<title>Descente de charges : ");
			h += Escape(doc.title);
			h += "</title>\n<style>\n";
			h += "@page{size:210mm 297mm;margin:22mm 14mm 20mm 14mm}\n";
			h += "body{font-family:\"Segoe UI\",Arial,sans-serif;font-size:9.5pt;color:#1c2430;margin:0}\n";
			h += "h1{font-size:16pt;margin:0 0 2mm 0}\n";
			h += "h2{font-size:12pt;margin:6mm 0 2mm 0;border-bottom:0.3mm solid #1c2430}\n";
			h += "table.cadre{page-break-after:always}\n";
			h += "table.cadre>thead>tr>td,table.cadre>tfoot>tr>td,table.cadre>tbody>tr>td{border:0;padding:0}\n";
			h += "table{border-collapse:collapse;width:100%;margin:0 0 3mm 0}\n";
			h += "th,td{border:0.2mm solid #9aa4b2;padding:0.8mm 1.6mm;text-align:left}\n";
			h += "th{background:#e9edf3}\n";
			h += "td.n{text-align:right;font-variant-numeric:tabular-nums}\n";
			h += "tr.alerte>td{background:#fdecea;color:#b3261e;font-weight:600}\n";
			h += "p.legende-alerte{color:#b3261e;margin:0 0 3mm 0}\n";
			h += ".garde{border:0.4mm solid #b3261e;color:#b3261e;padding:1.5mm 2.5mm;margin:1mm 0 3mm "
				 "0;font-weight:600}\n";
			h += "</style>\n</head>\n<body>\n";

			for (nk_size b = 0; b < doc.buildings.Size(); ++b) {
				const NkPlanBuilding &building = doc.buildings[b];
				NkPlanStructure structure;
				NkPlanLoadResult result;
				const bool built = NkPlanBuildStructure(doc, building, structure);
				NkPlanLoadTakedown(doc, structure, settings, result);

				// le cadre de la section : son en-tête et son pied se répètent sur chaque page imprimée, avec la garde
				h += "<table class=\"cadre\" data-batiment=\"";
				h += Escape(building.id);
				h += "\">\n<thead><tr><td>";
				h += SafeguardParagraph();
				h += "</td></tr></thead>\n<tfoot><tr><td>";
				h += SafeguardParagraph();
				h += "</td></tr></tfoot>\n<tbody><tr><td>\n";
				h += "<h1>Descente de charges : ";
				h += Escape(building.name);
				h += "</h1>\n<p>";
				h += Escape(doc.title);
				h += ", ";
				h += Escape(doc.status);
				h += ", ";
				h += Escape(doc.date);
				h += ". Béton armé, poteaux et poutres, remplissage en maçonnerie. Charges verticales seulement (G et "
					 "Q) : ";
				h += "ni vent, ni séisme, ni dégression des charges d'exploitation, ni majoration de continuité.</p>\n";
				if (!built) {
					h += "<p>Ce bâtiment n'a aucune pièce rectangulaire : rien n'est calculé.</p>\n";
				}

				h += "<h2>Hypothèses (valeurs par défaut à confirmer par l'ingénieur)</h2>\n";
				h += "<table>\n";
				h += TableHead("<th>Réglage</th><th>Valeur</th><th>Source</th>");
				h += SettingRow("Béton armé (beton_poids)", settings.concreteWeight, 1000.0, 2, "kN/m3");
				h += SettingRow("Maçonnerie (maconnerie_poids)", settings.masonryWeight, 1000.0, 2, "kN/m3");
				h += SettingRow("Enduit, deux faces (enduit_poids)", settings.renderWeight, 1000.0, 2, "kN/m2");
				h += SettingRow("Épaisseur des dalles (dalle_ep)", settings.slabThickness, 1.0, 2, "m");
				h += SettingRow("Revêtement de sol (sol_revetement)", settings.floorFinish, 1000.0, 2, "kN/m2");
				h += SettingRow("Cloisons réparties (cloisons_reparties)", settings.spreadPartitions, 1000.0, 2,
								"kN/m2");
				h += SettingRow("Revêtement de toiture (toiture_revetement)", settings.roofFinish, 1000.0, 2, "kN/m2");
				h += SettingRow("Charpente et couverture (charpente_poids)", settings.framedRoofWeight, 1000.0, 2,
								"kN/m2");
				h += SettingRow("Volée d'escalier (volee_poids)", settings.flightWeight, 1000.0, 2, "kN/m2");
				h += SettingRow("Largeur des poutres (poutre_largeur)", settings.beamWidth, 1.0, 2, "m");
				h += SettingRow("Élancement des poutres (poutre_elancement)", settings.beamSlenderness, 1.0, 1, "");
				h += SettingRow("Portée signalée au-delà de (portee_max)", settings.beamMaxSpan, 1.0, 2, "m");
				h += SettingRow("Côté des poteaux (poteau_cote)", settings.columnSide, 1.0, 2, "m");
				h += SettingRow("Seuil de portée dans deux sens (dalle_alpha)", settings.slabAlpha, 1.0, 2, "");
				h += SettingRow("ELU, coefficient de G (elu_g)", settings.ulsG, 1.0, 2, "");
				h += SettingRow("ELU, coefficient de Q (elu_q)", settings.ulsQ, 1.0, 2, "");
				h += "</table>\n";
				h += "<p>Combinaisons : ELS = G + Q ; ELU = elu_g x G + elu_q x Q (1,35 G + 1,5 Q, Eurocode 0 et BAEL "
					 "91). ";
				h += "Sens de portée d'une dalle : rapport lx / ly comparé à dalle_alpha (0,40 au BAEL 91 ; l'Eurocode "
					 "2 retient 0,50). ";
				h += "Charges d'exploitation : table par défaut de la famille NF P 06-001, sauf ligne « regle "
					 "charge_&lt;type&gt; » du plan. ";
				h += "Le choix du règlement (Eurocode 2 ou BAEL 91) reste à confirmer avec l'ingénieur.</p>\n";

				h += "<h2>Panneaux</h2>\n<table>\n";
				h += TableHead("<th>Plan</th><th>Pièce</th><th>Genre</th><th>Usage</th><th>lx / ly</th><th>Sens</th>"
							   "<th>G (kN)</th><th>Q (kN)</th>");
				for (nk_size i = 0; i < structure.panels.Size(); ++i) {
					const NkPlanStructPanel &panel = structure.panels[i];
					h += "<tr><td>";
					h += IntegerText(panel.plane);
					h += "</td><td>";
					h += Escape(panel.room);
					h += "</td><td>";
					h += PanelKindName(panel.kind);
					h += "</td><td>";
					h += Escape(panel.usage);
					h += "</td><td class=\"n\">";
					h += FixedText(result.panels[i].alpha, 2, true);
					h += "</td><td>";
					h += result.panels[i].twoWay ? "deux" : "un";
					h += "</td><td class=\"n\">";
					h += KiloNewtonText(result.panels[i].total.g);
					h += "</td><td class=\"n\">";
					h += KiloNewtonText(result.panels[i].total.q);
					h += "</td></tr>\n";
				}
				h += "</table>\n";

				h += "<h2>Travées (poutres sur deux appuis)</h2>\n<table>\n";
				h += TableHead("<th>Plan</th><th>Travée</th><th>Portée (m)</th><th>Hauteur (m)</th><th>G (kN)</th>"
							   "<th>Q (kN)</th><th>Réaction début, ELU (kN)</th><th>Réaction fin, ELU (kN)</th>");
				bool anyLongSpan = false;
				for (nk_size i = 0; i < structure.beams.Size(); ++i) {
					const NkPlanStructBeam &beam = structure.beams[i];
					const NkPlanBeamLoad &load = result.beams[i];
					// une grande portée se voit dans le tableau : la ligne est marquée, la légende sous le tableau dit
					// quoi faire (un texte dans la cellule la faisait passer sur deux lignes)
					h += load.longSpan ? "<tr class=\"alerte\"><td>" : "<tr><td>";
					anyLongSpan = anyLongSpan || load.longSpan;
					h += IntegerText(beam.plane);
					h += "</td><td>";
					h += Escape(beam.name);
					h += "</td><td class=\"n\">";
					h += FixedText(Meters(beam.b - beam.a), 2, true);
					h += "</td><td class=\"n\">";
					h += FixedText(load.depth, 2, true);
					h += "</td><td class=\"n\">";
					h += KiloNewtonText(load.total.g);
					h += "</td><td class=\"n\">";
					h += KiloNewtonText(load.total.q);
					h += "</td><td class=\"n\">";
					h += KiloNewtonText(Combine(load.reactionA, settings).uls);
					h += "</td><td class=\"n\">";
					h += KiloNewtonText(Combine(load.reactionB, settings).uls);
					h += "</td></tr>\n";
				}
				h += "</table>\n";
				if (anyLongSpan) {
					h += "<p class=\"legende-alerte\">En rouge : grande portée, au-delà de ";
					h += FixedText(settings.beamMaxSpan.value, 2, true);
					h += " m (portee_max). Prévoir un appui intermédiaire ou la faire calculer par l'ingénieur.</p>\n";
				}

				h += "<h2>Poteaux (charge au pied)</h2>\n<table>\n";
				h += TableHead("<th>Niveau</th><th>Poteau</th><th>G (kN)</th><th>Q (kN)</th><th>ELS (kN)</th>"
							   "<th>ELU (kN)</th>");
				for (nk_size i = 0; i < structure.columns.Size(); ++i) {
					h += "<tr><td>";
					h += Escape(LevelId(building, structure, structure.columns[i].level));
					h += "</td><td>";
					h += Escape(structure.columns[i].name);
					h += "</td>";
					h += SupportCells(result.columns[i]);
					h += "</tr>\n";
				}
				h += "</table>\n";

				h += "<h2>Semelles</h2>\n<table>\n";
				h += TableHead("<th>Semelle</th><th>x (m)</th><th>y (m)</th><th>G (kN)</th><th>Q (kN)</th>"
							   "<th>ELS (kN)</th><th>ELU (kN)</th>");
				for (nk_size i = 0; i < structure.footings.Size(); ++i) {
					h += "<tr><td>";
					h += Escape(structure.footings[i].name);
					h += "</td><td class=\"n\">";
					h += FixedText(Meters(structure.footings[i].p.x), 2, true);
					h += "</td><td class=\"n\">";
					h += FixedText(Meters(structure.footings[i].p.y), 2, true);
					h += "</td>";
					h += SupportCells(result.footings[i]);
					h += "</tr>\n";
				}
				h += "</table>\n";
				h += "<p>Total appliqué : G ";
				h += KiloNewtonText(result.applied.g);
				h += " kN, Q ";
				h += KiloNewtonText(result.applied.q);
				h += " kN. Somme des semelles : G ";
				h += KiloNewtonText(result.footingSum.g);
				h += " kN, Q ";
				h += KiloNewtonText(result.footingSum.q);
				h += " kN.</p>\n";

				h += "<h2>Non traité et remarques</h2>\n<ul>\n";
				for (nk_size i = 0; i < structure.untreated.Size(); ++i) {
					h += "<li class=\"non-traite\">Non calculé : ";
					h += Escape(structure.untreated[i]);
					h += "</li>\n";
				}
				for (nk_size i = 0; i < structure.remarks.Size(); ++i) {
					h += "<li>";
					h += Escape(structure.remarks[i]);
					h += "</li>\n";
				}
				for (nk_size i = 0; i < result.remarks.Size(); ++i) {
					h += "<li>";
					h += Escape(result.remarks[i]);
					h += "</li>\n";
				}
				h += "<li>Un mur sous le milieu d'un panneau ne le porte pas ; un poteau est posé à chaque croisement "
					 "de poutres ; ";
				h += "les ouvertures ne sont pas déduites du poids des murs ; le poids d'une volée d'escalier est "
					 "compté en entier ";
				h += "sur le plancher du dessus.</li>\n</ul>\n";
				h += "</td></tr></tbody>\n</table>\n";
			}
			h += "</body>\n</html>\n";
			return h;
		}

	} // namespace plan
} // namespace nkentseu
