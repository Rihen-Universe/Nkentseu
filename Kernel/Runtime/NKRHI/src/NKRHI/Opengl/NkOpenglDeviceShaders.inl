/**
 * @file NkOpenglDeviceShaders.inl
 * @brief Les shaders du périphérique OpenGL : réécriture du GLSL pour WebGL2 (GLSL ES 3.00 strict) et pour le
 *        cœur 4.1 de macOS, compilation des étapes, création et destruction des programmes.
 * @note Morceau de NkOpenglDevice.cpp (découpé le 30/12/2026), inclus à sa place dans l'espace de noms nkentseu :
 *       il se sert des fonctions internes (static) du fichier ; il ne se compile pas seul et ne s'inclut nulle
 *       part ailleurs. Les déclarations restent dans NkOpenglDevice.h.
 * @author TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech
 * @copyright (c) 2022-2026 TEUGUIA TADJUIDJE Rodolf Séderis, Rihen Tech. Tous droits réservés.
 */

	// =============================================================================
	// Adaptation WebGL2 (Emscripten uniquement)
	// =============================================================================
	// WebGL2 = GLSL ES 3.00 STRICT (mesure sur Chrome/ANGLE, cf. PLATEFORMES_ETAT) :
	//   - seul "#version 300 es" est accepte (310/320 es et tout profil desktop
	//     "NNN core" sont rejetes : "invalid version directive") ;
	//   - layout(binding = N) est INTERDIT partout (samplers ET blocs UBO :
	//     "invalid layout qualifier: not supported") ;
	//   - layout(location = N) n'est legal QUE sur les entrees du VS et les
	//     sorties du FS (pas sur les varyings) — le matching varying se fait
	//     alors PAR NOM (identiques cote VS/FS dans nos generateurs).
	// Or nos generateurs (NkSL codegen GLSL "#version 430 core" et SPIRV-Cross
	// ES "#version 320 es") produisent tous des bindings explicites — c'est le
	// contrat du backend GL (il ne fait AUCUN cablage par nom). Ce shim adapte
	// donc le GLSL a la volee au moment de CreateShader :
	//   1. en-tete remplace par "#version 300 es" + precisions par defaut
	//      (les samplers d'ombre/array n'ont PAS de precision par defaut en ES) ;
	//   2. qualifiers binding retires du texte, MAIS collectes (nom -> binding) ;
	//   3. qualifiers location retires des varyings (gardes sur VS in / FS out) ;
	//   4. apres glLinkProgram : les bindings collectes sont re-appliques par nom
	//      (glUniformBlockBinding pour les UBO, glUniform1i pour les samplers) —
	//      le reste du backend (unites de texture, points UBO) est inchange.
	// Zero impact hors Web : tout est sous NKENTSEU_PLATFORM_EMSCRIPTEN.
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
	namespace {

		struct NkWebGLBindingFix {
				char name[96] = {0};
				int binding = 0;
				bool isBlock = false; // true = bloc UBO, false = sampler
		};

		inline bool NkWebIsIdent(char c) {
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		}

		// Cherche la sous-chaine `sub` dans [s,e) (strstr BORNE a la ligne :
		// strstr classique lirait au-dela et matcherait les lignes suivantes).
		const char *NkWebFindSub(const char *s, const char *e, const char *sub) {
			const size_t sl = strlen(sub);
			for (const char *p = s; p + sl <= e; ++p)
				if (strncmp(p, sub, sl) == 0)
					return p;
			return nullptr;
		}

		// Cherche le mot entier `word` dans [s,e). Retourne le pointeur ou nullptr.
		const char *NkWebFindWord(const char *s, const char *e, const char *word) {
			const size_t wl = strlen(word);
			for (const char *p = s; p + wl <= e; ++p) {
				if (strncmp(p, word, wl) != 0)
					continue;
				const bool okL = (p == s) || !NkWebIsIdent(p[-1]);
				const bool okR = (p + wl == e) || !NkWebIsIdent(p[wl]);
				if (okL && okR)
					return p;
			}
			return nullptr;
		}

		// Adapte UNE ligne de GLSL genere. Ajoute le resultat a `out` et collecte
		// les bindings retires dans `fixes`.
		void NkWebAdaptLine(const char *line, const char *lineEnd, GLenum stage, NkString &out,
							NkVector<NkWebGLBindingFix> &fixes) {
			const char *p = line;
			while (p < lineEnd && (*p == ' ' || *p == '\t'))
				++p;

			// ── 1. En-tete #version -> 300 es + precisions par defaut ────────────
			if (lineEnd - p >= 8 && strncmp(p, "#version", 8) == 0) {
				out += "#version 300 es\n";
				out += "precision highp float;\n";
				out += "precision highp int;\n";
				out += "precision highp sampler2D;\n";
				out += "precision highp sampler3D;\n";
				out += "precision highp samplerCube;\n";
				out += "precision highp sampler2DArray;\n";
				out += "precision highp sampler2DShadow;\n";
				out += "precision highp samplerCubeShadow;\n";
				out += "precision highp sampler2DArrayShadow;\n";
				out += "precision highp isampler2D;\n";
				out += "precision highp usampler2D;\n";
				return;
			}

			// ── 2. Ligne sans layout(...) : copie telle quelle ───────────────────
			const char *lay = NkWebFindWord(p, lineEnd, "layout");
			const char *open = nullptr;
			if (lay) {
				open = lay + 6;
				while (open < lineEnd && (*open == ' ' || *open == '\t'))
					++open;
				if (open >= lineEnd || *open != '(')
					lay = nullptr;
			}
			if (!lay) {
				out.Append(line, (uint32)(lineEnd - line));
				out += "\n";
				return;
			}
			const char *close = open;
			while (close < lineEnd && *close != ')')
				++close;
			if (close >= lineEnd) { // layout( non ferme sur la ligne : inattendu
				out.Append(line, (uint32)(lineEnd - line));
				out += "\n";
				return;
			}

			// Nature de la declaration (partie APRES la parenthese fermante).
			const char *rest = close + 1;
			const bool hasUniform = NkWebFindWord(rest, lineEnd, "uniform") != nullptr;
			const bool hasSampler =
				NkWebFindSub(rest, lineEnd, "sampler") != nullptr || NkWebFindSub(rest, lineEnd, "image") != nullptr;
			const bool isIn = NkWebFindWord(rest, lineEnd, "in") != nullptr;
			const bool isOut = NkWebFindWord(rest, lineEnd, "out") != nullptr;

			// ── 3. Reconstruire la liste de qualifiers sans binding/location ─────
			char kept[160] = {0};
			size_t keptLen = 0;
			int bindingVal = -1;
			const char *q = open + 1;
			while (q < close) {
				// isole un qualifier [q, qe) (separe par des virgules)
				const char *qe = q;
				while (qe < close && *qe != ',')
					++qe;
				// trim
				const char *ts = q;
				while (ts < qe && (*ts == ' ' || *ts == '\t'))
					++ts;
				const char *te = qe;
				while (te > ts && (te[-1] == ' ' || te[-1] == '\t'))
					--te;
				const size_t tl = (size_t)(te - ts);
				const bool isBinding = tl >= 7 && strncmp(ts, "binding", 7) == 0 && !NkWebIsIdent(ts[7]);
				const bool isLocation = tl >= 8 && strncmp(ts, "location", 8) == 0 && !NkWebIsIdent(ts[8]);
				// "set = N" (dialecte Vulkan, jamais legal en GL/WebGL) : retire.
				const bool isSet = tl >= 3 && strncmp(ts, "set", 3) == 0 && !NkWebIsIdent(ts[3]);
				if (isSet) {
					q = qe + 1;
					continue;
				}
				if (isBinding) {
					const char *v = ts + 7;
					while (v < te && (*v == ' ' || *v == '=' || *v == '\t'))
						++v;
					bindingVal = atoi(v);
				} else {
					// location : retiree des varyings (VS out / FS in), gardee sur
					// VS in (attributs) et FS out (cibles de rendu).
					const bool dropLocation =
						isLocation && !hasUniform &&
						((stage == GL_VERTEX_SHADER && isOut && !isIn) || (stage == GL_FRAGMENT_SHADER && isIn));
					if (!dropLocation && tl > 0 && keptLen + tl + 2 < sizeof(kept)) {
						if (keptLen) {
							kept[keptLen++] = ',';
							kept[keptLen++] = ' ';
						}
						memcpy(kept + keptLen, ts, tl);
						keptLen += tl;
						kept[keptLen] = '\0';
					}
				}
				q = qe + 1;
			}

			// ── 4. Collecte du binding retire (nom -> point de binding) ──────────
			if (bindingVal >= 0 && hasUniform) {
				NkWebGLBindingFix fix;
				fix.binding = bindingVal;
				if (hasSampler) {
					// sampler : dernier identifiant avant ';' (ignore un eventuel [N])
					fix.isBlock = false;
					const char *semi = rest;
					const char *lastSemi = nullptr;
					while ((semi = (const char *)memchr(semi, ';', (size_t)(lineEnd - semi))) != nullptr) {
						lastSemi = semi;
						++semi;
					}
					const char *ne = lastSemi ? lastSemi : lineEnd;
					while (ne > rest && !NkWebIsIdent(ne[-1]) && ne[-1] != ']')
						--ne;
					if (ne > rest && ne[-1] == ']') { // strip [N]
						while (ne > rest && ne[-1] != '[')
							--ne;
						if (ne > rest)
							--ne; // '['
					}
					const char *ns = ne;
					while (ns > rest && NkWebIsIdent(ns[-1]))
						--ns;
					const size_t nl = (size_t)(ne - ns);
					if (nl > 0 && nl < sizeof(fix.name)) {
						memcpy(fix.name, ns, nl);
						fix.name[nl] = '\0';
						fixes.PushBack(fix);
					}
				} else {
					// bloc UBO : premier identifiant apres le mot-cle "uniform"
					// (en sautant les qualifiers de precision).
					fix.isBlock = true;
					const char *u = NkWebFindWord(rest, lineEnd, "uniform");
					const char *ns = u ? u + 7 : rest;
					const char *name = nullptr;
					size_t nameLen = 0;
					while (ns < lineEnd) {
						while (ns < lineEnd && !NkWebIsIdent(*ns))
							++ns;
						const char *ne = ns;
						while (ne < lineEnd && NkWebIsIdent(*ne))
							++ne;
						const size_t nl = (size_t)(ne - ns);
						const bool isPrec = (nl == 5 && strncmp(ns, "highp", 5) == 0) ||
											(nl == 4 && strncmp(ns, "lowp", 4) == 0) ||
											(nl == 7 && strncmp(ns, "mediump", 7) == 0);
						if (nl > 0 && !isPrec) {
							name = ns;
							nameLen = nl;
							break;
						}
						ns = ne;
					}
					if (name && nameLen < sizeof(fix.name)) {
						memcpy(fix.name, name, nameLen);
						fix.name[nameLen] = '\0';
						fixes.PushBack(fix);
					}
				}
			}

			// ── 5. Re-emission de la ligne ───────────────────────────────────────
			out.Append(line, (uint32)(lay - line)); // avant "layout"
			if (keptLen) {
				out += "layout(";
				out.Append(kept, (uint32)keptLen);
				out += ") ";
			}
			// apres ')' : trim des espaces de tete pour eviter "  uniform"
			const char *tail = close + 1;
			while (tail < lineEnd && (*tail == ' ' || *tail == '\t'))
				++tail;
			out.Append(tail, (uint32)(lineEnd - tail));
			out += "\n";
		}

		// Fusion des samplers de cookies (limite WebGL2/SwiftShader) ─────────────
		// Le fragment PBR declare 24 samplers TOUS actifs (4 materiau + 3 IBL +
		// sky + voxelAO + 2 shadow + matcap + 8 cookies 2D + 4 cookies cube), or
		// SwiftShader n'accorde que MAX_TEXTURE_IMAGE_UNITS=16 au fragment ->
		// glLinkProgram echoue ("texture image units count exceeds...") et la
		// scene 3D ne peut pas s'initialiser. En GLSL seuls les samplers
		// REELLEMENT echantillonnes comptent : on redirige donc les USAGES des
		// cookies 1..7 (2D) et 1..3 (cube) vers le slot 0 — memes longueurs
		// d'identifiant, remplacement in-place — ce qui rend les samplers 1..N
		// inactifs (elimines par le compilateur) : 24 -> 14 unites. Cout visuel :
		// toutes les lumieres a cookie partagent la texture du slot 0 (aucune
		// dans les demos). Les declarations restent : leurs webFixes retombent
		// sur glGetUniformLocation == -1, ignore proprement.
		// Remap des unites de texture hautes (limite WebGL2/SwiftShader) ─────────
		// SwiftShader n'accorde que MAX_TEXTURE_IMAGE_UNITS=16 unites au fragment.
		// Or nos conventions NkSL placent des samplers aux bindings 21/26/27/28
		// (cube cookie 0, sky, voxel AO, matcap) : glUniform1i(loc, 26) est LEGAL
		// a l'appel, mais TOUT draw d'un programme dont un sampler actif pointe
		// une unite >= 16 leve GL_INVALID_OPERATION NATIF (sans message console —
		// la validation JS de WebGL passe, c'est le driver qui refuse). C'etait
		// la cause des "GLAD: ERROR 1282 in glDrawElements" en boucle : AUCUN
		// draw indexe 3D ne partait, ecran noir.
		// Table de remap GLOBALE (unites < 16), verifiee sans collision contre
		// les samplers ACTIFS de chaque programme concerne (apres fusion des
		// cookies, cf. NkWebMergeCookieSamplers) :
		//   PBR           : actifs {3..6,8..13} + 21,26,27,28 -> libres {2,7,14,15}
		//   DeferredLight : actifs {0..3,8..11,13} + 21       -> 14 libre
		//   Layered       : actifs {11,12} + 27               -> 2 libre
		//   Skybox        : actif  {} + 26                    -> 15 libre
		// Appliquee des DEUX cotes : glUniform1i au link (ci-dessous) ET
		// glActiveTexture dans ApplyDescriptors (meme .cpp) — toujours coherents.
		inline uint32 NkWebRemapTexUnit(uint32 b) {
			switch (b) {
				case 21:
					return 14;
				case 26:
					return 15;
				case 27:
					return 2;
				case 28:
					return 7;
				default:
					return b;
			}
		}

		// Trouve un identifiant cookie "tLight3D[Cube]CookieN" (N=1..9, mot entier)
		// dans [s,e). Retourne le pointeur sur le chiffre N, ou nullptr.
		char *NkWebFindCookieDigit(char *s, const char *e) {
			static const char *kPrefix2D = "tLight3DCookie";	   // + chiffre
			static const char *kPrefixCube = "tLight3DCubeCookie"; // + chiffre
			const size_t l2D = strlen(kPrefix2D), lCube = strlen(kPrefixCube);
			for (char *p = s; p + l2D + 1 <= e; ++p) {
				if (p > s && NkWebIsIdent(p[-1]))
					continue; // pas un debut de mot
				char *digit = nullptr;
				if (p + lCube + 1 <= e && strncmp(p, kPrefixCube, lCube) == 0)
					digit = p + lCube;
				else if (strncmp(p, kPrefix2D, l2D) == 0)
					digit = p + l2D;
				if (!digit)
					continue;
				if (*digit >= '1' && *digit <= '9' && (digit + 1 == e || !NkWebIsIdent(digit[1])))
					return digit;
			}
			return nullptr;
		}

		// Pre-passe : supprime les DECLARATIONS des cookies 1..N et redirige leurs
		// USAGES vers le slot 0. Opere ligne par ligne sur une copie de la source.
		NkString NkWebMergeCookieSamplers(const char *src) {
			NkString out;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *lineEnd = nl ? nl : end;
				// Ligne de DECLARATION d'un cookie 1..N ? (uniform + sampler + ident)
				const bool isDecl = NkWebFindWord(p, lineEnd, "uniform") != nullptr &&
									NkWebFindSub(p, lineEnd, "sampler") != nullptr &&
									NkWebFindCookieDigit((char *)p, lineEnd) != nullptr;
				if (!isDecl) {
					const uint32 before = out.Length();
					out.Append(p, (uint32)(lineEnd - p));
					out += "\n";
					// Redirection in-place des usages (longueur inchangee).
					char *w = (char *)out.CStr() + before;
					char *we = (char *)out.CStr() + out.Length();
					for (char *d = NkWebFindCookieDigit(w, we); d; d = NkWebFindCookieDigit(d + 1, we))
						*d = '0';
				}
				p = nl ? nl + 1 : end;
			}
			return out;
		}

		// Adapte une source complete. Retourne la source WebGL2 et remplit `fixes`.
		NkString NkWebGL2AdaptGLSL(const char *src, GLenum stage, NkVector<NkWebGLBindingFix> &fixes) {
			// Pre-passe cookies : ramene le fragment PBR sous MAX_TEXTURE_IMAGE_UNITS
			// (cf. NkWebMergeCookieSamplers). No-op pour les shaders sans cookies.
			NkString merged = NkWebMergeCookieSamplers(src);
			src = merged.CStr();
			NkString out;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *lineEnd = nl ? nl : end;
				// strip \r final (sources potentiellement CRLF)
				const char *le = lineEnd;
				if (le > p && le[-1] == '\r')
					--le;
				NkWebAdaptLine(p, le, stage, out, fixes);
				p = nl ? nl + 1 : end;
			}
			return out;
		}

	} // namespace
