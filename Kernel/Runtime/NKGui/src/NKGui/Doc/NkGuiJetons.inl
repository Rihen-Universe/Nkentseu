// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// @File    NkGuiJetons.inl
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
#pragma once

/**
 * @file NkGuiJetons.inl
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief La lecture d'un thème et le registre des jetons.
 * @note Détail : Docs/site/fr/nkentseu/manuel/runtime/nkgui-jetons-langues.md
 * @ingroup NKGui
 */

namespace nkentseu {
	namespace nkgui {

		namespace detail {
			/// ⚠️ UN POINTEUR, PAS UNE COPIE — et c'est la table de l'hôte.
			///    Copier la table ici ferait deux vérités : changer de thème
			///    n'aurait aucun effet sur le montage, et le défaut serait muet.
			inline NkGuiTokenTable *&NkGTokenRegistry() noexcept {
				static NkGuiTokenTable *s_table = nullptr;
				return s_table;
			}

			/// Le `$body` d'un bloc, ou nullptr. Même forme que partout ailleurs
			/// dans cette couche : la structure de l'archive ne se redécouvre pas.
			inline const NkArchiveNode *NkGJBody(const NkArchive &block) noexcept {
				const NkArchiveNode *b = block.FindNode(NkStringView(NkGuiArchive::KeyBody()));
				return (b && b->IsArray()) ? b : nullptr;
			}

			inline bool NkGJWordEqual(NkStringView a, const char *b) noexcept {
				usize i = 0;
				for (; i < a.Size(); ++i) {
					if (b[i] == '\0' || a.Data()[i] != b[i])
						return false;
				}
				return b[i] == '\0';
			}

			/// Le lexème d'une chaîne, GUILLEMETS RETIRÉS s'il en porte.
			///
			/// ⚠️ IL EN PORTE, ET C'EST LA RAISON DE CETTE FONCTION. `sens` et le
			///    nom du jeton sont écrits entre guillemets dans le document ;
			///    les garder ferait un jeton nommé `"@info.ecrit"` que personne
			///    ne trouverait jamais — un défaut muet, puisque la résolution
			///    échouerait « normalement ».
			inline NkString NkGJBareText(NkStringView lex) noexcept {
				const char *d = lex.Data();
				usize n = lex.Size();
				if (n >= 2u && (d[0] == '"' || d[0] == '\'') && d[n - 1u] == d[0]) {
					++d;
					n -= 2u;
				}
				NkString s;
				for (usize i = 0; i < n; ++i)
					s.PushBack(d[i]);
				return s;
			}
		} // namespace detail

		inline NkGuiTokenTable *NkGuiTokensSet() noexcept {
			return detail::NkGTokenRegistry();
		}

		inline void NkGuiSetTokens(NkGuiTokenTable *table) noexcept {
			detail::NkGTokenRegistry() = table;
		}

		namespace detail {
			inline const NkGuiIconSet *&NkGIconRegistry() noexcept {
				static const NkGuiIconSet *s_set = nullptr;
				return s_set;
			}
		} // namespace detail

		inline const NkGuiIconSet *NkGuiIconsSet() noexcept {
			return detail::NkGIconRegistry();
		}

		inline void NkGuiSetIcons(const NkGuiIconSet *set) noexcept {
			detail::NkGIconRegistry() = set;
		}

		// =====================================================================
		//  LIRE UN THÈME
		// =====================================================================
		//  theme "UE5 Rihen" {
		//    jeton "@info.ecrit" {
		//      sombre = #F79A28
		//      clair  = #C97A08
		//      sens   = "ce bouton écrit une clé"
		//    }
		//  }
		//
		//  ⚠️ LA COULEUR SE LIT PAR LA PORTE DU MONTEUR, PAS PAR UNE TROISIÈME.
		//     `NkGuiColor` est déclarée plus haut dans la chaîne d'inclusion
		//     (`NkGuiMonteur.h`) ; ce fichier est inclus APRÈS elle, exprès. En
		//     écrire une ici aurait recréé le défaut que P1 vient réduire.
		inline bool NkGuiReadTheme(const NkArchive &doc, NkGuiTokenTable &table, NkGuiThemeReport &rap) noexcept {
			const NkArchiveNode *root = detail::NkGJBody(doc);
			if (!root)
				return false;
			bool found = false;
			for (uint32 i = 0; i < (uint32)root->array.Size(); ++i) {
				if (!root->array[i].IsObject() || !root->array[i].object)
					continue;
				const NkArchive &sec = *root->array[i].object;
				if (!detail::NkGJWordEqual(NkGuiArchive::TypeOf(sec), "theme"))
					continue;
				found = true;
				rap.themeName = detail::NkGJBareText(NkGuiArchive::IdOf(sec));
				const NkArchiveNode *body = detail::NkGJBody(sec);
				if (!body)
					continue;
				for (uint32 j = 0; j < (uint32)body->array.Size(); ++j) {
					if (!body->array[j].IsObject() || !body->array[j].object)
						continue;
					const NkArchive &block = *body->array[j].object;
					if (!detail::NkGJWordEqual(NkGuiArchive::TypeOf(block), "jeton"))
						continue;

					NkGuiToken tok;
					tok.name = detail::NkGJBareText(NkGuiArchive::IdOf(block));

					const NkArchiveNode *ns = block.FindNode(NkStringView("sombre"));
					if (ns)
						tok.aDark = NkGuiColor(ns->Lexeme(), tok.dark);
					const NkArchiveNode *nc = block.FindNode(NkStringView("clair"));
					if (nc)
						tok.aLight = NkGuiColor(nc->Lexeme(), tok.light);
					const NkArchiveNode *nse = block.FindNode(NkStringView("sens"));
					if (nse)
						tok.direction = detail::NkGJBareText(nse->Lexeme());

					// ⚠️ TROIS REFUS DISTINCTS, ET ILS NE SE CONFONDENT PAS.
					//    « pas de phrase » est une faute d'auteur ; « pas de
					//    couleur lisible » est une faute d'écriture ; « table
					//    pleine » est une limite de l'outil. Les mettre dans le
					//    même compteur rendrait le diagnostic inutile.
					if (tok.direction.Size() == 0u) {
						++rap.noDirection;
						NkString r = tok.name;
						r.Append(" : aucun `sens` — un jeton sans phrase ne dit pas "
								 "QUELLE information il porte");
						rap.rejected.PushBack(r);
						continue;
					}
					if (!tok.aDark && !tok.aLight) {
						++rap.noValue;
						NkString r = tok.name;
						r.Append(" : ni `sombre` ni `clair` lisible");
						rap.rejected.PushBack(r);
						continue;
					}
					if (!table.Add(tok)) {
						++rap.overflowed;
						NkString r = tok.name;
						r.Append(" : table de jetons pleine");
						rap.rejected.PushBack(r);
						continue;
					}
					++rap.tokens;
				}
			}
			return found;
		}

	} // namespace nkgui
} // namespace nkentseu
