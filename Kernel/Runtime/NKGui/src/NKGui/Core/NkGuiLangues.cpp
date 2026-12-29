// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// -----------------------------------------------------------------------------
// @File    NkGuiLangues.cpp
// @Brief   Le mecanisme multilingue : recherche par cle, a chaud, sans fichier.
// @Author  TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// @License Proprietary - All Rights Reserved (see LICENSE)
//
// Origine : `NKCode/Shell/NkI18n.h`. Repris le 27/09, moins la lecture de
// fichiers -- que NKGui ne peut pas faire (pas de NKFileSystem). Voir l'en-tete
// de `NkGuiLangues.h`.
// -----------------------------------------------------------------------------

#include "NKGui/Doc/NkGuiLangues.h"

namespace nkentseu {
	namespace nkgui {

		namespace {

			struct Table {
					const NkGuiTranslation *t = nullptr;
					int32 n = 0;
			};

			struct Surcharge {
					NkString key;
					int32 lang = 0;
					NkString text;
			};

			struct State {
					static const int32 kTablesMax = 8;
					Table tables[kTablesMax];
					int32 nbTables = 0;
					NkVector<Surcharge> surcharges;
					int32 language = 0;
					NkGuiLanguagesReport rap;
			};

			State &E() noexcept {
				static State e;
				return e;
			}

			/// Comparaison EXACTE, sensible a la casse.
			///
			/// ⚠️ SENSIBLE A LA CASSE, ET C'EST VOULU. Une cle n'est pas un mot du
			///    vocabulaire du format (`on = Click`, ou l'insensibilite est un
			///    confort) : c'est un identifiant. Deux cles qui ne different que par
			///    la casse doivent rester deux cles -- sinon `design.Enregistrer`
			///    ecraserait `design.enregistrer` en silence, et le mauvais libelle
			///    s'afficherait sans que rien ne le dise.
			bool Eq(const char *a, const char *b) noexcept {
				if (!a || !b)
					return false;
				while (*a && *b) {
					if (*a != *b)
						return false;
					++a;
					++b;
				}

				return *a == '\0' && *b == '\0';
			}

		} // namespace

		const char *NkGuiLanguageCode(int32 lang) noexcept {
			static const char *c[kNkGuiLanguages] = {"fr", "en", "es", "pt", "de", "it", "ru", "gom"};
			return (lang >= 0 && lang < kNkGuiLanguages) ? c[lang] : "en";
		}

		const char *const *NkGuiLanguageNames() noexcept {
			// Chaque langue dans SA propre langue : c'est ainsi qu'un utilisateur
			// retrouve la sienne dans une liste qu'il ne sait pas lire.
			static const char *n[kNkGuiLanguages] = {"Français", "English",	 "Español", "Português",
													 "Deutsch",	 "Italiano", "Русский", "Ghɔmáláʼ"};
			return n;
		}

		int32 NkGuiLanguage() noexcept {
			return E().language;
		}

		void NkGuiSetLanguage(int32 lang) noexcept {
			E().language = (lang >= 0 && lang < kNkGuiLanguages) ? lang : 0;
		}

		bool NkGuiSetLanguageTable(const NkGuiTranslation *table, int32 nb) noexcept {
			State &e = E();
			if (!table || nb <= 0 || e.nbTables >= State::kTablesMax)
				return false;
			e.tables[e.nbTables].t = table;
			e.tables[e.nbTables].n = nb;
			++e.nbTables;
			e.rap.tables = e.nbTables;
			e.rap.entries += nb;
			return true;
		}

		void NkGuiForgetLanguageTables() noexcept {
			State &e = E();
			for (int32 i = 0; i < State::kTablesMax; ++i)
				e.tables[i] = Table();
			e.nbTables = 0;
			e.rap.tables = 0;
			e.rap.entries = 0;
		}

		bool NkGuiOverride(const char *key, int32 lang, const char *text) noexcept {
			if (!key || !*key || !text || lang < 0 || lang >= kNkGuiLanguages)
				return false;
			State &e = E();
			for (uint32 i = 0; i < (uint32)e.surcharges.Size(); ++i) {
				if (e.surcharges[i].lang == lang && Eq(e.surcharges[i].key.CStr(), key)) {
					// REMPLACE : deux fichiers peuvent porter la meme cle, et le
					// dernier lu doit gagner -- c'est ce qui permet a un reglage
					// personnel (`~/.nkcode/lang/`) de battre celui du depot.
					e.surcharges[i].text = NkString(text);
					return true;
				}
			}

			Surcharge s;
			s.key = NkString(key);
			s.lang = lang;
			s.text = NkString(text);
			e.surcharges.PushBack(s);
			e.rap.surcharges = (int32)e.surcharges.Size();
			return true;
		}

