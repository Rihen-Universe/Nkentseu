/**
 * @file NkSVGParsingHelpers.inl
 * @brief Les aides du codec SVG (SECTIONS 0 à 2) : les chaînes C écrites sans la bibliothèque standard
 *        (SvgStrCmp, SvgStrLen...), la lecture du texte (espaces, nombres, listes) et la table des 148 couleurs
 *        nommées de CSS.
 * @note Morceau de NkSVGCodec.cpp, inclus DANS son espace de noms anonyme : il ne se compile pas seul et ne
 *       s'inclut nulle part ailleurs.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

		// ─────────────────────────────────────────────────────────────────────────────
		// SECTION 0 (25/12/2026, lot 1 sans bibliothèque standard) : les chaînes C du codec, écrites ici avec le
		// comportement exact des fonctions de <cstring> qu'elles remplacent (std::strcmp, std::strncmp, std::strlen,
		// std::strncpy, std::strncat). Le banc des SVG témoins compare le rendu avant et après, octet pour octet.
		// ─────────────────────────────────────────────────────────────────────────────
		/// @brief Comme std::strcmp : différence des premiers octets (non signés) qui diffèrent, 0 si les chaînes sont égales.
		int SvgStrCmp(const char *a, const char *b) noexcept {
			const unsigned char *p = reinterpret_cast<const unsigned char *>(a),
								*q = reinterpret_cast<const unsigned char *>(b);
			while (*p && *p == *q) {
				++p;
				++q;
			}
			return int(*p) - int(*q);
		}

		/// @brief Comme std::strncmp : au plus n octets comparés, arrêt au premier zéro commun.
		int SvgStrNCmp(const char *a, const char *b, usize n) noexcept {
			for (usize i = 0; i < n; ++i) {
				const unsigned char x = static_cast<unsigned char>(a[i]), y = static_cast<unsigned char>(b[i]);
				if (x != y)
					return int(x) - int(y);
				if (!x)
					return 0;
			}
			return 0;
		}

		/// @brief Comme std::strlen.
		usize SvgStrLen(const char *s) noexcept {
			usize n = 0;
			while (s[n])
				++n;
			return n;
		}

		/// @brief Comme std::strncpy : au plus n octets copiés ; le reste jusqu'à n est rempli de zéros ; PAS de zéro final si
		/// la source a n octets ou plus (les appelants le posent eux-mêmes).
		char *SvgStrNCpy(char *d, const char *s, usize n) noexcept {
			usize i = 0;
			for (; i < n && s[i]; ++i)
				d[i] = s[i];
			for (; i < n; ++i)
				d[i] = 0;
			return d;
		}

		/// @brief Comme std::strncat : au plus n octets de s ajoutés au bout de d, puis un zéro.
		char *SvgStrNCat(char *d, const char *s, usize n) noexcept {
			const usize l = SvgStrLen(d);
			usize i = 0;
			for (; i < n && s[i]; ++i)
				d[l + i] = s[i];
			d[l + i] = 0;
			return d;
		}

		// ─────────────────────────────────────────────────────────────────────────────
		// SECTION 1 : Helpers parsing texte
		// ─────────────────────────────────────────────────────────────────────────────

		inline bool IsSpace(char c) noexcept {
			return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
		}

		inline bool IsDigit(char c) noexcept {
			return c >= '0' && c <= '9';
		}

		inline const char *SkipWS(const char *p) noexcept {
			while (*p && IsSpace(*p))
				++p;
			return p;
		}

		inline const char *SkipWSComma(const char *p) noexcept {
			while (*p && (IsSpace(*p) || *p == ','))
				++p;
			return p;
		}

		/// @brief Parse un float style strtod (sans locale). Avance @p end si fourni.
		float32 ParseFloat(const char *s, const char **endOut = nullptr) noexcept {
			const char *p = s ? SkipWS(s) : nullptr;
			if (!p) {
				if (endOut)
					*endOut = nullptr;
				return 0.f;
			}
			float32 sign = 1.f;
			if (*p == '+')
				++p;
			else if (*p == '-') {
				sign = -1.f;
				++p;
			}
			float64 v = 0.0;
			while (IsDigit(*p)) {
				v = v * 10.0 + (float64)(*p - '0');
				++p;
			}
			if (*p == '.') {
				++p;
				float64 f = 0.1;
				while (IsDigit(*p)) {
					v += (float64)(*p - '0') * f;
					f *= 0.1;
					++p;
				}
			}
			if (*p == 'e' || *p == 'E') {
				++p;
				int32 esign = 1, e = 0;
				if (*p == '+')
					++p;
				else if (*p == '-') {
					esign = -1;
					++p;
				}
				while (IsDigit(*p)) {
					e = e * 10 + (*p - '0');
					++p;
				}
				v *= math::NkPow(10.0, (float64)(esign * e));
			}
			if (endOut)
				*endOut = p;
			return (float32)(sign * v);
		}

		/// @brief Strcasecmp portable (les noms CSS sont insensibles a la casse).
		int32 StrCaseCmp(const char *a, const char *b) noexcept {
			while (*a && *b) {
				const char ca = (*a >= 'A' && *a <= 'Z') ? (char)(*a + 32) : *a;
				const char cb = (*b >= 'A' && *b <= 'Z') ? (char)(*b + 32) : *b;
				if (ca != cb)
					return ca - cb;
				++a;
				++b;
			}
			return *a - *b;
		}

		/// @brief Decode UN point de code UTF-8 et avance @p p. 0 en fin ou sur octet
		/// invalide. (Il venait de NKFont ; le codec ne depend plus de NKFont, et
		/// douze lignes valent mieux qu'une arete entre deux modules.)
		uint32 DecoderUTF8(const char *&p, const char *end) noexcept {
			if (p >= end)
				return 0u;
			const uint8 c0 = (uint8)*p++;
			if (c0 < 0x80u)
				return c0;
			int32 continuationBytes = 0;
			uint32 cp = 0;
			if ((c0 & 0xE0u) == 0xC0u) {
				cp = c0 & 0x1Fu;
				continuationBytes = 1;
			} else if ((c0 & 0xF0u) == 0xE0u) {
				cp = c0 & 0x0Fu;
				continuationBytes = 2;
			} else if ((c0 & 0xF8u) == 0xF0u) {
				cp = c0 & 0x07u;
				continuationBytes = 3;
			} else {
				return 0xFFFDu; // octet de continuation isole : le caractere de remplacement
			}
			for (int32 i = 0; i < continuationBytes; ++i) {
				if (p >= end)
					return 0xFFFDu;
				const uint8 c = (uint8)*p;
				if ((c & 0xC0u) != 0x80u)
					return 0xFFFDu;
				cp = (cp << 6) | (uint32)(c & 0x3Fu);
				++p;
			}
			return cp;
		}

		/// @brief Encode un point de code en UTF-8. @return le nombre d'octets ecrits.
		int32 EncoderUTF8(uint32 cp, char *out, int32 outSz) noexcept {
			if (cp < 0x80u && outSz >= 1) {
				out[0] = (char)cp;
				return 1;
			}
			if (cp < 0x800u && outSz >= 2) {
				out[0] = (char)(0xC0u | (cp >> 6));
				out[1] = (char)(0x80u | (cp & 0x3Fu));
				return 2;
			}
			if (cp < 0x10000u && outSz >= 3) {
				out[0] = (char)(0xE0u | (cp >> 12));
				out[1] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
				out[2] = (char)(0x80u | (cp & 0x3Fu));
				return 3;
			}
			if (outSz >= 4) {
				out[0] = (char)(0xF0u | (cp >> 18));
				out[1] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
				out[2] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
				out[3] = (char)(0x80u | (cp & 0x3Fu));
				return 4;
			}
			return 0;
		}

		int32 HexDigit(char c) noexcept {
			if (c >= '0' && c <= '9')
				return c - '0';
			if (c >= 'a' && c <= 'f')
				return c - 'a' + 10;
			if (c >= 'A' && c <= 'F')
				return c - 'A' + 10;
			return -1;
		}

		// ─────────────────────────────────────────────────────────────────────────────
		// SECTION 2 : Table des noms de couleurs CSS (148 noms standards)
		// ─────────────────────────────────────────────────────────────────────────────

		struct NkNamedColor {
				const char *name;
				uint8 r, g, b;
		};

		const NkNamedColor kNamedColors[] = {
			{"aliceblue", 240, 248, 255},
			{"antiquewhite", 250, 235, 215},
			{"aqua", 0, 255, 255},
			{"aquamarine", 127, 255, 212},
			{"azure", 240, 255, 255},
			{"beige", 245, 245, 220},
			{"bisque", 255, 228, 196},
			{"black", 0, 0, 0},
			{"blanchedalmond", 255, 235, 205},
			{"blue", 0, 0, 255},
			{"blueviolet", 138, 43, 226},
			{"brown", 165, 42, 42},
			{"burlywood", 222, 184, 135},
			{"cadetblue", 95, 158, 160},
			{"chartreuse", 127, 255, 0},
			{"chocolate", 210, 105, 30},
			{"coral", 255, 127, 80},
			{"cornflowerblue", 100, 149, 237},
			{"cornsilk", 255, 248, 220},
			{"crimson", 220, 20, 60},
			{"cyan", 0, 255, 255},
			{"darkblue", 0, 0, 139},
			{"darkcyan", 0, 139, 139},
			{"darkgoldenrod", 184, 134, 11},
			{"darkgray", 169, 169, 169},
			{"darkgreen", 0, 100, 0},
			{"darkgrey", 169, 169, 169},
			{"darkkhaki", 189, 183, 107},
			{"darkmagenta", 139, 0, 139},
			{"darkolivegreen", 85, 107, 47},
			{"darkorange", 255, 140, 0},
			{"darkorchid", 153, 50, 204},
			{"darkred", 139, 0, 0},
			{"darksalmon", 233, 150, 122},
			{"darkseagreen", 143, 188, 143},
			{"darkslateblue", 72, 61, 139},
			{"darkslategray", 47, 79, 79},
			{"darkslategrey", 47, 79, 79},
			{"darkturquoise", 0, 206, 209},
			{"darkviolet", 148, 0, 211},
			{"deeppink", 255, 20, 147},
			{"deepskyblue", 0, 191, 255},
			{"dimgray", 105, 105, 105},
			{"dimgrey", 105, 105, 105},
			{"dodgerblue", 30, 144, 255},
			{"firebrick", 178, 34, 34},
			{"floralwhite", 255, 250, 240},
			{"forestgreen", 34, 139, 34},
			{"fuchsia", 255, 0, 255},
			{"gainsboro", 220, 220, 220},
			{"ghostwhite", 248, 248, 255},
			{"gold", 255, 215, 0},
			{"goldenrod", 218, 165, 32},
			{"gray", 128, 128, 128},
			{"green", 0, 128, 0},
			{"greenyellow", 173, 255, 47},
			{"grey", 128, 128, 128},
			{"honeydew", 240, 255, 240},
			{"hotpink", 255, 105, 180},
			{"indianred", 205, 92, 92},
			{"indigo", 75, 0, 130},
			{"ivory", 255, 255, 240},
			{"khaki", 240, 230, 140},
			{"lavender", 230, 230, 250},
			{"lavenderblush", 255, 240, 245},
			{"lawngreen", 124, 252, 0},
			{"lemonchiffon", 255, 250, 205},
			{"lightblue", 173, 216, 230},
			{"lightcoral", 240, 128, 128},
			{"lightcyan", 224, 255, 255},
			{"lightgoldenrodyellow", 250, 250, 210},
			{"lightgray", 211, 211, 211},
			{"lightgreen", 144, 238, 144},
			{"lightgrey", 211, 211, 211},
			{"lightpink", 255, 182, 193},
			{"lightsalmon", 255, 160, 122},
			{"lightseagreen", 32, 178, 170},
			{"lightskyblue", 135, 206, 250},
			{"lightslategray", 119, 136, 153},
			{"lightslategrey", 119, 136, 153},
			{"lightsteelblue", 176, 196, 222},
			{"lightyellow", 255, 255, 224},
			{"lime", 0, 255, 0},
			{"limegreen", 50, 205, 50},
			{"linen", 250, 240, 230},
			{"magenta", 255, 0, 255},
			{"maroon", 128, 0, 0},
			{"mediumaquamarine", 102, 205, 170},
			{"mediumblue", 0, 0, 205},
			{"mediumorchid", 186, 85, 211},
			{"mediumpurple", 147, 112, 219},
			{"mediumseagreen", 60, 179, 113},
			{"mediumslateblue", 123, 104, 238},
			{"mediumspringgreen", 0, 250, 154},
			{"mediumturquoise", 72, 209, 204},
			{"mediumvioletred", 199, 21, 133},
			{"midnightblue", 25, 25, 112},
			{"mintcream", 245, 255, 250},
			{"mistyrose", 255, 228, 225},
			{"moccasin", 255, 228, 181},
			{"navajowhite", 255, 222, 173},
			{"navy", 0, 0, 128},
			{"oldlace", 253, 245, 230},
			{"olive", 128, 128, 0},
			{"olivedrab", 107, 142, 35},
			{"orange", 255, 165, 0},
			{"orangered", 255, 69, 0},
			{"orchid", 218, 112, 214},
			{"palegoldenrod", 238, 232, 170},
			{"palegreen", 152, 251, 152},
			{"paleturquoise", 175, 238, 238},
			{"palevioletred", 219, 112, 147},
			{"papayawhip", 255, 239, 213},
			{"peachpuff", 255, 218, 185},
			{"peru", 205, 133, 63},
			{"pink", 255, 192, 203},
			{"plum", 221, 160, 221},
			{"powderblue", 176, 224, 230},
			{"purple", 128, 0, 128},
			{"red", 255, 0, 0},
			{"rosybrown", 188, 143, 143},
			{"royalblue", 65, 105, 225},
			{"saddlebrown", 139, 69, 19},
			{"salmon", 250, 128, 114},
			{"sandybrown", 244, 164, 96},
			{"seagreen", 46, 139, 87},
			{"seashell", 255, 245, 238},
			{"sienna", 160, 82, 45},
			{"silver", 192, 192, 192},
			{"skyblue", 135, 206, 235},
			{"slateblue", 106, 90, 205},
			{"slategray", 112, 128, 144},
			{"slategrey", 112, 128, 144},
			{"snow", 255, 250, 250},
			{"springgreen", 0, 255, 127},
			{"steelblue", 70, 130, 180},
			{"tan", 210, 180, 140},
			{"teal", 0, 128, 128},
			{"thistle", 216, 191, 216},
			{"tomato", 255, 99, 71},
			{"turquoise", 64, 224, 208},
			{"violet", 238, 130, 238},
			{"wheat", 245, 222, 179},
			{"white", 255, 255, 255},
			{"whitesmoke", 245, 245, 245},
			{"yellow", 255, 255, 0},
			{"yellowgreen", 154, 205, 50},
		};
		constexpr int32 kNamedColorsCount = (int32)(sizeof(kNamedColors) / sizeof(kNamedColors[0]));