#endif // NKENTSEU_PLATFORM_EMSCRIPTEN

	// =============================================================================
	// Adaptation GLSL 4.1 core (macOS uniquement, 2026-10-01)
	// =============================================================================
	// Sur macOS, SPIRV-Cross ecrit deja du « #version 410 » (NkShaderConvert.cpp),
	// mais il garde les layout(binding = N) sous GL_ARB_shading_language_420pack,
	// extension qu'Apple n'expose pas ; et NkSL ecrit du 430. Ce shim, au moment
	// de CreateShader :
	//   1. pose « #version 410 core » et retire l'extension 420pack ;
	//   2. retire les qualifiers binding/set, MAIS les collecte (nom -> binding),
	//      puis les repose par nom apres le link (glUniformBlockBinding, glUniform1i)
	//      -- meme contrat que le shim WebGL2 ci-dessus, locations conservees
	//      (legales en 4.1 sur les varyings) ;
	//   3. sans glClipControl, remappe la profondeur dans le vertex shader : le
	//      main d'origine est renomme, un nouveau main l'appelle puis fait
	//      z = 2z - w. Les matrices du moteur visent [0,1] (convention Vulkan) ;
	//      ainsi le tampon de profondeur contient les MEMES valeurs qu'ailleurs
	//      (ombres, reconstruction de position) et rien n'est coupe devant.
	// Zero impact hors macOS : tout est sous NK_GL_41 (macOS, ou la simulation
	// NK_GL_SIMULATE_41, jamais definie par defaut -- cf. NkOpenglCompat41.h).
