// =============================================================================
// AUTEUR : Rihen — LICENCE : Propriétaire - usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkEpub.h
 * @brief Lecture du texte d'un livre EPUB (une archive ZIP de pages XHTML), et les briques ZIP réutilisées ailleurs.
 * @ingroup MediaModule
 * @note Trois gestes sans bibliothèque extérieure : ouvrir le ZIP, décompresser les pages, retirer le balisage. Le
 *       fichier dépend de NKImage parce que la décompression DEFLATE du dépôt (NkDeflate) y a été écrite pour le PNG ;
 *       la réécrire ici en ferait deux, dont une moins éprouvée. Sa place juste serait NKStream (c'est un flux) ; le
 *       déplacement attend un moment calme. L'ordre des chapitres devrait venir du content.opf (la « spine ») ; on
 *       prend l'ordre du catalogue, qui le suit presque toujours. Des chapitres mélangés resteraient utilisables pour
 *       l'index, et gêneraient surtout l'entraînement, où la continuité d'un raisonnement compte.
 */

#ifndef NK_MEDIA_EPUB_H
#define NK_MEDIA_EPUB_H

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKImage/Core/NkImage.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace nkentseu {
	namespace media {


	/**
	 * @brief Une entrée du catalogue central d'un ZIP : nom, méthode (0 stocké, 8 DEFLATE), position de l'en-tête
	 *        local, tailles compressée et décompressée.
	 * @ingroup MediaModule
	 */
	struct EntreeZip {
		NkString nom;
		uint32 methode = 0;	 // 0 = stocké tel quel, 8 = deflate
		uint64 offsetLocal = 0;
		uint64 tailleComp = 0;
		uint64 tailleDecomp = 0;
	};

	/**
	 * @brief Lit un entier de 16 bits petit-boutiste.
	 * @param p Les deux octets ; l'appelant garantit qu'ils sont lisibles.
	 * @return La valeur.
	 */
	inline uint16 Lire16(const uint8 *p) { return (uint16)(p[0] | (p[1] << 8)); }
	/**
	 * @brief Lit un entier de 32 bits petit-boutiste.
	 * @param p Les quatre octets ; l'appelant garantit qu'ils sont lisibles.
	 * @return La valeur.
	 */
	inline uint32 Lire32(const uint8 *p) {
		return (uint32)p[0] | ((uint32)p[1] << 8) | ((uint32)p[2] << 16) | ((uint32)p[3] << 24);
	}

	// -------------------------------------------------------------------------
	// Catalogue de l'archive. On part de la FIN : un ZIP se lit à l'envers, par
	// son « end of central directory », qu'on cherche à reculons parce qu'un
	// commentaire de longueur libre peut le suivre.
	// -------------------------------------------------------------------------
	/**
	 * @brief Lit le catalogue central d'un ZIP, en partant de sa fin (« end of central directory »), cherchée à
	 *        reculons sur les 66 000 derniers octets parce qu'un commentaire de longueur libre peut la suivre.
	 * @param zip Les octets de l'archive entière.
	 * @param taille Leur nombre.
	 * @param out Vidé, puis reçoit les entrées lues dans l'ordre du catalogue ; la lecture s'arrête à la première
	 *        entrée tronquée ou mal signée.
	 * @return Faux si l'archive fait moins de 22 octets, si la fin de catalogue est introuvable ou pointe hors de
	 *         l'archive, ou si aucune entrée n'est lue ; vrai sinon.
	 * @note Les archives ZIP64 ne sont pas reconnues.
	 */
	inline bool LireCatalogueZip(const uint8 *zip, nk_size taille, NkVector<EntreeZip> &out) {
		out.Clear();
		if (taille < 22)
			return false;
		nk_size eocd = 0;
		bool trouve = false;
		const nk_size mini = (taille > 66000) ? (taille - 66000) : 0;
		for (nk_size i = taille - 22 + 1; i-- > mini;) {
			if (Lire32(zip + i) == 0x06054b50u) {
				eocd = i;
				trouve = true;
				break;
			}
		}
		if (!trouve)
			return false;

		const uint16 nbEntrees = Lire16(zip + eocd + 10);
		const uint32 offsetCat = Lire32(zip + eocd + 16);
		if (offsetCat >= taille)
			return false;

		nk_size p = offsetCat;
		for (uint16 e = 0; e < nbEntrees; ++e) {
			if (p + 46 > taille || Lire32(zip + p) != 0x02014b50u)
				break;
			EntreeZip z;
			z.methode = Lire16(zip + p + 10);
			z.tailleComp = Lire32(zip + p + 20);
			z.tailleDecomp = Lire32(zip + p + 24);
			const uint16 lenNom = Lire16(zip + p + 28);
			const uint16 lenExtra = Lire16(zip + p + 30);
			const uint16 lenComm = Lire16(zip + p + 32);
			z.offsetLocal = Lire32(zip + p + 42);
			if (p + 46 + lenNom > taille)
				break;
			z.nom.Append((const char *)(zip + p + 46), lenNom);
			out.PushBack(z);
			p += 46 + lenNom + lenExtra + lenComm;
		}
		return out.Size() > 0;
	}

	/**
	 * @brief Extrait le contenu d'une entrée, stockée ou compressée en DEFLATE.
	 * @param zip Les octets de l'archive entière.
	 * @param taille Leur nombre.
	 * @param z L'entrée, telle que rendue par LireCatalogueZip.
	 * @return Le contenu décompressé ; vide si l'en-tête local est absent ou tronqué, si la méthode n'est ni 0 ni 8,
	 *         si la mémoire manque ou si la décompression échoue. Un chapitre manquant ne fait pas perdre le livre.
	 * @note Quand la taille décompressée annoncée vaut 0 (donnée seulement après les données), la place prévue est
	 *       20 fois la taille compressée plus 64 Kio.
	 */
	inline NkString ExtraireEntree(const uint8 *zip, nk_size taille, const EntreeZip &z) {
		NkString out;
		if (z.offsetLocal + 30 > taille || Lire32(zip + z.offsetLocal) != 0x04034b50u)
			return out;
		const uint16 lenNom = Lire16(zip + z.offsetLocal + 26);
		const uint16 lenExtra = Lire16(zip + z.offsetLocal + 28);
		const nk_size debut = (nk_size)z.offsetLocal + 30 + lenNom + lenExtra;
		if (debut + (nk_size)z.tailleComp > taille)
			return out;

		if (z.methode == 0) {
			out.Append((const char *)(zip + debut), (nk_size)z.tailleComp);
			return out;
		}
		if (z.methode != 8)
			return out; // ni stocké ni deflate : format exotique, on passe

		// La taille décompressée annoncée peut valoir 0 quand elle n'est donnée
		// que dans le descripteur qui SUIT les données. On prévoit alors large
		// plutôt que d'échouer : une page de livre dépasse rarement quelques
		// centaines de kilo-octets.
		nk_size cap = (nk_size)z.tailleDecomp;
		if (cap == 0)
			cap = (nk_size)z.tailleComp * 20 + (1u << 16);
		uint8 *buf = (uint8 *)malloc(cap);
		if (!buf)
			return out;
		usize ecrit = 0;
		const bool ok = NkDeflate::DecompressRaw(zip + debut, (usize)z.tailleComp, buf, (usize)cap, ecrit);
		if (ok && ecrit > 0)
			out.Append((const char *)buf, (nk_size)ecrit);
		free(buf);
		return out;
	}

	// -------------------------------------------------------------------------
	// XHTML vers texte.
	//
	// On ne cherche pas à comprendre le HTML : on retire les balises, en gardant
	// les frontières qui portent du sens. Les balises de bloc (paragraphe, titre,
	// division, saut de ligne) deviennent des LIGNES VIDES, parce que c'est ce que
	// tout le reste de la chaîne Ilyana utilise comme séparateur de passage — un
	// livre dont les paragraphes ne seraient pas marqués deviendrait un bloc
	// unique, incitable et mal classé.
	// -------------------------------------------------------------------------
	/**
	 * @brief Dit si le texte en p commence par mot, sans tenir compte de la casse de p.
	 * @param p Le texte à comparer.
	 * @param reste Le nombre d'octets lisibles à partir de p.
	 * @param mot Le préfixe cherché, en minuscules, terminé par un zéro.
	 * @return Vrai si les strlen(mot) premiers octets de p, ramenés en minuscules, valent mot ; faux sinon.
	 */
	inline bool MemeMot(const char *p, nk_size reste, const char *mot) {
		const nk_size n = strlen(mot);
		if (reste < n)
			return false;
		for (nk_size i = 0; i < n; ++i) {
			char c = p[i];
			if (c >= 'A' && c <= 'Z')
				c = (char)(c - 'A' + 'a');
			if (c != mot[i])
				return false;
		}
		return true;
	}

	/**
	 * @brief Retire le balisage d'une page XHTML ou HTML et en garde le texte, paragraphes séparés par une ligne vide.
	 * @param html Le code de la page.
	 * @return Le texte : les balises de bloc (p, br, div, h1 à h4, li) deviennent une ligne vide, le contenu de script,
	 *         style, nav, header, footer, aside, form et noscript est jeté, les retours à la ligne du source deviennent
	 *         des espaces, et les entités les plus courantes sont remplacées (les autres restent telles quelles).
	 * @note La ligne vide est le séparateur de passage de toute la chaîne d'Ilyana. Les balises se reconnaissent par
	 *       préfixe : « <pre » compte comme « <p », « <link » comme « <li ».
	 */
	inline NkString XhtmlVersTexte(const NkString &html) {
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
				// portent l'essentiel du bruit — menus, bandeaux, « articles
				// similaires ». Les jeter ici épargne un tri bien plus difficile
				// plus tard, quand les balises auront disparu.
				static const char *kAJeter[] = {"<script", "<style", "<nav", "<header",
												"<footer", "<aside", "<form",	"<noscript"};
				static const char *kFins[] = {"</script", "</style", "</nav", "</header",
											  "</footer", "</aside", "</form",	"</noscript"};
				int aJeter = -1;
				for (int t = 0; t < 8; ++t)
					if (MemeMot(p + i, n - i, kAJeter[t])) {
						aJeter = t;
						break;
					}
				if (aJeter >= 0) {
					const char *fin = kFins[aJeter];
					nk_size j = i + 1;
					while (j < n && !MemeMot(p + j, n - j, fin))
						++j;
					i = j;
					while (i < n && p[i] != '>')
						++i;
					if (i < n)
						++i;
					continue;
				}
				const bool bloc = MemeMot(p + i, n - i, "<p") || MemeMot(p + i, n - i, "</p") ||
								  MemeMot(p + i, n - i, "<br") || MemeMot(p + i, n - i, "<div") ||
								  MemeMot(p + i, n - i, "</div") || MemeMot(p + i, n - i, "<h1") ||
								  MemeMot(p + i, n - i, "<h2") || MemeMot(p + i, n - i, "<h3") ||
								  MemeMot(p + i, n - i, "<h4") || MemeMot(p + i, n - i, "</h1") ||
								  MemeMot(p + i, n - i, "</h2") || MemeMot(p + i, n - i, "</h3") ||
								  MemeMot(p + i, n - i, "</h4") || MemeMot(p + i, n - i, "<li") ||
								  MemeMot(p + i, n - i, "</li");
				while (i < n && p[i] != '>')
					++i;
				if (i < n)
					++i;
				if (bloc)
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
				} tbl[] = {{"&amp;", "&"},	 {"&lt;", "<"},		{"&gt;", ">"},	  {"&quot;", "\""},
						   {"&apos;", "'"},	 {"&#39;", "'"},	{"&nbsp;", " "},  {"&#160;", " "},
						   {"&eacute;", "é"}, {"&egrave;", "è"}, {"&agrave;", "à"}, {"&ccedil;", "ç"},
						   {"&rsquo;", "'"},  {"&laquo;", "«"},	 {"&raquo;", "»"}};
				bool remplace = false;
				for (nk_size t = 0; t < sizeof(tbl) / sizeof(tbl[0]); ++t) {
					const nk_size le = strlen(tbl[t].e);
					if (n - i >= le && memcmp(p + i, tbl[t].e, le) == 0) {
						out.Append(tbl[t].r);
						i += le;
						remplace = true;
						break;
					}
				}
				if (remplace)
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
	 * @brief Dit si une entrée d'archive est une page à lire, d'après son extension.
	 * @param nom Le nom de l'entrée.
	 * @return Vrai pour .xhtml, .html ou .htm, casse ignorée ; faux sinon.
	 */
	inline bool EstPageLisible(const NkString &nom) {
		const nk_size pt = nom.RFind(".");
		if (pt == NkString::npos)
			return false;
		NkString ext = nom.SubStr(pt);
		for (nk_size i = 0; i < ext.Size(); ++i) {
			char *d = (char *)ext.Data();
			if (d[i] >= 'A' && d[i] <= 'Z')
				d[i] = (char)(d[i] - 'A' + 'a');
		}
		return ext == ".xhtml" || ext == ".html" || ext == ".htm";
	}

	// -------------------------------------------------------------------------
	// Point d'entrée : un chemin d'EPUB, le texte du livre.
	// `nbPages` rend le nombre de chapitres lus — un EPUB qui n'en rendrait
	// aucun est presque toujours un fichier protégé (DRM) et doit le dire.
	// -------------------------------------------------------------------------
	/**
	 * @brief Lit un livre EPUB et rend son texte, pages à la suite, dans l'ordre du catalogue de l'archive.
	 * @param chemin Chemin du fichier EPUB.
	 * @param nbPages Reçoit le nombre de pages retenues (remis à 0 à l'entrée) ; 0 pour un EPUB lisible signale
	 *        presque toujours un fichier protégé (DRM).
	 * @return Le texte ; vide si le fichier ne s'ouvre pas, si la mémoire manque, si le catalogue est illisible ou si
	 *         aucune page n'est retenue. Une page de moins de 40 caractères de texte (page de garde) est sautée.
	 */
	inline NkString LireEpub(const char *chemin, int64 &nbPages) {
		nbPages = 0;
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
		if (LireCatalogueZip(zip, lu, entrees)) {
			for (nk_size i = 0; i < entrees.Size(); ++i) {
				if (!EstPageLisible(entrees[i].nom))
					continue;
				const NkString html = ExtraireEntree(zip, lu, entrees[i]);
				if (html.Size() == 0)
					continue;
				const NkString t = XhtmlVersTexte(html);
				if (t.Size() < 40)
					continue; // page de garde, table des matières vide, etc.
				texte.Append(t);
				texte.Append("\n\n", 2);
				++nbPages;
			}
		}
		free(zip);
		return texte;
	}

	} // namespace media
} // namespace nkentseu

#endif // NK_MEDIA_EPUB_H
