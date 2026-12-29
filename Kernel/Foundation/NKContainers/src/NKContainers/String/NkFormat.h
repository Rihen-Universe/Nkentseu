/**
 * @file NkFormat.h
 * @brief Moteur de formatage de chaînes : NkFormat (accolades), NkPrintf (style printf) et l'écriture
 *        dans un tampon fixe (NkSPrintf, NkSPrintfN).
 * @details Moteur de formatage de chaînes unifié
 *                       - Syntaxe accolades : NkFormat("{0:>10.2f} {1:,}", 3.14, 1000000)
 *                       - Syntaxe printf    : NkPrintf("%-15s %08.3f", "hello", 3.14)
 *                       Points d'extension :
 *                         1. Fonction libre ADL NkToString(const MyType&, const NkFormatProps&)
 *                         2. Spécialisation de nkentseu::NkFormatter<MyType>
 *                         3. Macro NK_FORMATTER / NK_FORMATTER_END
 *                       Compatible avec les conventions du framework Nkentseu.
 *                       Depuis le 2026-09-04, le coeur nombre -> texte est
 *                       NKCore/Text/NkNumberToText.h (sans libc) : plus de <cstdio>,
 *                       <cstring> ni <cmath> ici. Les sorties console (NkPrint...) sont
 *                       dans NkPrint.h. Les facades C (NkSnprintf / NkVsnprintf) sont
 *                       dans NKCore/Text/NkSnprintf.h.
 *          VERSION: 4.1.0
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

#pragma once

#ifndef NK_FORMAT_NKFORMAT_H_INCLUDED
#define NK_FORMAT_NKFORMAT_H_INCLUDED

// ============================================================
// INCLUSIONS
// ============================================================

#include "NkString.h"
#include "NkStringView.h"
#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/Iterators/NkIterator.h"
#include "NKCore/Text/NkNumberToText.h"
#include "NKCore/Text/NkSnprintf.h"

// Ancien code, gardé pour mémoire (25/12/2026 : plus de bibliothèque standard ; NkTypes.h et NkTraits.h de NKCore
// donnent les entiers de taille fixe et les traits, voir NkFalseType, NkVoidT, NkDeclval, NkMove...) :
// #include <cstdint>
// #include <type_traits>
// #include <utility>
// Pont provisoire retiré le 25/12/2026, gardé pour mémoire : ces trois lignes avaient été remises parce que
// NkLogger.h recevait std::forward d'ici sans l'inclure (72 erreurs dans NKLogger, 36 dans NKTrain sans elles).
// NkLogger.h emploie maintenant traits::NkForward ; retrait fait après une syntaxe de tout l'arbre sans erreur
// nouvelle.
// #include <cstdint>
// #include <type_traits>
// #include <utility>

// ============================================================
// DÉCLARATIONS PRINCIPALES (namespace nkentseu)
// ============================================================

namespace nkentseu {

	/**
	 * @struct NkFormatProps
	 * @brief Propriétés de formatage, issues du mini-langage de spécification.
	 */
	struct NkFormatProps {
			char fill = ' ';	  ///< Caractère de remplissage
			char align = '\0';	  ///< Alignement : '<' '>' '^' '='
			char sign = '\0';	  ///< Signe explicite : '+' '-' ' '
			bool alt = false;	  ///< '#' (préfixe 0x, 0b, …)
			bool zeroPad = false; ///< '0' (remplissage par zéros)
			int width = -1;		  ///< Largeur de champ (-1 = non spécifié)
			char grouping = '\0'; ///< Séparateur de milliers : ',' ou '_'
			int precision = -1;	  ///< Précision (-1 = non spécifié)
			char type = '\0';	  ///< Caractère de conversion (d, x, f, …)
			NkStringView raw;	  ///< Spécification brute restante (extensions custom)

			/**
			 * @fn HasWidth
			 * @brief Vrai si une largeur a été donnée (width >= 0)
			 * @return Vrai si width >= 0.
			 */
			bool HasWidth() const noexcept {
				return width >= 0;
			}

			/**
			 * @fn HasPrecision
			 * @brief Vrai si une précision a été donnée (precision >= 0)
			 * @return Vrai si precision >= 0.
			 */
			bool HasPrecision() const noexcept {
				return precision >= 0;
			}

			/**
			 * @fn ApplyWidth
			 * @brief Applique largeur et alignement à une chaîne déjà formatée.
			 * @param content Chaîne à ajuster
			 * @param numeric Vrai si la valeur est numérique (gère le zéro-padding)
			 * @return content complété jusqu'à la largeur demandée, selon l'alignement et le caractère de remplissage ;
			 * content tel quel sans largeur.
			 */
			NkString ApplyWidth(const NkStringView &content, bool numeric = false) const;
	};

	// ── Point d'extension principal : NkFormatter<T> ─────────────────┐
	/**
	 * @brief Point d'extension : spécialiser NkFormatter<T> pour formater un type à soi
	 * @tparam T Type formaté
	 * @tparam Enable Réservé aux spécialisations conditionnelles
	 */
	template <typename T, typename Enable = void> struct NkFormatter; // Spécialisation utilisateur possible

	// ── API publique ─────────────────────────────────────────────────┐

	/**
	 * @fn NkFormat
	 * @brief Formatage avec accolades {i:props}
	 * @tparam Args Types des valeurs à insérer
	 * @param fmt Le modèle : {} prend l'argument suivant, {i} l'argument d'indice i, et :props ajoute un format
	 * ({:props}, {i:props}) ; mélanger {} et {i} est refusé.
	 * @param args Les valeurs à insérer ; chaque type doit avoir son NkFormatter.
	 * @return Le texte formaté.
	 */
	template <typename... Args> NkString NkFormat(NkStringView fmt, const Args &...args);

	/**
	 * @fn NkPrintf
	 * @brief Formatage style printf (%…)
	 * @tparam Args Types des valeurs à insérer
	 * @param fmt Le modèle à la manière de printf (%d, %s, %f…).
	 * @param args Les valeurs à insérer, dans l'ordre des spécificateurs.
	 * @return Le texte formaté.
	 */
	template <typename... Args> NkString NkPrintf(NkStringView fmt, const Args &...args);

	/**
	 * @fn NkFormatTo
	 * @brief Ajoute le résultat d'un NkFormat dans une chaîne existante
	 * @param out La chaîne à laquelle le résultat est ajouté (son contenu est gardé).
	 * @tparam Args Types des valeurs à insérer
	 * @param fmt Le modèle à accolades, comme pour NkFormat().
	 * @param args Les valeurs à insérer.
	 */
	template <typename... Args> void NkFormatTo(NkString &out, NkStringView fmt, const Args &...args);

	/**
	 * @fn NkPrintfTo
	 * @brief Ajoute le résultat d'un NkPrintf dans une chaîne existante
	 * @param out La chaîne à laquelle le résultat est ajouté (son contenu est gardé).
	 * @tparam Args Types des valeurs à insérer
	 * @param fmt Le modèle à la manière de printf, comme pour NkPrintf().
	 * @param args Les valeurs à insérer.
	 */
	template <typename... Args> void NkPrintfTo(NkString &out, NkStringView fmt, const Args &...args);

	// ── ECRITURE DANS UN TAMPON FIXE (remplace snprintf) ─────────────┐
	// Pourquoi ces deux-la en plus de NkPrintf : beaucoup de code a besoin d'un
	// `const char *` STABLE plutot que d'une NkString temporaire -- les libelles
	// d'un popup, par exemple, sont peints apres la frame, donc leur tampon doit
	// leur survivre. C'etait le role de `snprintf`, avec ses deux pieges : la
	// capacite retapee a la main (fausse des qu'on passe un pointeur au lieu d'un
	// tableau) et la terminaison qui saute en cas de troncature.

	/**
	 * @fn NkSPrintf
	 * @tparam N Capacité du tableau, déduite
	 * @brief Formate dans un TABLEAU, et rend ce tableau. La capacite est DEDUITE du
	 * type : impossible de se tromper de taille, la terminaison est garantie.
	 * Remplace `snprintf(buf, sizeof(buf), fmt, ...)`.
	 * @param buf Le tableau de N caractères qui reçoit le texte, tronqué à N - 1 caractères et toujours terminé par
	 * '\0'.
	 * @tparam Args Types des valeurs à insérer
	 * @param fmt Le modèle à la manière de printf, comme pour NkPrintf().
	 * @param args Les valeurs à insérer.
	 * @return buf lui-même.
	 */
	template <usize N, typename... Args> const char *NkSPrintf(char (&buf)[N], NkStringView fmt, const Args &...args) {
		const NkString out = NkPrintf(fmt, args...);
		usize n = out.Size();
		if (n > N - 1u)
			n = N - 1u; // troncature NETTE : on ne rend jamais une chaine non terminee
		for (usize i = 0u; i < n; ++i)
			buf[i] = out[i];
		buf[n] = '\0';
		return buf;
	}

	/**
	 * @fn NkSPrintfN
	 * @brief Meme chose quand le tampon n'est pas un tableau (capacite explicite).
	 * A n'employer que la : la version ci-dessus est plus sure.
	 * @param buf Le tampon qui reçoit le texte, tronqué à cap - 1 caractères et terminé par '\0'.
	 * @param cap La capacité de buf en caractères, '\0' compris ; si elle vaut 0 (ou buf est nul), rien n'est écrit.
	 * @tparam Args Types des valeurs à insérer
	 * @param fmt Le modèle à la manière de printf, comme pour NkPrintf().
	 * @param args Les valeurs à insérer.
	 * @return buf lui-même.
	 */
	template <typename... Args> const char *NkSPrintfN(char *buf, usize cap, NkStringView fmt, const Args &...args) {
		if (!buf || cap == 0u)
			return buf;
		const NkString out = NkPrintf(fmt, args...);
		usize n = out.Size();
		if (n > cap - 1u)
			n = cap - 1u;
		for (usize i = 0u; i < n; ++i)
			buf[i] = out[i];
		buf[n] = '\0';
		return buf;
	}

	// Sorties pratiques (NkPrint, NkPrintln, NkEPrint, NkEPrintln) : voir NkPrint.h

} // namespace nkentseu