#if defined(NK_GL_41)
	namespace {

		struct NkGL41Binding {
				char name[96] = {0};
				int binding = 0;
				int nombre = 1;	   // > 1 : tableau d'echantillonneurs (unites consecutives)
				bool block = false; // bloc UBO, sinon echantillonneur
		};

		inline bool NkGL41Ident(char c) {
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		}

		// Mot entier `mot` dans [s,e), borne a la ligne.
		const char *NkGL41Word(const char *s, const char *e, const char *word) {
			const size_t l = strlen(word);
			for (const char *p = s; p + l <= e; ++p) {
				if (strncmp(p, word, l) != 0)
					continue;
				if ((p == s || !NkGL41Ident(p[-1])) && (p + l == e || !NkGL41Ident(p[l])))
					return p;
			}
			return nullptr;
		}

		const char *NkGL41Under(const char *s, const char *e, const char *under) {
			const size_t l = strlen(under);
			for (const char *p = s; p + l <= e; ++p)
				if (strncmp(p, under, l) == 0)
					return p;
			return nullptr;
		}

		void NkGL41AdaptLine(const char *line, const char *end, bool vertex, NkString &out,
								NkVector<NkGL41Binding> &bindings, bool &mainRenamed) {
			const char *p = line;
			while (p < end && (*p == ' ' || *p == '\t'))
				++p;

			// ── 1. En-tete et extension 420pack ─────────────────────────────────
			if (end - p >= 8 && strncmp(p, "#version", 8) == 0) {
				out += "#version 410 core\n";
				return;
			}
			if (end - p >= 10 && strncmp(p, "#extension", 10) == 0 &&
				NkGL41Under(p, end, "shading_language_420pack") != nullptr)
				return; // retiree : ses bindings le sont aussi

			// ── 3. main du vertex shader : renomme (le vrai main est ajoute) ────
			if (vertex && !mainRenamed) {
				const char *v = NkGL41Word(p, end, "void");
				const char *m = NkGL41Word(p, end, "main");
				if (v == p && m) {
					const char *q = m + 4;
					while (q < end && (*q == ' ' || *q == '\t'))
						++q;
					if (q < end && *q == '(' && memchr(q, ';', (size_t)(end - q)) == nullptr) {
						out.Append(line, (uint32)(m - line));
						out += "nk_main_gl41";
						out.Append(m + 4, (uint32)(end - (m + 4)));
						out += "\n";
						mainRenamed = true;
						return;
					}
				}
			}

			// ── 2. layout(...) : binding et set retires, binding collecte ───────
			const char *lay = NkGL41Word(p, end, "layout");
			const char *opening = nullptr;
			if (lay) {
				opening = lay + 6;
				while (opening < end && (*opening == ' ' || *opening == '\t'))
					++opening;
				if (opening >= end || *opening != '(')
					lay = nullptr;
			}
			const char *closing = opening;
			if (lay) {
				while (closing < end && *closing != ')')
					++closing;
				if (closing >= end)
					lay = nullptr;
			}
			if (!lay) {
				out.Append(line, (uint32)(end - line));
				out += "\n";
				return;
			}

			char guards[160] = {0};
			size_t guardCount = 0;
			int binding = -1;
			for (const char *q = opening + 1; q < closing;) {
				const char *qe = q;
				while (qe < closing && *qe != ',')
					++qe;
				const char *ts = q;
				while (ts < qe && (*ts == ' ' || *ts == '\t'))
					++ts;
				const char *te = qe;
				while (te > ts && (te[-1] == ' ' || te[-1] == '\t'))
					--te;
				const size_t tl = (size_t)(te - ts);
				const bool isBinding = tl >= 7 && strncmp(ts, "binding", 7) == 0 && !NkGL41Ident(ts[7]);
				const bool isSet = tl >= 3 && strncmp(ts, "set", 3) == 0 && !NkGL41Ident(ts[3]);
				if (isBinding) {
					const char *v = ts + 7;
					while (v < te && (*v == ' ' || *v == '=' || *v == '\t'))
						++v;
					binding = atoi(v);
				} else if (!isSet && tl > 0 && guardCount + tl + 2 < sizeof(guards)) {
					if (guardCount) {
						guards[guardCount++] = ',';
						guards[guardCount++] = ' ';
					}
					memcpy(guards + guardCount, ts, tl);
					guardCount += tl;
					guards[guardCount] = '\0';
				}
				q = qe + 1;
			}

			const char *remainder = closing + 1;
			if (binding >= 0 && NkGL41Word(remainder, end, "uniform") != nullptr) {
				NkGL41Binding l;
				l.binding = binding;
				const char *name = nullptr;
				size_t nameLength = 0;
				if (NkGL41Under(remainder, end, "sampler") != nullptr) {
					// echantillonneur : dernier identifiant avant ';', [N] eventuel
					const char *e = (const char *)memchr(remainder, ';', (size_t)(end - remainder));
					if (!e)
						e = end;
					while (e > remainder && (e[-1] == ' ' || e[-1] == '\t'))
						--e;
					if (e > remainder && e[-1] == ']') {
						const char *bracket = e - 1;
						while (bracket > remainder && *bracket != '[')
							--bracket;
						const int n = atoi(bracket + 1);
						l.nombre = n > 1 ? n : 1;
						e = bracket;
						while (e > remainder && (e[-1] == ' ' || e[-1] == '\t'))
							--e;
					}
					const char *s = e;
					while (s > remainder && NkGL41Ident(s[-1]))
						--s;
					name = s;
					nameLength = (size_t)(e - s);
				} else {
					// bloc UBO : premier identifiant apres « uniform »
					l.block = true;
					const char *s = NkGL41Word(remainder, end, "uniform") + 7;
					while (s < end && !NkGL41Ident(*s))
						++s;
					const char *e = s;
					while (e < end && NkGL41Ident(*e))
						++e;
					name = s;
					nameLength = (size_t)(e - s);
				}
				if (name && nameLength > 0 && nameLength < sizeof(l.name)) {
					memcpy(l.name, name, nameLength);
					l.name[nameLength] = '\0';
					bindings.PushBack(l);
				}
			}

			out.Append(line, (uint32)(lay - line));
			if (guardCount) {
				out += "layout(";
				out.Append(guards, (uint32)guardCount);
				out += ") ";
			}
			while (remainder < end && (*remainder == ' ' || *remainder == '\t'))
				++remainder;
			out.Append(remainder, (uint32)(end - remainder));
			out += "\n";
		}

		NkString NkGL41AdapterGLSL(const char *src, bool vertex, bool remapDepth,
								   NkVector<NkGL41Binding> &bindings) {
			NkString out;
			bool mainRenamed = false;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *end = nl ? nl : end;
				const char *le = end;
				if (le > p && le[-1] == '\r')
					--le;
				NkGL41AdaptLine(p, le, vertex && remapDepth, out, bindings, mainRenamed);
				p = nl ? nl + 1 : end;
			}
			if (vertex && remapDepth) {
				if (mainRenamed) {
					out += "\nvoid main()\n{\n"
						   "    nk_main_gl41();\n"
						   "    // OpenGL 4.1 (macOS) sans glClipControl : profondeur [0,w] -> [-w,w]\n"
						   "    gl_Position.z = 2.0 * gl_Position.z - gl_Position.w;\n"
						   "}\n";
				} else {
					NK_GL_ERR("4.1 : main() du vertex shader introuvable -- profondeur NON remappee\n");
				}
			}
			return out;
		}

		// Apres le link : repose PAR NOM les bindings retires du texte.
		void NkGL41RestoreBindings(GLuint prog, const NkVector<NkGL41Binding> &bindings) {
			GLint before = 0;
			glGetIntegerv(GL_CURRENT_PROGRAM, &before);
			glUseProgram(prog);
			for (uint32 i = 0; i < bindings.Size(); i++) {
				const NkGL41Binding &l = bindings[i];
				if (l.block) {
					const GLuint idx = glGetUniformBlockIndex(prog, l.name);
					if (idx != GL_INVALID_INDEX)
						glUniformBlockBinding(prog, idx, (GLuint)l.binding);
				} else {
					const GLint loc = glGetUniformLocation(prog, l.name);
					if (loc < 0)
						continue; // retire par le compilateur (inutilise) : rien a lier
					if (l.nombre > 1) {
						GLint units[32];
						const int n = l.nombre < 32 ? l.nombre : 32;
						for (int k = 0; k < n; ++k)
							units[k] = l.binding + k;
						glUniform1iv(loc, n, units);
					} else {
						glUniform1i(loc, l.binding);
					}
				}
			}
			glUseProgram((GLuint)before);
		}

	} // namespace
