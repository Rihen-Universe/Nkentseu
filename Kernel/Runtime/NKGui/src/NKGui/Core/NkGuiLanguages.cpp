/**
 * @file NkGuiLanguages.cpp
 * @brief Le mecanisme multilingue : recherche par cle, a chaud, sans fichier.
 * @details Origine : `NKCode/Shell/NkI18n.h`. Repris le 27/09, moins la lecture de
 *          fichiers -- que NKGui ne peut pas faire (pas de NKFileSystem). Voir l'en-tete
 *          de `NkGuiLanguages.h`.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#include "NKGui/Doc/NkGuiLanguages.h"

namespace nkentseu {
	namespace nkgui {

		namespace {

			struct NkTable {
					const NkGuiTranslation *t = nullptr;
					int32 n = 0;
			};

			struct NkOverrideEntry {
					NkString key;
					int32 lang = 0;
					NkString text;
			};

			struct NkState {
					static const int32 kTablesMax = 8;
					NkTable tables[kTablesMax];
					int32 nbTables = 0;
					NkVector<NkOverrideEntry> overrides;
					int32 language = 0;
					NkGuiLanguagesReport report;
			};

			NkState &E() noexcept {
				static NkState e;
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
			NkState &e = E();
			if (!table || nb <= 0 || e.nbTables >= NkState::kTablesMax)
				return false;
			e.tables[e.nbTables].t = table;
			e.tables[e.nbTables].n = nb;
			++e.nbTables;
			e.report.tables = e.nbTables;
			e.report.entries += nb;
			return true;
		}

		void NkGuiForgetLanguageTables() noexcept {
			NkState &e = E();
			for (int32 i = 0; i < NkState::kTablesMax; ++i)
				e.tables[i] = NkTable();
			e.nbTables = 0;
			e.report.tables = 0;
			e.report.entries = 0;
		}

		bool NkGuiOverride(const char *key, int32 lang, const char *text) noexcept {
			if (!key || !*key || !text || lang < 0 || lang >= kNkGuiLanguages)
				return false;
			NkState &e = E();
			for (uint32 i = 0; i < (uint32)e.overrides.Size(); ++i) {
				if (e.overrides[i].lang == lang && Eq(e.overrides[i].key.CStr(), key)) {
					// REMPLACE : deux fichiers peuvent porter la meme cle, et le
					// dernier lu doit gagner -- c'est ce qui permet a un reglage
					// personnel (`~/.nkcode/lang/`) de battre celui du depot.
					e.overrides[i].text = NkString(text);
					return true;
				}
			}

			NkOverrideEntry s;
			s.key = NkString(key);
			s.lang = lang;
			s.text = NkString(text);
			e.overrides.PushBack(s);
			e.report.overrides = (int32)e.overrides.Size();
			return true;
		}

		void NkGuiForgetOverrides() noexcept {
			NkState &e = E();
			e.overrides.Clear();
			e.report.overrides = 0;
		}

		const char *NkGuiLanguageText(const char *key) noexcept {
			NkState &e = E();
			++e.report.requests;
			if (!key || !*key)
				return "";
			const int32 L = e.language;

			// 1. LA SURCHARGE, d'abord : c'est ce qui permet de corriger un libelle
			//    sans recompiler, et donc a quelqu'un qui n'est pas developpeur de
			//    corriger sa propre langue.
			for (uint32 i = 0; i < (uint32)e.overrides.Size(); ++i) {
				if (e.overrides[i].lang == L && Eq(e.overrides[i].key.CStr(), key)) {
					++e.report.servedByOverride;
					return e.overrides[i].text.CStr();
				}
			}

			// 2. LES TABLES POSEES, dans l'ordre de pose.
			for (int32 t = 0; t < e.nbTables; ++t) {
				const NkTable &tb = e.tables[t];
				for (int32 i = 0; i < tb.n; ++i) {
					if (!Eq(tb.t[i].key, key))
						continue;
					const char *s = tb.t[i].s[L];
					if (s && *s) {
						++e.report.servedByTable;
						return s;
					}

					// 3. L'ANGLAIS, quand la colonne demandee est vide. Une colonne
					//    vide veut dire « pas encore traduit », pas « rien a
					//    afficher » : rendre l'anglais laisse l'interface UTILISABLE
					//    pendant qu'on traduit.
					const char *en = tb.t[i].s[1];
					if (en && *en) {
						++e.report.englishFallback;
						return en;
					}
					break;
				}
			}

			// 4. LA CLE. Voir l'en-tete : laid, visible, corrigeable -- tout ce
			//    qu'une chaine vide n'est pas.
			++e.report.keyFallback;
			e.report.lastWithoutTranslation = NkString(key);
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
			return E().report;
		}

		void NkGuiLanguagesResetToZero() noexcept {
			NkState &e = E();
			e.report.requests = 0;
			e.report.servedByOverride = 0;
			e.report.servedByTable = 0;
			e.report.englishFallback = 0;
			e.report.keyFallback = 0;
			e.report.lastWithoutTranslation = NkString();
		}

	} // namespace nkgui
} // namespace nkentseu