// ============================================================
// IMPLÉMENTATIONS (détail, placé dans nkentseu car requis par les templates)
// ============================================================

namespace nkentseu {
	// ── Alignement / padding (membre de NkFormatProps) ──────────────────

	inline NkString NkFormatProps::ApplyWidth(const NkStringView &content, bool numeric) const {
		if (!HasWidth())
			return NkString(content);

		int len = static_cast<int>(content.Size());
		int pad = width - len;
		if (pad <= 0)
			return NkString(content);

		char effectiveAlign = align ? align : (numeric ? '>' : '<');
		char fillChar = fill;

		// Zéro-padding numérique : insère les '0' après le signe/préfixe
		if (zeroPad && numeric && effectiveAlign == '>') {
			int prefixLen = 0;
			if (content.Size() > 0 && (content[0] == '-' || content[0] == '+' || content[0] == ' '))
				prefixLen = 1;
			if (prefixLen + 1 < len && content[prefixLen] == '0' &&
				(content[prefixLen + 1] == 'x' || content[prefixLen + 1] == 'X' || content[prefixLen + 1] == 'b' ||
				 content[prefixLen + 1] == 'B' || content[prefixLen + 1] == 'o'))
				prefixLen += 2;

			NkString result;
			result.Append(content.SubStr(0, prefixLen));
			result.Append(static_cast<NkString::SizeType>(pad), '0');
			result.Append(content.SubStr(prefixLen));
			return result;
		}

		NkString result;
		result.Reserve(static_cast<NkString::SizeType>(width));

		switch (effectiveAlign) {
			case '<':
				result.Append(content);
				result.Append(static_cast<NkString::SizeType>(pad), fillChar);
				break;
			case '>':
				result.Append(static_cast<NkString::SizeType>(pad), fillChar);
				result.Append(content);
				break;
			case '^': {
				int left = pad / 2;
				int right = pad - left;
				result.Append(static_cast<NkString::SizeType>(left), fillChar);
				result.Append(content);
				result.Append(static_cast<NkString::SizeType>(right), fillChar);
				break;
			}
			case '=': {
				if (content.Size() > 0 && (content[0] == '-' || content[0] == '+' || content[0] == ' ')) {
					result.Append(content.SubStr(0, 1));
					result.Append(static_cast<NkString::SizeType>(pad), fillChar);
					result.Append(content.SubStr(1));
				} else {
					result.Append(static_cast<NkString::SizeType>(pad), fillChar);
					result.Append(content);
				}
				break;
			}
			default:
				result.Append(static_cast<NkString::SizeType>(pad), fillChar);
				result.Append(content);
				break;
		}
		return result;
	}

