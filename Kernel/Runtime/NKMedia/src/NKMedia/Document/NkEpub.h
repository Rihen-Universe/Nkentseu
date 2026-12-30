/**
 * @file NkEpub.h
 * @brief Lecture du texte d'un livre EPUB (une archive ZIP de pages XHTML), et les briques ZIP réutilisées ailleurs.
 * @details racine du dépôt
 * @ingroup MediaModule
 * @note Trois gestes sans bibliothèque extérieure : ouvrir le ZIP, décompresser les pages, retirer le balisage. Le
 *       fichier dépend de NKImage parce que la décompression DEFLATE du dépôt (NkDeflate) y a été écrite pour le PNG ;
 *       la réécrire ici en ferait deux, dont une moins éprouvée. Sa place juste serait NKStream (c'est un flux) ; le
 *       déplacement attend un moment calme. L'ordre des chapitres devrait venir du content.opf (la « spine ») ; on
 *       prend l'ordre du catalogue, qui le suit presque toujours. Des chapitres mélangés resteraient utilisables pour
 *       l'index, et gêneraient surtout l'entraînement, où la continuité d'un raisonnement compte.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#ifndef NK_MEDIA_EPUB_H
#define NK_MEDIA_EPUB_H

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKCore/Text/NkNumberToText.h" // numtext::NkCStrLen
#include "NKFileSystem/NkFile.h"		// NkFile::ReadAllBytes
#include "NKImage/Core/NkImage.h"
#include "NKMemory/NKMemory.h" // memory::NkAlloc, NkFree, NkCompare

// (30/12/2026) <cstdio>, <cstdlib> et <cstring> retirés : la lecture du fichier passe par NkFile, la mémoire par
// NKMemory, la longueur d'une chaîne par NkCStrLen.

namespace nkentseu {
	namespace media {

		/**
		 * @struct NkMediaZipEntry
		 * @brief Une entrée du catalogue central d'un ZIP : nom, méthode (0 stocké, 8 DEFLATE), position de l'en-tête
		 *        local, tailles compressée et décompressée.
		 * @ingroup MediaModule
		 */
		struct NkMediaZipEntry {
				NkString name; ///< Nom de l'entrée dans l'archive.
				uint32 method = 0; ///< 0 = stocké tel quel, 8 = deflate
				uint64 offsetLocal = 0; ///< Position de son en-tête local.
				uint64 compressedSize = 0; ///< Taille compressée.
				uint64 uncompressedSize = 0; ///< Taille décompressée.
		};

		/**
		 * @fn Read16
		 * @brief Lit un entier de 16 bits petit-boutiste.
		 * @param p Les deux octets ; l'appelant garantit qu'ils sont lisibles.
		 * @return La valeur.
		 */
		inline uint16 Read16(const uint8 *p) {
			return (uint16)(p[0] | (p[1] << 8));
		}

		/**
		 * @fn Read32
		 * @brief Lit un entier de 32 bits petit-boutiste.
		 * @param p Les quatre octets ; l'appelant garantit qu'ils sont lisibles.
		 * @return La valeur.
		 */
		inline uint32 Read32(const uint8 *p) {
			return (uint32)p[0] | ((uint32)p[1] << 8) | ((uint32)p[2] << 16) | ((uint32)p[3] << 24);
		}

		// -------------------------------------------------------------------------
		// Catalogue de l'archive. On part de la FIN : un ZIP se lit à l'envers, par
		// son « end of central directory », qu'on cherche à reculons parce qu'un
		// commentaire de longueur libre peut le suivre.
		// -------------------------------------------------------------------------
		/**
		 * @fn ReadZipCatalog
		 * @brief Lit le catalogue central d'un ZIP, en partant de sa fin (« end of central directory »), cherchée
		 *        à reculons sur les 66 000 derniers octets parce qu'un commentaire de longueur libre peut la suivre.
		 * @param zip Les octets de l'archive entière.
		 * @param size Leur nombre.
		 * @param out Vidé, puis reçoit les entrées lues dans l'ordre du catalogue ; la lecture s'arrête à la première
		 *        entrée tronquée ou mal signée.
		 * @return Faux si l'archive fait moins de 22 octets, si la fin de catalogue est introuvable ou pointe hors de
		 *         l'archive, ou si aucune entrée n'est lue ; vrai sinon.
		 * @note Les archives ZIP64 ne sont pas reconnues.
		 */
		inline bool ReadZipCatalog(const uint8 *zip, nk_size size, NkVector<NkMediaZipEntry> &out) {
			out.Clear();
			if (size < 22)
				return false;
			nk_size eocd = 0;
			bool found = false;
			const nk_size mini = (size > 66000) ? (size - 66000) : 0;
			for (nk_size i = size - 22 + 1; i-- > mini;) {
				if (Read32(zip + i) == 0x06054b50u) {
					eocd = i;
					found = true;
					break;
				}
			}
			if (!found)
				return false;

			const uint16 entryCount = Read16(zip + eocd + 10);
			const uint32 offsetCat = Read32(zip + eocd + 16);
			if (offsetCat >= size)
				return false;

			nk_size p = offsetCat;
			for (uint16 e = 0; e < entryCount; ++e) {
				if (p + 46 > size || Read32(zip + p) != 0x02014b50u)
					break;
				NkMediaZipEntry z;
				z.method = Read16(zip + p + 10);
				z.compressedSize = Read32(zip + p + 20);
				z.uncompressedSize = Read32(zip + p + 24);
				const uint16 nameLen = Read16(zip + p + 28);
				const uint16 lenExtra = Read16(zip + p + 30);
				const uint16 lenComm = Read16(zip + p + 32);
				z.offsetLocal = Read32(zip + p + 42);
				if (p + 46 + nameLen > size)
					break;
				z.name.Append((const char *)(zip + p + 46), nameLen);
				out.PushBack(z);
				p += 46 + nameLen + lenExtra + lenComm;
			}
			return out.Size() > 0;
		}

		/**
		 * @fn ExtractEntry
		 * @brief Extrait le contenu d'une entrée, stockée ou compressée en DEFLATE.
		 * @param zip Les octets de l'archive entière.
		 * @param size Leur nombre.
		 * @param z L'entrée, telle que rendue par ReadZipCatalog.
		 * @return Le contenu décompressé ; vide si l'en-tête local est absent ou tronqué, si la méthode n'est ni 0 ni
		 * 8, si la mémoire manque ou si la décompression échoue. Un chapitre manquant ne fait pas perdre le livre.
		 * @note Quand la taille décompressée annoncée vaut 0 (donnée seulement après les données), la place prévue est
		 *       20 fois la taille compressée plus 64 Kio.
		 */
		inline NkString ExtractEntry(const uint8 *zip, nk_size size, const NkMediaZipEntry &z) {
			NkString out;
			if (z.offsetLocal + 30 > size || Read32(zip + z.offsetLocal) != 0x04034b50u)
				return out;
			const uint16 nameLen = Read16(zip + z.offsetLocal + 26);
			const uint16 lenExtra = Read16(zip + z.offsetLocal + 28);
			const nk_size start = (nk_size)z.offsetLocal + 30 + nameLen + lenExtra;
			if (start + (nk_size)z.compressedSize > size)
				return out;

			if (z.method == 0) {
				out.Append((const char *)(zip + start), (nk_size)z.compressedSize);
				return out;
			}
			if (z.method != 8)
				return out; // ni stocké ni deflate : format exotique, on passe

			// La taille décompressée annoncée peut valoir 0 quand elle n'est donnée
			// que dans le descripteur qui SUIT les données. On prévoit alors large
			// plutôt que d'échouer : une page de livre dépasse rarement quelques
			// centaines de kilo-octets.
			nk_size cap = (nk_size)z.uncompressedSize;
			if (cap == 0)
				cap = (nk_size)z.compressedSize * 20 + (1u << 16);
			uint8 *buf = (uint8 *)memory::NkAlloc(cap);
			if (!buf)
				return out;
			usize written = 0;
			const bool ok = NkDeflate::DecompressRaw(zip + start, (usize)z.compressedSize, buf, (usize)cap, written);
			if (ok && written > 0)
				out.Append((const char *)buf, (nk_size)written);
			memory::NkFree(buf);
			return out;
		}

		// -------------------------------------------------------------------------
		// XHTML vers texte.
		//
		// On ne cherche pas à comprendre le HTML : on retire les balises, en gardant
		// les frontières qui portent du sens. Les balises de bloc (paragraphe, titre,
		// division, saut de ligne) deviennent des LIGNES VIDES, parce que c'est ce que
		// tout le reste de la chaîne Ilyana utilise comme séparateur de passage : un
		// livre dont les paragraphes ne seraient pas marqués deviendrait un bloc
		// unique, incitable et mal classé.
		// -------------------------------------------------------------------------
		/**
		 * @fn SameWord
		 * @brief Dit si le texte en p commence par mot, sans tenir compte de la casse de p.
		 * @param p Le texte à comparer.
		 * @param remaining Le nombre d'octets lisibles à partir de p.
		 * @param word Le préfixe cherché, en minuscules, terminé par un zéro.
		 * @return Vrai si les premiers octets de p (autant que la longueur de word), ramenés en minuscules, valent
		 *         word ; faux sinon.
		 */
		inline bool SameWord(const char *p, nk_size remaining, const char *word) {
			const nk_size n = numtext::NkCStrLen(word);
			if (remaining < n)
				return false;
			for (nk_size i = 0; i < n; ++i) {
				char c = p[i];
				if (c >= 'A' && c <= 'Z')
					c = (char)(c - 'A' + 'a');
				if (c != word[i])
					return false;
			}
			return true;
		}

		/**
		 * @fn XhtmlToText
		 * @brief Retire le balisage d'une page XHTML ou HTML et en garde le texte, paragraphes séparés par une ligne
		 * vide.
		 * @param html Le code de la page.
		 * @return Le texte : les balises de bloc (p, br, div, h1 à h4, li) deviennent une ligne vide, le contenu de
		 * script, style, nav, header, footer, aside, form et noscript est jeté, les retours à la ligne du source
		 * deviennent des espaces, et les entités les plus courantes sont remplacées (les autres restent telles
		 * quelles).
		 * @note La ligne vide est le séparateur de passage de toute la chaîne d'Ilyana. Les balises se reconnaissent
		 * par préfixe : « <pre » compte comme « <p », « <link » comme « <li ».
		 */
		inline NkString XhtmlToText(const NkString &html) {
			NkString out;
			out.Reserve(html.Size() / 2 + 64);
			const char *p = html.Data();
			const nk_size n = html.Size();
			nk_size i = 0;
			while (i < n) {
				if (p[i] == '<') {
					// Le contenu des scripts et des styles n'est pas du texte de
					// livre : le garder polluerait le corpus de code.
					// Le contenu de ces éléments n'est jamais du texte de lecture. Sur
					// une page web, `nav`, `header`, `footer`, `aside` et `form`
					// portent l'essentiel du bruit : menus, bandeaux, « articles
					// similaires ». Les jeter ici épargne un tri bien plus difficile
					// plus tard, quand les balises auront disparu.
					static const char *kToDrop[] = {"<script", "<style", "<nav",  "<header",
													"<footer", "<aside", "<form", "<noscript"};
					static const char *kFins[] = {"</script", "</style", "</nav",  "</header",
												  "</footer", "</aside", "</form", "</noscript"};
					int toDrop = -1;
					for (int t = 0; t < 8; ++t)
						if (SameWord(p + i, n - i, kToDrop[t])) {
							toDrop = t;
							break;
						}
					if (toDrop >= 0) {
						const char *end = kFins[toDrop];
						nk_size j = i + 1;
						while (j < n && !SameWord(p + j, n - j, end))
							++j;
						i = j;
						while (i < n && p[i] != '>')
							++i;
						if (i < n)
							++i;
						continue;
					}
					const bool block = SameWord(p + i, n - i, "<p") || SameWord(p + i, n - i, "</p") ||
									   SameWord(p + i, n - i, "<br") || SameWord(p + i, n - i, "<div") ||
									   SameWord(p + i, n - i, "</div") || SameWord(p + i, n - i, "<h1") ||
									   SameWord(p + i, n - i, "<h2") || SameWord(p + i, n - i, "<h3") ||
									   SameWord(p + i, n - i, "<h4") || SameWord(p + i, n - i, "</h1") ||
									   SameWord(p + i, n - i, "</h2") || SameWord(p + i, n - i, "</h3") ||
									   SameWord(p + i, n - i, "</h4") || SameWord(p + i, n - i, "<li") ||
									   SameWord(p + i, n - i, "</li");
					while (i < n && p[i] != '>')
						++i;
					if (i < n)
						++i;
					if (block)
						out.Append("\n\n", 2);
					continue;
				}
				if (p[i] == '&') {
					// Entités les plus fréquentes. Les autres sont laissées telles
					// quelles : mieux vaut un « &oelig; » visible qu'un caractère
					// inventé au hasard.
					struct {
							const char *e;
							const char *r;
					} tbl[] = {{"&amp;", "&"},	  {"&lt;", "<"},	 {"&gt;", ">"},		{"&quot;", "\""},
							   {"&apos;", "'"},	  {"&#39;", "'"},	 {"&nbsp;", " "},	{"&#160;", " "},
							   {"&eacute;", "é"}, {"&egrave;", "è"}, {"&agrave;", "à"}, {"&ccedil;", "ç"},
							   {"&rsquo;", "'"},  {"&laquo;", "«"},	 {"&raquo;", "»"}};

					bool replaced = false;
					for (nk_size t = 0; t < sizeof(tbl) / sizeof(tbl[0]); ++t) {
						const nk_size le = numtext::NkCStrLen(tbl[t].e);
						if (n - i >= le && memory::NkCompare(p + i, tbl[t].e, le) == 0) {
							out.Append(tbl[t].r);
							i += le;
							replaced = true;
							break;
						}
					}
					if (replaced)
						continue;
				}
				// Les retours à la ligne du source HTML ne sont que de la mise en
				// forme : dans un XHTML, seule la balise fait le paragraphe.
				out.Append((p[i] == '\n' || p[i] == '\r' || p[i] == '\t') ? ' ' : p[i]);
				++i;
			}
			return out;
		}

		/**
		 * @fn IsReadablePage
		 * @brief Dit si une entrée d'archive est une page à lire, d'après son extension.
		 * @param name Le nom de l'entrée.
		 * @return Vrai pour .xhtml, .html ou .htm, casse ignorée ; faux sinon.
		 */
		inline bool IsReadablePage(const NkString &name) {
			const nk_size pt = name.RFind(".");
			if (pt == NkString::npos)
				return false;
			NkString ext = name.SubStr(pt);
			for (nk_size i = 0; i < ext.Size(); ++i) {
				char *d = (char *)ext.Data();
				if (d[i] >= 'A' && d[i] <= 'Z')
					d[i] = (char)(d[i] - 'A' + 'a');
			}
			return ext == ".xhtml" || ext == ".html" || ext == ".htm";
		}

		// -------------------------------------------------------------------------
		// Point d'entrée : un chemin d'EPUB, le texte du livre.
		// `nbPages` rend le nombre de chapitres lus : un EPUB qui n'en rendrait
		// aucun est presque toujours un fichier protégé (DRM) et doit le dire.
		// -------------------------------------------------------------------------
		/**
		 * @fn ReadEpub
		 * @brief Lit un livre EPUB et rend son texte, pages à la suite, dans l'ordre du catalogue de l'archive.
		 * @param path Chemin du fichier EPUB.
		 * @param nbPages Reçoit le nombre de pages retenues (remis à 0 à l'entrée) ; 0 pour un EPUB lisible signale
		 *        presque toujours un fichier protégé (DRM).
		 * @return Le texte ; vide si le fichier ne s'ouvre pas, si la mémoire manque, si le catalogue est illisible ou
		 * si aucune page n'est retenue. Une page de moins de 40 caractères de texte (page de garde) est sautée.
		 */
		inline NkString ReadEpub(const char *path, int64 &nbPages) {
			nbPages = 0;
			NkString text;
			// (30/12/2026) Le fichier se lisait par fopen, fseek, ftell, malloc et fread ; il passe par NkFile, qui
			// rend un vecteur vide quand le fichier ne s'ouvre pas ou que la mémoire manque.
			const NkVector<uint8> zipBytes = NkFile::ReadAllBytes(path);
			if (zipBytes.Size() == 0)
				return text;
			const uint8 *zip = zipBytes.Data();
			const nk_size bytesRead = (nk_size)zipBytes.Size();

			NkVector<NkMediaZipEntry> entries;
			if (ReadZipCatalog(zip, bytesRead, entries)) {
				for (nk_size i = 0; i < entries.Size(); ++i) {
					if (!IsReadablePage(entries[i].name))
						continue;
					const NkString html = ExtractEntry(zip, bytesRead, entries[i]);
					if (html.Size() == 0)
						continue;
					const NkString t = XhtmlToText(html);
					if (t.Size() < 40)
						continue; // page de garde, table des matières vide, etc.
					text.Append(t);
					text.Append("\n\n", 2);
					++nbPages;
				}
			}
			return text;
		}

	} // namespace media
} // namespace nkentseu

#endif // NK_MEDIA_EPUB_H
