// AUTEUR : TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
// Copyright: (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech.
//            Tous droits réservés.
// =============================================================================
// NkOpenglEsNative.cpp — le GLSL de bureau donné à un GL ES natif (voir NkOpenglEsNative.h : pourquoi, mesures,
// limites)
// =============================================================================

#include "NkOpenglEsNative.h"
#include "NKPlatform/NkEnv.h"

namespace nkentseu {

	namespace {

		// Les précisions par défaut qu'ES exige (les types de base et chaque famille d'échantillonneurs que le
		// générateur NkSL écrit). Sans « float », tout nuanceur de fragment est refusé ; les échantillonneurs d'ombre
		// et de tableau n'ont AUCUNE précision par défaut en ES. Tous ces types existent en GLSL ES 3.10.
		const char *const kPrecisionsEs = "precision highp float;\n"
										  "precision highp int;\n"
										  "precision highp sampler2D;\n"
										  "precision highp sampler3D;\n"
										  "precision highp samplerCube;\n"
										  "precision highp sampler2DArray;\n"
										  "precision highp sampler2DShadow;\n"
										  "precision highp samplerCubeShadow;\n"
										  "precision highp sampler2DArrayShadow;\n"
										  "precision highp isampler2D;\n"
										  "precision highp usampler2D;\n";

		bool IsBlank(char c) {
			return c == ' ' || c == '\t' || c == '\r' || c == '\n';
		}

		bool IsLetterOrDigit(char c) {
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		}

		// Cherche la ligne « #version » : rend sa position (le '#') et la fin de la ligne (le '\n' ou la fin du texte),
		// ou faux si le texte commence par autre chose que des blancs et des commentaires avant elle.
		bool FindVersionLine(const char *src, const char *&begin, const char *&end) {
			const char *p = src;
			while (*p != '\0') {
				if (IsBlank(*p)) {
					++p;
				} else if (p[0] == '/' && p[1] == '/') {
					while (*p != '\0' && *p != '\n')
						++p;
				} else if (p[0] == '/' && p[1] == '*') {
					p += 2;
					while (*p != '\0' && !(p[0] == '*' && p[1] == '/'))
						++p;
					if (*p != '\0')
						p += 2;
				} else {
					break;
				}
			}
			const char *versionWord = "#version";
			for (int i = 0; versionWord[i] != '\0'; ++i) {
				if (p[i] != versionWord[i])
					return false;
			}
			begin = p;
			end = p;
			while (*end != '\0' && *end != '\n')
				++end;
			return true;
		}

		// Vrai si le mot entier « es » figure dans [debut, fin) (« #version 320 es », pas « #version 450 core »).
		bool LineHasEsProfile(const char *begin, const char *end) {
			for (const char *p = begin; p + 1 < end; ++p) {
				if (p[0] != 'e' || p[1] != 's')
					continue;
				const bool leftEdge = (p == begin) || !IsLetterOrDigit(p[-1]);
				const bool rightEdge = (p + 2 == end) || !IsLetterOrDigit(p[2]);
				if (leftEdge && rightEdge)
					return true;
			}
			return false;
		}

	} // namespace

	bool NkGlslIsDesktop(const char *src) {
		if (src == nullptr)
			return false;
		const char *begin = nullptr;
		const char *end = nullptr;
		if (!FindVersionLine(src, begin, end))
			return false;
		return !LineHasEsProfile(begin, end);
	}

	int NkGlslEsVersionForContext(int major, int minor) {
		if (major > 3 || (major == 3 && minor >= 2))
			return 320;
		return 310;
	}

	NkString NkGlslDesktopToEs(const char *src, int versionEs) {
		if (src == nullptr)
			return NkString();
		const char *begin = nullptr;
		const char *end = nullptr;
		if (!FindVersionLine(src, begin, end) || LineHasEsProfile(begin, end))
			return NkString(src);
		const int version = (versionEs == 320) ? 320 : 310;
		NkString out;
		// Ce qui précède la ligne (des commentaires) reste à sa place.
		out.Append(src, static_cast<NkString::SizeType>(begin - src));
		out.Append(version == 320 ? "#version 320 es\n" : "#version 310 es\n");
		// CONTRE-ÉPREUVE du banc (NK_MUTATION_ES_SANS_PRECISION=1) : les précisions ne sont pas posées, et tout
		// nuanceur de fragment doit être refusé. Inerte sans la variable.
		const char *mutation = env::GetEnvVar("NK_MUTATION_ES_SANS_PRECISION");
		if (!(mutation != nullptr && mutation[0] == '1'))
			out.Append(kPrecisionsEs);
		// Le reste, à partir de la ligne qui suit l'ancienne « #version ».
		out.Append(*end == '\n' ? end + 1 : end);
		return out;
	}

	namespace {

		// Le nombre de la ligne « #version NNN ... » ([debut, fin)), ou 0 s'il n'y en a pas.
		int VersionNumber(const char *begin, const char *end) {
			const char *p = begin + 8; // après « #version »
			while (p < end && (*p == ' ' || *p == '\t'))
				++p;
			int n = 0;
			while (p < end && *p >= '0' && *p <= '9') {
				n = n * 10 + (*p - '0');
				++p;
			}
			return n;
		}

	} // namespace

	bool NkGlslEsExceedsContext(const char *src, int versionEs) {
		if (src == nullptr)
			return false;
		const char *begin = nullptr;
		const char *end = nullptr;
		if (!FindVersionLine(src, begin, end) || !LineHasEsProfile(begin, end))
			return false;
		return VersionNumber(begin, end) > versionEs;
	}

	NkString NkGlslEsClampToContext(const char *src, int versionEs) {
		if (!NkGlslEsExceedsContext(src, versionEs))
			return NkString(src != nullptr ? src : "");
		// CONTRE-ÉPREUVE du banc (NK_MUTATION_ES_SANS_ABAISSER=1) : le texte reste tel quel. Inerte sans la variable.
		const char *mutation = env::GetEnvVar("NK_MUTATION_ES_SANS_ABAISSER");
		if (mutation != nullptr && mutation[0] == '1')
			return NkString(src);
		const char *begin = nullptr;
		const char *end = nullptr;
		(void)FindVersionLine(src, begin, end);
		NkString out;
		out.Append(src, static_cast<NkString::SizeType>(begin - src));
		out.Append(versionEs >= 320 ? "#version 320 es\n"
									: (versionEs >= 310 ? "#version 310 es\n" : "#version 300 es\n"));
		out.Append(*end == '\n' ? end + 1 : end);
		return out;
	}

} // namespace nkentseu