	namespace detail {

		// ── Groupement des milliers ──────────────────────────────────────────

		/**
		 * @brief Insère un séparateur tous les trois chiffres, le signe restant devant
		 * @param digits Les chiffres, avec un signe éventuel
		 * @param sep Le séparateur
		 * @return Le texte groupé
		 */
		inline NkString NkApplyGrouping(const NkStringView &digits, char sep) {
			int signLen = 0;
			if (digits.Size() > 0 && (digits[0] == '-' || digits[0] == '+' || digits[0] == ' '))
				signLen = 1;

			NkStringView signPart = digits.SubStr(0, signLen);
			NkStringView digitPart = digits.SubStr(signLen);
			int n = static_cast<int>(digitPart.Size());
			if (n <= 3)
				return NkString(digits);

			NkString result;
			int rem = n % 3;
			int i = 0;
			if (rem > 0) {
				result.Append(digitPart.SubStr(0, rem));
				i = rem;
			}
			while (i < n) {
				if (!result.Empty())
					result.Append(sep);
				result.Append(digitPart.SubStr(i, 3));
				i += 3;
			}
			return NkString(signPart) + result;
		}

		// ── Formatage entier ─────────────────────────────────────────────────

		/**
		 * @brief Met en texte un entier selon la spécification
		 * @param uval La valeur absolue
		 * @param isSigned Vrai si le type d'origine est signé
		 * @param negative Vrai si la valeur est négative
		 * @param p La spécification de format
		 * @return Le texte, largeur appliquée
		 */
		inline NkString NkFmtInteger(unsigned long long uval, bool isSigned, bool negative, const NkFormatProps &p) {
			char type = p.type ? p.type : 'd';

			NkString result;
			char buf[numtext::kBodyMax];

			switch (type) {
				case 'd':
				case 'i':
					if (negative)
						result.Append('-');
					result.Append(buf, numtext::NkUIntToDigits(uval, 10u, false, buf));
					break;
				case 'u':
					result.Append(buf, numtext::NkUIntToDigits(uval, 10u, false, buf));
					break;
				case 'x':
					result.Append(buf, numtext::NkUIntToDigits(uval, 16u, false, buf));
					if (p.alt)
						result = NkString("0x") + result;
					break;
				case 'X':
					result.Append(buf, numtext::NkUIntToDigits(uval, 16u, true, buf));
					if (p.alt)
						result = NkString("0X") + result;
					break;
				case 'o':
					result.Append(buf, numtext::NkUIntToDigits(uval, 8u, false, buf));
					if (p.alt && result.Length() > 0 && result[0] != '0')
						result = NkString("0") + result;
					break;
				case 'b':
				case 'B': {
					if (uval == 0) {
						result = "0";
					} else {
						NkString bin;
						for (auto v = uval; v; v >>= 1)
							bin = NkString(1, static_cast<char>('0' + (v & 1))) + bin;
						// Ancien : result = std::move(bin);  (bibliothèque standard retirée le 25/12/2026)
						result = traits::NkMove(bin);
					}
					if (p.alt)
						result = (type == 'b' ? NkString("0b") : NkString("0B")) + result;
					break;
				}
				case 'c':
					return p.ApplyWidth(NkStringView(NkString(1, static_cast<char>(uval))), false);
				case '%': {
					const numtext::NkDoubleBits bits = numtext::NkDecompose(static_cast<double>(uval) * 100.0);
					usize n = numtext::NkGeneralBody(bits, 6, false, false, buf);
					buf[n++] = '%';
					return p.ApplyWidth(NkStringView(buf, n), true);
				}
				default:
					if (negative)
						result.Append('-');
					result.Append(buf, numtext::NkUIntToDigits(uval, 10u, false, buf));
					break;
			}

			// Signe explicite
			if (!negative) {
				if (p.sign == '+')
					result = NkString("+") + result;
				else if (p.sign == ' ')
					result = NkString(" ") + result;
			}

			// Groupement (décimal uniquement)
			if (p.grouping && (type == 'd' || type == 'i' || type == 'u'))
				result = NkApplyGrouping(NkStringView(result), p.grouping);

			return p.ApplyWidth(NkStringView(result), true);
		}

		/** @brief Met en texte un entier signé @param val La valeur @param p La spécification @return Le texte */
		inline NkString NkFmtInteger(long long val, const NkFormatProps &p) {
			bool neg = val < 0;
			unsigned long long uval =
				neg ? static_cast<unsigned long long>(-val) : static_cast<unsigned long long>(val);
			return NkFmtInteger(uval, true, neg, p);
		}

