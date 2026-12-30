// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis — Rihen — LICENCE : Propriétaire - usage régi par le fichier LICENSE à la
// racine du dépôt
// =============================================================================

/**
 * @file NkArchive.h
 * @author TEUGUIA TADJUIDJE Rodolf Séderis
 * @brief Extraction du code source et du texte d'une archive ZIP, en un seul texte.
 * @ingroup MediaModule
 * @note Rien de neuf ici : un EPUB est déjà un ZIP, la lecture du catalogue et la décompression viennent de NkEpub.h ;
 *       ce fichier choisit d'autres entrées (du code et du texte au lieu de pages XHTML). Chaque fichier retenu est
 *       précédé de son chemin : sans ce marqueur, deux fichiers collés passeraient pour un seul ; le modèle apprend
 *       qu'un fichier a un nom et une fin, la recherche peut le citer, et un humain s'y retrouve. Les binaires, images
 *       et fichiers compilés sont écartés (des octets que le découpeur en jetons réduirait en miettes), comme les
 *       fichiers énormes (données générées, journaux) : ils pèsent lourd et n'apprennent rien.
 */

#ifndef NK_MEDIA_ARCHIVE_H
#define NK_MEDIA_ARCHIVE_H

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKMedia/Document/NkEpub.h"

namespace nkentseu {
	namespace media {

		/**
		 * @fn ExtensionDeSource
		 * @brief Dit si un nom de fichier porte une extension de code ou de texte utile (C, C++, C#, Java, Python, JS,
		 *        TS, Rust, Go, Lua, shaders, Markdown, texte, configuration, scripts de construction, .jenga).
		 * @param name Le nom ou le chemin du fichier ; la comparaison ignore la casse (.CPP vaut .cpp).
		 * @return Vrai si le nom finit par une extension de la liste et n'est pas cette extension seule.
		 * @note La liste est volontairement large : un fonds d'apprentissage mêle souvent C++, shaders, scripts de
		 *       construction et notes.
		 */
		inline bool ExtensionDeSource(const NkString &name) {
			static const char *kExt[] = {".h",	   ".hpp",	".hh",	  ".hxx",  ".c",	".cpp",	 ".cc",	  ".cxx",
										 ".cs",	   ".java", ".py",	  ".js",   ".ts",	".rs",	 ".go",	  ".lua",
										 ".glsl",  ".hlsl", ".vert",  ".frag", ".comp", ".geom", ".tesc", ".tese",
										 ".metal", ".md",	".txt",	  ".rst",  ".ini",	".cfg",	 ".yml",  ".yaml",
										 ".json",  ".xml",	".cmake", ".mk",   ".sh",	".bat",	 ".jenga"};
			const nk_size n = sizeof(kExt) / sizeof(kExt[0]);
			// Comparaison en minuscules : une archive melange souvent .CPP et .cpp.
			NkString lower = name;
			for (nk_size i = 0; i < lower.Size(); ++i) {
				char *d = (char *)lower.Data();
				if (d[i] >= 'A' && d[i] <= 'Z')
					d[i] = (char)(d[i] - 'A' + 'a');
			}
			for (nk_size i = 0; i < n; ++i) {
				const NkString e(kExt[i]);
				if (lower.Size() > e.Size() && lower.SubStr(lower.Size() - e.Size()) == e)
					return true;
			}
			return false;
		}

		/**
		 * @fn LooksLikeText
		 * @brief Dit si un contenu ressemble à du texte : aucun octet nul dans ses 4 096 premiers octets.
		 * @param s Le contenu du fichier.
		 * @return Faux si s est vide ou contient un octet nul dans ses 4 096 premiers octets ; vrai sinon.
		 * @note Aucun texte ne contient d'octet nul, et les données binaires en sont pleines : ce contrôle rattrape
		 *       les fichiers dont l'extension ment.
		 */
		inline bool LooksLikeText(const NkString &s) {
			const nk_size n = (s.Size() < 4096) ? s.Size() : 4096;
			for (nk_size i = 0; i < n; ++i)
				if (s.Data()[i] == '\0')
					return false;
			return n > 0;
		}