#endif // NK_GL_41

	namespace {

		// =========================================================================
		// BUDGET D'UNITES DE TEXTURE — ET CE N'EST PAS UN CORRECTIF « WEB »
		// =========================================================================
		// Mesure du 2026-09-02, sur une VRAIE carte : `PBR` declare 17
		// echantillonneurs au fragment (apres la fusion des cookies), WebGL2 en
		// accorde 16, glLinkProgram refuse, ecran vide. Le defaut datait du 11/08
		// 00h01 (tables LTC) et personne ne l'avait vu pendant 22 jours : le seul
		// web jamais execute (SwiftShader) en accorde PLUS de 16.
		//
		// 🔴 CE BLOC NE TESTE AUCUNE PLATEFORME, ET C'EST TOUT L'INTERET. La regle
		// gravee dit : « une application qui interroge la plateforme a deja perdu ».
		// Le voisin du dessus (NkWebGL2AdaptGLSL) est pilote par
		// `#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)` -- un `si (web)` dans le
		// moteur. Celui-ci compare CE QUE LE SHADER DEMANDE a CE QUE LE PILOTE
		// ACCORDE (mCaps.maxFragmentTextureUnits, lu au glGetIntegerv). Il se
		// declenche donc sur n'importe quelle cible etroite -- WebGL2 aujourd'hui,
		// un GL ES pauvre demain -- sans que personne ne l'ait nommee.
		//
		// ⚠️ IL EST VOLONTAIREMENT HORS DE TOUTE GARDE DE PLATEFORME, et il
		// n'utilise AUCUN des helpers NkWeb* (qui, eux, vivent sous la garde) :
		// une fonction pilotee par une capacite ne doit pas dependre d'un #if de
		// cible, sinon elle redevient un `si (web)` par la porte de derriere.
		//
		// ⚠️ CE QU'IL RETIRE, ET POURQUOI C'EST GRATUIT ICI. `tShadowAtlasRaw` n'a
		// qu'UN usage : la recherche de bloqueurs PCSS (NkShadowAtlas.glsli). Or
		// NkRendererConfig::ApplyQuality() met `pcss = false` des NK_LOW, et
		// ForTarget() donne NK_MOBILE aux cibles etroites : sur elles, cette
		// branche est DEJA MORTE a l'execution. On ne perd aucune image.
		//
		// ⚠️ ET LE REPLI EST UNE DEGRADATION, PAS UN TROU. On neutralise le test
		// `mode == 4` : le flot tombe alors sur le PCF 3x3 de fin de fonction, qui
		// n'utilise que le sampler comparatif. L'ombre devient plus douce, elle ne
		// disparait pas. « Ce qui ne peut pas se faire doit avoir une doublure
		// credible, jamais un trou. »
		//
		// 🗄️ RESERVE DISPONIBLE, non depensee : fusionner l'IBL (irradiance +
		// prefiltre) et le cube de ciel rendrait 2 unites de plus. On ne les prend
		// pas parce qu'on n'en a pas besoin -- elles retablissent la marge le jour
		// ou une cible descendrait plus bas.

		// Combien d'echantillonneurs une source DECLARE-t-elle ?
		// On compare la DEMANDE du shader au BUDGET du pilote, plutot que de coder
		// en dur le besoin de PBR ici : NKRHI n'a pas a connaitre ses shaders.
		inline uint32 NkCountDeclaredSamplers(const char *src) {
			uint32 n = 0;
			for (const char *p = src; (p = strstr(p, "uniform")) != nullptr; ++p) {
				const char *q = p + 7;
				if (*q != ' ' && *q != '\t')
					continue;
				while (*q == ' ' || *q == '\t')
					++q;
				static const char *kPrec[] = {"lowp", "mediump", "highp"};
				for (uint32 i = 0; i < 3; ++i) {
					const size_t l = strlen(kPrec[i]);
					if (strncmp(q, kPrec[i], l) == 0 && (q[l] == ' ' || q[l] == '\t')) {
						q += l;
						while (*q == ' ' || *q == '\t')
							++q;
						break;
					}
				}
				if (strncmp(q, "sampler", 7) == 0 || strncmp(q, "isampler", 8) == 0 || strncmp(q, "usampler", 8) == 0)
					++n;
			}
			return n;
		}

		// FUSION DES COOKIES DE LUMIERE -- pilotee par le BUDGET, pas par la cible
		// (2026-10-01). macOS n'accorde que 16 unites au fragment, et `PBR` en declare
		// 24 : le seul retrait de PCSS (ci-dessous) n'y suffit pas. Meme mecanique que
		// NkWebMergeCookieSamplers (declarations des cookies 1..9 retirees, usages
		// rediriges vers le slot 0), ecrite SANS ses helpers NkWeb* pour la raison
		// dite plus haut. Cout visuel : les lumieres a cookie partagent la texture du
		// slot 0 (aucune dans les demos). Elle passe AVANT le retrait de PCSS : elle
		// ne coute rien a l'image, PCSS si. Sur le Web la source est deja fusionnee
		// (sans effet) ; sur un bureau large, jamais appelee.
		inline bool NkBudgetIdent(char c) {
			return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
		}

		// Chiffre N de « tLight3D[Cube]CookieN » (N = 1..9, mot entier) dans [s,e).
		inline char *NkBudgetChiffreCookie(char *s, const char *e) {
			static const char *k2D = "tLight3DCookie";
			static const char *kCube = "tLight3DCubeCookie";
			const size_t l2D = strlen(k2D), lCube = strlen(kCube);
			for (char *p = s; p + l2D + 1 <= e; ++p) {
				if (p > s && NkBudgetIdent(p[-1]))
					continue;
				char *chiffre = nullptr;
				if (p + lCube + 1 <= e && strncmp(p, kCube, lCube) == 0)
					chiffre = p + lCube;
				else if (strncmp(p, k2D, l2D) == 0)
					chiffre = p + l2D;
				if (!chiffre)
					continue;
				if (*chiffre >= '1' && *chiffre <= '9' && (chiffre + 1 == e || !NkBudgetIdent(chiffre[1])))
					return chiffre;
			}
			return nullptr;
		}

		inline NkString NkMergeBudgetCookies(const char *src) {
			NkString out;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *lineEnd = nl ? nl : end;
				NkString line;
				line.Append(p, (uint32)(lineEnd - p));
				char *c = (char *)line.CStr();
				char *ce = c + line.Length();
				const bool declaration = strstr(c, "uniform") != nullptr && strstr(c, "sampler") != nullptr &&
										 NkBudgetChiffreCookie(c, ce) != nullptr;
				if (!declaration) {
					for (char *d = NkBudgetChiffreCookie(c, ce); d; d = NkBudgetChiffreCookie(d + 1, ce))
						*d = '0'; // meme longueur : remplacement en place
					out.Append(c, line.Length());
					out += "\n";
				}
				p = nl ? nl + 1 : end;
			}
			return out;
		}

		// Retire `tShadowAtlasRaw` et neutralise la branche qui l'utilise.
		// Ligne par ligne, sur une COPIE : la source d'origine n'est jamais touchee,
		// donc le chemin BUREAU reste identique octet pour octet -- « le bureau ne
		// bouge pas d'un pixel » est vrai PAR CONSTRUCTION, pas par comparaison.
		inline NkString NkTrimShadowRawSampler(const char *src) {
			NkString out;
			const char *p = src;
			const char *end = src + strlen(src);
			while (p < end) {
				const char *nl = (const char *)memchr(p, '\n', (size_t)(end - p));
				const char *lineEnd = nl ? nl : end;

				NkString line;
				line.Append(p, (uint32)(lineEnd - p));
				const char *c = line.CStr();
				const char *name = strstr(c, "tShadowAtlasRaw");
				const char *pcss = strstr(c, "mode == 4");

				if (name && strstr(c, "uniform") != nullptr) {
					// la DECLARATION disparait : c'est elle qui coute l'unite.
				} else if (name) {
					// usage unique (recherche de bloqueurs PCSS) : valeur neutre.
					// 1.0 = « rien de plus proche que le plan » -> aucun bloqueur.
					// Code mort de toute facon : le test ci-dessous ne passe plus.
					out += "            float zs = 1.0;\n";
				} else if (pcss) {
					// PCSS neutralise -> le flot tombe sur le PCF 3x3 de fin de
					// fonction. Degradation, pas suppression.
					out.Append(c, (uint32)(pcss - c));
					out += "false /* PCSS retire : budget d'unites de texture */";
					out += (pcss + 9);
					out += "\n";
				} else {
					out += line;
					out += "\n";
				}
				p = nl ? nl + 1 : end;
			}
			return out;
		}

	} // namespace

	// =============================================================================
	// Shaders
	// =============================================================================
	GLuint NkOpenGLDevice::CompileGLStage(GLenum stage, const char *src) {
		GLuint s = glCreateShader(stage);
		glShaderSource(s, 1, &src, nullptr);
		glCompileShader(s);
		GLint ok = 0;
		glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
		// (25/12/2026) pendant le chargement, les événements du système entre deux compilations (NkSystemPump.h).
		// Android seulement : ailleurs NKRHI ne lie pas NKWindow (ses en-têtes seuls).
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (NkLoadingInProgress()) {
			NkPumpSystemEvents("gl : compilation d'un nuanceur");
		}
#endif
		if (!ok) {
			char buf[2048];
			glGetShaderInfoLog(s, 2048, nullptr, buf);
			NK_GL_ERR("Shader compile error:\n%s\n", buf);
#if defined(NK_GL_41)
			// macOS 4.1 : la source ADAPTEE (NkGL41AdapterGLSL), numerotee, au
			// journal d'erreur -- c'est elle que le pilote a refusee, et la CI
			// n'a pas d'autre fenetre sur elle.
			{
				const char *pp = src;
				int line = 1;
				while (pp && *pp && line <= 800) {
					const char *nl = strchr(pp, '\n');
					fprintf(stderr, "[NkRHI_GL][4.1] %4d| %.*s\n", line, nl ? (int)(nl - pp) : (int)strlen(pp), pp);
					pp = nl ? nl + 1 : nullptr;
					++line;
				}
				fflush(stderr);
			}
#endif
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// NKTEMP-DIAG : a retirer (instrumentation blocage Web)
			fprintf(stderr, "[NkRHI_GL][WebDiag] stage=0x%X compile FAIL:\n%s\n", (unsigned)stage, buf);
			{
				const char *pp = src;
				int line = 1;
				while (pp && *pp && line <= 40) {
					const char *nl = strchr(pp, '\n');
					fprintf(stderr, "%3d| %.*s\n", line, nl ? (int)(nl - pp) : (int)strlen(pp), pp);
					pp = nl ? nl + 1 : nullptr;
					++line;
				}
			}
#endif
			glDeleteShader(s);
			return 0;
		}
		return s;
	}

	NkShaderHandle NkOpenGLDevice::CreateShader(const NkShaderDesc &desc) {
		threading::NkScopedLockMutex lock(mMutex);
		GLuint prog = glCreateProgram();
		uint32 attachedCount = 0;

#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// WebGL2 : bindings retires du GLSL par le shim (ES 3.00), re-appliques
		// par nom apres le link (voir NkWebGL2AdaptGLSL ci-dessus).
		NkVector<NkWebGLBindingFix> webFixes;
#endif
#if defined(NK_GL_41)
		// 4.1 core : bindings retires du GLSL, reposes par nom apres le link
		// (NkGL41AdapterGLSL). Remap de profondeur dans le VS seulement s'il est
		// le DERNIER etage avant la rasterisation : un geometry/tessellation
		// shader le rendrait faux -- refus nomme dans ce cas.
		NkVector<NkGL41Binding> bindings41;
		bool stageAfterVertex = false;
		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			const GLenum e = ToGLShaderStage(desc.stages[i].stage);
			if (desc.stages[i].glslSource && desc.stages[i].glslSource[0] &&
				(e == GL_GEOMETRY_SHADER || e == GL_TESS_EVALUATION_SHADER))
				stageAfterVertex = true;
		}
		const bool remapDepth = (glad_glClipControl == nullptr) && !stageAfterVertex;
		if (glad_glClipControl == nullptr && stageAfterVertex)
			NK_GL_ERR("4.1 : refus nomme -- profondeur non remappee (geometry/tessellation shader present, "
					  "pas de glClipControl)\n");
