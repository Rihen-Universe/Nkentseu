// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    NkGuiDispositions.inl
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
#pragma once

/**
 * @file NkGuiDispositions.inl
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La lecture de la section `layout`.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-coquille.md
 * @ingroup NKGui
 */

namespace nkentseu {
	namespace nkgui {

		namespace detail {

			inline bool NkGDWordEqual(NkStringView a, const char *b) noexcept {
				usize i = 0;
				for (; i < a.Size(); ++i)
					if (b[i] == '\0' || a.Data()[i] != b[i])
						return false;
				return b[i] == '\0';
			}

			inline const NkArchiveNode *NkGDBody(const NkArchive &block) noexcept {
				const NkArchiveNode *b = block.FindNode(NkStringView(NkGuiArchive::KeyBody()));
				return (b && b->IsArray()) ? b : nullptr;
			}

			inline bool NkGDSpace(char c) noexcept {
				return c == ' ' || c == '\t' || c == '\r' || c == '\n';
			}

			/// Un nombre décimal simple, sans exposant.
			///
			/// ⚠️ ÉCRIT À LA MAIN, ET PAS `atof`. Ce dépôt a payé un `atof` qui
			///    rendait 0.0 sur « 0,9 » en fr-FR : la bibliothèque C lit le
			///    séparateur décimal de la CULTURE, un document non. Un nombre de
			///    document se lit toujours avec le point, partout sur Terre.
			inline bool NkGDCount(const char *p, uint32 &k, float32 &out) noexcept {
				const uint32 start = k;
				bool negatif = false;
				if (p[k] == '-') {
					negatif = true;
					++k;
				}
				float32 v = 0.f;
				bool aDigit = false;
				while (p[k] >= '0' && p[k] <= '9') {
					v = v * 10.f + (float32)(p[k] - '0');
					aDigit = true;
					++k;
				}
				if (p[k] == '.') {
					++k;
					float32 ech = 0.1f;
					while (p[k] >= '0' && p[k] <= '9') {
						v += (float32)(p[k] - '0') * ech;
						ech *= 0.1f;
						aDigit = true;
						++k;
					}
				}
				if (!aDigit) {
					k = start;
					return false;
				}
				out = negatif ? -v : v;
				return true;
			}

			/// `platform = Mobile`, lu depuis une tranche brute (P27, 27/09).
			///
			/// 🔴 IL FAUT UN ANALYSEUR, ET J'AI D'ABORD CRU LE CONTRAIRE. La première
			///    version lisait `sec.FindNode("platform")`, comme partout ailleurs dans
			///    le dépôt. Elle ne compilait pas, et l'erreur disait la vraie raison :
			///    `NkArchiveNode` n'a PAS de clé — il ne porte que `kind`, `value`,
			///    `object` et `array`. Le corps d'un `layout` est un TABLEAU de tranches
			///    brutes (règle T11), pas un objet à clés : `platform = Mobile` y arrive
			///    comme du texte, exactement comme `dock "outils" left 0.16`.
			///
			/// ⚠️ DONC UNE SEULE FAÇON DE LIRE CE CORPS, PAS DEUX. Mélanger `FindNode`
			///    pour un attribut et un analyseur pour l'autre aurait donné deux
			///    vérités sur « qu'est-ce qu'il y a dans un `layout` », et la première
			///    aurait rendu `nullptr` sans rien dire.
			inline bool NkGDReadPlatform(NkStringView lex, NkString &valueOut) noexcept {
				const NkString raw(lex);
				const char *p = raw.CStr();
				uint32 k = 0;
				while (NkGDSpace(p[k]))
					++k;
				const char *word = "platform";
				uint32 m = 0;
				while (word[m] && p[k + m] == word[m])
					++m;
				if (word[m] != '\0')
					return false;
				k += m;
				while (NkGDSpace(p[k]))
					++k;
				if (p[k] != '=')
					return false;
				++k;
				while (NkGDSpace(p[k]))
					++k;
				// Les guillemets sont admis (`platform = "Mobile"`) : le format les
				// accepte ailleurs, et les refuser ici aurait fait une règle de plus à
				// retenir pour rien.
				const bool quoted = (p[k] == '"');
				if (quoted)
					++k;
				valueOut = NkString();
				while (p[k] && (quoted ? (p[k] != '"') : !NkGDSpace(p[k]))) {
					const char c[2] = {p[k], '\0'};
					valueOut += c;
					++k;
				}
				return valueOut.Size() > 0u;
			}