		/**
		 * @struct DiagArchive
		 * @brief Pourquoi des entrées d'une archive ont été écartées par ReadArchive, cause par cause.
		 * @ingroup MediaModule
		 * @note Sans cette ventilation, « 6 écartés » ne dit pas si l'archive contient autre chose que du code ou si la
		 *       décompression échoue : deux causes opposées, indistinctes au seul résultat. unreadableCatalog compte
		 *       une archive qui n'a pas pu être ouverte ; les dossiers ne sont pas comptés dans les écartés.
		 */
		struct DiagArchive {
				int64 unreadableCatalog = 0; // l'archive elle-meme n'a pas pu etre ouverte
				int64 folders = 0;
				int64 badExtension = 0;
				int64 tooLarge = 0;
				int64 decompressionFailed = 0;
				int64 notText = 0;
		};

		/**
		 * @fn ReadArchive
		 * @brief Lit une archive ZIP et rend, à la suite, le contenu de ses fichiers de code et de texte, chacun
		 * précédé d'une ligne « [fichier] chemin ».
		 * @param path Chemin de l'archive sur le disque.
		 * @param files Reçoit le nombre de fichiers retenus (remis à 0 à l'entrée).
		 * @param ignores Reçoit le nombre d'entrées écartées, hors dossiers (remis à 0 à l'entrée) : sans lui, on ne
		 *        saurait pas si l'archive a été lue ou seulement ouverte.
		 * @param maxSize Taille décompressée au-delà de laquelle une entrée est écartée (2 << 20 octets par défaut).
		 * @param diag Si non nul, ses compteurs sont augmentés, cause par cause ; il n'est pas remis à zéro.
		 * @return Le texte assemblé ; vide si le fichier ne s'ouvre pas, si la mémoire manque, si le catalogue ZIP
		 *         est illisible, ou si aucune entrée n'est retenue.
		 */
		inline NkString ReadArchive(const char *path, int64 &files, int64 &ignores, nk_size maxSize = 2u << 20,
									DiagArchive *diag = nullptr) {
			files = 0;
			ignores = 0;
			NkString text;

			FILE *f = fopen(path, "rb");
			if (!f)
				return text;
			fseek(f, 0, SEEK_END);
			const nk_size size = (nk_size)ftell(f);
			fseek(f, 0, SEEK_SET);
			uint8 *zip = (uint8 *)malloc(size);
			if (!zip) {
				fclose(f);
				return text;
			}
			const nk_size bytesRead = fread(zip, 1, size, f);
			fclose(f);

			NkVector<ZipEntry> entries;
			if (!ReadZipCatalog(zip, bytesRead, entries)) {
				if (diag)
					++diag->unreadableCatalog;
			} else {
				for (nk_size i = 0; i < entries.Size(); ++i) {
					// Un dossier est une entree de taille nulle finissant par « / ».
					if (entries[i].name.Size() == 0 || entries[i].name.Data()[entries[i].name.Size() - 1] == '/') {
						if (diag)
							++diag->folders;
						continue;
					}
					if (!ExtensionDeSource(entries[i].name)) {
						++ignores;
						if (diag)
							++diag->badExtension;
						continue;
					}
					if (entries[i].uncompressedSize > maxSize) {
						++ignores;
						if (diag)
							++diag->tooLarge;
						continue;
					}
					const NkString content = ExtractEntry(zip, bytesRead, entries[i]);
					if (content.Size() == 0) {
						++ignores;
						if (diag)
							++diag->decompressionFailed;
						continue;
					}
					if (!LooksLikeText(content)) {
						++ignores;
						if (diag)
							++diag->notText;
						continue;
					}
					// Le chemin precede le contenu : sans lui, deux fichiers colles
					// passeraient pour un seul.
					text.Append("[fichier] ");
					text.Append(entries[i].name);
					text.Append("\n\n", 2);
					text.Append(content);
					text.Append("\n\n", 2);
					++files;
				}
			}
			free(zip);
			return text;
		}

	} // namespace media
} // namespace nkentseu

#endif // NK_MEDIA_ARCHIVE_H