		/** @brief Met en texte un entier non signé @param val La valeur @param p La spécification @return Le texte */
		inline NkString NkFmtInteger(unsigned long long val, const NkFormatProps &p) {
			return NkFmtInteger(val, false, false, p);
		}

		// ── Formatage flottant ───────────────────────────────────────────────

		/** @brief Met en texte un flottant @param val La valeur @param p La spécification @return Le texte */
		inline NkString NkFmtFloat(double val, const NkFormatProps &p) {
			char type = p.type ? p.type : 'g';
			int prec = p.HasPrecision() ? p.precision : 6;

			double fval = val;
			bool appendPct = false;
			char typeChar;

			switch (type) {
				case 'f':
				case 'F':
					typeChar = type;
					break;
				case 'e':
				case 'E':
					typeChar = type;
					break;
				case 'g':
				case 'G':
					typeChar = type;
					break;
				case 'a':
				case 'A':
					typeChar = type;
					break;
				case '%':
					fval *= 100.0;
					appendPct = true;
					typeChar = 'f';
					break;
				default:
					typeChar = 'g';
					break;
			}

			// Coeur sans libc : NkNumberToText (conversion exacte, arrondi pair).
			const numtext::NkDoubleBits bits = numtext::NkDecompose(fval);
			const bool neg = bits.negative; // faux pour un NaN, comme la CRT de reference
			char buf[numtext::kBodyMax];
			NkString result;
			if (neg)
				result.Append('-');
			result.Append(buf, numtext::NkFloatBodyAny(bits, typeChar, prec, p.alt, buf));
			if (appendPct)
				result.Append('%');

			if (!neg) {
				if (p.sign == '+')
					result = NkString("+") + result;
				else if (p.sign == ' ')
					result = NkString(" ") + result;
			}

			if (p.grouping) {
				// Utiliser NkString (propriétaire) pour éviter les vues sur temporaires
				NkString::SizeType dotPos = result.Find('.');
				NkString intStr = (dotPos == NkString::npos) ? result : result.SubStr(0, dotPos);
				NkString fracStr = (dotPos == NkString::npos) ? NkString() : result.SubStr(dotPos);
				result = NkApplyGrouping(NkStringView(intStr), p.grouping) + fracStr;
			}

			return p.ApplyWidth(NkStringView(result), true);
		}

		// ── Parseur de spécifications ───────────────────────────────────────

		/**
		 * @brief Lit la spécification écrite après « : » dans des accolades
		 * @param spec Le texte de la spécification
		 * @return Les propriétés de format
		 */
		inline NkFormatProps NkParseBraceSpec(NkStringView spec) {
			NkFormatProps p;
			p.raw = spec;
			if (spec.Empty())
				return p;

			const char *s = spec.Data();
			const char *end = s + spec.Size();

			auto isAlign = [](char c) {
				// Vrai si le caractère est un signe d'alignement.
				return c == '<' || c == '>' || c == '^' || c == '=';
			};

			// [[fill]align]
			if (s + 1 < end && isAlign(s[1])) {
				p.fill = s[0];
				p.align = s[1];
				s += 2;
			} else if (s < end && isAlign(s[0])) {
				p.align = s[0];
				s++;
			}

			// [sign]
			if (s < end && (s[0] == '+' || s[0] == '-' || s[0] == ' '))
				p.sign = *s++;

			// [#]
			if (s < end && s[0] == '#') {
				p.alt = true;
				s++;
			}

			// [0]
			if (s < end && s[0] == '0') {
				p.zeroPad = true;
				s++;
			}

			// [width]
			if (s < end && s[0] >= '1' && s[0] <= '9') {
				p.width = 0;
				while (s < end && s[0] >= '0' && s[0] <= '9')
					p.width = p.width * 10 + (*s++ - '0');
			}

			// [grouping]
			if (s < end && (s[0] == ',' || s[0] == '_'))
				p.grouping = *s++;

			// [.precision]
			if (s < end && s[0] == '.') {
				++s;
				p.precision = 0;
				while (s < end && s[0] >= '0' && s[0] <= '9')
					p.precision = p.precision * 10 + (*s++ - '0');
			}

			// [type]
			if (s < end)
				p.type = *s;

			return p;
		}

		/**
		 * @brief Lit un spécificateur à la manière de printf
		 * @param specStart Premier caractère après « % »
		 * @param typePos La lettre de type
		 * @return Les propriétés de format
		 */
		inline NkFormatProps NkParsePrintfSpec(const char *specStart, const char *typePos) {
			NkFormatProps p;
			p.raw = NkStringView(specStart, static_cast<size_t>(typePos - specStart + 1));
			const char *s = specStart;

			for (bool more = true; more && s < typePos;) {
				switch (*s) {
					case '-':
						p.align = '<';
						++s;
						break;
					case '+':
						p.sign = '+';
						++s;
						break;
					case ' ':
						if (p.sign != '+')
							p.sign = ' ';
						++s;
						break;
					case '#':
						p.alt = true;
						++s;
						break;
					case '0':
						p.zeroPad = true;
						++s;
						break;
					default:
						more = false;
						break;
				}
			}

			if (s < typePos && *s >= '1' && *s <= '9') {
				p.width = 0;
				while (s < typePos && *s >= '0' && *s <= '9')
					p.width = p.width * 10 + (*s++ - '0');
			}

			if (s < typePos && *s == '.') {
				++s;
				p.precision = 0;
				while (s < typePos && *s >= '0' && *s <= '9')
					p.precision = p.precision * 10 + (*s++ - '0');
			}

			while (s < typePos && (*s == 'l' || *s == 'h' || *s == 'z' || *s == 't' || *s == 'j'))
				++s;

			p.type = *typePos;
			if (p.align == '\0')
				p.align = '>'; // printf aligne par défaut à droite
			return p;
		}

		// ── Couche d'extension ADL ──────────────────────────────────────────

		namespace adl {