#endif
#if defined(NK_OPENGL_ES) && !defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// (24/12/2026) GL ES NATIF (Android, HarmonyOS) : la version GLSL ES du contexte, pour
		// l'en-tete pose sur le GLSL de bureau du generateur NkSL (NkOpenglEsNative.h). Mesure : l'emulateur Android
		// sur la vraie carte donne 3.1 (GLSL ES 3.10) ; les telephones recents 3.2. Un contexte 3.0 recoit 310 es et le
		// pilote le refuse par son nom au journal.
		GLint esMajeur = 3, esMineur = 0;
		glGetIntegerv(GL_MAJOR_VERSION, &esMajeur);
		glGetIntegerv(GL_MINOR_VERSION, &esMineur);
		const int versionEs = NkGlslEsVersionForContext((int)esMajeur, (int)esMineur);
		static bool sEsVersionReported = false;
		if (!sEsVersionReported) {
			sEsVersionReported = true;
			NK_GL_LOG("GL ES %d.%d : le GLSL de bureau recoit l'en-tete \"#version %d es\" et ses precisions\n",
					  (int)esMajeur, (int)esMineur, versionEs);
		}
#endif

		for (uint32 i = 0; i < desc.stages.Size(); i++) {
			auto &s = desc.stages[i];
			const char *src = s.glslSource;
			if (!src || !src[0]) {
				continue;
			}
			GLenum glStage = ToGLShaderStage(s.stage);
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			NkString adapted = NkWebGL2AdaptGLSL(src, glStage, webFixes);
			src = adapted.CStr();
#elif defined(NK_GL_41)
			NkString adapte41 = NkGL41AdapterGLSL(src, glStage == GL_VERTEX_SHADER, remapDepth, bindings41);
			src = adapte41.CStr();
#elif defined(NK_OPENGL_ES)
			// (24/12/2026) GL ES natif : seul un source de BUREAU est reecrit (en-tete ES et
			// precisions) ; un source deja ES (Render2D en ES, SPIRV-Cross en 320 es) passe tel quel.
			NkString adapteEs;
			if (NkGlslIsDesktop(src)) {
				adapteEs = NkGlslDesktopToEs(src, versionEs);
				src = adapteEs.CStr();
			} else if (NkGlslEsExceedsContext(src, versionEs)) {
				// (24/12/2026) un source deja ES plus recent que le contexte (« 320 es » de
				// SPIRV-Cross sur un contexte 3.1 : Decal, Trail) est ramene a la version du contexte.
				adapteEs = NkGlslEsClampToContext(src, versionEs);
				src = adapteEs.CStr();
			}
#endif
			// Cookies de lumiere d'abord (sans cout pour l'image), PCSS ensuite
			// si cela ne suffit pas (cf. NkMergeBudgetCookies). Meme garde que
			// le bloc suivant : sur bureau large, rien ne se passe.
			NkString mergedCookies;
			if (glStage == GL_FRAGMENT_SHADER && mCaps.maxFragmentTextureUnits > 0 &&
				NkCountDeclaredSamplers(src) > mCaps.maxFragmentTextureUnits) {
				mergedCookies = NkMergeBudgetCookies(src);
				const uint32 before = NkCountDeclaredSamplers(src);
				const uint32 after = NkCountDeclaredSamplers(mergedCookies.CStr());
				if (after < before) {
					fprintf(stderr,
							"[NkRHI_GL] budget d'unites de texture : %u demandees pour %u "
							"accordees -> cookies de lumiere fusionnes sur le slot 0, %u restantes\n",
							(unsigned)before, (unsigned)mCaps.maxFragmentTextureUnits, (unsigned)after);
					src = mergedCookies.CStr();
				}
			}
			// BUDGET D'UNITES DE TEXTURE — aucune plateforme n'est interrogee.
			// On compare ce que le shader DEMANDE a ce que le pilote ACCORDE.
			// Sur bureau (32 unites accordees pour 17 demandees) la condition est
			// fausse et `src` n'est pas touche : le chemin bureau est identique
			// octet pour octet, par construction.
			NkString budgetTrimmed;
			if (glStage == GL_FRAGMENT_SHADER && mCaps.maxFragmentTextureUnits > 0 &&
				NkCountDeclaredSamplers(src) > mCaps.maxFragmentTextureUnits) {
				budgetTrimmed = NkTrimShadowRawSampler(src);
				// fprintf, pas le formateur a marqueurs : c'est la convention de
				// diagnostic de ce fichier, et NkFormat prendrait des accolades
				// litterales pour des marqueurs de substitution.
				fprintf(stderr,
						"[NkRHI_GL] budget d'unites de texture : %u demandees pour %u "
						"accordees -> PCSS retire (repli PCF 3x3), %u restantes\n",
						(unsigned)NkCountDeclaredSamplers(src), (unsigned)mCaps.maxFragmentTextureUnits,
						(unsigned)NkCountDeclaredSamplers(budgetTrimmed.CStr()));
				src = budgetTrimmed.CStr();
			}
			GLuint sh = CompileGLStage(glStage, src);
			if (sh) {
				glAttachShader(prog, sh);
				glDeleteShader(sh);
				++attachedCount;
			}
		}

		if (attachedCount == 0) {
			NK_GL_ERR("GL shader: no GLSL stage provided\n");
			glDeleteProgram(prog);
			return {};
		}

		glLinkProgram(prog);
		GLint ok = 0;
		glGetProgramiv(prog, GL_LINK_STATUS, &ok);
