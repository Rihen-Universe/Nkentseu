// =============================================================================
// AUTEUR : Rihen — LICENCE : Propriétaire - usage régi par le fichier LICENSE à la racine du dépôt
// =============================================================================

/**
 * @file NkLatex.h
 * @brief Extraction du texte d'une source LaTeX, en suivant ses \input et \include.
 * @ingroup MediaModule
 * @note Pour les sciences, la source vaut mieux que le PDF : un PDF ne contient que des glyphes posés à des
 *       coordonnées, où une formule perd sa structure ; le .tex dit ce qu'elle est. Les titres deviennent des
 *       paragraphes ordinaires (ils portent le sujet de la suite) ; la ligne vide de LaTeX marque déjà le paragraphe,
 *       comme le séparateur du reste de la chaîne. Le préambule, les commentaires et les commandes de mise en page
 *       sont jetés. Les \input et \include sont suivis : un livre découpé en un fichier par chapitre ne rendrait
 *       sinon que sa page de titre. Écart connu entre l'intention et le code : l'ancien en-tête disait les formules
 *       « conservées telles quelles », mais les commandes y sont retirées comme ailleurs (\frac{a}{b} disparaît,
 *       \int_0^1 devient _0^1).
 */

#ifndef NK_MEDIA_LATEX_H
#define NK_MEDIA_LATEX_H

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace nkentseu {
	namespace media {

		/**
		 * @brief Dit si une commande LaTeX est de celles dont on garde l'argument (le texte) en jetant l'habillage :
		 *        textbf, textit, emph, texttt, textsc, underline, section, subsection, subsubsection, chapter,
		 *        paragraph, title, author, caption, textrm, mbox, text.
		 * @param nom Le nom de la commande, sans la barre oblique inverse ; pas forcément terminé par un zéro.
		 * @param n La longueur du nom.
		 * @return Vrai si le nom est exactement l'un de la liste ; faux sinon.
		 */
		inline bool CommandeAGarderLArgument(const char *nom, nk_size n) {
			static const char *liste[] = {"textbf",	  "textit",	  "emph",	  "texttt",	  "textsc",	 "underline",
										  "section",  "subsection", "subsubsection", "chapter", "paragraph",
										  "title",	  "author",	  "caption", "textrm", "mbox", "text"};
			for (nk_size i = 0; i < sizeof(liste) / sizeof(liste[0]); ++i)
				if (strlen(liste[i]) == n && memcmp(nom, liste[i], n) == 0)
					return true;
			return false;
		}

		/**
		 * @brief Dit si un environnement LaTeX a un contenu qui n'est pas du texte de lecture : figure, tikzpicture,
		 *        lstlisting, verbatim, minted, thebibliography.
		 * @param nom Le nom de l'environnement ; pas forcément terminé par un zéro.
		 * @param n La longueur du nom.
		 * @return Vrai si le nom est exactement l'un de la liste ; faux sinon.
		 */
		inline bool EnvironnementAJeter(const char *nom, nk_size n) {
			static const char *liste[] = {"figure", "tikzpicture", "lstlisting", "verbatim", "minted", "thebibliography"};
			for (nk_size i = 0; i < sizeof(liste) / sizeof(liste[0]); ++i)
				if (strlen(liste[i]) == n && memcmp(nom, liste[i], n) == 0)
					return true;
			return false;
		}

		/**
		 * @brief Lit un fichier entier, tel quel, en mode binaire.
		 * @param chemin Chemin du fichier.
		 * @return Son contenu ; vide si le fichier ne s'ouvre pas ou est vide.
		 */
		inline NkString LireFichierBrut(const char *chemin) {
			NkString s;
			FILE *f = fopen(chemin, "rb");
			if (!f)
				return s;
			char buf[1 << 16];
			for (;;) {
				const nk_size got = fread(buf, 1, sizeof(buf), f);
				if (got == 0)
					break;
				s.Append(buf, got);
			}
			fclose(f);
			return s;
		}

		/**
		 * @brief Le dossier d'un chemin : ce qui précède la dernière barre, « / » ou « \ ».
		 * @param chemin Chemin d'un fichier.
		 * @return Le dossier, sans barre finale ; « . » si le chemin n'a pas de barre.
		 */
		inline NkString DossierDe(const char *chemin) {
			NkString p(chemin);
			const nk_size s1 = p.RFind("/");
			const nk_size s2 = p.RFind("\\");
			nk_size coupe = NkString::npos;
			if (s1 != NkString::npos)
				coupe = s1;
			if (s2 != NkString::npos && (coupe == NkString::npos || s2 > coupe))
				coupe = s2;
			return (coupe == NkString::npos) ? NkString(".") : p.SubStr(0, coupe);
		}

		/**
		 * @brief Convertit une source LaTeX en texte.
		 * @param src La source ; si elle contient \begin{document}, tout ce qui précède est écarté.
		 * @param dossier Le dossier où chercher les fichiers de \input et \include (le nom tel quel, puis suivi de .tex).
		 * @param profondeur Le niveau d'imbrication courant ; les inclusions ne sont plus suivies à partir de 6, pour
		 *        qu'un fichier qui s'inclut lui-même par erreur ne bouche pas la mémoire.
		 * @return Le texte : commentaires (% non échappé) retirés ; \\ devient un retour à la ligne ; un caractère
		 *         échappé (\%, \&) devient lui-même ; \begin et \end deviennent une ligne vide, et les environnements
		 *         de EnvironnementAJeter sont sautés jusqu'à leur \end ; l'argument des commandes de
		 *         CommandeAGarderLArgument est gardé entre deux lignes vides (même pour \textbf ou \emph en pleine
		 *         phrase) ; toute autre commande est retirée avec ses arguments entre accolades ou crochets.
		 */
		inline NkString LatexVersTexte(const NkString &src, const NkString &dossier, int32 profondeur = 0);

		/**
		 * @brief Lit un fichier LaTeX et rend son texte, inclusions suivies (voir LatexVersTexte).
		 * @param chemin Chemin du fichier .tex ; son dossier sert aux inclusions.
		 * @param profondeur Le niveau d'imbrication ; 0 pour un appel direct.
		 * @return Le texte ; vide si le fichier ne se lit pas ou est vide.
		 */
		inline NkString LireLatex(const char *chemin, int32 profondeur = 0) {
			const NkString src = LireFichierBrut(chemin);
			if (src.Size() == 0)
				return NkString();
			return LatexVersTexte(src, DossierDe(chemin), profondeur);
		}

		inline NkString LatexVersTexte(const NkString &src, const NkString &dossier, int32 profondeur) {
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
				nk_size fin = deb;
				while (fin < n && ((p[fin] >= 'a' && p[fin] <= 'z') || (p[fin] >= 'A' && p[fin] <= 'Z')))
					++fin;
				const char *nom = p + deb;
				const nk_size lnom = fin - deb;
				i = fin;
				while (i < n && p[i] == ' ')
					++i;

				// \begin{env} / \end{env}
				if (lnom == 5 && memcmp(nom, "begin", 5) == 0 && i < n && p[i] == '{') {
					const nk_size a = i + 1;
					nk_size b = a;
					while (b < n && p[b] != '}')
						++b;
					const nk_size lenv = b - a;
					i = (b < n) ? b + 1 : n;
					if (EnvironnementAJeter(p + a, lenv)) {
						// On saute jusqu'au \end correspondant. Pas d'imbrication
						// gérée : ces environnements ne s'imbriquent pas en pratique.
						NkString marque("\\end{");
						marque.Append(p + a, lenv);
						marque.Append('}');
						const nk_size e = src.Find(marque.CStr(), i);
						i = (e == NkString::npos) ? n : e + marque.Size();
					}
					out.Append("\n\n", 2);
					continue;
				}
				if (lnom == 3 && memcmp(nom, "end", 3) == 0 && i < n && p[i] == '{') {
					while (i < n && p[i] != '}')
						++i;
					if (i < n)
						++i;
					out.Append("\n\n", 2);
					continue;
				}

				// \input{f} / \include{f} : on suit le fichier.
				const bool inclut = (lnom == 5 && memcmp(nom, "input", 5) == 0) ||
									(lnom == 7 && memcmp(nom, "include", 7) == 0);
				if (inclut && i < n && p[i] == '{') {
					const nk_size a = i + 1;
					nk_size b = a;
					while (b < n && p[b] != '}')
						++b;
					NkString rel = src.SubStr(a, b - a);
					i = (b < n) ? b + 1 : n;
					if (profondeur < 6 && rel.Size() > 0) {
						NkString chemin = dossier;
						chemin.Append('/');
						chemin.Append(rel);
						NkString sous = LireLatex(chemin.CStr(), profondeur + 1);
						if (sous.Size() == 0) {
							// LaTeX autorise d'omettre l'extension.
							chemin.Append(".tex");
							sous = LireLatex(chemin.CStr(), profondeur + 1);
						}
						if (sous.Size() > 0) {
							out.Append("\n\n", 2);
							out.Append(sous);
							out.Append("\n\n", 2);
						}
					}
					continue;
				}

				// Commandes dont on garde l'argument : on retire seulement les
				// accolades, en laissant le texte qu'elles portent.
				if (CommandeAGarderLArgument(nom, lnom) && i < n && p[i] == '{') {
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
					const NkString dedans = src.SubStr(i + 1, (b > i + 1) ? (b - i - 1) : 0);
					out.Append("\n\n", 2);
					out.Append(LatexVersTexte(dedans, dossier, profondeur + 1));
					out.Append("\n\n", 2);
					i = (b < n) ? b + 1 : n;
					continue;
				}

				// Toute autre commande : on la retire avec ses arguments entre
				// accolades ou crochets, qui sont des réglages et non du texte.
				while (i < n && (p[i] == '{' || p[i] == '[')) {
					const char ouvre = p[i];
					const char ferme = (ouvre == '{') ? '}' : ']';
					int prof = 0;
					for (; i < n; ++i) {
						if (p[i] == ouvre)
							++prof;
						else if (p[i] == ferme) {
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