			// Fallback générique : erreur de compilation si rien n'est trouvé
			/**
			 * @brief Repli qui refuse à la compilation un type sans formateur
			 * @tparam T Le type refusé
			 * @return Rien d'utilisable : static_assert
			 */
			template <typename T> NkString NkToString(const T &, const NkFormatProps &) {
				static_assert(
					sizeof(T) == 0,
					"Aucune spécialisation de NkFormatter<T> ni de fonction libre NkToString(T, NkFormatProps) "
					"trouvée. Veuillez fournir une surcharge ADL ou une spécialisation de NkFormatter<T>.");
				return {};
			}

			// Appel non qualifié – ADL préfère la version de l'utilisateur à fallback
			/**
			 * @brief Appelle NkToString trouvée par recherche dépendante des arguments
			 * @tparam T Type de la valeur
			 * @param val La valeur
			 * @param props La spécification
			 * @return Le texte
			 */
			template <typename T> NkString Invoke(const T &val, const NkFormatProps &props) {
				return NkToString(val, props);
			}

		} // namespace adl

		// ── Détection de NkFormatter<T>::format() ───────────────────────────

		// Ancien code (bibliothèque standard retirée le 25/12/2026 ; mêmes traits, ceux de NKCore/NkTraits.h) :
		//   template <typename T, typename = void> struct NkHasFormatter : std::false_type {};
		//   template <typename T>
		//   struct NkHasFormatter<T, std::void_t<decltype(NkFormatter<T>::Convert(std::declval<const T &>(),
		//                                                                         std::declval<const NkFormatProps
		//                                                                         &>()))>>
		//       : std::true_type {};
		/** @brief Vrai si NkFormatter<T> offre Convert() ; faux par défaut @tparam T Type testé */
		template <typename T, typename = void> struct NkHasFormatter : traits::NkFalseType {};

		/** @brief Spécialisation vraie : NkFormatter<T>::Convert() existe @tparam T Type testé */
		template <typename T>
		struct NkHasFormatter<T, traits::NkVoidT<decltype(NkFormatter<T>::Convert(
									 traits::NkDeclval<const T &>(), traits::NkDeclval<const NkFormatProps &>()))>>
			: traits::NkTrueType {};

		// ── NkFmtDispatch principal ──────────────────────────────────────────────

		/**
		 * @brief Choisit NkFormatter<T>, sinon NkToString
		 * @tparam T Type de la valeur
		 * @param val La valeur
		 * @param p La spécification
		 * @return Le texte
		 */
		template <typename T> NkString NkFmtDispatch(const T &val, const NkFormatProps &p) {
			if constexpr (NkHasFormatter<T>::value)
				return NkFormatter<T>::Convert(val, p);
			else
				return adl::Invoke(val, p);
		}

		// ── Effacement de type : NkAnyArg ─────────────────────────────────────

		/** @brief Argument de format au type effacé : une adresse et la fonction qui la met en texte */
		struct NkAnyArg {
				using Fn = NkString (*)(const void *, const NkFormatProps &); ///< Fonction de mise en texte
				const void *ptr = nullptr;									  ///< Adresse de la valeur (non possédée)
				Fn fn = nullptr;											  ///< Fonction qui lit ptr

				/**
				 * @brief Construit l'argument pour une valeur, qui doit lui survivre
				 * @tparam T Type de la valeur
				 * @param val La valeur
				 * @return L'argument
				 */
				template <typename T> static NkAnyArg Make(const T &val) {
					NkAnyArg a;
					a.ptr = static_cast<const void *>(
						__builtin_addressof(val)); // pas <memory> : zero-STL, et clang/gcc/MSVC le connaissent
					a.fn = [](const void *p, const NkFormatProps &props) -> NkString {
						return NkFmtDispatch(*static_cast<const T *>(p), props);
					};
					return a;
				}

				/** @brief Met la valeur en texte @param p La spécification @return Le texte */
				NkString Format(const NkFormatProps &p) const {
					return fn(ptr, p);
				}
		};

		// Gestion des tableaux : stocke l'adresse du premier élément
		/**
		 * @brief Fabrique un NkAnyArg, un tableau étant passé comme pointeur sur son premier élément
		 * @tparam T Type de la valeur
		 * @param val La valeur
		 * @return L'argument
		 */
		template <typename T> NkAnyArg NkMakeArg(const T &val) {
			// Ancien : std::is_array_v<T> et std::remove_extent_t<T> (bibliothèque standard retirée le 25/12/2026).
			if constexpr (traits::NkIsArray_v<T>) {
				using NkElementType = traits::NkRemoveExtent_t<T>;
				NkAnyArg a;
				a.ptr = static_cast<const void *>(&val[0]);
				a.fn = [](const void *p, const NkFormatProps &props) -> NkString {
					const NkElementType *ptr = static_cast<const NkElementType *>(p);
					return NkFmtDispatch(ptr, props);
				};
				return a;
			} else {
				return NkAnyArg::Make(val);
			}
		}

		// ── Moteur d'exécution pour accolades ───────────────────────────────