			/// `dock "nom" cote [fraction]`, lu depuis une tranche brute.
			///
			/// ⚠️ UNE TRANCHE BRUTE, PARCE QUE `dock` N'A PAS D'ACCOLADES. Le
			///    lecteur d'archive ne fait un BLOC que d'un `Type "id" { ... }` ;
			///    `dock "scene" left 0.16` n'en est pas un, et l'archive le garde
			///    en source verbatim (règle T11). C'est la même situation que
			///    `include "x"`, et c'est la même lecture.
			inline bool NkGDReadDock(NkStringView lex, NkGuiDocking &out) noexcept {
				const NkString raw(lex);
				const char *p = raw.CStr();
				uint32 k = 0;
				while (NkGDSpace(p[k]))
					++k;
				const char *word = "dock";
				uint32 m = 0;
				while (word[m] && p[k + m] == word[m])
					++m;
				if (word[m] != '\0')
					return false;
				k += m;
				while (NkGDSpace(p[k]))
					++k;
				if (p[k] != '"')
					return false;
				++k;
				NkString name;
				while (p[k] && p[k] != '"') {
					const char c[2] = {p[k], '\0'};
					name += c;
					++k;
				}
				if (p[k] != '"' || name.Size() == 0u)
					return false;
				++k;
				while (NkGDSpace(p[k]))
					++k;
				NkString side;
				while (p[k] && !NkGDSpace(p[k])) {
					const char c[2] = {p[k], '\0'};
					side += c;
					++k;
				}
				out.panel = name;
				const NkStringView cv(side.CStr());
				if (NkGDWordEqual(cv, "center") || NkGDWordEqual(cv, "centre"))
					out.side = NkGuiSide::NK_GuiSide_Center;
				else if (NkGDWordEqual(cv, "left") || NkGDWordEqual(cv, "gauche"))
					out.side = NkGuiSide::NK_GuiSide_Left;
				else if (NkGDWordEqual(cv, "right") || NkGDWordEqual(cv, "droite"))
					out.side = NkGuiSide::NK_GuiSide_Right;
				else if (NkGDWordEqual(cv, "top") || NkGDWordEqual(cv, "haut"))
					out.side = NkGuiSide::NK_GuiSide_Top;
				else if (NkGDWordEqual(cv, "bottom") || NkGDWordEqual(cv, "bas"))
					out.side = NkGuiSide::NK_GuiSide_Bottom;
				else
					return false; // côté inconnu : l'appelant le compte et le nomme

				while (NkGDSpace(p[k]))
					++k;
				float32 f = 0.f;
				if (NkGDCount(p, k, f)) {
					out.fraction = f;
					out.aFraction = true;
				}
				return true;
			}

		} // namespace detail

		inline const char *NkGuiSideName(NkGuiSide c) noexcept {
			switch (c) {
				case NkGuiSide::NK_GuiSide_Left:
					return "gauche";
				case NkGuiSide::NK_GuiSide_Right:
					return "droite";
				case NkGuiSide::NK_GuiSide_Top:
					return "haut";
				case NkGuiSide::NK_GuiSide_Bottom:
					return "bas";
				default:
					return "centre";
			}
		}

