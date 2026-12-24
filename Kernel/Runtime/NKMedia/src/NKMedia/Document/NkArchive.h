// =============================================================================
// AUTEUR : Rihen — LICENCE : Propriétaire - usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkArchive.h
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
		 * @brief Dit si un nom de fichier porte une extension de code ou de texte utile (C, C++, C#, Java, Python, JS,
		 *        TS, Rust, Go, Lua, shaders, Markdown, texte, configuration, scripts de construction, .jenga).
		 * @param nom Le nom ou le chemin du fichier ; la comparaison ignore la casse (.CPP vaut .cpp).
		 * @return Vrai si le nom finit par une extension de la liste et n'est pas cette extension seule.
		 * @note La liste est volontairement large : un fonds d'apprentissage mêle souvent C++, shaders, scripts de
		 *       construction et notes.
		 */
		inline bool ExtensionDeSource(const NkString &nom) {
			static const char *kExt[] = {".h",	 ".hpp", ".hh",	  ".hxx", ".c",	   ".cpp",	".cc",	 ".cxx",
										 ".cs",	 ".java", ".py",  ".js",  ".ts",   ".rs",	".go",	 ".lua",
										 ".glsl", ".hlsl", ".vert", ".frag", ".comp", ".geom", ".tesc", ".tese",
										 ".metal", ".md",  ".txt",	".rst", ".ini",	 ".cfg",  ".yml",  ".yaml",
										 ".json", ".xml",  ".cmake", ".mk",	 ".sh",	 ".bat",  ".jenga"};
			const nk_size n = sizeof(kExt) / sizeof(kExt[0]);
			// Comparaison en minuscules : une archive melange souvent .CPP et .cpp.
			NkString bas = nom;
			for (nk_size i = 0; i < bas.Size(); ++i) {
				char *d = (char *)bas.Data();
				if (d[i] >= 'A' && d[i] <= 'Z')
					d[i] = (char)(d[i] - 'A' + 'a');
			}
			for (nk_size i = 0; i < n; ++i) {
				const NkString e(kExt[i]);
				if (bas.Size() > e.Size() && bas.SubStr(bas.Size() - e.Size()) == e)
					return true;
			}
			return false;
		}

		/**
		 * @brief Dit si un contenu ressemble à du texte : aucun octet nul dans ses 4 096 premiers octets.
		 * @param s Le contenu du fichier.
		 * @return Faux si s est vide ou contient un octet nul dans ses 4 096 premiers octets ; vrai sinon.
		 * @note Aucun texte ne contient d'octet nul, et les données binaires en sont pleines : ce contrôle rattrape
		 *       les fichiers dont l'extension ment.
		 */
		inline bool RessembleADuTexte(const NkString &s) {
			const nk_size n = (s.Size() < 4096) ? s.Size() : 4096;
			for (nk_size i = 0; i < n; ++i)
				if (s.Data()[i] == '\0')
					return false;
			return n > 0;
		}

		/**
		 * @brief Pourquoi des entrées d'une archive ont été écartées par LireArchive, cause par cause.
		 * @ingroup MediaModule
		 * @note Sans cette ventilation, « 6 écartés » ne dit pas si l'archive contient autre chose que du code ou si la
		 *       décompression échoue : deux causes opposées, indistinctes au seul résultat. catalogueIllisible compte
		 *       une archive qui n'a pas pu être ouverte ; les dossiers ne sont pas comptés dans les écartés.
		 */
		struct DiagArchive {
			int64 catalogueIllisible = 0; // l'archive elle-meme n'a pas pu etre ouverte
			int64 dossiers = 0;
			int64 mauvaiseExtension = 0;
			int64 tropGros = 0;
			int64 decompressionRatee = 0;
			int64 pasDuTexte = 0;
		};

		/**
		 * @brief Lit une archive ZIP et rend, à la suite, le contenu de ses fichiers de code et de texte, chacun précédé
		 *        d'une ligne « [fichier] chemin ».
		 * @param chemin Chemin de l'archive sur le disque.
		 * @param fichiers Reçoit le nombre de fichiers retenus (remis à 0 à l'entrée).
		 * @param ignores Reçoit le nombre d'entrées écartées, hors dossiers (remis à 0 à l'entrée) : sans lui, on ne
		 *        saurait pas si l'archive a été lue ou seulement ouverte.
		 * @param tailleMax Taille décompressée au-delà de laquelle une entrée est écartée (2 << 20 octets par défaut).
		 * @param diag Si non nul, ses compteurs sont augmentés, cause par cause ; il n'est pas remis à zéro.
		 * @return Le texte assemblé ; vide si le fichier ne s'ouvre pas, si la mémoire manque, si le catalogue ZIP
		 *         est illisible, ou si aucune entrée n'est retenue.
		 */
		inline NkString LireArchive(const char *chemin, int64 &fichiers, int64 &ignores,
									nk_size tailleMax = 2u << 20, DiagArchive *diag = nullptr) {
			fichiers = 0;
			ignores = 0;
			NkString texte;

			FILE *f = fopen(chemin, "rb");
			if (!f)
				return texte;
			fseek(f, 0, SEEK_END);
			const nk_size taille = (nk_size)ftell(f);
			fseek(f, 0, SEEK_SET);
			uint8 *zip = (uint8 *)malloc(taille);
			if (!zip) {
				fclose(f);
				return texte;
			}
			const nk_size lu = fread(zip, 1, taille, f);
			fclose(f);

			NkVector<EntreeZip> entrees;
			if (!LireCatalogueZip(zip, lu, entrees)) {
				if (diag)
					++diag->catalogueIllisible;
			} else {
				for (nk_size i = 0; i < entrees.Size(); ++i) {
					// Un dossier est une entree de taille nulle finissant par « / ».
					if (entrees[i].nom.Size() == 0 ||
						entrees[i].nom.Data()[entrees[i].nom.Size() - 1] == '/') {
						if (diag)
							++diag->dossiers;
						continue;
					}
					if (!ExtensionDeSource(entrees[i].nom)) {
						++ignores;
						if (diag)
							++diag->mauvaiseExtension;
						continue;
					}
					if (entrees[i].tailleDecomp > tailleMax) {
						++ignores;
						if (diag)
							++diag->tropGros;
						continue;
					}
					const NkString contenu = ExtraireEntree(zip, lu, entrees[i]);
					if (contenu.Size() == 0) {
						++ignores;
						if (diag)
							++diag->decompressionRatee;
						continue;
					}
					if (!RessembleADuTexte(contenu)) {
						++ignores;
						if (diag)
							++diag->pasDuTexte;
						continue;
					}
					// Le chemin precede le contenu : sans lui, deux fichiers colles
					// passeraient pour un seul.
					texte.Append("[fichier] ");
					texte.Append(entrees[i].nom);
					texte.Append("\n\n", 2);
					texte.Append(contenu);
					texte.Append("\n\n", 2);
					++fichiers;
				}
			}
			free(zip);
			return texte;
		}

	} // namespace media
} // namespace nkentseu

#endif // NK_MEDIA_ARCHIVE_H