		// Champs (21/10/2026, retour d'apprenants : NkAddress::ToString rendait
		// « 172.172.172.172:172 ») :
		//   « {} » ou « {:spec} » : index AUTOMATIQUE, l'argument suivant ;
		//   « {N} » ou « {N:spec} » : index explicite, autant de fois qu'on veut ;
		//   « {{ » et « }} » : accolades litterales, n'avancent pas l'index ;
		//   melanger « {} » et « {N} » dans un meme format est INTERDIT (comme
		//   std::format et Python) : le champ fautif est signale dans le texte.
		// Avant : l'index etait lu en tete du champ et valait 0 s'il n'y en avait
		// pas, donc chaque « {} » relisait l'argument 0. Releve du 21/10 : 172
		// chaines du depot ont deux « {} » ou plus (toutes fausses), aucune ne
		// melange les deux formes.
		/**
		 * @brief Exécute un format à accolades
		 * @tparam Args Types des valeurs à insérer
		 * @param fmt Le modèle
		 * @param args Les arguments effacés
		 * @return Le texte ; un format faux se signale dans le texte
		 */
		inline NkString NkRunBrace(NkStringView fmt, const NkVector<NkAnyArg> &args) {
			NkString out;
			out.Reserve(fmt.Size() * 2);

			const char *s = fmt.Data();
			const char *end = s + fmt.Size();
			int nextAuto = 0;		  // index du prochain « {} »
			bool sawAuto = false;	  // un « {} » a deja ete lu
			bool sawExplicit = false; // un « {N} » a deja ete lu

			while (s < end) {
				if (*s == '{') {
					if (s + 1 < end && s[1] == '{') {
						out.Append('{');
						s += 2;
						continue;
					}

					const char *close = s + 1;
					while (close < end && *close != '}')
						++close;
					if (close >= end) {
						// Plus d'exception std:: ici (2026-09-25) : un `throw std::...`
						// dans cet en-tete rendait CHAQUE bibliotheque qui formate un
						// message dependante de la bibliotheque standard C++ — un kit
						// compile contre libstdc++ ne se liait plus avec libc++
						// (« undefined symbol: std::out_of_range::out_of_range »). Un
						// format faux se SIGNALE dans le texte produit, a l'endroit
						// exact, et le reste du message survit.
						out.Append("{!format: '{' non fermee}");
						break;
					}

					NkStringView inner(s + 1, static_cast<size_t>(close - s - 1));

					// Index : explicite (chiffres en tete) ou automatique (aucun chiffre).
					// L'ancienne lecture (« Index obligatoire », 0 par defaut) faisait
					// relire l'argument 0 a chaque « {} » ; voir l'en-tete de la fonction.
					int idx = 0;
					const char *ip = inner.Data();
					const char *ie = ip + inner.Size();
					const bool isExplicit = (ip < ie && *ip >= '0' && *ip <= '9');
					while (ip < ie && *ip >= '0' && *ip <= '9') {
						if (idx <= 100000)
							idx = idx * 10 + (*ip - '0'); // borne : pas de debordement d'int
						++ip;
					}

					// Après l'index : rien, ou ':' suivi de la spécification.
					if (ip < ie && *ip != ':') {
						out.Append("{!format: champ '");
						out.Append(inner);
						out.Append("' invalide}");
						s = close + 1;
						continue;
					}
					NkStringView spec;
					if (ip < ie && *ip == ':')
						spec = NkStringView(ip + 1, static_cast<size_t>(ie - (ip + 1)));

					if ((isExplicit && sawAuto) || (!isExplicit && sawExplicit)) {
						out.Append("{!format: {} et {N} melanges}");
						s = close + 1;
						continue;
					}
					if (isExplicit) {
						sawExplicit = true;
					} else {
						sawAuto = true;
						idx = nextAuto++;
					}

					if (idx < 0 || idx >= static_cast<int>(args.Size())) {
						// Le numero de l'argument manquant (aussi pour « {} », dont le
						// texte du champ est vide). Chiffres ecrits a la main : les
						// specialisations NkFormatter sont declarees plus bas.
						char digits[12];
						int n = 0;
						int rest = idx;
						do {
							digits[n++] = static_cast<char>('0' + rest % 10);
							rest /= 10;
						} while (rest > 0 && n < 11);
						out.Append("{!format: argument ");
						while (n > 0)
							out.Append(digits[--n]);
						out.Append(" absent}");
						s = close + 1;
						continue;
					}

					out.Append(args[idx].Format(NkParseBraceSpec(spec)));
					s = close + 1;

				} else if (*s == '}') {
					if (s + 1 < end && s[1] == '}') {
						out.Append('}');
						s += 2;
						continue;
					}
					out.Append("{!format: '}' inattendue}");
					++s;
				} else {
					out.Append(*s++);
				}
			}
			return out;
		}

		// ── Moteur d'exécution pour printf ─────────────────────────────────

		/**
		 * @brief Exécute un format à la manière de printf
		 * @tparam Args Types des valeurs à insérer
		 * @param fmt Le modèle
		 * @param args Les arguments effacés
		 * @return Le texte ; un format faux se signale dans le texte
		 */
		inline NkString NkRunPrintf(NkStringView fmt, const NkVector<NkAnyArg> &args) {
			NkString out;
			out.Reserve(fmt.Size() * 2);

			const char *s = fmt.Data();
			const char *end = s + fmt.Size();
			int argIdx = 0;

			while (s < end) {
				if (*s != '%') {
					out.Append(*s++);
					continue;
				}
				if (s + 1 < end && s[1] == '%') {
					out.Append('%');
					s += 2;
					continue;
				}

				const char *specStart = s + 1;
				const char *p = specStart;

				// Flags
				while (p < end && (*p == '-' || *p == '+' || *p == ' ' || *p == '#' || *p == '0'))
					++p;
				// Width
				while (p < end && *p >= '0' && *p <= '9')
					++p;
				// Precision
				if (p < end && *p == '.') {
					++p;
					while (p < end && *p >= '0' && *p <= '9')
						++p;
				}
				// Length modifiers
				while (p < end && (*p == 'l' || *p == 'h' || *p == 'z' || *p == 't' || *p == 'j'))
					++p;
				// Type char
				// Meme regle que NkRunBrace : un format faux se signale dans le
				// texte, jamais par une exception std:: (voir plus haut).
				if (p >= end) {
					out.Append("%!format: specificateur non termine");
					break;
				}

				if (argIdx >= static_cast<int>(args.Size())) {
					out.Append("%!format: argument absent");
					s = p + 1;
					continue;
				}

				out.Append(args[argIdx++].Format(NkParsePrintfSpec(specStart, p)));
				s = p + 1;
			}
			return out;
		}

	} // namespace detail