		inline bool NkGuiReadLayouts(const NkArchive &doc, NkVector<NkGuiLayoutRule> &out,
									 NkGuiLayoutsReport &rap) noexcept {
			const NkArchiveNode *root = detail::NkGDBody(doc);
			if (!root)
				return false;
			bool found = false;
			for (uint32 i = 0; i < (uint32)root->array.Size(); ++i) {
				if (!root->array[i].IsObject() || !root->array[i].object)
					continue;
				const NkArchive &sec = *root->array[i].object;
				if (!detail::NkGDWordEqual(NkGuiArchive::TypeOf(sec), "layout"))
					continue;
				found = true;

				NkGuiLayoutRule d;
				d.name = NkString(NkGuiArchive::IdOf(sec));
				// Le nom arrive entre guillemets : on les retire, sinon aucun hôte
				// ne reconnaîtra jamais `"animation"` comme `animation`.
				if (d.name.Size() >= 2u && d.name.CStr()[0] == '"') {
					NkString bare;
					const char *p = d.name.CStr();
					for (uint32 k = 1u; k + 1u < (uint32)d.name.Size(); ++k) {
						const char c[2] = {p[k], '\0'};
						bare += c;
					}
					d.name = bare;
				}

				// ── P27 : LA CIBLE, ET ELLE ARRIVE PAR DEUX TRANSPORTS ───────
				// 🔴 CE N'EST PAS UNE HESITATION, C'EST CE QUE L'ARCHIVE FAIT. Un
				//    `layout "defaut" { ... }` A des accolades : son corps est un vrai
				//    objet, donc `platform = Mobile` y devient un couple CLÉ/VALEUR que
				//    `FindNode` trouve. Les lignes `dock "outils" left 0.16`, elles,
				//    n'ont pas d'accolades : elles tombent en TRANCHE BRUTE dans le
				//    tableau du corps (règle T11). Les deux cohabitent dans le même bloc.
				//
				//    Mesure du 27/09 : n'avoir gardé que l'analyseur de tranche donnait
				//    `Propre = oui`, `dispositions = 2`... et les DEUX dispositions à la
				//    cible `Toutes`, parce que la ligne `platform` n'était jamais dans le
				//    tableau. Le design mobile ne servait donc jamais — et rien ne
				//    rougissait, puisque rien n'était invalide. *Un attribut qu'on lit au
				//    mauvais endroit ne se plaint pas : il rend le défaut.*
				{
					const NkArchiveNode *np = sec.FindNode(NkStringView("platform"));
					if (np) {
						const NkString lex(np->Lexeme());
						NkGuiTarget c = NkGuiTarget::NK_GuiTarget_All;
						if (NkGuiTargetFromName(lex.CStr(), (uint32)lex.Size(), c)) {
							d.target = c;
						} else {
							++rap.unknownSides;
							NkString r(d.name);
							r += " : `platform` inconnu — ";
							r += lex;
							rap.rejected.PushBack(r);
						}
					}
				}

				const NkArchiveNode *body = detail::NkGDBody(sec);
				uint32 centers = 0u;
				if (body) {
					for (uint32 j = 0; j < (uint32)body->array.Size(); ++j) {
						const NkArchiveNode &n = body->array[j];
						if (n.IsObject())
							continue; // un bloc dans un `layout` : pas un amarrage
						// ── P27 : LA CIBLE DE CETTE DISPOSITION ──────────────
						// 🔴 ET ELLE SE LIT ICI, DANS LA MÊME BOUCLE QUE `dock`. Sans
						//    cette branche, la ligne `platform = Mobile` tombait dans
						//    `NkGDReadDock`, qui exige une tranche commençant par `dock` :
						//    la disposition aurait été comptée `unknownSides` et déclarée
						//    NON PROPRE pour avoir déclaré correctement sa cible. Un
						//    attribut neuf qui fait rougir le lecteur de son voisin, c'est
						//    la forme la plus coûteuse d'ajout — elle accuse le document.
						{
							NkString val;
							if (detail::NkGDReadPlatform(n.Lexeme(), val)) {
								NkGuiTarget c = NkGuiTarget::NK_GuiTarget_All;
								if (NkGuiTargetFromName(val.CStr(), (uint32)val.Size(), c)) {
									d.target = c;
								} else {
									// Même politique que pour un widget : un nom inconnu ne
									// fait pas disparaître la disposition en silence. Il
									// rejoint les refus NOMMÉS du rapport, qui existent
									// exactement pour ça.
									++rap.unknownSides;
									NkString r(d.name);
									r += " : `platform` inconnu — ";
									r += val;
									rap.rejected.PushBack(r);
								}
								continue;
							}
						}
						NkGuiDocking a;
						if (!detail::NkGDReadDock(n.Lexeme(), a)) {
							// ⚠️ ON NE DEVINE PAS LE CÔTÉ. Une ligne `dock` dont le
							//    côté est mal orthographié placerait le panneau
							//    ailleurs que demandé — et personne ne saurait
							//    pourquoi. Elle se compte et se nomme.
							++rap.unknownSides;
							NkString r(d.name);
							r += " : ligne `dock` illisible ou côté inconnu — ";
							r += NkString(n.Lexeme());
							rap.rejected.PushBack(r);
							continue;
						}
						// ⚠️ UNE FRACTION HORS DE [0,1] N'EST PAS RAMENÉE DANS LES
						//    BORNES. La corriger en silence donnerait une
						//    disposition que personne n'a dessinée ; le document
						//    doit être repris.
						if (a.aFraction && (a.fraction <= 0.f || a.fraction >= 1.f)) {
							++rap.fractionsOutOfBounds;
							NkString r(d.name);
							r += " / ";
							r += a.panel;
							r += " : fraction hors de ]0,1[";
							rap.rejected.PushBack(r);
							continue;
						}
						if (a.side == NkGuiSide::NK_GuiSide_Center) {
							++centers;
							// Le centre ne se dimensionne pas : il prend ce qui
							// reste. Une fraction sur lui dirait deux choses.
							if (a.aFraction) {
								a.aFraction = false;
								a.fraction = 0.f;
							}
						}
						d.dockings.PushBack(a);
						++rap.dockings;
					}
				}
				if (centers > 1u) {
					// ⚠️ DEUX CENTRES SONT UNE FAUTE DE CONCEPTION, pas d'écriture :
					//    la zone restante est UNE. On garde la disposition — elle
					//    reste utilisable — et on le dit.
					rap.multipleCenters += centers - 1u;
					NkString r(d.name);
					r += " : plusieurs panneaux au centre — la zone restante est UNE";
					rap.rejected.PushBack(r);
				}
				out.PushBack(d);
				++rap.layouts;
			}
			return found;
		}

	} // namespace nkgui
} // namespace nkentseu
