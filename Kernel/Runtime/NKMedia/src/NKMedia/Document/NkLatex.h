/**
 * @file NkLatex.h
 * @brief Extraction du texte d'une source LaTeX, en suivant ses \input et \include.
 * @details racine du dépôt
 * @ingroup MediaModule
 * @note Pour les sciences, la source vaut mieux que le PDF : un PDF ne contient que des glyphes posés à des
 *       coordonnées, où une formule perd sa structure ; le .tex dit ce qu'elle est. Les titres deviennent des
 *       paragraphes ordinaires (ils portent le sujet de la suite) ; la ligne vide de LaTeX marque déjà le paragraphe,
 *       comme le séparateur du reste de la chaîne. Le préambule, les commentaires et les commandes de mise en page
 *       sont jetés. Les \input et \include sont suivis : un livre découpé en un fichier par chapitre ne rendrait
 *       sinon que sa page de titre. Écart connu entre l'intention et le code : l'ancien en-tête disait les formules
 *       « conservées telles quelles », mais les commandes y sont retirées comme ailleurs (\frac{a}{b} disparaît,
 *       \int_0^1 devient _0^1).
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#ifndef NK_MEDIA_LATEX_H
#define NK_MEDIA_LATEX_H

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "NKCore/Text/NkNumberToText.h" // numtext::NkCStrLen
#include "NKFileSystem/NkFile.h"		// NkFile::ReadAllBytes
#include "NKMemory/NKMemory.h"			// memory::NkCompare

// (30/12/2026) <cstdio>, <cstdlib> et <cstring> retirés : la lecture du fichier passe par NkFile, la comparaison
// d'octets par NKMemory, la longueur d'une chaîne par NkCStrLen.

namespace nkentseu {
	namespace media {

		/**
		 * @fn CommandKeepsArgument
		 * @brief Dit si une commande LaTeX est de celles dont on garde l'argument (le texte) en jetant l'habillage :
		 *        textbf, textit, emph, texttt, textsc, underline, section, subsection, subsubsection, chapter,
		 *        paragraph, title, author, caption, textrm, mbox, text.
		 * @param name Le nom de la commande, sans la barre oblique inverse ; pas forcément terminé par un zéro.
		 * @param n La longueur du nom.
		 * @return Vrai si le nom est exactement l'un de la liste ; faux sinon.
		 */
		inline bool CommandKeepsArgument(const char *name, nk_size n) {
			static const char *list[] = {"textbf",	"textit",	  "emph",		   "texttt",  "textsc",	   "underline",
										 "section", "subsection", "subsubsection", "chapter", "paragraph", "title",
										 "author",	"caption",	  "textrm",		   "mbox",	  "text"};
			for (nk_size i = 0; i < sizeof(list) / sizeof(list[0]); ++i)
				if (numtext::NkCStrLen(list[i]) == n && memory::NkCompare(name, list[i], n) == 0)
					return true;
			return false;
		}

		/**
		 * @fn EnvironmentToDrop
		 * @brief Dit si un environnement LaTeX a un contenu qui n'est pas du texte de lecture : figure, tikzpicture,
		 *        lstlisting, verbatim, minted, thebibliography.
		 * @param name Le nom de l'environnement ; pas forcément terminé par un zéro.
		 * @param n La longueur du nom.
		 * @return Vrai si le nom est exactement l'un de la liste ; faux sinon.
		 */
		inline bool EnvironmentToDrop(const char *name, nk_size n) {
			static const char *list[] = {"figure",	 "tikzpicture", "lstlisting",
										 "verbatim", "minted",		"thebibliography"};
			for (nk_size i = 0; i < sizeof(list) / sizeof(list[0]); ++i)
				if (numtext::NkCStrLen(list[i]) == n && memory::NkCompare(name, list[i], n) == 0)
					return true;
			return false;
		}

		/**
		 * @fn ReadRawFile
		 * @brief Lit un fichier entier, tel quel, en mode binaire.
		 * @param path Chemin du fichier.
		 * @return Son contenu ; vide si le fichier ne s'ouvre pas ou est vide.
		 */
		inline NkString ReadRawFile(const char *path) {
			NkString s;
			// (30/12/2026) Le fichier se lisait par fopen et fread, par blocs de 64 Ko ; il passe par NkFile.
			const NkVector<uint8> bytes = NkFile::ReadAllBytes(path);
			if (bytes.Size() > 0)
				s.Append((const char *)bytes.Data(), (nk_size)bytes.Size());
			return s;
		}

		/**
		 * @fn FolderOf
		 * @brief Le dossier d'un chemin : ce qui précède la dernière barre, « / » ou « \ ».
		 * @param path Chemin d'un fichier.
		 * @return Le dossier, sans barre finale ; « . » si le chemin n'a pas de barre.
		 */
		inline NkString FolderOf(const char *path) {
			NkString p(path);
			const nk_size s1 = p.RFind("/");
			const nk_size s2 = p.RFind("\\");
			nk_size cut = NkString::npos;
			if (s1 != NkString::npos)
				cut = s1;
			if (s2 != NkString::npos && (cut == NkString::npos || s2 > cut))
				cut = s2;
			return (cut == NkString::npos) ? NkString(".") : p.SubStr(0, cut);
		}

		/**
		 * @fn LatexToText
		 * @brief Convertit une source LaTeX en texte.
		 * @param src La source ; si elle contient \begin{document}, tout ce qui précède est écarté.
		 * @param folder Le dossier où chercher les fichiers de \input et \include (le nom tel quel, puis suivi de
		 * .tex).
		 * @param depth Le niveau d'imbrication courant ; les inclusions ne sont plus suivies à partir de 6, pour
		 *        qu'un fichier qui s'inclut lui-même par erreur ne bouche pas la mémoire.
		 * @return Le texte : commentaires (% non échappé) retirés ; \\ devient un retour à la ligne ; un caractère
		 *         échappé (\%, \&) devient lui-même ; \begin et \end deviennent une ligne vide, et les environnements
		 *         de EnvironmentToDrop sont sautés jusqu'à leur \end ; l'argument des commandes de
		 *         CommandKeepsArgument est gardé entre deux lignes vides (même pour \textbf ou \emph en pleine
		 *         phrase) ; toute autre commande est retirée avec ses arguments entre accolades ou crochets.
		 */
		inline NkString LatexToText(const NkString &src, const NkString &folder, int32 depth = 0);

		/**
		 * @fn ReadLatex
		 * @brief Lit un fichier LaTeX et rend son texte, inclusions suivies (voir LatexToText).
		 * @param path Chemin du fichier .tex ; son dossier sert aux inclusions.
		 * @param depth Le niveau d'imbrication ; 0 pour un appel direct.
		 * @return Le texte ; vide si le fichier ne se lit pas ou est vide.
		 */
		inline NkString ReadLatex(const char *path, int32 depth = 0) {
			const NkString src = ReadRawFile(path);
			if (src.Size() == 0)
				return NkString();
			return LatexToText(src, FolderOf(path), depth);
		}

		/// @brief Convertit du LaTeX en texte, en suivant les inclusions depuis folder jusqu'à la profondeur depth.
		inline NkString LatexToText(const NkString &src, const NkString &folder, int32 depth) {
			NkString out;
			out.Reserve(src.Size());

			// Le préambule ne contient que des réglages. S'il y a un
			// \begin{document}, tout ce qui précède est écarté.
			nk_size i = 0;
			const nk_size doc = src.Find("\\begin{document}");
			if (doc != NkString::npos)
				i = doc + 16;

			const char *p = src.Data();
			const nk_size n = src.Size();
			while (i < n) {
				// Commentaire : du % jusqu'à la fin de ligne, sauf s'il est
				// échappé (\%), auquel cas c'est un vrai signe pour cent.
				if (p[i] == '%' && (i == 0 || p[i - 1] != '\\')) {
					while (i < n && p[i] != '\n')
						++i;
					continue;
				}
				if (p[i] != '\\') {
					out.Append(p[i]);
					++i;
					continue;
				}

				// \\ = saut de ligne
				if (i + 1 < n && p[i + 1] == '\\') {
					out.Append('\n');
					i += 2;
					continue;
				}
				// Caractères échappés : on rend le caractère lui-même.
				if (i + 1 < n && !((p[i + 1] >= 'a' && p[i + 1] <= 'z') || (p[i + 1] >= 'A' && p[i + 1] <= 'Z'))) {
					out.Append(p[i + 1]);
					i += 2;
					continue;
				}

				// Nom de la commande.
				nk_size deb = i + 1;
				nk_size end = deb;
				while (end < n && ((p[end] >= 'a' && p[end] <= 'z') || (p[end] >= 'A' && p[end] <= 'Z')))
					++end;
				const char *name = p + deb;
				const nk_size lnom = end - deb;
				i = end;
				while (i < n && p[i] == ' ')
					++i;

				// \begin{env} / \end{env}
				if (lnom == 5 && memory::NkCompare(name, "begin", 5) == 0 && i < n && p[i] == '{') {
					const nk_size a = i + 1;
					nk_size b = a;
					while (b < n && p[b] != '}')
						++b;
					const nk_size lenv = b - a;
					i = (b < n) ? b + 1 : n;
					if (EnvironmentToDrop(p + a, lenv)) {
						// On saute jusqu'au \end correspondant. Pas d'imbrication
						// gérée : ces environnements ne s'imbriquent pas en pratique.
						NkString marker("\\end{");
						marker.Append(p + a, lenv);
						marker.Append('}');
						const nk_size e = src.Find(marker.CStr(), i);
						i = (e == NkString::npos) ? n : e + marker.Size();
					}
					out.Append("\n\n", 2);
					continue;
				}
				if (lnom == 3 && memory::NkCompare(name, "end", 3) == 0 && i < n && p[i] == '{') {
					while (i < n && p[i] != '}')
						++i;
					if (i < n)
						++i;
					out.Append("\n\n", 2);
					continue;
				}

				// \input{f} / \include{f} : on suit le fichier.
				const bool includes = (lnom == 5 && memory::NkCompare(name, "input", 5) == 0) ||
									  (lnom == 7 && memory::NkCompare(name, "include", 7) == 0);
				if (includes && i < n && p[i] == '{') {
					const nk_size a = i + 1;
					nk_size b = a;
					while (b < n && p[b] != '}')
						++b;
					NkString rel = src.SubStr(a, b - a);
					i = (b < n) ? b + 1 : n;
					if (depth < 6 && rel.Size() > 0) {
						NkString path = folder;
						path.Append('/');
						path.Append(rel);
						NkString child = ReadLatex(path.CStr(), depth + 1);
						if (child.Size() == 0) {
							// LaTeX autorise d'omettre l'extension.
							path.Append(".tex");
							child = ReadLatex(path.CStr(), depth + 1);
						}
						if (child.Size() > 0) {
							out.Append("\n\n", 2);
							out.Append(child);
							out.Append("\n\n", 2);
						}
					}
					continue;
				}

				// Commandes dont on garde l'argument : on retire seulement les
				// accolades, en laissant le texte qu'elles portent.
				if (CommandKeepsArgument(name, lnom) && i < n && p[i] == '{') {
					int prof = 0;
					nk_size b = i;
					for (; b < n; ++b) {
						if (p[b] == '{')
							++prof;
						else if (p[b] == '}') {
							--prof;
							if (prof == 0)
								break;
						}
					}
					const NkString inside = src.SubStr(i + 1, (b > i + 1) ? (b - i - 1) : 0);
					out.Append("\n\n", 2);
					out.Append(LatexToText(inside, folder, depth + 1));
					out.Append("\n\n", 2);
					i = (b < n) ? b + 1 : n;
					continue;
				}

				// Toute autre commande : on la retire avec ses arguments entre
				// accolades ou crochets, qui sont des réglages et non du texte.
				while (i < n && (p[i] == '{' || p[i] == '[')) {
					const char opening = p[i];
					const char closing = (opening == '{') ? '}' : ']';
					int prof = 0;
					for (; i < n; ++i) {
						if (p[i] == opening)
							++prof;
						else if (p[i] == closing) {
							--prof;
							if (prof == 0) {
								++i;
								break;
							}
						}
					}
				}
			}
			return out;
		}

	} // namespace media
} // namespace nkentseu

#endif // NK_MEDIA_LATEX_H