	// ============================================================
	// SPÉCIALISATIONS INTÉGRÉES DE NkFormatter<T>
	// ============================================================

	// ── Entiers signés ─────────────────────────────────────────────────

#define NK_FORMATTER_SIGNED(Type)                                                                                      \
	template <> struct NkFormatter<Type> {                                                                             \
			/** @brief Met la valeur en texte @param v La valeur @param p La spécification @return Le texte */         \
			static NkString Convert(const Type &v, const NkFormatProps &p) {                                           \
				return detail::NkFmtInteger(static_cast<long long>(v), p);                                             \
			}                                                                                                          \
	};

	NK_FORMATTER_SIGNED(signed char)
	NK_FORMATTER_SIGNED(short)
	NK_FORMATTER_SIGNED(int)
	NK_FORMATTER_SIGNED(long)
	NK_FORMATTER_SIGNED(long long)

	// ── Entiers non signés ──────────────────────────────────────────────

#define NK_FORMATTER_UNSIGNED(Type)                                                                                    \
	template <> struct NkFormatter<Type> {                                                                             \
			/** @brief Met la valeur en texte @param v La valeur @param p La spécification @return Le texte */         \
			static NkString Convert(const Type &v, const NkFormatProps &p) {                                           \
				return detail::NkFmtInteger(static_cast<unsigned long long>(v), p);                                    \
			}                                                                                                          \
	};

	NK_FORMATTER_UNSIGNED(unsigned char)
	NK_FORMATTER_UNSIGNED(unsigned short)
	NK_FORMATTER_UNSIGNED(unsigned int)
	NK_FORMATTER_UNSIGNED(unsigned long)
	NK_FORMATTER_UNSIGNED(unsigned long long)

	// ── Flottants ───────────────────────────────────────────────────────
	// Chaque Convert(v, p) ci-dessous rend le texte de v selon la spécification p.

	/** @brief Formateur de float */
	template <> struct NkFormatter<float> {
			/** @brief Met un float en texte
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const float &v, const NkFormatProps &p) {
				return detail::NkFmtFloat(static_cast<double>(v), p);
			}
	};

	template <> struct NkFormatter<double> {
			/** @brief Met un double en texte
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const double &v, const NkFormatProps &p) {
				return detail::NkFmtFloat(v, p);
			}
	};

	template <> struct NkFormatter<long double> {
			/** @brief Met un long double en texte (précision d'un double)
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const long double &v, const NkFormatProps &p) {
				return detail::NkFmtFloat(static_cast<double>(v), p);
			}
	};

	// ── bool ────────────────────────────────────────────────────────────

	template <> struct NkFormatter<bool> {
			/** @brief Met un booléen en texte (« true », « false », ou 0/1 avec un type entier)
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const bool &v, const NkFormatProps &p) {
				if (p.type == 'd' || p.type == 'i' || p.type == 'u')
					return detail::NkFmtInteger(static_cast<unsigned long long>(v ? 1 : 0), p);
				// Utiliser NkStringView(const char*) pour éviter l'ambiguïté de conversion
				return p.ApplyWidth(NkStringView(v ? "true" : "false"), false);
			}
	};

	// ── char ────────────────────────────────────────────────────────────

	template <> struct NkFormatter<char> {
			/** @brief Met un caractère en texte, ou son code avec un type numérique
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const char &v, const NkFormatProps &p) {
				if (p.type && p.type != 'c')
					return detail::NkFmtInteger(static_cast<unsigned long long>(static_cast<unsigned char>(v)), p);
				// NkString temporaire puis vue explicite pour éviter l'ambiguïté
				NkString charStr(1, v);
				return p.ApplyWidth(NkStringView(charStr), false);
			}
	};

	// ── Chaînes C ───────────────────────────────────────────────────────

	template <> struct NkFormatter<const char *> {
			/** @brief Met une chaîne C en texte ; « <null> » si le pointeur est nul
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const char *const &v, const NkFormatProps &p) {
				if (!v)
					return p.ApplyWidth(NkStringView("<null>"), false);
				NkStringView sv(v, numtext::NkCStrLen(v));
				if (p.HasPrecision() && static_cast<int>(sv.Size()) > p.precision)
					sv = sv.SubStr(0, p.precision);
				// sv est déjà NkStringView : pas de conversion implicite ambiguë
				return p.ApplyWidth(sv, false);
			}
	};

	template <> struct NkFormatter<char *> {
			/** @brief Comme pour const char *
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(char *const &v, const NkFormatProps &p) {
				return NkFormatter<const char *>::Convert(v, p);
			}
	};

	// ── NkString / NkStringView ────────────────────────────────────────

	template <> struct NkFormatter<NkString> {
			/** @brief Rend la chaîne, tronquée à la précision puis mise à la largeur
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const NkString &v, const NkFormatProps &p) {
				// Initialisation directe : résout l'ambiguïté (appelle le constructeur)
				NkStringView sv(v);
				if (p.HasPrecision() && static_cast<int>(sv.Size()) > p.precision)
					sv = sv.SubStr(0, p.precision);
				return p.ApplyWidth(sv, false);
			}
	};

	template <> struct NkFormatter<NkStringView> {
			/** @brief Rend la vue, tronquée à la précision puis mise à la largeur
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const NkStringView &v, const NkFormatProps &p) {
				NkStringView sv(v);
				if (p.HasPrecision() && static_cast<int>(sv.Size()) > p.precision)
					sv = sv.SubStr(0, p.precision);
				return p.ApplyWidth(sv, false);
			}
	};

	// ── nullptr_t ───────────────────────────────────────────────────────

	// Ancien : NkFormatter<std::nullptr_t> et Convert(const std::nullptr_t &, ...) ; decltype(nullptr) est le même
	// type, sans la bibliothèque standard (25/12/2026).
	template <> struct NkFormatter<decltype(nullptr)> {
			/** @brief Rend « nullptr »
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(const decltype(nullptr) &, const NkFormatProps &p) {
				return p.ApplyWidth(NkStringView("nullptr"), false);
			}
	};

	// ── Pointeurs génériques (hors char déjà traité) ───────────────────

	// Ancien : NkFormatter<T *, std::enable_if_t<!std::is_same_v<std::remove_cv_t<T>, char>>> (bibliothèque standard
	// retirée le 25/12/2026 ; mêmes traits, ceux de NKCore/NkTraits.h).
	template <typename T>
	struct NkFormatter<T *, traits::NkEnableIf_t<!traits::NkIsSame_v<traits::NkRemoveCV_t<T>, char>>> {
			/** @brief Rend l'adresse en hexadécimal, précédée de « 0x »
			 * @param v La valeur
			 * @param p La spécification
			 * @return Le texte
			 */
			static NkString Convert(T *const &v, const NkFormatProps &p) {
				// « 0x » + hexadecimal minimal, identique sur toutes les plateformes
				// (auparavant « %p » de la libc : 16 chiffres sans prefixe sous MinGW)
				char buf[32];
				buf[0] = '0';
				buf[1] = 'x';
				const usize n = 2u + numtext::NkUIntToDigits(reinterpret_cast<uintptr>(v), 16u, false, buf + 2);
				return p.ApplyWidth(NkStringView(buf, n), false);
			}
	};