#if defined(NKENTSEU_PLATFORM_ANDROID)
		if (NkLoadingInProgress()) { // (25/12/2026) voir CompileGLStage
			NkPumpSystemEvents("gl : edition de liens d'un programme");
		}
#endif
		if (!ok) {
			char buf[2048];
			glGetProgramInfoLog(prog, 2048, nullptr, buf);
			NK_GL_ERR("Shader link error:\n%s\n", buf);
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
			// NKTEMP-DIAG : a retirer (instrumentation blocage Web)
			fprintf(stderr, "[NkRHI_GL][WebDiag] link FAIL:\n%s\n", buf);
#endif
			glDeleteProgram(prog);
			return {};
		}

#if defined(NK_GL_41)
		if (!bindings41.Empty())
			NkGL41RestoreBindings(prog, bindings41);
#endif
#if defined(NKENTSEU_PLATFORM_EMSCRIPTEN)
		// Re-application PAR NOM des bindings retires du GLSL (WebGL2 ne permet
		// pas layout(binding=N)). Blocs UBO -> glUniformBlockBinding ; samplers
		// -> glUniform1i (necessite le programme courant : sauve/restaure).
		if (!webFixes.Empty()) {
			GLint prevProg = 0;
			glGetIntegerv(GL_CURRENT_PROGRAM, &prevProg);
			glUseProgram(prog);
			for (uint32 i = 0; i < webFixes.Size(); i++) {
				const NkWebGLBindingFix &f = webFixes[i];
				if (f.isBlock) {
					const GLuint idx = glGetUniformBlockIndex(prog, f.name);
					if (idx != GL_INVALID_INDEX)
						glUniformBlockBinding(prog, idx, (GLuint)f.binding);
				} else {
					const GLint loc = glGetUniformLocation(prog, f.name);
					// Unite remappee sous MAX_TEXTURE_IMAGE_UNITS (cf.
					// NkWebRemapTexUnit) — un sampler actif pointant une unite
					// >= 16 rendrait TOUS les draws du programme invalides.
					if (loc >= 0)
						glUniform1i(loc, (GLint)NkWebRemapTexUnit((uint32)f.binding));
					// DIAGNOSTIC, derriere la garde depuis le 2026-09-04 : ce dump
					// imprimait une ligne PAR SAMPLER, inconditionnellement -- ~40
					// lignes, chacune avec sa pile d'appels dans les outils de
					// developpement. C'est ce qui rendait le chargement « hyper
					// lent » quand ils sont ouverts, et ca ne dit rien a un
					// utilisateur. Un journal silencieux par defaut, verbeux a la
					// demande (?diag=1).
					if (NkWebDiagEnabled())
						fprintf(stderr, "[WebDiag] prog=%u '%s' assign '%s' bind=%d unit=%u loc=%d\n", prog,
								desc.debugName ? desc.debugName : "?", f.name, f.binding,
								NkWebRemapTexUnit((uint32)f.binding), loc);
				}
			}
			glUseProgram((GLuint)prevProg);
		}
		// DIAGNOSTIC, derriere la garde depuis le 2026-09-04 (cf. ci-dessus).
		// Dump de TOUS les uniforms sampler actifs du programme et de l'unite
		// qui leur est reellement assignee apres la re-application.
		if (NkWebDiagEnabled()) {
			GLint uniformCount = 0;
			glGetProgramiv(prog, GL_ACTIVE_UNIFORMS, &uniformCount);
			for (GLint u = 0; u < uniformCount; ++u) {
				char uname[128] = {0};
				GLint usize = 0;
				GLenum utype = 0;
				glGetActiveUniform(prog, (GLuint)u, 127, nullptr, &usize, &utype, uname);
				const bool isSampler = utype == GL_SAMPLER_2D || utype == GL_SAMPLER_3D || utype == GL_SAMPLER_CUBE ||
									   utype == GL_SAMPLER_2D_SHADOW || utype == GL_SAMPLER_2D_ARRAY ||
									   utype == GL_SAMPLER_2D_ARRAY_SHADOW || utype == GL_SAMPLER_CUBE_SHADOW ||
									   utype == GL_INT_SAMPLER_2D || utype == GL_UNSIGNED_INT_SAMPLER_2D;
				if (!isSampler)
					continue;
				fprintf(stderr, "[WebDiag] prog=%u '%s' active sampler '%s' type=0x%X\n", prog,
						desc.debugName ? desc.debugName : "?", uname, utype);
			}
		}
#endif
#if !defined(NK_OPENGL_ES)
		// Cf. commentaire de CreateBuffer : diagnostic seul, désactivé sur ES.
		if (desc.debugName)
			glObjectLabel(GL_PROGRAM, prog, -1, desc.debugName);
#endif

		uint64 hid = NextId();
		mShaders[hid] = {prog};
		NkShaderHandle h;
		h.id = hid;
		return h;
	}

	void NkOpenGLDevice::DestroyShader(NkShaderHandle &h) {
		threading::NkScopedLockMutex lock(mMutex);
		GLShader *shader = mShaders.Find(h.id);
		if (!shader)
			return;
		glDeleteProgram(shader->program);
		mShaders.Erase(h.id);
		h.id = 0;
	}