		void NkGuiForgetOverrides() noexcept {
			State &e = E();
			e.surcharges.Clear();
			e.rap.surcharges = 0;
		}

		const char *NkGuiLanguageText(const char *key) noexcept {
			State &e = E();
			++e.rap.requests;
			if (!key || !*key)
				return "";
			const int32 L = e.language;

			// 1. LA SURCHARGE, d'abord : c'est ce qui permet de corriger un libelle
			//    sans recompiler, et donc a quelqu'un qui n'est pas developpeur de
			//    corriger sa propre langue.
			for (uint32 i = 0; i < (uint32)e.surcharges.Size(); ++i) {
				if (e.surcharges[i].lang == L && Eq(e.surcharges[i].key.CStr(), key)) {
					++e.rap.servedByOverride;
					return e.surcharges[i].text.CStr();
				}
			}

			// 2. LES TABLES POSEES, dans l'ordre de pose.
			for (int32 t = 0; t < e.nbTables; ++t) {
				const Table &tb = e.tables[t];
				for (int32 i = 0; i < tb.n; ++i) {
					if (!Eq(tb.t[i].key, key))
						continue;
					const char *s = tb.t[i].s[L];
					if (s && *s) {
						++e.rap.servedByTable;
						return s;
					}

					// 3. L'ANGLAIS, quand la colonne demandee est vide. Une colonne
					//    vide veut dire « pas encore traduit », pas « rien a
					//    afficher » : rendre l'anglais laisse l'interface UTILISABLE
					//    pendant qu'on traduit.
					const char *en = tb.t[i].s[1];
					if (en && *en) {
						++e.rap.englishFallback;
						return en;
					}
					break;
				}
			}

			// 4. LA CLE. Voir l'en-tete : laid, visible, corrigeable -- tout ce
			//    qu'une chaine vide n'est pas.
			++e.rap.keyFallback;
			e.rap.lastWithoutTranslation = NkString(key);
			return key;
		}

		uint32 NkGuiLoadOverrides(const char *text, uint32 size, int32 lang) noexcept {
			if (!text || size == 0u || lang < 0 || lang >= kNkGuiLanguages)
				return 0u;
			uint32 kept = 0u;
			uint32 i = 0u;

			while (i < size) {
				// La ligne : de `i` au prochain saut. On accepte LF et CRLF sans le
				// dire -- un fichier de traduction voyage entre machines, et le faire
				// echouer sur un retour chariot serait une cruaute gratuite.
				uint32 end = i;
				while (end < size && text[end] != '\n')
					++end;
				uint32 d = i, f = end;
				while (f > d && (text[f - 1] == '\r' || text[f - 1] == ' ' || text[f - 1] == '\t'))
					--f;
				while (d < f && (text[d] == ' ' || text[d] == '\t'))
					++d;
				i = end + 1u;
				if (d >= f)
					continue; // ligne vide
				if (text[d] == '#' || (text[d] == '/' && d + 1 < f && text[d + 1] == '/'))
					continue; // commentaire
				// LE PREMIER `=` SEULEMENT. Une valeur a parfaitement le droit d'en
				// contenir (`raccourci=Ctrl+= pour agrandir`) : couper au dernier, ou
				// refuser la ligne, perdrait des libelles legitimes en silence.
				uint32 eq = d;
				while (eq < f && text[eq] != '=')
					++eq;
				if (eq >= f)
					continue; // pas de `=` : ce n'est pas une paire
				uint32 kf = eq;
				while (kf > d && (text[kf - 1] == ' ' || text[kf - 1] == '\t'))
					--kf;
				uint32 vd = eq + 1u;
				while (vd < f && (text[vd] == ' ' || text[vd] == '\t'))
					++vd;
				if (kf <= d)
					continue; // cle vide
				NkString key(text + d, (NkString::SizeType)(kf - d));
				NkString val(text + vd, (NkString::SizeType)(f - vd));
				if (NkGuiOverride(key.CStr(), lang, val.CStr()))
					++kept;
			}

			return kept;
		}

		NkString NkGuiStableShape(const NkString &text) noexcept {
			const char *s = text.CStr();
			if (s && s[0] == '@' && s[1] == 't' && s[2] == ':' && s[3] != '\0')
				return NkString(s + 3);
			return text;
		}

		const NkGuiLanguagesReport &NkGuiLanguagesSnapshot() noexcept {
			return E().rap;
		}

		void NkGuiLanguagesResetToZero() noexcept {
			State &e = E();
			e.rap.requests = 0;
			e.rap.servedByOverride = 0;
			e.rap.servedByTable = 0;
			e.rap.englishFallback = 0;
			e.rap.keyFallback = 0;
			e.rap.lastWithoutTranslation = NkString();
		}

	} // namespace nkgui
} // namespace nkentseu

// =============================================================================
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