	// ============================================================
	// API PUBLIQUE (implémentations inline)
	// ============================================================

	// Définitions des quatre fonctions documentées plus haut (API publique).
	/** @brief Définition de NkFormat (documentée à sa déclaration) */
	template <typename... Args> NkString NkFormat(NkStringView fmt, const Args &...args) {
		NkVector<detail::NkAnyArg> a;
		a.Reserve(sizeof...(args));
		(a.PushBack(detail::NkMakeArg(args)), ...);
		return detail::NkRunBrace(fmt, a);
	}

	/** @brief Définition de NkPrintf (documentée à sa déclaration) */
	template <typename... Args> NkString NkPrintf(NkStringView fmt, const Args &...args) {
		NkVector<detail::NkAnyArg> a;
		a.Reserve(sizeof...(args));
		(a.PushBack(detail::NkMakeArg(args)), ...);
		return detail::NkRunPrintf(fmt, a);
	}

	/** @brief Définition de NkFormatTo (documentée à sa déclaration) */
	template <typename... Args> void NkFormatTo(NkString &out, NkStringView fmt, const Args &...args) {
		out.Append(NkFormat(fmt, args...));
	}

	/** @brief Définition de NkPrintfTo (documentée à sa déclaration) */
	template <typename... Args> void NkPrintfTo(NkString &out, NkStringView fmt, const Args &...args) {
		out.Append(NkPrintf(fmt, args...));
	}

	// Surcharge pour les conteneurs séquentiels
	/**
	 * @fn NkToString
	 * @brief Texte d'un conteneur séquentiel : « [a, b, c] »
	 * @tparam Container Type du conteneur
	 * @param c Conteneur
	 * @param props Spécification appliquée à chaque élément
	 * @return Le texte
	 */
	template <typename Container>
	traits::NkEnableIf_t<traits::NkIsSequentialContainer_v<Container>, NkString>
	NkToString(const Container &c, const NkFormatProps &props = {}) {
		NkString result = "[";
		bool first = true;
		for (auto it = nkentseu::GetBegin(c); it != nkentseu::GetEnd(c); ++it) {
			if (!first)
				result += ", ";
			result += NkToString(*it, props);
			first = false;
		}
		result += "]";
		return result;
	}

	// Surcharge pour les conteneurs associatifs (NkHashMap, NkUnorderedMap, NkMap)
	// L'itérateur retourne un NkPair<const Key, Value> : accès via .First et .Second
	/**
	 * @fn NkToString
	 * @brief Texte d'un conteneur associatif : « {clé: valeur, ...} »
	 * @tparam Container Type du conteneur
	 * @param c Conteneur
	 * @param props Spécification appliquée à chaque clé et à chaque valeur
	 * @return Le texte
	 */
	template <typename Container>
	traits::NkEnableIf_t<traits::NkIsAssociativeContainer_v<Container>, NkString>
	NkToString(const Container &c, const NkFormatProps &props = {}) {
		NkString result = "{";
		bool first = true;
		for (auto it = nkentseu::GetBegin(c); it != nkentseu::GetEnd(c); ++it) {
			if (!first)
				result += ", ";
			result += NkToString((*it).First, props);
			result += ": ";
			result += NkToString((*it).Second, props);
			first = false;
		}
		result += "}";
		return result;
	}

	// ============================================================
	// CORPS DE NkString::Fmt — défini ici car dépend de NkFormat
	// ============================================================

	template <typename... Args> NkString NkString::Fmt(const char *format, const Args &...args) {
		return NkFormat(NkStringView(format), args...);
	}

} // namespace nkentseu

// ============================================================
// MACRO DE CONVENANCE (dans l'espace global, préfixée NK_)
// ============================================================

/// Définit une spécialisation de NkFormatter<Type>.
/// Dans le bloc, la variable 'val' (const Type&) et 'props' (const NkFormatProps&) sont disponibles.
/// @example
///   NK_FORMATTER(Vec3) {
///       return nkentseu::NkFormat("({0}, {1}, {2})", val.x, val.y, val.z);
///   } NK_FORMATTER_END
#define NK_FORMATTER(Type)                                                                                             \
	template <> struct nkentseu::NkFormatter<Type> {                                                                   \
			static nkentseu::NkString Convert(const Type &val, const nkentseu::NkFormatProps &props)

#define NK_FORMATTER_END                                                                                               \
	}                                                                                                                  \
	;

#endif // NK_FORMAT_NKFORMAT_H_INCLUDED
